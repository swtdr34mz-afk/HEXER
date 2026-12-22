#!/usr/bin/env python3
"""HEXER's manual (src/ManualText.h) and tooltips (src/TipsText.h): python3 tools/manual.py"""
import os
MAN = [
 ('P', "A six-voice digital drum synthesizer on the sound engine of the open-source LXR-02 firmware, extended by OpenElixir-02. Every voice runs any of five engines, a 64-step sequencer locks every knob per step.", ""),
 ('H', "A beat in 10 seconds", ""),
 ('R', "STEP 1", "Load SIG GIFTKUECHE (the arrows beside the kit's name) and press PLAY, or play your DAW."),
 ('R', "STEP 2", "Click a voice around the hexagon. The sixteen keys at the bottom are its steps."),
 ('R', "STEP 3", "Click one of the five signs: the voice becomes something else."),
 ('H', "The panel", ""),
 ('R', "THE HEXAGON", "The voice you work on: its engine, its last hit turned round into a ring, and the value of the knob you turn. Click it: the voice plays."),
 ('R', "THE SIX EDGES", "The voices. They light up when they play. Click: select and hear it. Voice 6 has two tracks (closed and open hat, each with its own decay): click it again for the second one. With MUTE lit a click mutes."),
 ('R', "THE VIALS", "Each voice's level, and MAIN."),
 ('R', "THE SIGNS", "The engine: DRUM (an oscillator with FM and a pitch envelope), SNARE (oscillator and filtered noise, CLAP repeats it), CYM and HAT (three oscillators in FM), MODAL (a struck string, bar, skin or bell)."),
 ('R', "THE FOUR KNOBS", "The page chosen on the right: OSC, AMP, PITCH, FM, CLICK, FILTER, LFO, MIX. Press a lit page again for its second set."),
 ('R', "MORPH", "Every knob slides toward a second kit. Pick that kit in SOUND (MORPH TO)."),
 ('R', "DJ FILTER / RESO", "Left of the middle a low-pass, right of it a high-pass, on everything."),
 ('R', "FX / AMOUNT", "Distortion, ring modulator, compressor or delay, for the voices with TO FX on (page MIX). Its four knobs are in SOUND."),
 ('R', "KNOBS", "Drag up and down, Shift: fine. Double click: default. Right click: MIDI learn and your DAW's menu. Ctrl / Cmd click: type a value."),
 ('H', "The steps", ""),
 ('R', "CLICK", "A step on or off."),
 ('R', "SHIFT + CLICK", "Hold the step: it blinks, and every knob of the voice you turn is locked to that step only (a white dot on the knob). Double click a knob: its lock goes. Click the step again or press ESC: let go."),
 ('R', "RIGHT CLICK", "Velocity, note, chance, repeats, when it plays (every 2nd or 4th time, only in a FILL, never in one), early or late, and where the track ends."),
 ('R', "1-16 ... 49-64", "Which sixteen steps you see. Shift + click: the track gets that long."),
 ('R', "EUCLID", "Spreads hits evenly over the selected track."),
 ('R', "PATTERN / SONG", "32 patterns; the next one starts when the current one ends. A song plays patterns in turn."),
 ('R', "REC", "What you play (MIDI or clicks) goes into the pattern while it runs."),
 ('H', "SOUND and SEQ", ""),
 ('R', "SOUND", "Every knob of the voice at once, the effect's four knobs and the reverb."),
 ('R', "SEQ", "All seven tracks. Drag across cells to paint; the lane below draws velocity, chance, repeats, note and timing. Drag a track's number of steps up or down."),
 ('H', "In your DAW", ""),
 ('R', "MIDI", "Channel 1, General MIDI: 36, 45, 48 the drums, 38 snare, 49 cymbal, 42 and 46 the hats. Channels 2 to 8 play tracks 1 to 7 over the keyboard, middle C is the voice's own pitch."),
 ('R', "OUTPUTS", "Main, and a dry stereo output for each voice."),
 ('R', "DAW MODE", "In the LOAD menu: the sequencer rests, your DAW's notes play the voices."),
 ('H', "Credits", ""),
 ('R', "ENGINE", "LXR-02 firmware by Erica Synths and Sonic Potions, OpenElixir-02 by tunefish777, both GPL-3.0. HEXER is independent and not affiliated with or approved by Erica Synths. Source code: github.com/swtdr34mz-afk/HEXER"),
]
TIPS = [("Morph", "Every knob slides toward the second kit (chosen in SOUND)."), ("DJ Filter", "Left: low-pass. Right: high-pass. Middle: off."), ("DJ Resonance", "How much the DJ filter sings."), ("Crush All", "Fewer samples a second, for everything."),
 ("FX Type", "Distortion, ring modulator, compressor or delay."), ("FX Amount", "How much of the effect."), ("Tempo", "The sequencer's own tempo. In a DAW: the DAW's."), ("Swing", "Every second step later."), ("Main Level", "The output's level."), ("Reverb Size", "From a small room to a hall."), ("Reverb Tone", "Dark to bright."),
 ("Level", "How loud the voice is."), ("Wave", "The oscillator's wave."), ("Pitch", "The voice's note."), ("Fine", "Half a semitone up or down."), ("PWM", "The pulse's width, with WAVE on PWM."), ("Attack", "How it fades in. With CLAP or REPEAT on: the time between the repeats."), ("Decay", "How long it sounds."), ("Decay Open", "The open hat's own decay."), ("Slope", "The decay's bend."),
 ("Click Sound", "The sample or trick at the very start."), ("Click Level", "How much of it."), ("Click Pitch", "How high it plays."), ("Filter Type", "Seven filters."), ("Cutoff", "Where the filter works."), ("Resonance", "The filter's own voice."), ("Filter Drive", "Pushes the filter."),
 ("LFO Rate", "How fast it moves."), ("LFO Amount", "How far."), ("LFO Target", "What it moves."), ("LFO Wave", "Its shape."), ("LFO Sync", "In time with the tempo."), ("LFO Retrigger", "Which voice restarts it."), ("LFO Phase", "Where it restarts."),
 ("Drive", "Distortion of this voice."), ("Crush", "Fewer samples a second, for this voice."), ("Pan", "Left or right."), ("To FX", "Sends the voice through the effect."), ("Reverb", "How much of it goes into the reverb."), ("Velocity", "Whether a softer hit is quieter."),
 ("DAMPING", "How long it rings."), ("STRUCTURE", "The material: string, bar, skin, bell."), ("BRIGHT", "The high partials."), ("STRIKE", "Where it is struck: edge to middle."), ("HARDNESS", "How hard the mallet is."), ("EXCITER", "Mallet, noise burst or bow."), ("PARTIALS", "How many modes ring."),
 ("P.DECAY", "The pitch envelope's length."), ("P.AMOUNT", "How far the pitch falls."), ("P.SLOPE", "The pitch envelope's bend."), ("FM AMT", "How hard the second oscillator bends the first."), ("FM FREQ", "The second oscillator's pitch."), ("FM MODE", "FM, or both oscillators mixed."), ("FM WAVE", "The second oscillator's wave."), ("NOISE", "From tone to noise."), ("NOISE HZ", "The noise's pitch."), ("CLAP", "Repeats the start, like many hands."), ("REPEAT", "Repeats the start."),
 ("Engine", "What the voice is.")]
def esc(s): return s.replace('\\', '\\\\').replace('"', '\\"')
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
with open(os.path.join(root, 'src/ManualText.h'), 'w') as f:
    f.write('/* The offline manual of HEXER: made by tools/manual.py - do not edit. */\n#pragma once\n#include "../common/SwtdHelp.h"\n\nstatic const swtd::ManLine kManual[] = {\n')
    for k, a, b in MAN: f.write(f'    {{ \'{k}\', "{esc(a)}", "{esc(b)}" }},\n')
    f.write('    { 0, nullptr, nullptr }\n};\n')
with open(os.path.join(root, 'src/TipsText.h'), 'w') as f:
    f.write('/* the tooltips\' words: made by tools/manual.py - do not edit. */\n#pragma once\n#include "../common/SwtdHelp.h"\n\nstatic const swtd::TipText kTips[] = {\n')
    for k, t in TIPS: f.write(f'    {{ "{esc(k)}", u8"{esc(t)}" }},\n')
    f.write('};\n')
