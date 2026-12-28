# Rivers

**v1.42.0 current state:** all 3D river ribbon geometry is removed. River polylines are **Catmull-Rom smoothed and baked into the terrain** at world creation: `World.river_depth` per vertex is 0 outside, 1 at the centre and smoothsteps to half-width **1.35 grid cells**. `terrain_height_at()` lowers the land up to **0.62 units** in the channel (the main terrain mesh uses the same height), and `terrain_color()` blends dark earth banks into blue water by channel depth. Rivers are therefore **carved, contiguous channels in the terrain itself**, not geometry on top. River depth is **derived data and not saved**; 2D rivers are unchanged; there are still **no bridges** or dynamic flow. Terrain height now includes channels for labels, towns, picking and movement; base rivers/endpoints/nine-river data are unchanged, and custom riverless maps are unaffected. **v1.41.0 (historical):** flat ribbon layers; **v1.40.0:** **v1.40.0:** river names and polylines now come from the active map's `map.json` (`rivers`: `{name, points}`); `src/rivers.hpp` is removed. The base `assets/data/maps/italy_1508/map.json` carries the same nine stylised courses (Po, Adige, Tagliamento, Reno, Arno, Tiber, Volturno, Ofanto, Crati); the custom 25×19 fixture has one `Test` river. The rules below still apply to a province's optional `river` name. See [MAP_DATA.md](MAP_DATA.md) and [RIVERS.md](RIVERS.md).

