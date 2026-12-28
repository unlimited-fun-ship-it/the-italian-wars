# Data-driven maps (v1.42.0)

**v1.42.0** bakes river polylines into the terrain as carved channels (`World.river_depth`; terrain height lowered up to 0.62 units, half-width 1.35 grid cells; depth derived, not saved) and shows terrain through the fog shroud; **v1.40.0** makes the campaign map data; **v1.40.2** removes the last arbitrary loader map-size cap (>100,000 cells); **v1.40.1** hardens it (dynamic validation bounds, map-id rule, strong save hash with a legacy v1.40.0 hash, non-square fog shader, family paging, full river endpoints, patch-relative map refs, map-id start subtitles and exact base camera). A scenario names an optional `"map"` reference; the map directory supplies `map.json`, an elevation grid PNG and a province-grid PNG. The base Italy map is the data set in `assets/data/maps/italy_1508/` (the same 160×160 cells, elevation and province seeds as before), and a small 25×19 nine-province map is shipped as the test/example fixture `tests/data/small_map` + `tests/data/small_test.json`. The old compiled map header and fixed river table are gone: `src/italy_map.hpp` and `src/rivers.hpp` no longer exist, and `src/world.*` carries the active map (`map_id`, `map_hash`, `map_w`, `map_h`, `elevation`, `province`, `rivers`) rather than compile-time constants.

## Table of contents

