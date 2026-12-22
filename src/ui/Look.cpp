/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#include "Look.h"
#include "Poly.h"
#include "Render.h"
#include "BinaryData.h"
#include <cmath>
#include <map>
using namespace juce;
namespace look
{
static inline float cl(float x) { return jlimit(0.0f, 1.0f, x); }
static inline float ss(float a, float b, float x) { x = cl((x - a) / (b - a)); return x * x * (3 - 2 * x); }
static inline float hsh(int x, int y, uint32 s) { uint32 h = (uint32)x * 374761393u + (uint32)y * 668265263u + s * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xffffff) / 16777216.0f; }
static inline float vn(float x, float y, uint32 s) { const int ix = (int)std::floor(x), iy = (int)std::floor(y); const float fx = ss(0, 1, x - (float)ix), fy = ss(0, 1, y - (float)iy); return jmap(fy, jmap(fx, hsh(ix, iy, s), hsh(ix + 1, iy, s)), jmap(fx, hsh(ix, iy + 1, s), hsh(ix + 1, iy + 1, s))); }
/* the distance to a hexagon's edge (inside > 0); apothem ap, pointed: a corner up */
static float hexIn(float x, float y, float ap, bool pointed) { if (!pointed) std::swap(x, y); x = std::abs(x); y = std::abs(y); return ap - jmax(x, x * 0.5f + y * 0.8660254f); }
Path hexPath(float cx, float cy, float R, bool pointed) { Path p; for (int i = 0; i < 6; ++i) { const float a = PI / 3 * (float)i + (pointed ? PI / 6 : 0); const Point<float> q(cx + std::cos(a) * R, cy + std::sin(a) * R); i ? p.lineTo(q) : p.startNewSubPath(q); } p.closeSubPath(); return p; }
void glow(Graphics &g, const Path &p, float w, float a, Colour c, bool core)
{
    for (int i = 14; i >= 1; --i) { g.setColour(c.withAlpha(0.0195f * a)); g.strokePath(p, PathStrokeType(w + (float)(i * i) * 0.10f + (float)i * 0.45f, PathStrokeType::curved, PathStrokeType::rounded)); }
    if (core) { g.setColour(c.interpolatedWith(Colours::white, 0.38f).withAlpha(a)); g.strokePath(p, PathStrokeType(w, PathStrokeType::curved, PathStrokeType::rounded)); }
}
void etch(Graphics &g, const Path &p, float w, float a) { g.setColour(Colours::white.withAlpha(0.13f * a)); g.strokePath(p, PathStrokeType(w), AffineTransform::translation(0.7f, 0.9f)); g.setColour(Colours::black.withAlpha(0.62f * a)); g.strokePath(p, PathStrokeType(w)); }
void arc(Path &p, float cx, float cy, float r, float a, float b) { p.addCentredArc(cx, cy, r, r, 0, a, b, true); }

Fonts::Fonts()
{
    semi = Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, (size_t)BinaryData::FiraSansSemiBold_ttfSize);
    bold = Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, (size_t)BinaryData::FiraSansBold_ttfSize);
}
Font font(float px, bool b, float track) { SharedResourcePointer<Fonts> f; Font x(FontOptions(b ? f->bold : f->semi)); x.setHeight(px); x.setExtraKerningFactor(track); return x; }
void text(Graphics &g, const String &s, float cx, float cy, float px, Colour c, bool b, float track, float w)
{
    if (s.isEmpty()) return;
    auto f = font(px, b, track); const float have = GlyphArrangement::getStringWidth(f, s); if (have > w && have > 0) f.setHorizontalScale(jmax(0.68f, w / have));
    g.setColour(c); g.setFont(f); g.drawText(s, Rectangle<float>(cx - w / 2 - 6, cy - px, w + 12, px * 2), Justification::centred, false);
}
/* a round part: its surface as a height over the panel, lit by one lamp up and to the left */
struct Mat { float h = 0, r = 0, g = 0, b = 0, gloss = 0, er = 0, eg = 0, eb = 0; };
template <typename F> static void part(Graphics &gg, float SC, float cx, float cy, float R, float shadow, F f)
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


