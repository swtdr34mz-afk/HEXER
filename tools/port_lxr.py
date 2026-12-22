#!/usr/bin/env python3
"""Copies the sound engine of OpenElixir-02 into lxr/ and makes it run many times in one process.
   port_lxr.py <openelixir-02 checkout>
The firmware keeps its state in globals (there is one drum machine per box). A plugin runs several times in one host,
so every global the engine changes moves into HxState (lxr/host/hx_state.h), reached through a thread-local pointer;
the sources keep their names for them. The other edits: no arrays of variable length (MSVC has none), no memory
sections, the DJ filter on floats, the tempo as a float. Nothing that makes the sound is changed."""
import re, shutil, sys, pathlib
src = pathlib.Path(sys.argv[1]) / "Core"
root = pathlib.Path(__file__).resolve().parent.parent / "lxr"
for d in ("inc", "src"):
    shutil.rmtree(root / d, ignore_errors=True)
def rd(p): return p.read_bytes().decode("latin-1").replace("\r", "")
def wr(p, t):
    p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(t.encode("latin-1"))
for f in (src / "Inc").rglob("*.h"):
    rel = f.relative_to(src / "Inc")
    if rel.name in ("stm32f7xx_hal_conf.h", "stm32f7xx_it.h"): continue
    t = rd(f)
    if str(rel) in ("Soundengine/config.h", "main.h"):   # (no memory sections: Mach-O refuses them)
        t = re.sub(r"#define (INDTCMZ?|IN_ITCM_RAM) .*", r"#define \1", t)
    if rel.name == "DjFilter.h":
        t = t.replace("int32_t*", "float*").replace("int32_t *", "float *")
    wr(root / "inc" / rel, t)
S = "Soundengine/"; D = S + "DSPAudio/"
files = [D + f.name for f in (src / "Src" / D).glob("*.c") if f.name not in ("mixer.c", "automationNode.c")]
files += [D + "FX/" + n for n in ("Compressor.c", "Delay.c", "Distortion.c", "Ringmod.c")]
files += [S + "FxBus.c", S + "MIDI/ParameterArray.c", S + "MIDI/MidiParser.c", "Preset/initKit.c"]
# the definitions that moved into HxState
gone = """voiceSlots velocityModulators parameterArray fxBus osc_wavetableOctaves midiParser_activeNrpnNumber
midiParser_originalCcValues midiParser_selectedLfoVoice djFilter_value djFilter_reso djFilter_mod djFilter_ic1
djFilter_ic2 djFilter_pos djFilter_mode djFilter_coef""".split()
for rel in files:
    t = rd(src / "Src" / rel)
    for g in gone:
        t = re.sub(r"^(?!extern)(?!\s*//)\s*(?:[A-Za-z_][\w ]*\s)\b%s\b\s*(\[[^\]]*\])*\s*(=\s*(\{[^}]*\}|[^;]*))?;[^\n]*$" % g,
                   "/* (%s: in HxState) */" % g, t, flags=re.M)
    t = re.sub(r"\[size\]", "[OUTPUT_DMA_SIZE]", t)
    t = re.sub(r"^((?:IN_ITCM_RAM )?\s*)(?:__)?inline (?=[a-z])", r"\1", t, flags=re.M)     # (MSVC makes no function of an inline one)
    if rel.endswith("DjFilter.c"):
        t = t.replace("int32_t*", "float*").replace("(int32_t)out", "out")
    if rel.endswith("lfo.c"):
        t = t.replace("float bpm =  seq_getBpm();", "float bpm = hx->bpm;")
    if rel.endswith("MidiParser.c"):       # the parameters only: no MIDI stream, no routing
        i = t.index("void midiParser_checkMtc()")
        t = t[:i] + "\n"
        a = t.index("static void midiParser_nrpnHandler(uint16_t value)"); b = t.index("void midiParser_ccHandler", a)
        t = t[:a] + "static void midiParser_nrpnHandler(uint16_t value) { (void)value; }\n" + t[b:]
    inc = list(re.finditer(r"^#include[^\n]*\n", t, re.M))
    if not inc: inc = list(re.finditer(r'\A', t))
    i = inc[-1].end()
    # (an include inside an #if would hide ours: go on to the end of it)
    depth = len(re.findall(r"^#\s*if", t[:i], re.M)) - len(re.findall(r"^#\s*endif", t[:i], re.M))
    while depth > 0:
        m = re.compile(r"^#\s*(if|endif)[^\n]*\n", re.M).search(t, i); i = m.end(); depth += 1 if m.group(1) == "if" else -1
    t = t[:i] + '#include "hx_state.h"\n' + t[i:]
    n = pathlib.Path(rel).name             # (Distortion.c and distortion.c are one file on Windows and the Mac)
    wr(root / "src" / ("fx_" + n if "/FX/" in rel else n), t)
for n in ("LICENSE", "NOTICE.md"): shutil.copy(src.parent / n, root / n)
print(len(files), "sources")
