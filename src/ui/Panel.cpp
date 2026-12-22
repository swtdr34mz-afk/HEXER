/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#include "Views.h"
#include "../../common/SwtdGesture.h"
using namespace juce;
using namespace hxp;
namespace ui
{
/* ------------------------------------------------------------------------------------ the control --- */
bool Control::lockable() const { const int i = index(); if (i < 0 || sh.hold < 0) return false; const auto &d = defs()[(size_t)i]; return d.voice == sh.voice() && d.p != V_ENGINE; }
float Control::lockValue() const
{
    if (!lockable()) return -1;
    const auto p = sh.proc.current(); if (auto *l = p.t[sh.proc.sel.load()].s[sh.hold].find(defs()[(size_t)index()].p)) return l->v;
    return -1;
}
float Control::shown() const { const float l = lockValue(); const int i = index(); return l >= 0 ? l : (i < 0 ? 0.0f : sh.proc.value(i)); }
void Control::put(float v)
{
    const int i = index(); if (i < 0) return;
    v = jlimit(0.0f, 1.0f, v);
    if (lockable()) { const int q = defs()[(size_t)i].p, s = sh.hold, t = sh.proc.sel.load(); auto p = sh.proc.current(); p.t[t].s[s].set(q, v); sh.proc.setPattern(sh.proc.cur.load(), p); }
    else { auto *a = sh.proc.par[(size_t)i]; const float w = a->getNormalisableRange().snapToLegalValue(v); if (w != a->get()) a->setValueNotifyingHost(w); }
    sh.touched(i); repaint();
}
void Control::release() { if (held) swtd::gestureEnd(held); held = nullptr; }
void Control::mouseDown(const MouseEvent &e)
{
    const int i = index(); if (i < 0) return;
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, sh.proc.par[(size_t)i]); return; }
    release(); heldIndex = i; startV = acc = shown(); last = e.position.y; sh.touched(i);
    if (!lockable()) { held = sh.proc.par[(size_t)i]; swtd::gestureBegin(held); }
}
void Control::mouseDrag(const MouseEvent &e)
{
    if (e.mods.isPopupMenu() || heldIndex < 0 || heldIndex != index()) return;
    acc = jlimit(0.0f, 1.0f, acc + (last - e.position.y) / (travel() * (e.mods.isShiftDown() ? 6.0f : 1.0f))); last = e.position.y; put(acc);
}
void Control::mouseUp(const MouseEvent &) { release(); heldIndex = -1; }
void Control::mouseDoubleClick(const MouseEvent &e)
{
    const int i = index(); if (i < 0 || e.mods.isPopupMenu()) return;
    if (lockable()) { const int q = defs()[(size_t)i].p; sh.proc.edit([&](Pattern &p) { p.t[sh.proc.sel.load()].s[sh.hold].drop(q); }); }
    else { const auto &d = defs()[(size_t)i]; float v = d.def; if (d.voice >= 0) { float x[NVP]; for (int k = 0; k < NVP; ++k) x[k] = defs()[(size_t)vi(d.voice, k)].def; engineDefaults(sh.proc.engineOf(d.voice), x); v = x[d.p]; } acc = v; sh.proc.set(i, v); }
    repaint();
}
void Control::mouseWheelMove(const MouseEvent &e, const MouseWheelDetails &w)
{
    const int i = index(), n = swtd::wheelSteps(this, w); if (i < 0 || n == 0) return;
    const auto &d = defs()[(size_t)i]; const int st = d.voice >= 0 ? stepsOf(sh.proc.engineOf(d.voice), d.p) : d.steps;
    if (!lockable()) swtd::gestureTouch(this, sh.proc.par[(size_t)i]);
    put(shown() + (float)n * (st > 1 ? 1.0f / (float)(st - 1) : (e.mods.isShiftDown() ? 1.0f / 127 : 3.0f / 127)));
}

