/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER)
 *
 * Runs the sound engine of OpenElixir-02 (LXR-02 firmware by Erica Synths / Sonic Potions, extended by tunefish777;
 * GPL-3.0) in a plugin: the firmware's voices, modulation and effects as they are (tools/port_lxr.py), and in place of
 * its mixer.c a mixer of our own that differs in three ways:
 *  - a hit starts at its own sample. The firmware starts hits at the next block of 64 (1.5 ms); here every voice has
 *    its own stream of blocks, and a hit begins a new one on the spot, the rest of the old one faded out;
 *  - the sum is float, not limited here: nothing clips between the voices and the plugin's output;
 *  - every voice is also there on its own. */
#include "stm32f7xx_hal.h"
#include "hx_state.h"
#include "hx_engine.h"
#include "Preset/InitKit.h"
#include "frontPanelParser_ui.h"
#include "Soundengine/MIDI/MidiMessages.h"
#include <stdlib.h>

HX_TLS HxState *hx;

/* ------------------------------------------------------------ what the hardware's other half would say --- */
DWT_Type lxr_host_dwt; CoreDebug_Type lxr_host_coredebug; FPU_Type lxr_host_fpu; GPIO_TypeDef lxr_host_gpio;
uint32_t SystemCoreClock = 216000000u;
RNG_HandleTypeDef hrng;
uint32_t HAL_GetTick(void) { return 0; }
uint32_t HAL_RCC_GetHCLKFreq(void) { return 216000000u; }
uint32_t HAL_RNG_GetRandomNumber(RNG_HandleTypeDef *h)
{
    uint32_t r = hx->rng;
    (void)h;
    r ^= r << 13; r ^= r >> 17; r ^= r << 5;
    return hx->rng = r;
}
float adc_getFaderVolume(uint8_t idx) { (void)idx; return 1.0f; }
uint8_t menu_activePage;
uint8_t menu_getSubPage(void) { return 0; }
void menu_switchSubPage(uint8_t a, uint8_t b) { (void)a; (void)b; }
void menu_repaint(void) {}
void seq_setMute(uint8_t a, uint8_t b) { (void)a; (void)b; }

/* ------------------------------------------------------------------------------------- the instance --- */
static void sendParam(int par, int value)
{
    MidiMsg m;
    memset(&m, 0, sizeof(m));
    m.data2 = (uint8_t)value;
    if (par < 128) { m.status = MIDI_CC; m.data1 = (uint8_t)((par + 1) & 0x7f); }   /* (the firmware's own offset) */
    else { m.status = CC_2; m.data1 = (uint8_t)((par - 128) & 0x7f); }
    midiParser_ccHandler(m, 1, 0, 0.0f);
}
static int plain(int par)       /* (not: modulation targets, bank changes, the NRPN machinery) */
{
    return !(par <= PAR_NONE || par >= END_OF_SOUND_PARAMETERS || par == PAR_NRPN_DATA_ENTRY_COARSE || par == PAR_NRPN_FINE
        || par == PAR_NRPN_COARSE || par == PAR_BANK_CHANGE || (par >= PAR_VEL_DEST_1 && par <= PAR_VEL_DEST_6)
        || (par >= PAR_TARGET_LFO1 && par <= PAR_TARGET_LFO6) || (par >= PAR_VOICE_LFO1 && par <= PAR_VOICE_LFO6));
}
int hx_param_count(void) { return END_OF_SOUND_PARAMETERS; }
int hx_init_value(int par) { return par >= 0 && par + 8 < INIT_KIT_SIZE ? initKit[8 + par] : 0; }

