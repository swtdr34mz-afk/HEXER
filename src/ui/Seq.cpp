/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* SEQ: the seven tracks of the pattern, sixteen steps at a time, and a lane for one detail of the selected track's steps */
#include "Views.h"
using namespace juce;
using namespace hxp;
namespace ui
{
namespace {
float density(Graphics &g) { return jmax(0.4f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 8.0f) / 8.0f); }
struct Seq : Component, Timer {
    Shared &sh; HexerProcessor &pr; Image bg; float bgS = 0; int lane = 0, sig = 0, dragMode = -1, dragT = 0, last = -1; bool was = false; Pattern p; float lenY = 0; int len0 = 0;
    static constexpr float GX = 214, CW = 74.6f, RY = 78, RH = 58, LY = 548, LH = 212;
    const char *LN[5] = {"VELOCITY", "CHANCE", "REPEATS", "NOTE", "EARLY / LATE"};
    explicit Seq(Shared &s) : sh(s), pr(s.proc) { startTimerHz(30); }
    static Rectangle<float> cell(int t, int i) { return {GX + (float)i * CW + (float)(i / 4) * 5, RY + (float)t * RH, CW - 6, RH - 8}; }
    static Rectangle<float> name(int t) { return {58, RY + (float)t * RH, 96, RH - 8}; }
    static Rectangle<float> lens(int t) { return {158, RY + (float)t * RH, 48, RH - 8}; }
    static Rectangle<float> tab(int i) { return {58, LY + (float)i * 43, 148, 38}; }
    static Rectangle<float> barB(int i) { return {1080 + (float)i * 88, 30, 82, 30}; }
    static Rectangle<float> laneR(int i) { auto c = cell(0, i); return {c.getX(), LY, c.getWidth(), LH}; }
    float laneV(const Step &s) const { switch (lane) { case 0: return (float)s.vel / 127; case 1: return (float)s.prob / 100; case 2: return (float)s.rep / 8; case 3: return ((float)s.note + 24) / 48; default: return ((float)s.micro + 11) / 22; } }
    void setLane(Step &s, float v) const { v = jlimit(0.0f, 1.0f, v); switch (lane) { case 0: s.vel = (uint8)jmax(1, roundToInt(v * 127)); break; case 1: s.prob = (uint8)jmax(5, roundToInt(v * 20) * 5); break; case 2: s.rep = (uint8)jlimit(1, 8, roundToInt(v * 8)); break; case 3: s.note = (int8)roundToInt(v * 48 - 24); break; default: s.micro = (int8)roundToInt(v * 22 - 11); } }
    String laneT(const Step &s) const { switch (lane) { case 0: return String((int)s.vel); case 1: return String((int)s.prob) + "%"; case 2: return String((int)s.rep) + "X"; case 3: return (s.note > 0 ? "+" : "") + String((int)s.note); default: return (s.micro > 0 ? "+" : "") + String((int)s.micro); } }
    void timerCallback() override
    {
        if (!isVisible()) return; p = pr.current(); bool f = pr.playing(); for (int t = 0; t < NT; ++t) { const uint32_t h = pr.core.hits[t].load(); if (h != sh.seen[(size_t)t]) { sh.seen[(size_t)t] = h; sh.flash[(size_t)t] = 1; } sh.flash[(size_t)t] *= 0.8f; f = f || sh.flash[(size_t)t] > 0.03f; }
        const int s = pr.version.load() * 7 + pr.cur.load() * 3 + sh.bar * 1000 + pr.sel.load() * 77 + lane * 5001 + sh.hold * 31 + (int)pr.core.mutes.load() * 11; if (f || was || s != sig || sh.hold >= 0) repaint(); was = f; sig = s;
    }
    void write(const std::function<void(Pattern &)> &f) { auto q = pr.current(); f(q); pr.setPattern(pr.cur.load(), q); p = q; repaint(); }
    void laneAt(Point<float> m) { for (int i = 0; i < 16; ++i) { auto r = laneR(i); if (m.x >= r.getX() && m.x <= r.getRight()) write([&](Pattern &q) { auto &s = q.t[pr.sel.load()].s[sh.bar * 16 + i]; if (s.on) setLane(s, 1 - (m.y - LY) / LH); }); } }
    void mouseDown(const MouseEvent &e) override
    {
        const auto m = e.position; dragMode = -1; p = pr.current();
        for (int i = 0; i < 4; ++i) if (barB(i).contains(m)) { sh.bar = i; sh.hold = -1; repaint(); return; }
        for (int i = 0; i < 5; ++i) if (tab(i).contains(m)) { lane = i; repaint(); return; }
        for (int t = 0; t < NT; ++t) {
            if (name(t).contains(m)) { if (e.mods.isPopupMenu() || e.mods.isShiftDown()) pr.core.mutes = pr.core.mutes.load() ^ (1u << t); else { sh.select(t); pr.hit(t, 0.85f); } repaint(); return; }
            if (lens(t).contains(m)) { pr.edit([](Pattern &) {}); dragMode = 2; dragT = t; lenY = m.y; len0 = p.t[t].len; return; }
            for (int i = 0; i < 16; ++i) if (cell(t, i).contains(m)) {
                const int s = sh.bar * 16 + i; if (pr.sel.load() != t) sh.select(t);
                if (e.mods.isPopupMenu()) { stepMenu(sh, this, t, s); return; } if (e.mods.isShiftDown()) { sh.hold = sh.hold == s ? -1 : s; repaint(); return; }
                const bool on = !p.t[t].s[s].on; pr.edit([&](Pattern &q) { auto &x = q.t[t].s[s]; x = Step(); x.on = on; if (on && s >= q.t[t].len) q.t[t].len = (uint8)((s / 16 + 1) * 16); }); dragMode = on ? 1 : 0; dragT = t; last = i; repaint(); return;
            }
        }
        if (m.y >= LY - 6 && m.y <= LY + LH + 6 && m.x > GX - 4) { pr.edit([](Pattern &) {}); dragMode = 3; laneAt(m); }
    }
    void mouseDrag(const MouseEvent &e) override
    {
        const auto m = e.position;
        if (dragMode == 3) laneAt(m);
        else if (dragMode == 2) write([&](Pattern &q) { q.t[dragT].len = (uint8)jlimit(1, NSTEP, len0 + roundToInt((lenY - m.y) / 7)); });
        else if (dragMode >= 0) for (int i = 0; i < 16; ++i) { auto c = cell(dragT, i); if (i != last && m.x >= c.getX() && m.x <= c.getRight()) { last = i; const int s = sh.bar * 16 + i; const bool on = dragMode == 1; if ((p.t[dragT].s[s].on != 0) != on) write([&](Pattern &q) { q.t[dragT].s[s] = Step(); q.t[dragT].s[s].on = on; }); } }
    }
    void mouseUp(const MouseEvent &) override { dragMode = -1; }
    void paint(Graphics &g) override
    {
        const float d = density(g); if (bg.isNull() || std::abs(d - bgS) > 0.01f) { bg = look::background(d, false); bgS = d; } g.setOpacity(1); g.drawImage(bg, getLocalBounds().toFloat());
        const int sel = pr.sel.load(); const uint32_t mu = pr.core.mutes.load(); const bool pl = pr.playing(); const double bt = pr.beat.load() * 4;
        look::text(g, "PATTERN " + String(pr.cur.load() + 1).paddedLeft('0', 2), 132, 45, 17, look::lit(), true, 0.12f, 180);
        look::text(g, "click: a step   shift + click: hold it, the knobs lock it   right click: everything about it   shift + name: mute", 640, 45, 13.5f, look::INK.withAlpha(0.6f), false, 0.03f, 760);
        for (int i = 0; i < 4; ++i) { auto r = barB(i); const bool on = sh.bar == i; g.setColour(on ? look::GLOW.withAlpha(0.22f) : Colour(0xff080a07)); g.fillRoundedRectangle(r, 4); g.setColour(on ? look::GLOW : look::INK.withAlpha(0.2f)); g.drawRoundedRectangle(r, 4, 1.1f); look::text(g, String(i * 16 + 1) + "-" + String(i * 16 + 16), r.getCentreX(), r.getCentreY(), 13.5f, on ? look::lit() : look::INK, true, 0.05f, 76); }
        for (int t = 0; t < NT; ++t) {
            const auto &tr = p.t[t]; const bool m = (mu >> t) & 1; auto n = name(t); g.setColour(Colour(0xff080a07).interpolatedWith(look::GLOW, 0.45f * sh.flash[(size_t)t] + (t == sel ? 0.16f : 0))); g.fillRoundedRectangle(n, 5); g.setColour(t == sel ? look::GLOW : look::INK.withAlpha(0.18f)); g.drawRoundedRectangle(n, 5, 1.2f); look::text(g, m ? "MUTED" : TRACK_NAME[t], n.getCentreX(), n.getCentreY(), 14, m ? look::INK.withAlpha(0.4f) : (t == sel ? look::lit() : look::INK), true, 0.08f, 88);
            auto l = lens(t); look::text(g, String((int)tr.len), l.getCentreX(), l.getCentreY() - 6, 17, look::INK, true, 0, 44); look::text(g, "STEPS", l.getCentreX(), l.getCentreY() + 11, 9.5f, look::INK.withAlpha(0.6f), true, 0.06f, 44);
            const int now = pl ? (int)std::fmod(bt, (double)tr.len) : -1;
            for (int i = 0; i < 16; ++i) { const int s = sh.bar * 16 + i; const auto &x = tr.s[s]; auto c = cell(t, i); const bool in = s < tr.len; const float v = x.on ? 0.30f + 0.70f * (float)x.vel / 127 : 0.0f;
                g.setColour(Colour(0xff070906)); g.fillRoundedRectangle(c, 5); if (x.on) { g.setColour(look::GLOW.withAlpha((in ? 0.9f : 0.25f) * v * (m ? 0.35f : 1.0f))); g.fillRoundedRectangle(c.reduced(3), 3.5f); ColourGradient q(Colours::white.withAlpha(0.30f * v), c.getCentreX(), c.getCentreY(), Colours::transparentWhite, c.getX(), c.getCentreY(), true); g.setGradientFill(q); g.fillRoundedRectangle(c.reduced(3), 3.5f); }
                if (s == now) { g.setColour(Colours::white.withAlpha(x.on ? 0.45f : 0.14f)); g.fillRoundedRectangle(c.reduced(3), 3.5f); } const bool h = t == sel && sh.hold == s; g.setColour(h ? Colours::white : look::INK.withAlpha(in ? (i % 4 == 0 ? 0.38f : 0.18f) : 0.07f)); g.drawRoundedRectangle(c, 5, h ? 2.0f : 1.0f);
                const Colour ink(0xff0a1604); if (x.on && x.rep > 1) look::text(g, String((int)x.rep) + "X", c.getX() + 15, c.getY() + 12, 12, ink, true, 0, 24); if (x.on && x.prob < 100) look::text(g, String((int)x.prob) + "%", c.getRight() - 18, c.getY() + 12, 12, ink, true, 0, 32); if (x.on && x.note) look::text(g, (x.note > 0 ? "+" : "") + String((int)x.note), c.getX() + 15, c.getBottom() - 11, 12, ink, true, 0, 26); if (x.on && x.cond) look::text(g, COND_NAME[x.cond], c.getCentreX() + 6, c.getCentreY(), 11, ink, true, 0, 46); if (x.locked()) { g.setColour(Colours::white); g.fillEllipse(c.getRight() - 11, c.getBottom() - 11, 5, 5); } }
        }
        for (int i = 0; i < 5; ++i) { auto r = tab(i); const bool on = lane == i; g.setColour(on ? look::GLOW.withAlpha(0.22f) : Colour(0xff080a07)); g.fillRoundedRectangle(r, 5); g.setColour(on ? look::GLOW : look::INK.withAlpha(0.18f)); g.drawRoundedRectangle(r, 5, 1.1f); look::text(g, LN[i], r.getCentreX(), r.getCentreY(), 13.5f, on ? look::lit() : look::INK, true, 0.08f, 138); }
        for (int i = 0; i < 16; ++i) { const auto &x = p.t[sel].s[sh.bar * 16 + i]; auto r = laneR(i); g.setColour(Colour(0xff070906)); g.fillRoundedRectangle(r, 5); g.setColour(look::INK.withAlpha(i % 4 == 0 ? 0.32f : 0.15f)); g.drawRoundedRectangle(r, 5, 1); if (!x.on) continue; const float v = laneV(x), y = r.getBottom() - 4 - (LH - 8) * v; if (lane >= 3) { const float mid = r.getCentreY(); g.setColour(look::GLOW.withAlpha(0.30f)); g.fillRect(r.reduced(4, 0).withTop(jmin(y, mid)).withBottom(jmax(y, mid) + 1)); } else { ColourGradient q(look::GLOW.withAlpha(0.75f), 0, y, look::GLOW.withAlpha(0.16f), 0, r.getBottom(), false); g.setGradientFill(q); g.fillRoundedRectangle(r.reduced(4).withTop(y), 3); } Path l; l.startNewSubPath(r.getX() + 8, y); l.lineTo(r.getRight() - 8, y); look::glow(g, l, 2.2f, 0.9f); look::text(g, laneT(x), r.getCentreX(), y < r.getY() + 30 ? y + 16 : y - 14, 14, look::lit(), true, 0, 60); }
    }
};
} // namespace
std::unique_ptr<Component> makeSeq(Shared &s) { return std::make_unique<Seq>(s); }
} // namespace ui
