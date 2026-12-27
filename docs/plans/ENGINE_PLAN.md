# Engine plan — from a small complete game to a moddable historical grand-strategy engine

Status: **working plan**, night shift 2026-12-26. See [README.md](README.md) for the plan index and open decisions.

## Table of contents

1. [Purpose and quality bars](#1-purpose-and-quality-bars)
2. [Current state (v1.10.0)](#2-current-state-v1100)
3. [Target architecture](#3-target-architecture)
4. [The data-driven migration](#4-the-data-driven-migration)
5. [Mod runtime and SDK](#5-mod-runtime-and-sdk)
6. [Phase plan and acceptance gates](#6-phase-plan-and-acceptance-gates)
7. [Engineering practices](#7-engineering-practices)
8. [Risks and mitigations](#8-risks-and-mitigations)
9. [Licence and community](#9-licence-and-community)
10. [Index of tables and decisions](#10-index-of-tables-and-decisions)

## 1. Purpose and quality bars

The Italian Wars already is a complete small 3D historical grand-strategy game. The engine goal is to make its **content** replaceable without forking the simulation code, while keeping the tight, readable rule set that makes the current game work.

"Better than every Total War / REX / M2EX" is interpreted as these measurable bars, not a slogan:

| Bar | What it means | How it is checked |
|---|---|---|
| Moddable content | Factions, provinces, buildings, units, characters, scenarios, text and assets can be changed without editing C++ | A mod can change each class through documented data and load; the base game is unchanged |
| Deterministic, testable rules | Campaign and battle rules run headless; a mod can be tested automatically | `ctest` and mod validation; golden/regression tests |
| Visible tooling | CLI, GUI and auto-build workflows for non-programmers and agents | Tools in `tools/`; scripted checks; screenshots of GUI |
| Readable errors | A bad mod or save says what is wrong and where | Validators with file/field/line errors; exit codes |
| Clean-room provenance | No copied code/assets/data from Total War, REX or M2EX | Asset/licence manifest; review checklist; no reverse engineering |
| Extensible battles | Battle content is data-driven enough that new unit types/rosters can be added | Battle setup uses content definitions, not fixed arrays |
| Performance and size | A full campaign remains small, fast and buildable on modest hardware | Build/test timings; asset budgets |
| Docs and examples | A new modder can go from zero to a built mod with one guide | Quick-start tested from a clean checkout |

## 2. Current state (v1.10.0)

| Area | Where | State |
|---|---|---|
| Simulation core | `src/world.*`, `src/battle.*`, `src/family.*`, `src/updater.*` | Headless, deterministic, tested; no raylib dependency |
| Client | `src/main.cpp`, `src/audio.*` (and generated assets) | raylib 5.5 window, 3D campaign and battle, start/campaign/battle/family/build/siege dialogs |
| Campaign content | Hard-coded tables in `src/world.cpp` / `src/italy_map.hpp` | 12 provinces, 4 powers, fixed starting characters/rosters/buildings |
| Battle content | Hard-coded 4 unit types and fixed stats in `src/battle.cpp` | 4 companies per side, pikes/swords/crossbows/cavalry |
| Characters | `World.characters` (permanent records), `src/family.*` seed table | Aging, death, succession, marriage, births, live family tree; starting cast and relatives in source |
| Save | `ITALIAN_WARS_SAVE 8` | v1→v8 migration in code; text format; tests cover conversions |
| UI theme | `assets/ui`, `assets/fonts` (original + OFL/public-domain) | Art/font loader; assets from repository folder |
| Build | CMake ≥3.20, raylib 5.5 FetchContent, MinGW cross-build, GitHub Actions | Linux + Windows cross CI |
| Tools | `tools/build_art.py`, `build_audio.py`, `build_italy_map.py`, `build_windows.sh`, `install_linux_desktop.sh` | Art/audio/map generation and packaging; no mod/edit workflow yet |
| Tests | `tests/world_tests.cpp`, `battle_tests.cpp`, `updater_tests.cpp` | 3/3 green; all campaign/battle/updater rules covered headlessly |

The raw content tables, the 4-type battle arrays and the asset loading paths are the main blockers to a real mod pipeline.

## 3. Target architecture

```
                    ┌─────────────────────────────┐
                    │   Tools: CLI, GUI, agents   │
                    │  iwmod, Mod Studio, validators│
                    └──────────────┬──────────────┘
                                   │
┌──────────────────────────────────▼──────────────────────────────────┐
│                         Content / Mod layer                         │
│  manifest, data packs (JSON/CSV), localization, scripts, assets     │
│  load order, validation, namespacing, compatibility                 │
└──────────────────────────────────┬──────────────────────────────────┘
                                   │
┌──────────────────────────────────▼──────────────────────────────────┐
│                        Simulation core (headless)                   │
│  World: calendar, factions, provinces, characters, armies, economy, │
│  construction, sieges, diplomacy, events; Battle: deterministic 3D  │
│  rules; AI; save/load; action/query API; event bus                   │
└──────────────────────────────────┬──────────────────────────────────┘
                                   │
┌──────────────────────────────────▼──────────────────────────────────┐
│                              Client                                 │
│  raylib 3D campaign/battle rendering, input, overlays, audio, UI    │
│  reads the content layer (names, colours, models, portraits, text)   │
└─────────────────────────────────────────────────────────────────────┘
```

Key decisions:

- **The simulation core remains headless and deterministic.** The client never owns rules; mods and tests drive the same core.
- **Content is data, code is rules.** Names, colours, costs, rosters, buildings, unit stats, scenario setup, text, portraits, models and music become content records with stable IDs.
- **Mods are overlays with a manifest**, not patches to the engine source. Source forks remain a supported fallback for total conversions until the content model is complete.
- **No arbitrary native code** in mods by default. Scripting, when added, should be declarative data + a deliberately sandboxed script layer; an opt-in native SDK can be a later, clearly-marked extension.
- **Every feature has a headless test.** Client-only features (rendering, input, GUI) get a documented manual/screenshot check.

## 4. The data-driven migration

Proposed content domains, in dependency order:

| Order | Domain | Examples of fields | Notes |
|---|---|---|---|
| 1 | Scenario / campaign metadata | id, name, start year/season, map id, player powers, victory conditions | Base game's scenario = Italy 1508; mods can add 1494, 1521, etc. |
| 2 | Powers | id, name, adjective, colours, crest, capital province, starting treasury, army names, character pool | Names/colours currently hard-coded |
| 3 | Provinces / map | id, name, settlement, owner, income, garrison, terrain/seed, adjacency, capital, buildings, starting units | Map data partly generated; province tables hard-coded |
| 4 | Buildings | id, name, description, max level, cost/turns per level, effects (income, defence, recruitment, etc.) | Current 3 lines (Market/Walls/Barracks) become records |
| 5 | Units / companies | id, name, category, men per point, stats, cost, battle behaviour, model/icon assets | Battle code currently has 4 fixed types and shares |
| 6 | Characters | id, name, gender, age/birth year, command, traits, ancillaries, family links, portrait, biography | Current seed table in `family.*`; live records in World |
| 7 | Diplomacy / relations | initial relations, casus belli, alliance/truce rules, AI weights | New feature; schema drafted in MODDING_PLAN |
| 8 | Events / scripts | triggers, conditions, effects, text, choices | Needed for scenarios and narrative content |
| 9 | Localisation | key → translated text; culture/region names | Keep text out of code and data records |
| 10 | Assets | models, textures, portraits, icons, audio, music | Need a manifest with source/licence per file |

Migration rules:

- Keep the current C++ structs as the runtime shape. The loader converts stable content IDs into those structs; rules continue to work on structs.
- Every migration step must preserve the base game's current behaviour; compare deterministic hashes/tests or run the headless regressions.
- Unknown fields should be a validation error in strict mode and a warning/diagnostic in tolerant mode.
- Save compatibility is **best-effort** (user decision, 2026-12-27): the game is very WIP, previous saves need not always load. Keep current-format failures explicit and bump the save version when a cleaner format helps; do not treat old-save loading as a release gate. Adding content must still not silently shift numeric IDs within a save format.

## 5. Mod runtime and SDK

See [MODDING_PLAN.md](MODDING_PLAN.md). The essential API split:

- **Queries:** read world state (provinces, armies, characters, costs, legal actions) for UI/scripts.
- **Actions:** validated commands (`start_build`, `recruit_company`, `begin_siege`, `end_turn`, etc.) with player-facing result messages; scripts and UI use the same commands.
- **Hooks/events:** optional observation or rule hooks (e.g. `province_captured`, `turn_ended`, `character_died`) with a stable ordering and clear phase rules.
- **Content loading:** deterministic load order: base → dependencies → selected mods, with ID override rules and namespacing.
- **Validation:** schema, references, cycles, asset existence/licence fields, version compatibility.

## 6. Phase plan and acceptance gates

| Phase | Name | Deliverables | Acceptance gate |
|---|---|---|---|
| 0 | Plans and tools | Plan docs; `iwmod` CLI; Mod Studio GUI; save inspector; storage/doctor; CI tools tests; night log | Tools run; plan docs have TOC/index; tests pass; no game behaviour regression |
| 1 | Scenario and powers data — **scenario/powers slice shipped v1.12.0**; province data remains in Phase 2 | JSON loader for scenario metadata and powers; `assets/data/italy_1508.json`; `--scenario`; start-screen/campaign wiring; validation; tools validator | **Done for scenario/powers:** base-equivalence tests; a scenario can rename/re-colour a power, rename its army, change year/treasury/starting strength, and save/load with the scenario. Still exactly 4 powers; traits/characters remain code-side. |
| 2 | Province, building, roster, character data — **provinces v1.13.0, buildings v1.14.0, characters v1.16.0 and companies v1.17.0 shipped** | Provinces, buildings, starting rosters, characters move to data; base content in data files | **Provinces done, buildings done for the fixed three lines, characters done (optional 45-record cast), companies done for the fixed four types** (names/costs/shares/stats/matchups). Still fixed 4 powers/12 provinces/3 building lines/4 company types and fixed map geometry. |
| 3 | Mod manifest, loader and scripting — **single mod v1.15.0, asset overlay v1.18.0, load order v1.19.0, Squirrel API 1 v1.20.0**; more hooks/script state/save metadata remain | `mods/` overlay, manifest schema, load order, validation, `--mod`/mods list, logs, embedded Squirrel | **Phase 3A+3B+3C:** repeatable `--mod`; dependency/order resolution; last-loaded scenario; layered assets; embedded Squirrel 3.2 with `on_scenario_start`/`on_turn_end`, read queries, two safe actions, step budget, no stdlib. Still to do: more hooks, persistent script/event state, save metadata. |
| 4 | Mod SDK and examples | Documented schema, sample "stretch" scenario, examples; maybe a small scripting/event layer | A new modder follows the guide to add a building/unit/character and run a test scenario |
| 5 | Content/asset pipeline | Pack/validate/build tools, manifest/licence checks, asset overlays, font/portrait/model/audio conventions | GUI/CLI can pack a mod and run it; assets validated; provenance report works |
| 6 | Feature depth | Backlog features: diplomacy, agents, fleet/naval, more battle depth, events/objectives, richer AI, deeper family/loyalty | Feature tests and performance budgets; game remains readable |
| 7 | Third-party formats | Import framework for open formats (JSON/CSV/glTF/PNG/OGG); documentation | Import round-trip tests; no proprietary format work |
| 8 | Legacy conversion gate | Total War/REX/Rome Remastered converters only if D1 is explicitly changed | Explicit user decision, legal review and clean-room plan; not started before that |

Phases can overlap (e.g. feature depth while tools mature), but the dependency order above is intentional. Phase 0 is the current night shift; Phase 1 is the next engine-side step.

## 7. Engineering practices

- Keep the headless core independent of raylib. New gameplay rules belong in `src/world.*`/`src/battle.*`/new headless modules.
- Add a test for every rule; prefer deterministic tests over manual checks. UI-only changes get a reference screenshot at 1600x900, 1920x1080 and 1024x640 where relevant.
- Never add third-party assets without a provenance entry in `docs/DATA_SOURCES.md` / `THIRD_PARTY_NOTICES.md` and a licence compatible with the project.
- Do risky structural work on a branch (e.g. `night/...`, `mod/...`) and merge only after tests, base-game regression and docs are current.
- Keep the release process scripted (`tools/iwmod.py package`) and check storage before/after.
- Log decisions and actual work in [NIGHT_LOG.md](NIGHT_LOG.md).

## 8. Risks and mitigations

| Risk | Likelihood | Impact | Mitigation |
|---|---|---|---|
| Feature work outruns data-driven migration, making mods harder | High | High | Prioritise content extraction; avoid adding more hard-coded content without a data path |
| Save/ID instability breaks mods | Medium | High | Stable string IDs for content; migration tests; explicit versioning |
| Mods import copyrighted assets | Medium | High (legal) | Provenance manifest, asset checks, documentation, no Total War assets |
| Scope explosion from "everything from every Total War game" | High | High | Backlog with P0-P3; milestones; stop at reviewable increments |
| Client and headless rules diverge | Medium | Medium | Single core; UI uses the same actions; tests cover actions |
| Licensing confusion | Medium | High | Open decision D2; document current terms clearly |
| Tools become brittle across Linux/Windows | Medium | Medium | Standard-library Python; clear dependencies; detect and report; GUI optional |
| Storage/temp growth from builds/tests | Medium | Medium | Storage command in CLI; clean temp; build dirs documented; disk checks |
| Overpromising "better than Total War" | High | Medium | Plans use measurable bars; release notes stay factual |

## 9. Licence and community

- Current original work: **CC BY-NC-SA 4.0 + source availability**, free/gratis, no sales/fees/paywalls/ad-gating. See [LICENSE](../../LICENSE).
- Third-party: raylib (zlib), DejaVu (Bitstream Vera-derived), Cinzel/Cinzel Decorative/EB Garamond (SIL OFL), Natural Earth (public domain), Uccello painting (public domain). See [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md).
- CC licences are not software licences in the usual sense; if the engine is to host many third-party mods, a dedicated engine licence decision (D2) is advisable. Until then, mods/fork users must be told the current terms clearly.
- Community discussion: https://github.com/unlimited-fun-ship-it/the-italian-wars/discussions

## 10. Index of tables and decisions

| Index | Section |
|---|---|
| Quality bars | [1](#1-purpose-and-quality-bars) |
| Current-state matrix | [2](#2-current-state-v1100) |
| Data domains and migration order | [4](#4-the-data-driven-migration) |
| Phase plan and gates | [6](#6-phase-plan-and-acceptance-gates) |
| Risks and mitigations | [8](#8-risks-and-mitigations) |
| Open decisions D1-D4 | [plans README](README.md#open-decisions) |
