/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#include "Parameters.h"
#include "hx_engine.h"
#include "../../dsp/HxPar.h"
const int HXP_FX_TYPE = PAR_FX_TYPE, HXP_FX_DRYWET = PAR_FX_DRY_WET, HXP_FX_P1 = PAR_FX_P1, HXP_DECIM_ALL = PAR_VOICE_DECIMATION_ALL;
int hxVelMod(int v) { return PAR_VELO_MOD_AMT_1 + v; }
int hxPar(int v, int p)      /* p: hxp::VoiceParam's order */
{
    static const int wave[6] = {PAR_OSC_WAVE_DRUM1, PAR_OSC_WAVE_DRUM2, PAR_OSC_WAVE_DRUM3, PAR_OSC_WAVE_SNARE, PAR_WAVE1_CYM, PAR_WAVE1_HH};
    static const int dec[6] = {PAR_VELOD1, PAR_VELOD2, PAR_VELOD3, PAR_VELOD4, PAR_VELOD5, PAR_VELOD6_CLOSED}, pan[6] = {PAR_PAN1, PAR_PAN2, PAR_PAN3, PAR_PAN4, PAR_PAN5, PAR_PAN6};
    static const int drv[6] = {PAR_DRIVE1, PAR_DRIVE2, PAR_DRIVE3, PAR_SNARE_DISTORTION, PAR_CYMBAL_DISTORTION, PAR_HAT_DISTORTION};
    if (p >= 5 && p <= 11) return hx_role_param(v, p - 5);
    switch (p) {
    case 1: return wave[v];
    case 2: return PAR_COARSE1 + 2 * v;
    case 3: return PAR_FINE1 + 2 * v;
    case 4: return PAR_PWM_1 + v;
    case 12: return PAR_VELOA1 + 2 * v;
    case 13: return dec[v];
    case 14: return v == 5 ? PAR_VELOD6_OPEN : 0;
    case 15: return PAR_VOL_SLOPE1 + v;
    case 16: return PAR_TRANS1_WAVE + v;
    case 17: return PAR_TRANS1_VOL + v;
    case 18: return PAR_TRANS1_FREQ + v;
    case 19: return PAR_FILTER_TYPE_1 + v;
    case 20: return PAR_FILTER_FREQ_1 + v;
    case 21: return PAR_RESO_1 + v;
    case 22: return PAR_FILTER_DRIVE_1 + v;
    case 23: return PAR_FREQ_LFO1 + v;
    case 24: return PAR_AMOUNT_LFO1 + v;
    case 26: return PAR_WAVE_LFO1 + v;
    case 27: return PAR_SYNC_LFO1 + v;
    case 28: return PAR_RETRIGGER_LFO1 + v;
    case 29: return PAR_OFFSET_LFO1 + v;
    case 30: return drv[v];
    case 31: return PAR_VOICE_DECIMATION1 + v;
    case 32: return PAR_VOL1 + v;
    case 33: return pan[v];
    case 34: return PAR_AUDIO_OUT1 + v;
    case 36: return PAR_VOLUME_MOD_ON_OFF1 + v;
    default: return 0;
    }
}
