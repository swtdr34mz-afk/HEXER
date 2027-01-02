/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
#include "PluginEditor.h"
using namespace juce;
static File sizeFile() { return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("HEXER").getChildFile("window.txt"); }
static void rememberSize(double s) { auto f = sizeFile(); f.getParentDirectory().createDirectory(); f.replaceWithText(String(s, 4)); }
static double lastSize(double d) { const double s = sizeFile().loadFileAsString().trim().getDoubleValue(); return s > 0.2 && s < 4 ? s : d; }
static float dens(Graphics &g) { return jmax(0.4f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 8.0f) / 8.0f); }

void KitBar::paint(Graphics &g)
{
    look::key(g, 68, 41, 84, 30, 0, 180, dens(g), "LOAD"); look::key(g, 344, 41, 84, 30, 0, 181, dens(g), "SAVE");
    Path k; const float x = 122, y = 41; k.startNewSubPath(x, y); k.lineTo(x + 9, y - 15); k.lineTo(x + 159, y - 15); k.lineTo(x + 168, y); k.lineTo(x + 159, y + 15); k.lineTo(x + 9, y + 15); k.closeSubPath();
    g.setColour(Colour(0xff050803)); g.fillPath(k); g.setColour(Colours::white.withAlpha(0.13f)); g.strokePath(k, PathStrokeType(0.9f), AffineTransform::translation(0.4f, 0.9f)); g.setColour(Colours::black); g.strokePath(k, PathStrokeType(1.2f));
    look::text(g, "<", x + 16, y, 15, look::GLOW.withAlpha(0.7f), true, 0, 20); look::text(g, ">", x + 152, y, 15, look::GLOW.withAlpha(0.7f), true, 0, 20); look::text(g, was, x + 84, y - 0.5f, 14, look::lit(), true, 0.08f, 112);
}
void KitBar::mouseDown(const MouseEvent &e)
{
    const float x = e.position.x; const int n = pr.getNumPrograms(); if (std::abs(e.position.y - 41) > 18) return;
    if (x < 112) menu(); else if (x > 300) save(); else if (x < 152) pr.setCurrentProgram((pr.getCurrentProgram() + n - 1) % n); else if (x > 260) pr.setCurrentProgram((pr.getCurrentProgram() + 1) % n); else menu();
}
void KitBar::menu()
{
    PopupMenu m; m.addSectionHeader("KITS TO LEARN FROM"); for (int i = 0; i < hxp::NKIT; ++i) m.addItem(1 + i, pr.getProgramName(i), true, pr.getCurrentProgram() == i);
    m.addSectionHeader("YOURS"); if (pr.user.empty()) m.addItem(-1, "(none yet: SAVE makes one)", false); for (int i = hxp::NKIT; i < pr.getNumPrograms(); ++i) m.addItem(1 + i, pr.getProgramName(i), true, pr.getCurrentProgram() == i);
    m.addSeparator(); m.addItem(5000, "Load this kit again"); m.addItem(5001, "Open the kits folder"); m.addItem(5002, "Read the folder again"); m.addSeparator(); m.addItem(5003, "DAW mode: the sequencer rests, notes play the voices", true, pr.dawMode.load());
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(this), [this, safe = SafePointer<KitBar>(this)](int r) { if (!safe || r <= 0) return; if (r == 5000) pr.reloadKit(); else if (r == 5001) { auto f = HexerProcessor::kitFolder(); f.createDirectory(); f.startAsProcess(); } else if (r == 5002) pr.scanKits(); else if (r == 5003) pr.dawMode = !pr.dawMode.load(); else pr.setCurrentProgram(r - 1); });
}
void KitBar::save()
{
    dlg = std::make_unique<AlertWindow>("SAVE KIT", "The sounds and all patterns, as your own kit:", MessageBoxIconType::NoIcon); const auto n = pr.getProgramName(pr.getCurrentProgram());
    dlg->addTextEditor("name", pr.getCurrentProgram() < hxp::NKIT ? "MY KIT" : n, "Name"); dlg->addButton("SAVE", 1, KeyPress(KeyPress::returnKey)); dlg->addButton("Cancel", 0, KeyPress(KeyPress::escapeKey));
    dlg->enterModalState(true, ModalCallbackFunction::create([this, safe = SafePointer<KitBar>(this)](int r) {
        if (!safe) return; const String name = dlg ? dlg->getTextEditorContents("name") : String(); if (dlg) dlg->setVisible(false);
        MessageManager::callAsync([safe] { if (safe) safe->dlg.reset(); });
        if (r == 1 && !pr.saveKit(name)) AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon, "SAVE KIT", "Could not write into " + HexerProcessor::kitFolder().getFullPathName());
    }), false);
}
void HexerEditor::Nav::paint(Graphics &g) { const char *n[3] = {"PANEL", "SOUND", "SEQ"}; const float x[3] = {38, 118, 186}; for (int i = 0; i < 3; ++i) look::text(g, n[i], x[i], 16, 15, i == at ? look::lit() : look::INK.withAlpha(0.6f), true, 0.14f, 80); }
void HexerEditor::Nav::mouseDown(const MouseEvent &e) { if (go) go(e.x < 78 ? 0 : (e.x < 154 ? 1 : 2)); }

