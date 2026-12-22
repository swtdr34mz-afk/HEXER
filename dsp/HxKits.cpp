/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#include "HxKits.h"
#include <cstring>
namespace hxp
{
const char *const KIT_NAME[NKIT] = {"INIT", "SIG GIFTKUECHE", "SIG ALRAUNE", "SIG NACHTMAHR"};
namespace {
struct K {
    std::vector<float> &v; Pattern &p;
    void eng(int t, int e) { engineDefaults(e, &v[(size_t)vi(t, 0)]); }
    void s(int t, std::initializer_list<std::pair<int, int>> l) { const int e = engineIndex(v[(size_t)vi(t, V_ENGINE)]); for (auto &x : l) v[(size_t)vi(t, x.first)] = fromEngine(e, x.first, x.second); }
    void g(int i, float x) { v[(size_t)gi(i)] = x; }
    /* 1-9: a velocity, '.': nothing */
    void row(int t, const char *r) { const int n = (int)std::strlen(r); p.t[t].len = (uint8_t)n; for (int i = 0; i < n; ++i) if (r[i] != '.') { p.t[t].s[i].on = 1; p.t[t].s[i].vel = (uint8_t)((r[i] - '0') * 14); } }
    Step &st(int t, int i) { return p.t[t].s[i]; }
};
}
void factoryKit(int k, std::vector<float> &v, Pattern &p)
{
    v.resize((size_t)NP); for (int i = 0; i < NP; ++i) v[(size_t)i] = defs()[(size_t)i].def;
    p = Pattern(); K a{v, p};
    if (k == 1) {   /* GIFTKUECHE: a warm four to the floor, a mallet line answering itself out of the delay */
        a.s(0, {{V_COARSE, 33}, {V_DEC, 78}, {V_R1, 34}, {V_R2, 62}, {V_DRIVE, 34}, {V_VOL, 92}});
        a.eng(1, E_MODAL); a.s(1, {{V_COARSE, 51}, {V_R1, 70}, {V_R2, 38}, {V_R3, 58}, {V_R4, 26}, {V_R5, 52}, {V_FX, 1}, {V_REV, 62}, {V_PAN, 48}, {V_VOL, 120}, {V_LRATE, 12}, {V_LAMT, 16}, {V_LDST, 5}});
        a.s(2, {{V_COARSE, 57}, {V_DEC, 56}, {V_R1, 18}, {V_R2, 26}, {V_VOL, 58}, {V_PAN, 84}, {V_REV, 46}});
        a.s(3, {{V_COARSE, 58}, {V_R4, 112}, {V_R6, 4}, {V_ATK, 14}, {V_DEC, 56}, {V_FTYP, 2}, {V_FFRQ, 70}, {V_FRES, 20}, {V_REV, 52}, {V_VOL, 88}});
        a.s(4, {{V_DEC, 74}, {V_FFRQ, 96}, {V_VOL, 26}, {V_PAN, 40}, {V_REV, 40}}); a.s(5, {{V_DEC, 24}, {V_DEC2, 56}, {V_VOL, 78}, {V_PAN, 72}});
        a.g(G_TEMPO, bpmTo(124)); a.g(G_SWING, 0.16f); a.g(G_FXTYPE, 1); a.g(G_FXAMT, 0.38f); a.g(G_FX1, 0.58f); a.g(G_FX4, 0.42f); a.g(G_REVSIZE, 0.46f);
        a.row(0, "9...9...9...9..."); a.row(1, "7..5..6...7..4..8..5..6...4.6..."); a.row(2, "......5.......4."); a.row(3, "....8.......8..."); a.row(5, "5.4.5.4.5.4.5.44"); a.row(6, "..7...7...7...7."); a.row(4, "7...............................");
        const int n[32] = {0, 0, 0, 7, 0, 0, 3, 0, 0, 0, 10, 0, 0, 7, 0, 0, 0, 0, 0, 5, 0, 0, 3, 0, 0, 0, -2, 0, 3, 0, 0, 0}; for (int i = 0; i < 32; ++i) a.st(1, i).note = (int8_t)n[i];
        a.st(1, 10).set(V_R2, 0.62f); a.st(1, 26).set(V_R1, 0.72f); a.st(5, 15).rep = 2; a.st(5, 15).prob = 60;
    } else if (k == 2) {   /* ALRAUNE: half-time, a long low kick, bells in the wood and a dusty snare */
        a.s(0, {{V_COARSE, 30}, {V_DEC, 98}, {V_R1, 30}, {V_R2, 46}, {V_SLOPE, 54}, {V_DRIVE, 48}, {V_VOL, 88}});
        a.eng(1, E_MODAL); a.s(1, {{V_COARSE, 63}, {V_R1, 88}, {V_R2, 104}, {V_R3, 62}, {V_R4, 44}, {V_R5, 40}, {V_R6, 3}, {V_DEC, 100}, {V_REV, 78}, {V_FX, 1}, {V_PAN, 78}, {V_VOL, 104}});
        a.eng(2, E_MODAL); a.s(2, {{V_COARSE, 39}, {V_R1, 60}, {V_R2, 78}, {V_R3, 40}, {V_R4, 70}, {V_REV, 44}, {V_PAN, 46}, {V_VOL, 118}});
        a.s(3, {{V_COARSE, 50}, {V_R4, 74}, {V_R5, 84}, {V_DEC, 70}, {V_FTYP, 0}, {V_FFRQ, 104}, {V_CLKW, 11}, {V_CLKV, 60}, {V_CRUSH, 80}, {V_REV, 56}, {V_VOL, 92}});
        a.s(5, {{V_DEC, 26}, {V_DEC2, 64}, {V_FFRQ, 104}, {V_VOL, 58}, {V_PAN, 76}, {V_CRUSH, 86}}); a.s(4, {{V_VOL, 22}, {V_REV, 60}});
        a.g(G_TEMPO, bpmTo(84)); a.g(G_SWING, 0.34f); a.g(G_FXTYPE, 1); a.g(G_FXAMT, 0.34f); a.g(G_FX1, 0.70f); a.g(G_FX4, 0.48f); a.g(G_REVSIZE, 0.62f); a.g(G_REVTONE, 0.36f);
        a.row(0, "9.....5..9......9.....5.89......"); a.row(1, "7.....5...6.....7.....4...6..5.."); a.row(2, "...5..6....4..5."); a.row(3, "....9.......9..3"); a.row(5, "6.446.4.6.446.44"); a.row(6, "..............6.");
        const int n[32] = {0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 0, 8, 0, 0, 5, 0, 0}; for (int i = 0; i < 32; ++i) a.st(1, i).note = (int8_t)n[i];
        a.st(2, 11).note = -5; a.st(2, 14).note = 3; a.st(5, 3).rep = 3; a.st(3, 15).prob = 55; a.st(5, 7).micro = 0;
    } else if (k == 3) {   /* NACHTMAHR: driving, driven, metal - with a kick that ducks out of nobody's way */
        a.s(0, {{V_COARSE, 32}, {V_DEC, 84}, {V_R1, 38}, {V_R2, 66}, {V_DRIVE, 88}, {V_CLKW, 10}, {V_CLKV, 40}, {V_VOL, 78}});
        a.s(1, {{V_COARSE, 44}, {V_WAVE, 0}, {V_R0, 1}, {V_R4, 58}, {V_R5, 61}, {V_DEC, 50}, {V_R2, 18}, {V_DRIVE, 40}, {V_FX, 1}, {V_VOL, 66}, {V_PAN, 52}, {V_LRATE, 18}, {V_LAMT, 40}, {V_LDST, 7}});
        a.eng(2, E_CYM); a.s(2, {{V_COARSE, 58}, {V_R1, 0}, {V_R2, 82}, {V_R3, 50}, {V_R4, 88}, {V_R5, 77}, {V_DEC, 58}, {V_FTYP, 2}, {V_FFRQ, 84}, {V_FRES, 40}, {V_VOL, 58}, {V_PAN, 82}, {V_REV, 50}});
        a.s(3, {{V_COARSE, 60}, {V_R4, 104}, {V_R6, 3}, {V_ATK, 12}, {V_DEC, 60}, {V_DRIVE, 40}, {V_REV, 66}, {V_VOL, 72}});
        a.s(4, {{V_DEC, 84}, {V_FFRQ, 100}, {V_VOL, 24}, {V_PAN, 70}}); a.s(5, {{V_DEC, 22}, {V_DEC2, 58}, {V_VOL, 80}, {V_DRIVE, 30}, {V_PAN, 58}});
        a.g(G_TEMPO, bpmTo(138)); a.g(G_FXTYPE, 1); a.g(G_FXAMT, 0.30f); a.g(G_FX1, 0.48f); a.g(G_FX4, 0.40f); a.g(G_REVSIZE, 0.38f);
        a.row(0, "9...9...9...9..."); a.row(1, "..7..7.5..7..76."); a.row(2, "...6......6....."); a.row(3, "............7..."); a.row(4, "..4...4...4...4."); a.row(5, "4454445444544454"); a.row(6, "..8...8...8...8.");
        a.st(1, 13).note = 3; a.st(1, 14).note = -4; a.st(1, 5).set(V_R4, 0.75f); a.st(5, 15).rep = 3; a.st(5, 15).cond = C_4_4; a.st(3, 12).cond = C_2_2;
    } else {
        a.row(0, "................"); for (auto &t : p.t) t.len = 16;
    }
}
} // namespace hxp
