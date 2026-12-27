# The Italian Wars — Design & Release 1 plan

## What this is

**The Italian Wars** is an original 3D grand-strategy game inspired by the classic historical-war-game formula, set in Italy at the start of the Italian Wars (spring 1508). It is not a Total War remaster, mod, reimplementation or asset kit. No Total War engine code, data, maps, UI, models, audio, names or icons are used. No reverse engineering is done for this project, and "The Broken Shore" is not reused.

Release 1 is a small, complete, free/gratis source-available game: a 3D campaign map from day one, turn-based strategy, and 3D real-time battles. The campaign layer and a first 3D battle slice are playable. A player attack opens a choice between fighting the 3D battle and auto-resolving; AI attacks auto-resolve. The campaign can be saved and loaded. The player chooses one of the four powers at a start screen. Powers can raise multiple field armies (up to four living). Original 2D/3D art and music/sound are included. Agents/sieges, battle depth, settings and final 3D model/animation polish are post-Release 1 work (see [RELEASE_NOTES.md](../RELEASE_NOTES.md)).

**Terminology:** an army is a field force (name, strength, banner, province, general and command). Generals are commanders attached to armies, not separate map pieces. Earlier text used "host" for an army; that has been replaced. See [RELEASE_NOTES.md](../RELEASE_NOTES.md) and [ROADMAP.md](ROADMAP.md).

## Design pillars

1. **Real history, game accuracy.** A real period, region, powers, cities and campaign; simplified in the way historical war games usually simplify. We are not writing a simulation or a scholarly model.
2. **Original work.** Original code, art direction, low-poly models, shaders, UI and writing. No Total War assets or reverse engineering; no reuse of the author's earlier "The Broken Shore".
3. **3D campaign from the first release.** Terrain, settlements, armies, borders and camera are real 3D; no 2D fallback map.
4. **Headless rules.** Campaign rules and map data live in a raylib-free core that can be tested deterministically. The client samples it.
5. **Free/gratis, source-available, share-alike.** CC BY-NC-SA 4.0 plus a source-availability requirement. No sales, fees, paywalls or ad-gating. Third-party material is permissive or public domain.

## The setting: Italy, 1508

The Italian Wars were a series of conflicts from 1494 to 1559 over Italy, fought by the Valois kings of France, the Spanish/Habsburgs, the Papal States, Venice and many Italian city-states. This game starts at the beginning of the War of the League of Cambrai (1508) and compresses the peninsula into a four-power contest.

The player commands **France**. The campaign runs from spring 1508. The player wins by taking **Venice**, **Rome** and **Naples**; the campaign is lost if **Milan** falls.

### Powers

| Power | Capital | Colour | On the map | Flavour |
|---|---|---|---|---|
| **France** | Milan | royal blue | Piedmont, Lombardy, Liguria | Valois France; gendarmes, Swiss pikes, artillery |
| **Venice** | Venice | sea green | Venetia, Verona, Friuli | the Serene Republic; stradiots, condottieri, crossbows |
| **Papal States** | Rome | ivory and gold | Romagna, Tuscany, Latium | Pope Julius II; Swiss Guard, condottieri, pikes |
| **Spain** | Naples | crimson | Naples, Apulia, Calabria | Aragon/Habsburg Italy; tercios, light horse, shot |

### Provinces and settlements

| # | Province | Settlement | Owner | Income | Garrison |
|---|---|---|---|---|---|
| 0 | Piedmont | Turin | France | 14 | 5 |
| 1 | Lombardy | Milan | France | 18 | 7 |
| 2 | Liguria | Genoa | France | 13 | 4 |
| 3 | Venetia | Venice | Venice | 17 | 7 |
| 4 | Verona | Verona | Venice | 13 | 5 |
| 5 | Friuli | Aquileia | Venice | 11 | 4 |
| 6 | Romagna | Bologna | Papal States | 13 | 5 |
| 7 | Tuscany | Florence | Papal States | 15 | 5 |
| 8 | Latium | Rome | Papal States | 16 | 7 |
| 9 | Naples | Naples | Spain | 17 | 7 |
| 10 | Apulia | Bari | Spain | 12 | 5 |
| 11 | Calabria | Cosenza | Spain | 10 | 4 |

Capitals: France/Milan (1), Venice/Venice (3), Papal States/Rome (8), Spain/Naples (9).

### Accuracy notes

The game follows the real period at the level usual for historical war games, not that of a detailed historical simulation:

- **Tuscany/Florence** is grouped under the Papal sphere so that the map can be a clean four-power contest. In reality Florence was a separate, frequently contested power.
- The peninsula is compressed to **twelve land provinces**; Sicily, Sardinia, Corsica and many smaller states are left out. There is no naval layer yet.
- Ownership is a 1508-inspired starting position, not an exact order of battle or diplomatic situation.
- Real place names, cities and powers are used; all models, icons, UI, writing and rules are original.
- Relief is a stylised Alpine/Apennine model, not surveyed height data. The coastline is the real Italian mainland from public-domain Natural Earth.

If a future change improves accuracy, it should be a deliberate design decision recorded here, not an accidental claim.

## Current state (v1.23.0 — Release 1)

Implemented:

