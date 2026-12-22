/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* HEXER's parameters: six voices, each with its ENGINE and everything that shapes it, and the globals. Every value is
 * 0..1 as the host sees it; the engine's own numbers (0..127, a choice) come from toEngine(). R0..R6 are the seven
 * controls that belong to the engine a voice runs: their names and ranges change with it. */
#pragma once
#include <string>
#include <vector>

namespace hxp
{
constexpr int NV = 6, NT = 7;            /* voices; tracks (6 and 7 both play voice 6, each with its own decay) */
enum VoiceParam {
    V_ENGINE, V_WAVE, V_COARSE, V_FINE, V_PWM, V_R0, V_R1, V_R2, V_R3, V_R4, V_R5, V_R6,
    V_ATK, V_DEC, V_DEC2, V_SLOPE, V_CLKW, V_CLKV, V_CLKF, V_FTYP, V_FFRQ, V_FRES, V_FDRV,
    V_LRATE, V_LAMT, V_LDST, V_LWAV, V_LSYN, V_LRTG, V_LOFF, V_DRIVE, V_CRUSH, V_VOL, V_PAN, V_FX, V_REV, V_VELO, NVP
};
enum Global { G_TEMPO, G_SWING, G_MAIN, G_MORPH, G_DJ, G_DJRES, G_CRUSH, G_FXTYPE, G_FXAMT, G_FX1, G_FX2, G_FX3, G_FX4, G_REVSIZE, G_REVTONE, NG };
constexpr int NP = NV * NVP + NG;
inline int vi(int v, int p) { return v * NVP + p; }
inline int gi(int g) { return NV * NVP + g; }
struct Def { std::string id, name, label; float def; int steps; int voice, p; };   /* steps 0: 128 values */
const std::vector<Def> &defs();
enum Engine { E_DRUM, E_SNARE, E_CYM, E_HAT, E_MODAL, NE };
extern const char *const ENGINE_NAME[NE];
extern const char *const TRACK_NAME[NT];
extern const int TRACK_NOTE[NT];
extern const char *const FX_NAME[5];
extern const char *const FX_KNOB[5][4];
/* the number of choices of a voice's parameter under an engine (0: continuous), and its name there ("" = no use) */
int stepsOf(int engine, int p);
const char *labelOf(int engine, int p);
inline bool bipolar(int p) { return p == V_PAN || p == V_FINE; }
int toEngine(int engine, int p, float v);                 /* 0..127, or the choice */
float fromEngine(int engine, int p, int x);
int engineIndex(float v);
std::string text(int engine, int p, float v);             /* a voice's value for the display */
std::string gtext(int g, float v, int fxType);
double bpmOf(float v);
float bpmTo(double bpm);
/* a voice's start values when it is given an engine (its engine-specific controls and what goes with them) */
void engineDefaults(int engine, float *vp);
/* the page keys: OSC AMP PITCH FM CLICK FILTER LFO MIX, each with one or two sets of four (-1: none) */
extern const char *const PAGE_NAME[8];
int pageSets(int engine, int page);
const int *pageOf(int engine, int page, int set);
/* what an LFO may move: the voice's own parameters, then the DJ filter */
constexpr int NLD = 17;
extern const int LFO_DST[NLD];
} // namespace hxp