1. [What changed](#1-what-changed)
2. [Scenario and map references](#2-scenario-and-map-references)
3. [Map files and JSON](#3-map-files-and-json)
4. [PNG grids and validation](#4-png-grids-and-validation)
5. [Hash, save identity and explored memory](#5-hash-save-identity-and-explored-memory)
6. [No caps, one settlement per province](#6-no-caps-one-settlement-per-province)
7. [Start screen pagination and map-scaled 3D](#7-start-screen-pagination-and-map-scaled-3d)
8. [Base Italy map and regeneration](#8-base-italy-map-and-regeneration)
9. [Custom 25×19 fixture and screenshots](#9-custom-2519-fixture-and-screenshots)
10. [Tests, limits and next](#10-tests-limits-and-next)
11. [Index](#11-index)

## 1. What changed

- **Map is scenario data:** the scenario's optional `"map"` field names a map directory (containing `map.json`) or a `map.json` file. Base `1508`, `1512` and `1521` scenarios use `"maps/italy_1508"`; the custom fixture uses `"small_map"`.
- **Grid, provinces, colours, elevation and rivers come from files:** `map.json` defines `width`, `height`, ordered `province_ids`, a palette (one `#RRGGBB` per province), a sea colour, the elevation and province-map PNG paths, and optional rivers. There is no `kMapW`/`kMapH`/`kScenarioProvinceCount`; loading validates the JSON and both PNG grids in the core (`src/content.cpp`, no raylib).
- **Scenario provinces must match the map:** the scenario's `provinces` array must have exactly the map's `province_ids`, in the same order and count, and every province seed must be inside the map. **v1.40.1 bounds:** `capital_province` must be `0..province_count-1` and `starting_provinces` must be `1..province_count` (a 9-province map rejects capital 9; the 14-province `large_test` fixture has one power owning 13). A province's index is its palette position; each province must own at least one cell.
- **Rivers are map data and carved terrain (v1.42.0):** river names and polylines come from `map.json`; the fixed `src/rivers.hpp` course table is gone. Each polyline is Catmull-Rom smoothed and baked once into `World.river_depth` per vertex, lowering terrain height up to 0.62 units and blending banks/water into `terrain_color`; terrain height (labels/towns/picking/movement) includes the channel. `river_depth` is derived data and is **not saved**; 2D rivers are unchanged; there are no bridges. Custom riverless maps are unaffected. **v1.40.1 restored the full endpoints** of all nine base rivers (Po `[78,40]`, Adige `[77,36]`, Reno `[74,48]`, Tagliamento `[94,26]`, Arno `[74,68]`, Tiber `[88,98]`, Volturno `[100,105]`, Ofanto `[126,92]`, Crati `[129,136]`), so “the same nine rivers” is true against the pre-map-data game.
- **No caps:** powers have a minimum of two and **no upper cap**; provinces/settlements have no cap (one settlement per province); map size has no cap; company-type and building-type catalogue counts have no cap (a building still has 1–20 levels). The four-army-per-faction cap, four engine battle archetypes and four base crest textures remain.
- **Save identity:** the v8 save has an optional `map <id> <w> <h> <province_count> <hash>` line after `campaign`; a save made on another map is rejected with a clear error. **v1.40.1:** the new strong hash covers width/height (32-bit), ordered `province_ids` (length-prefixed), palette, sea, rivers (names and float point bit patterns), quantized elevation and 32-bit cell ids; the v1.40.0 weak hash is accepted only as `legacy_hash` for old saves under the same map, and new saves use the strong hash. Older saves without the line load under the active map. The explored bitmap is now dynamic: `ceil(width×height/8)` bytes, hex-encoded (base 160×160 is still 6,400 hex chars; the 25×19 map is 60 bytes/120 chars).
- **UI:** **v1.40.1:** the family overlay paginates 8 powers per page (`[ ]`/Left/Right, 1–8 on the page, footer page x/y; the 9-power fixture shows Rose League on page 2/2) and its title is `THE FAMILY TREES` for non-Italy maps (`THE FAMILY TREES OF ITALY` for `italy_1508`); a custom map's start subtitle uses the map id (e.g. `SMALL MAP, 1508`). Base camera constants are exactly old (min 58, max 245, target 74/54, pan 30, initial distance 164). The fog shader now takes `vec2 fogMapSize` (width, height); the non-square 25×19 map was verified live. The start screen paginates powers four per page (keys 1–4 choose on the page; `[`/`]` or Left/Right page; footer `POWERS a - b of N`); legend/Goal lists show what fits and "+ N more powers"/"and N more". The 3D camera, water/pick extent and town/army/ring markers/label anchors scale with the map (base Italy unchanged; marker scale clamped 0.35–2.5; minimum camera distance 58). The compact dark hourglass End Turn and other v1.38.0/v1.39.0 UI work remain.
- **Screenshots:** `custom-map-powers.png`, `custom-map-powers-page2.png` and new `custom-map-powers-page3.png` (9-power/9-province 25×19 fixture, start pages 1, 2 and 3; refreshed for the `SMALL MAP, 1508` subtitle; page 3 is Rose League alone); the settlement/unit/F1 captures were refreshed for the new crossbow portrait and the compact dark hourglass button. See [section 9](#9-custom-2519-fixture-and-screenshots).

## 2. Scenario and map references

- The scenario's `"map"` is optional. When absent the built-in default map `maps/italy_1508` is loaded. It may be a **directory** containing `map.json` or a **`map.json` file path**.
- Resolution tries the scenario directory, its parent, `cwd/assets/data`, `cwd/../assets/data`, `cwd/../../assets/data`, `cwd` and `cwd/assets`; an absolute path is used directly. A directory reference is resolved to its `map.json`; a missing reference is a clear load error ("map '…' was not found …"), not a blank or fallback map. **v1.40.1:** a map reference supplied by an additive patch resolves relative to the patch file. CTest sets its working directory to `CMAKE_SOURCE_DIR`, so tests pass from the repo root and via `ctest`.
- Fixtures: `tests/data/small_test.json` with `"map": "small_map"` next to it (`tests/data/small_map/map.json`) is 25×19, 9 provinces, 9 powers, with explicit `characters`; `tests/data/large_test.json` + `tests/data/large_map` is 14×6, 14 provinces, 2 powers (Red League owns 13, Blue League 1), covering the dynamic bounds.
- The map reference is scenario/mod content: a mod supplies its own map directory and scenario (or patch selecting a map); there is no separate map registry or map overlay. See [CONTENT_MODDING.md](CONTENT_MODDING.md) and [ADDONS.md](ADDONS.md).

## 3. Map files and JSON

Base layout:

```
assets/data/maps/italy_1508/map.json
assets/data/maps/italy_1508/elevation.png
assets/data/maps/italy_1508/provinces.png
```

`map.json` fields:

| Field | Meaning |
|---|---|
| `id` | Map identity (defaults to the directory name if omitted). Must be 1–64 letters, digits, `_`, `-` or `.`; no spaces, newlines or pipes. Written into the save's `map` line and used as the custom-map start subtitle. |
| `width`, `height` | Grid size in cells (positive integers). There is no arbitrary upper cap (v1.40.2 removed the 100,000-cell limit); only overflow/memory guards and the PNG decoder's practical limits remain. |
| `province_ids` | Ordered non-empty array of unique province ids; index = province index, length = province count. |
| `palette` | Array of `#RRGGBB` colours, exactly one per `province_ids` entry; palette colours must be unique and differ from the sea colour. |
| `sea` | `#RRGGBB` sea colour (defaults to `#000000` if omitted). |
| `elevation` | Path to the elevation PNG, relative to the map directory. |
| `province_map` | Path to the province-grid PNG, relative to the map directory. |
| `rivers` | Optional array of `{ "name": "…", "points": [[x,y], …] }`; river names 1–32 chars; points are numeric `[x,y]` pairs. |

- The loader reads the JSON, validates its header, palette, images and rivers, builds the elevation/province arrays and computes a map hash. **v1.40.1:** the `id` must be 1–64 letters/digits/`_-.` (no spaces/newlines/pipes) and the tools validator checks the same rule. Errors are explicit; examples include missing map, duplicate or empty province ids, a palette length not matching province count, duplicate palette colours, a palette colour equal to sea, wrong PNG dimensions, a pixel that is neither sea nor a palette colour, a province with no cells, or malformed river data.
- `elevation` may be a grayscale PNG; the loader reads it as RGB and uses the red channel as 0–255 elevation, scaled to 0..1. `province_map` pixels must be exactly the sea colour or one palette colour; the matching palette index is the cell's province, and sea cells are `-1`.
- The loader is headless and uses a vendored public-domain `stb_image` with `STB_IMAGE_STATIC`; map PNGs are **data grids**, not hand-painted art. The base elevations and province colours are generated game data, not a surveyed heightfield or a geodetic projection.
- Rivers are polylines from `map.json`; v1.42.0 bakes them into terrain height/colour channels (no ribbon geometry; derived depth not saved). The old fixed river table is removed; the base map still supplies Po, Adige, Tagliamento, Reno, Arno, Tiber, Volturno, Ofanto and Crati with the same stylised courses. See [RIVERS.md](RIVERS.md).

## 4. PNG grids and validation

- **Elevation:** `(width + 1) × (height + 1)` pixels — one more vertex than cells in each axis. Each pixel's gray/red value is 0–255 and becomes `height / 255.0` at that vertex. The base map is 161×161 elevation pixels for its 160×160 cells.
- **Province map:** exactly `width × height` pixels. Every pixel must be the configured sea colour or a palette colour; every province in `province_ids` must own at least one cell. Empty provinces, unknown colours, wrong image sizes, unreadable PNGs and missing files are explicit errors.
- `World.elevation` stores `(map_w+1)*(map_h+1)` floats; `World.province` stores `map_w*map_h` ints (`-1` sea). Terrain height, tile ownership, province adjacency, seeds, paths, labels, water and camera bounds all use these dimensions.
- The scenario's `provinces` array is checked against `province_ids` in order/count; province seeds must be inside the map; ownership/starting-province rules otherwise keep their existing validation. A map with fewer or more provinces than the scenario array fails load with a message naming the map and counts.
- Map loading happens for `--check-scenario` (base, campaign, mod/patch, custom fixture) and for normal runs; the headless tests exercise valid and invalid maps.

## 5. Hash, save identity and explored memory

- **Hash (v1.40.1):** the loader computes a 16-hex-character FNV-1a-style strong hash over width and height as 32-bit values, ordered `province_ids` (each length-prefixed), palette, sea, rivers (length-prefixed names + float point bit patterns), quantized elevation vertices and 32-bit province cell ids. `World.map_hash` holds it; `map.json` does not store it. A province-id change changes the hash (tested). The v1.40.0 weak hash (dimensions, quantized elevation, 8-bit cells only) is computed as `legacy_hash` and accepted **only** for old saves under the same map; new saves use the strong hash.
- **Save line:** new v8 saves write, after the `campaign <id>` line, `map <id> <width> <height> <province_count> <hash>`. On load, if the active map's id, width, height or province count differs, the load fails explicitly; the saved hash must match either the active strong hash or its `legacy_hash` (v1.40.0 saves). A save from the 25×19 fixture therefore cannot load under base Italy, and vice versa. Old map-less saves load under the active map.
- **Older saves:** a save without the `map` line (old v8 and earlier) is accepted under the active map; it takes the active map's dimensions and hash. The campaign line check still applies.
- **Explored memory:** `World.explored` is `width × height` bytes. Saves write `ceil(width*height/8)` bytes as lowercase hex after `explored `; the base 160×160 map remains 6,400 hex chars. The 25×19 map has 475 cells → 60 bytes → 120 hex chars (the extra unused bits in the last byte are ignored), and it round-trips. Old saves with the base-size explored line still load under the base map; a malformed/incorrect-length field is an explicit error. Memory remains player-only, permanent and independent of map size. See [FOG_OF_WAR.md](FOG_OF_WAR.md).
- No other save field changed; campaign identity, characters, armies, provinces, buildings, rosters and traits keep the existing v8 format. `iwmod inspect-save` / save tools should be read with these lines in mind.

## 6. No caps, one settlement per province

- **Powers:** minimum 2, **no upper cap**; each power still needs a unique id, a capital it owns, `starting_provinces` matching its owned count, and valid character references. **v1.40.1:** `capital_province` is validated `0..province_count-1` and `starting_provinces` `1..province_count`; the 14-province `large_test` fixture (one power owns 13) and an out-of-range 9-province capital are tested. The start screen paginates: four cards per page, keys 1–4 choose on the current page, `[`/`]` or Left/Right page, `POWERS a - b of N` shows the range; a 9-power fixture has three pages. The legend shows as many rows as fit and then "+ N more powers"; the Goal line lists up to six rival capitals and then "and N more". The base four- and five-power layouts remain.
- **Provinces/settlements:** no cap; count = the map's `province_ids`. One settlement per province (a province has one `settlement` name, seed and owner), and one army per tile remains. The scenario must supply one province record per map province, in order.
- **Map size:** no arbitrary cap (v1.40.2 removed the 100,000-cell rejection); rectangular grids of any positive width/height work subject only to overflow/memory guards and the PNG decoder's practical limits. The 25×19 fixture is the compact test; base Italy stays 160×160. Camera distance/bounds, pan, water plane, picking, town/army/ring marker scales and label anchors derive from `map_w`/`map_h`; the marker scale is `clamp(max(map_w,map_h)/160, 0.35, 2.5)`, the minimum camera distance is 58, and the base map's look is unchanged.
- **Catalogue counts:** company types and building types have no count cap (any number); per-building max level is still 20. Army strength cap 14, four living armies per faction, four engine battle archetypes and four base crest textures remain. The four crest slots are position-based; powers beyond four use the monogram/colour fallback. See [POWERS.md](POWERS.md), [UNITS.md](UNITS.md), [CONSTRUCTION.md](CONSTRUCTION.md) and [CONTENT_MODDING.md](CONTENT_MODDING.md).
- **Limits:** one settlement per province; rectangular grid (no hex/irregular topology); maps are scenario-relative/data-path content, not a separate registry, pack or overlay; tools validate map JSON/province ids, while PNG geometry validation is engine-side (C++). Building descriptions appear only in the settlement card tooltip; unit art is public-domain archetype art, not per-unit-id; 3D remains procedural/low-poly.

## 7. Start screen pagination and map-scaled 3D

- **Powers page:** the start screen lays out up to four power cards per page. **v1.40.1:** a custom map's subtitle is the map id uppercased (e.g. `SMALL MAP, 1508`; base `ITALY, <year>`), and **family trees page 8 powers per page** (`[ ]`/Left/Right, 1–8 on the page, footer page x/y; the 9-power fixture's page 2/2 is Rose League) with title `THE FAMILY TREES` on non-Italy maps (`THE FAMILY TREES OF ITALY` on the base map). Keys **1–4** choose among the current page's cards; **`[` / `]`** or **Left / Right** page; **Enter** begins; **Esc** quits; mouse clicks work. The footer reads `1 - 4 choose on this page   |   [ ] or Left / Right page   |   Enter begin   |   Esc quit   |   M mute   |   W more works   -   original game, original assets   v1.40.0`, and the pager reads `POWERS a - b of N   [ ] or Left / Right to page`. A 9-power fixture is three pages (1–4, 5–8, 9).
- **Legend/Goal:** "Where the powers stand"/legend uses the active map's provinces and powers; when the power list does not fit it shows the rows that fit and **"+ N more powers"**; the Goal line shows the first six rival capitals then **"and N more"**. Base four/five-power pages still show all rows. These are display limits, not data limits.
- **3D:** camera bounds, min distance (58), initial distance, pan/zoom, water plane, picking and tile visibility use the map dimensions; **v1.40.1:** base camera constants are exactly the old values (min 58, max 245, target limits 74/54, pan 30, initial distance 164), and the fog shader receives a `vec2 fogMapSize` (width, height); the non-square 25×19 map was verified live. The rest of the scaling: town/army/ring marker sizes and label anchors use `map_marker_scale`. The base 160×160 map keeps its old camera/marker appearance; the 25×19 fixture is readable at the same window sizes. From v1.41.0 the campaign 3D look uses natural terrain colours (ownership no longer repaints terrain), two-colour cross-faction borders, flat river ribbons, a fixed sun with projected town/army shadows and horizontal highlight rings; camera constants remain exact for the base (min 58, max 245, target 74×54, pan 30, initial distance 164), and the fog shader takes `vec2` map size. See [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md), [RIVERS.md](RIVERS.md) and [DESIGN.md](DESIGN.md).
- **Screenshots:** `custom-map-powers.png` (page 1, powers 1–4) and `custom-map-powers-page2.png` (page 2, powers 5–8, with the pager and `+ more` legend); both are the 25×19 / 9-province / 9-power fixture. They are start-screen captures, not campaign play; no natural-play capture. The `custom map` is a test fixture, not shipped as a playable campaign.

## 8. Base Italy map and regeneration

- The base map data in `assets/data/maps/italy_1508/` was generated from the old `kItaly` arrays (same 160×160 cells, elevation, province assignment and seeds). The 1508/1512/1521 scenarios now reference `"maps/italy_1508"`; their province records and seeds are unchanged.
- `tools/build_italy_map.py` now writes `map.json`, `elevation.png` and `provinces.png` instead of a C++ header. It is development-only and downloads the public-domain Natural Earth coastline (Italy's mainland polygon); relief, province assignment and river courses are original stylised game data. Requirements: Python 3.10+, numpy, scipy, shapely, Pillow (see the script; development-only, not a runtime/build dependency).
- The map PNGs are data grids (grayscale elevation vertices and palette-coloured province cells), not procedural art assets and not hand-painted maps. The base map's visual look comes from the client shading the elevation/province data; the old `src/italy_map.hpp`/`src/rivers.hpp` source files are gone.
- See [DATA_SOURCES.md](DATA_SOURCES.md), [ART.md](ART.md) and [RIVERS.md](RIVERS.md) for provenance and the river/terrain relationship.

## 9. Custom 25×19 fixture and screenshots

- **Fixture:** `tests/data/small_test.json` + `tests/data/small_map/{map.json,elevation.png,provinces.png}`. It is a 25×19 grid with 9 provinces (`p0`…`p8`), 9 powers (Red, Green, Blue, Gold, Violet, Teal, Orange, Grey, Rose Leagues), 9 explicit characters, one province each, starting strength 3, treasury 100, a `Test` river, and no power cap. It is a test/example, not a shipped campaign.
- **Screenshots:** [custom-map-powers.png](screenshots/custom-map-powers.png) shows start page 1 of 3 (Red/Green/Blue/Gold; `POWERS 1 - 4 of 9`; legend 9 rows; goal `hold Town 1, … Town 6 and 2 more`; `1 - 4 choose on this page`). [custom-map-powers-page2.png](screenshots/custom-map-powers-page2.png) is the next page (Violet/Teal/Orange/Grey; `POWERS 5 - 8 of 9`). **New in v1.40.1:** [custom-map-powers-page3.png](screenshots/custom-map-powers-page3.png) is page 3 of 3 (Rose League alone; `POWERS 9 - 9 of 9`); the pages were refreshed for the `SMALL MAP, 1508` subtitle. **No family page-2 screenshot was captured**; do not imply one exists. The 25×19 map is also the headless custom-map fixture (save/load, hash mismatch, old map-less save, missing map, explored round-trip).
- **No natural-play capture:** both are start-screen captures of the test fixture. No headless UI test; no AI-turn/battle capture; crafted-save caveat for the building/repair screenshots remains. The 1024×640 check from v1.38.0 still stands (not re-captured here; no committed 1024 custom-map screenshot).

## 10. Tests, limits and next

**Verification (v1.40.1):** **C++ 3/3**, **tools 17/17**, GUI self-test; `--check-scenario` validates base 1508, 1512, 1521, `small_test` and `large_test`. **v1.40.1 C++ cases:** 14-province `large_test` load and save (13 starting provinces), out-of-range capital rejection on the 9-province map, map-id validation, province-id hash change, patch-supplied map resolution, legacy-hash acceptance; the earlier cases still pass: the 25×19 fixture (9 provinces, 26×20 elevation vertices), round-trip its save (map line `map small_map 25 19 9 <hash>` and 475-cell explored bitmap), reject a save with a different map hash, accept an old save without the map line under the active map, reject a missing map file, and keep the base tests passing. The tools tests add custom-map/no-cap validation. Manual Xvfb: base map renders from data; custom 25×19 start pages, campaign start/loading, non-square fog shader, camera and markers; family page 2/2 on the 9-power fixture (no family screenshot); new crossbow portrait, compact hourglass, refreshed settlement/unit/F1 screenshots. No headless UI tests; no natural-play capture; 1024×640 live check from the earlier UI batch.

**Limits:** one settlement per province; rectangular grid; no separate map registry/pack/overlay (a mod supplies maps via scenario-relative/data paths); no arbitrary map-size cap (v1.40.2; practical PNG/memory limits only); no tool-side PNG geometry validation (the engine validates it); base four crest art only; no per-unit-id art; no photorealistic 3D; four-army cap per faction; per-building max level 20; battle sites remain local 64×64 samples (not province-wide). Powers have no upper cap; provinces/settlements/map size and company/building counts have no arbitrary caps — the loader's former 100,000-cell dimension sanity cap was removed in v1.40.2, leaving only address-space/overflow guards and memory/PNG-decoder limits.

**v1.41.0 verification:** C++ 3/3 (including the adjacent-region movement test), tools 17/17, GUI self-test; `--check-scenario` base 1508, 1512, 1521, `small_test`, `large_test`. `campaign-natural.png` is a crafted full-explored F9 save (not natural play); screenshots refreshed; no headless visual/shader tests. **v1.42.0:** C++ 3/3, tools 17/17, GUI; `--check-scenario` base 1508 and `small_test`; terrain-through-fog, carved river channels and skydome screenshots (fresh `campaign-fog-terrain.png`; crafted `campaign-natural.png`/`campaign-skydome.png`); REX not inspected; no headless visual/shader tests.

**v1.40.1 limits:** unchanged (rectangular grid, one settlement per province, no registry/overlay/pack, engine-side PNG validation, base four crest art, no per-unit-id art, no photoreal 3D, army cap 4, per-building max 20, battle site 64×64); map hashes are engine-computed and old v1.40.0 saves are accepted only under the same map via `legacy_hash`; no family page-2 screenshot.

**Next:** further battle/campaign depth, more content, and the remaining limits in [ROADMAP.md](ROADMAP.md). See also [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md), [POWERS.md](POWERS.md), [CAMPAIGNS.md](CAMPAIGNS.md), [CONTENT_MODDING.md](CONTENT_MODDING.md), [FOG_OF_WAR.md](FOG_OF_WAR.md), [UNIT_ART.md](UNIT_ART.md) and [SETTLEMENT_UI.md](SETTLEMENT_UI.md).

## 11. Index

| Section | Link |
|---|---|
| What changed | [1](#1-what-changed) |
| Scenario and map references | [2](#2-scenario-and-map-references) |
| Map files and JSON | [3](#3-map-files-and-json) |
| PNG grids and validation | [4](#4-png-grids-and-validation) |
| Hash, save identity and explored memory | [5](#5-hash-save-identity-and-explored-memory) |
| No caps, one settlement per province | [6](#6-no-caps-one-settlement-per-province) |
| Start screen pagination and map-scaled 3D | [7](#7-start-screen-pagination-and-map-scaled-3d) |
| Base Italy map and regeneration | [8](#8-base-italy-map-and-regeneration) |
| Custom 25×19 fixture and screenshots | [9](#9-custom-2519-fixture-and-screenshots) |
| Tests, limits and next | [10](#10-tests-limits-and-next) |
