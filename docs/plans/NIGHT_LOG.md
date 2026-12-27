# Night-shift log

Running record of the 2026-12-26/27 night shift (user going to bed; work continues until 06:00 Australia/Perth where practical). Newest entries at the top. Decisions and open questions are in [README.md](README.md); plans are indexed there.

## 2026-12-27 — rivers and campaign battle sites (v1.23.0, branch `night/feature-rivers-battle-sites`)

- User asked for rivers next, then added: battles should be able to take place on any tile an army can stand on, like Rome: Total War. Implemented both in one batch.
- Rivers: optional static `river` string (max 32 chars) per province; Po in Piedmont/Lombardy/Venetia, Adige Verona, Tagliamento Friuli, Reno Romagna, Arno Tuscany, Tiber Latium, Volturno Naples, Ofanto Apulia, Crati Calabria; Liguria none. Parser/default/base + sample JSON; validator and tools/scenario.schema.json; not saved (v8). Nine fixed stylised courses in `src/rivers.hpp`; 3D dark-blue ribbons + light highlight; 2D light-blue lines; start locator selected `Rivers: ...` (wide); faction map wrapped rivers list; no river labels.
- Rules: +1 defence in auto-resolve; fought battle defender gets one extra company (10 men) and +4 starting morale. Review caught the morale clamp: moved river morale to `BattleSetup::defender_site_morale_bonus`, applied outside the [-10,10] trait clamp. Province panel `River <name> (+1 def)`; pre-battle line updated.
- Battle sites: `BattleSetup::site_elevation`/`site_river`; `Battlefield` river band; `campaign_battle_site` in world.cpp samples 64x64 around the target province's settlement seed, shrinks samples in sea/neighbour back to target-province land, normalises 1.15–3.10; all 12 provinces can host a battle; player-fought battles use the site; a river adds a blue band. AI attacks still auto-resolve; no defensive-battle prompt. Generic seeded field remains fallback.
- Review fixes: duplicate `fight_player_battle` removed; morale clamp; river company; target-province land sampling; schema/validator gaps; 32-char limit; Tagliamento trimmed to coast. Tests: C++ 3/3 (river defence/morale, all-province site grids, site pass-through, site morale clamp), tools 10/10 (river type/length incl. explicit null), GUI self-test; validate-scenario/mod. Visual: river-tester 1600, compact-tester 1024, lead captures for start/campaign/faction map/pre-battle/battle. Docs writer updated README/RELEASE_NOTES/RIVERS/ROADMAP/DESIGN/AGENTS/FACTION_MAPS/MODDING_PLAN.
- Released **v1.23.0** (commit 4459e79): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.23.0 — source/Linux/Windows archives + SHA256SUMS; CI green on main, tag and branch; installed copy auto-updated to v1.23.0 (start footer and README show 1.23.0; installed assets include rivers); Windows zip staged; Discussion updated. Share audit: same three pre-existing public upstream e-mail findings.
- Limits: army positions are provinces, not sub-province cells; all 12 land provinces can host a battle, but AI attacks still auto-resolve and there is no defensive-battle prompt. River band is visual-only; no bridges/ferries/crossing movement. Next: defensive battles if wanted, fog of war, then generalizing fixed limits.

## 2026-12-27 — portraits, unit/building cards, Army Roster (v1.22.0, branch `night/feature-portraits-cards`)