/* ------------------------------------------------------------------------------------- the menus --- */
void patternMenu(Shared &sh, Component *at)
{
    PopupMenu m, c; m.addSectionHeader("PATTERN");
    for (int i = 0; i < NPAT; ++i) { const auto p = sh.proc.pattern(i); m.addItem(1 + i, String(i + 1).paddedLeft('0', 2) + (p.empty() ? "" : "  *"), true, sh.proc.cur.load() == i); if (i % 8 == 7) { if (i < NPAT - 1) m.addColumnBreak(); } }
    m.addColumnBreak(); m.addSectionHeader("THIS PATTERN"); m.addItem(100, "Copy"); m.addItem(101, "Paste", sh.proc.clipFull); m.addItem(102, "Clear"); m.addItem(103, "Clear this track"); m.addItem(104, "Double its length"); m.addSeparator(); m.addItem(105, "Undo"); m.addItem(106, "Redo");
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(at), [&sh, safe = Component::SafePointer<Component>(at)](int r) {
        if (!safe || r <= 0) return; auto &p = sh.proc;
        if (r <= NPAT) p.selectPattern(r - 1);
        else if (r == 100) { p.clip = p.current(); p.clipFull = true; }
        else if (r == 101) p.edit([&](Pattern &q) { q = p.clip; });
        else if (r == 102) p.edit([](Pattern &q) { q = Pattern(); });
        else if (r == 103) p.edit([&](Pattern &q) { auto &t = q.t[p.sel.load()]; const auto l = t.len; t = Track(); t.len = l; });
        else if (r == 104) p.edit([](Pattern &q) { for (auto &t : q.t) if (t.len <= 32) { for (int i = 0; i < t.len; ++i) t.s[t.len + i] = t.s[i]; t.len = (uint8)(2 * t.len); } });
        else if (r == 105) p.undo(); else if (r == 106) p.redo();
        if (sh.repaintAll) sh.repaintAll();
    });
}
void songMenu(Shared &sh, Component *at)
{
    PopupMenu m, a; const auto s = sh.proc.songCopy(); String now; for (int x : s) now << (now.isEmpty() ? "" : " > ") << (x + 1);
    m.addSectionHeader(now.isEmpty() ? String("SONG: empty") : "SONG: " + now); m.addItem(1, "Play the song", !s.empty(), sh.proc.songOn.load());
    for (int i = 0; i < NPAT; ++i) a.addItem(100 + i, "Pattern " + String(i + 1) + (sh.proc.pattern(i).empty() ? "" : "  *"));
    m.addSubMenu("Add at the end", a); m.addItem(2, "Add this pattern"); m.addItem(3, "Take the last one off", !s.empty()); m.addItem(4, "Clear the song", !s.empty());
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(at), [&sh, safe = Component::SafePointer<Component>(at)](int r) {
        if (!safe || r <= 0) return; auto s = sh.proc.songCopy();
        if (r == 1) sh.proc.songOn = !sh.proc.songOn.load(); else if (r == 2) s.push_back(sh.proc.cur.load()); else if (r == 3) { if (!s.empty()) s.pop_back(); } else if (r == 4) { s.clear(); sh.proc.songOn = false; } else if (r >= 100) s.push_back(r - 100);
        if (r != 1) sh.proc.setSong(s);
        if (sh.repaintAll) sh.repaintAll();
    });
}
void euclidMenu(Shared &sh, Component *at)
{
    PopupMenu m; const auto p = sh.proc.current(); const int t = sh.proc.sel.load(), len = p.t[t].len; int k = 0; for (int i = 0; i < len; ++i) k += p.t[t].s[i].on;
    m.addSectionHeader(String("EUCLID  ") + TRACK_NAME[t]); PopupMenu h, l, r;
    for (int i = 0; i <= jmin(len, 32); ++i) h.addItem(100 + i, String(i) + " hits", true, i == k); for (int i = 1; i <= NSTEP; ++i) { l.addItem(200 + i, String(i) + " steps", true, i == len); if (i % 16 == 0 && i < NSTEP) l.addColumnBreak(); } for (int i = 1; i < jmin(len, 16); ++i) r.addItem(300 + i, "by " + String(i));
    m.addSubMenu("Hits", h); m.addSubMenu("Length", l); m.addSubMenu("Turn", r);
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(at), [&sh, safe = Component::SafePointer<Component>(at), t, len, k](int x) {
        if (!safe || x <= 0) return;
        sh.proc.edit([&](Pattern &q) { auto &tr = q.t[t]; if (x >= 300) { Track o = tr; for (int i = 0; i < len; ++i) tr.s[(i + x - 300) % len] = o.s[i]; } else if (x >= 200) euclid(tr, k, x - 200, 0); else euclid(tr, x - 100, len, 0); });
        if (sh.repaintAll) sh.repaintAll();
    });
}
void stepMenu(Shared &sh, Component *at, int t, int s)
{
    const auto x = sh.proc.current().t[t].s[s]; PopupMenu m, p, r, c, n, v, mi; m.addSectionHeader(String(TRACK_NAME[t]) + "  STEP " + String(s + 1));
    for (int i : {100, 90, 75, 60, 50, 40, 25, 10}) p.addItem(100 + i, String(i) + " %", true, x.prob == i); for (int i = 1; i <= 8; ++i) r.addItem(300 + i, i == 1 ? String("once") : String(i) + " times", true, x.rep == i);
    for (int i = 0; i < NCOND; ++i) c.addItem(400 + i, COND_NAME[i], true, x.cond == i); for (int i = 24; i >= -24; --i) { n.addItem(500 + i, (i > 0 ? "+" : "") + String(i), true, x.note == i); if (i % 12 == 1 && i > -23) n.addColumnBreak(); }
    for (int i : {127, 112, 100, 84, 70, 56, 42, 28, 14}) v.addItem(600 + i, String(i), true, x.vel == i); for (int i = 11; i >= -11; --i) mi.addItem(800 + i, (i > 0 ? "+" : "") + String(i) + "/24", true, x.micro == i);
    m.addItem(1, sh.hold == s ? "Let go of this step" : "Hold this step: knobs now write its locks"); m.addItem(2, "Drop its locks", x.locked()); m.addSeparator(); m.addSubMenu("Velocity", v); m.addSubMenu("Note", n); m.addSubMenu("Chance", p); m.addSubMenu("Repeats", r); m.addSubMenu("Plays", c); m.addSubMenu("Early / late", mi); m.addSeparator(); m.addItem(3, "The track ends here");
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(at), [&sh, safe = Component::SafePointer<Component>(at), t, s](int k) {
        if (!safe || k <= 0) return;
        if (k == 1) { if (sh.proc.sel.load() != t) sh.select(t); sh.hold = sh.hold == s ? -1 : s; }
        else sh.proc.edit([&](Pattern &q) { auto &z = q.t[t].s[s]; if (k == 2) { for (auto &l : z.lock) l.p = 255; } else if (k == 3) q.t[t].len = (uint8)(s + 1); else { z.on = 1; if (k < 250) z.prob = (uint8)(k - 100); else if (k < 400) z.rep = (uint8)(k - 300); else if (k < 420) z.cond = (uint8)(k - 400); else if (k < 550) z.note = (int8)(k - 500); else if (k < 760) z.vel = (uint8)(k - 600); else z.micro = (int8)(k - 800); } });
        if (sh.repaintAll) sh.repaintAll();
    });
}

