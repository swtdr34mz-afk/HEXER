/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#include "HxParams.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace hxp
{
const char *const ENGINE_NAME[NE] = {"DRUM", "SNARE", "CYM", "HAT", "MODAL"};
const char *const TRACK_NAME[NT] = {"DRUM 1", "DRUM 2", "DRUM 3", "SNARE", "CYM", "HAT", "OPEN HAT"};
const int TRACK_NOTE[NT] = {36, 45, 48, 38, 49, 42, 46};     /* (General MIDI's drums) */
const char *const FX_NAME[5] = {"OFF", "DISTORT", "RINGMOD", "COMPRESS", "DELAY"};
const char *const FX_KNOB[5][4] = {{"", "", "", ""}, {"DRIVE", "SHAPE", "TONE", "LEVEL"}, {"FREQ", "", "", ""}, {"ATTACK", "RELEASE", "THRESH", "GAIN"}, {"TIME", "RANGE", "FILTER", "FEEDBACK"}};
const char *const PAGE_NAME[8] = {"OSC", "AMP", "PITCH", "FM", "CLICK", "FILTER", "LFO", "MIX"};
const int LFO_DST[NLD] = {-1, V_COARSE, V_FINE, V_PWM, V_R1, V_R2, V_R3, V_R4, V_R5, V_DEC, V_CLKV, V_FFRQ, V_FRES, V_DRIVE, V_CRUSH, V_VOL, -2};

static const char *const WAVE[] = {"SINE", "TRI", "SAW", "SQUARE", "NOISE", "PWM"};
static const char *const CLK[] = {"SNAP", "OFFSET", "CLICK", "CLICK 2", "TICK", "KICK", "RIM", "DRIP", "HAT", "CLAP", "KICK 2", "SNARE", "TOM", "SNAP 2"};
static const char *const FT[] = {"LOWPASS", "HIGHPASS", "BANDPASS", "UNITY BP", "NOTCH", "PEAK", "LP 2POLE"};
static const char *const LW[] = {"SINE", "TRI", "SAW UP", "SQUARE", "RANDOM", "SAW DN", "EXP UP", "EXP DN"};
static const char *const LS[] = {"FREE", "4/1", "2/1", "1/1", "1/2", "1/3", "1/4", "1/6", "1/8", "1/12", "1/16", "1/32"};
static const char *const EXC[] = {"MALLET", "NOISE", "BOW"};

static const struct { const char *id, *name, *label; float def; int steps; } VD[NVP] = {
    {"engine", "Engine", "ENGINE", 0, 5}, {"wave", "Wave", "WAVE", 0, 6}, {"coarse", "Pitch", "PITCH", 40 / 127.f, 0}, {"fine", "Fine", "FINE", 63 / 127.f, 0}, {"pwm", "PWM", "PWM", 0, 0},
    {"r0", "Mod A", "", 0, 0}, {"r1", "Mod B", "", 0, 0}, {"r2", "Mod C", "", 0, 0}, {"r3", "Mod D", "", 0, 0}, {"r4", "Mod E", "", 0, 0}, {"r5", "Mod F", "", 0, 0}, {"r6", "Mod G", "", 0, 0},
    {"atk", "Attack", "ATTACK", 0, 0}, {"dec", "Decay", "DECAY", 60 / 127.f, 0}, {"dec2", "Decay Open", "DEC OPEN", 80 / 127.f, 0}, {"slope", "Slope", "SLOPE", 64 / 127.f, 0},
    {"clkw", "Click Sound", "CLICK", 1 / 13.f, 14}, {"clkv", "Click Level", "LEVEL", 0, 0}, {"clkf", "Click Pitch", "CLK PITCH", 40 / 127.f, 0},
    {"ftyp", "Filter Type", "TYPE", 0, 7}, {"ffrq", "Cutoff", "CUTOFF", 1, 0}, {"fres", "Resonance", "RESO", 0, 0}, {"fdrv", "Filter Drive", "F.DRIVE", 0, 0},
    {"lrate", "LFO Rate", "RATE", 30 / 127.f, 0}, {"lamt", "LFO Amount", "AMOUNT", 0, 0}, {"ldst", "LFO Target", "TARGET", 0, NLD}, {"lwav", "LFO Wave", "WAVE", 0, 8}, {"lsyn", "LFO Sync", "SYNC", 0, 12}, {"lrtg", "LFO Retrigger", "RETRIG", 0, 7}, {"loff", "LFO Phase", "PHASE", 0, 0},
    {"drive", "Drive", "DRIVE", 0, 0}, {"crush", "Crush", "CRUSH", 0, 0}, {"vol", "Level", "VOLUME", 100 / 127.f, 0}, {"pan", "Pan", "PAN", 0.5f, 0}, {"fx", "To FX", "TO FX", 0, 2}, {"rev", "Reverb", "REVERB", 0, 0}, {"velo", "Velocity", "VELOCITY", 1, 2}};
static const struct { const char *id, *name, *label; float def; int steps; } GD[NG] = {
    {"tempo", "Tempo", "TEMPO", (120.f - 40) / 200, 0}, {"swing", "Swing", "SWING", 0, 0}, {"main", "Main Level", "MAIN", 0.8f, 0}, {"morph", "Morph", "MORPH", 0, 0}, {"dj", "DJ Filter", "DJ FILTER", 0.5f, 0}, {"djres", "DJ Resonance", "RESO", 0.25f, 0}, {"crushall", "Crush All", "CRUSH", 0, 0},
    {"fxtype", "FX Type", "FX", 1, 5}, {"fxamt", "FX Amount", "AMOUNT", 0.35f, 0}, {"fx1", "FX Knob 1", "FX 1", 0.57f, 0}, {"fx2", "FX Knob 2", "FX 2", 0.5f, 0}, {"fx3", "FX Knob 3", "FX 3", 0.45f, 0}, {"fx4", "FX Knob 4", "FX 4", 0.45f, 0}, {"revsize", "Reverb Size", "REV SIZE", 0.4f, 0}, {"revtone", "Reverb Tone", "REV TONE", 0.45f, 0}};

const std::vector<Def> &defs()
{
    static const std::vector<Def> d = [] {
        std::vector<Def> o;
        static const int stock[NV] = {E_DRUM, E_DRUM, E_DRUM, E_SNARE, E_CYM, E_HAT};
        for (int v = 0; v < NV; ++v) {
            float def[NVP];
            for (int p = 0; p < NVP; ++p) def[p] = VD[p].def;
            engineDefaults(stock[v], def);
            if (v == 1) def[V_COARSE] = 47 / 127.f;
            if (v == 2) def[V_COARSE] = 54 / 127.f;
            for (int p = 0; p < NVP; ++p)
                o.push_back({"v" + std::to_string(v + 1) + "_" + VD[p].id, "V" + std::to_string(v + 1) + " " + VD[p].name, VD[p].label, def[p], VD[p].steps, v, p});
        }
        for (int g = 0; g < NG; ++g) o.push_back({GD[g].id, GD[g].name, GD[g].label, GD[g].def, GD[g].steps, -1, g});
        return o;
    }();
    return d;
}
static const char *const RL[NE][7] = {
    {"FM WAVE", "P.DECAY", "P.AMOUNT", "P.SLOPE", "FM AMT", "FM FREQ", "FM MODE"}, {"", "P.DECAY", "P.AMOUNT", "P.SLOPE", "NOISE", "NOISE HZ", "CLAP"},
    {"MOD1 WAVE", "MOD2 WAVE", "MOD2 HZ", "MOD2 AMT", "MOD1 AMT", "MOD1 HZ", "REPEAT"}, {"MOD1 WAVE", "MOD2 WAVE", "MOD2 HZ", "MOD2 AMT", "MOD1 AMT", "MOD1 HZ", ""},
    {"EXCITER", "DAMPING", "STRUCTURE", "BRIGHT", "STRIKE", "HARDNESS", "PARTIALS"}};
int stepsOf(int e, int p)
{
    if (p < V_R0 || p > V_R6) return VD[p].steps;
    switch (p - V_R0) {
    case 0: return e == E_MODAL ? 3 : (e == E_SNARE ? 0 : 6);
    case 1: return e == E_CYM || e == E_HAT ? 6 : 0;
    case 6: return e == E_DRUM ? 2 : (e == E_MODAL ? 4 : 9);
    default: return 0;
    }
}
const char *labelOf(int e, int p)
{
    if (p < 0) return "";
    if (p == V_ATK && false) return "";
    if (p == V_DEC2) return VD[p].label;
    if (e == E_MODAL && (p == V_WAVE || p == V_PWM)) return "";
    return p >= V_R0 && p <= V_R6 ? RL[e][p - V_R0] : VD[p].label;
}
static int choice(float v, int n) { return std::max(0, std::min(n - 1, (int)std::lround(v * (float)(n - 1)))); }
int engineIndex(float v) { return choice(v, NE); }
int toEngine(int e, int p, float v)
{
    const int n = stepsOf(e, p);
    if (n > 0) return choice(v, n);
    const int x = std::max(0, std::min(127, (int)std::lround(v * 127.0f)));
    return p == V_CRUSH ? 127 - x : x;             /* (turned up crushes more) */
}
float fromEngine(int e, int p, int x)
{
    const int n = stepsOf(e, p);
    if (n > 0) return n > 1 ? (float)std::max(0, std::min(n - 1, x)) / (float)(n - 1) : 0.0f;
    if (p == V_CRUSH) x = 127 - x;
    return (float)x / 127.0f;
}
double bpmOf(float v) { return 40.0 + 200.0 * (double)v; }
float bpmTo(double b) { return (float)std::max(0.0, std::min(1.0, (b - 40.0) / 200.0)); }
static std::string num(int x) { return std::to_string(x); }
std::string text(int e, int p, float v)
{
    const int x = toEngine(e, p, v);
    static const char *const N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (p >= V_R0 && p <= V_R6) {
        const int r = p - V_R0;
        if (r == 0) return e == E_MODAL ? EXC[x] : (e == E_SNARE ? "-" : WAVE[x]);
        if (r == 1 && (e == E_CYM || e == E_HAT)) return WAVE[x];
        if (r == 6) { static const char *const PT[] = {"8", "12", "16", "24"}; return e == E_DRUM ? (x ? "MIX" : "FM") : (e == E_MODAL ? PT[x] : (x ? num(x) + "X" : "OFF")); }
        if (r == 2 && e == E_MODAL) { static const char *const M[] = {"STRING", "BAR", "SKIN", "BELL"}; return std::string(M[std::min(3, x / 32)]) + " " + num(x); }
        return num(x);
    }
    switch (p) {
    case V_ENGINE: return ENGINE_NAME[x];
    case V_WAVE: return WAVE[x];
    case V_COARSE: return std::string(N[x % 12]) + num(x / 12 - 1);
    case V_FINE: { char b[16]; std::snprintf(b, sizeof b, "%+d", (int)std::lround((x - 63.5) / 63.5 * 50)); return b; }
    case V_CLKW: return CLK[x];
    case V_FTYP: return FT[x];
    case V_LWAV: return LW[x];
    case V_LSYN: return LS[x];
    case V_LRTG: return x ? "VOICE " + num(x) : "OFF";
    case V_LDST: { const int d = LFO_DST[x]; return d == -1 ? "OFF" : (d == -2 ? "DJ FILTER" : std::string(labelOf(e, d)[0] ? labelOf(e, d) : "-")); }
    case V_CRUSH: return num(127 - x);
    case V_PAN: return x == 63 || x == 64 ? "CENTER" : (x < 63 ? "L" + num(63 - x) : "R" + num(x - 64));
    case V_FX: case V_VELO: return x ? "ON" : "OFF";
    default: return num(x);
    }
}
std::string gtext(int g, float v, int fx)
{
    char b[32];
    switch (g) {
    case G_TEMPO: std::snprintf(b, sizeof b, "%.1f", bpmOf(v)); return b;
    case G_SWING: std::snprintf(b, sizeof b, "%d%%", (int)std::lround(50 + 25 * v)); return b;
    case G_DJ: { const int x = (int)std::lround(v * 200 - 100); return std::abs(x) < 3 ? "OFF" : (x < 0 ? "LP " + num(-x) : "HP " + num(x)); }
    case G_FXTYPE: return FX_NAME[choice(v, 5)];
    default: (void)fx; std::snprintf(b, sizeof b, "%d%%", (int)std::lround(v * 100)); return b;
    }
}
void engineDefaults(int e, float *vp)
{
    auto S = [&](int p, int x) { vp[p] = fromEngine(e, p, x); };
    vp[V_ENGINE] = (float)e / (float)(NE - 1);
    static const int R[NE][7] = {{0, 26, 60, 40, 0, 60, 0}, {0, 20, 40, 40, 84, 110, 0}, {3, 3, 96, 80, 96, 70, 0}, {3, 3, 96, 70, 90, 72, 0}, {0, 64, 45, 80, 30, 70, 2}};
    for (int r = 0; r < 7; ++r) S(V_R0 + r, R[e][r]);
    static const int C[NE] = {34, 56, 72, 78, 48}, D[NE] = {80, 62, 92, 28, 80}, W[NE] = {0, 1, 3, 3, 0}, F[NE] = {127, 78, 88, 98, 120}, T[NE] = {0, 1, 1, 1, 0};
    S(V_COARSE, C[e]); S(V_FINE, 63); S(V_WAVE, W[e]); S(V_ATK, 0); S(V_DEC, D[e]); S(V_DEC2, 62); S(V_FFRQ, F[e]); S(V_FTYP, T[e]); S(V_FRES, e == E_SNARE ? 16 : 0);
    S(V_CLKW, e == E_DRUM ? 1 : 2); S(V_CLKV, e == E_DRUM ? 20 : 0);
    S(V_VOL, e == E_DRUM ? 92 : (e == E_SNARE ? 74 : (e == E_CYM ? 52 : (e == E_HAT ? 92 : 127))));
}
int pageSets(int e, int pg) { return (pg == 3 && (e == E_CYM || e == E_HAT)) || pg == 6 || pg == 7 || (pg == 1) ? 2 : 1; }
const int *pageOf(int e, int pg, int set)
{
    static const int OSC[] = {V_WAVE, V_COARSE, V_FINE, V_PWM}, OSCM[] = {V_R1, V_R2, V_R3, V_R4}, AMP[] = {V_ATK, V_DEC, V_SLOPE, V_DRIVE}, AMP2[] = {V_DEC2, V_VELO, V_VOL, -1}, PIT[] = {V_COARSE, V_R1, V_R2, V_R3}, PITC[] = {V_COARSE, V_FINE, -1, -1},
                     FM[] = {V_R0, V_R4, V_R5, V_R6}, FMS[] = {V_R4, V_R5, V_R6, -1}, FMC[] = {V_R0, V_R4, V_R5, V_R6}, FMC2[] = {V_R1, V_R3, V_R2, -1}, FMM[] = {V_R0, V_R5, V_R6, -1}, CK[] = {V_CLKW, V_CLKV, V_CLKF, -1}, FL[] = {V_FTYP, V_FFRQ, V_FRES, V_FDRV},
                     LF[] = {V_LRATE, V_LAMT, V_LDST, V_LWAV}, LF2[] = {V_LSYN, V_LRTG, V_LOFF, -1}, MX[] = {V_PAN, V_CRUSH, V_FX, V_REV}, MX2[] = {V_VOL, V_DRIVE, V_VELO, -1};
    switch (pg) {
    case 0: return e == E_MODAL ? OSCM : OSC;
    case 1: return set ? AMP2 : AMP;
    case 2: return e == E_DRUM || e == E_SNARE ? PIT : PITC;
    case 3: return e == E_SNARE ? FMS : (e == E_MODAL ? FMM : (e == E_DRUM ? FM : (set ? FMC2 : FMC)));
    case 4: return CK;
    case 5: return FL;
    case 6: return set ? LF2 : LF;
    default: return set ? MX2 : MX;
    }
}
} // namespace hxp