HxState *hx_new(void)
{
    HxState *s = (HxState *)calloc(1, sizeof(HxState));
    if (!s) return NULL;
    hx = s;
    s->rng = 0x2545F491u;
    s->bpm = 120.0f;
    s->djFilter_value_ = DJ_FILTER_OFF;
    s->djFilter_mod_[0] = s->djFilter_mod_[1] = 0xff;
    s->limGain = 1.0f;
    for (int i = 0; i < 7; i++) s->decRate[i] = 1.0f;
    for (int i = 0; i < 6; i++) { s->st[i].pos = HXN; s->st[i].tailPos = HX_FADE; s->st[i].quiet = 1000; }
    FxBus_init();
    parameterArray_init();
    for (int i = 0; i < 6; i++) modNode_init(&velocityModulators[i]);
    slot_init();
    for (int p = 0; p < END_OF_SOUND_PARAMETERS; p++) hx_param(s, p, hx_init_value(p));
    return s;
}
void hx_free(HxState *s) { if (hx == s) hx = NULL; free(s); }
void hx_reset(HxState *s)
{
    hx = s;
    for (int i = 0; i < 6; i++) {
        VoiceCommon *c = &voiceSlots[i].u.c;
        c->oscVolEg.state = EG_STOPPED;
        c->oscVolEg.value = 0;
        SVF_reset(&c->filter);
        s->st[i].pos = HXN; s->st[i].tailPos = HX_FADE; s->st[i].quiet = 1000;
        s->decHold[i] = 0;
    }
    memset(s->fxBuffer_, 0, sizeof(s->fxBuffer_));
    memset(s->djFilter_ic1_, 0, sizeof(s->djFilter_ic1_));
    memset(s->djFilter_ic2_, 0, sizeof(s->djFilter_ic2_));
    s->nHit = 0;
    s->fxQuiet = 1 << 20;
}
void hx_param(HxState *s, int par, int value)
{
    if (!plain(par)) return;
    hx = s;
    activeParameters[par] = (uint8_t)value;
    sendParam(par, value & 0x7f);
}
void hx_set_engine(HxState *s, int slot, int engine) { hx = s; slot_setEngine((uint8_t)slot, (uint8_t)engine); }
int hx_get_engine(HxState *s, int slot) { return s->voiceSlots_[slot].engine; }
int hx_role_param(int slot, int role) { return slot_rolePar[slot][role]; }
int hx_can_modulate(HxState *s, int par) { return par > 0 && par < END_OF_SOUND_PARAMETERS && s->parameterArray_[par].ptr != NULL; }
void hx_velocity_target(HxState *s, int slot, int par)
{
    hx = s;
    modNode_setDestination(&velocityModulators[slot], (uint16_t)(par > 0 && !hx_can_modulate(s, par) ? 0 : par));
}
void hx_lfo_target(HxState *s, int slot, int par)
{
    hx = s;
    if (par > 0 && par < END_OF_SOUND_PARAMETERS && !hx_can_modulate(s, par)) par = 0;
    modNode_setDestination(&voiceSlots[slot].u.c.lfo.modTarget, (uint16_t)par);
}
void hx_dj(HxState *s, int value, int reso) { s->djFilter_value_ = (uint8_t)value; s->djFilter_reso_ = (uint8_t)reso; }
void hx_wavetables(HxState *s, int on) { s->osc_wavetableOctaves_ = (uint8_t)on; }
void hx_bpm(HxState *s, float bpm)
{
    if (s->bpm == bpm) return;
    hx = s;
    s->bpm = bpm;
    lfo_recalcSync();
}
void hx_hit(HxState *s, int track, int vel, int note, int pos)
{
    if (s->nHit >= HX_MAXHIT || track < 0 || track > 6) return;
    HxHit *h = &s->hit[s->nHit++];
    h->track = (uint8_t)track; h->vel = (uint8_t)vel; h->note = (uint8_t)note;
    h->pos = (uint8_t)(pos < 0 ? 0 : (pos >= HXN ? HXN - 1 : pos));
}

/* ---------------------------------------------------------------------------------------- the sound --- */
static void voiceBlock(int v)            /* a voice's next 64 samples, as the firmware's mixer makes them */
{
    VoiceSlot *s = &voiceSlots[v];
    HxStream *st = &hx->st[v];
    int16_t *b = st->buf;
    int any = 0;
    SVF_recalcFreq(&s->u.c.filter);
    switch (s->engine) {
    case ENGINE_SNARE: Snare_calcAsync(&s->u.snare); Snare_calcSyncBlock(&s->u.snare, b, HXN); break;
    case ENGINE_CYMBAL: Cymbal_calcAsync(&s->u.cymbal); Cymbal_calcSyncBlock(&s->u.cymbal, b, HXN); break;
    case ENGINE_HIHAT: HiHat_calcAsync(&s->u.hat); HiHat_calcSyncBlock(&s->u.hat, b, HXN); break;
    case ENGINE_MODAL: Modal_calcAsync(&s->u.modal); Modal_calcSyncBlock(&s->u.modal, b, HXN); break;
    default: calcDrumVoiceAsync(&s->u.drum); calcDrumVoiceSyncBlock(&s->u.drum, b, HXN); break;
    }
    const float inc = hx->decRate[v] * hx->decRate[6];
    for (int i = 0; i < HXN; i++) {
        hx->decCnt[v] += inc;
        if (hx->decCnt[v] >= 1.0f) { hx->decCnt[v] -= 1.0f; hx->decHold[v] = b[i]; }
        b[i] = hx->decHold[v];
        any |= b[i];
    }
    st->pos = 0;
    st->quiet = any ? 0 : st->quiet + 1;
}
/* a voice that has nothing more to say: its envelope at its end and four silent blocks */
static int resting(int v)
{
    const SlopeEg2 *e = &voiceSlots[v].u.c.oscVolEg;       /* (the decay ends at 0 and stays in its state) */
    return hx->st[v].quiet >= 4 && (e->state == EG_STOPPED || (e->state == EG_D && e->value <= 0.0));
}

/* a rested voice wakes up: its smoothed values are where they would have got to by now (else the hit fades in) */
static void settle(int v)
{
    VoiceSlot *s = &voiceSlots[v];
    s->u.c.FaderVolumeFilter.b = 1.0;
    s->u.c.distortion.DriveParamFilter.b = s->u.c.distortion.shape;
    if (s->engine == ENGINE_DRUM) s->u.drum.MixerPageFilter[0].b = s->u.drum.vol;
}

