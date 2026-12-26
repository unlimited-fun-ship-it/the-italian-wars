# Siltcrown — Design & Release 1 plan

*Working title. A 3D grand-strategy game inspired by the classic Total War formula, built from scratch in C++20 + raylib.*

## 1. The pitch

A turn-based campaign on a real 3D map, where armies you can see and recognise become real-time 3D battles. Low-poly, painterly, legible; readable at a glance, with enough simulation under it that flanking, morale, terrain and army composition matter.

Siltcrown is original. It is **not** a Total War remaster, mod, reimplementation or asset kit. No Total War engine code, data, maps, UI, models, audio, names or icons are used. No reverse engineering is done for this project.

## 2. Pillars

1. **The 3D campaign map is the game, from day one.** Not a 2D placeholder with a 3D battle bolted on. Terrain, provinces, settlements, roads/rivers, borders and armies are 3D from the first playable build.
2. **Battles emerge from formations, morale and the ground.** Low-poly soldiers in blocks, not single health bars. Flanks, charges, spears, missile fire and routs are the vocabulary.
3. **Readable over ornate.** Strong silhouettes, faction colour, clear province borders, big legible labels and a small number of well-chosen numbers.
4. **Everything is ours.** Code, world, names, writing, models, textures, UI and audio are original or compatible CC0. Permissive libraries only.
5. **Free/gratis and source-available.** CC BY-NC-SA 4.0 + source availability; no sales, fees, paywalls or ad-gating.

## 3. The world

**The Silt Sea** is an inland sea ringed by a broken continent. The game takes place in the age after a river empire that held the whole shore collapsed. Four successor powers now divide the ring.

| Faction | Capital | Colour | Identity | Battle character (target) |
|---|---|---|---|---|
| **Reed Court** | Ninnu (north) | teal | Old river kingdom; levees, priests, scribes, long memory | Good archers and levy spears; cheap, steady, numerous |
| **Bronze Host** | Tarkhun (east) | ochre | Mountain city-states; bronze-clad professionals | Best heavy infantry and chariots; slower, expensive |
| **Wind Confederacy** | Ordu (south) | rust | Horse clans of the southern steppe | Horse archers, lancers; mobility and harassment |
| **Salt League** | Veyr (west) | blue | Harbour league of merchants and mercenaries | Marines, crossbows, hired swords; adaptable, no depth |

Twelve provinces (three per faction):

- **Reed Court:** Ninnu (capital), Ammur, Sillu
- **Bronze Host:** Tarkhun (capital), Urzah, Kheled
- **Wind Confederacy:** Ordu (capital), Temur, Kharun
- **Salt League:** Veyr (capital), Ostra, Pelag

The map is generated from a deterministic heightfield: a ring continent, a central inland sea, an outer ocean, provinces from seed points, mountains from ridged noise. The current 12 provinces and four factions are placeholders in shape, not final content; the shape is deliberately small enough to finish.

Tone: late Bronze / early Iron Age, grounded, low fantasy. No elves, no wizards, no Total War iconography. Names and material culture are invented.

## 4. Campaign loop (Release 1 target)

- Turn-based, four seasons per year. Each faction takes a turn.
- Each province has an owner, income, garrison, settlement tier and terrain type.
- Armies are visible pieces on the 3D map. Move them along a road/terrain path; entering an enemy province attacks it.
- Attacking can be resolved by a real 3D battle or auto-resolved with the same simulation.
- Battle result returns casualties, survivors, ownership and loot to the campaign.
- Recruit units in owned provinces; pay upkeep; collect income at the turn boundary.
- One AI opponent (or four factions with simple AI) that can move, recruit and attack.
- Win by taking the enemy capitals or by holding the most provinces at a fixed horizon.
- Save/load at any time.

Cut for Release 1: naval battles, diplomacy, characters/dynasties, agents, siege battles, campaign map construction, multiplayer, mod browser. Sieges may be represented as stronger garrisons or auto-resolve.

## 5. 3D campaign map

Current implementation (v0.1.0):

- **Heightfield:** 160 × 112 cells, 161 × 113 vertex heightfield. A ring continent with an inland sea and outer ocean.
- **Terrain mesh:** per-cell quads with vertex colour, computed normals and a custom lit/fogged shader. Terrain colour combines biome, height and ownership; ownership is readable without opening a panel.
- **Water:** large low-poly plane, custom shader with slow wave shimmer, alpha and fresnel, plus fog.
- **Provinces:** twelve Voronoi-like districts from seed points around the ring. Each has a name, owner, income, garrison and a capital flag.
- **Borders:** per-cell edge lines; the selected province gets a thicker amber outline.
- **Settlements:** low-poly 3D towns built from stone drums, keeps, towers and faction banners; capitals are larger and ringed.
- **Armies:** visible 3D banners/pawns at each capital, with an army name and strength carried in the UI.
- **Camera:** orbit (RMB drag), zoom (wheel), pan (WASD/arrows). Clamped so it stays over the map.
- **Picking:** screen-ray vs. terrain heightfield; click a province to inspect.
- **UI:** top bar with title/faction, treasury/turn, season/year, provinces owned; bottom-left province card; End Turn button; toast messages; controls hint.
- **Seasonal turn:** End Turn collects faction income, advances season and year, updates the UI. There is no AI turn yet; the loop is currently a scaffold.

