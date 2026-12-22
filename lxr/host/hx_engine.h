/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* The drum engine, many times over in one process: see hx_engine.c. No call allocates but hx_new. */
#ifndef HX_ENGINE_H
#define HX_ENGINE_H
#ifdef __cplusplus
extern "C" {
#endif
#define HX_BLOCK 64
#define HX_RATE 44140.0           /* the hardware's own rate */
typedef struct HxState HxState;
HxState *hx_new(void);
void hx_free(HxState *s);
void hx_reset(HxState *s);                                   /* silence: voices, effects */
/* a kit parameter by its number in Parameters.h, 0..127; whatever it means there */
void hx_param(HxState *s, int par, int value);
int hx_init_value(int par);
int hx_param_count(void);
/* a slot's engine: 0 drum, 1 snare, 2 cymbal, 3 hat, 4 modal. Its parameters have to be sent again afterwards */
void hx_set_engine(HxState *s, int slot, int engine);
int hx_get_engine(HxState *s, int slot);
/* the parameter behind an engine-specific control (role 0..6) of a slot */
int hx_role_param(int slot, int role);
int hx_can_modulate(HxState *s, int par);
void hx_velocity_target(HxState *s, int slot, int par);
void hx_lfo_target(HxState *s, int slot, int par);           /* hx_param_count(): DJ filter, + 1: its resonance */
void hx_dj(HxState *s, int value, int reso);                 /* 0..127, 63: off */
void hx_wavetables(HxState *s, int perOctave);
void hx_bpm(HxState *s, float bpm);
/* a hit in the next block, at one of its samples (0..63), in time order. Track 6 is slot 5's second trigger */
void hx_hit(HxState *s, int track, int vel, int note, int pos);
/* the next 64 samples: the mix (-1..1 and beyond: not limited), and per slot its own output, dry (may be NULL) */
void hx_render(HxState *s, float *l, float *r, float *const *voices);
int hx_silent(HxState *s);                                   /* nothing sounds and nothing is left in the effects */
#ifdef __cplusplus
}
#endif
#endif