int hx_silent(HxState *s)
{
    hx = s;
    if (s->nHit) return 0;
    for (int v = 0; v < 6; v++) if (!resting(v) || s->st[v].tailPos < HX_FADE) return 0;
    return s->fxQuiet > (FX_BUFFER_SIZE / HXN) + 8;      /* (the delay line has run through once in silence) */
}
void hx_render(HxState *s, float *l, float *r, float *const *voices)
{
    float mix[2 * HXN], none[2 * HXN];
    int32_t fxOut[2 * HXN], fxOut2[2 * HXN];
    int16_t bus[2 * HXN];
    int32_t busSum[2 * HXN];
    int fxAny = 0;
    hx = s;
    memset(mix, 0, sizeof(mix)); memset(none, 0, sizeof(none));
    memset(fxOut, 0, sizeof(fxOut)); memset(fxOut2, 0, sizeof(fxOut2)); memset(busSum, 0, sizeof(busSum));

    /* once per block, for all: the modulation */
    modNode_resetTargets();
    modNode_reassignVeloMod();
    for (int v = 0; v < 6; v++) lfo_dispatchNextValue(&voiceSlots[v].u.c.lfo);

    for (int v = 0; v < 6; v++) {
        HxStream *st = &s->st[v];
        VoiceCommon *c = &voiceSlots[v].u.c;
        const int bused = s->routing[v] == MIXER_ROUTING_FX_BUS;
        const float pl = sqrtf((float)(127 - c->pan) / 127.0f), pr = sqrtf((float)c->pan / 127.0f);
        if (resting(v)) { st->panL = pl; st->panR = pr; }
        const float dl = (pl - st->panL) / HXN, dr = (pr - st->panR) / HXN;
        float *vl = voices ? voices[2 * v] : NULL, *vr = voices ? voices[2 * v + 1] : NULL;
        int h = 0, i = 0;
        while (i < HXN) {
            while (h < s->nHit && (s->hit[h].track < 6 ? s->hit[h].track : 5) != v) h++;
            if (h < s->nHit && s->hit[h].pos <= i) {
                /* the hit: what is left of the old block fades out under the new one */
                float t[HX_FADE];
                for (int k = 0; k < HX_FADE; k++) {
                    const float w = 1.0f - (float)(k + 1) / (float)(HX_FADE + 1);
                    const int p = st->pos + k;
                    t[k] = p < HXN ? (float)st->buf[p] * w : (st->pos < HXN ? (float)st->buf[HXN - 1] * w : (float)st->buf[HXN - 1] * w);
                    if (st->tailPos + k < HX_FADE) t[k] += st->tail[st->tailPos + k];
                }
                memcpy(st->tail, t, sizeof(t));
                st->tailPos = 0;
                if (resting(v)) settle(v);
                slot_trigger(s->hit[h].track, s->hit[h].vel, s->hit[h].note);
                voiceBlock(v);
                st->quiet = 0;
                h++;
                continue;
            }
            if (st->pos >= HXN) {
                if (resting(v)) memset(st->buf, 0, sizeof(st->buf)), st->pos = 0;
                else voiceBlock(v);
            }
            const int next = h < s->nHit ? s->hit[h].pos : HXN;
            int n = HXN - st->pos;
            if (n > next - i) n = next - i;
            for (int k = 0; k < n; k++, i++) {
                float x = (float)st->buf[st->pos++];
                if (st->tailPos < HX_FADE) x += st->tail[st->tailPos++];
                const float a = x * (st->panL + dl * (float)(i + 1)), b = x * (st->panR + dr * (float)(i + 1));
                if (vl) vl[i] = a * (1.0f / 32768.0f);
                if (vr) vr[i] = b * (1.0f / 32768.0f);
                if (bused) { busSum[2 * i] += (int32_t)a; busSum[2 * i + 1] += (int32_t)b; }
                else { mix[2 * i] += a; mix[2 * i + 1] += b; }
            }
        }
        st->panL = pl; st->panR = pr;
    }
    s->nHit = 0;
    for (int i = 0; i < 2 * HXN; i++) {
        bus[i] = (int16_t)(busSum[i] > 32767 ? 32767 : (busSum[i] < -32768 ? -32768 : busSum[i]));
        fxAny |= bus[i];
    }
    s->fxQuiet = fxAny ? 0 : s->fxQuiet + 1;
    s->fxBus_.audioRouting = MIXER_ROUTING_DAC2_STEREO;       /* (the FX return: always the stereo main out) */
    FxBus_process(bus, &fxOut[0], &fxOut[1], &fxOut2[0], &fxOut2[1], HXN);
    for (int i = 0; i < 2 * HXN; i++) {
        if (fxOut[i] > 1 || fxOut[i] < -1) s->fxQuiet = 0;
        mix[i] += (float)fxOut[i];
    }
    djFilter_process(mix, none);
    for (int i = 0; i < HXN; i++) { l[i] = mix[2 * i] * (1.0f / 32768.0f); r[i] = mix[2 * i + 1] * (1.0f / 32768.0f); }
}
