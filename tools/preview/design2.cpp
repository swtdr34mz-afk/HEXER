/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* A picture of the panel's second design: HexerPreview out.png scale colour(hex) */
#include <juce_graphics/juce_graphics.h>
#include "Render.h"
#include "Art.h"
#include "BinaryData.h"
#include <cmath>
#include <map>
using namespace juce;
static constexpr float W = 1480, H = 822;
static const Colour INK(0xffeceae2);
static Colour GLOW(0xff8dff2a);
static float SC = 1.35f;
static Typeface::Ptr semi, bold;
static float cl(float x) { return jlimit(0.0f, 1.0f, x); }
static float ss(float a, float b, float x) { x = cl((x - a) / (b - a)); return x * x * (3 - 2 * x); }
static float hsh(int x, int y, uint32 s) { uint32 h = (uint32)x * 374761393u + (uint32)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xffffff) / 16777216.0f; }
static float vn(float x, float y, uint32 s) { const int ix = (int)std::floor(x), iy = (int)std::floor(y); const float fx = ss(0, 1, x - (float)ix), fy = ss(0, 1, y - (float)iy); return jmap(fy, jmap(fx, hsh(ix, iy, s), hsh(ix + 1, iy, s)), jmap(fx, hsh(ix, iy + 1, s), hsh(ix + 1, iy + 1, s))); }
static Font fnt(float px, bool b = false, float track = 0.05f) { Font f(FontOptions(b ? bold : semi)); f.setHeight(px); f.setExtraKerningFactor(track); return f; }
static void text(Graphics &g, const String &s, float cx, float cy, float px, Colour c = INK, bool b = false, float track = 0.05f, float w = 200) { g.setColour(c); g.setFont(fnt(px, b, track)); g.drawText(s, Rectangle<float>(cx - w / 2, cy - px, w, px * 2), Justification::centred, false); }

