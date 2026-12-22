# Notes for working on HEXER

## Working rules (several chats work on these repos at the same time)

- Before you start: read HANDOFF.md, list the open PRs (`gh api repos/swtdr34mz-afk/HEXER/pulls?state=open --jq '.[]|[.number,.title]'`).
  If one already covers the same topic, build on its branch instead of opening a second PR.
- Notes go only under `## Unreleased` in CHANGES.md, one point per line (`[minor]` / `[major]` on a line for a bigger
  step, `<!-- no-announce -->` for no Discord post). Never touch VERSION: the release sets it after the merge.
- Shared code (`src/SwtdHelp.h`) belongs in swtdr34mz-afk/swtd-common; don't change one plugin's copy on its own.
- Open the PR when the work is done and stop there: `automerge` merges it once the build (Mac included) is green, and
  the release follows by itself. The label `hold` keeps a PR from merging.
- The manual and the tooltips: tools/manual.py writes src/ManualText.h and src/TipsText.h.
- lxr/: the engine, copied by tools/port_lxr.py from OpenElixir-02 - never edited by hand but for lxr/host. dsp/: the core without JUCE, its tests in tests/core_test.cpp. Pictures and host checks: tools/shot.cpp (-DHX_SHOT=ON).
- Save tokens: short outputs (`--jq`, `tail`), no long logs, nothing checked twice.
