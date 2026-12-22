/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* What the firmware keeps in globals, once per plugin instance. `hx` is the instance the calling thread works on
 * (hx_engine.c sets it at every entry); the engine's sources keep their names for the globals. */
#ifndef HX_STATE_H
#define HX_STATE_H
#include "Soundengine/config.h"
#include "Soundengine/datatypes.h"
#include "Soundengine/DSPAudio/VoiceSlot.h"
#include "Soundengine/DSPAudio/mixer.h"
#include "Soundengine/DSPAudio/modulationNode.h"
#include "Soundengine/DSPAudio/DjFilter.h"
#include "Soundengine/DSPAudio/FX/FxRamBuffer.h"
#include "Soundengine/FxBus.h"
#include "Soundengine/MIDI/ParameterArray.h"
#include "Soundengine/MIDI/MidiParser.h"
#include "Soundengine/Sequencer/sequencer.h"
#include "Parameters.h"
#include "menu/menu.h"
#ifdef _MSC_VER
#define HX_TLS __declspec(thread)
#else
#define HX_TLS __thread
#endif
#define HXN 64                    /* the engine's block (OUTPUT_DMA_SIZE) */
#define HX_FADE 32
typedef struct {                  /* a voice's own stream: it starts a new block at every hit */
    int16_t buf[HXN];
    int pos;                      /* the next sample of buf (HXN: used up) */
    float tail[HX_FADE];          /* what the hit before still had to say, faded out */
    int tailPos;
    float panL, panR;
    int quiet;                    /* silent blocks in a row */
} HxStream;
typedef struct { uint8_t track, vel, note, pos; } HxHit;
#define HX_MAXHIT 64
typedef struct HxState {
    VoiceSlot voiceSlots_[NUM_VOICE_SLOTS];
    ModulationNode velocityModulators_[6];
    Parameter parameterArray_[END_OF_SOUND_PARAMETERS];
    FxBus fxBus_;
    float fxBuffer_[FX_BUFFER_SIZE + 1];
    uint8_t activeParameters_[NUM_PARAMS];
    uint8_t osc_wavetableOctaves_;
    uint16_t midiParser_activeNrpnNumber_;
    uint8_t midiParser_originalCcValues_[0xff];
    uint8_t midiParser_selectedLfoVoice_[6];
    uint8_t djFilter_value_, djFilter_reso_, djFilter_mod_[2];
    float djFilter_ic1_[4], djFilter_ic2_[4], djFilter_pos_, djFilter_coef_[4];
    int8_t djFilter_mode_;
    float decRate[7], decCnt[6];
    int16_t decHold[6];
    uint8_t routing[6];
    float limGain;
    float bpm;
    uint32_t rng;
    HxStream st[6];
    HxHit hit[HX_MAXHIT];
    int nHit;
    int fxQuiet;
} HxState;
extern HX_TLS HxState *hx;
#define voiceSlots                    (hx->voiceSlots_)
#define velocityModulators            (hx->velocityModulators_)
#define parameterArray                (hx->parameterArray_)
#define fxBus                         (hx->fxBus_)
#define FX_BUFFER                     (hx->fxBuffer_)
#define activeParameters              (hx->activeParameters_)
#define osc_wavetableOctaves          (hx->osc_wavetableOctaves_)
#define midiParser_activeNrpnNumber   (hx->midiParser_activeNrpnNumber_)
#define midiParser_originalCcValues   (hx->midiParser_originalCcValues_)
#define midiParser_selectedLfoVoice   (hx->midiParser_selectedLfoVoice_)
#define djFilter_value                (hx->djFilter_value_)
#define djFilter_reso                 (hx->djFilter_reso_)
#define djFilter_mod                  (hx->djFilter_mod_)
#define djFilter_ic1                  (hx->djFilter_ic1_)
#define djFilter_ic2                  (hx->djFilter_ic2_)
#define djFilter_pos                  (hx->djFilter_pos_)
#define djFilter_mode                 (hx->djFilter_mode_)
#define djFilter_coef                 (hx->djFilter_coef_)
#define mixer_decimation_rate         (hx->decRate)
#define mixer_audioRouting            (hx->routing)
#endif
