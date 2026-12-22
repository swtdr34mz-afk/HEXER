/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* the plugin itself without a DAW: its pictures while it plays (HexerShot <dir> [scale]) and what a host does to it */
#include "../src/PluginEditor.h"
#include <cstdio>
using namespace juce; using namespace hxp;
namespace juce { namespace detail { bool dispatchNextMessageOnSystemQueue(bool); } }
static void pump(int ms) { const auto e = Time::getMillisecondCounterHiRes() + ms; while (Time::getMillisecondCounterHiRes() < e) { while (detail::dispatchNextMessageOnSystemQueue(true)) {} Thread::sleep(1); } }
static int bad = 0;
#define CHECK(c, ...) do { if (!(c)) { ++bad; std::printf("FAIL "); } else std::printf("ok   "); std::printf(__VA_ARGS__); std::printf("\n"); } while (0)
struct Head : AudioPlayHead { double ppq = 0, bpm = 120; bool on = true; Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm(bpm); p.setPpqPosition(ppq); p.setIsPlaying(on); return p; } };
int main(int argc, char **argv)
{
    ScopedJuceInitialiser_GUI init; const File dir(File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : ".")); const float sc = argc > 2 ? String(argv[2]).getFloatValue() : 1.0f;
    {   /* a host loop: the steps of eight passes, none lost, none twice, at odd block sizes */
        for (int bs : {64, 480, 1024, 1023}) {
            HexerProcessor p; p.setPlayConfigDetails(0, 2, 48000, bs); p.prepareToPlay(48000, bs); Pattern q; q.t[0].len = 16; for (int i = 0; i < 16; ++i) q.t[0].s[i].on = 1; p.setPattern(0, q);
            Head h; h.bpm = 133; p.setPlayHead(&h); AudioBuffer<float> b(2, bs); MidiBuffer m; double t = 0; const double L = 4, d = bs * h.bpm / 60 / 48000; double run = 0; while (run < 32 - d) { h.ppq = std::round(t * 960) / 960; p.processBlock(b, m); t += d; run += d; if (t >= L) t -= L; } h.on = false; for (int i = 0; i < 20000 / bs + 2; ++i) p.processBlock(b, m);
            const int n = (int)p.core.hits[0].load(); CHECK(std::abs(n - 128) <= 1, "DAW loop, block %d: %d hits (128)", bs, n);
        }
    }
    {   /* patterns in turn, on their sample; the state comes back */
        HexerProcessor p; p.setPlayConfigDetails(0, 2, 48000, 512); p.prepareToPlay(48000, 512); Pattern a, b; a.t[0].len = 16; b.t[3].len = 16; for (int t = 0; t < NT; ++t) { a.t[t].len = b.t[t].len = 16; } for (int i = 0; i < 16; ++i) { a.t[0].s[i].on = 1; b.t[3].s[i].on = 1; } b.t[3].s[2].set(V_FFRQ, 0.3f); b.t[3].s[5].rep = 1; p.setPattern(0, a); p.setPattern(1, b); p.setSong({0, 1}); p.songOn = true; p.play(true);
        AudioBuffer<float> u(2, 512); MidiBuffer m; for (int i = 0; i < (int)(4 * 2 * 48000 / 512.0 * 0.999); ++i) p.processBlock(u, m); p.play(false); for (int i = 0; i < 10; ++i) p.processBlock(u, m);
        CHECK(p.core.hits[0].load() == 32 && p.core.hits[3].load() == 32, "song 1 > 2 twice: %u and %u hits (32, 32)", p.core.hits[0].load(), p.core.hits[3].load());
        p.set(vi(2, V_FFRQ), 0.41f); MemoryBlock mb; p.getStateInformation(mb); HexerProcessor r; r.setStateInformation(mb.getData(), (int)mb.getSize()); const auto z = r.pattern(1); CHECK(z.t[3].s[2].find(V_FFRQ) != nullptr && std::abs(z.t[3].s[2].find(V_FFRQ)->v - 0.3f) < 1e-3f && std::abs(r.value(vi(2, V_FFRQ)) - 0.41f) < 1e-4f && r.songCopy().size() == 2, "the project comes back");
        AudioProcessor *x = &p; auto lay = x->getBusesLayout(); for (int i = 1; i < lay.outputBuses.size(); ++i) lay.outputBuses.getReference(i) = AudioChannelSet::stereo(); CHECK(x->setBusesLayout(lay), "six voice outputs"); p.prepareToPlay(48000, 512); AudioBuffer<float> w(14, 512); MidiBuffer n; n.addEvent(MidiMessage::noteOn(1, 38, (uint8)110), 5); float pk = 0; for (int i = 0; i < 20; ++i) { p.processBlock(w, n); n.clear(); pk = jmax(pk, w.getMagnitude(8, 0, 512)); } CHECK(pk > 0.02f && w.getMagnitude(2, 0, 512) < 1e-4f, "note 38 on voice 4's own output (%.3f)", pk);
        n.addEvent(MidiMessage::noteOn(1, 36, (uint8)110), 5); p.prepareToPlay(48000, 512); int off = -1; for (int i = 0; i < 4 && off < 0; ++i) { p.processBlock(w, n); n.clear(); for (int k = 0; k < 512; ++k) if (std::abs(w.getSample(0, k)) > 0.02f) { off = i * 512 + k; break; } } CHECK(std::abs(off - 5 - p.getLatencySamples()) < 14, "a note sounds after %d samples, the latency told is %d", off - 5, p.getLatencySamples());
    }
    HexerProcessor p; p.setPlayConfigDetails(0, 2, 48000, 480); p.prepareToPlay(48000, 480); p.setCurrentProgram(1);
    std::unique_ptr<HexerEditor> e(static_cast<HexerEditor *>(p.createEditor())); for (auto *c : e->getChildren()) if (dynamic_cast<welcome::Card *>(c)) c->setVisible(false);
    e->setSize(roundToInt(look::W * sc), roundToInt(look::H * sc)); pump(200);
    AudioBuffer<float> b(2, 480); MidiBuffer m; auto run = [&](int n) { for (int i = 0; i < n; ++i) { p.processBlock(b, m); if (i % 3 == 0) pump(4); } pump(60); };
    auto snap = [&](const char *n) { auto im = e->createComponentSnapshot(e->getLocalBounds(), true, 1.0f); auto f = dir.getChildFile(n); f.deleteFile(); FileOutputStream o(f); PNGImageFormat().writeImageToStream(im, o); };
    p.sel = 1; p.core.scopeVoice = 1; p.play(true); run(130); snap("panel.png"); { const auto t0 = Time::getMillisecondCounterHiRes(); for (int i = 0; i < 10; ++i) e->createComponentSnapshot(e->getLocalBounds(), true, 1.0f); std::printf("one full picture: %.1f ms\n", (Time::getMillisecondCounterHiRes() - t0) / 10); }
    e->show(1); run(20); snap("sound.png"); e->show(2); run(37); snap("seq.png"); p.setCurrentProgram(2); p.sel = 3; run(60); e->show(0); run(120); snap("panel2.png");
    e.reset(); std::printf(bad ? "%d BAD\n" : "all fine\n", bad); return bad != 0;
}
