# Modding plan — content packs, total conversions and the engine boundary

Status: **working plan**, night shift 2026-12-26. See [README.md](README.md) for open decisions and the plan index.

## Table of contents

1. [What a mod is](#1-what-a-mod-is)
2. [Current mod route (v1.34.0)](#2-current-mod-route-v1340)
3. [Target mod model](#3-target-mod-model)
4. [Manifest schema (draft)](#4-manifest-schema-draft)
5. [Content domains and stability](#5-content-domains-and-stability)
6. [Load order and overrides](#6-load-order-and-overrides)
7. [Runtime boundary and safety](#7-runtime-boundary-and-safety)
8. [Assets, provenance and licences](#8-assets-provenance-and-licences)
9. [Saves and compatibility](#9-saves-and-compatibility)
10. [Walkthrough: character content and the future conversion](#10-walkthrough-character-content-and-the-future-conversion)
11. [Milestones and acceptance](#11-milestones-and-acceptance)
12. [Index of schemas and tables](#12-index-of-schemas-and-tables)

## 1. What a mod is

Three kinds of modification, in order of support:

1. **Content pack** — data and assets only: a scenario, renamed powers/provinces, new buildings/units/characters, maps, portraits, UI theme, music. No engine C++ changes.
2. **Total conversion** — a full game/mod built on the engine: many content domains replaced, possibly new rules. Prefer data packs; source forks are the fallback until rule hooks/scripts cover it.
3. **Source fork** — a copy of the repository with C++ changes. Valid today; gets harder to merge as the engine changes. Tools should make forks/builds easier, not pretend they are data mods.

## 2. Current mod route (v1.34.0)

**Powers and the five-power 1521 campaign (v1.34.0):** scenario `powers` is **2–8** entries (not exactly four); `ScenarioDef.powers` is a vector and `World.factions`/make_world/seeding/AI/save validation use the count. Power fields are unchanged (`id`, `name`, `army_name`, `seat`, `color`, `capital_province`, `starting_strength`, `starting_provinces`, three taglines). The parser requires twelve provinces, unique ids/capitals, each power owning its capital, `starting_provinces` matching owned provinces, and every province/character reference resolving to a power (a character's faction index is the power order). The new `italy_1521` example (year 1521, treasury 170) has five powers — France (capital Piedmont/Turin), Venice, Papal States, Spain and `milan` (Duchy of Milan, Lombardy, colour 150,72,166, strength 8, 1 province) — 46 characters (45 base plus Francesco Sforza). `make_world` now sets year/season before seeding characters/generals, so Sforza (born 1495) is 26 and commands Milan rather than a Captain; 1512 ages also use 1512. Start screen/family tabs/faction map/locator are power-count driven (dynamic grid, keys 1–8, `1 - N choose`, `1-N switch power`), a fifth power uses the monogram/colour fallback and has no 3D crest billboard (four base crests remain position-based). Limits: 2–8 sanity cap, twelve provinces/fixed Italy map, no per-power mechanics/religions/governments, Captain fallback, 1521 one Milanese character/no family, powers are full-scenario data, no custom map. Any patch `powers` append/merge must still leave 2–8 valid powers. Guide: [POWERS.md](../POWERS.md).

**Additive patches and partial mods (v1.33.0):** a mod may ship `data/patches/*.json` (sorted per mod, applied in mod load order) after the active scenario is selected (base, last full-scenario mod, or `--campaign` file). A patch is a partial scenario object; allowed top-level keys `id`, `title`, `year`, `season`, `starting_treasury`, `powers`, `provinces`, `building_types`, `companies`, `characters`, `traits`, `ancillaries`, `trait_rules`, `name_pools`; unknown keys incl. `schema_version` error. `powers`/`provinces`/`building_types`/`companies` merge by `id`; `traits`/`ancillaries`/`characters` by `name`; `trait_rules` by `command`; existing entries deep-merge (nested objects merge, nested arrays replace), new entries append, order kept; `name_pools.male/female` append unseen names. No deletion/reorder; characters merge by name while family links are array indices. Merged JSON is re-parsed by the normal scenario parser. Full-scenario last-wins still applies; `--scenario` stays direct-file/no-mods. A manifest needs at least one of `data/scenario.json`, `data/patches/*.json` or `data/campaigns/*.json` (data/assets arrays still required; scripts optional); patch-only and campaign-only mods work; campaign-only campaigns appear in `--campaign`. Shorter positional matchup rows (up to N; missing 1.0; longer error) let patches append companies without rewriting base rows. New `--check-scenario` loads/merges/parses and prints `SCENARIO: ...`; `validate-scenario` stays one complete file and `validate-mod` manifest/JSON. Explicit patch/scenario load failures under a patch-only/patched `--mod`, explicit `--scenario` or `--check-scenario` print `SCENARIO: <error>` and exit 1 with no built-in fallback; base-only no-patch launch keeps the legacy fallback; full-scenario mod failures stay `MOD:` errors. Add-on guide: [ADDONS.md](../ADDONS.md).

**Unit/company catalogue (v1.32.0):** scenario `companies` is now 1–16 unit types (the base/1512/sample still four, with explicit `battle_type`). Each entry has a unique id (1–64 ASCII letters/digits/`_`/`-`/`.`; no `=`, comma, pipe, space or control; parser, validator and schema enforce, schema requires `id`), name (max 64), short_name (max 24), unit_name (max 64), `battle_type` (`pikes`/`swords`/`crossbows`/`cavalry`), `recruit_cost` 0–1000, `default_share` 0–1 (sum > 0), stats (`speed`/`melee_dps`/`ranged_dps` 0–20, `range` 0–100, `reload` 0–20, `morale` 0–100, `charge` 0–5) and a `matchup` row that is an N-number 0–10 array or an object keyed by target id (missing 1.0; unknown rejected). `battle_type` picks behaviour, procedural model and unit card; it is required for non-legacy ids and inferred from legacy ids when absent; any number of data units may share one of the four archetypes. `World.company_defs` is the vector catalogue and `Army.companies` the vector roster; `default_composition` distributes by data share. Recruit/roster pages show four per page with page hints when N > 4; the recruit hint has its own reserved row above the buttons and labels are fitted to width. Saves stay v8: only the exact legacy four ids in order keep the four-count field and write no 11th field; any other catalogue appends the 11th `id=count,...` field the loader prefers (unknown ids and malformed fields explicit errors; N < 4 legacy saves rebalance to preserve strength). No new art or archetypes. Implementing a fifth Arquebusiers (object row, crossbows) needs JSON only; full guide [UNITS.md](../UNITS.md).

**Campaign packs (v1.31.0):** a campaign is a complete scenario JSON file, selected with `--campaign <id>`. Scenario/campaign ids are 1–64 letters/digits/`_`/`-`/`.` (no spaces/control) and titles 1–80 chars with no pipes/control; parser and validator enforce both (schema records the id pattern and title length). The base `assets/data/italy_1508.json` is joined by `assets/data/campaigns/italy_1512.json` (id `italy_1512`, title `The War of the League of Cambrai`, year 1512, treasury 170, strengths 10/8/7/8; same frame/content otherwise) and, from v1.34.0, `assets/data/campaigns/italy_1521.json` (id `italy_1521`, title `The Italian Wars, 1521`, year 1521, treasury 170, five powers including `milan`, 46 characters with Francesco Sforza). `make_world` sets year/season before seeding characters (v1.34.0), so later-year ages/eligibility are correct. `discover_campaigns(base_data_dir, mod_dirs)` builds the registry from the base file, base campaign files sorted by filename, then active mod `data/campaigns/` files in load order (sorted per directory); no index; later file with the same id wins; invalid files are skipped. `--campaign` requires a following non-flag value and is mutually exclusive with `--scenario`; it may combine with `--mod` (mods still need their required `data/scenario.json`, so campaign-only mods are not yet possible; the mod log says `campaign selected by --campaign`). Unknown ids print available ids and exit. Without `--campaign`, old behaviour (base, last mod scenario, `--scenario`) applies. A character born after the campaign year is rejected at scenario load (`character '<name>' was born in <year>, after the campaign year <year>`); the validator reports it; programmatic `make_world` clamps future births. Base latest is 1502; 1512 chosen; a 1494 copy fails the headless test. Start-screen title/subtitle and window title use the campaign (the window title appends ` - <year>` only when the title does not already contain the year; the example is `The War of the League of Cambrai - 1512`); other modal branding remains fixed. New saves write `campaign <id>` after the v8 header and reject mismatch on load; older saves without it load under the active campaign; `iwmod inspect-save` prints the campaign. Tools `test_campaign_files_validate` validates both campaign files and `test_invalid_campaign_fields` rejects bad ids/titles/future births; headless tests cover registry/identity, save mismatch and the 1494 load failure. Limits: four powers/twelve provinces/fixed Italy map/four company types, no per-campaign victory/starting-army composition/custom map, no chooser/campaign editor/campaign-only mod/campaign-local overlay; full scenarios only. Guide: [CAMPAIGNS.md](../CAMPAIGNS.md).

**Building catalogue (v1.30.0): scenario `building_types` is 1–32 buildings with unique safe ids, names (max 64, no pipes/control; commas allowed), optional reserved descriptions, per-building cost/turn levels and a closed effect vocabulary (income, defence, recruitment discount/unlock, fortification); `provinces[].buildings` maps starting levels by id. The first three indices keep the legacy market/walls/barracks fields/save slots and indices 3+ use `extra_buildings`; save v8 appends an optional 10th extra-level field when >3 buildings. Base Walls/Barracks still reproduce old behaviour; legacy inference is narrow (`walls` gets fortification 1; id exactly `barracks` gets unlock 1; other old buildings get neither). Fortification is a separate wall pool reduced from the highest-level fortification building; AI blocking-defender estimates remove only fortification buildings' defence, and AI construction picks the lowest-level affordable building. Limits: closed effects, no prerequisites/requirements/per-building unit unlocks/unique buildings/wonders/localisation/description display, only three base card artworks; units/powers/provinces/map/campaign remain fixed.

**Character content (v1.29.0):** scenario `traits`, `ancillaries`, `trait_rules` and `name_pools` are data, and `characters` may carry explicit `traits`/`ancillaries`; effects resolve from definitions by name. The current step-by-step guide with JSON examples is [CONTENT_MODDING.md](../CONTENT_MODDING.md) (validation via `iwmod validate-scenario`/`validate-mod`, schema `tools/scenario.schema.json`). At v1.29.0 buildings were still 3 fixed lines/province fields/UI; v1.30.0 makes the catalogue data. Unit types (4 fixed company types/battle arrays), powers (4), provinces (12) and map geometry stay fixed (the 1508 campaign was the only one at v1.29.0; v1.31.0 adds campaign files); the family fallback templates remain code; character effects are command/morale only; there is no locale layer, trait acquisition or effective-Command rule. Next: dynamic unit/company types, then variable powers/provinces/map and remaining limits.

**Phase 1 (v1.12.0):** scenario metadata and the four powers' names, army names, seats, colours, capitals, starting strengths/province counts, taglines, year and starting treasury are now data in `assets/data/italy_1508.json`; run another file with `--scenario <path>`, and validate it with `iwmod validate-scenario`. **Phase 3C (v1.20.0):** Squirrel 3.2 core (MIT) event scripts: `scripts` in the manifest, `script_api` 1, `on_scenario_start`/`on_turn_end`, read queries, `send_message`/`add_treasury`, no stdlib, 200k step budget, no script state in saves yet. See [docs/SCRIPTING.md](../SCRIPTING.md).

**Phase 3B (v1.19.0; patches v1.33.0):** multiple mods: at v1.19.0 every mod shipped a complete scenario; dependencies/load_after/load_before determine order; the last-loaded scenario wins; asset overlays layer in order. From v1.33.0 the scenario is optional (patch-only/campaign-only mods); all active patches apply on top of the selected base/full scenario/campaign. Dependencies auto-load from sibling folders or `mods/<id>`. Scripts/save metadata remain future work.

**Phase 3B (v1.18.0):** a mod's `assets/` files overlay base fonts/UI/audio per file (mod first, base fallback); `--mod` log reports overlay active. Dependencies/load order/scripts/save metadata remain future work.

**Phase 2D (v1.17.0; unit catalogue v1.32.0; shorter rows v1.33.0):** at v1.17.0 the scenario's `companies` array controlled the four fixed company types' names, labels, costs, default shares, battle stats and matchup rows; absent fell back to base. v1.32.0 makes it 1–16 types with `battle_type`, N×N or object matchups and vector rosters; absent still falls back to the built-in base four. Recruitment UI and rules share `recruitment_enabled_at` (capital or any building whose `recruitment_unlock_level` is reached). Saves write the 11th `id=count` roster field only when the catalogue is not the exact legacy four ids in order; a malformed field or unknown id is an explicit error, and N < 4 legacy saves rebalance to preserve strength. Adding a fifth type is now JSON data; adding a fifth engine archetype or new art is still engine/art work.

**Phase 2C (v1.16.0; character content v1.29.0):** the scenario's optional `characters` array seeds initial characters (45 base records); absent uses built-in family templates. v1.29.0 adds data-driven trait/ancillary definitions, exact-Command automatic rules, name pools and explicit character lists. At v1.16.0 company rosters/battle stats were still code-side (moved to data in v1.17.0).

**Phase 3A (v1.15.0):** `iwmod new-mod` scaffolds `mods/<id>/mod.json` + `data/scenario.json`; `--mod <mod-dir>` loads that single data-only mod (manifest + engine range validated); `iwmod run -- --mod mods/<id>` runs it. Dependencies, load order, asset overlays and scripts are not loaded yet.

**Phase 2A (v1.13.0) + 2B (v1.14.0):** the twelve provinces (id, name, settlement, owning power, income, garrison, seed, starting Market/Walls/Barracks) and the three building lines' names/costs/turns/effects are data in the same scenario file and validated by `iwmod validate-scenario` (at v1.14.0; v1.30.0 expands this to the 1–32-building catalogue with per-building levels and the closed effect vocabulary). Ownership, starting buildings and building balance can be edited in a scenario. At v1.13.0–v1.14.0 everything beyond that required a source fork; later slices moved companies (v1.17.0), character content (v1.29.0; traits, ancillaries, automatic rules, name pools and explicit character lists), the building catalogue (v1.30.0; 1–32 buildings, per-building levels, closed effects, extra save slots) and campaign packs/campaign identity (v1.31.0; full scenario files under campaign dirs, `--campaign`, `campaign <id>` save line) to data. Still source/fixed: map geometry/adjacency, adding a fifth company type, powers/provinces/company counts/order, custom maps and many UI strings, plus building limits (first-three legacy slots, closed effects, only three card artworks) and campaign limits (full scenarios, no chooser/campaign-only mod). That is what the remaining Phase 2-3 work changes; dynamic unit/company types are next.

**Rivers (v1.23.0):** each province record can carry an optional `river` string (at most 32 characters; absent or empty = no river). It is static scenario content and is not saved: it adds +1 defence in settlement auto-resolve and, in a fought battle, one extra defender company (10 men via `default_composition`) plus +4 starting morale (a site bonus outside the trait/ancillary clamp), and drives the `River <name> (+1 def)` panel line, the settlement `River <name>: +1 defence in auto-resolve; +1 defender company and +4 morale in battle` prompt line, the field `River <name>: +1 defender company and +4 morale in a fought battle` prompt line and the start-locator `Rivers: ...` list. The drawn river courses are fixed stylised art in `src/rivers.hpp`, not data-driven paths; the campaign faction-map `Rivers:` list also uses those fixed names. The parser and `iwmod validate-scenario` check the field's type and 32-character limit, and `tools/scenario.schema.json` documents the optional `river` property. See [RIVERS.md](../RIVERS.md).

**Tile campaign (v1.24.0), field attacks/defenses (v1.25.0), tile-aware sieges (v1.26.0), AI siege use (v1.27.0) and fog of war (v1.28.0; terrain overlay and hidden towns v1.35.0; explored memory v1.36.0):** the campaign runs on campaign land tiles: armies have `tile_x`/`tile_z` (province derived), each army has 12 movement points per season, clicks open field battles or province attacks, AI attacks on player settlements or field armies prompt a settlement or field DEFENSE OF battle (v1.25.0), bombard/siege investment requires the army's tile to be four-neighbour adjacent to the settlement (v1.26.0), and an AI army already adjacent to a walled settlement it is not strong enough to assault invests it only when no blocking owner defender is present, or it can beat that defender once the Walls fall (v1.27.0; from v1.30.0 the blocking estimate removes only fortification buildings' defence, so permanent non-fortification defence still counts); otherwise it stops/waits. Province records still supply the 12 provinces, owners, income, garrisons and settlement seeds; the tile grid, land/adjacency, movement budget, battle-site sampling, AI field targeting, defensive-battle flow, tile-adjacent siege/bombardment (`army_adjacent_to_settlement`, `bombard_walls`, `begin_siege`, `advance_sieges`), AI siege investment (`run_ai_turn`/`begin_siege`) and player-only fog of war (`tile_visible_to_faction`, `province_visible_to_faction`, `army_visible_to_faction`; living-army vision radius 6, own-province land always visible; no scenario fields and no saved visibility state) are engine-side C++. v1.35.0 added the client-side 160×160 terrain fog overlay and hidden settlement models; v1.36.0 adds player-only permanent explored memory (`World.explored`, `refresh_explored`, `tile_explored`, `fog_overlay_mask`, three-state mask) and an optional `explored` save line. Remembered towns/labels are dim, enemy armies and the selected ring stay live-only, remembered tiles are not selectable; rivers/borders/2D map/sea remain visible and battles use `fogEnabled = 0`. Explored memory is engine-side dynamic state, not scenario data yet; the v1.37.0 field-battle groups are derived from existing armies/provinces and are not scenario fields either. Save v8 stays and no new scenario fields are required; field groups add no saved state. Adding or reshaping tiles/movement costs, AI heuristics or siege rules still requires a source fork. Save v8 stays and no new scenario fields are required; army lines append optional tile/movement fields and older saves load at the settlement/free tile, and a saved siege target is kept only when tile-adjacent and still enemy-owned. Scripting remains frozen at API 1. See [TILE_CAMPAIGN.md](../TILE_CAMPAIGN.md), [SIEGES.md](../SIEGES.md) and [FOG_OF_WAR.md](../FOG_OF_WAR.md).

Tools available now: `tools/iwmod.py` (build/test/package/doctor/storage/save inspect, `new-mod`, `validate-mod`, `validate-scenario`, `run`), `tools/iwmod_gui.py` (Mod Studio), plus art/audio/map generators. Scenario loading (`--scenario`), mod loading (`--mod`), asset overlays, load order and Squirrel scripts are implemented within the fixed content limits; this is not a full conversion pipeline. A `mods/` scaffold is a manifest plus scenario/assets/scripts. The current content guides are [CONTENT_MODDING.md](../CONTENT_MODDING.md) and [CAMPAIGNS.md](../CAMPAIGNS.md).

## 3. Target mod model

```
mods/
  my-mod/
    mod.json            manifest
    data/
      scenario.json     scenario metadata
      powers.json
      provinces.json
      buildings.json
      units.json
      characters.json
      events.json
      localization/en.json
    assets/
      portraits/...  ui/...  models/...  audio/...
    scripts/            optional, sandboxed later
    README.md
```

A mod is a directory with a manifest; a **pack** is a read-only archive of the same tree. The engine loads base content, then mods in order. A mod must be safe to load with unknown/extra files; it must validate before touching the world state.

## 4. Manifest schema (draft)

See `mod.schema.json` (shipped with the tools plan) for the machine-readable draft.

| Field | Type | Required | Meaning |
|---|---|---|---|
| `schema_version` | int | yes | Manifest schema version (start at 1) |
| `id` | string (lowercase slug) | yes | Stable mod id used in logs/save metadata |
| `title` | string | yes | Human name |
| `version` | string | yes | Mod version (semver-ish) |
| `engine_version` | string range/semver | yes | Engine version the mod targets |
| `description` | string | no | Short summary |
| `authors` | array | no | Names/handles; no private contact details |
| `license` | string | yes | Mod's own licence (must allow redistribution of its content) |
| `dependencies` | array of mod ids/versions | no | Load-order prerequisites |
| `load_after`/`load_before` | arrays | no | Optional ordering hints |
| `data` | array of data pack paths | no | JSON/CSV data files |
| `assets` | array of asset roots | no | Overlay asset directories |
| `content` | object | no | Inline data or references for small mods |
| `save_id` | string | no | Stable namespace for saves; defaults to id |
| `provenance` | object | no | Asset sources/licences summary |
| `experimental` | bool | no | Warn users; not loaded by default? |

Validation rules: unique id; version/engine grammar; dependency cycles; no path traversal (`..`, absolute paths); duplicate asset mappings are errors unless explicitly an override; unknown top-level fields warn in tolerant mode; referenced files must exist.

## 5. Content domains and stability

| Domain | Stable ID examples | Data needed | Stability promise |
|---|---|---|---|
| Scenario / campaign | `italy_1508`, `italy_1512`, `italy_1521` | id, title, year/season, map, powers, victory, starting treasury/strengths | Campaign files load from `assets/data/campaigns/` and mod `data/campaigns/` as complete scenarios; `--campaign` selects one; the map is still fixed to Italy and twelve provinces, while powers are data (2–8 from v1.34.0) and the 1521 example has five. Start-year vs character-birth-year rule applies (and v1.34.0 sets the year before seeding so ages/eligibility use it). No per-campaign victory conditions or custom maps yet. |
| Power | `france`, `venice`, `papal_states`, `spain`, plus `milan` in 1521 | name, seat, army_name, colour, capital, starting strength/provinces, three taglines | v1.34.0 data: 2–8 powers; unique ids/capitals, each power owns its capital, `starting_provinces` matches owned count; character faction index is power order; four base crest textures are position-based, new powers use the monogram fallback (index ≥ 4 has no 3D crest billboard); no per-power mechanics/religions/governments; 1521 adds one Milanese character. |
| Province | `piedmont`, `lombardy`, ... | name, settlement, income, garrison, owner, seed, buildings, adjacency, river (optional name, max 32 chars) | Stable keys; map geometry separate; river is a static field (not saved; documented in the scenario schema) |
| Building | `market`, `walls`, `barracks`, plus custom ids | name, optional reserved description, 1–20 cost/turn levels, income/defence/recruitment-discount/unlock/fortification effects | v1.30.0 data: 1–32 buildings, per-building max levels, unique safe ids, narrow legacy inference; first three indices keep legacy fields/saves, indices 3+ use `extra_buildings`, optional 10th save field; closed effects, no prerequisites/requirements/unit unlocks/wonders/localisation/description display; only three base card artworks. |
| Unit/company | strict id; base `pikes`, `swords`, `crossbows`, `cavalry` | name, short_name, unit_name, battle_type, cost, share, stats, array (1–N)/object matchup | v1.32.0 data: 1–16 types, ids 1–64 ASCII letters/digits/`_`/`-`/`.` (required in schema; no `=`), `battle_type` chooses one of four engine archetypes (behaviour/model/card), legacy-id inference when absent; arrays 1–N (missing 1.0; empty/longer error) or object rows; vector rosters; the 11th save `id=count` field whenever the catalogue is not the exact legacy four ids in order (malformed/unknown explicit errors; N < 4 legacy saves rebalance). No new archetypes, per-unit art/models or per-campaign starting rosters. |
| Character | position index; name, faction, birth year, command, can-command, female, family, optional traits/ancillaries | name, gender, birth year, command, traits, ancillaries, family, portrait | v1.16.0 data (`characters`); explicit traits/ancillaries v1.29.0; family-template fallback and further character fields (e.g. portrait ids) still future. |
| Trait/ancillary | name key (e.g. `Lucky`); base uses Bold/Cautious/Drillmaster/Sickly/Pious and Warhorse/Spyglass/Chronicler/Reliquary | name, optional description (reserved, not displayed yet), command/morale effect | v1.29.0 data-driven definitions and exact-Command automatic rules; names are keys (no locale layer), max 64 and free of commas/pipes/control characters, duplicate references rejected; effects command/morale only, no acquisition during play. |
| Name pool | `name_pools.male` / `name_pools.female` | given names for newborns; surname comes from the father | v1.29.0 data; entries max 64 and free of pipes/control (commas allowed); character names max 96; pools do not rename existing characters; family topology remains code. |
| Event | `...` | trigger, conditions, effects, text | Later phase |
| Localisation | keys | per-language strings | Later phase; ASCII fallback keys |

## 6. Load order and overrides

Proposed deterministic order:

1. Base game content.
2. Mods in dependency order (topological), tie-broken by manifest order then id.
3. Within a mod: base data → mod data → asset overlay; later wins for the same record field.
4. Explicit removals/`replace` markers if needed; validation reports overrides.
5. No numeric-ID assumptions: content is keyed by stable string ids, converted to runtime indices at load. This protects saves and compatibility.

## 7. Runtime boundary and safety

- Mods are data first. No arbitrary native code from untrusted mods by default.
- If a scripting layer is added, define a sandbox and deterministic order; document which rules can be changed and when. Scripts must be optional and validated.
- All actions go through engine commands with validation; mods should not mutate `World` directly.
- Loading is transactional: validate all content into temporary structures; only swap in on success. A bad mod must not leave a half-loaded world or corrupt a save.
- Save metadata may record active mod ids/versions for warnings; the base format should remain readable without the mod if practical. Save compatibility across mod versions is a documented best-effort, not automatic for arbitrary rule changes.

## 8. Assets, provenance and licences

- Every mod must declare its licence and asset sources. No Total War/REX/M2EX assets, no reverse-engineered data.
- Compatible asset licences for the current project: original/CC0/public domain/OFL for fonts/permissive placeholder art; check compatibility with the engine's CC BY-NC-SA if assets are non-commercial/share-alike.
- Asset manifest records path, creator/source, licence, and modifications. `iwmod` validation should report missing provenance fields for assets (warn first, error later).
- Third-party game assets remain the property of their owners; a converter does not make them distributable. This is a core reason conversion is gated.
- Original UI/audio generators remain the default; mods may replace or add assets.

## 9. Saves and compatibility

- Use stable string ids in data; runtime numeric indices are an internal representation. Save conversion maps old keys.
- Current v1.36.0: additive patches are static scenario content, not saved: load with the same active base/campaign and patches; a patch changing the merged company catalogue follows the v1.32.0 id-map roster rules. Saves validate player/treasury/owner/character/army indexes against the active power count (2–8); a 1521 five-power save is rejected under the base campaign via the campaign mismatch. The 1521 manual test has player 4, five treasuries (170), five armies and 46 characters. Saves keep trait/ancillary **names** and whether those fields were present, so explicit empty and one-sided lists survive load; older saves without the fields still get the automatic rules. Company definitions are static data and not stored; an exact legacy-four-id army line keeps the four-count field, while any other catalogue appends an optional 11th `id=count,...` field that the loader prefers by id (unknown ids and malformed fields rejected; N < 4 legacy saves rebalance to preserve strength); older four-count saves under a larger catalogue fill the first four and extras 0. `inspect-save` prints the roster field when present. Company/base save compatibility and the 1512 campaign line are retained; the optional v1.36.0 `explored` memory line is independent of scenario content, old saves without it derive live memory, and malformed length/hex is an explicit error. Definitions, rules and name pools are scenario data and are not stored; effects resolve from the loaded scenario, and unknown names add nothing at runtime. Building levels live in the legacy market/walls/barracks fields (indices 0–2) and `extra_buildings` (indices 3+); a catalogue with more than three buildings appends an optional 10th comma-separated extra-level field to each province line, while old nine-field saves load extras at 0. Every new save writes `campaign <id>` after the v8 header; load rejects a mismatch with the active scenario id, while older saves without the line load under the active campaign. Save v8 is unchanged otherwise.
- Target (not yet implemented): mods should carry a `save_id`/version and saves should record it in a future save header; a save with mod-added content loaded without the mod should fail with a clear "missing content" message rather than silently use unknown names. Adding that metadata is a format change (bump save version).
- Base-game saves should continue to load without mods; engine tests should include a mod fixture loaded/unloaded to prove the base tests still pass.

## 10. Walkthrough: character content and the future conversion

Current v1.36.0 flow for powers, patches, content, units, buildings, campaign files and explored-memory saves (see [POWERS.md](../POWERS.md), [ADDONS.md](../ADDONS.md), [CONTENT_MODDING.md](../CONTENT_MODDING.md), [UNITS.md](../UNITS.md) and [CAMPAIGNS.md](../CAMPAIGNS.md) for the JSON to edit):

1. `python3 tools/iwmod.py new-mod "Florence Ascendant" --id florence-ascendant`
2. Edit `mods/florence-ascendant/data/scenario.json` (or, for a patch-only/campaign-only mod, add `data/patches/*.json` and/or `data/campaigns/*.json` instead of a full scenario): add or edit companies (for example the guide's Arquebusiers over `crossbows`; shorter base rows are accepted from v1.33.0), add or edit buildings (the guide's fourth Cathedral or a Keep), add a trait/ancillary, update `trait_rules`, change `name_pools` and add or edit a `characters` record. The building, unit and Lucky/Crown examples fit this step; see [UNITS.md](../UNITS.md) and [CAMPAIGNS.md](../CAMPAIGNS.md).
3. `python3 tools/iwmod.py validate-mod mods/florence-ascendant`
4. `python3 tools/iwmod.py run -- --mod mods/florence-ascendant`
5. `python3 tools/iwmod.py inspect-save` to inspect the resulting base save.

This flow edits powers (2–8 powers per scenario; the 1521 example adds the Duchy of Milan, a fifth power and a new character), the company catalogue (1–16 types over four engine archetypes), buildings/starting building levels, traits, ancillaries, automatic rules, name pools and characters, and can add campaign files. A campaign-only mod no longer needs `data/scenario.json`; patch-only and campaign-only mods are validated with `--check-scenario --mod <dir>` (optionally `--campaign <id>`). Adding a new power is now data (within 2–8, on the fixed twelve-province map; see [POWERS.md](../POWERS.md#3-the-five-power-1521-example)); adding a province or custom map (the older total-conversion target) is still not runnable: provinces remain exactly twelve and the Italy map is fixed; new engine battle archetypes/models are future slices. The building catalogue is bounded by the first-three legacy slots, closed effects and three base card artworks; the unit catalogue is bounded by four archetypes/models/cards, 16 types and 14 strength. The older powers/provinces walkthrough is therefore a target, not a current instruction.

For a complete standalone file, `iwmod validate-scenario tools/iw_examples/sample-mod/data/scenario.json` still checks one scenario without patches; patch-only/campaign-only mods use `--check-scenario`.

## 11. Milestones and acceptance

| Milestone | Output | Acceptance |
|---|---|---|
| M1 manifest scaffold/validator | CLI `new-mod`, `validate-mod`; schema; sample manifest | Manifest errors are actionable; no engine change required — **done** |
| M2 scenario/power loader | Data files + loader + tests | Base game equivalent; mod changes power name/colour/capital — **done** (v1.12.0–v1.14.0) |
| M3 province/building/unit/campaign content | Content tables + loaders + tests | Base tests pass; a mod adds a campaign, building or unit within engine limits — **partial:** the building catalogue (v1.30.0), campaign files (v1.31.0), the 1–16-type company catalogue (v1.32.0 over four engine archetypes), additive patches and patch-only/campaign-only mods (v1.33.0), powers 2–8 and the five-power 1521 example (v1.34.0), characters and character content are data; provinces (12), custom maps and new engine archetypes/art remain future |
| M4 asset overlay | `--mod` + icon/portrait/UI/audio lookup + tests | Mod UI asset override visible; missing asset falls back — **done** (assets only, no model overlay) |
| M5 total-conversion seed | sample mod using many domains; guide | A new modder can follow the guide end to end — **partial:** guides and sample cover the current power, patch, campaign, unit, building and character-content slices; total conversion is future |
| M6 save/mod metadata | save version with active mod info; validation | Missing content produces a clear error; base saves still load — **partial:** save v8 works and unknown trait names add nothing; save metadata/missing-content errors are future |

## 12. Index of schemas and tables

| Index | Location |
|---|---|
| Manifest field table | [4](#4-manifest-schema-draft) |
| Content domains table | [5](#5-content-domains-and-stability) |
| Load-order rules | [6](#6-load-order-and-overrides) |
| Licence/provenance rules | [8](#8-assets-provenance-and-licences) |
| Milestones | [11](#11-milestones-and-acceptance) |
| Converters and gating | [CONVERSION_PLAN.md](CONVERSION_PLAN.md) |
| Tools and schema file | [TOOLS_PLAN.md](TOOLS_PLAN.md) |
