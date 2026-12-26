# The Italian Wars — Design & Release 1 plan

## What this is

**The Italian Wars** is an original 3D grand-strategy game inspired by the classic historical-war-game formula, set in Italy at the start of the Italian Wars (spring 1508). It is not a Total War remaster, mod, reimplementation or asset kit. No Total War engine code, data, maps, UI, models, audio, names or icons are used. No reverse engineering is done for this project, and "The Broken Shore" is not reused.

The game is being built as a small, complete, free/gratis source-available release: a 3D campaign map from day one, turn-based strategy, and 3D real-time battles. The campaign layer is playable now; the 3D battle layer is the next major system. Until it exists, battles are auto-resolved and the game says so.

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

## Current state (v0.2.0)

Implemented:

- **3D campaign map** of the Italian mainland at 160 x 160 cells: heightfield terrain, custom lit/fogged terrain shader, animated water plane, 3D low-poly settlements, 3D army banners, land-border lines, orbit/pan/zoom camera, heightfield ray picking.
- **12 provinces, 4 factions** with homes, colours, income, garrisons, capitals and one army each.
- **Settlement and region labels** with decluttering and leader lines, capital markers and selection highlight.
- **Campaign loop:** one move per army per season; march to an adjacent friendly province; attack an adjacent enemy province; deterministic auto-resolved combat; capture, garrison and army losses.
- **AI phase:** each AI faction attacks the weakest adjacent enemy province when its army is reasonably matched; destroyed armies can be raised again by Muster at the capital; the client reports AI events.
- **Muster:** at the capital, cost 35 gold for +4 strength (up to 14); a destroyed army can be raised from scratch.
- **Economy and calendar:** four seasons (spring, summer, autumn, winter), income on End Turn, year advances after winter.
- **Victory and defeat:** hold all three enemy capitals to win; lose Milan to lose.
- **UI:** top bar, treasury/income/provinces, province panel, army statistics, Select Army, Muster, End Turn, toast messages, victory/defeat screen with New Campaign.
- **Headless tests** for world loading, ownership, adjacency, movement, combat, muster, AI, seasons, income, victory and defeat.

Not yet implemented (next):

- **3D real-time battles.** Attacks currently auto-resolve only. This is the main gap to Release 1.
- Campaign-to-battle handoff and return (army losses, province capture, retreat/rout).
- Save/load, faction selection (the player is fixed to France), multiple armies, agents, sieges, diplomacy, naval movement.
- Sound and music; a proper settings screen.
- A final art/asset pass for both campaign and battle models.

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

- **Start:** spring 1508, treasury 160 each, player France. Armies: France 9, Venice 8, Papal States 8, Spain 9; all armies begin at their capitals with one move.
- **Income:** the sum of owned province incomes, collected on End Turn.
- **Movement:** one move per army per season; only adjacent provinces. Friendly target = march; enemy target = auto-resolved attack.
- **Defense strength:** target garrison plus any defending army in the province.
- **Auto-resolve:** attack value = attacker strength x (0.80 + 0.40 x roll), defense value = defense strength x (0.82 + 0.40 x roll), rolls derived from turn, season, faction, province, strength and fixed salts. The winner is the higher value. A successful attacker loses some strength, the defender's army is destroyed, the province changes hands and gets a new garrison. A failed attack costs the attacker strength and may reduce the defender. This is a placeholder for the 3D battle layer and is deliberately deterministic for tests.
- **AI:** each AI faction picks its weakest adjacent enemy province; if army strength x 10 >= defense x 7 it attacks, otherwise it holds. Destroyed AI armies can Muster at their capital.
- **Muster:** only at the capital, while the faction owns the capital, if the army is at the capital or destroyed, below max strength and treasury >= 35. Cost 35; +4 strength to 14. A destroyed army is raised at the capital with no moves this season.
- **Victory/defeat:** checked after every action and turn. France wins when it owns Venice, Rome and Naples; loses when it no longer owns Milan.
- **Turn:** `play_turn` = AI phase then `end_turn` (income, reset moves, advance season; year increments after winter).

