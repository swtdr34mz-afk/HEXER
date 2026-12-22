/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* A picture of the panel's design, before it is a panel: HexerPreview out.png [scale] */
#include <juce_graphics/juce_graphics.h>
#include "Poly.h"
#include "Render.h"
#include "Art.h"
#include "BinaryData.h"
#include <cmath>
using namespace juce;
static constexpr float W = 1480, H = 900;
static const Colour INK(0xffc9ccbc), DIM(0xff8b8f80), GREEN(0xff8dff2a);
static float SC = 2.0f;
static Typeface::Ptr semi, bold, inter;
static Font fnt(float px, Typeface::Ptr t, float track = 0.0f) { Font f(FontOptions(t).withPointHeight(px)); f.setHeight(px); f.setExtraKerningFactor(track); return f; }
static void put(Graphics &g, const Image &i, float cx, float cy) { g.setOpacity(1.0f); g.drawImage(i, Rectangle<float>(cx - (float)i.getWidth() / SC / 2, cy - (float)i.getHeight() / SC / 2, (float)i.getWidth() / SC, (float)i.getHeight() / SC)); }
static void label(Graphics &g, const String &s, float cx, float y, float px = 14, Colour c = INK, float w = 140) { g.setColour(c); g.setFont(fnt(px, semi, 0.06f)); g.drawText(s, Rectangle<float>(cx - w / 2, y, w, px * 1.3f), Justification::centred, false); }
static uint32 seedN = 77;
static void knob(Graphics &g, float cx, float cy, float d, float v, bool light = false)
{
    const float a = (-0.75f + 1.5f * v) * MathConstants<float>::pi;
    /* the scale: ticks printed around it, the way to the value lit from under the panel */
    for (int i = 0; i <= 20; ++i) {
        const float t = (float)i / 20.0f, b = (-0.75f + 1.5f * t) * MathConstants<float>::pi, r0 = d * 0.5f + 7, r1 = r0 + (i % 5 == 0 ? 6.0f : 3.5f);
        Line<float> l(cx + std::sin(b) * r0, cy - std::cos(b) * r0, cx + std::sin(b) * r1, cy - std::cos(b) * r1);
        g.setColour(DIM.withAlpha(i % 5 == 0 ? 0.8f : 0.5f)); g.drawLine(l, 1.1f);
    }
    put(g, poly::knob(d, !light, false, seedN += 31, SC, a, {cx, cy}), cx, cy);
    /* its pointer: a green inlay */
    const float r = d * 0.5f; Point<float> p0(cx + std::sin(a) * r * 0.50f, cy - std::cos(a) * r * 0.50f), p1(cx + std::sin(a) * r * 0.80f, cy - std::cos(a) * r * 0.80f);
    Path pp; pp.startNewSubPath(p0); pp.lineTo(p1);
    for (int i = 4; i >= 1; --i) { g.setColour(GREEN.withAlpha(0.045f)); g.strokePath(pp, PathStrokeType(2.4f + (float)i * 2.2f, PathStrokeType::curved, PathStrokeType::rounded)); }
    g.setColour(Colour(0xffc8ff8a)); g.strokePath(pp, PathStrokeType(2.4f, PathStrokeType::curved, PathStrokeType::rounded));
}
static void key(Graphics &g, float cx, float cy, float w, float h, float lit, const String &s = {}, float px = 12.5f)
{
    if (lit > 0.02f) {   /* the glow that falls on the metal around it */
        ColourGradient gr(GREEN.withAlpha(0.20f * lit), cx, cy, GREEN.withAlpha(0.0f), cx + w * 0.95f, cy, true);
        g.setGradientFill(gr); g.fillEllipse(cx - w * 0.95f, cy - w * 0.95f, w * 1.9f, w * 1.9f);
    }
    put(g, dfui::renderRectButton(w, h, seedN += 17, SC, GREEN, lit, true), cx, cy);
    if (s.isNotEmpty()) { g.setColour(lit > 0.4f ? Colour(0xff14240a) : INK); g.setFont(fnt(px, bold, 0.04f)); g.drawText(s, Rectangle<float>(cx - w / 2, cy - h / 2 - 1.5f, w, h), Justification::centred, false); }
}
static void plate(Graphics &g, Rectangle<float> r, const String &title)
{
    /* a sunk field, its rim engraved; the title in the gap */
    ColourGradient gr(Colours::black.withAlpha(0.30f), r.getX(), r.getY(), Colours::black.withAlpha(0.14f), r.getX(), r.getBottom(), false);
    g.setGradientFill(gr); g.fillRoundedRectangle(r, 9);
    g.setColour(Colours::black.withAlpha(0.55f)); g.drawRoundedRectangle(r, 9, 1.4f);
    g.setColour(Colours::white.withAlpha(0.055f)); g.drawRoundedRectangle(r.translated(0.8f, 1.2f), 9, 1.0f);
    g.setColour(INK); g.setFont(fnt(15, bold, 0.22f)); g.drawText(title, r.withHeight(22).translated(16, 9), Justification::topLeft, false);
}
static void glowText(Graphics &g, const String &s, Rectangle<float> r, float px, Justification j, float on = 1.0f)
{
    g.setFont(fnt(px, inter, 0.02f));
    for (auto o : {2.2f, 1.1f}) for (int k = 0; k < 8; ++k) { const float a = (float)k * MathConstants<float>::pi / 4; g.setColour(GREEN.withAlpha(0.035f * on)); g.drawText(s, r.translated(std::cos(a) * o, std::sin(a) * o), j, false); }
    g.setColour(GREEN.interpolatedWith(Colours::white, 0.25f).withAlpha(on)); g.drawText(s, r, j, false);
}
int main(int argc, char **argv)
{
    ScopedJuceInitialiser_GUI init; dfui::Workers workers;
    if (argc > 2) SC = String(argv[2]).getFloatValue();
    auto tf = [](const char *d, int n) { return Typeface::createSystemTypefaceFor(d, (size_t)n); };
    semi = tf(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize); bold = tf(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize); inter = tf(BinaryData::InterSemiBold_otf, BinaryData::InterSemiBold_otfSize);
    Image img(Image::ARGB, roundToInt(W * SC), roundToInt(H * SC), true, SoftwareImageType());
    Graphics g(img); g.addTransform(AffineTransform::scale(SC));
    g.drawImage(poly::face(W, H, SC, 4711), Rectangle<float>(0, 0, W, H));

    const Rectangle<float> vo(34, 112, 470, 474), mid(522, 34, 462, 552), en(1002, 112, 212, 474), pf(1232, 112, 214, 474), sq(34, 604, 1412, 258);
    plate(g, mid.withTrimmedTop(246), ""); plate(g, vo, "VOICES"); plate(g, en, "ENGINE"); plate(g, pf, "PERFORM"); plate(g, sq, "SEQUENCE");
    /* the logo: a worn vinyl label, a hair off straight */
    {
        Graphics::ScopedSaveState ss(g); g.addTransform(AffineTransform::rotation(-0.012f, 150, 68));
        Rectangle<float> r(38, 34, 262, 60);
        for (int i = 5; i > 0; --i) { g.setColour(Colours::black.withAlpha(0.07f)); g.fillRoundedRectangle(r.translated(1.2f, 1.8f).expanded((float)i * 0.7f), 4); }
        ColourGradient v(Colour(0xff1b1d18), r.getX(), r.getY(), Colour(0xff0f100d), r.getRight(), r.getBottom(), false); g.setGradientFill(v); g.fillRoundedRectangle(r, 4);
        g.setColour(Colours::white.withAlpha(0.16f)); g.drawLine(r.getX() + 4, r.getY() + 0.5f, r.getRight() - 4, r.getY() + 0.5f, 0.8f);
        Image t(Image::ARGB, roundToInt(262 * SC), roundToInt(60 * SC), true, SoftwareImageType());
        { Graphics q(t); q.addTransform(AffineTransform::scale(SC)); q.setColour(Colour(0xffd9dac6)); q.setFont(fnt(47, bold, 0.20f)); q.drawText("HEXER", Rectangle<float>(6, 1, 260, 58), Justification::centred, false); }
        { Image::BitmapData bd(t, Image::BitmapData::readWrite); Random rr(9);
          std::vector<std::array<float, 3>> chips; for (int i = 0; i < 150; ++i) chips.push_back({rr.nextFloat() * 262 * SC, (0.35f + 0.65f * rr.nextFloat()) * 60 * SC, (0.25f + 1.5f * rr.nextFloat() * rr.nextFloat()) * SC});
          for (int y = 0; y < bd.height; ++y) for (int x = 0; x < bd.width; ++x) { auto c = bd.getPixelColour(x, y); if (c.getAlpha() == 0) continue; float a = 0.92f; for (auto &k : chips) { const float dx = (float)x - k[0], dy = (float)y - k[1]; if (dx * dx + dy * dy < k[2] * k[2]) a *= 0.2f; } if (std::fmod((float)x * 0.31f + (float)y * 1.7f, 173.0f) < 0.9f) a *= 0.6f; bd.setPixelColour(x, y, c.withMultipliedAlpha(a)); } }
        g.setOpacity(1.0f); g.drawImage(t, r);
    }
    g.setColour(DIM); g.setFont(fnt(14, semi, 0.16f)); g.drawText("DRUM SYNTHESIZER", Rectangle<float>(318, 72, 190, 18), Justification::centredLeft, false);

    /* VOICES: the voice keys over their faders */
    const char *vn[7] = {"DRUM 1", "DRUM 2", "DRUM 3", "SNARE", "CYM", "HAT", "MAIN"};
    const float fv[7] = {0.82f, 0.60f, 0.52f, 0.74f, 0.40f, 0.58f, 0.80f}, meter[7] = {0.9f, 0, 0.0f, 0.45f, 0, 0.6f, 0.85f};
    for (int i = 0; i < 7; ++i) {
        const float x = vo.getX() + 43 + (float)i * 63.3f;
        if (i < 6) key(g, x, vo.getY() + 66, 46, 34, i == 0 ? 1.0f : meter[i] * 0.35f, i == 5 ? "6|7" : String(i + 1), 15);
        label(g, vn[i], x, vo.getY() + (i < 6 ? 92.0f : 58.0f), 13, i == 0 ? Colour(0xffc6f59a) : INK, 64);
        const float y0 = vo.getY() + 138, y1 = vo.getBottom() - 34;
        for (int k = 0; k <= 10; ++k) { const float y = y0 + (y1 - y0) * (float)k / 10; g.setColour(DIM.withAlpha(k % 5 == 0 ? 0.75f : 0.4f)); g.drawLine(x - 21, y, x - (k % 5 == 0 ? 11.0f : 14.0f), y, 1.1f); }
        Rectangle<float> s(x - 3.2f, y0 - 8, 6.4f, y1 - y0 + 16); g.setColour(Colour(0xff050505)); g.fillRoundedRectangle(s, 3.2f); g.setColour(Colours::white.withAlpha(0.10f)); g.drawRoundedRectangle(s.translated(0.4f, 0.7f), 3.2f, 0.7f);
        for (int k = 0; k < 14; ++k) { const float y = y1 - (y1 - y0) * (float)k / 13; const bool on = (float)k / 13 < meter[i]; const Rectangle<float> d(x + 21, y - 3.2f, 5, 6.4f);
            if (on) for (int e = 3; e > 0; --e) { g.setColour(GREEN.withAlpha(0.055f)); g.fillRoundedRectangle(d.expanded((float)e * 1.7f), 3 + (float)e); }
            g.setColour(on ? GREEN.interpolatedWith(Colours::white, 0.2f) : Colour(0xff10140c)); g.fillRoundedRectangle(d, 1.8f); }
        put(g, dfui::renderFaderCap(30, 46, 900u + (uint32)i * 13u, SC, i == 6 ? Colour(0xffb8ff70) : Colour(0xffd6d8c8), false), x, y1 - (y1 - y0) * fv[i]);
    }

    /* the display behind its old glass */
    {
        Rectangle<float> bz = mid.withHeight(232).reduced(4, 0), sc = bz.reduced(15);
        for (int i = 6; i > 0; --i) { g.setColour(Colours::black.withAlpha(0.06f)); g.fillRoundedRectangle(bz.translated(1.5f, 2.5f).expanded((float)i), 12); }
        ColourGradient b(Colour(0xff24261f), bz.getX(), bz.getY(), Colour(0xff0c0d0a), bz.getX(), bz.getBottom(), false); g.setGradientFill(b); g.fillRoundedRectangle(bz, 10);
        g.setColour(Colours::white.withAlpha(0.13f)); g.drawRoundedRectangle(bz.reduced(0.7f), 10, 1);
        ColourGradient sg(Colour(0xff0c1606), sc.getCentreX(), sc.getCentreY(), Colour(0xff040702), sc.getX(), sc.getY(), true); g.setGradientFill(sg); g.fillRoundedRectangle(sc, 6);
        Graphics::ScopedSaveState ss(g); g.reduceClipRegion(sc.toNearestInt());
        auto in = sc.reduced(14, 10);
        glowText(g, "DRUM 1", in.withHeight(20), 17, Justification::centredLeft); glowText(g, "MODAL", in.withHeight(20), 17, Justification::centred); glowText(g, "KIT 07  GIFTKUECHE", in.withHeight(20), 13, Justification::centredRight, 0.75f);
        g.setColour(GREEN.withAlpha(0.35f)); g.fillRect(in.getX(), in.getY() + 25, in.getWidth(), 1.0f);
        Rectangle<float> wv(in.getX(), in.getY() + 34, in.getWidth(), 82);
        Path p, e; for (int i = 0; i <= 820; ++i) { const float t = (float)i / 820, en1 = std::exp(-t * 4.6f), ph = 74 * t + 7 * (1 - std::exp(-t * 9)); const float y = en1 * (0.62f * std::sin(ph) + 0.28f * std::sin(ph * 2.76f) * std::exp(-t * 5) + 0.18f * std::sin(ph * 5.4f) * std::exp(-t * 9)); const float X = wv.getX() + t * wv.getWidth(), Y = wv.getCentreY() - y * 52; i ? p.lineTo(X, Y) : p.startNewSubPath(X, Y); const float Ye = wv.getCentreY() - en1 * 41; i ? e.lineTo(X, Ye) : e.startNewSubPath(X, Ye); }
        g.setColour(GREEN.withAlpha(0.28f)); { Path de; float dl[] = {4, 4}; PathStrokeType(1).createDashedStroke(de, e, dl, 2); g.fillPath(de); }
        for (auto w : {7.0f, 4.0f}) { g.setColour(GREEN.withAlpha(0.09f)); g.strokePath(p, PathStrokeType(w, PathStrokeType::curved)); }
        g.setColour(Colour(0xffc4ff86)); g.strokePath(p, PathStrokeType(1.5f, PathStrokeType::curved));
        const char *pn[4] = {"DAMPING", "STRUCTURE", "BRIGHT", "STRIKE"}, *pv[4] = {"1.8 s", "bar > bell", "71 %", "edge"}; const float pb[4] = {0.62f, 0.73f, 0.71f, 0.12f};
        for (int i = 0; i < 4; ++i) { Rectangle<float> c(in.getX() + (float)i * in.getWidth() / 4, in.getBottom() - 62, in.getWidth() / 4 - 8, 62); glowText(g, pn[i], c.withHeight(16), 12.5f, Justification::centredLeft, 0.7f); glowText(g, pv[i], c.withHeight(24).translated(0, 17), 18, Justification::centredLeft); g.setColour(GREEN.withAlpha(0.2f)); g.fillRect(c.getX(), c.getY() + 50, c.getWidth(), 3.0f); g.setColour(GREEN); g.fillRect(c.getX(), c.getY() + 50, c.getWidth() * pb[i], 3.0f); }
        ColourGradient top(Colours::white.withAlpha(0.05f), sc.getX(), sc.getY(), Colours::transparentWhite, sc.getX(), sc.getY() + 90, false); g.setGradientFill(top); g.fillRect(sc);
        ColourGradient lamp(Colours::white.withAlpha(0.075f), sc.getX() + 70, sc.getY() - 10, Colours::transparentWhite, sc.getX() + 250, sc.getY() + 60, true); g.setGradientFill(lamp); g.fillRect(sc);
        g.setOpacity(0.35f); g.drawImage(dfui::renderGlass(sc.getWidth(), sc.getHeight(), SC, 21), sc);
        dfui::drawDust(g, sc, 26, 5, SC);
    }
    const float kv[4] = {0.62f, 0.73f, 0.71f, 0.12f};
    for (int i = 0; i < 4; ++i) knob(g, mid.getX() + 65 + (float)i * 110.6f, mid.getY() + 325, 72, kv[i]);
    const char *sn[8] = {"OSC", "AMP", "PITCH", "FM", "CLICK", "FILTER", "LFO", "OUT"};
    for (int i = 0; i < 8; ++i) key(g, mid.getX() + 65 + (float)(i % 4) * 110.6f, mid.getY() + 440 + (float)(i / 4) * 62, 92, 44, i == 0 ? 1.0f : 0.0f, sn[i], 15);

    /* ENGINE: a five-way selector, then the morph */
    {
        const float cx = en.getCentreX(), cy = en.getY() + 128; const char *nm[5] = {"DRUM", "SNARE", "CYM", "HAT", "MODAL"};
        put(g, poly::knob(78, true, false, 5150, SC, 0, {cx, cy}), cx, cy);
        for (int i = 4; i >= 0; --i) { g.setColour(i ? GREEN.withAlpha(0.045f) : Colour(0xffc8ff8a)); const float e = 1.2f + (float)i * 1.1f; g.fillRoundedRectangle(cx + 19.5f - e, cy - e, 12 + 2 * e, 2 * e, e); }
        for (int i = 0; i < 5; ++i) { const float a = (-0.5f + 0.25f * (float)i) * MathConstants<float>::pi, r = 66; const float x = cx + std::sin(a) * r, y = cy - std::cos(a) * r;
            fb_art::led(g, {x, y}, 3.6f, i == 4 ? 1.0f : 0.0f, GREEN); const float rr = 70 + 15; float lx = cx + std::sin(a) * rr, ly = cy - std::cos(a) * rr; if (i == 0) { lx = x; ly = y + 18; } if (i == 4) { lx = x; ly = y + 18; } if (i == 1) lx -= 8; if (i == 3) lx += 6; label(g, nm[i], lx, ly - 9, 13.5f, i == 4 ? Colour(0xffc6f59a) : INK, 70); }
        knob(g, cx, en.getY() + 270, 78, 0.35f, true); label(g, "MORPH", cx, en.getY() + 322, 15);
        key(g, cx - 48, en.getY() + 384, 78, 34, 0, "LOAD", 14); key(g, cx + 48, en.getY() + 384, 78, 34, 0, "SAVE", 14);
        key(g, cx - 48, en.getY() + 430, 78, 34, 0, "KIT", 14); key(g, cx + 48, en.getY() + 430, 78, 34, 0, "RELOAD", 13);
    }
    {
        const float cx = pf.getCentreX(), l = cx - 50, r = cx + 50;
        knob(g, cx, pf.getY() + 112, 92, 0.42f, true); label(g, "DJ FILTER", cx, pf.getY() + 172, 15); label(g, "LP", cx - 62, pf.getY() + 150, 13, DIM, 40); label(g, "HP", cx + 62, pf.getY() + 150, 13, DIM, 40);
        knob(g, l, pf.getY() + 242, 46, 0.3f); label(g, "RESO", l, pf.getY() + 280, 14); knob(g, r, pf.getY() + 242, 46, 0.55f); label(g, "CRUSH", r, pf.getY() + 280, 14);
        knob(g, l, pf.getY() + 342, 46, 0.62f); label(g, "FX", l, pf.getY() + 380, 14); knob(g, r, pf.getY() + 342, 46, 0.38f); label(g, "AMOUNT", r, pf.getY() + 380, 14);
        key(g, l, pf.getY() + 430, 78, 34, 0, "ROLL", 14); key(g, r, pf.getY() + 430, 78, 34, 0, "FILL", 14);
    }
    /* SEQUENCE */
    {
        const float x0 = sq.getX() + 44; const char *tn[8] = {"PLAY", "REC", "SHIFT", "COPY", "MUTE", "EUCLID", "PATT", "SONG"};
        for (int i = 0; i < 8; ++i) key(g, x0 + 10 + (float)(i % 4) * 70, sq.getY() + 74 + (float)(i / 4) * 48, 60, 36, i == 0 ? 1.0f : 0.0f, tn[i], i == 5 ? 12.5f : 13.5f);
        knob(g, x0 + 45, sq.getY() + 190, 46, 0.45f); knob(g, x0 + 185, sq.getY() + 190, 46, 0.2f); label(g, "TEMPO", x0 + 45, sq.getY() + 224, 14); label(g, "SWING", x0 + 185, sq.getY() + 224, 14);
        const int on[16] = {1, 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 1, 0};
        const float sx = sq.getX() + 352, dx = 66.2f;
        for (int i = 0; i < 16; ++i) { const float x = sx + (float)i * dx + (float)(i / 4) * 3.0f; const float lit = i == 6 ? 0.45f : (on[i] ? 1.0f : 0.0f); key(g, x, sq.getY() + 150, 56, 84, lit);
            g.setColour(i % 4 == 0 ? INK : DIM); g.setFont(fnt(14, bold)); g.drawText(String(i + 1), Rectangle<float>(x - 20, sq.getY() + 200, 40, 18), Justification::centred, false);
            if (i == 7 || i == 14) fb_art::led(g, {x, sq.getY() + 96}, 2.6f, 1.0f, GREEN); }
        for (int i = 0; i < 4; ++i) { key(g, sx + 15 * dx + 9 + 2 - (float)(3 - i) * 62, sq.getY() + 60, 52, 26, i == 0 ? 1.0f : 0.0f, String(i * 16 + 1) + "-" + String(i * 16 + 16), 12.5f); }
        label(g, "BAR", sx + 15 * dx + 11 - 3 * 62 - 52, sq.getY() + 51, 14, INK, 50);
    }
    { auto t = ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, (size_t)BinaryData::swtdr34mztag_pngSize); g.setOpacity(0.75f); g.drawImage(t, Rectangle<float>(W - 34 - 150, 868, 150, 150 * 107.0f / 900), RectanglePlacement::centred); g.setOpacity(1); }
    dfui::drawScratches(g, Rectangle<float>(300, 20, 200, 70), 3, 8, false);
    File o(File::getCurrentWorkingDirectory().getChildFile(String(argv[1]))); o.deleteFile(); FileOutputStream os(o); PNGImageFormat().writeImageToStream(img, os);
    return 0;
}
