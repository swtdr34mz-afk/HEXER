/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* the kits with their patterns as a WAV (four bars each): render_demo out.wav */
#include "../dsp/HxKits.h"
#include <cstdio>
#include <cmath>
#include <vector>
using namespace hxp;
int main(int, char **a)
{
    std::vector<int16_t> o; const int sr = 48000;
    for (int k = 1; k < NKIT; ++k) {
        Core c; c.prepare(sr); std::vector<float> v; Pattern p; factoryKit(k, v, p); for (int i = 0; i < NP; ++i) c.setParam(i, v[(size_t)i]);
        const double bpm = bpmOf(v[(size_t)gi(G_TEMPO)]); double b = 0; float L[256], R[256]; double e = 0, pk = 0; long n = 0; const double end = 16;
        while (b < end + 4) { const double x = b + 256 * bpm / 60 / sr; if (b < end) c.sequence(p, b, x < end ? x : end, 0, 256, 0, v[(size_t)gi(G_SWING)]); c.process(L, R, nullptr, 256, bpm); for (int i = 0; i < 256; ++i) { o.push_back((int16_t)(L[i] * 32767)); o.push_back((int16_t)(R[i] * 32767)); e += L[i] * L[i]; pk = std::fmax(pk, std::fabs(L[i])); ++n; } b = x; }
        std::printf("%s: rms %.1f dB, peak %.2f\n", KIT_NAME[k], 10 * std::log10(e / n), pk);
    }
    FILE *f = std::fopen(a[1], "wb"); if (!f) return 1; const uint32_t d = (uint32_t)o.size() * 2, r = 36 + d, fm = 16, rate = sr, br = sr * 4; const uint16_t one = 1, two = 2, ba = 4, bits = 16;
    std::fwrite("RIFF", 1, 4, f); std::fwrite(&r, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f); std::fwrite(&fm, 4, 1, f); std::fwrite(&one, 2, 1, f); std::fwrite(&two, 2, 1, f); std::fwrite(&rate, 4, 1, f); std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bits, 2, 1, f); std::fwrite("data", 1, 4, f); std::fwrite(&d, 4, 1, f); std::fwrite(o.data(), 2, o.size(), f); std::fclose(f); return 0;
}
