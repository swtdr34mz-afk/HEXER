/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* SOUND: every knob of the selected voice at once, then the effects and the stage knobs */
#include "Views.h"
using namespace juce;
using namespace hxp;
namespace ui
{
namespace {
float density(Graphics &g) { return jmax(0.4f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 8.0f) / 8.0f); }
constexpr float X0 = 116, DX = 104;
struct K : Control {
    K(Shared &s, uint32 sd) : Control(s), seed(sd) {}
    uint32 seed; static constexpr float D = 50;
    Point<float> mid() const { return {(float)getWidth() / 2, 48}; }
    void place(float x, float y) { setBounds((int)x - 51, (int)y - 48, 102, 128); }
    bool hitTest(int x, int y) override { return index() >= 0 && mid().getDistanceFrom({(float)x, (float)y}) < D / 2 + 9; }
    void paint(Graphics &g) override
    {
        const int i = index(); if (i < 0) return; const auto c = mid(); const float S = D + 2 * look::spunMargin, lk = lockValue(); const auto &d = defs()[(size_t)i];
        g.setOpacity(1); g.drawImage(look::spunBody(D, seed, density(g)), Rectangle<float>(c.x - S / 2, c.y - S / 2, S, S)); look::spunFront(g, c.x, c.y, D, shown(), i == gi(G_DJ) || (d.voice >= 0 && bipolar(d.p)), lk);
        look::text(g, sh.proc.labelOf(i), c.x, c.y + 46, 13, look::INK, true, 0.08f, 94); look::text(g, sh.proc.textAt(i, shown()), c.x, c.y + 65, 14, look::lit(), false, 0.02f, 94);
    }
};
struct Sound : Component, Timer {
    Shared &sh; HexerProcessor &pr; Image bg; float bgS = 0; OwnedArray<K> ks; int sig = 0;
    struct Sec { String t; int row, a, n; }; std::vector<Sec> secs;
    explicit Sound(Shared &s) : sh(s), pr(s.proc)
    {
        auto V = [&](const char *t, int row, int a, std::initializer_list<int> ps) { secs.push_back({t, row, a, (int)ps.size()}); int i = 0; for (int p : ps) { auto *k = ks.add(new K(sh, 60u + (uint32)ks.size() % 9)); addAndMakeVisible(k); k->which = [this, p] { const int v = sh.voice(); return !*hxp::labelOf(pr.engineOf(v), p) || (p == V_DEC2 && v != NV - 1) ? -1 : vi(v, p); }; k->place(X0 + DX * (float)(a + i++), rowY(row)); } };
        auto G = [&](const char *t, int row, int a, std::initializer_list<int> ps) { secs.push_back({t, row, a, (int)ps.size()}); int i = 0; for (int p : ps) { auto *k = ks.add(new K(sh, 60u + (uint32)ks.size() % 9)); addAndMakeVisible(k); k->which = [this, p] { return p >= G_FX1 && p <= G_FX4 && pr.labelOf(gi(p)).isEmpty() ? -1 : gi(p); }; k->place(X0 + DX * (float)(a + i++), rowY(row)); } };
        V("OSC", 0, 0, {V_COARSE, V_FINE, V_WAVE, V_PWM}); V("ENGINE", 0, 5, {V_R0, V_R1, V_R2, V_R3, V_R4, V_R5, V_R6});
        V("AMP", 1, 0, {V_ATK, V_DEC, V_DEC2, V_SLOPE, V_DRIVE}); V("CLICK", 1, 5, {V_CLKW, V_CLKV, V_CLKF}); V("FILTER", 1, 9, {V_FTYP, V_FFRQ, V_FRES, V_FDRV});
        V("LFO", 2, 0, {V_LRATE, V_LAMT, V_LDST, V_LWAV, V_LSYN, V_LRTG, V_LOFF}); V("MIX", 2, 7, {V_VOL, V_PAN, V_CRUSH, V_FX, V_REV, V_VELO});
        G("EFFECT", 3, 0, {G_FXTYPE, G_FXAMT, G_FX1, G_FX2, G_FX3, G_FX4}); G("REVERB", 3, 6, {G_REVSIZE, G_REVTONE}); G("STAGE", 3, 9, {G_MORPH, G_DJ, G_DJRES, G_CRUSH});
        startTimerHz(20);
    }
    static float rowY(int r) { return 206 + (float)r * 158; }
    static Rectangle<float> tab(int i) { return {66 + (float)i * 104, 34, 98, 42}; }
    static Rectangle<float> morphArea() { return {X0 + DX * 11.35f - 140, rowY(3) - 76, 280, 34}; }
    static Rectangle<float> eng(int i) { return {846 + (float)i * 112, 34, 106, 42}; }
    void timerCallback() override { if (!isVisible()) return; int s = pr.sel.load() + sh.hold * 9 + pr.version.load() * 77; for (auto *p : pr.par) s = s * 33 + roundToInt(p->get() * 4096); bool f = false; for (int t = 0; t < NT; ++t) { const uint32_t h = pr.core.hits[t].load(); if (h != sh.seen[(size_t)t]) { sh.seen[(size_t)t] = h; sh.flash[(size_t)t] = 1; } sh.flash[(size_t)t] *= 0.72f; f = f || sh.flash[(size_t)t] > 0.03f; } if (s != sig) repaint(); else if (f || was) repaint(0, 0, getWidth(), 90); was = f; sig = s; }
    bool was = false;
    void mouseDown(const MouseEvent &e) override
    {
        for (int i = 0; i < NT; ++i) if (tab(i).contains(e.position)) { sh.select(i); pr.hit(i, 0.85f); return; }
        for (int i = 0; i < NE; ++i) if (eng(i).contains(e.position)) { pr.setEngine(sh.voice(), i); pr.hit(pr.sel.load(), 0.85f); repaint(); return; }
        if (morphArea().contains(e.position)) {   // "<  MORPH TO: KIT  >": left steps back, right steps on, the middle opens the list
            const float cx = morphArea().getCentreX(), n = (float)jmax(1, pr.getNumPrograms());
            if (e.position.x < cx - 85) { pr.setMorphKit((pr.morphKit.load() + (int)n - 1) % (int)n); repaint(); }
            else if (e.position.x > cx + 85) { pr.setMorphKit((pr.morphKit.load() + 1) % (int)n); repaint(); }
            else morphMenu();
        }
    }
    void morphMenu() { PopupMenu m; m.addSectionHeader("MORPH TOWARD"); for (int i = 0; i < pr.getNumPrograms(); ++i) m.addItem(1 + i, pr.getProgramName(i), true, pr.morphKit.load() == i); m.showMenuAsync(PopupMenu::Options().withTargetComponent(this).withMousePosition(), [this, safe = SafePointer<Component>(this)](int r) { if (safe && r > 0) { pr.setMorphKit(r - 1); repaint(); } }); }
    void paint(Graphics &g) override
    {
        const float d = density(g); if (bg.isNull() || std::abs(d - bgS) > 0.01f) { bg = look::background(d, false); bgS = d; } g.setOpacity(1); g.drawImage(bg, getLocalBounds().toFloat());
        auto pill = [&](Rectangle<float> r, const String &t, bool on, float l) { Path p; const float c = 12; p.startNewSubPath(r.getX(), r.getCentreY()); p.lineTo(r.getX() + c, r.getY()); p.lineTo(r.getRight() - c, r.getY()); p.lineTo(r.getRight(), r.getCentreY()); p.lineTo(r.getRight() - c, r.getBottom()); p.lineTo(r.getX() + c, r.getBottom()); p.closeSubPath(); g.setColour(Colour(0xff080a07).interpolatedWith(look::GLOW, on ? 0.20f + 0.3f * l : 0.25f * l)); g.fillPath(p); if (on) look::glow(g, p, 1.4f, 0.9f); else { g.setColour(look::INK.withAlpha(0.22f)); g.strokePath(p, PathStrokeType(1)); } look::text(g, t, r.getCentreX(), r.getCentreY(), 14, on ? look::lit() : look::INK, true, 0.10f, r.getWidth() - 20); };
        for (int i = 0; i < NT; ++i) pill(tab(i), TRACK_NAME[i], pr.sel.load() == i, sh.flash[(size_t)i]);
        const int e = pr.engineOf(sh.voice()); for (int i = 0; i < NE; ++i) pill(eng(i), ENGINE_NAME[i], i == e, 0);
        for (auto &s : secs) { const float y = rowY(s.row) - 58, x = X0 + DX * (float)s.a - 48, x1 = X0 + DX * (float)(s.a + s.n - 1) + (s.t == "STAGE" ? -185.0f : 34.0f); const String t = s.t == "ENGINE" ? String(ENGINE_NAME[e]) : s.t; g.setFont(look::font(14, true, 0.2f)); const float w = GlyphArrangement::getStringWidth(g.getCurrentFont(), t); g.setColour(look::INK); g.drawText(t, Rectangle<float>(x, y - 10, w + 20, 20), Justification::centredLeft, false); Path l; l.startNewSubPath(x + w + 12, y); l.lineTo(x1, y); look::etch(g, l, 1.6f, 1.2f); }
        look::text(g, "<   MORPH TO: " + pr.getProgramName(pr.morphKit.load()) + "   >", X0 + DX * 11.35f, rowY(3) - 58, 13, look::lit(), true, 0.08f, 270);
        if (sh.hold >= 0) look::text(g, "STEP " + String(sh.hold + 1) + " OF " + TRACK_NAME[pr.sel.load()] + " HELD: THE KNOBS LOCK IT", look::W / 2, 108, 14, look::lit(), true, 0.14f, 600);
    }
};
} // namespace
std::unique_ptr<Component> makeSound(Shared &s) { return std::make_unique<Sound>(s); }
} // namespace ui
