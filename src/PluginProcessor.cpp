/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "../common/SwtdFolder.h"
#include "../common/SwtdLink.h"
#include "../common/SwtdPresets.h"
using namespace hxp;

juce::AudioProcessor::BusesProperties HexerProcessor::buses()
{
    auto b = BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true);
    for (int v = 0; v < NV; ++v) b = b.withOutput("Voice " + juce::String(v + 1), juce::AudioChannelSet::stereo(), false);
    return b;
}
HexerProcessor::HexerProcessor() : AudioProcessor(buses()), pats((size_t)NPAT)
{
    for (int i = 0; i < NP; ++i) {
        const auto &d = defs()[(size_t)i];
        auto at = juce::AudioParameterFloatAttributes().withStringFromValueFunction([this, i](float v, int) { return textAt(i, v); });
        auto *p = new juce::AudioParameterFloat(juce::ParameterID(d.id, 1), d.name, juce::NormalisableRange<float>(0.0f, 1.0f, d.steps > 1 ? 1.0f / (float)(d.steps - 1) : 0.0f), d.def, at);
        addParameter(p); par.push_back(p);
    }
    scanKits();
    setMorphKit(2);
}
juce::String HexerProcessor::textOf(int i) const { return textAt(i, value(i)); }
juce::String HexerProcessor::textAt(int i, float v) const
{
    const auto &d = defs()[(size_t)i];
    if (d.voice < 0) return juce::String(gtext(d.p, v, 0));
    const int e = d.p == V_ENGINE || par.size() <= (size_t)i ? 0 : engineOf(d.voice);
    return juce::String(text(e, d.p, v));
}
juce::String HexerProcessor::labelOf(int i) const
{
    const auto &d = defs()[(size_t)i];
    if (d.voice >= 0) return hxp::labelOf(engineOf(d.voice), d.p);
    if (d.p >= G_FX1 && d.p <= G_FX4) { const int f = juce::roundToInt(value(gi(G_FXTYPE)) * 4); return FX_KNOB[f][d.p - G_FX1]; }
    return d.label;
}
void HexerProcessor::set(int i, float v)
{
    auto *p = par[(size_t)i];
    v = p->getNormalisableRange().snapToLegalValue(juce::jlimit(0.0f, 1.0f, v));
    if (p->get() == v) return;
    swtd::gestureBegin(p); p->setValueNotifyingHost(v); swtd::gestureEnd(p);
}
void HexerProcessor::setEngine(int v, int e)
{
    if (engineOf(v) == e) return;
    float x[NVP]; for (int p = 0; p < NVP; ++p) x[p] = value(vi(v, p));
    engineDefaults(e, x);
    for (int p = 0; p < NVP; ++p) set(vi(v, p), x[p]);
}
void HexerProcessor::setMorphKit(int k)
{
    k = juce::jlimit(0, juce::jmax(0, getNumPrograms() - 1), k);
    std::vector<float> v; Pattern p;
    if (k < NKIT) factoryKit(k, v, p);
    else {
        factoryKit(0, v, p);
        if (auto x = juce::XmlDocument::parse(user[(size_t)(k - NKIT)].file)) { auto t = juce::ValueTree::fromXml(*x).getChildWithName("KNOBS"); for (int i = 0; i < NP; ++i) v[(size_t)i] = (float)t.getProperty(juce::Identifier(defs()[(size_t)i].id), v[(size_t)i]); }
    }
    { const juce::SpinLock::ScopedLockType l(lock); morphVals = std::move(v); }
    morphKit = k; ++morphVersion;
}
void HexerProcessor::edit(const std::function<void(Pattern &)> &f)
{
    const int i = cur.load(); Pattern p = pattern(i);
    undos.push_back({i, p}); if (undos.size() > 100) undos.erase(undos.begin()); redos.clear();
    f(p); setPattern(i, p);
}
void HexerProcessor::setPattern(int i, const Pattern &p) { { const juce::SpinLock::ScopedLockType l(lock); pats[(size_t)i] = p; } ++version; }
bool HexerProcessor::undo() { if (undos.empty()) return false; auto u = undos.back(); undos.pop_back(); redos.push_back({u.i, pattern(u.i)}); setPattern(u.i, u.p); return true; }
bool HexerProcessor::redo() { if (redos.empty()) return false; auto u = redos.back(); redos.pop_back(); undos.push_back({u.i, pattern(u.i)}); setPattern(u.i, u.p); return true; }
void HexerProcessor::hit(int t, float v) { const auto w = fifo.write(1); if (w.blockSize1 > 0) taps[w.startIndex1] = {t, v}; else if (w.blockSize2 > 0) taps[w.startIndex2] = {t, v}; }
void HexerProcessor::play(bool on) { if (!hostPlaying.load()) internal = on; }

