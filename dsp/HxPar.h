/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* where a voice's parameter sits among the engine's kit parameters (hx_par.c, from Parameters.h); 0: nowhere */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
int hxPar(int voice, int p);
extern const int HXP_FX_TYPE, HXP_FX_DRYWET, HXP_FX_P1, HXP_DECIM_ALL;
int hxVelMod(int voice);
#ifdef __cplusplus
}
#endif
#define HXP_LFO_VELMOD(v) hxVelMod(v)
