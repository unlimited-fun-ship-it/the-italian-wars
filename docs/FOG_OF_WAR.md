# Fog of war

**v1.42.0 current state:** the fog shader no longer mixes unseen land to near-black; **terrain remains visible through the shroud** — unseen cells are dark, desaturated terrain (roughly 72% brightness), remembered cells are lightly desaturated and dimmed (roughly 88%), live cells are normal. The three-state mask values are unchanged (live 1, remembered ~0.51, unseen 0); **unseen towns, labels and armies stay hidden** (only terrain shows through), remembered towns/labels remain dim, live own land is bright; no save/explored/vision-rule change. Terrain is natural height/vegetation colour (ownership no longer repaints the ground); ownership is carried by towns, armies, labels, borders and crests. The fog overlay still receives `vec2 fogMapSize`; the v1.42.0 river channels are carved into the terrain, so their **water/banks show through the shroud as terrain** but carry no labels/models. New screenshot: [campaign-fog-terrain.png](screenshots/campaign-fog-terrain.png) — a **fresh campaign** (not crafted), unseen land shows dark desaturated terrain through the shroud while the own region is bright.

**v1.41.0:** campaign terrain is natural height/vegetation colour; Ownership remains visible through towns, armies, labels, borders (two colours for cross-faction borders) and crests. The fog overlay still dims remembered land and darkens unseen land; its shader receives `vec2 fogMapSize`, and the horizontal selected/ring fix does not change visibility rules. **v1.40.1:** the fog overlay shader now receives `vec2 fogMapSize` (width, height), so non-square maps render correctly; the 25×19 custom map was verified live and the base 160×160 map is unchanged. Explored memory is **dynamic**: `ceil(width×height/8)` bytes, hex-encoded, after `player`. Base 160×160 remains 6,400 hex chars (3,200 bytes); the 25×19 custom map is 475 cells → 60 bytes/120 chars and round-trips (unused high bits ignored). Old saves with the base-size field still work under the base map; malformed/wrong-length fields are explicit errors. A save may also carry optional `map <id> <w> <h> <count> <hash>` after `campaign`; a different map is rejected, while old map-less saves load under the active map. Fog rules themselves are unchanged, but map size/province count now come from map data — see [MAP_DATA.md](MAP_DATA.md).

Fog of war is the player's limited knowledge of Italy. **v1.28.0** added the first slice: player-only live visibility that hid province labels, enemy field-army banners and hidden enemy army details. **v1.35.0** turned it into a real terrain overlay. **v1.36.0 adds explored memory:** the campaign 3D map now shows a **three-state** fog — land the player currently sees is **bright** (live), land seen before but not currently visible is **dim** (remembered), and land never seen is **dark** (unseen). Remembered land keeps dim town models and dim labels; live own provinces stay bright; enemy armies and their details remain live-only and hidden in remembered territory. Live vision still comes only from own province land and living player armies within 6 tiles; AI powers see everything. There is no fog on the 2D faction map, rivers, ownership borders or sea/water.

![v1.36.0 explored-memory overlay loaded from a crafted full-explored save: the French live provinces are bright, remembered land is dim with dim towns and labels, and no enemy armies are shown](screenshots/fog-memory.png)

**v1.42.0 verification:** C++ 3/3, tools 17/17, GUI self-test; `--check-scenario` base 1508 and `small_test`; screenshots captured; no headless visual/shader test. `campaign-fog-terrain.png` is a **fresh campaign** (`sha256 115802f7…`); `campaign-natural.png`/`campaign-skydome.png` are crafted-save captures; no natural-play claim.

