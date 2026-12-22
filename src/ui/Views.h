/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* the three views, each 1480 x 880 units: PANEL (the machine), SOUND (every knob of the selected voice and the
 * effects at once), SEQ (all seven tracks with a lane for each step's details) */
#pragma once
#include "Look.h"
#include "../PluginProcessor.h"

namespace ui
{
struct Shared {                             /* what the views have in common */
    explicit Shared(HexerProcessor &p) : proc(p) {}
    HexerProcessor &proc;
    int hold = -1;                          /* a held step: knobs write its locks */
    int bar = 0;                            /* the 16 steps on show */
    bool shift = false, muteMode = false, follow = true;
    int lastPar = -1; juce::uint32 lastAt = 0;   /* the parameter the display shows */
    std::array<uint32_t, hxp::NT> seen{}; std::array<float, hxp::NT> flash{};
    std::function<void(int)> openView;
    std::function<void()> repaintAll;
    int voice() const { return juce::jmin(proc.sel.load(), hxp::NV - 1); }
    void select(int t) { proc.sel = t; hold = -1; proc.core.scopeVoice = juce::jmin(t, hxp::NV - 1); if (repaintAll) repaintAll(); }
    void touched(int i) { lastPar = i; lastAt = juce::Time::getMillisecondCounter(); }
};
/* a control bound to a parameter (which one may change): drag, wheel, double click, right click; with a step held it
 * writes that step's lock instead */
class Control : public juce::Component
{
public:
    explicit Control(Shared &s) : sh(s) { setWantsKeyboardFocus(false); }
    ~Control() override { release(); }
    std::function<int()> which;             /* the parameter now, -1: none */
    int index() const { return which ? which() : -1; }
    bool lockable() const;
    float shown() const;
    float lockValue() const;                /* the held step's lock, -1: none */
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::AudioProcessorParameter *param() const { const int i = index(); return i < 0 ? nullptr : sh.proc.par[(size_t)i]; }
    virtual float travel() const { return 190.0f; }   /* units for the whole range */
protected:
    void put(float v);
    void release();
    Shared &sh;
    juce::AudioProcessorParameter *held = nullptr;
    int heldIndex = -1; float startV = 0, last = 0, acc = 0;
};
std::unique_ptr<juce::Component> makePanel(Shared &);
std::unique_ptr<juce::Component> makeSound(Shared &);
std::unique_ptr<juce::Component> makeSeq(Shared &);
void euclidMenu(Shared &, juce::Component *);
void patternMenu(Shared &, juce::Component *);
void songMenu(Shared &, juce::Component *);
void stepMenu(Shared &, juce::Component *, int track, int step);
} // namespace ui
