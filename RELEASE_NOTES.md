# The Italian Wars — Release 1 (v1.22.0)

**A small, complete, original 3D historical grand-strategy game for Linux, set in Italy in spring 1508.**

This is a free/gratis, source-available Release 1. v1.22.0 adds original character portraits, unit cards and building cards, plus the read-only Army Roster overlay. v1.21.0 added the faction selection locator and campaign faction map mode. v1.20.0 added engine Phase 3C: embedded Squirrel mod scripting (API 1). v1.19.0 added engine Phase 3B: mod load order and dependencies. v1.18.0 added engine Phase 3B: mod asset overlays. v1.17.0 added engine Phase 2D: company/roster data. v1.16.0 added engine Phase 2C: initial-character data. v1.15.0 added engine Phase 3A: a data-only mod loader. v1.14.0 added engine Phase 2B: building names/costs/turns/effects move into data. v1.13.0 added engine Phase 2A: provinces move into data. v1.12.0 added Phase 1 scenario/powers data and the curated More works title overlay. v1.11.0 added the modding foundation: long-range engine/modding plans, a CLI and GUI modder/auto-build toolkit, save inspector and storage/doctor checks. v1.10.0 added deeper sieges: persistent investment, starvation, surrender and siege state saved in v8. v1.9.0 added AI development: construction, reinforcement and second armies. v1.8.0 added the siege first slice: bombard walled provinces before storming them. v1.7.0 added construction and economy. v1.6.0 added the full character system: permanent records, aging, death, succession, marriage and births. v1.5.0 added recruitment and unit rosters. v1.4.0 added the first family-tree slice. v1.3.0 added character traits and ancillaries. v1.2.0 added generals and command, checked the layouts at 1920x1080 and recorded the optional globe/spheroid campaign map far down the roadmap. v1.1.0 fixed the captured-province colour and A/D camera direction, added a main-menu painting and rethemed the interface around a 1508 Renaissance dispatch. Earlier v1.0.2 added the in-game auto-updater; v1.0.1 added the Windows x86_64 build and cleaned up the terminology: "host" was only ever an archaic word for a field army. Generals are commanders attached to armies, not separate map pieces. Starting armies are named The Royal Army, The Venetian Army, The Papal Guard and The Spanish Army. It is licensed under **CC BY-NC-SA 4.0 plus a source-availability requirement**. It is not affiliated with, endorsed by, or derived from Creative Assembly, SEGA, or any Total War game, and it contains no Total War code, data, or assets. No reverse engineering was done for this project.

## What is in Release 1

### v1.22.0: portraits, unit cards and building cards