Release 1 additions to the map:

- Roads and rivers as 3D/ribbon layers (readability and movement).
- Army movement paths, reachable-area highlight, move ranges, enter/attack orders.
- 3D terrain for battle maps generated from the campaign location (or from a shared battle-map generator), with height and obstacles affecting combat.
- Fog of war / line of sight (if it stays legible; not at the cost of the map).
- Camera presets and minimap.
- Data files for scenarios, factions, provinces and units; a small editor or at least scripted map generation.

## 6. Battle loop (Release 1 target)

One 3D battlefield per encounter, generated from campaign data plus a seed.

- **Units:** low-poly soldiers in regiments. Four starting types: spear infantry, sword infantry, archers, cavalry. Regiments have strength, morale, fatigue and formation.
- **Deployment:** drag units inside a deployment zone before the battle; start when ready.
- **Orders:** select by click/drag box; move, attack, hold, formation (line/block/wedge), fire at will; right-drag to lay a line.
- **Combat:** per-soldier or per-regiment resolution, flanking and rear bonuses, spears vs. cavalry, charge impact, archery with limited ammunition, morale shocks, rout and rally. Enemy AI at least holds a line and reacts to flanking.
- **3D presentation:** low-poly individual soldiers (instanced), simple animation, dust/blood/death marks, terrain and banners.
- **Camera:** orbit, zoom, pitch, edge pan; unit cards and strength/morale bars.
- **Auto-resolve:** the same combat model abstracted to a fast simulation; odds shown before committing.
- **Aftermath:** survivors, casualties, capture of the province, return to the campaign map.

The first battle vertical slice will be one map, two factions, one unit type each, then expand. The campaign-battle handoff will be implemented early so the loop is testable before all content exists.

## 7. Architecture

```
src/
  world.hpp/.cpp      Deterministic campaign model + procedural map (no raylib)
  main.cpp            raylib client: rendering, camera, input, UI
                    (to be split into render/, ui/, campaign/, battle/ as it grows)
tests/                Headless tests for simulation and map generation
assets/               Original art/audio + third-party fonts
data/                 Scenario/faction/province/unit data (planned)
docs/                 Design, inspiration, screenshots
```

- C++20, CMake ≥ 3.20, raylib 5.5 fetched by CMake, GCC 13 / Clang.
- **Simulation is separate from rendering.** `world` has no raylib dependency and can be tested headless. Battle simulation will follow the same rule, then be sampled by the renderer.
- **Determinism:** map generation uses seeded value noise; no `rand()` in simulation. Turn and battle logic will use explicit seeds.
- **Data-driven:** current factions/provinces are generated in C++ to settle the feel quickly. Before Release 1, move them into data files so scenarios and later mods are possible.
- **Original assets only:** procedural geometry first; CC0/original models and textures later. Third-party libraries must be MIT/BSD/Apache/zlib-compatible. No GPL/CC BY-SA content, no Total War assets.
- **Audio:** procedural or original/CC0; not in v0.1.0.

## 8. Release 1 definition

A build that a stranger can download, run on Linux, and play a complete small campaign:

1. 3D campaign map from the first screen, with at least 4 factions and 12 provinces.
2. Move armies, take provinces, recruit, manage income, end turns; visible opponent.
3. At least one 3D battle type with formations, morale, flanking and retreat/rout; auto-resolve exists.
4. Campaign ↔ battle result loop works; win and lose states exist.
5. Save/load.
6. Original assets; no Total War content; licence and source available; a clean build from the README.

## 9. Current limitations

- No army movement, no AI, no battles, no save/load, no audio, no recruitment.
- Faction/province data is hardcoded in `world.cpp`; no data files yet.
- Map is procedurally generated and deliberately stylised; it is not yet a hand-authored campaign.
- Army markers are display-only; only the End Turn loop is interactive.
- The UI is a single-screen prototype; no accessibility/localisation layer yet.
- Only Linux is tested; Windows/macOS builds are future work.

## 10. Licence

Code, world, writing, art and audio: **CC BY-NC-SA 4.0 + source-availability requirement**. Third-party components keep their own licenses. See `LICENSE` and `THIRD_PARTY_NOTICES.md`.