/* a round part: its surface as a height over the panel, lit by one lamp up and to the left */
struct Mat { float h = 0, r = 0, g = 0, b = 0, gloss = 0, er = 0, eg = 0, eb = 0; };
template <typename F> static void part(Graphics &gg, float cx, float cy, float R, float shadow, F f)
{
    for (int i = 14; i >= 1; --i) { const float t = (float)i / 14, e = R + shadow * 0.62f * t; gg.setColour(Colours::black.withAlpha(0.085f * (1.15f - t))); gg.fillEllipse(cx - e + shadow * 0.42f, cy - e + shadow * 0.62f, 2 * e, 2 * e); }
    gg.setColour(Colours::black.withAlpha(0.75f)); gg.fillEllipse(cx - R - 1.2f, cy - R - 0.8f, 2 * R + 2.4f, 2 * R + 2.8f);
    const float S = 2 * R + 4; const int N = (int)std::ceil(S * SC); Image im(Image::ARGB, N, N, true, SoftwareImageType()); Image::BitmapData bd(im, Image::BitmapData::writeOnly);
    const float e = 0.35f / SC; constexpr int Q = 3;
    dfui::parallelRows(N, [&](int py) { for (int px = 0; px < N; ++px) { float r = 0, g = 0, b = 0, a = 0;
        for (int q = 0; q < Q * Q; ++q) { const float x = ((float)px + ((float)(q % Q) + 0.5f) / Q) / SC - S / 2, y = ((float)py + ((float)(q / Q) + 0.5f) / Q) / SC - S / 2; if (x * x + y * y > R * R) continue;
            const Mat m = f(x, y); const float nx0 = -(f(x + e, y).h - f(x - e, y).h) / (2 * e), ny0 = -(f(x, y + e).h - f(x, y - e).h) / (2 * e), il = 1 / std::sqrt(nx0 * nx0 + ny0 * ny0 + 1), nx = nx0 * il, ny = ny0 * il, nz = il;
            const float d = jmax(0.0f, nx * -0.46f + ny * -0.60f + nz * 0.655f), hz = jmax(0.0f, nx * -0.253f + ny * -0.33f + nz * 0.91f);
            const float sky = 0.22f + 0.18f * (0.5f - 0.5f * ny), sp = m.gloss * (0.55f * std::pow(hz, 60.0f) + 0.10f * std::pow(hz, 9.0f)), k = sky + 0.95f * d;
            r += m.r * k + sp + m.er; g += m.g * k + sp + m.eg; b += m.b * k + sp * 0.98f + m.eb; a += 1; }
        if (a > 0) { auto to = [](float v) { return std::pow(cl(v), 1 / 2.2f); }; bd.setPixelColour(px, py, Colour::fromFloatRGBA(to(r / a), to(g / a), to(b / a), a / (Q * Q))); } } });
    gg.setOpacity(1); gg.drawImage(im, Rectangle<float>(cx - S / 2, cy - S / 2, (float)N / SC, (float)N / SC));
}
static uint32 sd = 100;
/* the four value knobs: a black ribbed skirt, a light cap, each worn its own way */
static void capKnob(Graphics &g, float cx, float cy, float d)
{
    const uint32 s = sd += 7; const float R = d / 2, c = R * 0.64f, tone = 0.40f + 0.06f * (hsh(1, 1, s) - 0.5f), ta = hsh(2, 2, s) * 6.28f, tx = std::cos(ta) * c * 0.35f, ty = std::sin(ta) * c * 0.35f, rot = hsh(3, 3, s);
    part(g, cx, cy, R, 26, [=](float x, float y) { Mat m; const float r = std::sqrt(x * x + y * y), a = std::atan2(y, x) + rot;
        if (r > c) { const float t = (r - c) / (R - c); m.h = 9 - 9 * t * t + 0.55f * std::sin(a * 44) * ss(0.12f, 0.4f, t); const float dirt = 0.012f * vn(x * 0.7f + 50, y * 0.7f, s) * ss(0.3f, 0.9f, t); m.r = 0.016f + dirt; m.g = 0.016f + dirt * 0.92f; m.b = 0.016f + dirt * 0.8f; m.gloss = 0.30f; if (r < c + 1.0f) { m.r = m.g = m.b = 0.004f; m.h -= 1.2f; m.gloss = 0; } }
        else { m.h = 12.0f - 1.5f * std::pow(r / c, 8.0f) - 0.9f * (1 - r * r / (c * c)); const float th = std::exp(-((x - tx) * (x - tx) + (y - ty) * (y - ty)) / (c * c * 0.35f)); const float gr = (hsh((int)(x * 9 + 400), (int)(y * 9 + 400), s) - 0.5f) * 0.05f * (1 - 0.6f * th), gm = 0.10f * ss(0.72f, 1.0f, r / c) * vn(a * 3, r * 0.4f, s); const float v = tone + gr - gm - 0.03f * th; m.r = v; m.g = v * 0.985f; m.b = v * 0.95f; m.gloss = 0.05f + 0.22f * th; }
        return m; });
}
/* a small black pot with a line across its top */
static void pot(Graphics &g, float cx, float cy, float d, float v)
{
    for (int i = 0; i <= 10; ++i) { const float b = (-0.75f + 0.15f * (float)i) * MathConstants<float>::pi, r0 = d / 2 + 6, r1 = r0 + (i % 5 == 0 ? 7.0f : 4.5f); g.setColour(INK.withAlpha(0.85f)); g.drawLine(cx + std::sin(b) * r0, cy - std::cos(b) * r0, cx + std::sin(b) * r1, cy - std::cos(b) * r1, 1.3f); }
    const uint32 s = sd += 7; const float R = d / 2, an = (-0.75f + 1.5f * v) * MathConstants<float>::pi, sx = std::sin(an), sy = -std::cos(an);
    part(g, cx, cy, R, 22, [=](float x, float y) { Mat m; const float r = std::sqrt(x * x + y * y), a = std::atan2(y, x) - an, t = r / R; const float fl = 0.5f + 0.5f * std::cos(a * 14);
        m.h = 11 - 11 * std::pow(t, 9.0f) - 1.6f * fl * ss(0.80f, 0.98f, t); const float gr = (hsh((int)(x * 9 + 300), (int)(y * 9 + 300), s) - 0.5f) * 0.008f; m.r = m.g = m.b = 0.021f + gr + 0.012f * vn(x * 0.2f, y * 0.2f, s) * (1 - t); m.gloss = 0.22f;
        const float al = x * sx + y * sy, ac = std::abs(x * sy - y * sx), li = (1 - ss(1.1f, 1.7f, ac)) * ss(R * 0.30f, R * 0.33f, al); m.r += 0.75f * li; m.g += 0.74f * li; m.b += 0.70f * li; return m; });
}
/* DATA: the big glossy one with its finger scallops */
static void dataKnob(Graphics &g, float cx, float cy, float d)
{
    for (int i = 0; i < 12; ++i) { const float b = (float)i * MathConstants<float>::pi / 6, r0 = d / 2 + 9, r1 = r0 + 10; g.setColour(INK.withAlpha(0.9f)); g.drawLine(cx + std::sin(b) * r0, cy - std::cos(b) * r0, cx + std::sin(b) * r1, cy - std::cos(b) * r1, 1.5f); }
    const float R = d / 2;
    part(g, cx, cy, R, 34, [=](float x, float y) { Mat m; const float r = std::sqrt(x * x + y * y), a = std::atan2(y, x) + 0.2f, t = r / R; const float sc = std::pow(0.5f + 0.5f * std::cos(a * 9), 3.0f) * ss(0.66f, 0.97f, t);
        m.h = 20 - 13 * std::pow(t, 6.0f) - 5.5f * sc; if (t < 0.70f) m.h += 1.6f - 2.0f * (1 - t * t / 0.49f); m.r = m.g = m.b = 0.012f; m.gloss = 0.95f;
        /* the window behind the player in its polish, broken by fingerprints */
        const float w1 = ss(0.0f, 0.22f, x / R + 0.56f) * (1 - ss(-0.20f, 0.10f, x / R + 0.02f)) * ss(-0.60f, -0.50f, y / R) * (1 - ss(-0.24f, -0.10f, y / R)), sm = 0.55f + 0.45f * vn(x * 0.11f, y * 0.11f, 77); if (t < 0.68f) { const float k = 0.030f * w1 * sm + 0.012f * vn(x * 0.3f, y * 0.9f, 5) * ss(0.5f, 0.8f, vn(x * 0.05f, y * 0.05f, 6)); m.er = k; m.eg = k; m.eb = k * 1.05f; }
        return m; });
}
/* a round key of frosted plastic, lit from inside */
static void button(Graphics &g, float cx, float cy, float d, float lit)
{
    const uint32 s = sd += 7; const float R = d / 2, wear = hsh(5, 5, s), ox = (hsh(6, 6, s) - 0.5f) * 0.12f * R, oy = (hsh(7, 7, s) - 0.5f) * 0.12f * R; cx += (hsh(8, 8, s) - 0.5f) * 0.6f; cy += (hsh(9, 9, s) - 0.5f) * 0.6f;
    if (lit > 0.02f) { const float e = R * 2.15f; ColourGradient q(GLOW.withAlpha(0.34f * lit), cx, cy, GLOW.withAlpha(0.0f), cx + e, cy, true); q.addColour(0.45, GLOW.withAlpha(0.25f * lit)); q.addColour(0.7, GLOW.withAlpha(0.07f * lit)); g.setGradientFill(q); g.fillEllipse(cx - e, cy - e, 2 * e, 2 * e); }
    g.setColour(Colour(0xff030303)); g.fillEllipse(cx - R - 2.4f, cy - R - 2.4f, 2 * R + 4.8f, 2 * R + 4.8f);
    const float lr = std::pow(GLOW.getFloatRed(), 2.2f), lg = std::pow(GLOW.getFloatGreen(), 2.2f), lb = std::pow(GLOW.getFloatBlue(), 2.2f);
    part(g, cx, cy, R, 5, [=](float x, float y) { Mat m; const float r = std::sqrt(x * x + y * y), t = r / R; m.h = R * 0.42f * std::sqrt(jmax(0.0f, 1 - t * t * 0.96f));
        const float gm = 0.05f * ss(0.7f, 1.0f, t) * vn(x * 0.5f + 9, y * 0.5f, s), v = (0.155f + 0.03f * (wear - 0.5f) - gm + (hsh((int)(x * 9 + 300), (int)(y * 9 + 300), s) - 0.5f) * 0.012f) * (1 - 0.95f * lit); m.r = v; m.g = v; m.b = v * 1.02f; m.gloss = (0.34f + 0.2f * wear) * (1 - 0.6f * lit);
        if (lit > 0) { const float q = std::sqrt((x - ox) * (x - ox) + (y - oy) * (y - oy)) / R, core = std::exp(-q * q * 3.2f), body = 0.34f + 0.66f * std::exp(-q * q * 1.1f); m.er = lit * (lr * body + 0.34f * core); m.eg = lit * (lg * body + 0.34f * core * (0.4f + 0.6f * lg)); m.eb = lit * (lb * body + 0.34f * core); }
        return m; });
}
/* the display's characters: 5 x 7, by columns */
static const std::map<char, std::array<uint8, 5>> &chars()
{
    static const std::map<char, std::array<uint8, 5>> c = {{'A',{0x7e,0x11,0x11,0x11,0x7e}},{'B',{0x7f,0x49,0x49,0x49,0x36}},{'C',{0x3e,0x41,0x41,0x41,0x22}},{'D',{0x7f,0x41,0x41,0x22,0x1c}},{'E',{0x7f,0x49,0x49,0x49,0x41}},{'F',{0x7f,0x09,0x09,0x09,0x01}},{'G',{0x3e,0x41,0x49,0x49,0x7a}},{'H',{0x7f,0x08,0x08,0x08,0x7f}},{'I',{0,0x41,0x7f,0x41,0}},{'J',{0x20,0x40,0x41,0x3f,0x01}},{'K',{0x7f,0x08,0x14,0x22,0x41}},{'L',{0x7f,0x40,0x40,0x40,0x40}},{'M',{0x7f,0x02,0x0c,0x02,0x7f}},{'N',{0x7f,0x04,0x08,0x10,0x7f}},{'O',{0x3e,0x41,0x41,0x41,0x3e}},{'P',{0x7f,0x09,0x09,0x09,0x06}},{'Q',{0x3e,0x41,0x51,0x21,0x5e}},{'R',{0x7f,0x09,0x19,0x29,0x46}},{'S',{0x46,0x49,0x49,0x49,0x31}},{'T',{0x01,0x01,0x7f,0x01,0x01}},{'U',{0x3f,0x40,0x40,0x40,0x3f}},{'V',{0x1f,0x20,0x40,0x20,0x1f}},{'W',{0x3f,0x40,0x38,0x40,0x3f}},{'X',{0x63,0x14,0x08,0x14,0x63}},{'Y',{0x07,0x08,0x70,0x08,0x07}},{'Z',{0x61,0x51,0x49,0x45,0x43}},{'0',{0x3e,0x51,0x49,0x45,0x3e}},{'1',{0,0x42,0x7f,0x40,0}},{'2',{0x42,0x61,0x51,0x49,0x46}},{'3',{0x21,0x41,0x45,0x4b,0x31}},{'4',{0x18,0x14,0x12,0x7f,0x10}},{'5',{0x27,0x45,0x45,0x45,0x39}},{'6',{0x3c,0x4a,0x49,0x49,0x30}},{'7',{0x01,0x71,0x09,0x05,0x03}},{'8',{0x36,0x49,0x49,0x49,0x36}},{'9',{0x06,0x49,0x49,0x29,0x1e}},{'.',{0,0x60,0x60,0,0}},{'%',{0x23,0x13,0x08,0x64,0x62}},{'-',{8,8,8,8,8}},{':',{0,0x36,0x36,0,0}},{'>',{0x41,0x22,0x14,0x08,0}}};
    return c;
}
int main(int argc, char **argv)
{
    ScopedJuceInitialiser_GUI init; dfui::Workers workers;
    SC = String(argv[2]).getFloatValue(); if (argc > 3) GLOW = Colour((uint32)(0xff000000u | (uint32)String(argv[3]).getHexValue32()));
    semi = Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, (size_t)BinaryData::FiraSansSemiBold_ttfSize); bold = Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, (size_t)BinaryData::FiraSansBold_ttfSize);
    Image img(Image::ARGB, roundToInt(W * SC), roundToInt(H * SC), true, SoftwareImageType()); Graphics g(img); g.addTransform(AffineTransform::scale(SC));
    {   /* the case: deep black powder coat, the lamp a soft pool in it, its edges rolled */
        Graphics::ScopedSaveState s(g); Path c; c.addRoundedRectangle(0, 0, W, H, 15); g.reduceClipRegion(c);
        g.drawImage(fb_art::powderFace((int)W, (int)H, SC, Colour(0xff121213), 0.22f, -0.05f), Rectangle<float>(0, 0, W, H));
        ColourGradient v(Colours::transparentBlack, W * 0.3f, 0, Colours::black.withAlpha(0.42f), W, H, true); g.setGradientFill(v); g.fillRect(0.0f, 0.0f, W, H);
        ColourGradient t(Colours::white.withAlpha(0.15f), 0, 0, Colours::transparentWhite, 0, 13, false); g.setGradientFill(t); g.fillRect(0.0f, 0.0f, W, 13.0f);
        ColourGradient b(Colours::transparentBlack, 0, H - 20, Colours::black.withAlpha(0.7f), 0, H, false); g.setGradientFill(b); g.fillRect(0.0f, H - 20, W, 20.0f);
        dfui::drawDust(g, {10, 10, W - 20, H - 20}, 90, 3, SC); dfui::drawScratches(g, {40, 40, 540, 80}, 2, 8, false); dfui::drawScratches(g, {600, 760, 700, 80}, 3, 12, false);
    }
    auto col = [](int i) { return 78.0f + 88.3f * (float)i; };
    /* the name */
    text(g, "HEXER", 306, 70, 74, INK, true, 0.16f, 520); text(g, "DIGITAL DRUM SYNTH", 306, 120, 19, INK, false, 0.24f, 460);
    /* the display */
    {
        Rectangle<float> r(58, 146, 496, 176); g.setColour(Colours::black.withAlpha(0.8f)); g.fillRoundedRectangle(r.expanded(5), 6); g.setColour(Colours::white.withAlpha(0.13f)); g.drawRoundedRectangle(r.expanded(5).translated(0.3f, 0.9f), 6, 1); g.setColour(Colour(0xff050505)); g.fillRoundedRectangle(r, 3);
        ColourGradient bg(GLOW.withAlpha(0.075f), r.getCentreX(), r.getCentreY(), GLOW.withAlpha(0.015f), r.getX(), r.getY(), true); g.setGradientFill(bg); g.fillRoundedRectangle(r, 3);
        const float p = 3.62f, cw = 6 * p, x0 = r.getCentreX() - (22 * cw - p) / 2;
        auto dots = [&](const String &s, float y, float on) { for (int i = 0; i < 22; ++i) { const char ch = i < s.length() ? (char)s[i] : ' '; auto it = chars().find(ch); for (int cx = 0; cx < 5; ++cx) for (int cy = 0; cy < 7; ++cy) { const bool l = it != chars().end() && ((it->second[(size_t)cx] >> cy) & 1); const Rectangle<float> d(x0 + (float)i * cw + (float)cx * p, y + (float)cy * p, p * 0.80f, p * 0.80f); if (l) { g.setColour(GLOW.withAlpha(0.10f * on)); g.fillEllipse(d.expanded(4.2f)); g.setColour(GLOW.withAlpha(0.15f * on)); g.fillEllipse(d.expanded(2.0f)); } g.setColour(l ? GLOW.interpolatedWith(Colours::white, 0.22f).withAlpha(on) : GLOW.withAlpha(0.035f)); g.fillRoundedRectangle(d, 0.5f); } } };
        dots("DRUM 1 MODAL   KIT 07", r.getY() + 13, 0.8f); dots("DAMP  STRC  BRGT  STRK", r.getBottom() - 78, 0.8f); dots("1.8S  BELL  71%   12", r.getBottom() - 42, 1.0f);
        for (int i = 0; i < 118; ++i) { const float t = (float)i / 118, y = std::exp(-t * 4.2f) * (0.7f * std::sin(60 * t + 5 * (1 - std::exp(-t * 9))) + 0.3f * std::sin(166 * t) * std::exp(-t * 5)); const float h = std::abs(y) * 20 + 0.8f; Rectangle<float> d(x0 + (float)i * 4.0f, r.getY() + 66 - h, 2.6f, 2 * h); g.setColour(GLOW.withAlpha(0.10f)); g.fillRect(d.expanded(2.4f)); g.setColour(GLOW.interpolatedWith(Colours::white, 0.15f).withAlpha(0.85f)); g.fillRect(d); }
        Graphics::ScopedSaveState s(g); g.reduceClipRegion(r.toNearestInt()); ColourGradient l(Colours::white.withAlpha(0.085f), r.getX() + 90, r.getY() - 30, Colours::transparentWhite, r.getX() + 300, r.getY() + 70, true); g.setGradientFill(l); g.fillRect(r); g.setOpacity(0.25f); g.drawImage(dfui::renderGlass(r.getWidth(), r.getHeight(), SC, 21), r); g.setOpacity(1);
    }
    for (int i = 0; i < 4; ++i) capKnob(g, 118 + 125.3f * (float)i, 402, 82);
    /* DATA, and the two for the stage */
    const float mx = (col(7) + col(8)) / 2; dataKnob(g, mx, 178, 132); text(g, "DATA", mx, 276, 18, INK, false, 0.12f);
    pot(g, col(7) - 6, 356, 56, 0.35f); pot(g, col(8) + 6, 356, 56, 0.5f); text(g, "MORPH", col(7) - 6, 408, 16.5f, INK, false, 0.08f); text(g, "DJ FILTER", col(8) + 6, 408, 16.5f, INK, false, 0.05f);
    /* the faders */
    const char *vn7[7] = {"DRUM 1", "DRUM 2", "DRUM 3", "SNARE", "CYM", "HATS", "MAIN"}; const float fv[7] = {0.86f, 0.70f, 0.52f, 0.80f, 0.46f, 0.62f, 0.78f};
    for (int i = 0; i < 7; ++i) { const float x = col(9 + i), y0 = 96, y1 = 412; text(g, vn7[i], x, 58, 17, INK, false, 0.05f, 100); Rectangle<float> s(x - 11, y0 - 14, 22, y1 - y0 + 28);
        g.setColour(Colour(0xff060606)); g.fillRoundedRectangle(s.expanded(9, 2), 4); g.setColour(Colours::white.withAlpha(0.085f)); g.drawRoundedRectangle(s.expanded(9, 2).translated(0.3f, 0.8f), 4, 1); g.setColour(Colour(0xff000000)); g.fillRoundedRectangle(s.reduced(7.5f, 6), 3);
        for (int k = 0; k <= 10; ++k) { const float y = y0 + (y1 - y0) * (float)k / 10; g.setColour(INK.withAlpha(k % 5 == 0 ? 0.75f : 0.35f)); g.fillRect(x + 11, y - 0.7f, k % 5 == 0 ? 7.0f : 4.5f, 1.4f); g.fillRect(x - 11 - (k % 5 == 0 ? 7.0f : 4.5f), y - 0.7f, k % 5 == 0 ? 7.0f : 4.5f, 1.4f); }
        auto c = dfui::renderFaderCap(34, 56, 900u + (uint32)i * 13u, SC, Colour(0xfff4f2ea), false); g.setOpacity(1); const float w = (float)c.getWidth() / SC, h = (float)c.getHeight() / SC; g.drawImage(c, Rectangle<float>(x - w / 2, y1 - (y1 - y0) * fv[i] - h / 2, w, h)); }
    /* the voice keys under them, BAR beside */
    const char *vk[9] = {"BAR <", "BAR >", "DRUM 1", "DRUM 2", "DRUM 3", "SNARE", "CYM", "CL HAT", "OP HAT"}; for (int i = 0; i < 9; ++i) { button(g, col(7 + i), 470, 27, i == 2 ? 1.0f : 0.0f); text(g, vk[i], col(7 + i), 501, 16, INK, false, 0.05f, 100); }
    /* functions in their frames */
    const char *fk[16] = {"SHIFT", "PLAY", "REC", "COPY", "VOICE", "PERF", "LOAD", "SAVE", "OSC", "AMP", "PITCH", "FM", "CLICK", "FILTER", "LFO", "MIX"};
    for (auto q : {std::pair<int, int>{0, 3}, {4, 7}, {8, 15}}) { g.setColour(INK.withAlpha(0.8f)); g.drawRoundedRectangle(col(q.first) - 39, 528, col(q.second) - col(q.first) + 78, 78, 9, 1.5f); }
    for (int i = 0; i < 16; ++i) { button(g, col(i), 556, 27, i == 1 || i == 4 || i == 8 ? 1.0f : 0.0f); text(g, fk[i], col(i), 588, 16, INK, false, 0.05f, 100); }
    /* the sixteen */
    const char *st[16] = {"DRUM 1", "DRUM 2", "DRUM 3", "SNARE", "CYM", "CL HAT", "OP HAT", "KIT", "ENGINE", "SONG", "PROJECT", "EUCLID", "RELOAD", "LAST STEP", "FX", "PATTERN"}; const float on[16] = {1, 0, 0, 0.35f, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0.0f};
    for (int i = 0; i < 16; ++i) { const float x = col(i), y = 668; Rectangle<float> f(x - 39, y - 39, 78, 78);
        if (i % 4 == 0) { ColourGradient q(Colour(0xffdedbd0), f.getX(), f.getY(), Colour(0xffb9b6ab), f.getRight(), f.getBottom(), false); g.setGradientFill(q); g.fillRoundedRectangle(f, 9); Random rr(i + 40); for (int k = 0; k < 26; ++k) { const float a = rr.nextFloat(), e = 0.6f + 1.8f * rr.nextFloat() * rr.nextFloat(); const bool sx = rr.nextBool(); g.setColour(Colour(0xff161617)); g.fillEllipse(sx ? f.getX() + a * 78 - e : (rr.nextBool() ? f.getX() : f.getRight()) - e, sx ? (rr.nextBool() ? f.getY() : f.getBottom()) - e : f.getY() + a * 78 - e, 2 * e, 2 * e); } }
        else { g.setColour(INK.withAlpha(0.8f)); g.drawRoundedRectangle(f, 9, 1.5f); }
        button(g, x, y, 58, on[i]); text(g, st[i], x, 724, 15.5f, INK, false, 0.02f, 100); }
    /* the foot */
    text(g, "PANEL     SOUND     SEQ", 200, 776, 19, INK.withAlpha(0.55f), true, 0.14f, 330); { Graphics::ScopedSaveState s(g); g.reduceClipRegion(30, 755, 122, 40); text(g, "PANEL     SOUND     SEQ", 200, 776, 19, GLOW.interpolatedWith(Colours::white, 0.3f), true, 0.14f, 330); }
    { auto t = ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, (size_t)BinaryData::swtdr34mztag_pngSize); g.setOpacity(0.92f); g.drawImage(t, Rectangle<float>(col(15) + 39 - 220, 763, 220, 220 * 107.0f / 900), RectanglePlacement::centred); }
    File o(File::getCurrentWorkingDirectory().getChildFile(String(argv[1]))); o.deleteFile(); FileOutputStream os(o); PNGImageFormat().writeImageToStream(img, os); return 0;
}
