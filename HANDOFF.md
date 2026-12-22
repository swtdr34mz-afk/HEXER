# HANDOFF - HEXER (drum synthesizer on the open LXR-02 engine)

## Stand (22.12.2026)
- Erste spielbare Version auf `first-version`, PR mit `hold` + `test` (Label `test`: build.yml baut nur Windows).
- `lxr/`: OpenElixir-02 v1.5 (GPL-3.0) per `tools/port_lxr.py`; `lxr/host/hx_engine.c`: Zustand pro Instanz, samplegenaue Schläge, Einzelausgänge. Gleicher Beat wie Ericas Firmware 1.8: Spektrum auf 0,1 dB gleich.
- `dsp/`: Parameter (HxParams), Kern mit Sequencer, Hall, Gehörschutz -3 dBFS, Abtastraten-Wandler (HxEngine), Kits (HxKits: INIT + GIFTKUECHE, ALRAUNE, NACHTMAHR).
- `src/`: Prozessor, Fenster, Ansichten PANEL / SOUND / SEQ (`src/ui`), Look aus dem freigegebenen Entwurf (Sechseck, Glasröhrchen, Giftgrün).
- Geprüft: core_test 84/84, StandardTest bestanden (STD_NOMENU=Seq), tools/shot.cpp (DAW-Loop, Song, Projekt, Ausgänge, Latenz).

## Fallen
- Nach hx_set_engine alle Parameter des Slots neu senden (Core::push macht das). Die Engine läuft fest mit 44140 Hz.
- Als Name nie "LXR" oder "Erica Synths"; Credits stehen in README und Manual.
- X11-Fenster stürzen in tools/shot.cpp unter Xvfb ab: Bilder ohne Fenster.

## Offen
- Rückmeldung zu Klang, Kits und Bedienung; dann `hold` und `test` weg.
- Step-Arp (Akkorde) der Firmware und Section-Zoom fehlen noch.
- Nach dem Release: Homepage-Karte, Manual-Seite, Icon-Farbe in swtd-common/tools/icon/colours.txt (HEXER #8dff2a HXR).