- User clarified "world" meant the entire playable campaign map, not Earth; asked for fewer compile/test cycles and many parallel subagents. Understood and applied: one large edit batch (portraits/cards/roster/fonts) before compiling, then targeted visual tests; teammates used for UI testing (1600 and 1024), code review, docs and art (art teammate was interrupted after no files; lead generated the art).
- New `tools/build_cards.py` (Pillow, deterministic, original): 32 male + 24 female portraits (128x160) in `assets/ui/portraits/`; 4 unit cards + 3 building cards (160x112) in `assets/ui/cards/`; contact sheet `docs/screenshots/cards-contact-sheet.png`.
- UI: portraits in family-tree nodes (left framed, dead dim, gold commander frame), pre-battle/siege modal (attacker/defender generals; garrison none), Army Roster general card. Portrait chosen by sex + FNV-1a(name); fallback medallion. Building cards in Workshops rows. Unit cards in battle selected-company panel and new **Army Roster** overlay (R or ARMY ROSTER button; only when selected province has a player army; traits/ancillaries, four cards, counts/men/stats, dim empty types). Presentation only; no rules/save/data-model changes; save v8.
- Fixed from code review: battle selected card no longer overlaps text/morale bar; roster general names fit (fit-text); roster header men total = strength*10; compact family names fit; pre-battle general line fits between portraits; fallback unit-card icons dim. Added `fit_text_size`; body fonts (EB Garamond) now load at a 36px atlas with mipmaps + trilinear (small text improved, still thin at 11-14px).
- Verified: 3/3 C++ tests, 10/10 tools, GUI self-test; visual tests 1600x900 and 1024x640 for family (all 4 powers, long names), workshops, roster (France/Spain; 90 men; four cards), pre-battle with both generals, battle selected company card; no runtime errors. Teammates: ui-tester (full pass, small-text report), compact-tester (1024 pass), code-reviewer (issues fixed), docs-writer (README/RELEASE_NOTES/ART/ROADMAP/DESIGN/AGENTS/tools README).
- Released **v1.22.0** (commit 082a3f8): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.22.0 — source/Linux/Windows archives + SHA256SUMS; CI green on main and tag; installed copy auto-updated to v1.22.0 (56 installed portraits); Windows zip staged; Discussion updated. Share audit: same three pre-existing public upstream e-mail findings.
- Next: rivers, fog of war, then generalizing the fixed faction/province/building/unit limits; scripting stays API 1.

## 2026-12-27 — faction maps (v1.21.0, branch `night/feature-faction-maps`)

