/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* HEXER's look: blackened steel, black glass, one colour of light (poison green). Everything that is lit by pixels
 * (knobs, keys, the case) is made once per window size and kept while a window is open. */
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
namespace look
{
constexpr float W = 1480, H = 880, HEXY = 268, HEXA = 186, HEXR = HEXA / 0.8660254f, STEPY = 744, PI = 3.14159265f;
const juce::Colour INK(0xffd6dacb), GLOW(0xff8dff2a);
inline juce::Colour lit() { return GLOW.interpolatedWith(juce::Colours::white, 0.40f); }
struct Fonts { Fonts(); juce::Typeface::Ptr semi, bold; std::map<juce::uint64, juce::Image> images; };
juce::Font font(float px, bool bold = false, float track = 0.05f);
void text(juce::Graphics &, const juce::String &, float cx, float cy, float px, juce::Colour c = INK, bool bold = false, float track = 0.05f, float w = 200);
juce::Path hexPath(float cx, float cy, float R, bool pointed);
void glow(juce::Graphics &, const juce::Path &, float w, float a, juce::Colour c = GLOW, bool core = true);
void etch(juce::Graphics &, const juce::Path &, float w, float a);
void arc(juce::Path &, float cx, float cy, float r, float a, float b);
constexpr float spunMargin = 30;
juce::Image spunBody(float d, juce::uint32 seed, float sc);
void spunFront(juce::Graphics &, float cx, float cy, float d, float v, bool centre, float lockV = -1);
void key(juce::Graphics &, float cx, float cy, float w, float h, float lit, juce::uint32 id, float sc, const juce::String &s = {}, float px = 12.5f, bool down = false);
void vial(juce::Graphics &, float x, float y0, float y1, float v, float live, juce::uint32 seed);
juce::Path sign(int engine, float cx, float cy, float r);
juce::Image background(float sc, bool panel);
void glass(juce::Graphics &, float cx, float cy);
}