- **3D campaign map** of the Italian mainland at 160 x 160 cells: heightfield terrain, custom lit/fogged terrain shader, animated water plane, nine stylised river courses, 3D low-poly settlements, 3D army banners, land-border lines, orbit/pan/zoom camera, heightfield ray picking.
- **Start screen:** choose France, Venice, the Papal States or Spain (mouse or keys 1-4, Enter/click BEGIN CAMPAIGN). Each card shows the seat, colour, army size and three provinces. The choice sets the player faction; the other three are AI. The start screen is skipped by `--faction N` and by screenshot mode.
- **12 provinces, 4 factions** with homes, colours, income, garrisons and capitals; any of the four can be the player. Each power starts with one field army and can have up to four living armies; at most one friendly army may occupy a province.
- **Settlement and region labels** with decluttering and leader lines, capital markers and selection highlight.
- **Campaign loop:** one move per army per season; march to an adjacent friendly province; attack an adjacent enemy province. A player attack opens a pre-battle choice (Fight Battle or Auto-Resolve); AI attacks use deterministic auto-resolved combat. Capture, garrison and army losses update the campaign.
- **AI phase:** each AI faction attacks the weakest adjacent enemy province when its army is reasonably matched; destroyed armies can be raised again by Muster at the capital; the client reports AI events.
- **Muster:** at the capital, cost 35 gold. If an army stands at the capital, Muster adds +4 strength (up to 14); if the capital is free and the power has fewer than four living armies, Muster raises a new army at strength 4 with no moves that season. A army that leaves the capital allows a second one to be raised.
- **Economy and calendar:** four seasons (spring, summer, autumn, winter), income on End Turn, year advances after winter.
- **Victory and defeat:** hold all three enemy capitals to win; lose your own capital to lose.
- **UI:** top bar, treasury/income/provinces, province panel, army statistics, Select Army, Muster, End Turn, pre-battle choice panel, toast messages, victory/defeat screen with New Campaign, F5 save / F9 load, M mute.
- **Original 2D art:** four heraldic roundels (France, Venice, Papal States, Spain), four company icons (pikes, swords, crossbows, cavalry), 56 character portraits (32 male, 24 female), 4 unit cards, 3 building cards and a four-colour game icon (PNG + Windows ICO), generated by `tools/build_art.py` and `tools/build_cards.py` and committed as PNGs/ICO. The crests appear on power cards, campaign/battle top bars and 3D army/battle banners as billboards; unit cards appear in the battle selected-company panel and Army Roster, building cards in the workshops, and portraits in the family tree, pre-battle/siege dialog and Army Roster. Missing textures fall back to the procedural letter/circle UI (portraits to a letter medallion, unit cards to the company icon, building cards to a coloured card).
- **Original 3D art:** campaign terrain, water, stylised rivers, settlements, troops, battle terrain (sampled from campaign heights in player-fought battles, with a river band on river provinces), soldiers, banners and crest billboards are original procedural meshes/shaders in `src/main.cpp`; the nine stylised river courses are original simplified drawings in `src/rivers.hpp`. No imported art or models.
- **Audio:** original synthesized title, campaign and battle loops, a battle horn and a UI click. The title screen plays the title theme, the campaign plays the campaign theme, and a 3D battle plays the battle theme and horn. `M` toggles mute with a campaign toast; `--no-audio` disables audio; screenshot mode never initializes audio. Audio initialization is optional and device-dependent; no audio is loaded in headless tests.
- **3D real-time battle (first slice):** a player attack offers a battle screen with a 3D battlefield sampled from campaign terrain on the target province's own land around its settlement seed (a river band crosses the centre for a river province; the seeded rolling field is the fallback), four companies per side plus one extra defender company on a river province (pike block, sword company, crossbow company, horse company), original procedural low-poly soldiers and banners, unit selection, move/attack orders, a Q "all attack" convenience order, pause-and-command real time, flank/rear and charge modifiers, missile fire, morale and routs, a 180-second limit, a result screen, and a return to the campaign with losses and province ownership applied.
- **Campaign/battle handoff:** `apply_battle_result` applies a fought battle's survival ratios to the attacking army, defender, garrison and province; victory captures the province, defeat leaves it with the defender. AI attacks remain auto-resolved.
- **Multiple armies:** every army has its own index, name, strength, province, moves and position. Names for raised armies are numbered ("The Royal Army II", ...). Friendly armies cannot stack; a move into a friendly province occupied by another army is refused. The AI acts with each of its living armies, and can raise a replacement army only when it has lost its last field army. The player can raise a second army at a free capital and select/command it through the province panel.
- **Pre-battle choice:** clicking an adjacent enemy province opens a panel with FIGHT BATTLE, AUTO-RESOLVE and CANCEL (keys F, A, Esc). Auto-Resolve uses `order_army_move`; Fight Battle launches the 3D battle. The army stays selected on cancel.
- **Save/load:** versioned text save `ITALIAN_WARS_SAVE 8` (`serialize_world`/`deserialize_world`, file helpers; v7, v6, v5, v4, v3, v2 and v1 accepted). F5 saves and F9 loads; the default file is `~/.local/share/italian-wars/campaign.save`. It stores player faction, calendar, result/reason, treasuries, province owners/garrisons/buildings/active projects, every Character record and every army's faction/strength/province/moves/base command/name/general/traits/ancillaries/company roster/general id; static map, names, colours, rivers and base incomes are rebuilt. The battle site is derived at battle start and is not saved.
- **Recruitment and unit rosters (v1.5.0):** every army carries Pikes/Swords/Crossbows/Cavalry companies (one company = ten men; sum = strength, cap 14). Recruit individual companies at the capital (8/9/9/12 gold); Muster reinforces with four balanced companies or raises a four-company army. Battles deploy the actual rosters plus the garrison's companies; fought/auto-resolved losses scale rosters proportionally. Save v5 stores the roster; v1-v4 still load. See README for costs and limits.
- **Campaign battle sites (v1.23.0):** player-fought campaign battles now derive their 3D battlefield from the campaign terrain instead of the seeded rolling field. `campaign_battle_site` (`src/world.cpp`/`src/world.hpp`) samples `terrain_height_at` on a 64×64 grid covering ±19 world units around the target province's settlement seed, shrinks samples in the sea or a neighbour back toward the settlement so the site stays on the target province's own land, normalises the heights to 1.15–3.10, and passes the grid as `BattleSetup.site_elevation`; all 12 land provinces can host a battle (any land province an army can stand on now has a site) and a unit test covers all 12. `BattleSetup` also takes optional `site_river`; `Battlefield` stores the river band (`river`, `river_z` 0, `river_half_width` 2.2). A river target draws a blue river band across the centre (`battle_ground_color`) and the existing river rules apply: the defender gets one extra company (10 men via `default_composition`) and +4 starting morale (`BattleSetup::defender_site_morale_bonus`, outside the trait/ancillary clamp), while +1 defence stays in defence strength, the pre-battle display and auto-resolve. The band is visual only (no movement/crossing penalty, no height change, not the river's map course). Only player-fought battles use the site: AI attacks still auto-resolve, there is no defensive-battle prompt yet, and the seeded rolling field remains the API/test fallback. Limits: the site is a local sample on the target province's land around its settlement seed, not a province-wide heightfield; no towns, fortifications, objectives or 3D wall/gate assault. Verified in v1.23.0: 3/3 C++ tests, 10/10 tool tests, GUI self-test OK, parser/validator checks on the base and sample data (scenario schema updated for the optional river field), and manual 1600×900/1024×640 checks (river start, campaign, faction map, pre-battle, battle site). See [RIVERS.md](RIVERS.md).
- **Rivers (v1.23.0):** an optional static `river` name (max 32 characters) per province in the scenario data (Po in Piedmont, Lombardy and Venetia; Adige in Verona; Tagliamento in Friuli; Reno in Romagna; Arno in Tuscany; Tiber in Latium; Volturno in Naples; Ofanto in Apulia; Crati in Calabria; Liguria none). A river province gives +1 defence in auto-resolve (`defense_strength`); in a fought battle the defender gets one extra company (10 men via `default_composition`) and +4 starting morale (`BattleSetup::defender_site_morale_bonus`, a site bonus outside the trait/ancillary clamp; includes a garrison-only defender). Movement and adjacency are unchanged. The province panel appends `River <name> (+1 def)` to the Buildings line; the pre-battle/siege dialog shows `River <name>: +1 defence in auto-resolve; +1 defender company and +4 morale in battle`. Nine stylised original courses in `src/rivers.hpp` are drawn on the 3D campaign map (dark-blue ribbon with light highlight; Tagliamento trimmed to the coast) and as light-blue lines on the start locator and campaign faction map; there are no river labels on 2D maps or in 3D. On wide layouts the start locator lists the selected power's `Rivers: ...` and the campaign faction-map legend ends with a wrapped `Rivers:` list. Rivers are static scenario content, not saved (save v8 unchanged); the parser and `iwmod validate-scenario` check the optional string's type and 32-character limit, and `tools/scenario.schema.json` documents the optional `river` property. Limits: fixed stylised courses (not data-driven paths), no bridges/ferries/crossing movement; a fought battle on a river province draws a visual river band across the centre (see Campaign battle sites). Verified in the same v1.23.0 batch (see Campaign battle sites and the Status board). See [RIVERS.md](RIVERS.md).
- **Portraits, unit cards and building cards (v1.22.0):** original generated art by `tools/build_cards.py` (Pillow): 56 character portraits (32 male, 24 female; 128×160), 4 unit cards and 3 building cards (160×112), no external/stock/AI images. A portrait is selected deterministically from the character's sex and an FNV-1a hash of the name, so there is no save field or save-format change (fallback: letter medallion). Portraits are framed at the left of family-tree nodes (dead characters dimmed; a gold frame marks an army commander), shown for the attacking and defending generals in the pre-battle/siege confirmation dialog (a garrison-only defender has none) and in the Army Roster. The Workshops of Italy (BUILD) overlay shows a building card beside each Market/Walls/Barracks row without changing text, costs or buttons; the battle selected-company panel shows a framed unit card. The read-only Army Roster (**R** or the **ARMY ROSTER** button, shown when the selected province has one of your armies) shows the commanding general's portrait, name, command, traits and ancillaries on the left and four company cards (Pikes, Swords, Crossbows, Cavalry; count, men, melee/range, morale, charge; empty types dimmed) on the right; R or Esc closes it. These are presentation cards for the existing 3 fixed building lines and 4 company types: no rules, save format (v8) or data-model changes. See [CARDS_AND_PORTRAITS.md](CARDS_AND_PORTRAITS.md).
- **Faction maps (v1.21.0):** start-screen locator map (selected starting/goal settlements) and campaign read-only faction map overlay (owner colours, labels, legend, treasury/province counts) via V/button; shared 2D map renderer from the Italy grid; see docs/FACTION_MAPS.md.
- **Engine Phase 3C — Squirrel mod scripting (v1.20.0):** embedded Squirrel 3.2 core (MIT) via `ScriptEngine`; `on_scenario_start`/`on_turn_end` hooks; read queries and `send_message`/`add_treasury`; no sqstdlib; 200k VM step budget; script state not saved; `script_api` 1; `--check-scripts`/`iwmod script-check`; docs/SCRIPTING.md. Limits: two hooks, no persistent script state/AI/diplomacy scripting yet; native plugins out of scope.
- **Engine Phase 3B — mod load order/dependencies (v1.19.0):** repeatable `--mod`; every mod has a full scenario; dependencies auto-discovered/ordered, `load_after`/`load_before`, last-loaded scenario wins, assets layer in load order; cycles/missing deps fail clearly. Limits: scripts and save metadata still future.
- **Engine Phase 3B — mod asset overlay (v1.18.0):** `--mod` overlays the mod's `assets/` files (fonts/UI/audio) per file over base assets, falling back per missing file; no copying. Limits: one mod; dependencies/load order/scripts and model overlays not yet.
- **Engine Phase 2D — company/roster data (v1.17.0):** scenario `companies` gives names, short labels, battlefield names, recruit costs, default shares, battle stats and per-attacker matchup rows for the fixed four company types; recruitment/rosters/battles/UI use the data. Limits: fixed four company types; save v8 unchanged.
- **Engine Phase 2C — initial-character data (v1.16.0):** optional scenario `characters` (45 base records: name, faction, birth year, command, can-command, female, family links) seeds the cast; absent uses built-in family templates; general assignment, family overlay, lifecycle and save/load use it. Limits: rosters/stats still code; save v8 unchanged.
- **Engine Phase 3A — data-only mod loader (v1.15.0):** `--mod <dir>` validates `mod.json` (schema, engine-version range, required fields, scenario presence) and loads `data/scenario.json`; `new-mod`/`validate-mod`/sample/README updated. Limits: one data-only mod; no dependencies/load order/asset overlay/scripts. Save v8 unchanged.
- **Engine Phase 2B — building catalogue data (v1.14.0):** `building_types` in `assets/data/italy_1508.json` drives names, 3-level costs/turns and per-level effects for market/walls/barracks; rules, AI, build overlay, income, wall defenders and recruitment discounts use them. Limits: 3 fixed building lines, max level 3, 4 powers/12 provinces, fixed map; rosters/characters still code; no full loader. Save v8 unchanged.
- **Engine Phase 2A — province data (v1.13.0):** `assets/data/italy_1508.json` `provinces` array drives 12 provinces (id, name, settlement, owning power id, income, garrison, seed, starting Market/Walls/Barracks); ownership/capital/starting-count validation; save/load with scenario; Phase 1 powers remain data-driven. Limits: exactly 4 powers/12 provinces, fixed map geometry, building catalogues/companies/characters still code. Save v8 unchanged.
- **Engine Phase 1 — scenario/powers data (v1.12.0):** `assets/data/italy_1508.json` drives power names, army names, seats, colours, capital provinces, starting strengths/province counts, start-screen taglines, year and starting treasury; `--scenario <path>` selects another file; built-in fallback; JSON validation with field errors; `tools/scenario.schema.json`/`iwmod validate-scenario`; base-equivalence and modded-scenario tests. Limits: exactly 4 powers; provinces/map/buildings/units/characters still in code; no full mod loader yet. Save v8 unchanged.
- **Modding foundation (v1.11.0):** engine/modding/tools/conversion plans and feature backlog under docs/plans (TOC/index per doc); `tools/iwmod.py` CLI (build/test/package/doctor/storage/save inspector/manifest scaffold+validator/capabilities), `tools/iwmod_gui.py` IW Mod Studio, manifest schema/example/tests. Engine content loading is not implemented yet; source forks remain the working route; legacy converters are gated (D1). Save v8 unchanged.
- **Deeper sieges (v1.10.0):** BESIEGE (S) begins a persistent siege: army stays in its adjacent province; each End Turn walls-- then garrison--; when both 0 and no defending army, province surrenders and army moves in; moving/assaulting/destroyed/target-changing ends it; relief via ordinary attack. Bombardment remains. AI does not start persistent sieges. Save v8 stores siege_target. See [SIEGES.md](SIEGES.md).
- **Stronger AI — development slice (v1.9.0):** AI powers reinforce the army at their capital with Muster when affordable, may raise a second army when wealthy and the capital is free, and start one province project per turn with a 40-gold reserve (lowest building line, capital first). Cautious attacks, auto-resolve and no AI bombardment/individual recruitment remain. Save v7 unchanged.
- **Sieges — first slice (v1.8.0):** attacking a province with Walls opens SIEGE OF <province> with BOMBARD WALLS (B): spend the army's move to lower Walls by one; no battle/capture; repeat until breached, then storm/auto-resolve. No persistent siege state/relief/attrition/3D wall assault; AI does not bombard. See [SIEGES.md](SIEGES.md).
- **Construction and economy (v1.7.0):** Market/Walls/Barracks levels 0–3 per province; costs 40/80/140, 50/95/160, 35/75/125; 2/3/4 turns; one project per province; markets +3 income/level; walls +2 fortification/level (defence strength and extra defender companies); barracks enable recruitment away from the capital and discount companies by 1/2 at levels 2/3. Build overlay B/BUILD; province panel Buildings line; save v7. Player-only building for now. See [CONSTRUCTION.md](CONSTRUCTION.md).
- **Characters and family trees (v1.6.0):** permanent World-level Character records for every general/family member (birth year, gender, Command, traits, ancillaries, parents, spouse, children, alive/death year). Armies link via general_id and keep a snapshot. Live family-tree overlay (C/button). At each year rollover: aging, deterministic lifespan 62-82 death, command succession (adult son, then next available adult, else Captain), marriages within the power and births. Save v6 stores characters. Initial data is period-flavoured drama, not a full genealogy; player-arranged marriage/heir choice and wounds/loyalty remain future. See [FAMILY_TREES.md](FAMILY_TREES.md).
- **Traits and ancillaries (v1.3.0):** each general has two traits and one ancillary; they modify effective Command and/or starting battle morale, are shown on the province panel, and are stored in save v4 (v1-v3 still load). Family trees are the next character batch; see [ROADMAP.md](ROADMAP.md).
- **Generals and command (v1.2.0):** every army has a historical general and Command 1–5; shown on the province panel/pre-battle/battle top bar; adds starting morale in 3D battles and a small auto-resolve modifier; save v3 (superseded by v1.3.0 traits/ancillaries and save v4). Family trees are the next batch in [ROADMAP.md](ROADMAP.md).
- **UI theme (v1.1.0):** Renaissance-dispatch interface — walnut frames, vellum panels, gold corner flourishes/dividers, Cinzel/Cinzel Decorative/EB Garamond fonts, public-domain Uccello title painting. Captured-province recolouring now refreshes the terrain vertex-colour buffer; A/D camera-right sign corrected. See [RELEASE_NOTES.md](../RELEASE_NOTES.md).
- **Auto-updater (v1.0.2):** title-screen background check of the latest GitHub release; downloads/stages the platform archive; `U` installs via a detached helper that waits for exit and relaunches. Explicit update-state enum, worker thread, `--no-update`; no signature checks; see [RELEASE_NOTES.md](../RELEASE_NOTES.md) and [PATTERNS.md](PATTERNS.md).
- **Windows build:** `tools/build_windows.sh` cross-compiles a GUI-subsystem x86_64 MinGW executable with static C++/GCC runtimes, icon/version resource, `%APPDATA%` save path and the same assets. Smoke-tested under Wine 9; no native Windows test. The game sets the window icon from `game_icon.png`.
- **Headless tests** for all four powers' capitals and victory/defeat conditions, world loading, ownership, adjacency, movement, combat, multiple armies (raise, reinforce, no stacking, AI replacement), AI reinforcement/construction, generals/command, permanent Character records and snapshots, aging death/succession, marriage/births, traits/ancillaries, building costs/turns, Market income, Walls defence, Barracks recruitment/discounts, one-project rule, bombardment, persistent sieges (target/move, walls, starvation, surrender/move-in, breaking by moving, save state, v7 compatibility), recruitment costs/limits/roster sync, Muster composition, battle rosters, AI, seasons, income, victory, defeat, save/load round-trips (v8, v7, v6, v5, v4, v3, v2 and legacy v1) and malformed-save rejection, campaign/battle handoff, and battle simulation (orders, victory/defeat, determinism, command/trait morale, company deployment), river data/defence/morale, all 12 campaign battle sites, site terrain/river flags and the site-morale clamp. Tool tests (10) cover the CLI/save parser/validator, including the river type/32-character checks; GUI self-test is manual/Xvfb. Audio and 2D art loading are client-side and not part of the headless tests; both generators are in `tools/`. The manual Xvfb smoke test verified the start screen (chose Venice, began the Venetian campaign), moving the Royal Army off Milan and raising The Royal Army II at the free capital, the pre-battle choice (both Fight and Auto-Resolve), selecting a company, ordering an attack, fighting to victory, returning to the campaign with Verona captured, End Turn, the AI toast, F5 save, End Turn, and F9 loading the earlier spring 1508 state back.

Post-Release 1 (not in this release):

- Agents, diplomacy, naval movement; no agent layer exists.
- Battle depth: province-wide campaign battle terrain (a local site sample is in v1.23.0), objectives, artillery, more than four companies a side, faction-specific unit stats and models, better formation/collision behaviour, a less simple AI, and more battle-specific audio cues.
- Autosave, save slots, load confirmation; F5/F9 use one default file.
- Settings screen; currently only M mute and `--no-audio`.
- Final 3D model/animation polish: the 2D crest/icon/portrait/card pass is done and original 3D is procedural, but there are no imported sculpted models and animations are simple procedural motion.
- An AI that proactively raises multiple armies; the current AI only replaces a lost last army.
- Army merging/reorganisation; currently one army per province.

## Map and campaign data

- **Grid:** 160 x 160 cells; 161 x 161 elevation vertices; one cell per world unit. The whole map spans about 160 x 160 world units.
- **Projection:** longitude 6.3–18.8 E, latitude 37.5–47.4 N; north is negative z; the Italian mainland fills the frame. Cell centres map to world x/z; land cells carry province ids.
- **Coastline:** Natural Earth 1:50m Admin 0 Countries, Italy's largest polygon (mainland), rasterised to the grid. The source is public domain; see [DATA_SOURCES.md](DATA_SOURCES.md).
- **Relief:** an original stylised model — low coastal shelf, Po plain and Peninsula hills, Alpine arc in the north and the Apennine spine. Sea cells sit below the water line; land rises from the coast. Not surveyed elevation.
- **Provinces:** twelve nearest-seed regions around real city positions: Turin, Milan, Genoa, Venice, Verona, Aquileia, Bologna, Florence, Rome, Naples, Bari, Cosenza. Province names and settlements are listed above.
- **Adjacency:** derived from shared cell edges between provinces. The graph is connected; it is not a simple ring. The current graph is: Piedmont–{Lombardy, Liguria}; Lombardy–{Piedmont, Liguria, Verona, Romagna}; Liguria–{Piedmont, Lombardy, Romagna, Tuscany}; Venetia–{Verona, Friuli, Romagna}; Verona–{Lombardy, Venetia, Romagna}; Friuli–{Venetia}; Romagna–{Lombardy, Liguria, Venetia, Verona, Tuscany}; Tuscany–{Liguria, Romagna, Latium}; Latium–{Tuscany, Naples}; Naples–{Latium, Apulia, Calabria}; Apulia–{Naples, Calabria}; Calabria–{Naples, Apulia}.
- **Settlements:** each seed is snapped to a dry cell in its own province because some real port cities sit on the coast. Labels are drawn at the settlement positions.

The generated header is `src/italy_map.hpp`. `tools/build_italy_map.py` regenerates it from the Natural Earth GeoJSON and embeds elevation bytes, province ids, sea cells and seed cells. The header is the runtime source of truth; the game does not fetch or require Natural Earth at build or run time.

## Campaign rules

- **Start:** spring 1508, treasury 160 each, player is whichever power was chosen on the start screen. Armies: France 9, Venice 8, Papal States 8, Spain 9; all armies begin at their capitals with one move.
- **Income:** the sum of owned province incomes, collected on End Turn.
- **Movement:** one move per army per season; only adjacent provinces. Friendly target = march; player attack on an enemy = pre-battle choice (3D battle or auto-resolve); AI attack on an enemy = auto-resolved attack.
- **Defense strength:** target garrison plus any defending army in the province, plus Walls fortification (+2 per level) and +1 for a river province.
- **Rivers:** a province with an optional scenario `river` adds +1 to defence strength (auto-resolve and AI attack evaluation); in a fought battle the defender gets one extra company (10 men via `default_composition`) and +4 starting morale (`BattleSetup::defender_site_morale_bonus`, applied outside the trait/ancillary clamp). Movement/crossing rules are unchanged. The river field is static scenario data and is not saved.
- **Battle sites:** a player-fought battle derives its 64×64 battlefield from campaign terrain kept on the target province's own land around its settlement seed (±19 world units, normalised); a river province adds a visual blue band across the centre and the river rules above still apply. The seeded rolling field is the fallback when no site is supplied; AI attacks auto-resolve and there is no defensive-battle prompt.
- **Auto-resolve:** attack value = attacker strength x (0.80 + 0.40 x roll), defense value = defense strength x (0.82 + 0.40 x roll), rolls derived from turn, season, faction, province, strength and fixed salts. The winner is the higher value. A successful attacker loses some strength, the defender's army is destroyed, the province changes hands and gets a new garrison. A failed attack costs the attacker strength and may reduce the defender. This remains deterministic for tests; it is used for AI attacks and for the player's Auto-Resolve choice in the pre-battle panel.
- **AI:** each AI faction acts with every living army, picking its weakest adjacent enemy province; if army strength x 10 >= defense x 7 it attacks, otherwise it holds. If an AI loses its last field army it may raise a replacement at its capital. It does not proactively raise a second army, so the player's multiple armies are an advantage.
- **Muster:** only at the capital, while the faction owns it and treasury >= 35. If a living army stands at the capital and is below max strength, spend 35 for +4 strength (to 14). Otherwise, if the capital is free and the power has fewer than four living armies, spend 35 to raise a new strength-4 army at the capital with no moves this season. A power cannot raise a second army while its capital is occupied by one. Only one friendly army may occupy a province; moving into a friendly province occupied by another army is refused.
- **Victory/defeat:** checked after every action and turn. France wins when it owns Venice, Rome and Naples; loses when it no longer owns Milan.
- **Turn:** `play_turn` = AI phase then `end_turn` (income, reset moves, advance season; year increments after winter).

## Save/load

The campaign save is a versioned text file (`ITALIAN_WARS_SAVE 8`). It stores the dynamic state only:

- player faction, turn, season, year, result, result reason;
- treasury per faction;
- owner and garrison per province;
- every army: faction, strength, province, moves-left and name (including dead armies until they are no longer needed).

Old `ITALIAN_WARS_SAVE 1` files (exactly four armies, no names) are still accepted on load and get the default per-faction army names. The current writer always emits v2.

The static map, province names/settlements/incomes/rivers, faction names/colours/capitals and battle code are rebuilt from the same build. Loading validates the header, counts, calendar, faction/province/army ids and result; malformed saves are rejected without replacing the current campaign. A completed campaign (victory/defeat) round-trips with its result and reason. `make_world(player_faction)` can create a campaign for any of the four powers, and the start screen exposes the choice. F9 loads the saved player faction. The save format must be bumped if the dynamic army model changes again.

The default save path is `~/.local/share/italian-wars/campaign.save`. F5 saves and F9 loads; there is no autosave or slot UI yet. Save/load is covered by headless tests (v2 round-trip with multiple armies, legacy v1 load, file round-trip, defeated/victory result preservation, malformed input).

## 3D battle layer (first slice)

The battle layer is a small, readable 3D fight. The first slice deliberately uses four company types and four companies a side, plus one extra defender company on a river province in a campaign battle; the target is pike-and-shot warfare, not a clone of any specific game.

Implemented:

- **Units:** four types — Pike Block, Sword Company, Crossbow Company and Horse — four companies per side (plus one extra defender company on a river province in a campaign battle). Starting men are derived from the campaign strengths (strength x 10 men, split 32% pikes, 28% swords, 20% crossbows, 20% horse). The player is always the attacker and is shown in their faction colour; the defender uses their faction colour.
- **Battlefield:** a 64 x 64 field. For player-fought campaign battles, `campaign_battle_site` (`src/world.cpp`/`src/world.hpp`) samples the campaign heightfield on the target province's own land around its settlement seed (±19 world units, shrinking sea/neighbour samples back toward the settlement) and normalises the heights to 1.15–3.10; a river target adds a blue river band across the centre (visual only). When no campaign site is supplied (tests/API), the deterministic rolling field seeded from the encounter (year, turn, season, target, attacker strength) is used. Units slow on steep slopes. There are no objectives or towns, and the site is a local sample on the target province's land, not a province-wide heightfield.
- **Real-time model:** each company moves, selects a target, closes or fires, fights in melee, loses morale and can rout. Enemy companies press the nearest player company. Player companies defend themselves automatically when the enemy comes close and otherwise wait for orders.
- **Combat:** pikes strong against cavalry, cavalry strong against crossbows, swords strong against crossbows; front/flank/rear multiplier 1.0/1.18/1.4; cavalry charge bonus; crossbows fire every 2.8 seconds within 17 units; melee is continuous damage; morale falls with casualties, flanking and nearby routs. A company that breaks runs and counts as zero effective men for the result. A side with no effective companies loses; at 180 seconds the side with more effective men wins.
- **Orders and flow:** the battle starts paused; SPACE starts/pauses; left click selects a player company; right click ground moves it; right click (or left click) an enemy attacks it; Q orders all active companies to attack nearest; TAB cycles companies; Esc deselects. The camera orbits with MMB, zooms with the wheel and pans with WASD. A result screen shows victory/defeat and the men kept by each side; CONTINUE returns to the campaign.
- **Player attack choice:** a player attack first opens a pre-battle panel with FIGHT BATTLE (F), AUTO-RESOLVE (A) and CANCEL (Esc). Auto-Resolve calls the campaign auto-resolve and never creates a battle; Fight Battle starts the 3D battle on the campaign site. AI attacks still auto-resolve, so there is no defensive-battle prompt yet. There is no separate in-battle auto-resolve button or retreat.
- **Campaign handoff:** `apply_battle_result` takes the survival fractions from the battle (effective men as a fraction of starting men). A winning attack moves the player's army into the captured province, destroys the defending army, sets a new garrison and updates ownership; a losing attack leaves the province with the defender, reduces the player's army and may destroy it. The campaign's victory/defeat check runs after the handoff. AI attacks still use the auto-resolve formula.
- **Presentation:** original procedural low-poly soldiers: pike poles, swords/shields, crossbows, horses and riders, coloured banners, a custom battle terrain shader (campaign-sampled heights for player-fought battles, with a blue river band on river provinces), floating company labels with men bars, a top bar and a selected-company panel. No imported art.
- **Tests:** headless `battle_tests` cover setup, deterministic outcomes, movement orders, attack orders, a strong-attacker victory and an outmatched defeat; `world_tests` cover applying battle wins and losses to the campaign.

Not yet in the battle slice:

- Province-wide battlefields (the site samples around the settlement seed), towns/fortifications, objectives, artillery, multiple maps, faction-specific stats/models, skirmishers, reserves, collisions, a battle AI beyond pressing the nearest enemy.
- In-battle retreat, auto-resolve, deployment phase and battle save; AI attacks still auto-resolve, so there is no defensive-battle prompt yet.
- Battle sound, music, pre-battle deployment, retreats, prisoners, siege battles.
- Tuning: current outcomes are sensitive to target choice and morale; the Q/nearest attack is convenient but not a substitute for good orders, and balance will change with playtesting.

Post-Release 1 target for the battle layer: a complete land-battle loop with 4+ unit types and several battlefields, pike/shot/horse/artillery formations, cohesion/frontage/arcs, morale, routs, a competent enemy AI, and province-wide campaign terrain handoff. Quality of the core formation/morale/flank loop matters more than unit count.

## Art

Visual art is original except for the documented public-domain painting and OFL fonts:

- **2D:** four faction crests (blue fleur-de-lis France, sea-green winged lion Venice, crimson/gold crossed keys and tiara Papal States, crimson/gold castle Spain) and four company icons (pikes, swords, crossbows, cavalry), generated by `tools/build_art.py` with Pillow and committed in `assets/ui/`; 56 character portraits (32 male, 24 female; 128×160), 4 unit cards and 3 building cards (160×112), generated by `tools/build_cards.py` with Pillow under `assets/ui/portraits/` and `assets/ui/cards/`. They are stylised original designs, not reproductions of specific historical coats of arms or likenesses; see [CARDS_AND_PORTRAITS.md](CARDS_AND_PORTRAITS.md).
- **Use:** power cards and top bars use the crest PNGs; 3D campaign army banners and battle company banners carry crest billboards; the battle selected-company panel and Army Roster show framed unit cards; the workshops show building cards; the family tree, pre-battle/siege dialog and Army Roster show character portraits. Walnut/parchment/ornament textures skin the HUD; the power cards, top bars, dialogs and toasts are walnut-framed; province and selected-company panels are vellum. If an image is missing, the client falls back to earlier UI (circular letter badge/text, a letter medallion, the company icon or a coloured card).
- **3D:** campaign island/terrain, water shader, stylised river ribbons from `src/rivers.hpp`, low-poly settlements, army banners, battle terrain (sampled from campaign heights in player-fought battles, with a blue river band on river provinces), soldiers with pikes/swords/crossbows/horses, shield/helmet details and crest billboards are procedural C++ meshes. The same nine river courses are drawn as light-blue lines on the 2D start locator and campaign faction map. No imported models or textures; no Total War or other game art; no AI image generators.
- **Title painting:** Paolo Uccello's *Battle of San Romano* (c. 1438–40, National Gallery, London; public domain) is cropped to 1920x1080 for the main menu. It is third-party art, not original project work and not relicensed. OFL fonts Cinzel/Cinzel Decorative/EB Garamond carry the period typography.
- **Audio assets:** see [AUDIO.md](AUDIO.md); provenance is in [DATA_SOURCES.md](DATA_SOURCES.md) and [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

The 2D generator is deterministic and needs only Pillow. The 3D art is embedded in the client rather than separate model files; this keeps the game self-contained but means a final sculpted-model pass remains post-Release-1 work. See [ART.md](ART.md).

## Audio

All audio is original and generated by [`tools/build_audio.py`](../tools/build_audio.py): no samples, recordings, stock music, soundfonts or third-party audio. The five WAVs live in `assets/audio/` and are committed:

- `title_theme.wav` — 64 BPM modal piece for choosing a power; lute arpeggios, recorder, soft pad, light drum.
- `campaign_theme.wav` — 78 BPM campaign loop; arpeggios, walking bass, recorder melody, light drums.
- `battle_theme.wav` — 112 BPM battle loop; drums/tabor, horns, low pad and fast lute figures.
- `battle_horn.wav` — two-note horn at battle start.
- `ui_click.wav` — short button/choice click.

Playback is through raylib music streams and sounds. The title, campaign and battle screens switch loops; `M` toggles mute, `--no-audio` disables initialization, and screenshot mode never initializes audio. If no audio device is available, initialization fails gracefully and the game continues silently. The audio is 22.05 kHz mono 16-bit WAV (~4.2 MB total). The composition, generators and regeneration notes are in [AUDIO.md](AUDIO.md). Audio is original project work under the same CC BY-NC-SA 4.0 + source-availability terms, not a third-party asset.

## Architecture

```
src/italy_map.hpp  generated map (elevation, province ids, seeds)
src/world.hpp      campaign model + API (no raylib)
src/world.cpp      map load, factions, provinces, armies, adjacency, AI, combat, turns
src/main.cpp       raylib client: terrain, water, settlements, armies, camera, UI, input
tests/             headless tests
tools/             map generator
docs/              design, data sources, inspiration/clean-room notes, screenshots
```

- **Simulation/client split:** `world.cpp` has no raylib or rendering dependencies; `main.cpp` samples it and draws. Campaign rules stay testable without a GPU or window.
- **Determinism:** no `rand()` or wall-clock time in the simulation; all rolls derive from campaign state. AI and combat outcomes are testable and reproducible.
- **Data-driven world:** map and seed data are generated into a C++ header so the game builds and runs without fetching map data. Province details, powers and starting state are currently written in `world.cpp` and can move to data files when the roster grows.
- **Client:** raylib 5.5 (FetchContent), C++20, CMake ≥ 3.20. The 3D map is a custom heightfield mesh with a terrain shader; water is an animated shader plane; settlements and banners are procedural low-poly meshes.

## Release 1 definition (achieved)

A small, complete game rather than a demo:

1. **Campaign:** four powers, twelve Italian provinces, 3D campaign map, choose-your-power screen (France, Venice, Papal States, Spain), movement, multiple field armies, muster, income, AI, victory/defeat, save/load.
2. **Battles:** 3D real-time land battles with pike, sword, missile and cavalry companies; company formation blocks, flank/rear and charge modifiers, morale, routs; pre-battle FIGHT or AUTO-RESOLVE; campaign handoff and return.
3. **Presentation:** original low-poly 3D campaign and battle art, original 2D crest/icon/portrait/card art, original UI, original sound/music; readable at 1600 x 900 and usable at 1024 x 640 (start and campaign checked).
4. **Packaging:** public source under CC BY-NC-SA 4.0 + source-availability; build instructions; tests; Linux and Windows x86_64 builds; credits, art, audio and data-source pages; no Total War assets or reverse engineering.

Release 1 status: **complete** (v1.23.0). The detailed included/not-included list, verification record and known limitations are in [RELEASE_NOTES.md](../RELEASE_NOTES.md).

### Status board

| Area | State |
|---|---|
| Real historical setting (Italy, 1508) | Done |
| 3D campaign map, terrain/water/rivers, settlements, armies | Done (rivers added and verified in v1.23.0) |
| 4 powers / 12 provinces / land adjacency | Done |
| Movement, muster, income, seasons, AI, auto-resolve | Done (headless tested) |
| Victory/defeat and New Campaign overlay | Done |
| Start screen: choose France/Venice/Papal States/Spain | Done (manual Venice start; headless all four) |
| Campaign UI actions and feedback | Done (manual Xvfb smoke test: select army, attack/verona, End Turn, AI toast) |
| 3D real-time battle slice and campaign handoff | Done (manual Xvfb test: attack Verona, fight to victory, return to campaign, province captured) |
| Player auto-resolve choice | Done (pre-battle panel; tested Auto-Resolve and Fight paths) |
| Save/load | Done (F5/F9, headless round-trip/malformed tests; manual F5 -> End Turn -> F9 test) |
| Audio: title/campaign/battle loops, horn, click, mute | Done (original synthesis; Xvfb audio device initialized, M produced "Sound off." toast; not audibly evaluated; no headless audio test) |
| Original 2D crests/icons + 3D crest billboards | Done (generated PNGs; manual Xvfb screenshots of title/top bar/battle banners/icon panel) |
| Character portraits, unit cards, building cards, Army Roster | Implemented (v1.22.0: 56 generated portraits, 4 unit + 3 building cards, read-only Army Roster overlay; presentation only, no rules/save changes; verified 3/3 C++/10 tool tests and 1600×900/1024×640 visual checks) |
| Rivers (province data, defence/company/morale, 3D and 2D map art) | Implemented (v1.23.0: optional `river` field max 32 chars, +1 auto-resolve defence, one extra defender company and +4 defender starting morale in battle (site bonus outside the trait/ancillary clamp), panel/dialog lines, nine stylised courses on the 3D and 2D maps; verified 3/3 C++/10 tool tests, GUI self-test, parser/validator checks and 1600×900/1024×640 visual checks) |
| Campaign battle sites and river battles | Implemented (v1.23.0: 64×64 site elevation sampled from the target province's own land around the settlement seed, optional `site_river`, one extra defender company and +4 defender starting morale on a river, blue river band across the fought battlefield centre; AI attacks auto-resolve, no defensive-battle prompt; verified 3/3 C++/10 tool tests, GUI self-test and 1600×900/1024×640 checks) |
| Battle depth: terrain, objectives, artillery, more units, stronger AI | Post-Release 1 |
| Multiple field armies (up to 4), raise/reinforce, no stacking | Done (headless + manual Xvfb: raised The Royal Army II at Milan) |
| Agents, sieges, diplomacy, naval | Post-Release 1 |
| Final 3D model/animation polish, settings, save slots | Post-Release 1 |
| Release 1 packaging: notes, archives, licence/credits, Windows build | Done (Windows exe smoke-tested under Wine; native Windows untested) |
| Auto-updater: title-screen check, staging, U-install helper | Done (Linux end-to-end with a real release; Windows helper compiled/Wine smoke only; no checksum verification) |

## Risks and open questions

- **Battle scope** is the big one: the Release 1 slice is intentionally four companies a side (plus one extra defender company on a river province). v1.23.0 adds a local campaign battle site and a visual river band; province-wide campaign terrain blending, objectives, artillery and a stronger AI remain post-release. Tune the core formation/morale/flank loop before adding units.
- **Power balance:** the model now supports all four powers and tests verify each capital and victory/defeat condition, but the historical starting positions are not balanced for play; Venice, the Papal States and Spain each start with 3 provinces, and AI behaviour is symmetrical. Playtest and tune starting armies/income per power later.
- **Save compatibility:** the versioned text format is simple but must be bumped or migrated when the dynamic campaign state grows (e.g., multiple armies). The map header must match the save's expectations.
- **Battle balance** is currently sensitive to orders and target selection; Q/all-attack and auto-defend make the first slice playable but are not a substitute for AI or player skill. Re-tune with playtests.
- **Historical accuracy vs. four-power balance** pulls in different directions. Tuscany is the obvious compromise; the design note records it. If the game later adds a fifth power, the map data and tests need to change.
- **AI** is intentionally simple (weakest-border heuristic; it replaces a lost last army but does not proactively raise a second army). Multiple player armies therefore give the player a real advantage; this needs playtesting and a better AI after Release 1.
- **Multiple armies** currently use one stack per province and no merging/reorganization. Raising an army at a free capital, selecting armies by province, and names/state in v2 saves work; army management UI is still minimal.
- **Map** is the mainland only; islands and naval power are future work. Natural Earth coastline is public domain and compatible with the licence; any new data must be checked.
- **Naming:** "The Italian Wars" is a descriptive historical title. If it conflicts with an existing product, the project title can change without changing the setting or code.

## Licence and credits

The project is CC BY-NC-SA 4.0 plus source-availability (gratis, no price). See [LICENSE](../LICENSE), [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) and [DATA_SOURCES.md](DATA_SOURCES.md). All code, art, UI and writing are original; Natural Earth supplies the public-domain Italian coastline. Built with human direction and AI assistance (DeepSeek).
