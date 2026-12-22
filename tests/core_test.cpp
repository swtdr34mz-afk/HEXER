/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* the core without JUCE: where hits land at every rate, the sequencer without a lost or doubled step, locks, the ear guard */
#include "../dsp/HxEngine.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <ctime>
using namespace hxp;
static int bad = 0, all = 0;
#define CHECK(c, ...) do { ++all; if (!(c)) { ++bad; std::printf("FAIL " __VA_ARGS__); std::printf("\n"); } } while (0)
int main()
{
    for (double sr : {44100.0, 48000.0, 88200.0, 96000.0, 192000.0}) for (int bs : {17, 64, 512, 1024}) {
        Core c; c.prepare(sr); std::vector<float> o; const int at = 3000, n = (int)(sr * 0.25);
        c.setParam(vi(0, V_CLKV), 0.6f);
        for (int i = 0; i < n; i += bs) { const int m = std::min(bs, n - i); if (at >= i && at < i + m) c.hit(0, 127, 0, at - i); std::vector<float> l((size_t)m), r((size_t)m); c.process(l.data(), r.data(), nullptr, m, 120); o.insert(o.end(), l.begin(), l.end()); }
        float pk = 0; for (float x : o) pk = std::max(pk, std::fabs(x)); int f = 0; while (f < (int)o.size() && std::fabs(o[(size_t)f]) < pk * 0.1f) ++f;
        CHECK(std::abs(f - at - c.latency()) <= (int)(sr / 4000) + 4, "hit at %d not %d + %d (sr %.0f, bs %d)", f, at, c.latency(), sr, bs); CHECK(pk > 0.05f && pk < 0.72f, "peak %f", pk);
    }
    {   /* every step once, whatever the blocks and the tempo */
        for (double bpm : {61.7, 120.0, 173.3}) for (int bs : {32, 441, 2048}) {
            Core c; c.prepare(48000); Pattern p; for (int t = 0; t < NT; ++t) for (int s = 0; s < 16; ++s) { p.t[t].s[s].on = 1; p.t[t].s[s].micro = (int8_t)((s * 7) % 23 - 11); } p.t[2].s[3].rep = 4; p.t[1].len = 5;
            double b = 0; std::vector<float> l((size_t)bs), r((size_t)bs); const int bars = 4; while (b < bars * 4 - 0.13) { const double e = std::min(b + bs * bpm / 60 / 48000, bars * 4 - 0.13); c.sequence(p, b, e, 0, bs, 0, 0.5f); c.process(l.data(), r.data(), nullptr, bs, bpm); b = e; }
            for (int i = 0; i < 40; ++i) c.process(l.data(), r.data(), nullptr, bs, bpm);
            CHECK(c.hits[0] == 64 && c.hits[1] == 63 && c.hits[2] == 64 + 12, "steps: %u %u %u (bpm %.1f bs %d)", c.hits[0].load(), c.hits[1].load(), c.hits[2].load(), bpm, bs);
        }
    }
    {   /* a lock changes its step only */
        auto en = [](bool lk) { Core c; c.prepare(48000); Step s; if (lk) s.set(V_VOL, 0.0f); std::vector<float> l(4800), r(4800); c.hit(0, 100, 0, 0, &s); c.process(l.data(), r.data(), nullptr, 4800, 120); double a = 0; for (float x : l) a += x * x; c.hit(0, 100, 0, 0); c.process(l.data(), r.data(), nullptr, 4800, 120); double b = 0; for (float x : l) b += x * x; return std::make_pair(a, b); };
        auto x = en(false), y = en(true); CHECK(y.first < x.first * 0.02, "lock: %g %g", y.first, x.first); CHECK(y.second > x.second * 0.5, "after the lock: %g %g", y.second, x.second);
    }
    {   /* anything goes: finite and never above -3 dBFS (and a hair for the resampler) */
        std::srand(7); Core c; c.prepare(48000); float pk = 0; bool fin = true; std::vector<float> l(256), r(256); for (int k = 0; k < 600; ++k) { for (int i = 0; i < NP; ++i) c.setParam(i, (float)std::rand() / (float)RAND_MAX); for (int b = 0; b < 40; ++b) { if (b % 4 == 0) c.hit(std::rand() % 7, 1 + std::rand() % 127, std::rand() % 49 - 24, std::rand() % 256); c.process(l.data(), r.data(), nullptr, 256, 60 + std::rand() % 140); for (float x : l) { fin = fin && std::isfinite(x); pk = std::max(pk, std::fabs(x)); } } }
        CHECK(fin, "not finite"); CHECK(pk <= 0.7081f, "guard: %f", pk); std::printf("random: peak %.3f\n", pk);
    }
    {   /* every engine sounds on every voice; silence costs nothing */
        for (int v = 0; v < NV; ++v) for (int e = 0; e < NE; ++e) { Core c; c.prepare(48000); float vp[NVP]; for (int p = 0; p < NVP; ++p) vp[p] = defs()[(size_t)vi(v, p)].def; engineDefaults(e, vp); for (int p = 0; p < NVP; ++p) c.setParam(vi(v, p), vp[p]); std::vector<float> l(9600), r(9600); c.hit(v, 110, 0, 0); c.process(l.data(), r.data(), nullptr, 9600, 120); float pk = 0; for (float x : l) pk = std::max(pk, std::fabs(x)); CHECK(pk > 0.03f, "engine %d on voice %d: %f", e, v, pk); if (v == 0) std::printf("%s %.2f  ", ENGINE_NAME[e], pk); }
        Core c; c.prepare(48000); std::vector<float> l(512), r(512); c.setParam(vi(3, V_REV), 0.7f); c.hit(3, 110, 0, 0); for (int i = 0; i < 1200; ++i) c.process(l.data(), r.data(), nullptr, 512, 120); float q = 0; for (float x : l) q = std::max(q, std::fabs(x)); CHECK(q == 0.0f, "not silent after 12 s: %g", q);
        auto t0 = std::clock(); for (int i = 0; i < 9375; ++i) c.process(l.data(), r.data(), nullptr, 512, 120); const double idle = double(std::clock() - t0) / CLOCKS_PER_SEC; t0 = std::clock(); for (int i = 0; i < 9375; ++i) { if (i % 12 == 0) for (int t = 0; t < 7; ++t) c.hit(t, 100, 0, 0); c.process(l.data(), r.data(), nullptr, 512, 120); } std::printf("\ncpu: idle %.2f %%, busy %.2f %%\n", idle, double(std::clock() - t0) / CLOCKS_PER_SEC); }
    std::printf("%d of %d ok\n", all - bad, all); return bad != 0;
}
