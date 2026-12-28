# Engine plan — from a small complete game to a moddable historical grand-strategy engine

Status: **working plan**, night shift 2026-12-26. See [README.md](README.md) for the plan index and open decisions.

## Table of contents

1. [Purpose and quality bars](#1-purpose-and-quality-bars)
2. [Current state (v1.42.0)](#2-current-state-v1420)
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

## 2. Current state (v1.42.0)

| Area | Where | State |
|---|---|---|
| Simulation core | `src/world.*`, `src/battle.*`, `src/family.*`, `src/updater.*` | Headless, deterministic, tested; no raylib dependency |
| Client | `src/main.cpp`, `src/audio.*` (and generated assets) | v1.42.0: terrain through fog, carved river channels, skydome (no HUD sun), plus v1.41.0 BUILD whole-catalogue/natural terrain/two-colour borders/projected shadows/horizontal rings/adjacent-region march; family paging/map-id subtitle/vec2 fog map size/exact base camera; v1.40.2 map-size cap removed; raylib 5.5 window, 3D campaign and battle, start/campaign/battle/family/build/siege dialogs; v1.38.0 left-edge settlement panel (BUILD/RECRUIT/REPAIR/RETRAIN), F1 22-row field manual, icon-first bottom bar/right rail and Retrain; v1.40.0 single-soldier unit cards, parchment unit-detail scroll, realistic public-domain unit/building art, French mounted crossbowman, compact dark hourglass End Turn, data-driven map/start-pagination/map-scaled camera and markers; v1.35.0 terrain fog mask/shader and hidden settlement models; v1.36.0 three-state explored-memory mask, dim remembered towns/labels and saved-memory redraw; v1.37.0 field side gathering and ` +N` battle names (client-side; battles `fogEnabled = 0`) |
| Campaign content | Scenario data (`assets/data/italy_1508.json`, `--campaign`/`--scenario`/`--mod`) plus fixed map/count code | Powers (minimum 2, no upper cap from v1.40.0; at v1.34.0 2–8; base 4, 1521 has 5: unique ids/capitals, capital ownership, `starting_provinces` counts, character faction order; dynamic start grid/family tabs/faction map/legacy `--faction` validation; five-power 1521 example adds the Duchy of Milan and Francesco Sforza; campaign-year set before character seeding; 46-character 1521 cast), map data (v1.40.0: optional scenario `map` directory/map.json; size/province ids/palette/sea/elevation/province PNGs/rivers; base 160×160 Italy data and 25×19 9-province/9-power fixture; no italy_map.hpp/rivers.hpp; uncapped powers/provinces/map/company/building counts, one settlement per province, army cap 4, per-building max 20; start 4/page and `POWERS a-b of N`), provinces (count from map), additive patches (v1.33.0: `data/patches/*.json` partial scenarios merged onto the selected base/full scenario/campaign by id/name/command, full-scenario last-wins preserved; manifest needs at least one of scenario/patches/campaigns; patch-only and campaign-only mods; shorter positional matchup rows; `--check-scenario`), campaign packs (v1.31.0: base 1508 + data 1512, and 1521 as a five-power campaign from v1.34.0; registry discovered from base/mod campaign dirs, `--campaign` with non-flag id, id/title/birth-year validation, campaign id in saves), the building catalogue (1–32 buildings, per-building levels, closed effects, legacy first-three slots/save fields), companies (v1.32.0: 1–16 types over four engine archetypes, data `battle_type`/cost/share/stats and 1–N or object matchups, vector rosters), characters (45 base records) and character content (traits, ancillaries, rules, name pools, explicit lists) are data within fixed limits; map geometry, counts/order and the Italy map are fixed; custom maps are future |
| Battle content | `src/battle.*` + scenario `companies` | v1.40.0: any number of data company types (v1.32.0 had 1–16) with strict unique ids, vector `company_defs`/rosters, one BattleUnit per type with men, four engine battle archetypes (`battle_type`) for behaviour/model/card, names/costs/shares/stats/matchups data, shared `recruitment_enabled_at`; four archetypes' mechanics and the four base crest slots remain fixed; no per-unit models/art |
| Characters | `World.characters` (permanent records), scenario `characters`, `src/family.*` fallback | Cast and character content data (v1.16.0/v1.29.0); aging, death, succession, marriage, births, live family tree; family-template fallback and family topology remain code |
| Save | `ITALIAN_WARS_SAVE 8` | v1→v8 migration in code; text format; new saves write a `campaign <id>` line and from v1.40.0 an optional `map <id> <w> <h> <count> <hash>` line after it (load rejects another map/campaign; older saves without those lines load under the active campaign/map); traits are saved by name, definitions resolve from the loaded scenario; the exact legacy four-id army line keeps the four-count field; any other catalogue appends the 11th `id=count,...` roster field preferred by the loader (malformed fields/unknown ids rejected; N < 4 legacy saves rebalance to preserve strength); from v1.36.0 an optional `explored <hex>` line after `player` stores the dynamic `ceil(cells/8)`-byte bitmap (base 160×160 6,400 chars; 25×19 60 bytes/120 chars; old saves work); the v1.36.0 160×160 explored bitmap (old saves derive live memory; malformed length/hex explicit); tests cover conversions |
| UI theme | `assets/ui`, `assets/fonts` (original + OFL/public-domain) | Art/font loader; assets from repository folder |
| Build | CMake ≥3.20, raylib 5.5 FetchContent, MinGW cross-build, GitHub Actions | Linux + Windows cross CI |
| Tools | `tools/build_art.py`, `build_audio.py`, `build_italy_map.py`, `build_windows.sh`, `install_linux_desktop.sh`; `tools/iwmod.py`/`iwmod_gui.py` | Art/audio/map generation, packaging, mod scaffolding/validation and the game CLI/GUI; add-on/patch, campaign, unit, building and character-content modding documented in `docs/POWERS.md`, `docs/ADDONS.md`, `docs/UNITS.md`, `docs/CAMPAIGNS.md`, `docs/CONTENT_MODDING.md` and `docs/CONSTRUCTION.md`; `--check-scenario` is the merge validator |
| Tests | `tests/world_tests.cpp`, `battle_tests.cpp`, `updater_tests.cpp`, `tools/tests/test_iwmod.py` | 3/3 C++ green (v1.38.0 Retrain; v1.40.0 custom 25×19 map and descriptions; v1.40.1 14-province large fixture, out-of-range capital, map-id, province-id hash change, patch-map, legacy-hash tests; v1.41.0 adjacent-region movement test), 17/17 tool tests, GUI self-test; v1.40.0 `--check-scenario` base 1508/1512/1521/small_test, manual base map/custom 25×19 start pages/campaign/camera/markers, unit-card/click-Pikes-detail/retrain/building-art/F1/1024×640 checks; no new headless UI/art tests; v1.35 fog overlay state test (key/mask helpers: 160×160, own capital 1, Spain capital 0, sea 1, army-move reveal, ownership/player change, save/load same key); v1.36 fog memory test (Spain settlement unseen/overlay 0; move near + refresh -> explored/overlay 2; move back -> explored true, not live, overlay 1; save contains `explored `; load keeps it/overlay 1 and same state key; old save without the line derives live memory at the loaded capital/no remote memory; malformed/duplicate fields rejected); v1.37 multi-army field test (two French defenders 3+2 vs Spain 14 -> group 5, Spain wins, both French 0, Spain survives in Lombardy; two French 6+3 vs Venice 2 -> group 9, France wins, primary moves onto Venice tile, French Wing stays and survives); campaign/battle/updater, campaign registry/identity (incl. 1494 load rejection; 1521 discovery, 5-power world/seeding/Francesco Sforza general/Lombardy owner 4, five-power save round-trip and base-campaign mismatch), additive patches (patch-only delta over base: fifth Arquebusiers object row over four-entry base rows padded, Firebrand trait, Cathedral, Ascanio, Lombardy Cathedral 1, unknown `bogus` key rejected), unit/company catalogue (five-unit Arquebusiers, vector rosters, custom four-company id-map round-trip/base rejection, malformed roster rejection, legacy N < 4 rebalance, recruitment helper, three-unit battle, base compatibility; tools strict id/name and shorter-row/object matchup tests; object matchup tools/visual not C++), building-catalogue and character-content rules covered headlessly; tools also reject invalid campaign ids/titles/future births and invalid company battle types/targets/duplicates |

The remaining blockers to a real conversion pipeline are map registries/packs and hex/irregular maps (v1.40.0 makes rectangular maps data with uncapped size/provinces; one settlement per province), the built-in family-template fallback, the building limits (first-three legacy slots, closed effects, three base card artworks), the unit limits (four engine archetypes/mechanics, four base cards/models, 14-strength cap, no per-unit models/art or per-campaign starting rosters; the 16-type cap is gone), campaign limits (no chooser, no per-campaign patch files/targeting, no campaign inheritance beyond patches, per-campaign victory conditions/starting-army compositions), the patch-merge limits (content sections only, add/override but no deletion/reorder, characters index-sensitive), and the absence of a content/asset pipeline and localization. v1.34.0 makes powers 2–8 with the five-power 1521 campaign and fixes the year-before-seeding ages, v1.33.0 adds additive patches and patch-only/campaign-only mods, v1.32.0 the data-driven unit catalogue, v1.31.0 campaign packs and campaign identity, v1.30.0 the building catalogue and v1.29.0 traits, ancillaries, automatic rules, name pools and explicit character lists; the current guides are [POWERS.md](../POWERS.md), [ADDONS.md](../ADDONS.md), [UNITS.md](../UNITS.md), [CAMPAIGNS.md](../CAMPAIGNS.md), [CONTENT_MODDING.md](../CONTENT_MODDING.md) and [CONSTRUCTION.md](../CONSTRUCTION.md). Powers are data 2–8 (not fixed); next are variable provinces/map geometry or further battle depth (explored memory and field multi-army have shipped), plus the remaining limits.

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
| 1 | Scenario / campaign metadata | id, title, start year/season, map id, player powers, victory conditions, start settings | v1.31.0: campaign files are complete scenarios under `assets/data/campaigns/` and mod `data/campaigns/`, selected with `--campaign` (base 1508 + 1512 example; v1.34.0 adds the five-power 1521 example); ids/titles and character birth years are validated; campaign id is saved/checked. v1.40.0 makes the map scenario data (optional `map`; base 160×160 Italy, 25×19 fixture) with uncapped size, provinces and powers; map registries/packs remain future. Victory conditions/starting-army compositions are not per-campaign. |
| 2 | Powers | id, name, sentiment/seat, colours, capital province, starting strength/provinces, army name, three taglines, character faction | v1.34.0: then **2–8 powers** (v1.40.0: minimum 2, **no upper cap** and four-card pagination with `POWERS a-b of N`); unique ids/capitals, each power owns its capital, `starting_provinces` matches the owned count, province owners/character factions resolve to power ids, character faction index is the power order; base 1508/1512 four, 1521 five (Duchy of Milan); four base crest textures are position-based, new powers use the monogram fallback (index ≥ 4 has no 3D crest billboard); no per-power mechanics/religions/governments; 1521 adds one Milanese character. |
| 3 | Provinces / map | id, name, settlement, owner, income, garrison, terrain/seed, adjacency, capital, buildings, starting units | v1.40.0: data maps with arbitrary rectangular size/province count (no upper cap; base 160×160/twelve provinces; 25×19/9 fixture); scenario `provinces` must match map ids in order/count and seeds in bounds; one settlement per province; `provinces[].buildings` maps starting levels by building id. Map PNG geometry is engine-validated; tools validate JSON/province ids. |
| 4 | Buildings | id, name (max 64, no pipes/control), optional reserved description, cost/turns per level, effects (income, defence, recruitment discount/unlock, fortification) | v1.40.0: any number of building types (v1.30.0 had 1–32) with per-building max level 20 and closed effects; first three legacy slots, indices 3+ extra; narrow legacy inference (`walls`/`barracks` ids); name/id delimiter rules; AI picks lowest-level affordable; blocking-defender estimate removes only fortification buildings' defence. No prerequisites/requirements/unit unlocks/wonders/localisation/description display; only 3 card artworks. |
| 5 | Units / companies | id, name, short_name, unit_name, men per point, stats, cost, share, battle_type, matchup, model/icon assets | v1.40.0: any number of company types (v1.32.0 had 1–16) over four engine archetypes (behaviour/model/card), strict ids, data names/costs/shares/stats, arrays 1–N (missing 1.0; empty/longer error) or object matchups, vector rosters, four-per-page UI, 11th `id=count` save field whenever the catalogue is not the exact legacy four ids in order, shared recruitment helper. Still fixed: four archetypes/mechanics, four base cards/models, 14-strength cap, no per-unit art, no per-campaign starting rosters. |
| 6 | Characters | id, name, gender, age/birth year, command, traits, ancillaries, family links, portrait, biography | v1.29.0: `characters` data (45 base records) plus trait/ancillary definitions, automatic rules, name pools and explicit lists; family-template fallback remains code. |
| 6a | Character content | trait/ancillary definitions (description reserved/not displayed), starting rules, name pools, explicit lists | v1.29.0 data slice; save-delimiter/length and duplicate validation; explicit empty/one-sided lists survive save/load while old saves missing fields get rules; command/morale effects only; no locale layer or acquisition during play. |
| 7 | Diplomacy / relations | initial relations, casus belli, alliance/truce rules, AI weights | New feature; schema drafted in MODDING_PLAN |
| 8 | Events / scripts | triggers, conditions, effects, text, choices | Needed for scenarios and narrative content |
| 9 | Localisation | key → translated text; culture/region names | Keep text out of code and data records |
| 10 | Assets | models, textures, portraits, icons, audio, music | Need a manifest with source/licence per file |

Migration rules:

- **Current boundary (v1.40.0):** powers (minimum 2, no upper cap), provinces/settlements, map size, campaign files, additive patches, the building catalogue, companies, characters and character content are data (rectangular maps, one settlement per province, army cap 4, per-building max 20); no map registry/overlay; the four engine battle archetypes and four base crest slots/models remain code-side (power count/order are per-campaign data, not a global fixed order). Fog of war is player-only live vision (own provinces plus radius 6 around living armies) plus permanent player-only explored memory: a v1.36.0 three-state terrain shader overlay (live bright, remembered dim with dim towns/labels, unseen dark), remembered tiles not selectable, enemy armies and the selected ring live-only, and a saved `explored` line (old saves derive live memory; no decay/AI memory). Field battles are multi-army from v1.37.0: both sides gather the primary plus living same-province supports (attacker primary may be outside); side strengths/companies are combined, command/morale are group maxima, names show ` +N`, the whole defender group is destroyed on attacker victory, supports stay and primary moves/spends movement/clears siege. Settlement attacks/sieges remain single-army; supports auto-join (no choice); no save change. AI field target strength uses the group strength; AI attacks bring own supports (strong-enough check still primary). The live mask is derived, not saved. AI is unfogged; no fog on the 2D map/rivers/borders/sea. Campaigns are full scenarios within that frame with additive patches layered on top (no chooser/per-campaign patch files/targeting/per-campaign victory conditions/custom map/campaign-local overlay beyond patches); patch-only and campaign-only mods are possible; new saves carry the campaign id (older saves load under the active campaign). The building catalogue keeps the first-three legacy slots/save fields, closed effects and only three base card artworks; reordering the first three definitions across saves is best-effort. The company catalogue keeps the four archetypes, four cards/models, 16-type/14-strength caps and no per-campaign starting rosters; the legacy four-id base/1512/sample save field is unchanged, with the id map for any other catalogue (malformed fields/unknown ids explicit; N < 4 legacy saves rebalance). The current guides are [ADDONS.md](../ADDONS.md), [UNITS.md](../UNITS.md), [CAMPAIGNS.md](../CAMPAIGNS.md), [CONTENT_MODDING.md](../CONTENT_MODDING.md) and [CONSTRUCTION.md](../CONSTRUCTION.md); powers are data 2–8 (not fixed); next are variable provinces/map geometry or further battle depth (explored memory and field multi-army have shipped), plus the remaining limits.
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
| 1 | Scenario and powers data — **scenario/powers slice shipped v1.12.0**; province data remains in Phase 2 | JSON loader for scenario metadata and powers; `assets/data/italy_1508.json`; `--scenario`; start-screen/campaign wiring; validation; tools validator | **Done for scenario/powers:** base-equivalence tests; a scenario can rename/re-colour a power, rename its army, change year/treasury/starting strength, and save/load with the scenario. Still exactly 4 powers at v1.12.0 (v1.34.0 makes them 2–8); at v1.12.0 traits/characters were still code-side (characters v1.16.0, rosters/stats v1.17.0, character content v1.29.0). |
| 2 | Province, building, roster, character data — **provinces v1.13.0, buildings v1.14.0, characters v1.16.0 and companies v1.17.0 shipped** | Provinces, buildings, starting rosters, characters move to data; base content in data files | **Provinces done; building catalogue now full data (v1.30.0, replacing the fixed three lines); characters done (optional 45-record cast); companies now full catalogue data from v1.32.0 (1–16 types over four engine archetypes, vector rosters) after the v1.17.0 names/stats/costs slice**; v1.29.0 adds data-driven trait/ancillary definitions, automatic rules, name pools and explicit character lists. Still fixed 4 powers (v1.34.0 makes the count 2–8) and 12 provinces with fixed map geometry at this phase; v1.31.0 adds campaign files as full scenarios, v1.34.0 makes powers data (2–8; 1521 five), while variable provinces/map geometry and custom maps are next. |
| 3 | Mod manifest, loader and scripting — **single mod v1.15.0, asset overlay v1.18.0, load order v1.19.0, Squirrel API 1 v1.20.0**; more hooks/script state/save metadata remain | `mods/` overlay, manifest schema, load order, validation, `--mod`/mods list, logs, embedded Squirrel | **Phase 3A+3B+3C:** repeatable `--mod`; dependency/order resolution; last-loaded scenario; layered assets; embedded Squirrel 3.2 with `on_scenario_start`/`on_turn_end`, read queries, two safe actions, step budget, no stdlib. Still to do: more hooks, persistent script/event state, save metadata. |
| 4 | Mod SDK and examples | Documented schema, sample "stretch" scenario, examples; maybe a small scripting/event layer | A new modder follows the current [POWERS.md](../POWERS.md), [ADDONS.md](../ADDONS.md), [UNITS.md](../UNITS.md), [CONTENT_MODDING.md](../CONTENT_MODDING.md) and [CAMPAIGNS.md](../CAMPAIGNS.md) guides to add powers within 2–8, a patch-only/campaign-only or full mod, company type, campaign, building, trait/ancillary, name and character and validate (`--check-scenario` for merged content); variable provinces/map geometry, custom maps and new engine battle archetypes wait for later slices |
| 5 | Content/asset pipeline | Pack/validate/build tools, manifest/licence checks, asset overlays, font/portrait/model/audio conventions | GUI/CLI can pack a mod and run it; assets validated; provenance report works |
| 6 | Feature depth | Backlog features: diplomacy, agents, fleet/naval, more battle depth, events/objectives, richer AI, deeper family/loyalty | Feature tests and performance budgets; game remains readable |
| 7 | Third-party formats | Import framework for open formats (JSON/CSV/glTF/PNG/OGG); documentation | Import round-trip tests; no proprietary format work |
| 8 | Legacy conversion gate | Total War/REX/Rome Remastered converters only if D1 is explicitly changed | Explicit user decision, legal review and clean-room plan; not started before that |

Phases can overlap (e.g. feature depth while tools mature), but the dependency order above is intentional. The v1.38.0 step is the client settlement UI/field manual/Retrain (only `retrain_army` in the core); v1.42.0 shows terrain through fog, carves river channels into the terrain and adds a skydome (REX not inspected); v1.41.0 adds construction/natural-look/sun/ring/movement polish (BUILD whole catalogue, flat river ribbons, natural terrain/two-colour borders, sun/projected ground shadows, horizontal rings, adjacent-region movement); v1.40.2 removes the arbitrary map-size cap; v1.40.1 hardens the map/save review (dynamic bounds, map-id rule, strong hash + legacy saves, non-square fog shader, family paging, full river endpoints, patch-relative map refs, map-id subtitles, exact base camera); v1.40.0 is the map/no-cap pass (data maps, uncapped powers/provinces/map/company/building counts, start pagination, map-scaled 3D, map-identity saves) folded with the client/art pass (single-soldier cards, unit-detail scroll, public-domain unit/building art, French mounted crossbowman, compact hourglass; company `description` data); the current engine-side step is content moddability: the power count (2–8), five-power 1521 example and year-before-seeding fix shipped in v1.34.0; v1.35.0 adds the client-side terrain fog overlay and hidden settlement models; v1.36.0 adds the explored-memory overlay and saved exploration (visibility rules still v1.28.0; memory is new save state); v1.37.0 adds multi-army field battles (group helpers in world; fought/auto results; AI target strength); additive patches and partial mods in v1.33.0, the unit catalogue in v1.32.0, campaign packs in v1.31.0 and the building catalogue in v1.30.0. Next are variable provinces/map geometry or further battle depth (the v1.37.0 field multi-army support and v1.36.0 explored memory are in; settlement/siege multi-army support, AI fogging and 2D/river/border/sea fog remain), plus the remaining limits; the current guides are [POWERS.md](../POWERS.md), [ADDONS.md](../ADDONS.md), [UNITS.md](../UNITS.md), [CAMPAIGNS.md](../CAMPAIGNS.md), [CONTENT_MODDING.md](../CONTENT_MODDING.md) and [CONSTRUCTION.md](../CONSTRUCTION.md).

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
| Current-state matrix | [2](#2-current-state-v1420) |
| Data domains and migration order | [4](#4-the-data-driven-migration) |
| Phase plan and gates | [6](#6-phase-plan-and-acceptance-gates) |
| Risks and mitigations | [8](#8-risks-and-mitigations) |
| Open decisions D1-D4 | [plans README](README.md#open-decisions) |