void HexerProcessor::prepareToPlay(double sr, int bs)
{
    core.prepare(sr); setLatencySamples(core.latency());
    morphNow.assign((size_t)NP, 0.0f); morphSeen = 0; clkRun = wasPlaying = false; juce::ignoreUnused(bs);
}
bool HexerProcessor::isBusesLayoutSupported(const BusesLayout &l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo() || !l.inputBuses.isEmpty()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (!l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false;
    return true;
}
void HexerProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buf.getNumSamples(); buf.clear();
    if (n == 0) return;
    for (int i = 0; i < NP; ++i) core.setParam(i, par[(size_t)i]->get());
    {
        const juce::SpinLock::ScopedTryLockType l(lock);
        if (l.isLocked()) {
            if (nowVersion != version.load() || nowCur != cur.load()) { nowVersion = version.load(); nowCur = cur.load(); now = pats[(size_t)nowCur]; }
            if (morphSeen != morphVersion.load() && morphVals.size() == morphNow.size()) { morphSeen = morphVersion.load(); std::copy(morphVals.begin(), morphVals.end(), morphNow.begin()); }
        }
    }
    core.setMorph(&morphNow);
    /* the clock: the host's while it plays, joined block to block; else our own */
    double bpm = bpmOf(value(gi(G_TEMPO))), ppq = 0; bool host = false, pos = false;
    if (wrapperType != wrapperType_Standalone) if (auto *ph = getPlayHead()) if (auto q = ph->getPosition()) {
        host = q->getIsPlaying(); if (host) if (auto b = q->getBpm()) bpm = *b;
        if (auto x = q->getPpqPosition()) { ppq = *x; pos = true; }
    }
    bpm = juce::jlimit(20.0, 400.0, bpm); bpmNow = (float)bpm;
    const double len = n * bpm / 60.0 / getSampleRate();
    if (dawMode.load()) { host = false; internal = false; }
    double a = 0, b = 0; bool run = false, fresh = false;
    if (host) {
        if (!pos) ppq = clkRun ? clk : 0;
        double err = ppq - clk;
        if (!clkRun || std::abs(err) > 0.03 + 0.25 * len) {
            const double lap = std::round((clk - ppq) * 96) / 96, grid = std::round(ppq * 96) / 96;
            if (clkRun) clk = std::abs(clk - lap - ppq) < 0.002 ? clk - lap : ppq; else clk = std::abs(ppq - grid) < 0.002 ? grid : ppq;
            err = ppq - clk; fresh = true;
        }
        a = clk; b = clk = a + len + juce::jlimit(-0.5 * len, 0.5 * len, err * juce::jmin(1.0, n / (0.05 * getSampleRate())));
        run = true; internal = false;
    } else if (internal.load()) { if (!wasPlaying) { internalBeat = 0; fresh = true; } a = internalBeat; b = internalBeat = a + len; run = true; }
    clkRun = host; hostPlaying = host;
    if (run && fresh) {
        if (songOn.load() && !wasPlaying) { const juce::SpinLock::ScopedTryLockType l(lock); if (l.isLocked() && !song.empty()) { songAt = 0; next = song[0]; } }
        if (next.load() >= 0) { const juce::SpinLock::ScopedTryLockType l(lock); if (l.isLocked()) { cur = next.exchange(-1); nowCur = cur; now = pats[(size_t)nowCur]; } }
        const double L = now.length() * 0.25;
        anchor = host ? std::floor(a / L + 1e-6) * L : 0;           /* (the song's bars and the pattern's step 1 fall together) */
        if (anchor < 0) anchor = 0;
    }
    wasPlaying = run;
    /* notes and clicks */
    for (const auto m : midi) {
        const auto msg = m.getMessage();
        if (midiLearn.handle(msg, *this)) continue;
        int nt, ln, st[NSTEP];
        if (swtd::link::readHostSteps(msg, nt, ln, st, NSTEP)) continue;
        if (msg.isNoteOn()) {
            int t = -1, note = 0; const int c = msg.getChannel();
            if (c >= 2 && c <= NT + 1) { t = c - 2; note = msg.getNoteNumber() - 60; }        /* channels 2-8: a track over the keyboard */
            else for (int i = 0; i < NT; ++i) if (TRACK_NOTE[i] == msg.getNoteNumber()) t = i;
            if (t < 0) continue;
            core.hit(t, msg.getVelocity(), note, m.samplePosition);
            if (rec.load() && run) recNote(t, msg.getVelocity(), note, a + (b - a) * m.samplePosition / n);
        } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) core.panic();
    }
    { const auto r = fifo.read(fifo.getNumReady()); auto f = [&](int s, int c) { for (int i = 0; i < c; ++i) { core.hit(taps[s + i].t, (int)(taps[s + i].v * 127), 0, 0); if (rec.load() && run) recNote(taps[s + i].t, (int)(taps[s + i].v * 127), 0, a); } }; f(r.startIndex1, r.blockSize1); f(r.startIndex2, r.blockSize2); }
    /* the pattern; at its end the queued one (or the song's next) takes over, on its sample */
    if (run) {
        double at = a; int s0 = 0; const float sw = value(gi(G_SWING));
        for (int guard = 0; guard < 64 && at < b - 1e-12; ++guard) {
            const double L = now.length() * 0.25, end = anchor + (std::floor((at - anchor) / L + 1e-9) + 1) * L, stop = juce::jmin(b, end);
            const int s1 = stop >= b ? n : juce::jlimit(s0, n, (int)std::lround((stop - a) / (b - a) * n));
            core.sequence(now, at, stop, s0, juce::jmax(1, s1 - s0), anchor, sw);
            if (end <= b + 1e-12) {
                const juce::SpinLock::ScopedTryLockType l(lock);
                if (l.isLocked()) {
                    if (songOn.load() && song.size() > 1 && next.load() < 0) { songAt = (songAt + 1) % song.size(); next = song[songAt]; }
                    if (next.load() >= 0) { const int q = next.exchange(-1); if (q != nowCur || songOn.load()) { cur = q; nowCur = q; nowVersion = version.load(); now = pats[(size_t)q]; anchor = end; } }
                }
            }
            at = stop; s0 = s1;
        }
        beat = b - anchor;
    }
    float *vo[2 * NV] = {}; bool any = false;
    for (int v = 0; v < NV; ++v) if (auto *bus = getBus(false, v + 1)) if (bus->isEnabled()) { auto x = getBusBuffer(buf, false, v + 1); if (x.getNumChannels() == 2) { vo[2 * v] = x.getWritePointer(0); vo[2 * v + 1] = x.getWritePointer(1); any = true; } }
    core.process(buf.getWritePointer(0), buf.getWritePointer(1), any ? vo : nullptr, n, bpm);
    midi.clear();
}
void HexerProcessor::recNote(int t, int vel, int note, double at)
{
    /* on the nearest step; written into the pattern that plays and the one that is kept (its lock never waits long) */
    const int k = (int)std::lround((at - anchor) * 4) % juce::jmax<int>(1, now.t[t].len); if (k < 0) return;
    auto w = [&](Pattern &p) { auto &s = p.t[t].s[k]; s.on = 1; s.vel = (juce::uint8)vel; s.note = (juce::int8)juce::jlimit(-24, 24, note); };
    const juce::SpinLock::ScopedTryLockType l(lock);
    if (l.isLocked()) { w(pats[(size_t)nowCur]); w(now); nowVersion = ++version; }
}