## 3D battle layer (Release 1 target)

The battles are intended to be small, readable 3D fights on terrain that echo the campaign map. The target is pike-and-shot warfare, not a clone of any specific game:

- **Units:** pike blocks, sword-and-shield/light infantry, crossbow/shot, heavy and light cavalry; later artillery. Four core types for the first battle build, with faction modifiers and original low-poly models.
- **Battlefield:** a terrain patch generated from the campaign province's heightfield; hills slow and disrupt formations; a ridge or town provides objectives. Weather/time-of-day can come later.
- **Model:** formation blocks with cohesion and frontage; front/flank/rear arcs; morale, cohesion, fatigue; charge impact; missile fire with range, arc and reload; melee grind; rout and pursuit; a simple reserve/formation AI. Real-time with pause and orders, or a Total War-like pause-and-command flow; to be decided by playtesting.
- **Integration:** campaign attack opens a battle with attacker/defender armies and terrain; result returns losses, province ownership and retreat state. Auto-resolve remains available and must produce the same kind of result.
- **Scope guard:** Release 1 needs a complete land-battle loop with 4 unit types and 2-3 maps, not a huge unit roster. Quality of the core formation/morale/flank loop matters more than unit count.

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

## Release 1 definition

A small, complete game rather than a demo:

1. **Campaign:** four powers, twelve Italian provinces, 3D campaign map, movement, muster, income, AI, victory/defeat, save/load, choose-your-power screen (at least France, Venice, Papal States, Spain).
2. **Battles:** 3D real-time land battles with pike, light infantry, missile and cavalry; formation, morale, flanking, charge, rout; campaign handoff and return; auto-resolve fallback.
3. **Presentation:** original low-poly campaign and battle art, original UI, original sound/music; readable at 1600 x 900 and usable at 1024 x 640.
4. **Packaging:** public source under CC BY-NC-SA 4.0 + source-availability; build instructions; tests; a clear credits/data-sources page; no Total War assets or reverse engineering.

### Status board

| Area | State |
|---|---|
| Real historical setting (Italy, 1508) | Done |
| 3D campaign map, terrain/water, settlements, armies | Done |
| 4 powers / 12 provinces / land adjacency | Done |
| Movement, muster, income, seasons, AI, auto-resolve | Done (headless tested) |
| Victory/defeat and New Campaign overlay | Done |
| Campaign UI actions and feedback | Done (manual Xvfb smoke test: select army, attack/verona, End Turn, AI toast) |
| 3D real-time battles and handoff | Next |
| Save/load, faction selection, multiple armies | Planned for Release 1 |
| Sound, final art pass, packaging | Planned for Release 1 |

## Risks and open questions

- **Battle scope** is the big one: a formation/morale battle layer is substantially more work than the campaign. Keep the first battle small and make the core loop fun before adding units.
- **Historical accuracy vs. four-power balance** pulls in different directions. Tuscany is the obvious compromise; the design note records it. If the game later adds a fifth power, the map data and tests need to change.
- **AI** is intentionally simple (one army, weakest-border heuristic). It is enough to exercise the campaign but not a challenge yet.
- **Map** is the mainland only; islands and naval power are future work. Natural Earth coastline is public domain and compatible with the licence; any new data must be checked.
- **Naming:** "The Italian Wars" is a descriptive historical title. If it conflicts with an existing product, the project title can change without changing the setting or code.

## Licence and credits

The project is CC BY-NC-SA 4.0 plus source-availability (gratis, no price). See [LICENSE](../LICENSE), [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) and [DATA_SOURCES.md](DATA_SOURCES.md). All code, art, UI and writing are original; Natural Earth supplies the public-domain Italian coastline. Built with human direction and AI assistance (DeepSeek).