**Screenshot caveat:** `fog-memory.png` is a **crafted full-explored save** (the whole land map is remembered) **loaded via F9** — not a natural-play capture. The headless test covers natural memory. See [Verification and screenshots](#8-verification-and-screenshots).

## Table of contents

1. [Vision rules](#1-vision-rules)
2. [Explored memory and the three states](#2-explored-memory-and-the-three-states)
3. [What the player sees](#3-what-the-player-sees)
4. [Terrain mask and rendering](#4-terrain-mask-and-rendering)
5. [Selection, picking and stale selections](#5-selection-picking-and-stale-selections)
6. [What stays visible](#6-what-stays-visible)
7. [AI, saves and battles](#7-ai-saves-and-battles)
8. [Verification and screenshots](#8-verification-and-screenshots)
9. [Limits and next steps](#9-limits-and-next-steps)
10. [Index](#10-index)

## 1. Vision rules

- **API:** `tile_visible_to_faction(world, faction, tile_x, tile_z)`, `province_visible_to_faction(world, faction, province)` and `army_visible_to_faction(world, faction, army)` live in `src/world.hpp`/`src/world.cpp`. The vision radius is `kArmyVisionRadius = 6`.
- **Own land is always visible:** a land tile in a province owned by the faction is visible with no army present.
- **Army vision:** elsewhere, a land tile is visible if and only if a **living** army of that faction (strength > 0) is within Chebyshev distance 6: `abs(army.tile_x - x) <= 6 && abs(army.tile_z - z) <= 6`. This includes the army's own tile and works through the tile grid, including across province borders.
- **Sea is never "visible" to the vision API:** `tile_visible_to_faction` returns false for non-land tiles; only land tiles can be vision sources or targets. For rendering, sea cells are treated as live (white in the mask) so the water shader is unchanged; the sea has no fog overlay (section 4).
- **Province visibility:** a province is visible if the faction owns it or **any** of its tiles is currently visible (`province_visible_to_faction`). A province can therefore be selected from one live border tile while its settlement tile — and its selected ring — remains hidden, even when the settlement is remembered.
- **Army visibility:** `army_visible_to_faction` returns true for a living own army regardless of tile; a living enemy army is visible only when its tile is currently visible; a dead army (strength <= 0) is never visible. The same live-only helper drives the 3D enemy banners and the enemy armies offered by the settlement panel (`army_in_province_for_ui`). Memory never reveals an enemy army.
- **Player-only fog:** only the player is fogged. AI powers still see the whole map, and AI targeting is unchanged. There are no watchtowers, spies or general settlement-vision sources beyond owned province land.
- **Live vision vs memory:** live vision is recomputed from current ownership and living armies; when it ends, visible land becomes **remembered** (if it was ever seen) rather than staying bright or instantly vanishing. Memory only grows; it is not a second vision source and it does not make a tile live. See section 2.

## 2. Explored memory and the three states

- **Memory store:** `World.explored` is a `std::vector<unsigned char>` of `kMapW * kMapH` (160×160) cells, 0 or 1. It is **player-only**: there is one player memory, not a separate map per power. `tile_explored(world, x, z)` reads it; an out-of-range tile or an unexpected vector size returns false.
- **Marking memory:** `refresh_explored(world)` marks every **land** tile currently visible to the player (own provinces plus 6-tile living-army vision) and every **sea** cell as explored. It only ever sets entries to 1 during play; memory never decays or forgets. It is called at `make_world`, after a player army moves, by every action that calls `refresh_faction_totals` (Muster, battles, province captures and other state changes), and by the fog overlay before rebuilding. `serialize_world` also ORs the player's currently live cells into the saved `explored` line, so a save written between actions never loses live cells; `deserialize_world` sets the player and refreshes faction totals and explored against the loaded world. (Sea cells are marked in memory, but the overlay treats sea as live and the water shader is unchanged.)
- **Overlay helper:** `fog_overlay_mask(world, faction)` returns a 160×160 cell map for the client: **2 = live** (currently visible land, and all sea), **1 = remembered** (explored land not currently visible), **0 = unseen** (land never explored). `fog_visibility_mask(world, faction)` stays the v1.35 **live-only** helper (1 = visible land/sea, 0 = unseen land) and remains the subject of the v1.35 tests.
- **No per-frame full scan:** `fog_visibility_state_key(world, faction)` is unchanged and cheap: player faction, every province owner and the faction's own living armies with their tile positions. `update_fog_mask(world)` refreshes memory and rebuilds the 160×160 mask only when that key changes (or the texture is invalid). It calls `refresh_explored` before building the overlay mask, and the order routine also refreshes memory after a move. There is no per-frame scan of all 25,600 tiles.
- **Three visible states:**

| State | Mask | Terrain | Towns/flags | Labels | Enemy armies | Selection |
|---|---|---|---|---|---|---|
| **Live** | 2 (white) | Normal colour | Shown normally | Shown normally | Shown only when currently visible | Live tiles selectable |
| **Remembered** | 1 (grey 130) | Lightly desaturated/dimmed (~88%) | Shown, natural terrain dimmed; towns carry faction colour | Shown, dimmed (unless selected) | Hidden | Not selectable; ring hidden |
| **Unseen** | 0 (black) | Dark desaturated terrain (~72% brightness; terrain visible through the shroud) | Hidden while fog is active | Hidden | Hidden | Not selectable |

- **Remembered is not "last seen":** remembered labels and towns use the **current** settlement names and current ownership (the remembered town is shaded with the current owner's colour). There is no per-tile snapshot of ownership, garrisons or armies; the map remembers only that land was seen.
- **Memory only grows:** once a land tile is explored it remains explored for the rest of that campaign. Leaving it with the scouting army, losing the province or pressing End Turn changes it from live to remembered (if it was seen), never back to unseen. There is no decay/forget timer.
- **Fresh campaign:** a new world starts with only the player's opening live vision remembered; unexplored land is unseen. The v1.35 live-only start is still what a fresh campaign looks like until the player explores.

## 3. What the player sees

- **Terrain (v1.42.0):** live land (own provinces and every tile within 6 of a living player army) keeps natural terrain colour (ownership is not painted on the ground); remembered land is lightly desaturated/dimmed (roughly 88%); unseen land is dark, desaturated terrain (roughly 72% brightness) — **the land is visible through the shroud**, not replaced by near-black. Sea keeps normal water. The generated river channels are part of terrain height/colour, so their banks/water show through fog as terrain; towns, labels and armies remain hidden when unseen.
- **Town models and flags:** a province's 3D town and its flags are drawn when its settlement tile is **live or remembered** while fog is active; a remembered-only town is dimmed (its owner colour is shaded). A town with neither live nor remembered settlement tile is hidden. Remembered town models show the current owner's colour, not the colour at the time it was last seen.
- **Province labels:** a label is drawn when its settlement tile is live or remembered (the label marks the settlement itself). Live labels keep normal styling. **Remembered-only labels are dim** — dimmed border, fill, text and capital marker — and are ranked by a live tier: every live label gets a **+100000 live bonus before** the selected/capital/reachable/province-id rank, so **every live label (even an ordinary one) outranks every remembered label (even a remembered capital or a selected remembered province)**. Remembered labels are still included in placement as known geography. A selected remembered label keeps selected styling (the province is still selectable through a live border tile); the selected **ring** is always live-only (section 5).
- **Selected-province marker:** the amber selected-province ring is drawn only when the **settlement tile** is currently live and the overlay is active. It remains hidden when the settlement is merely remembered, even if the province is selected through a live border tile and its label/town are shown. A selected province still opens in the settlement panel.
- **Enemy field-army banners:** drawn only when `army_visible_to_faction` is true — a living enemy army on a currently visible tile. Living player armies are always drawn; dead armies are not. Remembered territory never shows enemy banners.
- **Enemy armies in the settlement panel:** `army_in_province_for_ui` uses the same live-only `army_visible_to_faction`, so a remembered or partly live enemy province never exposes a hidden enemy army's name, strength, general, traits, companies or siege. Only currently visible enemy armies are listed.
- **Own provinces and armies:** live own provinces remain bright, with normal towns, labels, flags and any enemy army standing there. A living player army's six-tile vision makes land live; own province land is always live.
- **Hidden and remembered tiles and clicks:** picking still requires a **live-visible** tile. Remembered land is not live, so clicking it behaves like other non-visible land: it is a no-op that keeps the current selection. Remembered tiles are not selectable; a province needs at least one live tile to be selected. True misses and sea clear the selection. See section 5.
- **A fresh France start (spring 1508):** Piedmont, Lombardy, Liguria and the Royal Army's six-tile vision are live; the rest of Italy is unseen and dark exactly as in the v1.35 reference screenshot [fog-overlay.png](screenshots/fog-overlay.png) (historical now). As the player explores, those regions become remembered rather than returning to black.
- **Screenshot, v1.36.0:** [fog-memory.png](screenshots/fog-memory.png) is a **crafted full-explored save loaded via F9**, not natural play. Every land tile is remembered; the live French provinces remain bright; the rest of Italy is dim with dim towns and labels, including remembered labels for Verona, Venice, Aquileia, Bologna, Florence, Rome, Naples, Bari and Cosenza; enemy armies and enemy field-army banners are absent; rivers and ownership borders remain visible. The headless memory test covers natural movement and memory growth. The v1.35 live-overlay capture [fog-overlay.png](screenshots/fog-overlay.png) is the live-only historical reference; the v1.28 [fog-campaign.png](screenshots/fog-campaign.png) is the first-slice historical record.
- **Tooltip and hint:** the control hint/tooltip is unchanged; there is no new key, button or fog mode.

## 4. Terrain mask and rendering

The overlay and memory are client-side rendering/state helpers over the headless world; the live vision APIs and rules are unchanged, and the only new saved state is the explored bitmap (section 7).

- **Three-state mask:** `update_fog_mask(world)` in `src/main.cpp` builds a **160×160** image using `fog_overlay_mask`. Land is **white when live (2)**, **grey (130, 130, 130) when remembered (1)** and **black when unseen (0)**; sea is white (2). The image is uploaded as a point-filtered `fog_mask` texture (`TEXTURE_FILTER_POINT`) so cell edges stay crisp.
- **Shader:** the terrain fragment shader has `fogMask` (sampler2D), `fogMapSize` (float, 160) and `fogEnabled` (float). It maps `fragWorld.xz` to `(fragWorld.xz + fogMapSize * 0.5) / fogMapSize`, samples the red channel, and mixes the lit terrain colour toward a dark blue-green (`vec3(0.025, 0.038, 0.042)`) as the value falls to 0. White live land keeps normal colour; grey remembered land is dimmed; black unseen land is dark. The shader is otherwise the same mix — the three states come from the mask values.
- **Sea and water:** sea cells are white/live in the mask and the **water shader is unchanged**. There is no fog overlay on the sea or water surfaces.
- **State key and rebuild:** `fog_visibility_state_key(world, faction)` is unchanged and cheap (player faction + province owners + the faction's own living armies/tiles; no per-frame 25,600-tile scan). `update_fog_mask` refreshes explored memory, builds `fog_overlay_mask` and uploads the texture only when the key changes (or the texture is invalid). F9 loading resets the cached fog hash so a loaded explored memory is drawn immediately. The key and mask helpers are headless-tested; the texture/shader path is client-side.
- **Overlay guard:** the overlay is enabled only when the fog texture is valid and all three shader locations exist (`fog_active`). If a new mask load fails, the previous valid mask is kept because the old texture is not unloaded until the new one has loaded; if there has never been a valid mask, the overlay is off. There is no unbound-sampler path. In the never-valid fallback, the overlay does not dim terrain or apply the town/ring suppression: towns stay drawn and the ring is not suppressed; labels still follow live/remembered and picking is still live-only. This is a load-failure fallback, not a normal game state.
- **Hidden settlements and labels:** with active fog, the campaign render loop draws a town when the settlement tile is live or remembered (dimmed when remembered-only) and skips it when neither. Flags are part of that town drawing. Remembered labels are drawn dimmed; unseen settlement labels stay hidden. Remembered towns and labels do not become clickable or selectable; picking is still live-only (section 5).
- **Ownership and geography:** ownership colours are in the terrain/vertex colours; unseen land is darkened, remembered land is dimmed, and ownership colour is not removed. Rivers and ownership borders are drawn after the terrain, outside the terrain shader, so they remain visible across dark and remembered land as known geography. The 2D faction map is unaffected.
- **Test coverage boundary:** the key, memory and mask helpers are headless-tested; the headless tests do not exercise raylib shader output or texture loading, which are client-side and verified by the manual capture and GUI run (section 8). There is no headless shader-output test.

## 5. Selection, picking and stale selections

- `pick_tile` intersects the terrain ray and is **live-only**: a currently visible land tile is picked and returns its province. Any non-visible land tile — unseen or remembered — sets the hidden-land flag and returns false. A true miss (sky, off-map or sea) returns false without that flag.
- The caller treats non-visible land clicks as a no-op: the settlement panel and selected army stay as they were. A true miss or sea click clears the selection. Clicking remembered land never selects a remembered province or a hidden enemy army.
- **Remembered territory is view-only.** It has labels and towns on the map, but its tiles are not selectable and it cannot be clicked to move or attack. A province needs at least one **currently visible** tile to be selected; a province with only remembered tiles cannot be selected. Remembered tiles are not selectable even though their labels/towns are drawn.
- A province with a live border tile can be selected through that tile and shown in the settlement panel even when its settlement tile is remembered or unseen. Its selected ring is hidden unless the settlement tile is currently live. If the settlement is remembered, its town/label are shown in remembered style (and a selected remembered label keeps selected styling); the panel still shows the selected province.
- Enemy armies and their details stay live-only: a remembered enemy army cannot be selected, attacked or inspected; attack and movement actions still require a currently visible target/province. The overlay, memory and dimming do not change movement, attack or battle rules.
- **Stale selections:** if the selected province or selected army becomes hidden in **live** vision (for example the scouting army leaves or End Turn redistributes vision), the client clears the selected province and selected army rather than keeping a stale panel or selection. Explored memory does not keep a province selected. Own provinces never become hidden in live vision.
- **Destinations and prompts:** selected-army movement, field/province attacks, pre-battle choices, DEFENSE OF prompts and panel actions are otherwise unchanged. Remembered land that is now outside live vision cannot be used as a click target for a move or attack.

## 6. What stays visible

Fog deliberately keeps strategic geography and live UI available while showing the three knowledge states:

- **Rivers and ownership borders** remain visible over dark and remembered land; rivers are now carved into the terrain itself (v1.42.0) and borders are drawn outside the terrain shader.
- **The 2D faction map overlay** (`V`/FACTION MAP) remains fully visible; explored memory is a 3D campaign-map state, not a 2D map mode. See [FACTION_MAPS.md](FACTION_MAPS.md).
- **The sea and water** are untouched (white live mask cells; water shader unchanged).
- **Own provinces** are fully live and bright, including labels, towns/flags and terrain, and any enemy army standing there.
- **Remembered territory** keeps dim terrain, dim remembered towns/flags and dim labels as current-owner/current-name geography; enemy armies and their details remain hidden.
- **Player army banners, HUD, settlement panel, resource displays** and the campaign UI are otherwise unchanged.
- **Battles** use `fogEnabled = 0`; the v1.42.0 skydome applies to the battle sky, but battles are not fogged.
- **Gameplay rules** (movement, construction, recruitment, AI, battles, sieges, saves) are unchanged except for the new explored-memory save line.

## 7. AI, saves and battles

- **AI:** AI powers are not fogged and still see all provinces, armies and targets. There is no AI visibility state, no AI scouting and no change to AI targeting or siege use. There is no AI explored memory.
- **Saves — new explored line:** explore memory is saved in the existing **v8** format as a new optional line after `player` (the writer ORs currently live cells into it, so a save between actions never loses live cells):

  `explored <hex>` (v1.40.0 dynamic; base 160×160 = 6,400 chars / 3,200 bytes; 25×19 = 60 bytes / 120 chars)

  The 160×160 bitmap is bit-packed into 3,200 bytes (25,600 bits) and written as 6,400 lowercase hex characters. Save/load round-trips preserve memory. Visibility itself (`tile_visible_to_faction`, the live mask and key) remains derived; the mask is rebuilt on load, and F9 resets the cached fog hash so the loaded memory is drawn. The save format version stays **v8**. Campaign mismatch checks and other save validation are unaffected.
- **Older saves:** the `explored` line is optional on read **only when absent**. An old save without it derives memory from **the loaded world's current live vision**, not a fresh-start map: deserialization sets `player_faction`, calls `refresh_faction_totals` (which refreshes memory) and then `refresh_explored`, so the loaded capital/army vision is remembered but remote geography seen before the save is not. It cannot replay remembered history from before the save, and memory grows from there.
- **Malformed/duplicate field:** only an absent `explored` line uses old-save derivation. A present-but-empty `explored`, a wrong length, non-hex characters, extra tokens (`explored <hex> junk`) and a duplicate `explored` line are explicit errors. Empty/wrong-length/non-hex/extra tokens use `Save file has a malformed explored-memory field.`; a duplicate uses `Save file has a duplicate explored-memory field.` A malformed or duplicate field does not replace the campaign with a partial load.
- **Memory lifetime:** explored memory is player-only and permanent for the campaign; there is no decay/forget timer. It records only land that has been seen, not the ownership, garrison or armies at the time it was seen: remembered labels/towns use current names and current ownership.
- **Battles:** battlefield terrain is rendered with `fogEnabled = 0`. The fog overlay, memory dimming, towns/labels and selected-ring rules are campaign-map rendering only; battles, auto-resolve, sieges and defense prompts are unchanged. No battle or AI-turn visual capture was added in v1.36.0; battle `fogEnabled = 0` remains code-only/visual.

## 8. Verification and screenshots

- **Visibility tests:** the v1.28 rule tests remain (own capital visible; hidden Spain capital/army; French scouting reveal within 3 tiles; far Papal capital hidden; own tile visible; `army_visible_to_faction` own/far/revealed/dead; sea never visible).
- **Fog overlay state test (C++):** the v1.35 key/mask test remains (160×160 live mask; own capital 1; Spain capital 0; sea 1; moving the French army near Spain changes the key and reveals Spain's settlement tile; ownership/player changes change the key; save/load same key).
- **Fog memory test (C++):** the campaign test now also checks the v1.36 natural-memory path: Spain's settlement tile is not explored and its overlay value is 0; after moving the French army near Spain and refreshing, the tile is explored and its overlay value is 2; after moving the army back and refreshing, the tile is still explored, is no longer live, and its overlay value is **1**; a serialized save contains `explored `; loading it keeps the tile explored with overlay 1 and the same state key; an old save with the explored line removed derives no remembered tile at remote Spain **but does remember the loaded world's live capital**; bare `explored`, wrong-length, non-hex, trailing-junk and duplicate explored fields are rejected. Only an absent line uses old-save derivation.
- **Totals:** **C++ 3/3**, **tools 17/17**, GUI self-test; base 1508, 1512, 1521 and the sample validate. The v1.28 visibility tests and v1.35 overlay state test remain; the new memory assertions are in the campaign test. There is still **no headless shader-output test** (the texture/shader path is client-side); the memory/key/mask helpers are headless, and **label priority is client-side with no headless priority test** (label ranking lives in `src/main.cpp`).
- **Manual 1600×900 check:** a **crafted full-explored save** (whole land map remembered) was **loaded via F9**; the three-state overlay appears as in [fog-memory.png](screenshots/fog-memory.png): own live provinces bright, remembered land dim with dim towns and labels (Verona, Venice, Aquileia, Bologna, Florence, Rome, Naples, Bari, Cosenza among them), enemy armies hidden, rivers/ownership borders visible. **This is not natural play and not a natural-play memory capture**; the headless memory test above covers natural movement and memory growth.
- **Screenshots:** current [fog-memory.png](screenshots/fog-memory.png) (crafted full-explored save loaded via F9). The v1.35 [fog-overlay.png](screenshots/fog-overlay.png) is the live-only historical reference; the v1.28 [fog-campaign.png](screenshots/fog-campaign.png) is the historical first-slice record (normal terrain and visible towns). No natural-play memory capture and no AI-turn/battle capture were made for v1.36.0; battles use `fogEnabled = 0` by code (code-only/visual).
- The debug/load fallback (no valid mask) was not separately re-captured; the normal active-overlay path is the screenshot and the guard remains client-side.

## 9. Limits and next steps

- **Player-only, permanent memory:** one player explored bitmap; no per-faction memory, no decay/forget and no AI visibility state. AI powers still see everything.
- **Last-seen is not stored:** remembered territory shows **current** ownership and settlement names/colours, not the ownership, owner colour or settlement at the time it was last seen; there are no remembered armies, garrisons or sieges.
- **Remembered is not selectable:** remembered tiles are view-only; selection, movement and attacks require currently visible tiles/targets. A province with only remembered tiles cannot be selected, and the selected ring stays hidden when its settlement tile is not currently live even if the province is selected through a live border tile.
- **Enemy armies remain live-only:** hidden in remembered territory and never exposed in the panel or by banners. No watchtowers, spies or extra vision sources; vision is still own province land plus living armies within 6 tiles.
- **Selected label / live tier:** remembered labels are dimmed, but a label for the currently selected province keeps selected styling while its province is selectable through a live border tile; every live label has a +100000 live-tier bonus ahead of selected/capital/reachable/province-id rank, so no remembered label (even a remembered capital or selected remembered province) outranks any live label. The selected ring itself remains live-only. Label ranking is client-side and has no headless priority test.
- **No fog on the 2D faction map, rivers, ownership borders or sea/water:** these remain known/visible; ownership colour is darkened on unseen land and dimmed on remembered land, but borders and rivers stay visible. Memory marks sea cells internally but the overlay treats sea as live and the water shader is unchanged.
- **Memory only grows; no decay/forget:** no memory puzzle management or forgetting. Exploration itself is still only from live vision; entering an area once records it permanently.
- **Save/load:** save format stays v8 with the optional `explored` line. Old saves without it derive memory from the loaded world's current live vision (not a fresh start); present-but-empty, wrong-length, non-hex, extra-token and duplicate explored fields are explicit errors. Only an absent line uses old-save derivation. The full save still requires the active campaign/mod content as before.
- **Rendering limits:** the shader only mixes terrain colour by the sampled mask value; there is no new lighting/weather/night model. The overlay requires a valid mask texture and all shader locations (`fog_active`); a failed load keeps the previous valid mask or falls back to the overlay off, and the fallback is not separately captured. Shader output is not headless-tested.
- **No weather or night:** this slice adds no weather, day/night or seasonal lighting; the overlay is a visibility/knowledge mask only.
- **Next:** variable provinces/map geometry (v1.38.0 settlement UI and v1.37.0 multi-army field battles are in). See [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md), [ROADMAP.md](ROADMAP.md) and [FACTION_MAPS.md](FACTION_MAPS.md).

## 10. Index

| Section | Link |
|---|---|
| Vision rules | [1](#1-vision-rules) |
| Explored memory and the three states | [2](#2-explored-memory-and-the-three-states) |
| What the player sees | [3](#3-what-the-player-sees) |
| Terrain mask and rendering | [4](#4-terrain-mask-and-rendering) |
| Selection, picking and stale selections | [5](#5-selection-picking-and-stale-selections) |
| What stays visible | [6](#6-what-stays-visible) |
| AI, saves and battles | [7](#7-ai-saves-and-battles) |
| Verification and screenshots | [8](#8-verification-and-screenshots) |
| Limits and next steps | [9](#9-limits-and-next-steps) |
| Index | [10](#10-index) |