/* ------------------------------------------------------------------------------------------- the state --- */
static juce::String packPattern(const Pattern &p)
{
    juce::String s;
    for (auto &t : p.t) {
        s << (int)t.len << ":";
        for (int i = 0; i < NSTEP; ++i) { auto &x = t.s[i]; if (!x.on && !x.locked()) continue; s << i << "," << (int)x.on << "," << (int)x.vel << "," << (int)x.prob << "," << (int)x.rep << "," << (int)x.cond << "," << (int)x.note << "," << (int)x.micro; for (auto &l : x.lock) if (l.p != 255) s << "," << (int)l.p << "=" << juce::String(l.v, 4); s << ";"; }
        s << "|";
    }
    return s;
}
static Pattern unpackPattern(const juce::String &s)
{
    Pattern p; auto ts = juce::StringArray::fromTokens(s, "|", "");
    for (int t = 0; t < juce::jmin(NT, ts.size()); ++t) {
        if (ts[t].isEmpty()) continue;
        p.t[t].len = (juce::uint8)juce::jlimit(1, NSTEP, ts[t].upToFirstOccurrenceOf(":", false, false).getIntValue());
        for (auto &e : juce::StringArray::fromTokens(ts[t].fromFirstOccurrenceOf(":", false, false), ";", "")) {
            auto f = juce::StringArray::fromTokens(e, ",", ""); if (f.size() < 8) continue;
            const int i = f[0].getIntValue(); if (i < 0 || i >= NSTEP) continue; auto &x = p.t[t].s[i];
            x.on = f[1].getIntValue() != 0; x.vel = (juce::uint8)juce::jlimit(1, 127, f[2].getIntValue()); x.prob = (juce::uint8)juce::jlimit(0, 100, f[3].getIntValue()); x.rep = (juce::uint8)juce::jlimit(1, 8, f[4].getIntValue());
            x.cond = (juce::uint8)juce::jlimit(0, NCOND - 1, f[5].getIntValue()); x.note = (juce::int8)juce::jlimit(-24, 24, f[6].getIntValue()); x.micro = (juce::int8)juce::jlimit(-12, 12, f[7].getIntValue());
            for (int k = 8; k < f.size(); ++k) { const int q = f[k].upToFirstOccurrenceOf("=", false, false).getIntValue(); if (q > V_ENGINE && q < NVP) x.set(q, juce::jlimit(0.0f, 1.0f, f[k].fromFirstOccurrenceOf("=", false, false).getFloatValue())); }
        }
    }
    return p;
}
juce::ValueTree HexerProcessor::tree() const
{
    juce::ValueTree t("HEXER"), k("KNOBS"), q("PATTERNS"); t.setProperty("version", 1, nullptr);
    for (int i = 0; i < NP; ++i) k.setProperty(juce::Identifier(defs()[(size_t)i].id), value(i), nullptr);
    for (int i = 0; i < NPAT; ++i) { const auto p = pattern(i); if (!p.empty() || i == cur.load()) q.setProperty("p" + juce::String(i), packPattern(p), nullptr); }
    t.appendChild(k, nullptr); t.appendChild(q, nullptr);
    t.setProperty("cur", next.load() >= 0 ? next.load() : cur.load(), nullptr); t.setProperty("songOn", songOn.load(), nullptr);
    juce::StringArray s; for (int x : songCopy()) s.add(juce::String(x)); t.setProperty("song", s.joinIntoString(","), nullptr);
    return t;
}
void HexerProcessor::load(const juce::ValueTree &t)
{
    auto k = t.getChildWithName("KNOBS"), q = t.getChildWithName("PATTERNS");
    for (int i = 0; i < NP; ++i) { const float v = (float)k.getProperty(juce::Identifier(defs()[(size_t)i].id), defs()[(size_t)i].def); par[(size_t)i]->setValueNotifyingHost(std::isfinite(v) ? juce::jlimit(0.0f, 1.0f, v) : defs()[(size_t)i].def); }
    { std::vector<Pattern> x((size_t)NPAT); for (int i = 0; i < NPAT; ++i) x[(size_t)i] = unpackPattern(q["p" + juce::String(i)].toString()); const juce::SpinLock::ScopedLockType l(lock); pats.swap(x); }
    cur = juce::jlimit(0, NPAT - 1, (int)t["cur"]); next = -1; songOn = (bool)t["songOn"];
    std::vector<int> s; for (auto &x : juce::StringArray::fromTokens(t["song"].toString(), ",", "")) if (x.isNotEmpty()) s.push_back(juce::jlimit(0, NPAT - 1, x.getIntValue())); setSong(s);
    undos.clear(); redos.clear(); ++version;
}
void HexerProcessor::getStateInformation(juce::MemoryBlock &d)
{
    auto t = tree();
    t.setProperty("program", program.load(), nullptr); t.setProperty("morphKit", morphKit.load(), nullptr); t.setProperty("uiScale", uiScale.load(), nullptr); t.setProperty("uiScaleSet", uiScaleSet.load(), nullptr);
    t.setProperty("view", view.load(), nullptr); t.setProperty("sel", sel.load(), nullptr); t.setProperty("daw", dawMode.load() ? "1" : "0", nullptr);
    midiLearn.save(t, *this);
    std::vector<swtd::link::Voice> vs; const auto p = current(); bool extra = false;
    for (int i = 0; i < NT; ++i) {
        swtd::link::Voice v; v.name = TRACK_NAME[i]; v.length = p.t[i].len; v.note = TRACK_NOTE[i]; const int w = juce::jmin(i, NV - 1);
        for (int q : {V_VOL, V_COARSE, i == 6 ? V_DEC2 : V_DEC, V_FFRQ, V_DRIVE, V_R1, V_R2, V_PAN}) v.params.add(defs()[(size_t)vi(w, q)].name);
        for (int s = 0; s < p.t[i].len; ++s) { auto &x = p.t[i].s[s]; v.steps.push_back(x.on ? x.vel : 0); extra = extra || (x.on && (x.locked() || x.rep > 1 || x.prob < 100 || x.cond || x.note || x.micro)); }
        vs.push_back(v);
    }
    swtd::link::write(t, vs, "daw", "1"); swtd::link::extras(t, extra); swtd::link::seqView(t, "view", "2");
    if (auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void HexerProcessor::setStateInformation(const void *d, int n)
{
    auto x = getXmlFromBinary(d, n); if (!x) return;
    auto t = juce::ValueTree::fromXml(*x); if (!t.hasType("HEXER")) return;
    load(t); midiLearn.load(t, *this);
    program = juce::jlimit(0, juce::jmax(0, getNumPrograms() - 1), (int)t["program"]); setMorphKit((int)t.getProperty("morphKit", 2));
    uiScale = (float)t.getProperty("uiScale", 0.75f); uiScaleSet = (bool)t["uiScaleSet"]; view = juce::jlimit(0, 2, (int)t["view"]); sel = juce::jlimit(0, NT - 1, (int)t["sel"]); dawMode = t["daw"].toString() == "1";
}

/* -------------------------------------------------------------------------------------------- the kits --- */
juce::File HexerProcessor::kitFolder() { return swtd::folder::of("HEXER").getChildFile("Kits"); }
void HexerProcessor::scanKits() { user.clear(); for (auto &e : swtd::presets::scan(kitFolder(), "*.hexer")) user.push_back({e.file.getFileNameWithoutExtension(), e.file}); }
const juce::String HexerProcessor::getProgramName(int i) { return i < 0 ? juce::String() : (i < NKIT ? juce::String(KIT_NAME[i]) : (i - NKIT < (int)user.size() ? user[(size_t)(i - NKIT)].name : juce::String())); }
void HexerProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    if (i < NKIT) {
        std::vector<float> v; Pattern p; factoryKit(i, v, p);
        for (int k = 0; k < NP; ++k) if (k != gi(G_MAIN)) par[(size_t)k]->setValueNotifyingHost(v[(size_t)k]);
        if (i > 0 || pattern(cur.load()).empty()) edit([&](Pattern &q) { q = p; });
    } else if (auto x = juce::XmlDocument::parse(user[(size_t)(i - NKIT)].file)) { auto t = juce::ValueTree::fromXml(*x); if (t.hasType("HEXER")) load(t); }
    program = i; updateHostDisplay(ChangeDetails().withProgramChanged(true));
}
bool HexerProcessor::saveKit(const juce::String &name)
{
    auto n = juce::File::createLegalFileName(name.trim()); if (n.isEmpty()) return false;
    auto f = kitFolder(); f.createDirectory(); auto x = tree().createXml(); if (!x || !x->writeTo(f.getChildFile(n + ".hexer"))) return false;
    scanKits(); for (int i = 0; i < (int)user.size(); ++i) if (user[(size_t)i].name == n) program = NKIT + i;
    return true;
}
juce::AudioProcessorEditor *HexerProcessor::createEditor() { return new HexerEditor(*this); }
/* ---------------------------------------------------------------------------------------- the stems --- */
swtd::stems::Job HexerProcessor::stemJob()
{
    swtd::stems::Job j;
    j.product = "HEXER";
    j.mainIsMix = true;
    j.bpm = bpmNow.load();
    const auto sg = songCopy();
    j.song = songOn.load() && sg.size() > 1;
    if (j.song) {
        j.beats = 0.0;
        for (int p : sg) j.beats += pattern(p).length() * 0.25;
    } else {
        j.beats = current().length() * 0.25;
        j.name = "Pattern " + juce::String(cur.load() + 1);
    }
    return j;
}

void HexerProcessor::stemSetup(juce::AudioProcessor &copy, bool split)
{
    auto &c = static_cast<HexerProcessor &>(copy);
    c.dawMode = false;
    juce::ignoreUnused(split);   /* (a voice's own output is a copy: the main output keeps the whole mix) */
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new HexerProcessor(); }