HexerEditor::HexerEditor(HexerProcessor &p) : AudioProcessorEditor(p), pr(p), sh(p), kits(p), stems(p, p)
{
    addAndMakeVisible(stage);
    views[0] = ui::makePanel(sh); views[1] = ui::makeSound(sh); views[2] = ui::makeSeq(sh);
    for (auto &v : views) { stage.addChildComponent(*v); v->setBounds(0, 0, (int)look::W, (int)look::H); }
    stage.addAndMakeVisible(nav); nav.setBounds(60, 826, 220, 32); nav.go = [this](int v) { show(v); };
    /* STEMS: every voice as its own WAV (common/SwtdStems.h), on all three pages */
    stage.addAndMakeVisible(stems); stems.setBounds(Rectangle<int>(136, 84).withCentre({441, 842}));
    stems.paintFn = [](Graphics &g, Rectangle<float> r, const String &w, bool hot, bool down, bool) { look::key(g, r.getCentreX(), r.getCentreY(), 84, 30, hot ? 1.0f : 0.0f, 777u, g.getInternalContext().getPhysicalPixelScaleFactor(), w, 12.5f, down); };
    stage.addAndMakeVisible(kits); sh.openView = [this](int v) { show(v); }; sh.repaintAll = [this] { for (auto &v : views) v->repaint(); };
    p.core.scopeVoice = sh.voice(); show(p.view.load());
    const double W = look::W, H = look::H; auto area = Rectangle<int>(0, 0, 1920, 1080); if (auto *d = Desktop::getInstance().getDisplays().getPrimaryDisplay()) area = d->userArea;
    const double fit = jlimit(0.4, 2.5, jmin((area.getWidth() - 40) / W, (area.getHeight() - 90) / H)), kept = p.uiScale.load(); const bool set = p.uiScaleSet.load();
    setResizable(true, true); setResizeLimits((int)(W * 0.4), (int)(H * 0.4), (int)(W * fit), (int)(H * fit)); if (auto *c = getConstrainer()) c->setFixedAspectRatio(W / H);
    const double s = jlimit(0.4, fit, set ? kept : lastSize(jmin(1.0, fit * 0.72)));
    help.withManual(kManual, "HEXER"); addAndMakeVisible(help);
    sized = true; setSize(roundToInt(W * s), roundToInt(H * s));
    tips.setFinder([this](Component &c, Point<int> pt) -> swtd::Found { swtd::Found f; ignoreUnused(pt); if (auto *k = dynamic_cast<ui::Control *>(&c)) { const int i = k->index(); if (i >= 0) { f.param = pr.par[(size_t)i]; const auto &d = hxp::defs()[(size_t)i]; f.label = d.voice >= 0 && d.p >= hxp::V_R0 && d.p <= hxp::V_R6 ? pr.labelOf(i) : String(d.name).fromFirstOccurrenceOf(d.voice >= 0 ? " " : "", false, false); if (d.voice < 0) f.label = d.name; } } return f; });
    swtd::fitToScreen(*this); setWantsKeyboardFocus(true);
    welcome::firstRun("HEXER", false);
    if (welcome::pending("HEXER")) { welcome::Card::Info wi; wi.plugin = "HEXER"; wi.title = "HEXER"; wi.glow = look::GLOW; wi.signature = {"GIFTKUECHE", "ALRAUNE", "NACHTMAHR"}; card = std::make_unique<welcome::Card>(wi); card->onClose = [sp = Component::SafePointer<HexerEditor>(this)] { if (sp) sp->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds()); }
}
HexerEditor::~HexerEditor() { rememberSize(pr.uiScale.load()); pr.core.fill = false; }
void HexerEditor::show(int v) { v = jlimit(0, 2, v); pr.view = v; for (int i = 0; i < 3; ++i) views[i]->setVisible(i == v); nav.at = v; nav.repaint(); kits.setBounds(v == 0 ? Rectangle<int>(1050, 471, 412, 82) : Rectangle<int>(534, 801, 412, 82)); kits.toFront(false); nav.toFront(false); }
void HexerEditor::resized()
{
    const float s = (float)getWidth() / look::W; stage.setBounds(0, 0, (int)look::W, (int)look::H); stage.setTransform(AffineTransform::scale(s)); if (card) card->setBounds(getLocalBounds());
    help.kofiSide(1); help.place(1034.0f / look::W, 842.0f / look::H, 0.0155f);
    if (sized) { pr.uiScale = s; pr.uiScaleSet = true; rememberSize(s); }
}
bool HexerEditor::keyPressed(const KeyPress &k)
{
    if (k == KeyPress('z', ModifierKeys::commandModifier, 0)) return pr.undo(); if (k == KeyPress('z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0) || k == KeyPress('y', ModifierKeys::commandModifier, 0)) return pr.redo();
    if (k == KeyPress(KeyPress::escapeKey) && sh.hold >= 0) { sh.hold = -1; sh.repaintAll(); return true; }
    if (k == KeyPress(KeyPress::spaceKey) && pr.wrapperType == AudioProcessor::wrapperType_Standalone) { pr.play(!pr.internal.load()); return true; }
    return false;
}