- User clarified: faction maps = start-screen locator (selected faction's starting regions, starting settlements, goal settlements; world map optional later); campaign ownership map mode; cards for existing and more building/unit types; long-term scope similar to Rome: Total War (21 factions etc.). Scripting frozen at API 1 until more game features exist.
- Added `build_faction_map_texture` from the 160x160 Italy province/elevation grid (faction colours, elevation shading, borders, sea); shared `draw_faction_map_panel` for start screen (selected faction dims others, starting settlements + goal capitals with rings) and campaign (all owner colours, all settlement labels, player capital). Start-screen layout rewritten to 2x2 cards left + locator panel right (works 1024/1600; tested). Campaign overlay via V or new FACTION MAP button; legend with province counts/treasury; read-only.
- Added FACTION MAP button to action stack. Fixed C/B/V-open overlays closing immediately on the opening key by ignoring the exit key on the first frame (family/build/faction map).
- Tested: start screen 1600x900 (France, Venice selected) and 1024x640; campaign faction map via button at 1600x900; C++ 3/3, tools 10/10, GUI self-test. Screenshots docs/screenshots/faction-select.png, faction-map.png. Note: one test accidentally used real display :0 (screenshot of desktop) — reran on fresh Xvfb; no project effect.
- Limits: Italy-only map (world locator later when playable map expands), read-only mode, goal capitals hardcoded from current victory rule; no fog/rivers/map editor. Save v8.
- Released **v1.21.0** (commit ee9935a): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.21.0 — source/Linux/Windows archives + SHA256SUMS; CI green on main/tag/branch; installed copy auto-updated to v1.21.0; Windows zip staged; Discussion updated. Share audit: same three pre-existing public upstream e-mail findings.
- Next: portraits/unit/building cards, rivers, then fog of war and fixed-limit generalization; scripting stays API 1.

## 2026-12-27 — Phase 3C Squirrel scripting (v1.20.0, branch `night/phase-3c-squirrel`)

- User decided on Squirrel (like REX) instead of declarative-only/Lua; no C ABI/DLL injection. Vendored Squirrel 3.2 core (MIT) under `third_party/squirrel` (core only; no sqstdlib). Local documented patch adds `_abortrequested`, `sq_abortvm`, `_steps_remaining`, `sq_setexecutionbudget`; Execute loop enforces instruction budget; line debug hook also abortable.
- Added `ScriptEngine` (`src/scripting.*`): initialize VM + register API; load `.nut` scripts from mod `scripts` paths; compile from memory; hooks; step budget (200k) per load/hook; catches compile/runtime errors. API 1: hooks `on_scenario_start`/`on_turn_end`; queries get_api_version/get_turn/get_year/get_season/get_season_name/get_player_faction/get_result/get_faction_count/get_province_count/get_faction_name/get_faction_treasury/get_faction_income/get_faction_province_count/get_faction_army_count/get_province_name/get_province_settlement/get_province_owner/get_province_garrison; actions send_message/add_treasury. No file/IO/system/network/clock; no RNG. Script state not saved; hooks not run on load.
- Manifest: `script_paths`, optional `script_api` (must be 1); sample/new-mod include script_api and sample events.nut; tools validate/warn.
- Main: `--check-scripts` compiles and exits; `--mod` repeatable as before; `ScriptEngine` loaded before window; scenario-start after make_world/restart; turn-end after play_turn before toast. `--check-scripts` also available via `iwmod script-check --mod`.
- Tests: 3/3 C++ (API queries/actions, missing hook no-op, sandbox `file` absent, infinite loop budget abort, compile errors? runtime), 10/10 tools, GUI self-test. Manual Xvfb sample mod: end-turn toast "Sample mod: the first full turn has ended. (+7 more)" (`docs/screenshots/script-event.png`); `script-check` works on sample and new-mod scaffold.
- Limits: two hooks/two actions; no persistent script/event flags; no AI/diplomacy scripting; API 1 WIP; save v8 unchanged, WIP save policy.
- Released **v1.20.0** (commit 43568db): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.20.0 — source/Linux/Windows archives + SHA256SUMS; CI green on main and tag (plus branch); installed copy auto-updated to v1.20.0 and installed `--check-scripts --mod tools/iw_examples/sample-mod` compiled the sample script; Windows zip staged; Discussion updated. Share audit: same three pre-existing public upstream e-mail findings (Squirrel added no findings).
- Next: more hooks, persistent script/event state (likely save format change), scriptable rules/AI/diplomacy, more API docs/tools.

## 2026-12-27 — Phase 3B load order/dependencies (v1.19.0, branch `night/phase-3b-load-order`)

- User chose option 1: full-scenario mods, **last loaded scenario wins**; dependencies/load order for assets and scenario precedence.
- `ModManifest` gains `dependencies`, `load_after`, `load_before`, `mod_dir`; loader parses them (dependencies as ids or objects with `id`). `resolve_mod_chain(mod_dirs, chain, error)` loads selected mods, auto-discovers missing dependencies from sibling folders or `mods/<id>`, rejects duplicate ids/missing deps, builds dependency/load_after/load_before edges and returns a deterministic topological order (cycle error).
- `resolve_asset_file(base, overlay_roots, relative)` layers overlays in reverse load order (later wins, base fallback); main `g_mod_asset_roots` vector. `--mod` is repeatable; main resolves chain, builds asset roots, loads the last mod's scenario, logs `loaded N mod(s) [a -> b]; scenario from 'b'; asset overlays: M`.
- Tests: C++ dependency auto-discovery, selected order, topological reorder, load_before, missing dependency, cycle; layered asset precedence/fallback. 3/3 C++ + 10/10 tools + GUI self-test. Manual Xvfb with `/tmp/mods/lib` + `/tmp/mods/total` (only `total` passed; lib auto-discovered): `[lib -> total]`, year 1530/Total France scenario from total, horse crest from lib asset and wood background from total asset (`docs/screenshots/mod-load-order.png`).
- Limits: scripts/save metadata still future; each mod needs a complete scenario; missing load_after/load_before hints are ignored. Save v8 unchanged; WIP save policy.
- Released **v1.19.0** (commit 0019212): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.19.0 — source/Linux/Windows archives + SHA256SUMS; CI green on branch/main/tag; installed copy auto-updated and verified `/tmp/mods/total` loads `[lib -> total]` with 2 asset overlays; Windows zip staged; Discussion updated. Share audit: same three pre-existing public upstream e-mail findings.
- Next: scripting and save metadata. Scripting scope/language/sandbox needs a user decision before implementation; save metadata can be done without it.

## 2026-12-27 — Phase 3B mod asset overlay (v1.18.0, branch `night/phase-3b-asset-overlay`)

- Added `resolve_asset_file(base_root, overlay_root, relative)` (pure filesystem) to content; returns mod copy when present else base path. `g_mod_asset_root` set from `--mod` manifest asset paths/`assets/`.
- `load_fonts` (primary/fallback), `load_art` (crests/icons/UI textures/title background/corners), `set_window_icon` and `init_audio` now use the overlay-aware `asset_file`/resolver; missing files fall back per file. Fonts/audio/UI can be replaced by a mod without copying base assets. Log reports "asset overlay active" or "no asset overlay".
- Tests: C++ resolver test (overlay wins, missing falls back, empty overlay); 3/3 C++ + 10/10 tools + GUI self-test. Manual Xvfb: mod with replaced France crest (horse icon) and wood title background showed both; `docs/screenshots/asset-overlay.png`.
- Limits: one mod; no load order/dependencies/scripts/save metadata; only base asset filename conventions (no model overlay; models remain procedural in-engine). Save v8; WIP save policy.
- Released **v1.18.0** (commit d18010b): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.18.0 — source/Linux/Windows archives + SHA256SUMS; CI green on branch/main/tag; installed copy auto-updated to v1.18.0 and verified `--mod /tmp/asset-mod` reports "asset overlay active"; Windows zip staged; Discussion updated. Share audit: same three pre-existing public upstream e-mail findings.
- Next: mod load order/dependencies, scripts/save metadata; then feature depth (diplomacy, agents, fleets, events, AI).

## 2026-12-27 — user note + Phase 2D company/roster data (v1.17.0, branch `night/phase-2d-roster-data`)

- **User note:** the game is very WIP; previous saves need not always keep loading. Recorded in AGENTS and ENGINE_PLAN: save compatibility is best-effort, not a release gate; bump the save version when a cleaner format helps. v1.17.0 still uses save v8 (no format change needed).
- Added `CompanyDef` to the scenario (`companies` array, fixed 4: pikes/swords/crossbows/cavalry): name, short_name, unit_name, recruit_cost, default_share, speed, melee_dps, ranged_dps, range, reload, morale, charge and a 4-value matchup row. Base data matches previous hard-coded stats; `default_company_defs()` is the built-in fallback; absent companies falls back to base.
- `World.company_defs`; `recruit_cost(world,type)`, `company_name(world,type)`, `default_composition(strength, defs)`; campaign recruitment/starting/Muster/settlement use them. `BattleSetup`/`Battle` carry company defs; battle stats/matchups/unit names/type labels use them; main sets `setup.company_defs = world.company_defs`, uses data recruit labels/company names and passes battle to `battle_unit_type_name`.
- Loader validation: exactly 4 companies in fixed order, labels, cost 0-1000, share 0-1 with positive sum, stats ranges, 4 matchup values 0-10. `iwmod validate-scenario` and `tools/scenario.schema.json` updated; sample mod data refreshed.
- Tests: 3/3 C++ (base company equality; Landsknechts roster edit: cost 20, composition {3,2,1,2}, battle name/morale/matchup, save/load; invalid company id) + 10/10 tools + GUI self-test. Manual Xvfb: army panel "Landsknechts 3" and recruit button "LAND 20" (`docs/screenshots/roster-data.png`). CI/packaging updated.
- Limits: fixed 4 company types/order; map geometry still code.
- Released **v1.17.0** (commit 51f3dcb): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.17.0 — source/Linux/Windows archives + SHA256SUMS; CI green on branch/main/tag; installed copy auto-updated to v1.17.0 (verified `companies` in installed data); Windows zip staged on Desktop; Discussion updated (including the WIP best-effort save note). Share audit: same three pre-existing public upstream e-mail findings.
- Next: Phase 3B mod overlays/load order/asset loading, then feature depth (diplomacy, agents, fleets, events, AI).

## 2026-12-27 — Phase 2C initial-character data (v1.16.0, branch `night/phase-2c-character-data`)

- Added `CharacterDef` to `ScenarioDef` (`std::vector<CharacterDef>`): optional `characters` array with name, faction id, birth year, command 0-5, can-command, female, father/mother/spouse indexes and children. Base data generated from the existing family templates (45 records); `default_scenario()` builds the same fallback from `family_members()`.
- `seed_characters(world, scenario)` seeds from `scenario.characters`; absent `characters` falls back to the built-in templates. General assignment/family overlay/lifecycle/save-load use the seeded records; a renamed/re-aged first character appears in the family tree and commands the army.
- Loader validation: faction ids, birth year 1–3000, command 0–5, booleans, parent/spouse/children index ranges. `iwmod validate-scenario` and `tools/scenario.schema.json` updated (characters optional; warning when absent). `new-mod` copies the updated base.
- Tests: 3/3 C++ (base character equality, modified seeding/general/save-load, invalid faction) + 10/10 tools + GUI self-test. Manual Xvfb: family-tree overlay shows "Charles the Modded" (`docs/screenshots/character-data.png`).
- Limits: company rosters/battle stats still code; family templates remain fallback. Save v8 unchanged.
- Released **v1.16.0** (commit 16a08a4): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.16.0 — source/Linux/Windows archives + SHA256SUMS; CI green on branch/main/tag; installed copy auto-updated to v1.16.0 (verified `characters` in installed data); Windows zip staged on Desktop; Discussion updated. Share audit: same three pre-existing public upstream e-mail findings.
- Next: company/roster and battle-stat data, then Phase 3B (multiple mods/load order/dependencies, asset overlays, scripts).

## 2026-12-27 — Phase 3A data-only mod loader (v1.15.0, branch `night/phase-3a-mod-loader`)

- Added `ModManifest`, `engine_version()`, `version_satisfies(range, version)` and `load_mod_manifest()` to `src/content.*`: reads `mod.json`, validates schema/required fields/id/title/version/license/engine range, rejects non-empty dependencies/load_after/load_before, requires `data/scenario.json`, records data/asset paths.
- `src/main.cpp`: new `--mod <mod-dir>`; cannot combine with `--scenario`; loads manifest+scenario before opening the window, so invalid mods exit 1 with a `MOD:` error. Logs that assets/scripts are not loaded. All existing start-screen/campaign/save-load paths use the loaded scenario.
- Tools: `new-mod`/README messages updated (run with `--mod`), `validate-mod` warns about unsupported dependencies, sample mod now includes `data/scenario.json`, docs/schema updated.
- Tests: 3/3 C++ (engine version range grammar, sample mod manifest + scenario loading, missing/ nonexistent mod rejection) + 10/10 tools + GUI self-test. Manual Xvfb: `--mod /tmp/phase3-mod` loaded Mod Loader France/year 1521 (`docs/screenshots/mod-loader.png`); `--mod` with engine range `<1.0.0` exited 1 with `MOD: mod.json: engine_version ...`; no asset overlay tested because not implemented.
- Limits: one data-only mod; no dependencies/load order/asset overlay/scripts. Save v8 unchanged.
- Released **v1.15.0** (commit f14836f): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.15.0 — source/Linux/Windows archives + SHA256SUMS; CI green on branch/main/tag; installed copy auto-updated and tested with `--mod tools/iw_examples/sample-mod`; Windows zip staged on Desktop; Discussion updated. Share audit: same three pre-existing public upstream e-mail findings.
- Next: rosters/characters data, then Phase 3B (multiple mods/load order/dependencies, asset overlays, scripts, save metadata).

## 2026-12-27 — Phase 2B building catalogue data (v1.14.0, branch `night/phase-2b-building-data`)

- Extended `ScenarioDef` with `BuildingDef building_types[3]`: name, three-level costs/turns, `income_per_level`, `defence_per_level`, `recruitment_discount_per_level`; ids/order fixed as market, walls, barracks. Base data added to `assets/data/italy_1508.json`; `default_scenario()` matches it.
- `World.building_defs` carries the definitions; rule/UI/AI functions now take the world: `building_name(world,type)`, `building_cost(world,type,level)`, `building_turns(world,type,level)`, `walls_bonus(world,province)`; province income uses Market income/level, wall defence uses Walls defence/level, Barracks discount uses its per-level discount. Build overlay names/effects/costs/turns are data-driven; labels are no longer hard-coded MARKET/WALLS/BARRACKS.
- Loader validation: exactly 3 building types with ids in order, names, 3 costs 0–100000, 3 turns 1–100, effects 0–100. `iwmod validate-scenario`, `tools/scenario.schema.json`, tests updated.
- Tests: base building-data equivalence; a Bazaar/Ramparts/Drill Hall scenario (costs 10/20/30, 1-turn, +5 income, +4 defence, 2-gold discount) checking names, costs/turns, walls defence, income, recruitment discount, start/advance construction and save/load; invalid building id rejection. 3/3 C++ and 10/10 tool tests pass; GUI self-test. Manual Xvfb: build overlay displayed Bazaar/Ramparts/Drill Hall with the modified costs/turns/effects (`docs/screenshots/building-data.png`).
- Save v8 unchanged; building defs come from the scenario on load. Limits: fixed 3 lines and max level 3; rosters/characters still code; no full loader.
- Released **v1.14.0** (commit 8602285): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.14.0 — source/Linux/Windows archives + SHA256SUMS; CI green on branch/main/tag; installed copy auto-updated to v1.14.0 (verified `building_types` in installed data); Windows zip staged on Desktop; Discussion updated. Share audit: same three pre-existing public upstream e-mail findings.
- Next: company/roster and character content, then the mod loader/asset overlay (Phase 3).

## 2026-12-27 — Phase 2A province data (v1.13.0, branch `night/phase-2-province-data`)

- Extended `ScenarioDef` with 12 `ProvinceDef` records: id, name, settlement, owner power id, resolved owner index, income, garrison, seed x/y and starting Market/Walls/Barracks.
- `assets/data/italy_1508.json` now carries the base province table; `default_scenario()` matches it. `make_world` builds provinces from data instead of the old `kProvinceNames`/`kSettlementNames`/`kProvinceIncome`/`kProvinceGarrison` tables. Map cell geometry/adjacency remain generated/fixed.
- Loader validation: exactly 12 provinces, unique ids, owner ids, income/garrison ranges, 0–159 seeds, building levels 0–3, `starting_provinces` counts and capital ownership. `iwmod validate-scenario`, `tools/scenario.schema.json` and tests updated.
- Tests: base-equivalence (including seeds vs `kItalySeeds`), modified province name/settlement/income/garrison/starting buildings surviving save/load, invalid owner rejection; 3/3 C++ and 10/10 tool tests pass. Save v8 unchanged.
- Manual Xvfb check: a `--scenario` with Modded France/year 1520 plus Lombardy (Modded)/Milan (Modded), base income 30, garrison 11 and starting Market 2/Walls 1/Barracks 3 shows correctly on the campaign panel (province name/settlement, income, garrison, buildings) and map label. Screenshot `docs/screenshots/province-data.png`. The panel's INCOME line still shows base income (existing UI behaviour), while the rules use base + Market.
- Released **v1.13.0** (commit/8c47809): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.13.0 — source/Linux/Windows archives + SHA256SUMS; CI green on branch/main/tag; installed copy auto-updated to v1.13.0; Windows zip staged on Desktop; Discussion updated. Share audit: the same three pre-existing public upstream e-mail findings only.
- Phase 2B (building catalogues, rosters, characters) is next; fixed 4 powers/12 provinces and map geometry remain documented limits.

## 2026-12-27 — morning: merge More works + release v1.12.0

- New commit on `origin/main` from the author's other session: `0667eac Add curated More works` (title-screen W overlay, README section; CI green).
- Merged `main` into `night/phase-1-scenario-data`; resolved the single `src/main.cpp` conflict: kept the scenario-aware start screen and the More works overlay; added the overlay to the render call; hid the start-screen pointing-hand cursor while the overlay is open. Merge commit `64a80e8`.
- Rebuilt and verified: 3/3 C++ tests, 10/10 tool tests, GUI self-test, scenario validation; manual 1600×900 title and W overlay. (No browser link was opened manually.)
- Released as **v1.12.0** (tag/commit `358d71d`): https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.12.0 — source/Linux/Windows archives + SHA256SUMS; installed Linux copy auto-updated from v1.11.0 to v1.12.0 (installed tree now has `assets/data/italy_1508.json`, More works screenshot and scenario schema); Windows zip staged on Desktop. CI (build/windows-cross/tools) green on main, the branch and the tag. Share audit found only the pre-existing font licence e-mails and the upstream nlohmann header author e-mail (all public upstream text; no secrets). Discussion welcome thread updated.
- Merge verification: 3/3 C++ tests, 10/10 tool tests, GUI self-test, scenario validator; manual title at 1600×900 and 1920×1080, W overlay at 1600×900, modded scenario (`--scenario`, Modded France/year 1520) at 1600×900. The merge resolution hid the hidden-card pointing-hand cursor while the overlay is open and kept the scenario-aware start screen.

## 2026-12-26/27 — Phase 1 scenario/powers data (v1.12.0)

- Created branch `night/phase-1-scenario-data` from `main` after v1.11.0.
- Added vendored nlohmann/json v3.11.3 (MIT) under `third_party/nlohmann/`; notice added to THIRD_PARTY_NOTICES.
- Added `src/content.hpp/.cpp`: `ScenarioDef`, `PowerDef`, built-in `default_scenario()`, strict `load_scenario_file()` with field-named errors; exactly 4 powers for this phase.
- Added `assets/data/italy_1508.json` with the base powers (names, armies, seats, colours, capitals, starting strengths/provinces, taglines) plus title/year/season/treasury.
- `make_world(player, scenario)` and `make_world(player)` fallback; `deserialize_world`/`load_world_file` accept an optional scenario; start screen, title year, power cards, campaign factions/armies, restart and F9 load use the scenario. `--scenario <path>` added.
- Tools: `iwmod validate-scenario`, `tools/scenario.schema.json`, GUI button; `new-mod` copies the base scenario into `data/scenario.json`.
- Verified: 3/3 C++ tests (new scenario equality/modded-save-invalid tests), 10/10 tool tests, GUI self-test. Manual Xvfb: default title unchanged; `--scenario /tmp/modded_scenario.json` showed "Modded France", year 1520, purple stripe and custom tagline on the start screen. Base data loads and serialises identically to the original fallback.
- Not done yet: province/map, building, unit and character data; full loader/overlay; scenario id in saves. Next: Phase 2.
- Merge/release process: branch commit → push branch → merge to main after tests → tag/release v1.12.0.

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

**Released:** v1.11.0 (commit 79e116f, tag v1.11.0) — [release v1.11.0](https://github.com/unlimited-fun-ship-it/the-italian-wars/releases/tag/v1.11.0). Installed Linux copy auto-updated from v1.10.0 to v1.11.0; Windows zip staged on Desktop as `italian-wars-1.11.0-windows-x86_64.zip`. Source, Linux and Windows archives now include `tools/` and `docs/plans/`. GitHub Actions: build + windows-cross + new tools job all green on `main` and `v1.11.0`.

**Verification run (v1.11.0):** game build OK; `ctest` 3/3; `python3 -m unittest discover -s tools/tests -v` 9/9; `tools/iwmod.py doctor --json` exit 0; `validate-mod tools/iw_examples/sample-mod` valid (experimental warning); `iwmod.py package` built/tested and wrote all three archives + SHA256SUMS; `tools/iwmod_gui.py --self-test` OK under Xvfb; save inspector read a real v7 save (12 provinces, 4 armies, 45 characters). `share_audit` on the tracked tree: only the two pre-existing third-party font licence email findings.

**Storage after the shift:** root disk ~73% used with >105 GB free; `/tmp` ~5.4 GB of 16 GB (32%). Old 1.10.0 dist archives were removed (dist now holds only v1.11.0); owned audit temp removed. Large non-project `/tmp` entries remain untouched (harness workspaces, Wine prefix, research clones).

**Not started (gated):** any Total War/REX/Rome Remastered format converter; no reverse engineering and no third-party assets. The engine content loader is also not implemented yet; source forks remain the working route. Next engine step: Phase 1 data-driven scenario/powers on a branch.

**User questions recorded:** D1 (revisit no-reverse-engineering/no-Total-War-assets for user-owned legacy mods?) and D2 (engine/mod licence). See [README.md](README.md#open-decisions).