This batch adds the rivers of Italy as scenario content, campaign rules and original map art. From v1.40.0 the river **courses** are map data (`map.json` rivers; `src/rivers.hpp` removed), while the optional `river` name per province and the rules below remain: an optional `river` name per province, +1 defence in settlement auto-resolve, one extra defender company and +4 starting morale in a fought battle, a province-panel line, settlement and field prompt lines, and nine stylised original river courses drawn on the 3D campaign map and as light-blue lines on the start locator and campaign faction map. It also makes player-fought campaign battles use a battlefield sampled from the campaign land; a river province adds a river band across the centre of that battlefield. Since v1.24.0 the campaign runs on tiles, so the site is sampled at the **battle tile** (the enemy army tile for a player field attack, the player's army tile for a field defense, the settlement tile for a province attack or settlement defense). The player can be the defending side in a settlement or field **DEFENSE OF** battle (field defenses are the v1.25.0 follow-up). The river prompt line differs for field battles: the +1 auto-resolve defence applies only to settlement defence strength, so field battle and field defense prompts show only the fought-battle company/morale line.

The river names are period labels; the courses are original simplified drawings for the game's Italy, not a hydrographic survey. No external river data, stock art, Total War/REX assets or AI-generated images are used.

## Table of contents

1. [What rivers are](#1-what-rivers-are)
2. [Province data and validation](#2-province-data-and-validation)
3. [Rules](#3-rules)
4. [Interface](#4-interface)
5. [Map visuals](#5-map-visuals)
6. [Campaign battle sites and river battles](#6-campaign-battle-sites-and-river-battles)
7. [Verification and screenshots](#7-verification-and-screenshots)
8. [Current limits and next steps](#8-current-limits-and-next-steps)
9. [Index](#9-index)

## 1. What rivers are

A province may have one optional river name. In the base campaign:

| River | Province(s) |
|---|---|
| Po | Piedmont, Lombardy, Venetia |
| Adige | Verona |
| Tagliamento | Friuli |
| Reno | Romagna |
| Arno | Tuscany |
| Tiber | Latium |
| Volturno | Naples |
| Ofanto | Apulia |
| Crati | Calabria |

Liguria has no river. A province with a river gets +1 defence in settlement auto-resolve; in a fought battle the defending side gets one extra company (10 men, via `default_composition`) and +4 starting morale. Field battles and field defenses get no +1 auto-resolve bonus. This is a small defensive modifier, not a crossing or movement system. Base values live in `assets/data/italy_1508.json`; the built-in fallback scenario and the sample-mod scenario carry the same rivers.

## 2. Province data and validation

The `river` field is optional in each province record of the scenario JSON (`assets/data/italy_1508.json` for the base game, `data/scenario.json` for a mod, or a `--scenario` file). It is a string of at most 32 characters; absent or empty means no river. The parser rejects a non-string or an over-long value with a field-named error (`river must be a string`, `river must be at most 32 characters`), and `iwmod validate-scenario` reports `...river must be a string of at most 32 characters` for invalid data. `tools/scenario.schema.json` now documents the optional `river` property (`maxLength` 32).

Rivers are static scenario content: they load with the scenario, like province names and incomes, and are **not** stored in saves. The save format remains `ITALIAN_WARS_SAVE 8`; loading with the same scenario keeps its rivers. The WIP best-effort save policy is unchanged.

## 3. Rules

- **Auto-resolve:** a river province adds **+1 defence** to the settlement's defence strength (`defense_strength_at_tile`, and the legacy `defense_strength` helper), so player or AI auto-resolved settlement attacks against it face one more point of defence. The AI's settlement attack evaluation uses the same defence strength. Field battles and field defenses have no +1 auto-resolve bonus.
- **Fought 3D battle:** the defending side gets **one extra company** (10 men, from `default_composition` with the scenario company shares; with the base shares this is a pike company) and **+4 starting morale**. The +4 is passed as the applicable site morale bonus — `BattleSetup::defender_site_morale_bonus` when the opponent defends, `BattleSetup::attacker_site_morale_bonus` when the player defends in a settlement or field DEFENSE OF battle — and applied separately from the trait/ancillary morale clamp, so it stacks with Command, traits and ancillaries (for example +10 trait/ancillary and +4 site bonus give +14 before the per-unit 0–100 clamp); it applies to a garrison-only defender too. In any fought campaign battle in a river province (player field battle, field defense, province attack or settlement defense) the battlefield also draws a blue river band across the centre (see section 6).
- **Nothing else changes:** the extra company is the only company change; movement and adjacency are unchanged, and there are no bridges, ferries or crossing penalties. The river band in a fought battle is visual only: it does not block or slow movement, add a crossing penalty or change the site heights.
- **Not saved:** the river name is static scenario data; save format v8 is unchanged.

## 4. Interface

- **Province panel:** the Buildings line is appended with `River <name> (+1 def)` when the selected province has a river, after the building levels and any active project. Example: `Buildings: M 0 W 0 B 0  |  River Po (+1 def)`.
- **Pre-battle / field / defense prompts:** in a river province, the player's field-battle and field-defense prompts show `River <name>: +1 defender company and +4 morale in a fought battle` (no +1 auto-resolve claim); the province attack/siege choice (including when Walls add the BOMBARD WALLS / BESIEGE options) and the settlement **DEFENSE OF** prompt show `River <name>: +1 defence in auto-resolve; +1 defender company and +4 morale in battle`.
- There is no new key or button; river information is passive.

## 5. Map visuals

- **3D campaign map (v1.42.0):** nine stylised original courses come from `map.json` (no `src/rivers.hpp`); each is Catmull-Rom smoothed and baked into `World.river_depth`, carving a channel into terrain height and blending banks/water into terrain colour. There are no ribbon meshes; 3D rivers are part of the terrain. The Tagliamento course is trimmed to the coast (no sea section). There are no 3D river labels.
- **Start locator:** the same courses are drawn as light-blue lines on the 2D locator map (unchanged by v1.41; no river labels). On wide layouts the selected power's panel adds `Rivers: ...`; for example Venice shows Po, Adige, Tagliamento. The 1024×640 compact layout omits this line.
- **Campaign faction map:** the rivers are light-blue lines on the 2D map (no river labels); on wide layouts the legend ends with a wrapped `Rivers:` list naming all nine courses.
- The drawn courses and names come from the active map's `map.json` (v1.40.0; no `src/rivers.hpp`), not from the province `river` field. Rule/text lines and the start-locator list are scenario-driven; the campaign faction-map `Rivers:` list and the drawn lines use the map's river data. A scenario that renames/removes a province river changes the rule/text lines; a map's `rivers` array changes the drawn courses and names.

## 6. Campaign battle sites and river battles

- **Campaign terrain as the battlefield:** live campaign battles derive their 3D battlefield from the campaign terrain at the **battle tile** instead of the target province's settlement seed. `campaign_battle_site_tile(world, tile_x, tile_z)` (`src/world.cpp`/`src/world.hpp`) samples `terrain_height_at` on a 64×64 grid covering ±10 world units around the battle tile, shrinks any sample that falls in the sea or a neighbouring province back toward the tile, normalises the heights to the 1.15–3.10 battle range, and passes the grid as `BattleSetup.site_elevation`. The site therefore stays on that tile's province land. Player field attacks use the enemy army's tile; field defenses use the player's army tile; province attacks and settlement defenses use the settlement tile. The earlier province-seed helper `campaign_battle_site` (±19 around the settlement seed; all twelve land provinces covered by its unit test) remains for its test/API.
- **API:** `BattleSetup` gains optional `site_elevation` (a full 65×65 grid), `site_river`, `defender_site_morale_bonus` and `attacker_site_morale_bonus`; `make_battle` uses the supplied grid when present and otherwise keeps the seeded rolling field. `Battlefield` stores the river band as `river`, `river_z` (0, the battle-local centre) and `river_half_width` (2.2).
- **River in battle:** when the battle's province has a river, `site_river` is true and the client draws a blue river band across the centre of the battlefield (`battle_ground_color`). The river also gives the defending side one extra company (10 men via `default_composition`) and +4 starting morale — through `BattleSetup::defender_site_morale_bonus` when the opponent defends, or `attacker_site_morale_bonus` when the player defends in a settlement or field DEFENSE OF battle — applied outside the trait/ancillary morale clamp. The +1 defence is in `defense_strength_at_tile` for settlement prompts and settlement auto-resolve only; field battle/field defense prompts show only the fought-battle line. The band is visual only: it does not block or slow movement, add a crossing penalty or change the site heights, and it is a straight east-west strip at the centre, not the campaign-map course of that river.
- **Who fights on the site:** player-fought field battles, player province attacks, player-defended settlement battles and player-defended field battles use the campaign site (a field defense uses the player's tile). AI-vs-AI and auto-resolved attacks do not create one; AI attacks on a player settlement or field army are queued for the **DEFENSE OF** prompt. The generic seeded rolling field remains the fallback for tests/API or any caller that does not supply a site.
- **Still not there:** province-wide battlefields (the site is a local sample around the battle tile), towns, fortifications, objectives, artillery or a 3D wall/gate assault; multi-army field battles are in from v1.37.0 (settlement/siege support remains out). The v1.28.0 fog first slice hides campaign province labels, enemy field-army banners and hidden enemy army details; v1.35.0 adds the terrain fog overlay and hidden settlement models; v1.36.0 adds explored memory (remembered land dim with remembered labels/towns). Rivers remain known geography and stay visible through all three fog states; see [FOG_OF_WAR.md](FOG_OF_WAR.md).

## 7. Verification and screenshots

Verification for the river rules and province-seed site was complete at v1.23.0: **C++ tests 3/3**, **tool tests 10/10**, GUI self-test OK, parser and validator checks on the base and sample scenario data (scenario schema updated for the optional river field), and manual checks at 1600×900 and 1024×640 of the river start screen, campaign map, faction map, pre-battle dialog and battle site. Review fixes: the 32-character river limit, the extra river defender company, target-province land sampling, the scenario schema/validator, the site morale clamp and the Tagliamento course trimmed to the coast. The C++ tests cover river data/defence/morale, the 64×64 site for all 12 provinces (province-seed helper), site terrain/river flags and the site-morale clamp; tool tests cover river type and length validation. No CI or release link is recorded here.

For v1.24.0, verification of the tile campaign and defensive battles passed: **3/3 C++ tests**, **10/10 tool tests**, GUI self-test OK and manual 1600×900 checks of tile movement (moves 12 → 2), AI tile movement across turns, the settlement defensive prompt (FIGHT/AUTO), fought settlement defensive battle launch and auto-resolved defense leading to the DEFEAT of Lombardy to Venice, with no runtime errors. The earlier river/site tests remain. See [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md) for the tile-campaign documentation.

For v1.25.0, verification passed: **3/3 C++ tests** (including the new headless field-defense queue/auto-resolve test), **10/10 tool tests** and the GUI self-test. The field-defense prompt has no new visual capture; the v1.24.0 settlement `DEFENSE OF` screenshots remain the visual record, and the field prompt reuses that modal. No CI or release link is recorded here.

For v1.26.0, verification passed: **3/3 C++ tests**, **10/10 tool tests** and the GUI self-test. The batch makes siege/bombardment tile-aware without changing the river rules, adds no new visual capture and no new screenshot. See [SIEGES.md](SIEGES.md) and [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md).

For v1.27.0, verification passed: **3/3 C++ tests**, **10/10 tool tests** and the GUI self-test. The AI siege-use batch changes no river rule, adds no new visual capture and no new screenshot. See [SIEGES.md](SIEGES.md) and [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md).

For v1.28.0, verification passed: **3/3 C++ tests**, **10/10 tool tests** and the GUI self-test. The v1.37.0 multi-army field battles likewise change no river rule: the river's extra defender company and +4 site morale still apply to the defending/player side as before (no settlement support); the fog-of-war first slice changes no river rule and hides only campaign province labels (until the settlement tile is visible), enemy field-army banners and hidden enemy army details, not rivers or terrain. It adds the fog screenshot in [FOG_OF_WAR.md](FOG_OF_WAR.md); the river screenshots below are unchanged. See [FOG_OF_WAR.md](FOG_OF_WAR.md) and [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md).

Screenshots (v1.24.0 settlement visuals; unchanged in v1.25.0–v1.28.0; the fog first slice's `fog-campaign.png` is documented in [FOG_OF_WAR.md](FOG_OF_WAR.md)):

- [river-map.png](screenshots/river-map.png) — historical tube-era rivers. The v1.42.0 carved channels are visible in [campaign-natural.png](screenshots/campaign-natural.png) (crafted full-explored F9 save, default view; not natural play) and [campaign-fog-terrain.png](screenshots/campaign-fog-terrain.png) (fresh campaign, terrain through fog).
- [river-faction-map.png](screenshots/river-faction-map.png) — rivers on the campaign faction map overlay.
- [river-start.png](screenshots/river-start.png) — the start locator with the selected power's rivers.
- [river-attack.png](screenshots/river-attack.png) — a river province in the pre-battle dialog.
- [river-battle.png](screenshots/river-battle.png) — a fought battle on a river province, with the campaign site terrain and river band.
- [defensive-prompt.png](screenshots/defensive-prompt.png) — the DEFENSE OF prompt for Lombardy, including the river line.
- [defensive-battle.png](screenshots/defensive-battle.png) — a fought settlement defense with the river band and the player defending.

## 8. Current limits and next steps

- The visual river courses are stylised map data in `map.json` (v1.40.0; no `src/rivers.hpp`); custom maps can define their own river polylines. Channels are baked once at world creation from the map data; river depth is derived and not saved.
- No bridges, ferries, dynamic flow, crossing movement or movement penalties; the river only gives the defence, company and morale modifiers above and the visual battle band. 3D rivers are carved terrain channels (no ribbon geometry) but offer no crossing/flow mechanics.
- A fought battle on a river province adds a blue river band across the centre, but the band is a fixed east-west visual strip, not a crossing rule or the campaign river's course.
- The campaign battle site is a local 64×64 sample of campaign terrain kept on the battle tile's province land (player field attacks at the enemy army tile, field defenses at the player's army tile, province attacks and settlement defenses at the settlement tile; ±10 world units), not a province-wide heightfield; there are no towns, fortifications, objectives or a 3D wall/gate assault.
- Player-fought field battles, province attacks, player-defended settlements and player-defended field armies use the campaign site; AI-vs-AI and auto-resolved attacks do not. Settlement and field defenses have a **DEFENSE OF** prompt when the AI attacks a player settlement or field army; the field prompt shows only the fought-battle river line, and no new field-prompt screenshot was captured. The generic seeded rolling field remains the API/test fallback.
- No river labels on the 2D maps and none in 3D. Rivers are carved terrain channels in v1.42.0 (not ribbons); no bridges, flow simulation or dynamic river terrain.
- At compact layout widths the start locator and campaign faction map omit their `Rivers:` lists (the river lines remain).
- One river name per province; no multi-river provinces or river lengths.
- Rivers are not saved; loading a save with a different scenario uses that scenario's river fields. The battle site is derived at battle start and is not saved either.
- Future: data-driven river paths, bridges/ferries and crossing rules, river-aware battle terrain beyond the visual band, province-wide battlefields, and river labels/tooltips.

## 9. Index

| Section | Link |
|---|---|
| What rivers are | [1](#1-what-rivers-are) |
| Province data and validation | [2](#2-province-data-and-validation) |
| Rules | [3](#3-rules) |
| Interface | [4](#4-interface) |
| Map visuals | [5](#5-map-visuals) |
| Campaign battle sites and river battles | [6](#6-campaign-battle-sites-and-river-battles) |
| Verification and screenshots | [7](#7-verification-and-screenshots) |
| Limits/next steps | [8](#8-current-limits-and-next-steps) |