/* -------------------------------------------------------------------------------------- the parts --- */
namespace {
float density(Graphics &g) { return jmax(0.4f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 8.0f) / 8.0f); }
struct Knob : Control {
    Knob(Shared &s, float dd, uint32 sd, bool lb, float lp = 13.5f) : Control(s), d(dd), seed(sd), label(lb), px(lp) {}
    float d; uint32 seed; bool label; float px; bool centre = false;
    Point<float> mid() const { return {(float)getWidth() / 2, d / 2 + look::spunMargin - 14}; }
    bool hitTest(int x, int y) override { return index() >= 0 && mid().getDistanceFrom({(float)x, (float)y}) <= d / 2 + 8; }
    void place(float cx, float cy) { const int w = (int)std::ceil(jmax(d + 36, 112.0f)); setBounds((int)(cx - (float)w / 2), (int)(cy - d / 2 - look::spunMargin + 14), w, (int)(d + 2 * look::spunMargin + 6)); }
    void paint(Graphics &g) override
    {
        const int i = index(); if (i < 0) return; const auto c = mid(); const float S = d + 2 * look::spunMargin; const auto &df = defs()[(size_t)i];
        const float lk = lockValue();
        g.setOpacity(1); g.drawImage(look::spunBody(d, seed, density(g)), Rectangle<float>(c.x - S / 2, c.y - S / 2, S, S));
        look::spunFront(g, c.x, c.y, d, shown(), centre || (df.voice >= 0 && bipolar(df.p)), lk);
        if (label) { const bool hot = sh.lastPar == i && Time::getMillisecondCounter() - sh.lastAt < 1500; look::text(g, sh.proc.labelOf(i), c.x, c.y + d / 2 + (d > 80 ? 27.0f : 24.0f), px, hot ? look::lit() : look::INK, true, 0.12f, (float)getWidth() - 8); }
    }
};
struct Vial : Control {
    Vial(Shared &s, int vv) : Control(s), v(vv) { which = [vv] { return vv < NV ? vi(vv, V_VOL) : gi(G_MAIN); }; }
    int v; static constexpr float Y0 = 14, LEN = 274;
    float travel() const override { return LEN - 24; }
    bool hitTest(int x, int y) override { return std::abs((float)x - (float)getWidth() / 2) <= 18 && y > 6 && y < LEN + 22; }
    void place(float cx, float y0) { setBounds((int)cx - 24, (int)(y0 - Y0), 48, (int)LEN + 56); }
    void paint(Graphics &g) override
    {
        const float x = (float)getWidth() / 2, l = std::pow(jlimit(0.0f, 1.0f, sh.proc.core.level[v].load() * (v < NV ? 1.6f : 1.4f)), 0.6f);
        look::vial(g, x, Y0, Y0 + LEN, shown(), 0.10f + 0.90f * l, 700u + (uint32)v * 7u);
        look::text(g, v < NV ? String(v + 1) : String("MAIN"), x, Y0 + LEN + 23, v < NV ? 15.0f : 13.0f, v == sh.voice() ? look::lit() : look::INK, true, 0.08f, 48);
    }
};
struct Key : Component {
    Key(uint32 i, float kw, float kh, String s, float p = 12.5f) : id(i), w(kw), h(kh), name(std::move(s)), px(p) {}
    uint32 id; float w, h; String name; float px, drawn = -1; bool down = false;
    std::function<float()> lit; std::function<void(const MouseEvent &)> click, menu; std::function<void(bool)> hold; std::function<String()> text;
    float HH() const { return h == 0 ? w / 1.7320508f : h / 2; }
    void place(float cx, float cy) { setBounds(Rectangle<float>(w + 52, 2 * HH() + 54).withCentre({cx, cy}).toNearestInt()); }
    bool hitTest(int x, int y) override { return std::abs((float)x - (float)getWidth() / 2) <= w / 2 && std::abs((float)y - (float)getHeight() / 2) <= HH(); }
    void paint(Graphics &g) override { drawn = lit ? lit() : 0.0f; look::key(g, (float)getWidth() / 2, (float)getHeight() / 2, w, h, drawn, id, density(g), text ? text() : name, px, down); }
    void mouseDown(const MouseEvent &e) override { if (e.mods.isPopupMenu()) { if (menu) menu(e); return; } down = true; if (hold) hold(true); if (click) click(e); repaint(); }
    void mouseUp(const MouseEvent &e) override { if (e.mods.isPopupMenu() && !down) return; down = false; if (hold) hold(false); repaint(); }
};
struct Panel : Component, Timer {
    Shared &sh; HexerProcessor &pr; Image bg; float bgS = 0; OwnedArray<Component> parts; std::vector<Key *> steps; std::vector<Component *> live; bool stepHeld = false; int heldStep = -1; uint32 heldAt = 0;
    static constexpr float CX = look::W / 2;
    template <class T> T *add(T *c) { parts.add(c); addAndMakeVisible(c); return c; }
    explicit Panel(Shared &s) : sh(s), pr(s.proc)
    {
        setOpaque(false);
        for (int i = 0; i <= NV; ++i) { auto *v = add(new Vial(sh, i)); v->place(80 + (float)i * 48 + (i == NV ? 12.0f : 0), 150); live.push_back(v); }
        auto K = [&](float x, float y, float d, int g, uint32 sd, float px = 13.5f, bool c = false) { auto *k = add(new Knob(sh, d, sd, true, px)); k->which = [g] { return gi(g); }; k->centre = c; k->place(x, y); live.push_back(k); };
        K(1168, 140, 92, G_MORPH, 11, 15); K(1344, 140, 92, G_DJ, 12, 15, true);
        const int six[6] = {G_DJRES, G_CRUSH, G_FXTYPE, G_FXAMT, G_TEMPO, G_SWING}; for (int i = 0; i < 6; ++i) K(1150 + (float)(i % 3) * 106, 292 + (float)(i / 3) * 106, 48, six[i], 20u + (uint32)i);
        for (int i = 0; i < 4; ++i) { auto *k = add(new Knob(sh, 60, 40u + (uint32)i, true)); k->which = [this, i] { const int v = sh.voice(), e = pr.engineOf(v), pg = pr.page.load(), q = pageOf(e, pg, jmin(pr.pageSet.load(), pageSets(e, pg) - 1))[i]; return q < 0 || !*hxp::labelOf(e, q) || (q == V_DEC2 && v != NV - 1) ? -1 : vi(v, q); }; k->place(CX - 177 + (float)i * 118, 562); live.push_back(k); }
        auto B = [&](float x, float y, const char *n, std::function<float()> l, std::function<void(const MouseEvent &)> c) { auto *k = add(new Key(100u + (uint32)parts.size(), 84, 30, n)); k->lit = std::move(l); k->click = std::move(c); k->place(x, y); live.push_back(k); keys.push_back(k); return k; };
        auto X = [](int i) { return 106 + (float)(i % 4) * 92; }; auto XR = [](int i) { return 1118 + (float)(i % 4) * 92; }; auto Y = [](int i) { return 590 + (float)(i / 4) * 42; };
        B(X(0), Y(0), "PLAY", [this] { return pr.playing() ? 1.0f : 0.0f; }, [this](auto &) { pr.play(!pr.internal.load()); });
        B(X(1), Y(1), "REC", [this] { return pr.rec.load() ? 1.0f : 0.0f; }, [this](auto &) { pr.rec = !pr.rec.load(); });
        B(X(2), Y(2), "MUTE", [this] { return sh.muteMode ? 1.0f : 0.0f; }, [this](auto &) { sh.muteMode = !sh.muteMode; repaint(); });
        { auto *k = B(X(3), Y(3), "FILL", [this] { return pr.core.fill.load() ? 1.0f : 0.0f; }, {}); k->hold = [this](bool on) { pr.core.fill = on; }; }
        { auto *k = B(X(4), Y(4), "PATTERN", [this] { return pr.next.load() >= 0 && (Time::getMillisecondCounter() / 180) % 2 ? 1.0f : 0.0f; }, {}); k->click = [this, k](auto &) { patternMenu(sh, k); k->down = false; }; }
        { auto *k = B(X(5), Y(5), "SONG", [this] { return pr.songOn.load() ? 1.0f : 0.0f; }, {}); k->click = [this, k](auto &) { songMenu(sh, k); k->down = false; }; }
        { auto *k = B(X(6), Y(6), "EUCLID", {}, {}); k->click = [this, k](auto &) { euclidMenu(sh, k); k->down = false; }; }
        B(X(7), Y(7), "UNDO", {}, [this](auto &) { pr.undo(); repaint(); });
        for (int i = 0; i < 8; ++i) B(XR(i), Y(i), PAGE_NAME[i], [this, i] { return pr.page.load() == i ? 1.0f : 0.0f; }, [this, i](auto &) { const int e = pr.engineOf(sh.voice()); if (pr.page.load() == i) pr.pageSet = (pr.pageSet.load() + 1) % pageSets(e, i); else { pr.page = i; pr.pageSet = 0; } repaint(); });
        for (int i = 0; i < 16; ++i) {
            auto *k = add(new Key(300u + (uint32)i, 66, 0, "")); k->place(CX + ((float)i - 7.5f) * 85.4f, look::STEPY); steps.push_back(k); keys.push_back(k);
            k->lit = [this, i] { return stepLight(sh.bar * 16 + i); };
            k->click = [this, i](const MouseEvent &e) { const int s = sh.bar * 16 + i; if (e.mods.isShiftDown()) { sh.hold = sh.hold == s ? -1 : s; repaint(); return; } if (sh.hold >= 0) { sh.hold = sh.hold == s ? -1 : s; repaint(); return; } const int t = pr.sel.load(); pr.edit([&](Pattern &p) { auto &x = p.t[t].s[s]; if (x.on) x = Step(); else { x = Step(); x.on = 1; if (s >= p.t[t].len) p.t[t].len = (uint8)((s / 16 + 1) * 16); } }); repaint(); };
            k->menu = [this, i, k](auto &) { stepMenu(sh, k, pr.sel.load(), sh.bar * 16 + i); };
        }
        startTimerHz(30);
    }
    float stepLight(int s) const
    {
        const auto &t = shown.t[pr.sel.load()]; if (sh.hold == s) return (Time::getMillisecondCounter() / 160) % 2 ? 1.0f : 0.35f;
        const bool here = pr.playing() && (int)(pr.beat.load() * 4) % t.len == s; const float b = t.s[s].on ? 0.55f + 0.45f * (float)t.s[s].vel / 127 : 0.0f;
        return here ? (b > 0 ? 0.35f : 0.42f) : (s >= t.len ? b * 0.3f : b);
    }
    Pattern shown;
    /* --- the hexagon and what stands around it --- */
    static Point<float> onEdge(int i, float r) { const float a = -look::PI / 2 + (float)i * look::PI / 3; return {CX + std::cos(a) * r, look::HEXY + std::sin(a) * r}; }
    int edgeAt(Point<float> p) const { const float x = p.x - CX, y = p.y - look::HEXY; for (int i = 0; i < 6; ++i) { const float a = -look::PI / 2 + (float)i * look::PI / 3, r = x * std::cos(a) + y * std::sin(a), u = -x * std::sin(a) + y * std::cos(a); if (r > look::HEXA + 13 && r < look::HEXA + 62 && std::abs(u) < 88) return i; } return -1; }
    static Rectangle<float> signBox(int i) { return Rectangle<float>(70, 60).withCentre({80 + (float)i * 75, 518}); }
    static Rectangle<float> barBox(int i) { return Rectangle<float>(68, 34).withCentre({CX - 108 + (float)i * 72, 842}); }
    void mouseDown(const MouseEvent &e) override
    {
        const auto p = e.position;
        if (const int v = edgeAt(p); v >= 0) {
            if (sh.muteMode) { const uint32_t b = v == 5 ? 0x60u : 1u << v; pr.core.mutes = pr.core.mutes.load() ^ b; }
            else { int t = v; if (v == 5 && pr.sel.load() == 5) t = 6; if (e.mods.isPopupMenu()) { sh.select(t); return; } sh.select(t); pr.hit(t, 0.85f); }
            repaint(); return;
        }
        for (int i = 0; i < NE; ++i) if (signBox(i).contains(p)) { pr.setEngine(sh.voice(), i); pr.pageSet = 0; pr.hit(pr.sel.load(), 0.85f); repaint(); return; }
        for (int i = 0; i < 4; ++i) if (barBox(i).contains(p)) { if (e.mods.isShiftDown() || e.mods.isPopupMenu()) { const int t = pr.sel.load(); pr.edit([&](Pattern &q) { q.t[t].len = (uint8)(16 * (i + 1)); }); } sh.bar = i; sh.hold = -1; repaint(); return; }
        if (p.getDistanceFrom({CX, look::HEXY}) < 150) { pr.hit(pr.sel.load(), 0.85f); return; }
        if (sh.hold >= 0) { sh.hold = -1; repaint(); }
    }
    void timerCallback() override
    {
        if (!isVisible()) return;
        shown = pr.current(); bool any = pr.playing();
        for (int t = 0; t < NT; ++t) { const uint32_t h = pr.core.hits[t].load(); if (h != sh.seen[(size_t)t]) { sh.seen[(size_t)t] = h; sh.flash[(size_t)t] = 1; } sh.flash[(size_t)t] *= 0.80f; if (sh.flash[(size_t)t] < 0.02f) sh.flash[(size_t)t] = 0; else any = true; }
        for (auto &l : pr.core.level) if (l.load() > 1e-4f) any = true;
        int sig = pr.version.load() * 31 + pr.cur.load() + sh.bar * 7 + sh.hold * 13 + pr.sel.load() * 101 + pr.page.load() * 1009 + pr.pageSet.load() * 77 + (int)pr.core.mutes.load() * 3 + (sh.muteMode ? 5 : 0) + (pr.rec.load() ? 9 : 0) + (pr.songOn.load() ? 19 : 0) + (pr.next.load() + 1) * 211; int par = pr.engineOf(sh.voice()); for (int i = 0; i < NV; ++i) sig = sig * 7 + pr.engineOf(i); for (auto *p : pr.par) par = par * 33 + roundToInt(p->get() * 4096);
        const bool recent = Time::getMillisecondCounter() - sh.lastAt < 1700;
        if (sig != lastSig || (was && !any)) repaint();
        else {
            /* only what changed: the hexagon and the vials while it sounds, a key when its light does, the knobs when one moves */
            if (any || recent != wasRecent || (recent && par != lastPar)) repaint(Rectangle<int>(500, 0, 480, 520));
            if (any) for (int i = 0; i <= NV; ++i) live[(size_t)i]->repaint();
            if (par != lastPar || recent != wasRecent) for (auto *c : live) c->repaint();
            for (auto *k : keys) { const float l = k->lit ? k->lit() : 0.0f; if (std::abs(l - k->drawn) > 0.01f) k->repaint(); }
            if (pr.playing()) repaint(Rectangle<int>((int)CX - 150, 822, 300, 40));
        }
        wasRecent = recent; lastPar = par;
        was = any; lastSig = sig;
    }
    bool was = true, wasRecent = false; int lastSig = 0, lastPar = 0; std::vector<Key *> keys;
    void paint(Graphics &g) override
    {
        const float d = density(g); if (bg.isNull() || std::abs(d - bgS) > 0.01f) { bg = look::background(d, true); bgS = d; }
        g.setOpacity(1); g.drawImage(bg, getLocalBounds().toFloat());
        hexagon(g); edges(g);
        const int e = pr.engineOf(sh.voice());
        for (int i = 0; i < NE; ++i) { const auto c = signBox(i).getCentre(); const Path p = look::sign(i, c.x, 508, 11.5f); if (i == e) look::glow(g, p, 1.7f, 1); else { look::etch(g, p, 2.2f, 1.25f); g.setColour(look::INK.withAlpha(0.55f)); g.strokePath(p, PathStrokeType(1.3f)); } look::text(g, ENGINE_NAME[i], c.x, 539, 12.5f, i == e ? look::lit() : look::INK, true, 0.10f, 74); }
        const auto &t = shown.t[pr.sel.load()];
        for (int i = 0; i < 16; ++i) { const float x = CX + ((float)i - 7.5f) * 85.4f; const int s = sh.bar * 16 + i; const bool q = i % 4 == 0; look::text(g, String(s + 1), x, look::STEPY + 56, q ? 15.0f : 13.0f, look::INK.withAlpha(s >= t.len ? 0.22f : (q ? 1.0f : 0.55f)), true, 0.05f, 50); if (q) { g.setColour(look::INK.withAlpha(s >= t.len ? 0.3f : 1.0f)); g.fillRect(x - 9, look::STEPY + 68, 18.0f, 1.8f); }
            const auto &z = t.s[s]; if (z.on && (z.locked() || z.rep > 1 || z.prob < 100 || z.cond || z.note)) { g.setColour(look::GLOW.withAlpha(0.25f)); g.fillEllipse(x - 5.5f, look::STEPY - 54.5f, 11, 11); g.setColour(z.locked() ? Colours::white : look::GLOW); g.fillEllipse(x - 2.4f, look::STEPY - 51.4f, 4.8f, 4.8f); } }
        for (int i = 0; i < 4; ++i) { const float x = barBox(i).getCentreX(); Path p; p.startNewSubPath(x - 22, 852); p.lineTo(x + 22, 852); const bool pl = pr.playing() && ((int)(pr.beat.load() * 4) % t.len) / 16 == i; if (i == sh.bar) look::glow(g, p, 2.2f, 1); else look::etch(g, p, 2.4f, 1.2f); look::text(g, String(i * 16 + 1) + "-" + String(i * 16 + 16), x, 836, 13, i == sh.bar ? look::lit() : look::INK.withAlpha(i * 16 >= t.len ? 0.35f : (pl ? 1.0f : 0.7f)), true, 0.06f, 70); }
        look::text(g, sh.hold >= 0 ? "STEP " + String(sh.hold + 1) + " HELD: THE KNOBS LOCK IT" : (sh.muteMode ? String("MUTE: CLICK THE VOICES") : String()), CX, 660, 13, look::lit(), true, 0.14f, 420);
    }
    void edges(Graphics &g)
    {
        const uint32_t mu = pr.core.mutes.load();
        for (int i = 0; i < 6; ++i) {
            const float a = -look::PI / 2 + (float)i * look::PI / 3, r = look::HEXA + 30, x = CX + std::cos(a) * r, y = look::HEXY + std::sin(a) * r, tx = -std::sin(a), ty = std::cos(a), nx = std::cos(a), ny = std::sin(a), L = 83, B = 5.5f;
            const bool sel = sh.voice() == i, m = ((mu >> i) & 1) != 0; const float f = i == 5 ? jmax(sh.flash[5], sh.flash[6]) : sh.flash[(size_t)i], l = m ? 0.0f : jmax(sel ? 0.62f : 0.0f, f);
            auto P = [&](float u, float v) { return Point<float>(x + tx * u + nx * v, y + ty * u + ny * v); };
            Path p; p.startNewSubPath(P(-L, -B)); p.lineTo(P(L, -B)); p.lineTo(P(L + B * 1.15f, B)); p.lineTo(P(-L - B * 1.15f, B)); p.closeSubPath();
            if (l > 0) for (int k = 10; k > 0; --k) { g.setColour(look::GLOW.withAlpha(0.024f * l)); g.strokePath(p, PathStrokeType((float)k * 3.4f, PathStrokeType::curved)); }
            g.setColour(Colours::black.withAlpha(0.8f)); g.strokePath(p, PathStrokeType(3.4f)); g.setColour(Colour(0xff171a14).interpolatedWith(look::GLOW, l * 0.92f)); g.fillPath(p);
            if (l > 0) { Path w; w.startNewSubPath(P(-L * 0.8f, 0)); w.lineTo(P(L * 0.8f, 0)); g.setColour(Colours::white.withAlpha(0.55f * l)); g.strokePath(w, PathStrokeType(3.0f, PathStrokeType::curved, PathStrokeType::rounded)); }
            Graphics::ScopedSaveState s(g); float rot = a + look::PI / 2; if (ny > 0.1f) rot += look::PI; const float ax = x + nx * 21, ay = y + ny * 21; g.addTransform(AffineTransform::rotation(rot, ax, ay));
            const int e = pr.engineOf(i); look::text(g, String(i + 1) + "  " + ENGINE_NAME[e] + (i == 5 && pr.sel.load() == 6 ? " 7" : "") + (m ? "  MUTED" : ""), ax, ay, 14, m ? look::INK.withAlpha(0.35f) : (sel ? look::lit() : look::INK), true, 0.16f, 170);
        }
    }
    void hexagon(Graphics &g)
    {
        const float cx = CX, cy = look::HEXY; const int v = sh.voice(), tr = pr.sel.load(); Graphics::ScopedSaveState ss(g); g.reduceClipRegion(look::hexPath(cx, cy, look::HEXR, false));
        /* the last hit of this voice turned round into a ring, clockwise */
        Path ring, inner; const int n = pr.core.scopeLen.load(); float pk = 0.05f; for (int i = 0; i < n; ++i) pk = jmax(pk, std::abs(pr.core.scope[i].load()));
        for (int i = 0; i <= Core::NW; ++i) { const float t = (float)i / (float)Core::NW, a = -look::PI / 2 + t * 2 * look::PI, y = i < n ? pr.core.scope[i].load() / pk * jmin(1.0f, (1 - t) * 14) * jmin(1.0f, 0.35f + pk) : 0.0f, r = 132 + 34 * jlimit(-0.75f, 1.0f, y); const Point<float> q(cx + std::cos(a) * r, cy + std::sin(a) * r); i ? ring.lineTo(q) : ring.startNewSubPath(q); }
        inner.addEllipse(cx - 132, cy - 132, 264, 264); g.setColour(look::GLOW.withAlpha(0.13f)); g.strokePath(inner, PathStrokeType(1)); look::glow(g, ring, 1.5f, 0.75f + 0.25f * sh.flash[(size_t)tr]);
        g.setColour(look::GLOW.withAlpha(0.13f)); g.drawEllipse(cx - 104, cy - 104, 208, 208, 1); const auto &t = shown.t[tr]; if (pr.playing()) { const float f = (float)std::fmod(pr.beat.load() * 4 / t.len, 1.0); Path ph; look::arc(ph, cx, cy, 104, 0, jmax(0.02f, f * 2 * look::PI)); look::glow(g, ph, 1.6f, 0.8f); }
        const bool turned = sh.lastPar >= 0 && Time::getMillisecondCounter() - sh.lastAt < 1500; const auto dim = look::GLOW.withAlpha(0.8f); int i = sh.lastPar;
        look::text(g, TRACK_NAME[tr], cx, cy - 74, 15, dim, true, 0.18f, 170); look::text(g, ENGINE_NAME[pr.engineOf(v)], cx, cy - 40, 38, look::lit(), true, 0.08f, 186);
        if (turned) {
            const auto &d = defs()[(size_t)i]; String val = pr.textOf(i); if (sh.hold >= 0 && d.voice == v) { if (auto *l = t.s[sh.hold].find(d.p)) val = pr.textAt(i, l->v); }
            look::text(g, pr.labelOf(i), cx, cy + 2, 14, dim, true, 0.18f, 190); look::text(g, val, cx, cy + 34, val.length() > 6 ? 28.0f : 42.0f, look::lit(), false, 0.0f, 188);
        } else { look::text(g, "PATTERN " + String(pr.cur.load() + 1).paddedLeft('0', 2), cx, cy + 4, 15, dim, true, 0.18f, 190); look::text(g, String(pr.bpmNow.load(), 1), cx, cy + 34, 34, look::lit(), false, 0.0f, 180); look::text(g, "BPM", cx, cy + 62, 13, look::GLOW.withAlpha(0.7f), true, 0.18f, 100); }
        look::glass(g, cx, cy);
    }
};
} // namespace
std::unique_ptr<Component> makePanel(Shared &s) { return std::make_unique<Panel>(s); }
} // namespace ui
