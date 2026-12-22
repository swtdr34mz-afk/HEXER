/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* HEXER without JUCE: the drum engine (lxr/host/hx_engine.h) at its own rate, the reverb, the ear guard, the way to
 * the host's rate, and the sequencer. The latency is constant (latency()): a hit sits exactly where it was asked for. */
#pragma once
#include "HxParams.h"
#include "hx_engine.h"
#include "../common/swtd_hall.h"
#include <atomic>
#include <cstdint>
#include <vector>

namespace hxp
{
constexpr int NSTEP = 64, NLOCK = 8, NPAT = 32;
enum Cond : uint8_t { C_ALWAYS, C_FILL, C_NOFILL, C_1_2, C_2_2, C_1_4, C_4_4, NCOND };
extern const char *const COND_NAME[NCOND];
struct Lock { uint8_t p = 255; float v = 0; };
struct Step {
    uint8_t on = 0, vel = 100, prob = 100, rep = 1, cond = C_ALWAYS;
    int8_t note = 0, micro = 0;          /* semitones; 1/24 steps */
    Lock lock[NLOCK];
    bool locked() const { for (auto &l : lock) if (l.p != 255) return true; return false; }
    const Lock *find(int p) const { for (auto &l : lock) if (l.p == p) return &l; return nullptr; }
    void set(int p, float v) { for (auto &l : lock) if (l.p == p) { l.v = v; return; } for (auto &l : lock) if (l.p == 255) { l.p = (uint8_t)p; l.v = v; return; } }
    void drop(int p) { for (auto &l : lock) if (l.p == p) l.p = 255; }
};
struct Track { Step s[NSTEP]; uint8_t len = 16; };
struct Pattern {
    Track t[NT];
    int length() const { int n = 1; for (auto &x : t) n = x.len > n ? x.len : n; return n; }
    bool empty() const { for (auto &x : t) for (auto &s : x.s) if (s.on) return false; return true; }
};
void euclid(Track &t, int pulses, int len, int rot);

class Core
{
public:
    Core();
    ~Core();
    void prepare(double rate);
    int latency() const { return (int)std::lround((HX_BLOCK + HALF) / ratio); }
    void setParam(int i, float v) { val[i] = v; }
    void setMorph(const std::vector<float> *kitB) { morphB = kitB; }
    /* the sequencer: play the pattern from beat a to b over n samples; anchor: the beat of its step 1 */
    void sequence(const Pattern &p, double a, double b, int from, int n, double anchor, float swing);
    void hit(int track, int vel, int note, int pos, const Step *s = nullptr);    /* pos: a sample of the coming block */
    /* out: L, R and (may be null) the six voices' stereo pairs */
    void process(float *L, float *R, float *const *vout, int n, double bpm);
    void panic();
    std::atomic<uint32_t> mutes{0};
    std::atomic<bool> fill{false};
    std::atomic<float> level[NV + 1];
    std::atomic<uint32_t> hits[NT];              /* counts, for the panel's lights */
    /* the last hit of a voice, 540 points of its first half second (the display's ring) */
    static constexpr int NW = 540;
    std::atomic<int> scopeVoice{0};
    std::atomic<float> scope[NW];
    std::atomic<int> scopeLen{0};

private:
    static constexpr int HALF = 16, PH = 256, CH = 2 + 2 * NV, RING = 4096;
    struct Ev { int64_t at; uint8_t track, vel, note; uint8_t nl; Lock l[NLOCK]; };
    void block(bool voices);
    void push(int v);
    HxState *hx = nullptr;
    double rate = 48000, ratio = 1;
    float val[NP] = {};
    const std::vector<float> *morphB = nullptr;
    int sent[NV][NVP], sentEngine[NV], sentG[NG], sentDst[NV];
    float lockV[NV][NVP]; bool locked[NV][NVP] = {};
    std::vector<Ev> evs;
    std::vector<float> ring[CH];
    std::vector<float> sinc;
    int64_t made = 0;                             /* the engine's samples so far */
    double readAt = 0;                            /* where the host reads, in the engine's samples */
    double hostAt = 0;                            /* the coming block's first sample, in the engine's samples */
    swtd::Hall hall;
    float hallEnv = 0, lim = 1, dcx[2] = {}, dcy[2] = {}, hpS[2] = {}, hiEnv = 0, mainG = -1, revHp = 0;
    double curBpm = 120;
    int scopeAt = -1; float scopePk = 0;
    bool resting = true;
};
} // namespace hxp
