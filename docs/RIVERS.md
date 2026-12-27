# Rivers

This batch adds the rivers of Italy as static scenario content, campaign rules and original map art: an optional `river` name per province, +1 defence in auto-resolve, one extra defender company and +4 starting morale in a fought battle, a province-panel line, a pre-battle/siege line, and nine stylised original river courses drawn on the 3D campaign map and as light-blue lines on the start locator and campaign faction map. It also makes player-fought campaign battles use a battlefield sampled from the target province's own land; a river province adds a river band across the centre of that battlefield.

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

Liguria has no river. A province with a river gets +1 defence in auto-resolve; in a fought battle the defending side gets one extra company (10 men, via `default_composition`) and +4 starting morale. This is a small defensive modifier, not a crossing or movement system. Base values live in `assets/data/italy_1508.json`; the built-in fallback scenario and the sample-mod scenario carry the same rivers.

## 2. Province data and validation

The `river` field is optional in each province record of the scenario JSON (`assets/data/italy_1508.json` for the base game, `data/scenario.json` for a mod, or a `--scenario` file). It is a string of at most 32 characters; absent or empty means no river. The parser rejects a non-string or an over-long value with a field-named error (`river must be a string`, `river must be at most 32 characters`), and `iwmod validate-scenario` reports `...river must be a string of at most 32 characters` for invalid data. `tools/scenario.schema.json` now documents the optional `river` property (`maxLength` 32).

Rivers are static scenario content: they load with the scenario, like province names and incomes, and are **not** stored in saves. The save format remains `ITALIAN_WARS_SAVE 8`; loading with the same scenario keeps its rivers. The WIP best-effort save policy is unchanged.

## 3. Rules

- **Auto-resolve:** a river province adds **+1 defence** to `defense_strength`, so player or AI auto-resolved attacks against it face one more point of defence. The AI's attack evaluation uses the same defence strength.
- **Fought 3D battle:** the defender gets **one extra company** (10 men, from `default_composition` with the scenario company shares; with the base shares this is a pike company) and **+4 starting morale**. The +4 is passed as `BattleSetup::defender_site_morale_bonus` and applied separately from the trait/ancillary morale clamp, so it stacks with Command, traits and ancillaries (for example +10 trait/ancillary and +4 site bonus give +14 before the per-unit 0–100 clamp); it applies to a garrison-only defender too. In a player-fought campaign battle a river target also draws a blue river band across the centre of the battlefield (see section 6).
- **Nothing else changes:** the extra company is the only company change; movement and adjacency are unchanged, and there are no bridges, ferries or crossing penalties. The river band in a fought battle is visual only: it does not block or slow movement, add a crossing penalty or change the site heights.
- **Not saved:** the river name is static scenario data; save format v8 is unchanged.

## 4. Interface

- **Province panel:** the Buildings line is appended with `River <name> (+1 def)` when the selected province has a river, after the building levels and any active project. Example: `Buildings: M 0 W 0 B 0  |  River Po (+1 def)`.
- **Pre-battle / siege dialog:** a target province with a river shows `River <name>: +1 defence in auto-resolve; +1 defender company and +4 morale in battle`, both for an ordinary battle and when Walls add the BOMBARD WALLS / BESIEGE options.
- There is no new key or button; river information is passive.

## 5. Map visuals

- **3D campaign map:** nine stylised original courses are defined in `src/rivers.hpp` and drawn by the client (`draw_rivers_3d`) over the terrain as a dark-blue ribbon with a lighter highlight. The Tagliamento course is trimmed to the coast (no sea section). There are no 3D river labels.
- **Start locator:** the same courses are drawn as light-blue lines on the 2D locator map (no river labels). On wide layouts the selected power's panel adds `Rivers: ...`; for example Venice shows Po, Adige, Tagliamento. The 1024×640 compact layout omits this line.
- **Campaign faction map:** the rivers are light-blue lines on the 2D map (no river labels); on wide layouts the legend ends with a wrapped `Rivers:` list naming all nine courses.
- The drawn courses and names are fixed in `src/rivers.hpp`; they do not come from the province `river` field. The rule/text lines and the start-locator list are the scenario-driven parts; the campaign faction-map `Rivers:` list and the drawn lines are the fixed base courses. A scenario that renames or removes a river changes the rule/text lines and the locator list, not the drawn art.

