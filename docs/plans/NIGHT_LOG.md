# Night-shift log

Running record of the 2026-12-26/27 night shift (user going to bed; work continues until 06:00 Australia/Perth where practical). Newest entries at the top. Decisions and open questions are in [README.md](README.md); plans are indexed there.

## 2026-12-26 — opening assessment and foundation

**Time check:** shift starts 21:27 Australia/Perth. The user asked: does the engine/modding ambition make sense and is it actionable?

**Answer given in the plan docs:** Yes, as a multi-release program with measurable quality bars, not as one to-do item. No reverse engineering or Total War assets under the current constraints; legacy converters are gated on an explicit decision (D1). Full "better than every Total War/REX/M2EX" is a direction, not a one-night deliverable. The engine licence needs a decision (D2) if broad mod adoption is the goal.

**Work started:**

- Created plan index and long-range plans: [ENGINE_PLAN.md](ENGINE_PLAN.md), [MODDING_PLAN.md](MODDING_PLAN.md), [TOOLS_PLAN.md](TOOLS_PLAN.md), [FEATURE_BACKLOG.md](FEATURE_BACKLOG.md), [CONVERSION_PLAN.md](CONVERSION_PLAN.md), this log.
- Checked storage: `/` 336G/457G (99G free, 78%); `/tmp` 5.2GB of 16GB tmpfs (33%). Large non-project entries noted: `/tmp/dsh-workspace-changes-*` (~2.4GB, harness-owned, not touched), `/tmp/wine-tiw` (~1.3GB Wine test prefix), `/tmp/tw-research` (~483MB open-source reference clones), `/tmp/geo-venv` (~249MB). Project: build-release ~148MB, build-windows ~152MB, dist ~46MB. Removed old `/tmp/italian-audit*`, old test screenshots and logs (owned temp).
- Tooling plan: `tools/iwmod.py` CLI, `tools/iwmod_gui.py` IW Mod Studio, `tools/mod.schema.json`, tests and examples. (Implementation and verification are recorded below when complete.)

**Implemented and verified (v1.11.0):**

- `tools/iwmod.py`: doctor/status/configure/build/test/package/run/inspect-save/storage/new-mod/validate-mod/gui/capabilities; JSON output on the inspection commands; `--clean-safe` only removes owned `/tmp/italian-audit*` and `/tmp/italian-wars-night-*`.
- `tools/iwmod_gui.py`: IW Mod Studio Tkinter GUI; doctor/status/storage/build/test/package/save inspect/new mod/validate example/run game/open plans/open repo; worker thread + log; `--self-test` passed under Xvfb (`IW Mod Studio self-test OK (exit 0)`).
- `tools/mod.schema.json`, `tools/iw_examples/sample-mod/`, `tools/tests/test_iwmod.py` (9 tests passed), `tools/README.md`.
- CI: added a `tools` job running the Python tests, example-mod validation and JSON smoke checks (workflow committed with this release).
- Save inspector tested against a real v7 campaign save and generated v8 fixture; parsed 12 provinces / 4 armies / 45 characters and a walled province.
- Storage: after the shift `/tmp` used ~5.4 GB of 16 GB (32%); root disk ~73% used / a little over 100 GB free. Our audit/screenshot temp was removed; the large harness/wine/research directories were reported but not touched.
- Plans: engine/modding/tools/conversion/feature backlog/night log/index written with TOCs and indexes. No engine content loader yet; no legacy converter work (gated); no game save-format change (v8).

**Not started (gated):** any Total War/REX/Rome Remastered format converter; no reverse engineering and no third-party assets.

**User questions recorded:** D1 (revisit no-reverse-engineering/no-Total-War-assets for user-owned legacy mods?) and D2 (engine/mod licence). See [README.md](README.md#open-decisions).
