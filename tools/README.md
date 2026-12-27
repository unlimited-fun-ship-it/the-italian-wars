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
| `mod.schema.json` | Draft mod manifest schema (Phase 3A/3B loader: single mod; data + asset overlay) |
| `scenario.schema.json` | Draft scenario/powers/provinces/building-types schema (Phase 2B); `iwmod validate-scenario` validates it |
| `iw_examples/sample-mod/` | Example content-pack manifest (validation only; engine loading planned) |
| `tests/test_iwmod.py` | Tool tests (`python3 -m unittest discover -s tools/tests -v`) |
| `build_art.py`, `build_audio.py`, `build_italy_map.py`, `build_title_art.py` | Original asset generators |
| `build_windows.sh` | MinGW-w64 cross build script (also used by CI) |
| `install_linux_desktop.sh` | Installs a local Linux copy and desktop/menu entry |

## Agent/automation notes

- `python3 tools/iwmod.py capabilities --json` describes commands, save versions and tool paths.
- `doctor`, `status`, `storage`, `inspect-save` and `validate-mod` support `--json`.
- `iwmod` does not push to git or GitHub; it only builds/tests/packages locally.
- To run a mod: `python3 tools/iwmod.py run -- --mod mods/<id>`. `new-mod` creates a ready-to-edit `data/scenario.json`; `validate-mod` checks it.
- `--mod` loads the mod's data and overlays its `assets/` files (fonts/UI/audio) per file. Repeat it for several mods; dependencies auto-load from sibling folders (`<parent>/<id>`) or `mods/<id>`, `load_after`/`load_before` hint order, and the last-loaded complete scenario wins. Scripts are not loaded yet. Put assets under the mod's `assets/` folder using the base filenames.
- Never put tokens, personal data or credentials in manifests, logs or commits. `tools` and `docs/plans` are shared files.

## Current limits (v1.11.0)

- Engine content loading: **Phases 1, 2A, 2B, 2C, 2D and 3A/3B are live** — `assets/data/italy_1508.json` drives powers, the 12 provinces, the 3 building lines' names/costs/turns/effects, the 45 initial characters and the 4 company types' names/costs/roster shares/battle stats/matchups; `--scenario <path>` loads another file. `--mod <mod-dir>` loads `mod.json` + `data/scenario.json` and overlays the mod's `assets/` files (fonts/UI/audio) per file over base assets. Repeat `--mod` to load several; dependencies/load_after/load_before are ordered, the last-loaded full scenario wins, and later asset overlays win. Scripts are not loaded yet. `new-mod` scaffolds a manifest and folders and copies `data/scenario.json`; the game does **not** read manifest-driven mod packs yet. `validate-mod` validates the manifest; `validate-scenario` validates a scenario file. A source fork remains the working route for rules/C++ changes; Phase 3B mod overlays/load order and asset loading are next.
- The GUI edits no content yet; in-GUI content editing/editor is planned.
- Total War/REX/Rome Remastered converters are gated (no reverse engineering/no Total War assets under current constraints); see [docs/plans/CONVERSION_PLAN.md](../docs/plans/CONVERSION_PLAN.md).
- `/tmp` storage is reported, not auto-managed except for owned audit/night patterns; see the storage policy in the tools plan.