## 6. Campaign battle sites and river battles

- **Campaign terrain as the battlefield:** a player-fought campaign battle now derives its 3D battlefield from the campaign terrain instead of the generic seeded field. `campaign_battle_site(world, target_province)` (`src/world.cpp`/`src/world.hpp`) samples `terrain_height_at` on a 64×64 grid covering ±19 world units around the target province's settlement seed, shrinks any sample that falls in the sea or a neighbouring province back toward the settlement, normalises the heights to the 1.15–3.10 battle range, and passes the grid as `BattleSetup.site_elevation`. The site therefore stays on the target province's own land. All twelve land provinces have a settlement seed and are covered by a unit test, so every land province can host a battle — any land province an army can stand on now has a site.
- **API:** `BattleSetup` gains optional `site_elevation` (a full 65×65 grid) and `site_river`; `make_battle` uses the supplied grid when present and otherwise keeps the seeded rolling field. `Battlefield` stores the river band as `river`, `river_z` (0, the battle-local centre) and `river_half_width` (2.2).
- **River in battle:** when the target province has a river, `site_river` is true and the client draws a blue river band across the centre of the battlefield (`battle_ground_color`). The river also gives the defender one extra company (10 men via `default_composition`) and +4 starting morale through `BattleSetup::defender_site_morale_bonus` (applied outside the trait/ancillary morale clamp), and +1 defence in `defense_strength` (pre-battle display and auto-resolve). The band is visual only: it does not block or slow movement, add a crossing penalty or change the site heights, and it is a straight east-west strip at the centre, not the campaign-map course of that river.
- **Who fights on the site:** only player-fought battles use the campaign site. AI attacks still auto-resolve; there is no defensive-battle prompt yet (the player cannot yet choose to fight when an AI attacks). The generic seeded rolling field remains the fallback for tests/API or any caller that does not supply a site.
- **Still not there:** province-wide battlefields (the site is a local sample around the settlement seed), towns, fortifications, objectives, artillery or a 3D wall/gate assault.

## 7. Verification and screenshots

Verification for this batch is complete: **C++ tests 3/3**, **tool tests 10/10**, GUI self-test OK, parser and validator checks on the base and sample scenario data (scenario schema updated for the optional river field), and manual checks at 1600×900 and 1024×640 of the river start screen, campaign map, faction map, pre-battle dialog and battle site. Review fixes: the 32-character river limit, the extra river defender company, target-province land sampling, the scenario schema/validator, the site morale clamp and the Tagliamento course trimmed to the coast. The C++ tests cover river data/defence/morale, the 64×64 site for all 12 provinces, site terrain/river flags and the site-morale clamp; tool tests cover river type and length validation. No CI or release link is recorded here.

Screenshots:

- [river-map.png](screenshots/river-map.png) — rivers on the 3D campaign map.
- [river-faction-map.png](screenshots/river-faction-map.png) — rivers on the campaign faction map overlay.
- [river-start.png](screenshots/river-start.png) — the start locator with the selected power's rivers.
- [river-attack.png](screenshots/river-attack.png) — a river province in the pre-battle dialog.
- [river-battle.png](screenshots/river-battle.png) — a fought battle on a river province, with the campaign site terrain and river band.

## 8. Current limits and next steps

- The visual river courses are fixed stylised art in `src/rivers.hpp`, not data-driven paths; scenario river fields do not move or add drawn courses.
- No bridges, ferries, crossing movement or movement penalties; the river only gives the defence, company and morale modifiers above and the visual battle band.
- A fought battle on a river province adds a blue river band across the centre, but the band is a fixed east-west visual strip, not a crossing rule or the campaign river's course.
- The campaign battle site is a local 64×64 sample of campaign terrain kept on the target province's own land around its settlement seed (±19 world units), not a province-wide heightfield; there are no towns, fortifications, objectives or a 3D wall/gate assault.
- Only player-fought battles use the campaign site; AI attacks still auto-resolve, and there is no defensive-battle prompt yet. The generic seeded rolling field remains the API/test fallback.
- No river labels on the 2D maps and none in 3D.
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