static std::map<uint64, Image> &cache() { SharedResourcePointer<Fonts> f; if (f->images.size() > 900) f->images.clear(); return f->images;   /* (the editor holds the Fonts) */ }
/* a slim spun-metal knob's body: a finely knurled edge, the lamp's fan in its turned face */
Image spunBody(float d, uint32 s, float sc)
{
    const uint64 id = ((uint64)s << 32) ^ ((uint64)roundToInt(d * 10) << 12) ^ (uint64)roundToInt(sc * 100); auto &im = cache()[id]; if (im.isValid()) return im;
    const float R = d / 2, S = d + 2 * spunMargin; im = Image(Image::ARGB, roundToInt(S * sc), roundToInt(S * sc), true, SoftwareImageType()); Graphics g(im); g.addTransform(AffineTransform::scale(sc));
    part(g, sc, S / 2, S / 2, R, 20, [=](float x, float y) { Mat m; const float r = std::sqrt(x * x + y * y), a = std::atan2(y, x), t = r / R;
        if (t > 0.86f) { const float e = (t - 0.86f) / 0.14f; m.h = 8 - 5 * e * e + 0.38f * std::sin(a * 72 + hsh(1, 2, s) * 6) * ss(0.2f, 0.6f, e); m.r = 0.040f; m.g = 0.041f; m.b = 0.040f; m.gloss = 0.5f; return m; }
        m.h = 8 + (t > 0.80f ? 1.1f * (1 - ss(0.80f, 0.86f, t)) : 1.1f) - 1.5f * (1 - t * t);
        const float ln = 0.75f + 0.5f * hsh((int)(r * 7 + 1000), 3, s), w = a + 2.18f; const float fan = std::pow(std::abs(std::cos(w * 0.5f)), 18.0f) + 0.62f * std::pow(std::abs(std::sin(w * 0.5f)), 26.0f) + 0.16f * std::pow(std::abs(std::sin(w)), 30.0f);
        const float th = vn(x * 0.13f + 9, y * 0.13f, s), k = 0.026f + 0.115f * fan * ln * (0.65f + 0.5f * th); m.r = k * 1.03f; m.g = k * 1.02f; m.b = k * 0.97f; m.gloss = 0.05f;
        return m; });
    return im;
}
void spunFront(Graphics &g, float cx, float cy, float d, float v, bool centre, float lockV)
{
    const float R = d / 2, an = (-0.75f + 1.5f * v) * PI, sx = std::sin(an), sy = -std::cos(an);
    Path tr; arc(tr, cx, cy, R + 9, -0.75f * PI, 0.75f * PI); g.setColour(Colour(0xff050605)); g.strokePath(tr, PathStrokeType(3.6f, PathStrokeType::curved, PathStrokeType::rounded)); g.setColour(Colours::white.withAlpha(0.07f)); g.strokePath(tr, PathStrokeType(0.7f), AffineTransform::translation(0.5f, 2.2f));
    if (centre || v > 0.002f) { Path l; arc(l, cx, cy, R + 9, centre ? jmin(0.0f, an) : -0.75f * PI, centre ? jmax(0.02f, an) : an); glow(g, l, 1.8f, 0.95f); }
    if (lockV >= 0) { const float b = (-0.75f + 1.5f * lockV) * PI; const Point<float> q(cx + std::sin(b) * (R + 9), cy - std::cos(b) * (R + 9)); g.setColour(Colours::white); g.fillEllipse(q.x - 2.6f, q.y - 2.6f, 5.2f, 5.2f); }
    Path p; p.startNewSubPath(cx + sx * R * 0.40f, cy + sy * R * 0.40f); p.lineTo(cx + sx * R * 0.76f, cy + sy * R * 0.76f); glow(g, p, jmax(1.6f, d * 0.026f), 1.0f);
}
/* a key with cut edges - a hexagon (h = 0) or a bar with pointed ends - black glass over a light */
static Image keyImage(float w, float h, float lit, uint32 id, float SC)
{
    const uint64 kid = 0x8000000000000000ull ^ ((uint64)id << 40) ^ ((uint64)roundToInt(w * 4) << 28) ^ ((uint64)roundToInt(h * 4) << 16) ^ ((uint64)roundToInt(SC * 100) << 4) ^ (lit > 0.5f ? 1u : 0u); auto &im = cache()[kid]; if (im.isValid()) return im;
    const bool hex = h == 0; const float ap = hex ? w / 2 : h / 2, HH = hex ? w / 1.7320508f : h / 2; const float M = 26, SW = w + 2 * M, SH = 2 * HH + 2 * M; const int NW = (int)std::ceil(SW * SC), NH = (int)std::ceil(SH * SC);
    auto in = [=](float x, float y) { return hex ? hexIn(x, y, ap, true) : jmin(ap - std::abs(y), (w / 2 - std::abs(x) - std::abs(y) * 0.5774f) * 0.866f); };
    im = Image(Image::ARGB, NW, NH, true, SoftwareImageType()); { Image::BitmapData bd(im, Image::BitmapData::writeOnly); const float lr = 0.26f, lg = 1.0f, lb = 0.03f;
    dfui::parallelRows(NH, [&](int py) { for (int qx = 0; qx < NW; ++qx) { float r = 0, gg = 0, b = 0, A = 0; for (int q = 0; q < 9; ++q) {
        const float x = ((float)qx + ((float)(q % 3) + .5f) / 3) / SC - SW / 2, y = ((float)py + ((float)(q / 3) + .5f) / 3) / SC - SH / 2, e = in(x, y);
        if (e < 0) { const float o = -e, gl = lit * (0.30f * std::exp(-o * 0.16f) + 0.35f * std::exp(-o * 0.6f)) * ss(M - 1, M * 0.55f, o), gap = o < 1.8f ? 0.9f : 0.0f, sh = jmax(gap, 0.6f * std::exp(-jmax(0.0f, -in(x - 2.5f, y - 4.0f)) * 0.22f) * ss(M - 1, M * 0.5f, o)); const float a = jmin(1.0f, gl + sh * (1 - gl)); r += lr * gl; gg += lg * gl; b += lb * gl; A += a; continue; }
        const float bev = 1 - ss(0.0f, 3.0f, e); float gx = in(x + .3f, y) - in(x - .3f, y), gy = in(x, y + .3f) - in(x, y - .3f); const float edge = bev * jmax(0.0f, (gx * 0.6f + gy * 0.8f)) * 0.55f, dk = bev * jmax(0.0f, -(gx * 0.6f + gy * 0.8f));
        const float sheen = 0.030f * ss(0.15f, -0.9f, y / HH + 0.35f * x / w) + 0.0015f * vn(x * 0.3f, y * 0.3f, id); float v = 0.013f + sheen + edge * 0.35f - dk * 0.006f + (hsh(qx, py, id) - .5f) * 0.003f; r += v; gg += v * 1.01f; b += v * 0.98f; A += 1;
        if (lit > 0) { const float n = hex ? std::sqrt(x * x + y * y) / HH : std::sqrt(x * x * 3.0f / (w * w) + y * y * 0.8f / (h * h)) * 1.4f, k = lit * (0.20f + 0.80f * std::exp(-n * n * 2.6f)) * (1 - 0.45f * bev), c = lit * 0.55f * std::exp(-n * n * 7.0f); r += lr * k + c; gg += lg * k + c * 0.3f; b += lb * k + c * 0.7f; } }
        if (A > 0) { auto to = [](float q) { return std::pow(cl(q), 1 / 2.2f); }; bd.setPixelColour(qx, py, Colour::fromFloatRGBA(to(r / A), to(gg / A), to(b / A), A / 9)); } } });
    }
    return im;
}
void key(Graphics &g, float cx, float cy, float w, float h, float lit, uint32 id, float sc, const String &s, float px, bool down)
{
    const float HH = h == 0 ? w / 1.7320508f : h / 2, M = 26, SW = w + 2 * M, SH = 2 * HH + 2 * M; const Rectangle<float> r(cx - SW / 2, cy - SH / 2 + (down ? 1.0f : 0.0f), SW, SH);
    if (lit < 0.98f) { g.setOpacity(1); g.drawImage(keyImage(w, h, 0, id, sc), r); }
    if (lit > 0.02f) { g.setOpacity(jmin(1.0f, lit)); g.drawImage(keyImage(w, h, 1, id, sc), r); g.setOpacity(1); }
    if (s.isNotEmpty()) text(g, s, cx, cy - 0.5f + (down ? 1.0f : 0.0f), px, lit > 0.5f ? Colour(0xff0a1604) : INK, true, 0.10f, w - 14);
}
/* a glass vial, its poison as high as the voice is loud; the steel collar is the fader */
void vial(Graphics &g, float x, float y0, float y1, float v, float live, uint32 s)
{
    const float w = 17; Rectangle<float> t(x - w / 2, y0, w, y1 - y0); const float ly = y1 - 5 - (y1 - y0 - 24) * v; Random rr((int)s);
    g.setColour(Colours::black.withAlpha(0.6f)); g.fillRoundedRectangle(t.expanded(4.5f), w / 2 + 4.5f); g.setColour(Colours::white.withAlpha(0.10f)); g.drawRoundedRectangle(t.expanded(4.5f).translated(0.3f, 0.8f), w / 2 + 4.5f, 0.9f);
    for (int i = 6; i >= 1; --i) { g.setColour(GLOW.withAlpha(0.018f * live)); g.fillRoundedRectangle(t.withTop(ly).expanded((float)i * 3.2f), w / 2 + (float)i * 3.2f); }
    ColourGradient gl(Colour(0xff11150e), t.getX(), 0, Colour(0xff050604), t.getRight(), 0, false); g.setGradientFill(gl); g.fillRoundedRectangle(t, w / 2);
    { Graphics::ScopedSaveState q(g); Path c; c.addRoundedRectangle(t.reduced(2), w / 2 - 2); g.reduceClipRegion(c);
      ColourGradient lq(GLOW.interpolatedWith(Colours::white, 0.30f * live).withMultipliedBrightness(0.45f + 0.55f * live), 0, ly, GLOW.withMultipliedBrightness(0.20f + 0.16f * live), 0, y1, false); lq.addColour(0.35, GLOW.withMultipliedBrightness(0.34f + 0.44f * live)); g.setGradientFill(lq); g.fillRect(t.withTop(ly));
      ColourGradient sd1(Colours::black.withAlpha(0.55f), t.getX(), 0, Colours::black.withAlpha(0.60f), t.getRight(), 0, false); sd1.addColour(0.36, Colours::transparentBlack); sd1.addColour(0.62, Colours::transparentBlack); g.setGradientFill(sd1); g.fillRect(t);
      g.setColour(GLOW.interpolatedWith(Colours::white, 0.6f).withAlpha(0.35f + 0.6f * live)); g.fillEllipse(x - w / 2 + 2, ly - 2.0f, w - 4, 4.4f);
      for (int i = 0; i < 9; ++i) { const float by = ly + 8 + rr.nextFloat() * (y1 - ly - 14), bx = x + (rr.nextFloat() - .5f) * (w - 9), br = 0.6f + 1.3f * rr.nextFloat(); g.setColour(Colours::white.withAlpha(0.10f + 0.28f * live)); g.drawEllipse(bx - br, by - br, 2 * br, 2 * br, 0.6f); } }
    g.setColour(Colours::white.withAlpha(0.34f)); g.fillRoundedRectangle(x - w / 2 + 3.2f, y0 + 9, 1.5f, (y1 - y0) * 0.62f, 0.8f); g.setColour(Colours::white.withAlpha(0.10f)); g.fillRoundedRectangle(x + w / 2 - 4.2f, y0 + 14, 1.1f, y1 - y0 - 34, 0.6f); g.setColour(Colours::white.withAlpha(0.16f)); g.drawRoundedRectangle(t, w / 2, 0.8f);
    /* the collar */
    const Rectangle<float> c(x - 17, ly - 6.5f, 34, 13); for (int i = 5; i > 0; --i) { g.setColour(Colours::black.withAlpha(0.11f)); g.fillRoundedRectangle(c.translated(1.5f, 3).expanded((float)i * 0.9f), 3 + (float)i * 0.6f); }
    ColourGradient m(Colour(0xff8f9389), 0, c.getY(), Colour(0xff1d1f1c), 0, c.getBottom(), false); m.addColour(0.18, Colour(0xffc9ccc0)); m.addColour(0.42, Colour(0xff585b54)); m.addColour(0.75, Colour(0xff2f312d)); g.setGradientFill(m); g.fillRoundedRectangle(c, 2.6f);
    for (int i = 0; i < 11; ++i) if (i < 4 || i > 6) { g.setColour(Colours::black.withAlpha(0.42f)); g.fillRect(c.getX() + 2.7f + (float)i * 2.8f, c.getY() + 1.5f, 1.1f, c.getHeight() - 3); }
    Path mk; mk.startNewSubPath(x - 4, ly); mk.lineTo(x + 4, ly); glow(g, mk, 1.7f, 0.4f + 0.6f * live);
}
/* the five engines' signs, after the alchemists' elements: fire, air, water, earth and the quintessence */
Path sign(int i, float cx, float cy, float r)
{
    Path p; const float h = r * 0.9f; auto tri = [&](float s) { p.startNewSubPath(cx, cy - h * s); p.lineTo(cx + r, cy + h * 0.8f * s); p.lineTo(cx - r, cy + h * 0.8f * s); p.closeSubPath(); };
    if (i < 2) tri(1); else if (i < 4) tri(-1); else { tri(1); p.addPath(hexPath(cx, cy + 1, r * 1.45f, true)); }
    if (i == 1) { p.startNewSubPath(cx - r, cy); p.lineTo(cx + r, cy); } if (i == 3) { p.startNewSubPath(cx - r, cy); p.lineTo(cx + r, cy); }
    return p;
}
void logo(Graphics &g)
{
    { Path p; const float x0 = 64, y0 = 48, h = 40, w = 34, a = 53; auto L = [&](int i, std::initializer_list<Point<float>> q) { bool f = true; for (auto k : q) { const Point<float> z(x0 + (float)i * a + k.x * w, y0 + k.y * h); f ? p.startNewSubPath(z) : p.lineTo(z); f = false; } };
      L(0, {{0, 0}, {0, 1}}); L(0, {{1, 0}, {1, 1}}); L(0, {{0, .5f}, {1, .5f}}); for (int i : {1, 3}) { L(i, {{1, 0}, {.22f, 0}, {0, .2f}, {0, .8f}, {.22f, 1}, {1, 1}}); L(i, {{0, .5f}, {.8f, .5f}}); } L(2, {{0, 0}, {1, 1}}); L(2, {{1, 0}, {0, 1}}); L(4, {{0, 1}, {0, 0}, {.78f, 0}, {1, .2f}, {1, .36f}, {.78f, .56f}, {0, .56f}}); L(4, {{.5f, .56f}, {1, 1}});
      g.setColour(Colours::black.withAlpha(0.8f)); g.strokePath(p, PathStrokeType(8.5f, PathStrokeType::mitered, PathStrokeType::butt)); g.setColour(Colours::white.withAlpha(0.10f)); g.strokePath(p, PathStrokeType(8.5f, PathStrokeType::mitered, PathStrokeType::butt), AffineTransform::translation(0.6f, 1.2f)); g.setColour(Colour(0xff070a05)); g.strokePath(p, PathStrokeType(8.0f, PathStrokeType::mitered, PathStrokeType::butt)); glow(g, p, 3.0f, 1.0f); }
}
/* the case with everything that never moves: blackened steel, its cut corners, the etched circle, the wire of the steps */
Image background(float sc, bool panel)
{
    Image img(Image::ARGB, roundToInt(W * sc), roundToInt(H * sc), true, SoftwareImageType()); Graphics g(img); g.addTransform(AffineTransform::scale(sc)); g.fillAll(Colour(0xff050604));
    Path cs; const float cut = 34; cs.startNewSubPath(cut, 0); cs.lineTo(W - cut, 0); cs.lineTo(W, cut); cs.lineTo(W, H - cut); cs.lineTo(W - cut, H); cs.lineTo(cut, H); cs.lineTo(0, H - cut); cs.lineTo(0, cut); cs.closeSubPath();
    g.reduceClipRegion(cs); g.drawImage(poly::face(W, H, sc, 4711), Rectangle<float>(0, 0, W, H)); { ColourGradient v(Colours::transparentBlack, W * 0.45f, H * 0.3f, Colours::black.withAlpha(0.38f), W, H, true); g.setGradientFill(v); g.fillRect(0.0f, 0.0f, W, H); }
    g.setColour(Colours::white.withAlpha(0.16f)); g.strokePath(cs, PathStrokeType(2.4f)); 
    if (panel) {
        const float cx = W / 2, cy = HEXY;
    { Path e; for (float r : {292.0f, 300.0f, 330.0f}) e.addEllipse(cx - r, cy - r, 2 * r, 2 * r); e.addPath(hexPath(cx, cy, 330, true)); e.addPath(hexPath(cx, cy, 330, false)); for (int i = 0; i < 72; ++i) { const float a = (float)i * PI / 36, r1 = i % 6 == 0 ? 316.0f : 307.0f; e.startNewSubPath(cx + std::cos(a) * 300, cy + std::sin(a) * 300); e.lineTo(cx + std::cos(a) * r1, cy + std::sin(a) * r1); } Graphics::ScopedSaveState s(g); g.reduceClipRegion(0, 0, (int)W, 664); etch(g, e, 1.3f, 0.75f); }
        logo(g); text(g, "SIX VOICE DRUM SYNTHESIZER", 191, 113, 13.5f, INK.withAlpha(0.7f), false, 0.145f, 300);
        { for (int i = 10; i > 0; --i) { g.setColour(Colours::black.withAlpha(0.07f)); g.fillPath(hexPath(cx + 3, cy + 6, HEXR + 12 + (float)i * 2, false)); }
          ColourGradient m(Colour(0xff6d716a), cx - HEXR, cy - HEXA, Colour(0xff131412), cx + HEXR * 0.6f, cy + HEXA, false); m.addColour(0.35, Colour(0xff34372f)); g.setGradientFill(m); g.fillPath(hexPath(cx, cy, HEXR + 11, false)); g.setColour(Colours::white.withAlpha(0.20f)); g.strokePath(hexPath(cx, cy, HEXR + 10.4f, false), PathStrokeType(0.9f)); g.setColour(Colours::black.withAlpha(0.85f)); g.fillPath(hexPath(cx, cy, HEXR + 3.5f, false));
          const Path hx = hexPath(cx, cy, HEXR, false); ColourGradient b(Colour(0xff0e1a07), cx, cy, Colour(0xff030402), cx, cy - HEXR, true); g.setGradientFill(b); g.fillPath(hx); }
        Path wi; wi.startNewSubPath(cx - 7.5f * 85.4f - 40, STEPY); wi.lineTo(cx + 7.5f * 85.4f + 40, STEPY); etch(g, wi, 2.2f, 1);
    }
    { auto t = ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, (size_t)BinaryData::swtdr34mztag_pngSize); g.setOpacity(0.85f); g.drawImage(t, Rectangle<float>(1232, 832, 180, 180 * 107.0f / 900), RectanglePlacement::centred); }
    return img;
}
/* the reflection in the hexagon's glass */
void glass(Graphics &g, float cx, float cy)
{
    ColourGradient l(Colours::white.withAlpha(0.10f), cx - 130, cy - HEXA, Colours::transparentWhite, cx - 20, cy - 20, false); Path rf; rf.startNewSubPath(cx - HEXR, cy); rf.lineTo(cx - HEXR / 2, cy - HEXA); rf.lineTo(cx + HEXR * 0.32f, cy - HEXA); rf.lineTo(cx - HEXR * 0.55f, cy + HEXA * 0.55f); rf.closeSubPath(); g.setGradientFill(l); g.fillPath(rf);
}
} // namespace look