- **Original generated art:** 56 character portraits (32 male, 24 female; 128×160) under `assets/ui/portraits/`, plus 4 unit cards (`unit_pikes`, `unit_swords`, `unit_crossbows`, `unit_cavalry`) and 3 building cards (`building_market`, `building_walls`, `building_barracks`), all 160×112, under `assets/ui/cards/`. All are generated from scratch and deterministically by `tools/build_cards.py` (Pillow); no external, stock, AI-generated or Total War/REX images are used. The contact sheet is `docs/screenshots/cards-contact-sheet.png`.
- **Portraits in the UI:** the family tree shows a framed portrait at the left of every node (dead characters dimmed; a gold frame still marks an army commander); the pre-battle/siege confirmation dialog shows the attacker's and defender's general portraits beside the general line (a garrison-only defender has none); the Army Roster shows the commanding general's portrait. A portrait is chosen deterministically from the character's sex and an FNV-1a hash of the name — no save field, no save-format change, and a mod's character gets a portrait too. A missing portrait file falls back to a simple medallion with the character's initial.
- **Building cards:** the **Workshops of Italy** (BUILD) overlay now places an illustrated card beside each Market, Walls and Barracks row. The existing names, levels, effects, next-level costs and buttons are unchanged; the image is decorative, and a missing file falls back to the old coloured card.
- **Unit cards and Army Roster:** the battle selected-company panel now uses a framed illustrated unit card (the old company icon remains the fallback). **R** or the new **ARMY ROSTER** button opens a read-only overlay; the button is shown only when the selected province holds one of your armies. The overlay shows the commanding general's portrait, name, command, traits and ancillaries on the left, and four cards for Pikes, Swords, Crossbows and Cavalry — company count, men, melee/range, morale and charge — on the right; empty company types are dimmed. **R** or **Esc** closes it.
- **Controls/UX:** the action stack is now **ARMY ROSTER, FACTION MAP, BUILD, FAMILY TREE, END TURN**, and the control hint includes R for the roster.
- **No rule or data changes:** these are presentation cards for the existing 3 building lines and 4 company types. No rules, save format (still v8) or data-model changes; the WIP best-effort save policy is unchanged. Expanding building/unit counts, roster reorganisation and per-character portrait ids remain future work.
- **Known typography limit:** body fonts now use a 36px atlas with mipmaps and trilinear filtering, which reduces the old small-text breakup, but some EB Garamond labels at 11–14px (e.g. family-node third lines and the roster's TRAITS/ANCILLARIES labels) remain thin/ragged. Headings, names, unit labels and buttons are crisp. A dedicated small-text atlas or a UI type pass remains future work.
- **Docs/visuals:** feature documentation in [docs/CARDS_AND_PORTRAITS.md](docs/CARDS_AND_PORTRAITS.md); asset provenance and where the art appears in [docs/ART.md](docs/ART.md); contact sheet at `docs/screenshots/cards-contact-sheet.png`.
- **Verification:** 3/3 C++ tests, 10/10 tool tests, GUI self-test OK. Manual Xvfb checks at 1600×900 and 1024×640: family trees for all four powers with portraits and long names fitting; building cards; Army Roster for France and Spain (names, men totals, four cards, traits); pre-battle general portraits; battle selected-company unit card. No runtime errors in the game log. Review fixes: battle-card/name overlap, fitted names, roster men count, pre-battle line fit, fallback dim; body fonts now load a 36px atlas with mipmaps and trilinear filtering to reduce small-text breakup. CI/release status: see the v1.22.0 release page.

### v1.21.0: faction maps — selection locator and campaign map mode

- **Faction selection locator:** the start screen is now a two-column layout — the four power cards in a 2×2 grid on the left and a **Where the powers stand** map on the right. The selected power's starting provinces are highlighted and its starting settlements labelled; goal settlements (the rival capitals required by the current victory rule) are marked with gold rings; other powers are dimmed; the panel lists Seat, Start and Goal settlements and a legend. Works at 1600×900, 1920×1080 and the 1024×640 compact layout.
- **Campaign faction map:** **V** or the new **FACTION MAP** button above BUILD opens a read-only 2D map of Italy coloured by current owner, with all settlements labelled, the player's capital marked, and a legend showing each power's province count and treasury plus the player power's Seat/Start/Goal. Close with V or Esc. Province ownership is read when it opens.
- **Shared map renderer:** the 2D map is built from the same 160×160 Italy province/elevation grid as the 3D terrain, with faction colours, elevation shading, province borders and sea; the start map is cached per selection and the campaign map rebuilds when opened. No new assets or libraries are needed.
- **Controls/UX fixes:** added the FACTION MAP button to the action stack; the family, build and faction-map overlays now ignore their opening key on the first frame, so C/B/V no longer open-and-immediately-close.
- **Tests:** 3/3 C++ tests, 10/10 tool tests, GUI self-test. Manual Xvfb checks at 1600×900 and 1024×640 for the start screen, a selected-power switch (Venice), and the campaign map overlay via the button; screenshots `docs/screenshots/faction-select.png` and `docs/screenshots/faction-map.png`.
- **Limits:** map is Italy only (the locator shows the whole playable map; it expands when the campaign map expands); campaign mode is read-only; goals use the current "hold all rival capitals" rule; no fog of war/rivers on the map yet. Save format unchanged (v8); WIP save policy.
- **Docs:** [docs/FACTION_MAPS.md](docs/FACTION_MAPS.md).

### v1.20.0: engine Phase 3C — Squirrel mod scripting (API 1)

- **Squirrel 3.2 embedded:** MIT-licensed core vendored under `third_party/squirrel`; only the language core is built. The `sqstdlib` file/IO/system/time libraries are not compiled or registered; the VM exposes only the small engine API below. Local documented patch adds an instruction budget and abort path (`sq_abortvm`, `sq_setexecutionbudget`) so runaway scripts cannot hang the game.
- **Mod scripts:** mods list script files/folders in `mod.json` `"scripts": ["scripts"]` and may set `"script_api": 1` (optional, defaults to 1; other values rejected). `.nut` files from mods in resolved load order compile into one VM; later definitions override earlier ones. Scripts are loaded before the window; compile errors exit with `SCRIPT:`.
- **Hooks (API 1):** `on_scenario_start()` after a new campaign/restart; `on_turn_end()` after the End Turn sequence. Missing hooks are ignored; runtime errors abort the hook and log `SCRIPT:`.
- **Queries (read-only):** API version, turn/year/season(+name), player faction, result, counts, faction name/treasury/income/province count/army count, province name/settlement/owner/garrison.
- **Actions:** `send_message(text)` appends a message shown in the end-turn toast; `add_treasury(faction, amount)` adds gold clamped to 0..1,000,000,000. No file, network, process, clock, RNG or save functions are exposed. `print` writes to stderr.
- **Budget/sandbox:** 200,000 VM steps per script load/hook; a tight `while(true)` is aborted through the VM error path. Script state/closures are **not saved**; hooks do not run on load in this slice. No per-frame or battle-tick scripting.
- **Tooling:** `iwmod script-check --mod <dir>` (repeatable) compiles scripts using the built `--check-scripts` mode; `--check-scripts` exits without opening a window. `validate-mod` checks `script_api` and warns about script loading; `new-mod` copies a sample `scripts/events.nut`; sample mod has an API 1 event script. `mod.schema.json` updated.
- **Tests:** 3/3 C++ tests (API 1 queries/actions/hooks, sandbox check that `file` is not in the root table, missing hook no-op, step-budget infinite-loop abort, runtime/compile errors) + 10 tool tests + GUI self-test. Manual Xvfb with the sample mod: End Turn showed `Sample mod: the first full turn has ended. (+7 more)` (`docs/screenshots/script-event.png`). CI/packaging includes Squirrel and scripts.
- **Limits:** first slice has only two hooks and two actions; no persistent script state/event flags, no scriptable AI/diplomacy/custom rules yet, no native plugins (out of scope), and API 1 is WIP. Save format v8 unchanged; WIP best-effort save policy.
- **Documentation:** [docs/SCRIPTING.md](docs/SCRIPTING.md) covers API 1, hooks, examples, sandbox, limits and tooling.

### v1.19.0: engine Phase 3B — mod load order, dependencies and last-scenario-wins

- **Several mods:** repeat `--mod <mod-dir>`. Every mod has a complete `data/scenario.json`; after dependency/order resolution, **the last-loaded mod's scenario wins** (full-scenario mods, no partial scenario merging). The final chain and last mod are logged.
- **Dependencies:** `dependencies` in `mod.json` (ids or objects with `id`) must load first. Missing dependencies are auto-discovered from a sibling folder (`<parent>/<dependency-id>`) or `mods/<dependency-id>`; otherwise the game exits with a clear `MOD:` error. Duplicate mod ids and dependency cycles are rejected.
- **Load order hints:** `load_after` / `load_before` order mods present in the chain (missing hints are ignored). Dependencies and hints are combined in a deterministic topological order; selected mods come before auto-discovered dependencies only when no edge says otherwise.
- **Asset layering:** asset overlays from all mods are applied in load order; later-loaded mods win per file, with base fallback. Full test: sibling dependency `lib` supplied the crest, the selected `total` mod supplied the scenario (year 1530, "Total France"), and both assets showed (`docs/screenshots/mod-load-order.png`); log: `MOD: loaded 2 mod(s) [lib -> total]; scenario from 'total'; asset overlays: 2`.
- **Limits:** scripts and save metadata are not loaded; dependency mods still need a complete scenario; `load_after`/`load_before` naming an unselected mod has no effect.
- **Tests:** 3/3 C++ tests (dependency auto-discovery, selected order, topological reorder, load_before, missing dependency, cycle; layered asset precedence and fallback) + 10 tool tests + GUI self-test. `iwmod new-mod`/`validate-mod` docs and the manifest schema updated. Save v8 unchanged; WIP best-effort save policy.
- **Validation/tools:** `validate-mod` still validates manifests but now warns that dependencies must be passed or discoverable; no script loading yet.

### v1.18.0: engine Phase 3B — mod asset overlay

- **Per-file asset overlay:** when running `--mod <mod-dir>`, files in the mod's `assets/` folder override the base assets one file at a time: fonts (`assets/fonts/...`), UI textures (`assets/ui/...` — crests, company icons, wood/parchment, title background, corners, game icon) and audio (`assets/audio/...`). Any file the mod does not provide falls back to the base copy. The manifest's first existing `assets` path (or `assets/`) is used; missing overlay files are harmless.
- **No asset copying required:** the resolver checks the mod path first and then the base path; `--mod` also loads `mod.json` + `data/scenario.json` as before. The log line now reports whether the asset overlay is active.
- **Validation/tools/docs:** manifest `assets` paths are still validated by `iwmod validate-mod`; `new-mod`/template READMEs and schema docs updated; sample mod can carry assets. `resolve_asset_file` is unit-tested.
- **Limits (Phase 3B partial):** one mod; dependencies/load order and scripts are still not loaded; only the base asset filename conventions are overlaid (models are still procedural in-engine). Save format v8 unchanged; best-effort compatibility per the WIP save policy.
- **Tests:** 3/3 C++ tests (asset resolver: mod file wins, missing file falls back to base, no overlay) + 10 tool tests + GUI self-test. Manual Xvfb: mod with a replacement France crest and wood title background showed the horse crest and wood backdrop (`docs/screenshots/asset-overlay.png`); CI/packaging updated.

### v1.17.0: engine Phase 2D — company/roster data

- **Companies are data:** the scenario's `companies` array gives the four company types their names, short labels, battlefield names, recruit costs, default roster shares, battle stats (speed, melee/ranged damage, range, reload, morale, charge) and per-attacker matchup multipliers. Base values reproduce the old hard-coded stats.
- **Rules and UI wired:** recruitment costs, starting armies, Muster reinforcements, battle roster composition, auto-resolve/roster settlement, fought-battle stats and matchups use the data. The army panel, recruit row, battle unit panel and battle setup read data names/costs; the test roster shows "Landsknechts" and "LAND 20" with cost 20.
- **Validation/tools:** `src/content.cpp` validates exactly four companies in fixed order (pikes/swords/crossbows/cavalry), id/name labels, recruit cost, share, stats ranges, 4-value matchup rows and positive share sum. `iwmod validate-scenario` and `tools/scenario.schema.json` updated; sample mod data refreshed from the base scenario. Absent `companies` falls back to built-in base definitions.
- **Limits:** the four company types and their order are fixed; adding a fifth company type or changing battle mechanics beyond stats/matchups is not supported yet. Map geometry, powers/provinces/buildings/characters limits as before. Save format v8 unchanged.
- **Tests:** 3/3 C++ tests (base company equality, Landsknechts roster editing: name/cost/composition/battle stats/matchups and save/load, invalid company id) + 10 tool tests + GUI self-test. Manual Xvfb campaign check: army panel and recruit row show data names/costs (`docs/screenshots/roster-data.png`). CI/packaging updated.
- **Save policy note:** the project is very WIP; previous saves are **not guaranteed** to keep loading forever. We keep v8 for now and will bump the save version when a cleaner format helps; load errors stay explicit.

### v1.16.0: engine Phase 2C — initial-character data

- **Characters are data:** the scenario's **`characters`** array now seeds the 45 initial characters: name, faction id, birth year, command, can-command, female, father/mother/spouse indexes and children. The built-in family templates remain the fallback if `characters` is absent (pre-2C scenarios keep loading).
- **Rules/UI wired:** general assignment, aging/death/succession, marriage/births, family-tree overlay and save/load use the seeded Character records. A renamed/re-aged character appears in the family tree and commands the starting army. Traits/ancillaries still derive from command at seed time as before.
- **Validation/tools:** `src/content.cpp` validates character faction ids, birth year 1–3000, command 0–5, booleans, and father/mother/spouse/children indexes with field errors. `iwmod validate-scenario` and `tools/scenario.schema.json` updated; base data has 45 characters; `new-mod` copies them.
- **Limits:** company/roster and battle stats remain code-side; the family templates remain the fallback; map geometry unchanged. Save format v8 unchanged (Character save records already store these fields).
- **Tests:** 3/3 C++ tests (base character-data equality, modified-character seeding/general assignment/save-load, invalid faction rejection) + 10 tool tests (character schema checks) + GUI self-test. Manual Xvfb check with a renamed first character in the family tree (`docs/screenshots/character-data.png`). CI/packaging include the updated data.

### v1.15.0: engine Phase 3A — data-only mod loader

- **`--mod <mod-dir>`:** loads a mod folder containing `mod.json` and `data/scenario.json`. The engine validates required manifest fields, schema version, `engine_version` range against the running engine and the presence of the scenario; it then loads that scenario and runs the start screen/campaign from it. Invalid explicit mods exit with a clear `MOD: ...` error before opening the window; `--mod` and `--scenario` cannot be combined.
- **Tools workflow:** `iwmod new-mod` creates `mods/<id>/` with a manifest, `data/scenario.json` (copy of the base data) and READMEs; `iwmod validate-mod` checks manifest/paths and now warns that dependencies aren't loaded; `iwmod run -- --mod mods/<id>` runs it. `mod.schema.json`, the sample mod and docs updated; sample mod includes a scenario file.
- **Engine/version:** `version_satisfies` implements the semver range grammar (`>=`, `>`, `<=`, `<`, `=`); the manifest range is checked against the engine version (`ITALIAN_WARS_VERSION`).
- **Limits (Phase 3A):** one **data-only** mod; no mod list/load order, no dependencies/overrides across mods, no asset overlay (portraits/icons/UI/audio/models), no scripts. The manifest accepts `assets`/`scripts` for the future, but they are not loaded; dependencies/load_after/load_before are rejected. The base game, powers/provinces/buildings data and save v8 are unchanged.
- **Tests:** 3/3 C++ tests (version range, sample-mod manifest/loading, missing-mod rejection) + 10 tool tests + GUI self-test; manual `--mod` check with a copied sample mod renamed Mod Loader France/year 1521 (`docs/screenshots/mod-loader.png`) and invalid-range rejection (`MOD: mod.json: engine_version '<1.0.0' does not accept this engine`). CI/packaging include the mod loader and sample data.

### v1.14.0: engine Phase 2B — building catalogue data

- **Building lines are data:** the scenario's `building_types` array supplies the names, per-level costs and turns and per-level effects for the three fixed building lines (market, walls, barracks). Base values are unchanged (Market 40/80/140 gold, 2/3/4 turns, +3 income per level; Walls 50/95/160, +2 defence; Barracks 35/75/125, 1-gold recruitment discount per level above the first).
- **Rules and UI use the data:** build costs/turns, `start_build` messages/completion events, AI construction choices, province income, wall defence/battle defender companies and Barracks recruitment discounts read the scenario values. The build overlay shows data-driven names, current/next effects, costs and turns. The province panel and construction status use data-driven names.
- **Validation/tools:** `src/content.cpp` validates exactly three building types in fixed order (market, walls, barracks), names, three-level costs/turns and non-negative effect values with field-named errors. `iwmod validate-scenario` and `tools/scenario.schema.json` updated; `new-mod` copies the updated base scenario.
- **Limits:** the three building lines and max level (3) remain fixed, as do the four powers, twelve provinces and map geometry; adding a fourth building line or raising max level needs the next storage/UI step. Company rosters and character tables remain code-side. No full mod loader/overlay yet.
- **Save/load:** unchanged **v8**. Building names/effects come from the scenario; loading with the same scenario preserves them. Load state (levels, current project) unchanged.
- **Tests:** 3/3 C++ tests (base building-data equivalence; renamed/rebalanced Bazaar/Ramparts/Drill Hall scenario checking names, costs/turns, income, walls defence, recruitment discount, start/advance build and save/load; invalid building id rejection) + 10 tool tests (building schema checks); GUI self-test; manual build-overlay check with the modified scenario (`docs/screenshots/building-data.png`). CI/packaging include the updated data.

### v1.13.0: engine Phase 2A — province data

- **Twelve provinces are now data:** the scenario's `provinces` array holds each province's stable id, region name, settlement, owning power id, base income, starting garrison, settlement map seed and starting Market/Walls/Barracks levels. The campaign builds `Province` records from this data instead of the old hard-coded tables.
- **Ownership is data-driven:** `owner` is a power id (resolved to its index); each power's `starting_provinces` must match how many provinces it owns, and a power's capital must be one of its provinces. Validation catches mismatches with field-named errors.
- **Starting development is data-driven:** a scenario can start with Markets/Walls/Barracks above zero; income, walls and recruitment rules use those levels. Settlements and seeds can be edited (seeds are cell coordinates inside the 160×160 map).
- **Save/load:** unchanged **v8**. Province names/settlements come from the scenario on load; save state stores owner/garrison/buildings as before. Load with the same scenario to keep custom province names.
- **Validation/tools:** `src/content.cpp` validates exactly 12 provinces, unique ids, owner power ids, income/garrison ranges, 0–159 seeds, building levels 0–3, starting-province counts and capital ownership. `tools/iwmod.py validate-scenario` and `tools/scenario.schema.json` updated; `--scenario <path>` and the start screen/power data from Phase 1 continue to work.
- **Limits:** exactly four powers and twelve provinces; map geometry/adjacency are still generated/fixed, and the building catalogue/effects, company rosters and characters are still code-side (Phase 2B). No full mod loader/overlay yet.
- **Tests:** 3/3 C++ tests (including base equivalence, modified province name/income/garrison/starting buildings surviving save/load, invalid owner/id rejection) + 10 tool tests; GUI self-test; scenario validator. CI and packaging cover the new data file. More works overlay remains from v1.12.0.

### v1.12.0: engine Phase 1 — scenario and powers data

- **More works overlay (from the author's commit; carried forward):** the title screen has a **W — more works** overlay with two hardcoded links (`local-game-hub` and the full public portfolio). No network request happens until 1/2 is pressed. It was merged into this release; the merge conflict in `src/main.cpp` (start screen) was resolved alongside Phase 1, and the mouse cursor no longer shows a pointing hand over hidden start cards while the overlay is open.
- **Data-driven scenario/powers:** `assets/data/italy_1508.json` now supplies the four powers' names, army names, seats, colours, capital provinces, starting strengths/province counts, start-screen taglines, calendar year and starting treasury. The start screen, campaign factions/armies, save/load names and the title year read this data.
- **`--scenario <path>`:** the game can launch another Phase 1 scenario file. The base game uses `assets/data/italy_1508.json` automatically. A missing default falls back to the built-in scenario; an explicit invalid file falls back to defaults and logs `SCENARIO: ...` to stderr (validate it with the tool).
- **Base-game equivalence:** the built-in fallback and the JSON asset are checked equal; `make_world` from the loaded scenario serialises identically to the previous base world. A modified scenario can rename/re-colour a power, rename its army, change the year/treasury/starting strength, and survive save/load when loaded with the same scenario.
- **Validation/tools:** `src/content.cpp` validates schema version, required fields, four powers, duplicate ids/capitals, capital range, strengths, colours and taglines with field-named errors. `tools/scenario.schema.json` and `iwmod validate-scenario` (plus a GUI button) let modders check a scenario before running.
- **JSON dependency:** vendored nlohmann/json v3.11.3 single header under MIT (`third_party/nlohmann`, notice in THIRD_PARTY_NOTICES). No JSON fetch at build time.
- **Limits (this phase):** exactly four powers; province names/owners/incomes, map geometry, buildings, companies/units, characters and family seeds are still in code; the start screen's crest/icon assets are still index-based; no full mod loader/overlay or mod metadata in saves yet. Phase 1 is the first slice of the data-driven migration (Phase 2 next).
- **Saves:** unchanged **v8**; scenario changes are not stored in the save, so load with the same scenario to keep custom names. Base saves still load.
- **Tests:** 3/3 game tests (including scenario valid/equality/modded/invalid checks) + tool tests (10) + GUI self-test; manual start-screen check with a modified scenario (Modded France, year 1520, purple stripe, custom tagline) confirmed the data path. CI and release packaging updated (assets include `data/italy_1508.json`; source includes `third_party`).

### v1.11.0: modding foundation — plans, CLI and IW Mod Studio

- **Written plans** (with tables of contents and indexes): [docs/plans/README.md](docs/plans/README.md) is the index; [ENGINE_PLAN.md](docs/plans/ENGINE_PLAN.md) covers target architecture and phases; [MODDING_PLAN.md](docs/plans/MODDING_PLAN.md) covers mod types, manifest draft, load order, assets/provenance and compatibility; [TOOLS_PLAN.md](docs/plans/TOOLS_PLAN.md) covers CLI/GUI/agent tools and the M2TW Auto Build Tool analogue; [FEATURE_BACKLOG.md](docs/plans/FEATURE_BACKLOG.md) is the Total War/REX/M2EX feature inventory; [CONVERSION_PLAN.md](docs/plans/CONVERSION_PLAN.md) records the open-format-first path and the conversion gate; [NIGHT_LOG.md](docs/plans/NIGHT_LOG.md) logs the night shift.
- **`tools/iwmod.py` CLI:** `doctor` (toolchain/disk/build dirs), `status`, `configure`, `build --target linux|windows|both`, `test`, `package` (builds/tests and writes source/Linux/Windows archives + SHA256SUMS), `run`, `inspect-save` (parses v1-v8), `storage` (disk and `/tmp` report, `--clean-safe` for owned temp), `new-mod` (manifest/folder scaffold), `validate-mod` (manifest/schema/path/engine-version validation), `gui`, `capabilities` (JSON for agents). JSON output for machine-readable commands.
- **`tools/iwmod_gui.py` — IW Mod Studio / Auto-Build:** Tkinter GUI wrapping the CLI (doctor/status/storage, build Linux/Windows/both, tests, package, inspect save, new mod, validate example, open plans/save folder, run game), log pane, worker thread, `--self-test`.
- **Mod manifest draft:** `tools/mod.schema.json`, an example at `tools/iw_examples/sample-mod`, and tests at `tools/tests/test_iwmod.py` (9 tests). CI gains a `tools` job.
- **Engine/modding status:** content loading is **not** implemented. `new-mod`/`validate-mod` scaffold/validate a manifest only; no game content is read from mods yet. The current working route for gameplay changes remains a source fork. The engine data-driven migration is Phase 1-3 in the engine plan (next branch work).
- **Conversions:** no Total War/REX/Rome Remastered converter work has started. The conversion plan records that this conflicts with the standing no-reverse-engineering and no-Total-War-assets rules; it is gated on an explicit decision (D1). Open-format import/export is the safe path.
- **Storage:** `iwmod storage` reports disk and `/tmp`; first check showed 73% root disk used (≈99 GB free) and 33% of 16 GB `/tmp` used (≈11 GB free), with large non-project entries (harness workspaces ~2.4 GB, Wine prefix ~1.3 GB, research clones ~483 MB). Old owned audit temp and screenshots were cleaned. Owned cleanup patterns: `/tmp/italian-audit*`, `/tmp/italian-wars-night-*`.
- **Save/format:** unchanged in this release (v8); the plan docs and CLI save inspector cover v1-v8. 3/3 game tests + 9 tool tests + GUI self-test; CI runs the tool tests too.
- **Assessment for the user:** the engine ambition is sensible as a multi-release program and actionable through the documented phases/quality bars; "better than every Total War/REX/M2EX" is a direction, not a one-night deliverable; lifting the no-reverse-engineering/no-Total-War-assets rules for legacy converters needs an explicit decision; the CC BY-NC-SA + source-availability licence may need a software-licence decision if broad mod adoption is the goal. See the plan index's "Current assessment" and "Open decisions" (D1/D2).

### v1.10.0: deeper sieges — persistent investment, starvation and surrender

- **BESIEGE (S):** against a province with Walls > 0, the pre-battle dialog now offers BOMBARD WALLS and BESIEGE in addition to STORM/FIGHT and AUTO-RESOLVE. Besieging spends the attacking army's move, leaves it in place and marks the province panel `Siege: <province>`.
- **Progress each End Turn:** if the target still has Walls, its Walls level drops by 1 (event logged). Once Walls are 0, the garrison drops by 1 per End Turn (starvation). If Walls and garrison reach 0 and no defending army remains, the province surrenders: ownership changes, one guardsman remains, and the besieging army moves in. A defending army prevents surrender even at garrison 0.
- **Ending a siege:** moving the army, assaulting something else, destroying it, the target changing owner, or losing adjacency ends the investment. A relief force can break the siege through the ordinary attack path (AI or player attacks the besieger); AI may attack a besieging army opportunistically.
- **Bombardment still available:** BOMBARD (B) lowers Walls now for one move; a standing siege (S) is the per-turn pressure. Both remain player actions for now.
- **Security/limits:** AI does not start persistent sieges yet; no dedicated relief AI; no supply/attrition on the besieger, no siege equipment, no 3D wall/gate assault. Buildings/income are unchanged by a siege; captured provinces keep their buildings. Multiple friendly armies can invest the same target (each progresses).
- **Saves:** format `ITALIAN_WARS_SAVE 8` adds the army's `siege_target` as a seventh pipe field. v7 and earlier load with no siege. Tests cover v8 round-trips, v7 conversion, and the siege lifecycle.
- **Tests:** begin siege (spend move, set target), walls drop, garrison starves, surrender/move-in, moving away breaks it, save/load state, v7 compatibility, plus all previous campaign/character/recruitment/battle/AI tests.
- **Roadmap:** deeper sieges shipped; next is diplomacy, then agents, fleets, more AI and siege presentation. The optional globe/spheroid map remains far down.

### v1.9.0: stronger AI — development slice

- **AI construction:** each AI power starts at most one province project per turn, keeping a 40-gold reserve. It prefers its capital, then other owned provinces, and picks the lowest-level building line (Market/Walls/Barracks). AI provinces therefore grow markets, walls and barracks over time.
- **AI reinforcement:** an AI army at its capital is reinforced with Muster (35 gold) when affordable, up to the strength cap; this repairs AI armies after battles instead of leaving them at their starting strength.
- **AI second armies:** if the capital is free, the AI already has one living army, it has fewer than two and its treasury is at least Muster cost + 80, it raises a second army proactively. If it has lost its last army it still raises a replacement as before.
- **Cautious AI attacks unchanged:** it still auto-resolves attacks and will not bombard walls; AI powers do not recruit individual companies outside Muster yet.
- **Saves:** no format change; still v7 (construction, characters, rosters). All earlier saves load.
- **Tests:** AI reinforces a capital army and starts a construction project; determinism and existing campaign tests still pass. The AI test holds all armies so no battles interfere.
- **Roadmap:** AI development shipped; next is deeper sieges (persistent investment/relief/attrition/3D assault) and diplomacy, then agents, fleets and more AI.

### v1.8.0: siege first slice — bombardment

- **Siege dialog:** attacking a province with Walls level > 0 opens **SIEGE OF <province>** and offers **BOMBARD WALLS** in addition to STORM/FIGHT and AUTO-RESOLVE. **B** does the same as the button.
- **Bombardment:** spends the attacking army's move for the season, lowers the target province's Walls level by one, and leaves the army where it is (no fight, capture, or move). Repeat each season until walls reach 0; then the dialog returns to BATTLE FOR <province> and the wall defenders are gone. No walls = no bombard option.
- **Walls matter:** each level still adds +2 defence in auto-resolve/pre-battle and one extra company per 2 levels' worth of `default_composition` to the 3D defender. Bombing walls reduces both.
- **Limits:** this is not a persistent siege state. No besieging army flag, encirclement, attrition/starvation, relief force, siege equipment/ammunition, AI bombardment, or 3D wall/gate assault. Bombardment is a repeatable season action; walls stay where they are. The player only. See [docs/SIEGES.md](docs/SIEGES.md).
- **Saves:** format remains **v7**; bombard only changes existing Walls levels, so no new fields. All earlier saves still load.
- **Roadmap:** siege first slice shipped; next is deeper sieges (persistent investment/relief/attrition/3D assault) and diplomacy, then agents, fleets and stronger AI. The optional globe/spheroid map remains far down.
- **Tests:** bombard reduces Walls, spends the move, leaves ownership/army strength unchanged, lowers defence, rejects a second bombardment without a move, and rejects a province without walls; all previous tests still pass.
- **Manual check:** the pre-battle dialog was checked to show SIEGE OF VERONA, the walls line and BOMBARD WALLS for a target with walls.

### v1.7.0: construction and economy

- **Three province building lines, levels 0–3:**
  - **Market** — 40/80/140 gold, 2/3/4 turns; +3 income per level in that province. Base income is static; the faction total recalculates from province income + markets.
  - **Walls** — 50/95/160 gold, 2/3/4 turns; +2 fortification per level. Fortification adds to `defense_strength` and to the 3D defender's company roster (as extra companies), so walls matter in both auto-resolve and fought battles.
  - **Barracks** — 35/75/125 gold, 2/3/4 turns; level 1 enables recruitment in that province with an army present (the capital can always recruit); levels 2/3 discount company costs there by 1/2.
- **One project per province**, paid up front, completing at the end of the listed number of seasons. Captured provinces keep their buildings. The province panel shows `Buildings: M n  W n  B n` and the active project.
- **Build overlay:** press **B** or click **BUILD** above Family Tree to open the workshops for the selected owned province; it shows current levels/effects, next costs/turns and the active project. B/Esc closes. The campaign pauses behind it.
- **Recruitment moves with Barracks:** the recruit row now appears at the capital or any owned province with Barracks and an army present; Muster remains capital-only and costs 35.
- **Saves:** format `ITALIAN_WARS_SAVE 7` stores each province's market/walls/barracks levels and active project. v6 and earlier still load with empty building states. Tests cover v7 round-trips and v6-v1 compatibility.
- **Limits:** only the player builds at present; AI powers do not start projects yet (balance/stronger-AI backlog). No demolish/cancel, repair, building damage on capture or construction queue. One project per province, three levels per line.
- **Roadmap:** construction/economy is shipped; next is sieges (Walls already give fortification/defenders), then diplomacy, agents, fleets and stronger AI. The optional globe/spheroid map remains far down. See [docs/CONSTRUCTION.md](docs/CONSTRUCTION.md).
- **Tests:** building costs/turns, one-project rule, Market income, Walls defence, Barracks recruitment/discounts, save v7 and v6-v1 compatibility, plus all previous character/recruitment/battle tests.

### v1.6.0: permanent characters, aging, succession, marriage and births

- **Permanent Character records:** every general and family member is now a World-level character with id, faction, name, birth year, gender, command, traits, ancillaries, parents, spouse, children, alive/death year. Armies link to a character by `general_id` and keep a snapshot of the general's name/command/traits/ancillaries for the panel and battle code; the character record is authoritative.
- **Live family trees:** the C / FAMILY TREE view is built from the live records. Ages follow the year, dead characters remain greyed with "Died YYYY", commanders have a gold frame and army name, living adult non-commanders are marked available, and new armies draw their commander from available adult characters (or a new Captain). Children can wrap onto a second row.
- **Aging and death:** at the turn of each campaign year every character ages; each has a deterministic lifespan of 62–82 years. Characters at or beyond it die and their death is recorded.
- **Command succession:** when a commanding general dies, an adult son takes command if one is free; otherwise the next available adult of that power; otherwise a new Captain (Command 2). The army keeps its name, strength, roster and province.
- **Marriage and births:** unmarried living adults of the same power may marry within their court (excluding parents/children and siblings); married couples may have children (up to four per couple), who join the permanent cast with names, genders, traits and family links. Male children become potential commanders at 18.
- **Yearly events:** deaths, successions, marriages and births are appended to the turn's events (shown in the campaign season message). All rolls are deterministic.
- **Saves:** format `ITALIAN_WARS_SAVE 6` stores every character and each army's general id (plus the existing army snapshot, roster and company fields). v5 saves seed the initial cast and link generals by name; v4 and earlier load as before and derive rosters/characters. Tests cover v6 round-trips and all prior versions.
- **Honesty note:** initial family names, links and ages are period-flavoured historical drama, not a complete scholarly genealogy; some relatives and ages are invented. Death, marriage and birth are automatic; there is no player-arranged marriage, heir choice, wounding, loyalty or office system yet. Traits/ancillaries are deterministically assigned from Command and do not yet change through events.
- **Roadmap:** the character-record/succession batch is shipped; next is construction and economy, then sieges, diplomacy, agents, fleets and stronger AI. The optional globe/spheroid map remains far down. See [docs/FAMILY_TREES.md](docs/FAMILY_TREES.md) and docs/ROADMAP.md.
- **Tests:** permanent character records and snapshots, parent/spouse links, aging death and succession, marriage and births, family templates, save v6 and v5-v1 compatibility, plus all previous campaign/battle/recruitment tests.

### v1.5.0: recruitment and unit rosters

- **Real army rosters:** each army has Pikes, Swords, Crossbows and Cavalry companies (one company = ten men; their sum is strength, cap 14). Starting rosters: France and Spain Pikes 3 / Swords 2 / Crossbows 2 / Cavalry 2 (strength 9); Venice and Papal States 2 of each (strength 8).
- **Recruit at the capital:** with an army at your capital, the province panel shows PIKE 8, SWORD 9, CROSSBOW 9 and HORSE 12 buttons. Each adds one company and one strength and spends the gold; errors (no army, no gold, full strength) spend nothing. Recruited companies are reflected immediately in the Companies line.
- **Muster:** still 35 gold. With an army at the capital it adds four balanced companies (up to the cap); at a free capital it raises a new strength-4 army with one company of each arm.
- **Battles use the rosters:** a campaign battle deploys the attacking army's actual companies; the defender deploys its army's companies plus the province garrison's companies. A company type with no men does not take the field, so a depleted army can fight with fewer than four companies. Battles with no roster fields (test API) keep the old fixed shares.
- **Losses:** fought battles and auto-resolve scale each roster proportionally so the companies always sum to the new strength; a destroyed army has an empty roster.
- **UI:** the province panel grows to 330 px and shows the Companies line plus the recruit row; Muster/Select Army stay in the row above. Checked at 1600x900 and 1024x640.
- **Saves:** format `ITALIAN_WARS_SAVE 5` adds a fifth pipe field of company counts (`pikes,swords,crossbows,cavalry`) to each army line. v4, v3, v2 and v1 still load; their rosters are derived from strength. Tests cover v5 round-trips and v4/v3/v2/v1 compatibility.
- **Roadmap:** recruitment/unit rosters is shipped; next is the deeper character-record/succession system, then construction/economy, sieges, diplomacy, agents, fleets and stronger AI. The optional globe/spheroid map remains far down. See docs/ROADMAP.md.

### v1.4.0: family trees (first slice)

- **Family Trees view:** press **C** or click **FAMILY TREE** above End Turn. The overlay shows four family groups per power, with spouses and children, ages in the current campaign year, base Command for command-capable characters, and a gold frame plus army name for characters currently commanding an army. Tabs/keys 1-4 switch France, Venice, Papal States and Spain; C/Esc closes. The game pauses behind the overlay.
- **Family-based appointments:** starting generals are unchanged; new armies draw their general from the available family candidates (the original historical pool first, then adult relatives) instead of a separate name list. Missing/unavailable names fall back to a Captain.
- **Ages:** shown as the 1508 age plus elapsed campaign years.
- **Honesty note:** this is a *first slice*. Family links are period-flavoured static data; some spouses, children and ages are dramatised/invented, not a complete historical genealogy. Family data is not yet a dynamic save field; the view matches army commanders by name. Traits/ancillaries remain on army commanders. There is no aging death, marriage, birth, wounding or succession yet. Full character records and succession are the next character step in `docs/ROADMAP.md`.
- **Roadmap:** family trees' first slice is shipped; next up is recruitment and unit rosters, then the deeper character-record/succession system, then construction, sieges, diplomacy, agents, fleets and stronger AI. The optional globe/spheroid map remains far down. See [docs/FAMILY_TREES.md](docs/FAMILY_TREES.md).
- **Tests:** family data consistency (unique names, four roots per power, parent/child links, starting generals present), new commanders resolved from family data, plus the existing v4/v3/v2/v1 save tests and battle/trait tests.

### v1.3.0: traits and ancillaries

- **Traits (two per general):** Bold (+4 starting battle morale), Cautious (+1 effective Command), Drillmaster (+1 effective Command), Sickly (-1 effective Command), Pious (+2 starting battle morale).
- **Ancillaries (one per general):** Warhorse (+3 starting battle morale), Spyglass (+1 effective Command), Chronicler (+1 effective Command), Reliquary (+2 starting battle morale).
- **Effects:** effective Command is base Command + trait/ancillary command bonuses, clamped 0–5. It is used for the +3 morale per point in 3D battles and the +2.5% per point in auto-resolve; trait/ancillary morale bonuses are added on top in a fought battle. Starting and new generals get deterministic traits/ancillaries based on their base Command.
- **UI:** the province panel now shows General, effective Command, Traits and Ancillaries; the pre-battle line and battle top bar use effective Command and general names. The campaign panel grows to fit these lines.
- **Saves:** format `ITALIAN_WARS_SAVE 4` adds pipe-separated traits/ancillaries to each army line; v3, v2 and v1 still load with missing details assigned. Tests cover v4 round-trips and v3/v2/v1 compatibility.
- **Roadmap (historical):** traits/ancillaries were the first character-detail batch; family trees first slice followed in v1.4.0. The optional globe/spheroid map stays far down the list. GitHub Discussions is enabled: https://github.com/unlimited-fun-ship-it/the-italian-wars/discussions.

### v1.2.0: generals and command; 1920x1080 check

- **Generals:** every army has a named commander and Command 1–5. Starting generals: Charles d'Amboise (France), Bartolomeo d'Alviano (Venice), Fabrizio Colonna (Papal States) and Gonzalo Fernandez de Cordoba (Spain). New armies draw the next unused general from their power's historical pool; if the pool is exhausted a Captain (Command 2) takes over. Generals are army commanders, not separate map pieces.
- **Effects:** Command adds +3 starting morale per point to that side's companies in a 3D battle, and +2.5% per point to that side's value in deterministic auto-resolve. A defending garrison without an army has no commander (Command 0).
- **UI:** the province panel grows to show `General: name - Command N`; the pre-battle dialog compares both generals and their command; the 3D battle top bar names the opposing generals.
- **Saves:** format `ITALIAN_WARS_SAVE 3` adds each army's command and general (`army <faction> <strength> <province> <moves> <command> <name>|<general>`). Version 2 (named armies without generals) and version 1 (one nameless army per power) still load; missing generals are assigned from the power's pool. Tests cover v3 round-trips and v2/v1 loading.
- **1920x1080:** title, campaign, pre-battle dialog and battle were captured and checked at 1920x1080. The title layout shifts its title/cards/button group down on taller windows and anchors the footer at the bottom; campaign/battle HUDs stay anchored and readable. 1600x900 and 1024x640 remain checked.
- **Roadmap:** the player's requested optional globe/spheroid campaign map is recorded near the bottom of [docs/ROADMAP.md](docs/ROADMAP.md), below recruitment, construction, sieges, diplomacy, agents and fleets.

### v1.1.0: playtest fixes and period interface

- **Captured provinces now change colour.** The map mesh stored the original political tint in its vertex-colour buffer and never refreshed it; `sync_terrain_ownership` now compares the province owner list every frame and updates the colour buffer when a battle, AI turn, load or new campaign changes ownership. The faction tint was also strengthened so the new colour is clearly visible on hills and fields. Verified by auto-resolving the capture of Verona and seeing it turn French blue.
- **A/D panning corrected.** The camera-right vector had the wrong sign, so A/D moved the view opposite the key; it is now screen-right relative to the camera's forward direction (verified by comparing label positions before/after holding D). This affects both campaign and battle panning.
- **Main-menu background:** the menu now has a 1920x1080 crop of Paolo Uccello's *Niccolò Mauruzi da Tolentino at the Battle of San Romano* (public domain) behind a dark gradient, with the crest and power cards on top.
- **Period interface:** walnut-grain top bars/cards/dialogs, aged-vellum province and company panels, gold corner flourishes and dividers, Cinzel/Cinzel Decorative/EB Garamond fonts, an antique palette and a themed title screen. All prior information and controls remain; legibility was checked at 1600x900 and 1024x640. The painting and fonts are third-party assets and are credited under [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and [docs/ART.md](docs/ART.md).
- **Noted for later:** the player also likes features from RTW/REX and M2TW/M2EX; this update does not add new campaign systems, only fixes and presentation. Agents, sieges, diplomacy, navies and deeper economy/recruitment remain post-release work.

### Terminology

Armies are field forces: one banner, a name, a strength value, a province and a named general with Command 1-5. Generals are commanders attached to armies, not separate map pieces. Old wording called a field army a "host"; that wording has been replaced with "army". Existing v2 saves that contain old names still load; new campaigns use The Royal Army, The Venetian Army, The Papal Guard and The Spanish Army.

### Campaign

- A real historical setting: **Italy, spring 1508**, with four real powers — **France, Venice, the Papal States and Spain** — and twelve real provinces/cities: Piedmont/Turin, Lombardy/Milan, Liguria/Genoa, Venetia/Venice, Verona, Friuli/Aquileia, Romagna/Bologna, Tuscany/Florence, Latium/Rome, Naples, Apulia/Bari, Calabria/Cosenza.
- A **3D campaign map** of the Italian mainland built on a real Natural Earth coastline with stylised Alpine/Apennine relief, 160 x 160 cells, custom lit/fogged terrain and animated water shaders, 3D low-poly settlements, army banners, borders, labels and camera/picking.
- **Choose your power** on a start screen (France, Venice, Papal States or Spain); the other three are AI.
- Turn-based campaign: one move per army per season; march to adjacent friendly provinces; attack adjacent enemy provinces; income; four seasons and a changing year; Muster at the capital; AI phase on End Turn; victory by taking all three enemy capitals; defeat if your own capital falls.
- **Multiple field armies:** each power may have up to four living armies; at most one friendly army per province; Muster reinforces an army at the capital or raises a new strength-4 army at a free capital; new armies get numbered names and the next unused general; no stacking.
- **Save/load:** F5 saves and F9 loads `~/.local/share/italian-wars/campaign.save`. The file format is `ITALIAN_WARS_SAVE 8` (every province's buildings/active project, every character's life/family links/traits/ancillaries, and every army's faction, strength, province, moves, base command, name, general, traits, ancillaries, four-company roster, general id and siege target) and loads v7, v6, v5, v4, v3, v2 and legacy v1 saves. Malformed saves are rejected without replacing the current campaign.
- **Audio:** original synthesized title, campaign and battle music, a battle horn and UI click; M mutes; `--no-audio` starts silently.
- **Art:** original faction crests, company icons, character portraits, unit and building cards, procedural UI textures and low-poly 3D terrain/settlements/soldiers/horse/banners/shaders; a public-domain Uccello painting as the main-menu background; OFL Cinzel/Cinzel Decorative/EB Garamond fonts. No Total War assets or AI-generated images.

### Battles

- Player attacks open a **pre-battle choice**: **FIGHT BATTLE** (F), **AUTO-RESOLVE** (A) or **CANCEL** (Esc). Auto-resolve uses the deterministic campaign formula; Fight Battle launches a real-time 3D battle.
- Real-time 3D battle with **four companies a side**: Pike Block, Sword Company, Crossbow Company and Horse, on a seeded rolling battlefield.
- Original procedural low-poly soldiers, horses, pikes, swords/shields, crossbows, banners, crest billboards, terrain and labels; framed illustrated unit cards in the selected-company panel (unit icons as the fallback).
- Orders, pause-and-command real time, target selection, flank/rear and cavalry-charge bonuses, pike/cavalry/crossbow/sword matchups, missile fire, morale, routs, a 180-second limit and a victory/defeat result screen.
- Campaign handoff: survivors return to the campaign, the winning attacker captures the province and moves in, a losing attacker may be destroyed; province ownership, garrisons and armies update.
- AI attacks are auto-resolved. The player can fight or auto-resolve their own attacks. Auto-resolve is chosen before the battle; there is no in-battle auto-resolve button or retreat.

### Presentation and packaging

- 1600 x 900 reference layout; start screen and campaign UI also checked at 1024 x 640.
- Original 2D crest/icon/portrait/card art and procedural 3D art; original sound/music.
- Public source, CMake build, headless tests (`world_tests`, `battle_tests`), design/art/audio/data-source/clean-room notes, third-party notices.
- Source, Linux x86_64 and Windows x86_64 archives are attached to the GitHub release for this version; the source archive is produced from the tagged tree and the binary archives from the Release builds. Linux desktop shortcut: run `./tools/install_linux_desktop.sh`.

## Automatic updates (v1.0.2)

- On a normal launch the title screen checks the latest public GitHub release in the background (`GET /repos/unlimited-fun-ship-it/the-italian-wars/releases/latest`).
- If the latest tag is newer than the running version, it downloads the matching release asset (`italian-wars-<version>-linux-x86_64.tar.gz` or `italian-wars-<version>-windows-x86_64.zip`) over HTTPS with the system `curl`, unpacks it with `tar` (PowerShell `Expand-Archive` as a Windows fallback), and stages it in `~/.local/share/italian-wars/updates` (Linux) or `%LOCALAPPDATA%\italian-wars\updates` (Windows).
- The title-screen footer shows `Downloading update vX...`, then `Update vX downloaded - press U to restart and install`. Press **U**: a detached helper waits for the game process to exit, copies the staged package over the installed game, and starts the new executable. On Linux the helper is a small `sh` script; on Windows it is a hidden PowerShell helper launched with `CreateProcessA`.
- The game never restarts by itself. Starting a campaign leaves the staged update; the next launch checks/downloads again. The check/download needs system `curl` and `tar` (Windows 10+ ships both; the Windows helper uses PowerShell). `--no-update` disables it for a launch.
- Tests: `updater_tests` covers version ordering, release-JSON tag parsing/rejection and the asset/URL conventions. The Linux update path was tested end-to-end against a real release with a test build reporting an older version; the Windows helper/download path is compiled and smoke-tested only under Wine, not on a native Windows installation.
- Not included: download progress percentage, checksum/signature verification, delta updates, self-update from inside a campaign, or updates for a read-only install directory.

## Windows build

The Windows x86_64 build is cross-compiled with MinGW-w64 (`g++-mingw-w64-x86-64`):

```sh
./tools/build_windows.sh
```

It produces `build-windows/italian-wars.exe` (GUI subsystem, static C++/GCC runtime, icon/version resource) and copies `assets/` beside it. The Windows archive attached to this release contains the exe and assets; unzip it and run `italian-wars.exe`. Saves go to `%APPDATA%\italian-wars\campaign.save`.

The Windows build was smoke-tested under Wine 9 (launched, displayed the campaign and saved a screenshot). It has not been run on a native Windows installation; MSVC is not supported/tested.

## Not in Release 1 (post-release roadmap)

- Agents, sieges, diplomacy and naval movement.
- Artillery, additional company types, campaign-province heightfield blending, battle objectives/deployment, a stronger battle AI, more control over formations/cohesion.
- An AI that proactively raises multiple armies; currently the AI replaces a lost last army but does not raise a second army while it has one.
- Army merging/reorganisation inside a province; currently one army per province.
- Player auto-resolve inside an already-started battle, in-battle retreat and battle saving.
- Settings screen, volume sliders, key rebinding, save slots/autosave.
- Final sculpted 3D models/animation polish; 3D art is original low-poly procedural geometry. The 2D crests/icons are a finished small art pass.
- Multiplayer, campaign editors, mod support.

## How to run

From the repository:

```sh
./run.sh
```

Or:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
./build/italian-wars
```

Requirements: a C++20 compiler, CMake >= 3.20, X11/OpenGL development packages, and network access on the first configure so CMake can fetch raylib 5.5.

The game can be run without the start screen with `--faction N` (0 France, 1 Venice, 2 Papal States, 3 Spain). Other development flags: `--select N`, `--army`, `--no-audio`, `--screenshot path`.

Controls and mechanics are documented in [README.md](README.md); design notes are in [docs/DESIGN.md](docs/DESIGN.md).

## Verification

- **v1.22.0 status:** verified — 3/3 C++ tests, 10/10 tool tests, GUI self-test OK, plus manual 1600×900/1024×640 checks listed above. The results below remain the earlier release record.
- Headless tests: `ctest --test-dir build --output-on-failure` — 3/3 passed (`world_tests`, `battle_tests`, `updater_tests`); tool tests: `python3 -m unittest discover -s tools/tests -v` — 10/10 passed; GUI `xvfb-run -a python3 tools/iwmod_gui.py --self-test` — OK. v1.12.0 adds scenario base-equivalence, modified-scenario save/load and invalid-data tests; manual `--scenario` start-screen check as described above. They cover map/province data, all four powers, victory/defeat conditions, movement, auto-resolve with command, multiple armies (raise, reinforce, no stacking, AI replacement), AI reinforcement/construction, generals/command, permanent Character records and snapshots, aging death/succession, marriage/births, traits/ancillaries and their command/morale effects, building costs/turns, Market income, Walls defence, Barracks recruitment/discounts and the one-project rule, bombardment, persistent sieges (target/move, walls, starvation, surrender/move-in, breaking by moving, save state, v7 compatibility), recruitment costs/limits/roster sync, starting/Muster rosters, battles using company rosters and roster scaling after battle/auto-resolve, seasons/income, save/load v8/v7/v6/v5/v4/v3/v2/legacy v1, malformed saves, battle setup/orders/outcomes/determinism, command and trait morale, the campaign/battle handoff, and the updater version/tag/URL rules.
- Manual Xvfb smoke tests: v1.22.0 family-tree portraits/names (all four powers), building-card overlay, Army Roster (France/Spain; 90 men; four cards), pre-battle general portraits and battle selected-company unit card at 1600×900 and 1024×640; start screen and Venice start; campaign actions; both pre-battle paths; a full 3D battle to victory and return to campaign with Verona captured; End Turn and AI toast; F5 save / F9 load; raising a second army at a free capital; audio-device initialisation with the "Sound off." mute toast. Start screen and campaign UI were also checked at 1024 x 640 with the themed interface. v1.8.0: checked SIEGE OF VERONA, the walls line and BOMBARD WALLS in the pre-battle dialog for a province with Walls level 2; verified the taller modal layout. v1.7.0: opened the build overlay at 1600x900 and 1024x640; started Market I in Milan (treasury 160 -> 120, project shown, Buildings line updated); checked the buildings line and BUILD button in the campaign panel. v1.6.0: opened the live family-tree view at 1600x900 after converting it from the static templates; the age/commander/available markers and four family roots render. v1.5.0: checked the recruit row, gold deduction and updated Companies line live at 1600x900; checked the enlarged 330 px panel at 1024x640; started a 3D battle from a selected roster and confirmed the deployed companies matched it (Pikes 30, Swords 20, Crossbows 20, Horse 20 against garrison Pikes 20, Swords 10, Crossbows 10, Horse 10). v1.3.0: checked the traits/ancillaries lines and effective Command on the campaign panel and pre-battle dialog; captured title, campaign, pre-battle and battle at 1600x900 and 1920x1080; checked the enlarged campaign panel at 1024x640. v1.2.0: captured title, campaign, pre-battle dialog and battle at 1920x1080 (responsive title group/footer, HUDs anchored); verified the general line and command values on the campaign panel and pre-battle dialog. v1.1.0: auto-resolved the capture of Verona and confirmed the province recoloured to French blue; held D and compared map-label positions to confirm screen-right panning; captured the themed title, campaign, pre-battle dialog and battle screens. Audio playback was not audibly evaluated; the audio device initialised under Xvfb. The Windows build was smoke-tested under Wine 9; no native Windows test.
- Not yet automated: the client's rendering/input and audio playback are tested manually; the headless rule tests do not use raylib.

## Known limitations and honesty notes

- Historical accuracy is at the level of mainstream historical war games, not a simulation: Tuscany/Florence is grouped under the Papal sphere for the four-power setup; the mainland is compressed to twelve provinces; islands and several historical powers/events are omitted.
- The battle layer is a first slice: company blocks rather than individual soldiers with full formation/cohesion simulation; a seeded rolling battlefield rather than campaign-province terrain; no artillery or objectives; AI is simple and does not proactively raise second armies.
- The campaign has one stack per province and no merging. The AI is simple. The player can exploit multiple armies against an AI that usually has one.
- Art is mostly original but deliberately low-poly/procedural; the title painting is third-party public-domain art, and the Cinzel/Cinzel Decorative/EB Garamond fonts are under the SIL OFL. Audio is synthesized loops. No sculpted models or recorded voice/music.
- The title painting is a 15th-century depiction of the Battle of San Romano (1438-40), not a scene from 1508; it is atmosphere, not a historical illustration of this campaign.
- The game is Linux-focused and has been developed/tested on Linux Mint. Other platforms are not tested.
- Character names, family links, ages and generated relatives are period-flavoured historical drama, not a complete scholarly genealogy; some relatives and life events are invented. Player-arranged marriage/heir choice, wounds, loyalty, ransom, offices and payment are not in yet.
- Character portraits are stylised, deterministic generated art (sex + name hash), not historical likenesses; there is no per-character portrait field or picker yet. Unit cards and building cards are presentation only for the fixed four company types and three building lines; the Army Roster is read-only (no reorganisation or recruitment inside it), and expanding building/unit counts remains future work.
- Construction is player-only at present; AI powers do not build projects yet. There is no demolish/cancel, repair, building damage on capture or queue; one project per province and three levels per line.
- "The Italian Wars" is a descriptive working title; if it conflicts with an existing product, the title can change without changing the setting or code.

## Licence and credits

The original code, writing, UI, 2D art, procedural 3D art, music and sound effects are licensed under **CC BY-NC-SA 4.0 plus a source-availability requirement** — free/gratis, no sales/fees/paywalls/ad-gating, share-alike, source available. See [LICENSE](LICENSE). Third-party components (raylib, DejaVu fonts, public-domain Natural Earth coastline, build tooling) keep their own licences; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md), [docs/ART.md](docs/ART.md) and [docs/AUDIO.md](docs/AUDIO.md).

Built with human direction and AI assistance (DeepSeek).
