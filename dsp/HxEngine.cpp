/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#include "HxEngine.h"
#include "HxPar.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace hxp
{
const char *const COND_NAME[NCOND] = {"ALWAYS", "FILL", "NOT FILL", "1:2", "2:2", "1:4", "4:4"};
void euclid(Track &t, int k, int len, int rot)
{
    len = std::max(1, std::min(NSTEP, len)); k = std::max(0, std::min(len, k));
    t.len = (uint8_t)len;
    for (int i = 0; i < len; ++i) { const int j = ((i - rot) % len + len) % len; t.s[i].on = k > 0 && (j * k) % len < k; }
}
Core::Core() { hx = hx_new(); hx_wavetables(hx, 1); evs.reserve(512); for (int i = 0; i < NP; ++i) val[i] = defs()[(size_t)i].def; for (auto &l : level) l = 0; for (auto &h : hits) h = 0; for (auto &s : scope) s = 0; prepare(48000); }
Core::~Core() { hx_free(hx); }
void Core::prepare(double r)
{
    rate = r > 8000 ? r : 48000; ratio = HX_RATE / rate;
    for (auto &x : ring) x.assign(RING, 0.0f);
    sinc.resize((size_t)((PH + 1) * 2 * HALF));
    const double fc = std::min(1.0, 1.0 / ratio) * 0.955;          /* (below the lower of the two Nyquists) */
    for (int p = 0; p <= PH; ++p) {
        double sum = 0;
        for (int k = 0; k < 2 * HALF; ++k) {
            const double x = (double)(k - HALF + 1) - (double)p / PH, w = x / HALF;
            const double s = std::fabs(x) < 1e-9 ? fc : std::sin(3.141592653589793 * fc * x) / (3.141592653589793 * x);
            const double win = std::fabs(w) >= 1 ? 0 : 0.42 + 0.5 * std::cos(3.141592653589793 * w) + 0.08 * std::cos(2 * 3.141592653589793 * w);
            sinc[(size_t)(p * 2 * HALF + k)] = (float)(s * win); sum += s * win;
        }
        for (int k = 0; k < 2 * HALF; ++k) sinc[(size_t)(p * 2 * HALF + k)] /= (float)sum;
    }
    hall.prepare((float)HX_RATE);
    for (int v = 0; v < NV; ++v) { sentEngine[v] = -1; sentDst[v] = -99; std::fill(sent[v], sent[v] + NVP, -1); std::fill(locked[v], locked[v] + NVP, false); }
    std::fill(sentG, sentG + NG, -1);
    evs.clear(); made = 0; readAt = 0; hostAt = 0; resting = true;
    hx_reset(hx); lim = 1; hallEnv = 0; scopeAt = -1;
}
void Core::panic()
{
    hx_reset(hx); hall.clear(); hallEnv = 0; evs.clear(); lim = 1; scopeAt = -1;
    for (auto &x : ring) std::fill(x.begin(), x.end(), 0.0f);
    for (int v = 0; v < NV; ++v) std::fill(locked[v], locked[v] + NVP, false);
}
void Core::hit(int t, int vel, int note, int pos, const Step *s)
{
    if (evs.size() >= 500 || t < 0 || t >= NT) return;
    Ev e; e.at = (int64_t)std::floor(hostAt + pos * ratio + 0.5) + HALF + HX_BLOCK;
    e.track = (uint8_t)t; e.vel = (uint8_t)std::max(1, std::min(127, vel)); e.note = (uint8_t)std::max(0, std::min(127, 63 + note)); e.nl = 0;
    if (s) for (auto &l : s->lock) if (l.p < NVP) e.l[e.nl++] = l;
    auto it = evs.end(); while (it != evs.begin() && (it - 1)->at > e.at) --it;
    evs.insert(it, e);
}
static uint32_t mix(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16); }
void Core::sequence(const Pattern &p, double a, double b, int from, int n, double anchor, float swing)
{
    if (b <= a || n <= 0) return;
    const double spb = n / (b - a);
    const uint32_t mu = mutes.load(); const bool fl = fill.load();
    for (int t = 0; t < NT; ++t) {
        const Track &tr = p.t[t];
        if ((mu >> t) & 1) continue;
        const long k0 = (long)std::floor((a - anchor) * 4) - 1, k1 = (long)std::ceil((b - anchor) * 4) + 1;
        for (long k = std::max(0L, k0); k <= k1; ++k) {
            const Step &s = tr.s[k % tr.len];
            if (!s.on) continue;
            const long pass = k / tr.len;
            if ((s.cond == C_FILL && !fl) || (s.cond == C_NOFILL && fl) || (s.cond == C_1_2 && pass % 2 != 0) || (s.cond == C_2_2 && pass % 2 != 1) || (s.cond == C_1_4 && pass % 4 != 0) || (s.cond == C_4_4 && pass % 4 != 3)) continue;
            if (s.prob < 100 && (int)(mix((uint32_t)k * 2654435761u + (uint32_t)t * 7919u + (uint32_t)(int64_t)(anchor * 4)) % 100) >= s.prob) continue;
            double at = anchor + (double)k * 0.25 + s.micro * (0.25 / 24) + ((k & 1) ? swing * 0.125 : 0);
            if (at < anchor) at = anchor;
            const int rep = std::max<int>(1, s.rep);
            for (int j = 0; j < rep; ++j) {
                const double x = at + j * 0.25 / rep;
                if (x < a - 1e-9 || x >= b - 1e-9) continue;
                hit(t, (int)(s.vel * (rep > 1 ? 1.0f - 0.35f * (float)j / (float)rep : 1.0f)), s.note, from + std::max(0, std::min(n - 1, (int)((x - a) * spb))), &s);
            }
        }
    }
}
/* what a voice sounds like now: its knobs, morphed toward the second kit, a step's locks over them */
void Core::push(int v)
{
    const float m = morphB && morphB->size() == (size_t)NP ? val[gi(G_MORPH)] : 0.0f;
    const int e = engineIndex(val[vi(v, V_ENGINE)]);
    if (e != sentEngine[v]) {
        hx_set_engine(hx, v, e); sentEngine[v] = e; sentDst[v] = -99;
        std::fill(sent[v], sent[v] + NVP, -1);
        hx_param(hx, HXP_LFO_VELMOD(v), 0);
        hx_velocity_target(hx, v, 0);
    }
    const bool sameE = m > 0 && engineIndex((*morphB)[(size_t)vi(v, V_ENGINE)]) == e;
    for (int p = V_WAVE; p < NVP; ++p) {
        float x = val[vi(v, p)];
        if (m > 0 && stepsOf(e, p) == 0 && (sameE || p < V_R0 || p > V_R6)) x += ((*morphB)[(size_t)vi(v, p)] - x) * m;
        if (locked[v][p]) x = lockV[v][p];
        int q = toEngine(e, p, x);
        if (p == V_LDST) {
            const int d = LFO_DST[q], par = d == -1 ? 0 : (d == -2 ? hx_param_count() : hxPar(v, d));
            if (par != sentDst[v]) { hx_lfo_target(hx, v, par); sentDst[v] = par; }
            continue;
        }
        if (p == V_REV || (p == V_DEC2 && v != NV - 1)) continue;
        if (p == V_FX) q = q ? 6 : 0;
        if (q == sent[v][p]) continue;
        const int par = hxPar(v, p);
        sent[v][p] = q;
        if (par > 0) hx_param(hx, par, q);
    }
}
void Core::block(bool voices)
{
    /* the hits of the coming 64 samples; their locks (or the end of the last ones) first */
    size_t ne = 0;
    while (ne < evs.size() && evs[ne].at < made + HX_BLOCK) ++ne;
    for (size_t i = 0; i < ne; ++i) {
        const int v = std::min<int>(evs[i].track, NV - 1);
        std::fill(locked[v], locked[v] + NVP, false);
        for (int k = 0; k < evs[i].nl; ++k) { locked[v][evs[i].l[k].p] = true; lockV[v][evs[i].l[k].p] = evs[i].l[k].v; }
    }
    float *o[CH]; const size_t w = (size_t)(made & (RING - 1));
    for (int c = 0; c < CH; ++c) o[c] = ring[c].data() + w;
    if (ne == 0 && resting) { for (int c = 0; c < CH; ++c) std::memset(o[c], 0, sizeof(float) * HX_BLOCK); for (auto &l : level) l = 0; made += HX_BLOCK; return; }
    for (int v = 0; v < NV; ++v) push(v);
    const int fx = std::max(0, std::min(4, (int)std::lround(val[gi(G_FXTYPE)] * 4)));
    auto G = [&](int g, int par, int x) { if (sentG[g] != x) { sentG[g] = x; hx_param(hx, par, x); } };
    G(G_FXTYPE, HXP_FX_TYPE, fx); G(G_FXAMT, HXP_FX_DRYWET, (int)std::lround(val[gi(G_FXAMT)] * 100));
    for (int i = 0; i < 4; ++i) G(G_FX1 + i, HXP_FX_P1 + i, (int)std::lround(val[gi(G_FX1 + i)] * 127));
    G(G_CRUSH, HXP_DECIM_ALL, 127 - (int)std::lround(val[gi(G_CRUSH)] * 118));
    const int dj = std::max(0, std::min(127, (int)std::lround(val[gi(G_DJ)] * 126)));
    hx_dj(hx, dj, (int)std::lround(val[gi(G_DJRES)] * 110));
    hx_bpm(hx, (float)curBpm);
    for (size_t i = 0; i < ne; ++i) {
        const Ev &e = evs[i]; hx_hit(hx, e.track, e.vel, e.note, (int)std::max<int64_t>(0, e.at - made)); hits[e.track]++;
        if (std::min<int>(e.track, NV - 1) == scopeVoice.load()) { scopeAt = 0; scopePk = 0; }
    }
    evs.erase(evs.begin(), evs.begin() + (long)ne);
    float *vp[2 * NV]; for (int c = 0; c < 2 * NV; ++c) vp[c] = o[2 + c];
    hx_render(hx, o[0], o[1], vp);
    (void)voices;
    /* the reverb: from every voice's send; no lows into it */
    const float t60 = 0.25f + 4.2f * val[gi(G_REVSIZE)] * val[gi(G_REVSIZE)] + 0.6f * val[gi(G_REVSIZE)], damp = 1400.0f * std::pow(6.5f, val[gi(G_REVTONE)]), size = 0.55f + 0.85f * val[gi(G_REVSIZE)];
    float send[HX_BLOCK] = {}; float any = 0;
    for (int v = 0; v < NV; ++v) {
        float pk = 0; for (int i = 0; i < HX_BLOCK; ++i) pk = std::max(pk, std::max(std::fabs(vp[2 * v][i]), std::fabs(vp[2 * v + 1][i])));
        level[v] = std::max(pk, level[v].load() * 0.985f);
        const float x = locked[v][V_REV] ? lockV[v][V_REV] : val[vi(v, V_REV)], s = 0.55f * x * x;
        if (s > 0 && pk > 0) for (int i = 0; i < HX_BLOCK; ++i) { send[i] += s * (vp[2 * v][i] + vp[2 * v + 1][i]); }
    }
    for (float x : send) any = std::max(any, std::fabs(x));
    hallEnv = std::max(any, hallEnv * 0.995f);
    const bool hallOn = hallEnv > 1e-5f || any > 0;
    if (hallOn) { for (int i = 0; i < HX_BLOCK; ++i) { revHp += 0.026f * (send[i] - revHp); float l, r; hall.run(send[i] - revHp, t60, damp, l, r, size, 0.012f); hallEnv = std::max(hallEnv, 0.5f * std::max(std::fabs(l), std::fabs(r))); o[0][i] += l; o[1][i] += r; } hall.flush(); }
    const int sv = scopeVoice.load();
    if (scopeAt >= 0) for (int i = 0; i < HX_BLOCK && scopeAt < NW * 40; ++i, ++scopeAt) { const float x = vp[2 * sv][i] + vp[2 * sv + 1][i]; if (std::fabs(x) > std::fabs(scopePk)) scopePk = x; if (scopeAt % 40 == 39) { scope[scopeAt / 40] = scopePk; scopePk = 0; scopeLen = scopeAt / 40 + 1; } }
    /* MAIN and the ear guard: no broken numbers, no DC, shrill highs held back, peaks at -3 dBFS */
    const float mg = 2.0f * val[gi(G_MAIN)] * val[gi(G_MAIN)]; if (mainG < 0) mainG = mg;
    const float dm = (mg - mainG) / HX_BLOCK; float mpk = 0; bool bad = false;
    for (int i = 0; i < HX_BLOCK; ++i) {
        mainG += dm; float y[2];
        for (int c = 0; c < 2; ++c) {
            const float x = o[c][i] * mainG; if (!(std::fabs(x) < 1e6f)) { bad = true; y[c] = 0; continue; }
            dcy[c] = x - dcx[c] + 0.9993f * dcy[c]; dcx[c] = x; hpS[c] += 0.51f * (dcy[c] - hpS[c]); y[c] = dcy[c];
        }
        const float hi = std::max(std::fabs(y[0] - hpS[0]), std::fabs(y[1] - hpS[1])); hiEnv += (hi > hiEnv ? 0.02f : 0.0006f) * (hi - hiEnv);
        if (hiEnv > 0.22f) { const float g = 0.22f / hiEnv; for (int c = 0; c < 2; ++c) y[c] = hpS[c] + g * (y[c] - hpS[c]); }
        const float pk = std::max(std::fabs(y[0]), std::fabs(y[1])); if (pk * lim > 0.7079f) lim = 0.7079f / pk; else lim += (1 - lim) * 0.0004f;
        o[0][i] = y[0] * lim; o[1][i] = y[1] * lim; mpk = std::max(mpk, pk * lim);
    }
    if (bad) { panic(); }
    level[NV] = std::max(mpk, level[NV].load() * 0.985f);
    made += HX_BLOCK;
    resting = hx_silent(hx) && !hallOn && mpk < 1e-5f;
}
void Core::process(float *L, float *R, float *const *vout, int n, double bpm)
{
    curBpm = bpm;
   
    for (int i = 0; i < n; ++i) {
        const int64_t c = (int64_t)std::floor(readAt); const float f = (float)(readAt - (double)c) * PH; const int p = std::min(PH - 1, (int)f); const float g = f - (float)p;
        while (made < c + HALF + 1) block(vout != nullptr);
        const float *a = &sinc[(size_t)(p * 2 * HALF)], *b = a + 2 * HALF; float h[2 * HALF]; for (int k = 0; k < 2 * HALF; ++k) h[k] = a[k] + g * (b[k] - a[k]);
        auto rd = [&](const std::vector<float> &x) { float s = 0; const int64_t q = c - HALF + 1; for (int k = 0; k < 2 * HALF; ++k) s += h[k] * x[(size_t)((q + k) & (RING - 1))]; return s; };
        L[i] = std::max(-0.7079f, std::min(0.7079f, rd(ring[0]))); R[i] = std::max(-0.7079f, std::min(0.7079f, rd(ring[1])));   /* (what the filter overshoots) */
        if (vout) for (int k = 0; k < 2 * NV; ++k) if (vout[k]) vout[k][i] = rd(ring[2 + k]);
        readAt += ratio;
    }
    hostAt += n * ratio;
}
} // namespace hxp
