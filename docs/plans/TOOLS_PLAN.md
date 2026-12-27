# Tools plan — CLI, Mod Studio and agent helpers

Status: **working plan**, night shift 2026-12-26. See [README.md](README.md) for the plan index.

## Table of contents

1. [Why tools](#1-why-tools)
2. [What exists now](#2-what-exists-now)
3. [Night-shift toolkit (v1.11.0)](#3-night-shift-toolkit-v1110)
4. [Command map](#4-command-map)
5. [Mod Studio GUI](#5-mod-studio-gui)
6. [Agent and automation interface](#6-agent-and-automation-interface)
7. [M2TW Auto Build Tool analogue](#7-m2tw-auto-build-tool-analogue)
8. [Planned tools](#8-planned-tools)
9. [Storage and temp policy](#9-storage-and-temp-policy)
10. [Testing and acceptance](#10-testing-and-acceptance)
11. [Index of commands and tables](#11-index-of-commands-and-tables)

## 1. Why tools

The engine goal needs more than gameplay code. A modder (human or agent) must be able to set up, validate, build, test, run, inspect, package and debug without reverse-engineering the repository. The tools are the front door to the engine, and the place to encode conventions so the engine and content stay consistent.

## 2. What exists now

- `tools/build_art.py`, `build_audio.py`, `build_italy_map.py`, `build_title_art.py` — original asset generators.
- `tools/build_windows.sh` — MinGW cross-configure/build.
- `tools/install_linux_desktop.sh` — local installed copy + desktop/menu entries.
- No unified CLI, no GUI, no save inspector, no mod manifest validator, no storage report. This night shift starts that layer.

## 3. Night-shift toolkit (v1.11.0)

| Tool | Type | Purpose |
|---|---|---|
| `tools/iwmod.py` | CLI | Doctor, status, build, test, package, run, save inspect, storage, mod scaffold/validate, GUI launch, agent capabilities |
| `tools/iwmod_gui.py` | GUI (Tkinter) | IW Mod Studio: one-click doctor/status/build/test/package/save inspect/storage, log pane; the local auto-build companion |
| `tools/mod.schema.json` | Schema | Draft manifest schema for mods |
| `tools/scenario.schema.json` | Schema | Draft schema for Phase 1 scenario/powers data |
| `tools/tests/test_iwmod.py` | Tests | Unit/CLI tests for the new tools |
| `tools/iw_examples/` | Examples | Small example mod manifest/README for the future loader |

The CLI is standard-library Python and has no build step; it wraps CMake, ctest, git and gh where possible and prints deterministic text/JSON. The GUI calls the CLI, so there is one implementation.

## 4. Command map

| Command | What it does | Typical use |
|---|---|---|
| `doctor` | Checks Python, CMake, C++ compiler, Git, CMake version, optional MinGW/Wine/Xvfb/gh, disk and build dirs | First run / new machine / CI preflight |
| `status` | Version, branch, HEAD, dirty state, remotes, latest tag, build dirs, dist files, save path | Orient before editing or packaging |
| `configure --target linux\|windows` | Configures CMake build dirs (Linux Release or MinGW cross) | First build / after toolchain changes |
| `build --target linux\|windows\|both` | Builds the game (auto-configures Linux if needed) | Daily inner loop, CI parity |
| `test` | Runs `ctest` for the headless suite (Linux build dir) | Rule verification |
| `package` | Builds, tests, and writes source/Linux/Windows archives + SHA256SUMS into `dist/` | Release preparation |
| `run -- <args>` | Runs the built Linux game with optional args (e.g. `--faction 0 --select 1 --army`) | Manual playtest |
| `inspect-save [path]` | Parses and summarises a campaign save (v1-v8) | Debugging, mod/save compatibility, QA |
| `storage [--json]` | Reports disk, `/tmp` total/top items, repo build/dist sizes, known generated temp | Keep the environment healthy |
| `new-mod NAME --id slug` | Scaffolds `mods/<slug>/` with manifest, README, data/assets folders and a base-scenario copy (a scenario is no longer required from v1.33.0) | Start a full-scenario mod; patch-only/campaign-only mods remove/add files as needed |
| `validate-mod path` | Validates manifest schema, files, path safety and engine-version grammar; checks JSON syntax under `data/`. It does not merge patches or run the full scenario parser. | Catch manifest/JSON mistakes before loading; use the engine's `--check-scenario` for patch-only/campaign-only or patched content |
| `validate-scenario path` | Validates one complete scenario JSON file (powers, ranges, ids, companies/buildings/characters/campaign fields). It does **not** read or apply `data/patches/*.json`, and a patch-only/campaign-only mod may have no complete file to pass. | Catch bad standalone scenario/campaign files; for merged mod content use the engine's `--check-scenario` |
| `gui` | Launches IW Mod Studio | Non-terminal workflow |
| `capabilities --json` | Machine-readable command list, exit codes, tool paths/version | Agents and automation |
| `fork PATH` (planned) | Creates an engine source fork/worktree with a clear branch name | Total-conversion-style work today |
| `screenshot` (planned) | Runs the game under Xvfb at a chosen resolution and saves a screenshot | Reference screenshots/CI |

Exit code convention: `0` success; `1` command/tool/test failure; `2` usage error (argparse); `3` environment precondition failure where distinguishable (the current implementation may fold this into 1). JSON output is produced with `--json` where supported and is stable enough for scripts.

## 5. Mod Studio GUI

Window title: **The Italian Wars — Mod Studio / Auto-Build** (M2TW Auto Build Tool analogue).

Layout:

- Header: version, repository path, branch/dirty status.
- Left/upper action groups: **Check** (Doctor), **Status**, **Storage**; **Build** (Linux, Windows, Tests); **Package**; **Inspect Save…**; **Open Plans**; **Open Repo**; **Open Save Folder**.
- Output/log pane with scrollback; commands show the exact argv being run.
- Status bar with last result/exit code and elapsed time.
- Actions run in a worker thread; buttons disable while running; no blocking the Tk event loop.
- `--self-test` creates the window, runs a quick status check through the worker, then destroys it (used by our Xvfb smoke check).
- It intentionally does **not** edit game content yet; content editing arrives with the mod loader/editor phases.

## 6. Agent and automation interface

- `iwmod capabilities --json` advertises commands, paths, version, exit codes and supported save versions.
- `--json` on `doctor`, `status`, `storage`, `inspect-save`, `validate-mod` and `capabilities`; human output remains default.
- Commands are deterministic and side-effect-scoped: `doctor`/`status`/`inspect-save`/`storage` read only; `build`/`test` write build dirs; `package` writes `dist/`; `new-mod` writes mods/; none push to git or GitHub.
- Long-running commands print sections and a final `RESULT`/exit status. Tool logs are not secrets; never pass tokens on command lines.
- Planned agent integration: wrap the CLI as an MCP tool and/or a local tool-call manifest once interfaces settle. Agents should read the plan docs and use `capabilities --json` rather than scraping terminal output.

## 7. M2TW Auto Build Tool analogue

The M2TW Auto Build Tool (community utility) automates the repetitive mod build/test/package loop. Our equivalent is the combination of:

- **`iwmod.py`** for scripting and agents (the stable interface).
- **IW Mod Studio** for people who prefer buttons and a log pane.
- **`tools/mod.schema.json` + `validate-mod`** for manifest/JSON checks, and the engine's **`--check-scenario`** for merged content, so content is checked before the slow compile/test loop. From v1.33.0 patch-only and campaign-only mods are validated with `--check-scenario --mod <dir>` (optionally `--campaign <id>`); `validate-mod` remains manifest/JSON syntax and `validate-scenario` remains one complete file. A `SCENARIO: <error>` load failure under patches, explicit `--scenario` or `--check-scenario` exits 1 with no fallback (base-only no-patch fallback retained).
- **Packaging** (source/Linux/Windows archives, including `tools/` and `docs/`, plus SHA256SUMS) and eventually mod pack/validate/run commands.

Differentiators: deterministic headless tests, save inspection, cross-build support, provenance checks, and agent-readable JSON. It will not be a copy of M2TW Auto Build Tool; same problem, original design.

## 8. Planned tools

| Tool/command | Phase | Purpose | Acceptance |
|---|---|---|---|
| `validate-mod`, `new-mod` engine support | M1/M3 | Manifest/data validation, scaffold | Errors with file/field; sample mod loads |
| content editor GUI | M4/M5 | Edit powers/provinces/buildings/units/characters, preview, validate | Round-trip edits; validation; tests |
| asset/manifest auditor | M5 | Licence/provenance completeness, unused/missing assets, size | Report; optional strict mode fails |
| mod packer | M5 | Deterministic `.iwmod` archive + signature/hash | Reproducible archive; load in engine |
| importer framework | Phase 7 | JSON/CSV/glTF/PNG/OGG imports and our own export | Round-trip tests; no proprietary data |
| legacy converters | Gate D1 | Total War/REX/Rome Remastered conversion, only if allowed | Requires explicit decision + legal/clean-room plan; not started |
| Blender/art helpers | later | glTF export conventions, LOD/material checks, portraits/icons | Documented pipeline and validation |
| branch/fork helper | later | Create `mod/<name>` branch/worktree, clean package | One command; status check |
| MCP/local agent bridge | later | Expose tools to agents with typed schemas | Read-only first; tests |

## 9. Storage and temp policy

- `iwmod storage` reports `/` and `/tmp` usage, largest `/tmp` entries, build/dist sizes and known generated temp paths.
- Never delete other people's/harness directories unconditionally. Known owned patterns: `/tmp/italian-audit*`, `/tmp/italian-wars-night-*`, test screenshots and logs generated by our own scripts. The harness's `/tmp/dsh-workspace-changes-*` (about 2.4 GB at the first check), `/tmp/wine-tiw` (~1.3 GB Wine prefix) and `/tmp/tw-research` (~483 MB research clones) are reported but not auto-deleted.
- The night shift cleans its own audit trees and screenshot/log clutter after each release. Build dirs (`build-release` ~148 MB, `build-windows` ~152 MB) are kept for inner-loop speed; `dist` (~46 MB) is regenerated per release. A clean config can be recreated with `iwmod configure/build`.
- `/tmp` is a 16 GB tmpfs; at first check it held 5.2 GB (33%). Warn when over ~75%.
- Policy: after each package/release, run `iwmod storage`; keep /tmp under ~6 GB; remove only owned temp; never remove `~/.local/share/italian-wars/campaign.save` without asking.

## 10. Testing and acceptance

- `python3 -m unittest discover -s tools/tests -v` — CLI/function tests: version parsing, save parsing v1/v8, manifest validation, path safety, JSON output shape, command help.
- `xvfb-run -a python3 tools/iwmod_gui.py --self-test` — GUI creates/destroys without blocking (manual/night check; CI can skip if Tk/Xvfb unavailable).
- CI: add a `tools` job running the unit tests on Ubuntu (Python 3). The existing build/test jobs stay unchanged.
- Manual smoke: `iwmod doctor`, `iwmod status`, `iwmod build`, `iwmod test`, `iwmod storage`, `iwmod inspect-save` with an actual base save, `iwmod new-mod`/`validate-mod` with a temporary directory, GUI actions.
- Acceptance for the night-shift toolkit: commands above work, tests pass, docs are current, no game regression.

## 11. Index of commands and tables

| Index | Section |
|---|---|
| Existing tools | [2](#2-what-exists-now) |
| Night-shift tools | [3](#3-night-shift-toolkit-v1110) |
| Command map | [4](#4-command-map) |
| GUI layout | [5](#5-mod-studio-gui) |
| Agent interface | [6](#6-agent-and-automation-interface) |
| Auto-build analogue | [7](#7-m2tw-auto-build-tool-analogue) |
| Planned tools | [8](#8-planned-tools) |
| Storage policy | [9](#9-storage-and-temp-policy) |
