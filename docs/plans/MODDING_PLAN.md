# Modding plan — content packs, total conversions and the engine boundary

Status: **working plan**, night shift 2026-12-26. See [README.md](README.md) for open decisions and the plan index.

## Table of contents

1. [What a mod is](#1-what-a-mod-is)
2. [Current mod route (v1.10.0)](#2-current-mod-route-v1100)
3. [Target mod model](#3-target-mod-model)
4. [Manifest schema (draft)](#4-manifest-schema-draft)
5. [Content domains and stability](#5-content-domains-and-stability)
6. [Load order and overrides](#6-load-order-and-overrides)
7. [Runtime boundary and safety](#7-runtime-boundary-and-safety)
8. [Assets, provenance and licences](#8-assets-provenance-and-licences)
9. [Saves and compatibility](#9-saves-and-compatibility)
10. [Walkthrough: a hypothetical mod](#10-walkthrough-a-hypothetical-mod)
11. [Milestones and acceptance](#11-milestones-and-acceptance)
12. [Index of schemas and tables](#12-index-of-schemas-and-tables)

## 1. What a mod is

Three kinds of modification, in order of support:

1. **Content pack** — data and assets only: a scenario, renamed powers/provinces, new buildings/units/characters, maps, portraits, UI theme, music. No engine C++ changes.
2. **Total conversion** — a full game/mod built on the engine: many content domains replaced, possibly new rules. Prefer data packs; source forks are the fallback until rule hooks/scripts cover it.
3. **Source fork** — a copy of the repository with C++ changes. Valid today; gets harder to merge as the engine changes. Tools should make forks/builds easier, not pretend they are data mods.

## 2. Current mod route (v1.10.0)

**Phase 1 (v1.12.0):** scenario metadata and the four powers' names, army names, seats, colours, capitals, starting strengths/province counts, taglines, year and starting treasury are now data in `assets/data/italy_1508.json`; run another file with `--scenario <path>`, and validate it with `iwmod validate-scenario`. **Phase 3C (v1.20.0):** Squirrel 3.2 core (MIT) event scripts: `scripts` in the manifest, `script_api` 1, `on_scenario_start`/`on_turn_end`, read queries, `send_message`/`add_treasury`, no stdlib, 200k step budget, no script state in saves yet. See [docs/SCRIPTING.md](../SCRIPTING.md).

**Phase 3B (v1.19.0):** multiple mods: every mod ships a complete scenario; dependencies/load_after/load_before determine order; the last-loaded scenario wins; asset overlays layer in order. Dependencies auto-load from sibling folders or `mods/<id>`. Scripts/save metadata remain future work.

**Phase 3B (v1.18.0):** a mod's `assets/` files overlay base fonts/UI/audio per file (mod first, base fallback); `--mod` log reports overlay active. Dependencies/load order/scripts/save metadata remain future work.

**Phase 2D (v1.17.0):** the scenario's `companies` array controls the four fixed company types' names, labels, costs, default shares, battle stats and matchup rows; absent falls back to base. Adding a fifth company type is not supported yet.

**Phase 2C (v1.16.0):** the scenario's optional `characters` array seeds initial characters (45 base records); absent uses built-in family templates. Company rosters/battle stats remain code-side.

**Phase 3A (v1.15.0):** `iwmod new-mod` scaffolds `mods/<id>/mod.json` + `data/scenario.json`; `--mod <mod-dir>` loads that single data-only mod (manifest + engine range validated); `iwmod run -- --mod mods/<id>` runs it. Dependencies, load order, asset overlays and scripts are not loaded yet.

**Phase 2A (v1.13.0) + 2B (v1.14.0):** the twelve provinces (id, name, settlement, owning power, income, garrison, seed, starting Market/Walls/Barracks) and the three building lines' names/costs/turns/effects are data in the same scenario file and validated by `iwmod validate-scenario`. Ownership, starting buildings and building balance can be edited in a scenario. Everything beyond that currently still requires a source fork: map geometry/adjacency, adding a fourth building line or changing max level, unit types/stats, starting characters and many UI strings are in C++/headers. That is what the rest of Phase 2-3 of the engine plan changes.

**Rivers (v1.23.0):** each province record can carry an optional `river` string (at most 32 characters; absent or empty = no river). It is static scenario content and is not saved: it adds +1 defence in settlement auto-resolve and, in a fought battle, one extra defender company (10 men via `default_composition`) plus +4 starting morale (a site bonus outside the trait/ancillary clamp), and drives the `River <name> (+1 def)` panel line, the settlement `River <name>: +1 defence in auto-resolve; +1 defender company and +4 morale in battle` prompt line, the field `River <name>: +1 defender company and +4 morale in a fought battle` prompt line and the start-locator `Rivers: ...` list. The drawn river courses are fixed stylised art in `src/rivers.hpp`, not data-driven paths; the campaign faction-map `Rivers:` list also uses those fixed names. The parser and `iwmod validate-scenario` check the field's type and 32-character limit, and `tools/scenario.schema.json` documents the optional `river` property. See [RIVERS.md](../RIVERS.md).

**Tile campaign (v1.24.0), field attacks/defenses (v1.25.0), tile-aware sieges (v1.26.0), AI siege use (v1.27.0) and fog of war (v1.28.0):** the campaign runs on campaign land tiles: armies have `tile_x`/`tile_z` (province derived), each army has 12 movement points per season, clicks open field battles or province attacks, AI attacks on player settlements or field armies prompt a settlement or field DEFENSE OF battle (v1.25.0), bombard/siege investment requires the army's tile to be four-neighbour adjacent to the settlement (v1.26.0), and an AI army already adjacent to a walled settlement it is not strong enough to assault invests it only when no blocking owner defender is present, or it can beat that defender once the Walls fall (v1.27.0); otherwise it stops/waits. Province records still supply the 12 provinces, owners, income, garrisons and settlement seeds; the tile grid, land/adjacency, movement budget, battle-site sampling, AI field targeting, defensive-battle flow, tile-adjacent siege/bombardment (`army_adjacent_to_settlement`, `bombard_walls`, `begin_siege`, `advance_sieges`), AI siege investment (`run_ai_turn`/`begin_siege`) and player-only fog of war (`tile_visible_to_faction`, `province_visible_to_faction`, `army_visible_to_faction`; living-army vision radius 6, own-province land always visible; no scenario fields and no saved visibility state) are engine-side C++ and are not scenario data yet. Adding or reshaping tiles/movement costs, AI heuristics or siege rules still requires a source fork. Save v8 stays and no new scenario fields are required; army lines append optional tile/movement fields and older saves load at the settlement/free tile, and a saved siege target is kept only when tile-adjacent and still enemy-owned. Scripting remains frozen at API 1. See [TILE_CAMPAIGN.md](../TILE_CAMPAIGN.md), [SIEGES.md](../SIEGES.md) and [FOG_OF_WAR.md](../FOG_OF_WAR.md).

Tools available now: `tools/iwmod.py` (build/test/package/doctor/storage/save inspect, mod scaffolding), `tools/iwmod_gui.py` (Mod Studio), plus art/audio/map generators. Native mod loading of content/asset packs is **planned**, not yet implemented. A `mods/` scaffold created now is a manifest and folder layout for the upcoming loader; engine loading must not be claimed until Phase 3 lands.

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
| Scenario | `italy_1508` | name, year/season, map, powers, victory | Stable once Phase 1 lands |
| Power | `france`, `venice`, `papal`, `spain` | name, adjective, colours, crest, capital, army names | Stable keys; display names localisable |
| Province | `piedmont`, `lombardy`, ... | name, settlement, income, garrison, owner, seed, buildings, adjacency, river (optional name, max 32 chars) | Stable keys; map geometry separate; river is a static field (not saved; documented in the scenario schema) |
| Building | `market`, `walls`, `barracks` | name, description, levels, costs, turns, effects | New buildings possible once effects are data-driven |
| Unit/company | `pike`, `sword`, `crossbow`, `horse` | name, type, stats, costs, battle role, model/icon | New types subject to battle-engine support |
| Character | `charles_damboise`, ... | name, gender, birth year, command, traits, ancillaries, family, portrait | New characters/lines once characters are data |
| Trait/ancillary | `bold`, `cautious`, ... | name, description, command/morale effect | Effects data-driven in Phase 2/3 |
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
- Mods should carry a `save_id`/version; saves could record it in a future save header. Adding that field is a format change (bump save version).
- Base-game saves should continue to load without mods; a save with mod-added content loaded without the mod should fail with a clear "missing content" message rather than silently corrupt.
- Engine test suite should include a mod fixture loaded/unloaded to prove the base tests still pass.

## 10. Walkthrough: a hypothetical mod

Target after Phase 2/3 (not yet runnable today):

1. `python3 tools/iwmod.py new-mod \"Florence Ascendant\" --id florence-ascendant`
2. Edit `mods/florence-ascendant/data/powers.json` to add/replace a power and `provinces.json` to add Florence as a province.
3. `python3 tools/iwmod.py validate-mod florence-ascendant`
4. `python3 tools/iwmod.py build --mod florence-ascendant` (loader integration comes in Phase 3)
5. `python3 tools/iwmod.py run --mod florence-ascendant` (planned CLI flag; current game has no `--mod` yet)
6. `python3 tools/iwmod.py inspect-save` to check the resulting save.

The current night-shift implementation provides steps 1 and 3 for manifest/data existence and step 6 for base saves; engine loading is not wired yet and will be documented as such.

## 11. Milestones and acceptance

| Milestone | Output | Acceptance |
|---|---|---|
| M1 manifest scaffold/validator | CLI `new-mod`, `validate-mod`; schema; sample manifest | Manifest errors are actionable; no engine change required |
| M2 scenario/power loader | Data files + loader + tests | Base game equivalent; mod changes power name/colour/capital |
| M3 province/building/unit content | Content tables + loaders + tests | Base tests pass; a mod adds a building or unit within engine limits |
| M4 asset overlay | `--mod` + icon/portrait/UI/audio lookup + tests | Mod UI asset override visible; missing asset falls back |
| M5 total-conversion seed | sample mod using many domains; guide | A new modder can follow the guide end to end |
| M6 save/mod metadata | save version with active mod info; validation | Missing content produces a clear error; base saves still load |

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
