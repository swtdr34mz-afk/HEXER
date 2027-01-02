/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#pragma once
#include "PluginProcessor.h"
#include "ManualText.h"
#include "TipsText.h"
#include "../common/SwtdWelcome.h"
#include "ui/Views.h"
#include "../common/SwtdPicture.h"
/* LOAD, the kit's name, SAVE (on the panel in their place on the right, in the other views at the bottom) */
class KitBar : public juce::Component, private juce::Timer
{
public:
    KitBar(HexerProcessor &p) : pr(p) { startTimerHz(8); }
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
private:
    void timerCallback() override { const auto t = pr.getProgramName(pr.getCurrentProgram()); if (t != was) { was = t; repaint(); } }
    void menu(); void save();
    HexerProcessor &pr; juce::String was; std::unique_ptr<juce::AlertWindow> dlg;
};
class HexerEditor : public juce::AudioProcessorEditor
{
public:
    explicit HexerEditor(HexerProcessor &);
    ~HexerEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff050604)); }
    void resized() override;
    bool keyPressed(const juce::KeyPress &) override;
    void show(int v);
private:
    struct Nav : juce::Component { std::function<void(int)> go; int at = 0; void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override; };
    HexerProcessor &pr;
    juce::SharedResourcePointer<look::Fonts> fonts;
    ui::Shared sh;
    juce::Component stage;
    std::unique_ptr<juce::Component> views[3];
    Nav nav; KitBar kits; swtd::stems::Key stems;
    std::unique_ptr<welcome::Card> card;
    bool sized = false;
    swtd::Tips tips{this, "hexer", kTips};
    swtd::ValueEntry values{this, tips};
    swtd::HelpButton help{"hexer"};
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
};
