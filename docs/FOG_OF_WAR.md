# Fog of war

v1.28.0 added the first fog-of-war slice: player-only live visibility that hid province labels, enemy field-army banners and hidden enemy army details. **v1.35.0 deepens it into a real fog overlay:** unseen land is darkened by a terrain shader mask, and 3D settlement models (towns and their flags) are no longer drawn unless their settlement tile is visible. Visible land, the player's own provinces, the area around a living player army and the sea keep their normal colour; rivers, ownership borders and the fully visible 2D faction map remain known geography. AI still sees everything; vision is live with no explored memory.

![The French start in v1.35.0: Piedmont, Lombardy and Liguria plus the army's vision are bright; the rest of Italy is dark with no hidden labels, settlements or armies; rivers and ownership borders remain visible](screenshots/fog-overlay.png)

## Table of contents

1. [Vision rules](#1-vision-rules)
2. [What the player sees](#2-what-the-player-sees)
3. [Terrain fog mask and rendering](#3-terrain-fog-mask-and-rendering)
4. [Selection, picking and stale selections](#4-selection-picking-and-stale-selections)
5. [What stays visible](#5-what-stays-visible)
6. [AI, saves and battles](#6-ai-saves-and-battles)
7. [Verification and screenshots](#7-verification-and-screenshots)
8. [Limits and next steps](#8-limits-and-next-steps)
9. [Index](#9-index)

## 1. Vision rules

- **API:** `tile_visible_to_faction(world, faction, tile_x, tile_z)`, `province_visible_to_faction(world, faction, province)` and `army_visible_to_faction(world, faction, army)` live in `src/world.hpp`/`src/world.cpp`. The vision radius is `kArmyVisionRadius = 6`.
- **Own land is always visible:** a land tile in a province owned by the faction is visible with no army present.
- **Army vision:** elsewhere, a land tile is visible if and only if a **living** army of that faction (strength > 0) is within Chebyshev distance 6: `abs(army.tile_x - x) <= 6 && abs(army.tile_z - z) <= 6`. This includes the army's own tile and works through the tile grid, including across province borders.
- **Sea is never "visible" to the vision API:** `tile_visible_to_faction` returns false for non-land tiles; only land tiles can be vision sources or targets. For rendering, sea cells are written as visible (white) in the fog mask so the water shader is unchanged; the sea has no fog overlay (section 3).
- **Province visibility:** a province is visible if the faction owns it or **any** of its tiles is visible (`province_visible_to_faction`). A province can therefore be visible from one revealed border tile while its settlement tile — and hence its label and town model — remains hidden.
- **Army visibility:** `army_visible_to_faction` returns true for a living own army regardless of tile; a living enemy army is visible only when its tile is visible to the faction; a dead army (strength <= 0) is never visible. The same helper drives the 3D enemy banners and the enemy armies offered by the province panel (`army_in_province_for_ui`).
- **Player-only fog:** only the player is fogged. AI powers still see the whole map, and AI targeting is unchanged. There are no watchtowers, spies or general settlement-vision sources beyond owned province land.
- **Live vision, no memory:** there is no explored-history memory. Vision is recomputed from current ownership and living armies, so an area becomes dark again immediately when the scouting army leaves or is destroyed and the province is not owned. End Turn recomputes it from the new positions.

## 2. What the player sees

- **Terrain overlay (v1.35.0):** land the player cannot see is darkened to a dark blue-green by the terrain fragment shader. Visible land — own provinces and every tile within 6 of a living player army — keeps its normal terrain, ownership and settlement colours. See section 3 for the mask and shader.
- **Hidden settlement models (v1.35.0):** a province's 3D town model and its flag are drawn only when the **settlement tile itself** is visible (`tile_visible_to_faction` at `settlement_tile_x/z`) and fog is active. This is the same rule as the province label and selected ring. An unseen province therefore has no town model and no flag; a province can still be selected and panelled through a visible border tile while its settlement/town is hidden.
- **Selected-province marker:** with an active fog overlay, the amber selected-province ring is drawn only when the **settlement tile** is visible. A province selected through a visible border tile still opens in the province panel, but its selected ring, label and town model stay hidden until the settlement tile is seen; the ring cannot reveal where the hidden settlement is. When fog is inactive (no valid mask), the ring is drawn normally.
- **Province labels mark the settlement:** a province label is drawn only when the settlement tile itself is visible, not merely because some other tile of the province is visible. Own-province labels are always present because own land is always visible. The v1.35 France start shows `TURIN`, `MILAN` and `GENOA`; the central/southern labels are hidden.
- **Enemy field-army banners:** an enemy army banner is drawn only when `army_visible_to_faction` is true — that is, when the living enemy army stands on a visible tile. Living player armies are always drawn; dead armies are not. Hidden enemy banners are absent from the dark map as before.
- **Enemy armies in the province panel:** `army_in_province_for_ui` uses `army_visible_to_faction`, so a partially visible enemy province never exposes a hidden enemy army's name, strength, general, traits, companies or siege. Living own armies are always listed; an enemy army is listed only when its tile is visible and the army is alive.
- **Hidden tiles and clicks:** `pick_tile` distinguishes a **hidden-land hit** from a true miss. Clicking unseen land is a no-op: it keeps the current province/army selection instead of clearing it. True misses and sea still clear the selection. Hidden tiles cannot be selected; a province with at least one visible tile (for example a visible border tile) can be selected and panelled even while its settlement label and town model are hidden. A province with no visible tile at all cannot be selected.
- **Own provinces:** fully visible, including terrain, labels, town models/flags and any enemy army standing there. A living player army's six-tile vision reveals land (and its settlements/towns) even outside owned provinces.
- **Starting example (France, spring 1508):** Piedmont, Lombardy and Liguria are bright; the Royal Army's vision is bright as well. Central and southern Italy are dark: no Verona, Venice, Bologna, Florence, Rome, Naples, Bari or Cosenza labels, no town models for those provinces and no non-player field-army banners. Rivers and ownership borders remain visible across the dark land. The screenshot above is [fog-overlay.png](screenshots/fog-overlay.png). The earlier v1.28 first-slice capture [fog-campaign.png](screenshots/fog-campaign.png), which still showed towns and normal terrain, is retained as the historical first-slice record.
- **Tooltip and hint:** the control hint/tooltip is unchanged; there is no new key, button or fog mode.

## 3. Terrain fog mask and rendering

The overlay is client-side rendering; the headless world model is unchanged.

- **Mask:** `update_fog_mask(world)` in `src/main.cpp` builds a **160×160** visibility image over the campaign grid. Land cells are **white when visible and black when unseen**; sea cells are white so the water shader is unaffected. The image is uploaded as a point-filtered `fog_mask` texture (`TEXTURE_FILTER_POINT`) to avoid blurring the cell boundary.
- **Shader:** the terrain fragment shader has three new uniforms: `fogMask` (sampler2D), `fogMapSize` (float, 160) and `fogEnabled` (float). It maps the fragment's world XZ to the mask (`(fragWorld.xz + fogMapSize * 0.5) / fogMapSize`, clamped), reads the red channel (`visible`), and mixes the lit terrain colour toward a dark blue-green (`vec3(0.025, 0.038, 0.042)`) as `visible` goes to 0. Visible land therefore keeps the normal terrain/ownership look; unseen land is dark but not removed from the map.
- **Sea and water:** the mask's sea cells are white and the **water shader is unchanged**, so there is no fog overlay on the sea or water surfaces.
- **Cheap state key:** `fog_visibility_state_key(world, faction)` in `src/world.cpp` mixes the player faction, every province owner and the faction's own **living** armies with their tile positions. It is cheap and deliberately avoids scanning all 25,600 land tiles every frame. It changes when an army moves or dies, a province changes owner, or the player faction changes; a save/load round-trip of the same state derives the same key. The mask is rebuilt only when this key changes (or no valid texture is loaded); there is no per-frame 25,600-tile visibility scan.
- **CPU mask helper:** on a key change, `fog_visibility_mask(world, faction)` builds the **160×160** mask (1 = visible land or sea, 0 = unseen land) and the client uploads it as the point-filtered `fog_mask` texture. The key and mask helpers are headless-testable (and are tested); the texture load/shader output remain client-side. The mask is **derived, not saved**.
- **Overlay guard:** the overlay is enabled only when the fog texture is valid **and** all three shader locations exist (`fog_active`). If a new mask load fails, the previous valid mask (if any) is kept, because the old texture is not unloaded until the new one has loaded; if there has never been a valid mask, the overlay is off and **towns stay drawn** instead of being skipped. The terrain shader never samples an unbound fog sampler.
- **Hidden settlements:** separately from the mask, the campaign render loop skips `draw_town` when fog is active and the settlement tile is not visible (the label/selected-ring rule). Town flags are part of that town/flag drawing and disappear with it. With no active fog (mask never valid), towns are drawn normally. Hidden towns do not become clickable or selectable through the town; the tile-picking rules are unchanged (section 4).
- **Ownership and geography:** ownership colours are still in the terrain/vertex colours and are darkened by the overlay rather than removed. Rivers and ownership borders are drawn after the terrain, outside the terrain shader, so they remain visible across dark land as known geography. The 2D faction map is unaffected.
- **Battles:** the battle renderer calls the shared shader update with the default `fog_of_war = false`, so `fogEnabled = 0`; battlefield terrain has no fog overlay. Battles are unchanged visually and in rules. The mask/overlay is only active on the campaign 3D map.
- **Test coverage boundary:** the key and CPU mask helpers are headless-tested; the headless tests do not exercise raylib shader output or texture loading, which are client-side and verified by the manual capture and GUI run (section 7). There is no headless shader-output test.

## 4. Selection, picking and stale selections

- `pick_tile` intersects the terrain ray. A visible land tile is picked and returns its province. A land tile the player cannot see sets the **hidden-land** flag and returns false. A true miss (sky, off-map or sea) returns false without that flag.
- The caller therefore treats an unseen-land click as a no-op: the province panel and selected army stay as they were. A true miss or sea click clears the selection. Clicking unseen land never selects a hidden province or hidden enemy army.
- A province with any visible tile can be selected through that tile and shown in the province panel, even when its settlement label, town model and selected ring are hidden. `province_visible_to_faction` governs that selection; the label, town and selected ring use the settlement-tile check instead (while fog is active). The panel still shows the selected province, but the amber selected ring is suppressed so it cannot reveal the unseen settlement's location.
- If the selected province or selected army becomes hidden (for example, the scouting army leaves the area or End Turn redistributes vision), the client clears the selected province and selected army rather than keeping a stale panel or selection for an invisible province. Own provinces never become hidden.
- Visible armies and provinces remain selectable exactly as before (tile campaign selection, destination movement, field/province attack prompts, DEFENSE OF prompts and panel actions are otherwise unchanged). The overlay and hidden towns do not change the movement or battle rules.

## 5. What stays visible

The v1.35 overlay hides **unseen terrain colour**, **settlement models** and the **selected-province ring** while the settlement tile is unseen, and continues to hide **province labels until the settlement tile is visible**, **enemy field-army banners** and **hidden enemy army details** in the province panel. It deliberately keeps the strategic geography:

- **Rivers and ownership borders** remain visible over dark land; they are known geography and are drawn outside the terrain fog shader.
- **Unseen land ownership colour** is darkened by the overlay, not removed; the province still exists on the map and under the overlay.
- **The sea and water** are untouched (white mask cells; water shader unchanged).
- **The 2D faction map overlay** (`V`/FACTION MAP) remains fully visible; see [FACTION_MAPS.md](FACTION_MAPS.md).
- **Own provinces** are fully visible, including their labels, towns/flags and terrain, and any enemy army standing there.
- **Player army banners, HUD, province panel, resource displays** and the campaign UI are otherwise unchanged.
- **Battles** use `fogEnabled = 0` and are unchanged.
- **Gameplay rules** (movement, construction, recruitment, AI, battles, sieges, saves) are unchanged.

## 6. AI, saves and battles

- **AI:** AI powers are not fogged and still see all provinces, armies and targets. There is no AI visibility state, no AI scouting and no change to AI targeting or siege use.
- **Saves:** there is no new saved state; the save format remains **v8**, and older saves load as before. Visibility is derived at runtime from province ownership and living army positions, and the mask is rebuilt on load; nothing about the fog is stored.
- **Battles:** battlefield terrain is rendered with `fogEnabled = 0`. The fog mask and hidden-town rule are campaign-map rendering only; battles, auto-resolve, sieges and defense prompts are unchanged. No battle or AI-turn visual capture was added in v1.35.0.
- **No explored memory:** leaving an area does not reveal it permanently; the overlay darkens immediately again. End Turn recomputes vision from current positions and ownership.

## 7. Verification and screenshots

- **Visibility tests:** the v1.28 rule tests remain (own capital visible; hidden Spain capital/army; French scouting reveal within 3 tiles; far Papal capital hidden; own tile visible; `army_visible_to_faction` own/far/revealed/dead; sea never visible).
- **Fog overlay state test (C++):** the campaign test now also checks the key/mask helpers: the mask is 160×160; the player's own capital tile is 1; Spain's capital tile is 0; a sea tile is 1; moving the French army next to Spain changes the state key and makes Spain's settlement tile visible in the mask; an ownership change and a player-faction change each change the key; and a save/load round-trip derives the same key. There is still **no headless shader-output test**; the key/mask helpers are headless, the texture/shader path is client-side.
- **Totals:** **C++ 3/3**, **tools 16/16**, GUI self-test; base 1508, 1512, 1521 and the sample validate. The fog visibility logic tests remain; the new key/mask assertions are in the campaign test.
- **Manual 1600×900 check:** the France start shows Piedmont, Lombardy and Liguria and the army's vision bright; central and southern Italy are dark with no hidden labels, settlement models, flags or enemy field-army banners; rivers and ownership borders remain visible. New/refreshed screenshot: [fog-overlay.png](screenshots/fog-overlay.png) (same look; the selected-ring rule does not change the default none-selected view). No AI-turn or battle visual capture was made for this slice; the battle path uses `fogEnabled = 0` by code (code-only/visual, not captured).
- The earlier v1.28 [fog-campaign.png](screenshots/fog-campaign.png) is retained as the first-slice historical record; it shows the old normal-colour terrain and visible towns.

## 8. Limits and next steps

- **No explored memory:** the overlay is live vision only. When an army leaves or End Turn hides an area, it goes dark immediately again; there is no seen-once memory.
- **No fog on the 2D faction map:** the strategic overlay stays fully visible.
- **No fog on rivers, ownership borders or the sea/water:** those remain known geography; ownership colour is darkened on unseen land but borders/rivers stay visible.
- **No AI fogging:** the AI sees the whole map and its targeting is unchanged.
- **No extra vision sources:** only own province land and living player armies (radius 6). No watchtowers, spies or settlement vision beyond owned provinces.
- **Hidden towns/marker only via the settlement tile:** a town and its flag are hidden when fog is active and the settlement tile is not visible, even if another tile of the province is visible; the province can still be selected and panelled through a visible tile, but its selected ring, label and town stay hidden until the settlement tile is seen. Hidden tiles remain unclickable.
- **Mask-load fallback:** the overlay requires a valid mask texture and the shader locations; a failed new mask load keeps the previous valid mask, and with no valid mask there is no overlay and towns stay drawn. There is no unbound-sampler path; shader output itself is not headless-tested.
- **No weather or night:** this slice adds no weather, day/night or seasonal lighting; the overlay is a visibility mask only.
- **No saved state and no new format:** vision is live and derived; save v8 is unchanged.
- **Next:** explored memory or multi-army battles, and variable provinces/map geometry. See [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md), [ROADMAP.md](ROADMAP.md) and [FACTION_MAPS.md](FACTION_MAPS.md).

## 9. Index

| Section | Link |
|---|---|
| Vision rules | [1](#1-vision-rules) |
| What the player sees | [2](#2-what-the-player-sees) |
| Terrain fog mask and rendering | [3](#3-terrain-fog-mask-and-rendering) |
| Selection, picking and stale selections | [4](#4-selection-picking-and-stale-selections) |
| What stays visible | [5](#5-what-stays-visible) |
| AI, saves and battles | [6](#6-ai-saves-and-battles) |
| Verification and screenshots | [7](#7-verification-and-screenshots) |
| Limits and next steps | [8](#8-limits-and-next-steps) |
| Index | [9](#9-index) |
