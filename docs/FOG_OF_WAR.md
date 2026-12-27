# Fog of war

v1.28.0 adds the **first slice of fog of war** to the campaign. It is a light, player-only visibility layer on top of the tile campaign: own province land is always visible, and a living army of the player reveals land within a radius of six tiles (Chebyshev distance). Enemy province labels disappear until that province's **settlement tile** is visible, enemy field-army banners and army details disappear outside vision, and clicking unseen land leaves the current selection alone. The map stays a strategic overview: settlements, ownership colours, borders, terrain, rivers and the 2D faction map remain fully visible.

## Table of contents

1. [Vision rules](#1-vision-rules)
2. [What the player sees](#2-what-the-player-sees)
3. [Selection, picking and stale selections](#3-selection-picking-and-stale-selections)
4. [What stays visible](#4-what-stays-visible)
5. [AI and saves](#5-ai-and-saves)
6. [Verification and screenshots](#6-verification-and-screenshots)
7. [Limits and next steps](#7-limits-and-next-steps)
8. [Index](#8-index)

## 1. Vision rules

- **API:** `tile_visible_to_faction(world, faction, tile_x, tile_z)`, `province_visible_to_faction(world, faction, province)` and `army_visible_to_faction(world, faction, army)` live in `src/world.hpp`/`src/world.cpp`. The vision radius is `kArmyVisionRadius = 6`.
- **Own land is always visible:** a land tile in a province owned by the faction is visible with no army present.
- **Army vision:** elsewhere, a land tile is visible if and only if a **living** army of that faction (strength > 0) is within Chebyshev distance 6: `abs(army.tile_x - x) <= 6 && abs(army.tile_z - z) <= 6`. This includes the army's own tile and works through the tile grid, including across province borders.
- **Sea is never visible:** `tile_visible_to_faction` returns false for non-land tiles; only land tiles can be vision sources or targets.
- **Province visibility:** a province is visible if the faction owns it or **any** of its tiles is visible (`province_visible_to_faction`). A province can therefore be visible from one revealed border tile while its settlement tile — and hence its label — remains hidden.
- **Army visibility:** `army_visible_to_faction` returns true for a living own army regardless of tile; a living enemy army is visible only when its tile is visible to the faction; a dead army (strength <= 0) is never visible. The same helper drives the 3D enemy banners and the enemy armies offered by the province panel (`army_in_province_for_ui`).
- **Player-only fog:** only the player is fogged. AI powers still see the whole map, and AI targeting is unchanged. There are no watchtowers, spies or general settlement-vision sources beyond owned province land.
- **Live vision, no memory:** there is no explored-history memory. Vision is recomputed from current ownership and living armies, so an area becomes hidden again when the scouting army leaves or is destroyed and the province is not owned. End Turn recomputes it from the new positions.

## 2. What the player sees

- **Province labels mark the settlement:** a province label is drawn only when the **settlement tile itself** is visible (`tile_visible_to_faction` at `settlement_tile_x/z`), not merely because some other tile of that province is visible. A province can still be selected and shown in the province panel through a visible border tile, but its label waits until the settlement tile is in vision. Own-province labels are always present because own land is always visible.
- **Enemy field-army banners:** an enemy army banner is drawn only when `army_visible_to_faction` is true — that is, when the living enemy army stands on a visible tile. Living player armies are always drawn; dead armies are not.
- **Enemy armies in the province panel:** `army_in_province_for_ui` uses `army_visible_to_faction`, so a partially visible enemy province never exposes a hidden enemy army's name, strength, general, traits, companies or siege. Living own armies are always listed; an enemy army is listed only when its tile is visible and the army is alive.
- **Hidden tiles and clicks:** `pick_tile` distinguishes a **hidden-land hit** from a true miss. Clicking unseen land is a no-op: it keeps the current province/army selection instead of clearing it. True misses and sea still clear the selection. Hidden tiles cannot be selected; a province with at least one visible tile (for example a visible border tile) can be selected and panelled even while its settlement label is hidden. A province with no visible tile at all cannot be selected.
- **No fog overlay or darkening:** hidden land is still drawn normally. Terrain ownership colours, borders, rivers, 3D settlement models and flags remain visible; only the labels, enemy field-army banners and hidden enemy army details described above are suppressed. This is deliberate: the map remains a strategic overview rather than a blacked-out map.
- **Tooltip and hint:** the control hint/tooltip is unchanged; there is no new key, button or fog mode.
- **Starting example (France, spring 1508):** only **TURIN**, **MILAN** and **GENOA** labels are shown; the Verona, Venice, Bologna, Florence, Rome, Naples, Bari and Cosenza labels are hidden, as are all non-player field-army banners. No enemy settlement tile is visible at the start, so the screenshot below remains valid. It also shows the visible towns, ownership colours, borders, rivers and strategic geography.

![Fog of war in the French starting campaign — only TURIN, MILAN and GENOA labels, hidden non-player army banners](screenshots/fog-campaign.png)

## 3. Selection, picking and stale selections

- `pick_tile` intersects the terrain ray. A visible land tile is picked and returns its province. A land tile the player cannot see sets the **hidden-land** flag and returns false. A true miss (sky, off-map or sea) returns false without that flag.
- The caller therefore treats an unseen-land click as a no-op: the province panel and selected army stay as they were. A true miss or sea click clears the selection. Clicking unseen land never selects a hidden province or hidden enemy army.
- A province with any visible tile can be selected through that tile and shown in the province panel, even when its settlement label is still hidden. `province_visible_to_faction` governs that selection; the label uses the settlement-tile check instead.
- If the selected province or selected army becomes hidden (for example, the scouting army leaves the area or End Turn redistributes vision), the client clears the selected province and selected army rather than keeping a stale panel or selection for an invisible province. Own provinces never become hidden.
- Visible armies and provinces remain selectable exactly as before (tile campaign selection, destination movement, field/province attack prompts, DEFENSE OF prompts and panel actions are otherwise unchanged).

## 4. What stays visible

The fog slice hides **province labels until their settlement tile is visible**, **enemy field-army banners** and **hidden enemy army details in the province panel**; it does not obscure the map itself:

- 3D settlement town models and their flags remain visible for every province.
- Terrain ownership colours, borders and river ribbons remain visible.
- The 2D faction map overlay (`V`/FACTION MAP) remains fully visible; see [FACTION_MAPS.md](FACTION_MAPS.md).
- Own provinces are fully visible, including their labels and any enemy army standing there.
- The province panel, resources, player army banners and the campaign HUD are otherwise unchanged. The gameplay rules (movement, construction, recruitment, AI, battles, sieges, saves) are unchanged.

## 5. AI and saves

- **AI:** AI powers are not fogged and still see all provinces, armies and targets. There is no AI visibility state, no AI scouting and no change to AI targeting or siege use.
- **Saves:** there is no new saved state; the save format remains **v8**, and older saves load as before. Visibility is derived at runtime from province ownership and living army positions, not stored. Pending defenses and other transient state are unchanged.

## 6. Verification and screenshots

Headless tests cover: the player's own capital province is visible; Spain's capital province and the Spanish army are hidden initially; placing the French army on a free tile within 3 tiles of the Spanish settlement makes the settlement tile, the enemy army tile and Spain's province visible; a far-away Papal capital remains hidden; an army's own tile is visible; `army_visible_to_faction` returns true for a living own army, false for a far enemy army, true for an enemy revealed near a player army and false for a dead army; and sea is never visible. C++ tests **3/3**, tool tests **10/10**, GUI self-test passed.

Manual **1600×900** check: the France starting campaign shows only TURIN, MILAN and GENOA labels; the other province labels and all non-player field-army banners are hidden, with no runtime errors. The screenshot is [fog-campaign.png](screenshots/fog-campaign.png) above; it stays valid because no enemy settlement tile is visible at the start. Existing campaign/settlement/field screenshots remain valid; this is the new screenshot for the batch. No CI or release link is recorded here.

## 7. Limits and next steps

- **First slice only:** fog hides province labels until the settlement tile is seen, hides enemy field-army banners and hidden enemy army details in the province panel, and turns clicks on unseen land into a no-op. There is **no fog overlay or darkening** on terrain, ownership colours, town models, borders, rivers or the 2D faction map; those remain fully visible.
- **No explored memory:** an area is hidden again when it leaves current vision. There is no seen-once map memory.
- **Player-only:** the AI is not fogged and sees everything; there is no AI visibility or scouting.
- **Vision sources:** only own province land and living armies (radius 6). No watchtowers, spies, or settlement vision beyond owned provinces.
- **No saved state and no new format:** vision is live and derived; save v8 is unchanged.
- **Still future:** a full fog-of-war overlay (terrain/ownership/town darkening), explored memory and AI vision; multi-army battles and the fixed-limit generalization; scripting stays frozen at API 1. A hidden-land click intentionally preserves the current selection; true misses and sea clear it.
- See [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md) for the tile/selection model and [ROADMAP.md](ROADMAP.md) for the ordering of later batches.

## 8. Index

| Section | Link |
|---|---|
| Vision rules | [1](#1-vision-rules) |
| What the player sees | [2](#2-what-the-player-sees) |
| Selection, picking and stale selections | [3](#3-selection-picking-and-stale-selections) |
| What stays visible | [4](#4-what-stays-visible) |
| AI and saves | [5](#5-ai-and-saves) |
| Verification and screenshots | [6](#6-verification-and-screenshots) |
| Limits and next steps | [7](#7-limits-and-next-steps) |
| Index | [8](#8-index) |
