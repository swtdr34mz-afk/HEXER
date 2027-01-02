/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "../dsp/HxEngine.h"
#include "../dsp/HxKits.h"
#include "../common/SwtdMidiLearn.h"
#include "../common/SwtdStems.h"
#include <array>
#include <functional>
#include <limits>

class HexerProcessor : public juce::AudioProcessor, public swtd::stems::Host, public swtd::MidiLearnHost
{
public:
    /* STEMS: every track as its own WAV, and the mix (common/SwtdStems.h) */
    swtd::stems::Job stemJob() override;
    void stemSetup(juce::AudioProcessor &copy, bool split) override;
    HexerProcessor();
    ~HexerProcessor() override = default;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HEXER"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return wrapperType == wrapperType_VST3 ? std::numeric_limits<double>::infinity() : 6.0; }
    int getNumPrograms() override { return hxp::NKIT + (int)user.size(); }
    int getCurrentProgram() override { return program.load(); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    swtd::MidiLearn midiLearn;

    std::vector<juce::AudioParameterFloat *> par;
    float value(int i) const { return par[(size_t)i]->get(); }
    void set(int i, float v);                       /* one complete gesture (the host hears it) */
    int engineOf(int v) const { return hxp::engineIndex(value(hxp::vi(v, hxp::V_ENGINE))); }
    void setEngine(int v, int e);                   /* with the engine's own start values */
    juce::String textOf(int i) const;
    juce::String textAt(int i, float v) const;
    juce::String labelOf(int i) const;

    /* the patterns: edited on the message thread, taken over by the audio thread at its next block */
    hxp::Pattern pattern(int i) const { const juce::SpinLock::ScopedLockType l(lock); return pats[(size_t)i]; }
    hxp::Pattern current() const { return pattern(cur.load()); }
    void edit(const std::function<void(hxp::Pattern &)> &);
    void setPattern(int i, const hxp::Pattern &);
    bool undo();
    bool redo();
    std::atomic<int> cur{0}, next{-1}, version{1};
    void selectPattern(int i) { if (playing()) next = i; else { cur = i; next = -1; ++version; } }
    std::vector<int> song;                          /* patterns in turn (under lock) */
    std::atomic<bool> songOn{false};
    void setSong(const std::vector<int> &s) { const juce::SpinLock::ScopedLockType l(lock); song = s; songAt = 0; }
    std::vector<int> songCopy() const { const juce::SpinLock::ScopedLockType l(lock); return song; }
    hxp::Pattern clip; bool clipFull = false;

    void hit(int track, float vel);                 /* a click on a voice */
    void play(bool on);
    bool playing() const { return hostPlaying.load() || internal.load(); }
    std::atomic<bool> internal{false}, hostPlaying{false}, rec{false}, dawMode{false}, outsAlsoMix{true};
    std::atomic<double> beat{0.0};                  /* since the pattern's step 1 */
    std::atomic<float> bpmNow{120.0f};
    hxp::Core core;
    void reloadKit() { setCurrentProgram(program.load()); }
    void setMorphKit(int k);
    std::atomic<int> morphKit{2};

    static juce::File kitFolder();
    void scanKits();
    bool saveKit(const juce::String &name);
    struct UserKit { juce::String name; juce::File file; };
    std::vector<UserKit> user;
    std::atomic<int> program{0};
    std::atomic<float> uiScale{0.75f};
    std::atomic<bool> uiScaleSet{false};
    std::atomic<int> view{0}, sel{0}, page{0}, pageSet{0};

private:
    static BusesProperties buses();
    void recNote(int t, int vel, int note, double at);
    juce::ValueTree tree() const;
    void load(const juce::ValueTree &);
    mutable juce::SpinLock lock;
    std::vector<hxp::Pattern> pats;
    struct Undo { int i; hxp::Pattern p; };
    std::vector<Undo> undos, redos;
    hxp::Pattern now; int nowVersion = 0, nowCur = -1;
    std::vector<float> morphVals, morphNow; std::atomic<int> morphVersion{1}; int morphSeen = 0;
    double clk = 0, internalBeat = 0, anchor = 0; bool clkRun = false, wasPlaying = false; size_t songAt = 0;
    juce::AbstractFifo fifo{64}; struct Tap { int t; float v; } taps[64];
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HexerProcessor)
};
