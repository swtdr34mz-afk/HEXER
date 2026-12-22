# HANDOFF - HEXER (drum synthesizer on the open LXR-02 engine)

## Stand (22.12.2026)
- Repo neu, Abläufe auf `main` (Kopie von ENDEGELAENDE, Name/AU-Code HeXr). Arbeit auf Branch `first-version`, noch kein PR.
- Klangkern fertig: `lxr/` = OpenElixir-02 v1.5 (tunefish777, GPL-3.0), übernommen mit `tools/port_lxr.py <checkout>` (nie von Hand in lxr/inc oder lxr/src ändern). `lxr/host/hx_engine.c/.h` ist unser Teil: Zustand pro Instanz (HxState, thread-lokaler Zeiger), Schläge samplegenau, Float-Mix, Einzelausgänge pro Stimme.
- Geprüft: gegen die Original-Firmware verglichen (tonale Stimmen -26 bis -69 dB Unterschied, Rauschen nur statistisch gleich), 1500 Zufalls-Kits ohne NaN, ASan sauber, Instanzen unabhängig, ca. 1,6 % CPU.
- Panel: Entwurf 1 (`docs/panel-design.png`) gefiel von der Stimmung, war aber zu plump; Entwurf 2 (nah am Vorbild, tiefschwarz) verworfen. Aktuell Entwurf 3 (`docs/panel-design-3.png`, Code `tools/preview/main.cpp`): geschwärzter Stahl, Giftgrün, Sechseck-Display mit den sechs Stimmen an den Kanten, Glasröhrchen als Fader, Engine-Zeichen, Sechseck-Steps. Wartet auf Freigabe.
- Gleicher Beat durch die Original-Firmware von Erica Synths (erica-synths/lxr-desktop-app 1.8) und HEXER: Spektrum auf 0,1 dB gleich.

## Fallen
- Die Engine läuft fest mit 44140 Hz in Blöcken zu 64: das Plugin muss auf die Host-Rate umrechnen und die Latenz melden.
- Nach hx_set_engine alle Parameter des Slots neu senden. Der Mix von hx_render ist nicht begrenzt (Zufalls-Kits bis Faktor 8): Limiter im Plugin.
- Ausgeruhte Stimmen werden übersprungen; settle() setzt ihre geglätteten Werte beim nächsten Schlag.
- Die Hardware hat keinen Hall im FX-Bus (USE_REVERB 0): Distortion, Ringmod, Kompressor, Delay.
- Als Name nie "LXR" oder "Erica Synths"; Credits siehe README.

## Offen, der Reihe nach
1. Freigabe der Optik.
2. Plugin-Gerüst (Basis ENDEGELAENDE): Parameter je Slot, Abtastraten-Wandler, Sequencer (64 Steps, Step-Arp, Euclid, Songs, Locks), Kits, MORPH.
3. Panel aus dem Entwurf, dazu die Ansichten SOUND und SEQ.
4. Tests, Manual, Tooltips, Homepage-Karte, PR mit `hold` und `[major]`.
