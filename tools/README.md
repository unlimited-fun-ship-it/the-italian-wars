# Tools

Helpers for building, packaging, generating assets and (from v1.11.0) running the modding workflow. See [docs/plans/TOOLS_PLAN.md](../docs/plans/TOOLS_PLAN.md) for the full plan and [docs/plans/README.md](../docs/plans/README.md) for the night-shift plan index.

## Quick start

```sh
python3 tools/iwmod_gui.py                 # IW Mod Studio (desktop GUI, needs Tk)
python3 tools/iwmod.py doctor              # check toolchain/disk/build dirs
python3 tools/iwmod.py status              # version, git, builds, save
python3 tools/iwmod.py build --target both # Linux + Windows cross build
python3 tools/iwmod.py test                # headless ctest suite
python3 tools/iwmod.py inspect-save        # summarise the campaign save
python3 tools/iwmod.py validate-scenario assets/data/italy_1508.json   # Phase 1 scenario data
python3 tools/iwmod.py storage             # disk and /tmp report
```

## Tool index

| Tool | Purpose |
|---|---|
| `iwmod.py` | CLI: doctor, status, configure, build, test, package, run, inspect-save, storage, new-mod, validate-mod, gui, capabilities |
| `iwmod_gui.py` | IW Mod Studio / auto-build GUI (Tkinter; wraps the CLI) |
| `mod.schema.json` | Draft mod manifest schema (data, assets, scripts, script_api 1, dependencies/load order) |
| `scenario.schema.json` | Draft scenario/powers/provinces/building-types schema (Phase 2B); `iwmod validate-scenario` validates it |
| `iw_examples/sample-mod/` | Example content pack manifest + full scenario (validated and loadable) |
| `tests/test_iwmod.py` | Tool tests (`python3 -m unittest discover -s tools/tests -v`) |
| `build_art.py`, `build_audio.py`, `build_cards.py`, `build_italy_map.py`, `build_title_art.py` | Original asset generators (crests/icons/UI, audio, portraits/unit/building cards, Italy map, title art) |
| `build_windows.sh` | MinGW-w64 cross build script (also used by CI) |
| `install_linux_desktop.sh` | Installs a local Linux copy and desktop/menu entry |

## Agent/automation notes

- `python3 tools/iwmod.py capabilities --json` describes commands, save versions and tool paths.
- `doctor`, `status`, `storage`, `inspect-save` and `validate-mod` support `--json`.
- `iwmod` does not push to git or GitHub; it only builds/tests/packages locally.
- To run a mod: `python3 tools/iwmod.py run -- --mod mods/<id>`. `new-mod` creates a ready-to-edit `data/scenario.json`; `validate-mod` checks it.
- `--mod` loads the mod's data (full `data/scenario.json`, additive `data/patches/*.json`, and/or `data/campaigns/*.json`), overlays its `assets/` files (fonts/UI/audio) per file and loads Squirrel scripts (API 1; no file/IO/OS libs, 200k-step budget, script state not saved). Repeat it for several mods; dependencies auto-load from sibling folders (`<parent>/<id>`) or `mods/<id>`, `load_after`/`load_before` hint order; the last full scenario wins and every mod's patches apply on top. A mod needs at least one scenario/patch/campaign file; patch-only and campaign-only mods work. See docs/ADDONS.md. Put assets under `assets/` using base filenames and scripts under `scripts/*.nut`.
- `script-check --mod <dir> [--mod ...]` compiles Squirrel scripts without opening a window; `new-mod` creates a sample `scripts/events.nut`; see [docs/SCRIPTING.md](../docs/SCRIPTING.md).
- Asset generation: `python3 tools/build_cards.py` (run from the repository root; Pillow required) deterministically rebuilds the 56 portraits, 4 unit cards, 3 building cards and `docs/screenshots/cards-contact-sheet.png`; see [docs/CARDS_AND_PORTRAITS.md](../docs/CARDS_AND_PORTRAITS.md) and [docs/ART.md](../docs/ART.md). Portraits and cards are regular `assets/ui/` files, so mods can overlay them per file like other UI art; portrait selection is deterministic (sex + name hash), with no per-character portrait field yet.
- Never put tokens, personal data or credentials in manifests, logs or commits. `tools` and `docs/plans` are shared files.

## Current limits (v1.22.0)

- Engine content loading: **Phases 1, 2A, 2B, 2C, 2D and 3A/3B/3C are live** — `assets/data/italy_1508.json` drives powers, the 12 provinces, the 3 building lines' names/costs/turns/effects, the 45 initial characters and the 4 company types' names/costs/roster shares/battle stats/matchups; `--scenario <path>` loads another file. `--mod <mod-dir>` loads `mod.json` + `data/scenario.json`, overlays the mod's `assets/` files (fonts/UI/audio, including the v1.22.0 portraits and cards) per file and loads Squirrel scripts from `scripts/` (API 1). Repeat `--mod` to load several; dependencies/load_after/load_before are ordered, the last-loaded full scenario wins, later asset overlays win, and later script definitions override earlier ones. See [docs/SCRIPTING.md](../docs/SCRIPTING.md). `new-mod` scaffolds a manifest and folders and copies `data/scenario.json`; patch-only/campaign-only mods can be created by editing/adding `data/patches/` or `data/campaigns/`. `validate-mod` checks the manifest minimums (required `data`/`assets` and at least one content source) and JSON syntax; `validate-scenario` validates one complete scenario; `--check-scenario --mod <dir>` validates the merged effective scenario headlessly. A source fork remains the working route for rules/C++ changes. The v1.22.0 portraits, unit cards and building cards are presentation art for the existing fixed 3 building lines and 4 company types; expanding counts, per-character portrait fields and a content editor remain future work.
- The GUI edits no content yet; in-GUI content editing/editor is planned.
- Total War/REX/Rome Remastered converters are gated (no reverse engineering/no Total War assets under current constraints); see [docs/plans/CONVERSION_PLAN.md](../docs/plans/CONVERSION_PLAN.md).
- `/tmp` storage is reported, not auto-managed except for owned audit/night patterns; see the storage policy in the tools plan.
