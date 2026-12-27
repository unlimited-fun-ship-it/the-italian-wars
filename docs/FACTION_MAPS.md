# Faction maps and map mode

The faction selection screen now shows where each power starts, and the campaign has a faction map-mode overlay.

## Table of contents

1. [Faction selection locator](#1-faction-selection-locator)
2. [Campaign faction map](#2-campaign-faction-map)
3. [What the map reads](#3-what-the-map-reads)
4. [Rivers on the 2D maps](#4-rivers-on-the-2d-maps)
5. [Current limits and next steps](#5-current-limits-and-next-steps)
6. [Index](#6-index)

## 1. Faction selection locator

The start screen is two columns: the active campaign's power cards on the left and a **Where the powers stand** panel on the right. The base four powers keep the original 2×2 grid; v1.34.0 makes the grid, colours, legend and goals power-count driven (2–8 powers; 1521 has five cards in three rows).

Selecting a power:

- highlights that power's starting provinces and labels each starting settlement;
- marks the **goal settlements** — the rival capitals that must be held to win under the current victory rule — with gold rings;
- lists Seat, Start settlements and Goal settlements in the panel; on wide layouts it also lists the selected power's rivers as `Rivers: ...`;
- shows the other powers dimmed, with a colour legend covering every power (2–8).

The layout works at 1600×900, 1920×1080 and the 1024×640 compact fallback. The locator shows the **entire playable campaign map** (Italy in Release 1); when the campaign map expands, the locator expands with it. It is not a map of Earth.

## 2. Campaign faction map

Open it with **V**, or the **folded-map** rail icon on the right edge of the campaign (the pre-v1.38 FACTION MAP button is historical). It shows a parchment-style 2D map of Italy with every province coloured by its current owner, every settlement labelled, the player's capital marked, a `POWERS` legend with each power's province count and treasury (all 2–8 powers), and the selected power's Seat/Start/Goal information. A fifth power (v1.34.0 1521 example: Duchy of Milan) uses its data colour/name; the four base crest textures are not involved in the 2D map. The nine stylised rivers are drawn as light-blue lines with no river labels, and on wide layouts the legend ends with a wrapped `Rivers:` list of all nine names. Close with V or Esc.

Ownership is read when the overlay opens, so it reflects province captures after reopening.

The map shows **province ownership**, not army positions. In the tile campaign (v1.24.0) armies stand on campaign land tiles, one army per tile, and several armies — even hostile ones — can be in one province on different tiles; those tiles and banners are shown on the 3D campaign map, not on this 2D faction map. See [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md).

## 3. What the map reads

- Province ownership comes from the scenario (start screen) or live `World.provinces` (campaign).
- Province colours and names come from the power/province data; the settlement markers use the scenario seeds.
- Goals use the current victory rule: hold every rival capital. If scenario-specific victory conditions are added later, the start-screen markers should read those conditions rather than hardcoded capitals.
- The 2D map is generated from the same 160×160 Italy grid as the 3D terrain, so province shapes match the campaign.
- Province ownership remains authoritative even when an army stands on an enemy-owned non-settlement tile; the tile campaign has no separate tile ownership.

## 4. Rivers on the 2D maps

Both 2D maps draw the same nine stylised river courses from `src/rivers.hpp` as light-blue lines: Po, Adige, Tagliamento, Reno, Arno, Tiber, Volturno, Ofanto and Crati. There are no river labels on either map.

- **Start locator:** on wide layouts, the selected power's panel adds `Rivers: ...` for the rivers in that power's starting provinces (for example Venice: Po, Adige, Tagliamento). The compact layout omits the list.
- **Campaign faction map:** on wide layouts the legend ends with a wrapped `Rivers:` list of all nine courses.

The river rule effects and text lines come from the optional province `river` field; the start-locator list reads those scenario names, while the drawn courses and the campaign-map `Rivers:` list are fixed in the client. See [RIVERS.md](RIVERS.md) for the rules, interface lines and screenshots (`river-start.png`, `river-faction-map.png`).

## 5. Current limits and next steps

- The map is Italy, not a world map.
- The campaign map mode is read-only: it is an overlay, not a map editor.
- The faction map is a province-ownership view: individual army tiles, army stacks on adjacent tiles and tile-level control are not drawn on the 2D map (the 3D campaign map shows them).
- Faction map ownership is current state, not a historical starting map.
- At compact window widths the map is smaller and settlement labels are dense; the Start/Goal list carries the selected-power detail, and both maps omit their `Rivers:` lists (the river lines remain).
- Rivers are fixed stylised lines, not data-driven paths; there are no river labels on the 2D maps and no bridges/ferries/crossing movement (see [RIVERS.md](RIVERS.md) for the campaign battle-site and river-band notes).
- The 2D faction map remains fully visible under the fog overlay (v1.28.0 slice, v1.35.0 terrain overlay, v1.36.0 explored-memory fog); its colours/legend/goals use the power count (v1.34.0). The 3D fog uses three states (live bright, remembered dim, unseen dark): campaign labels and 3D towns/flags are shown live or remembered (dim when remembered-only), and unseen ones stay hidden; enemy field-army banners and hidden enemy army details stay live-only. The explored memory is 3D-only; this strategic overlay is unaffected (see [FOG_OF_WAR.md](FOG_OF_WAR.md)).
- **v1.38.0 shell:** the faction map is still read-only and opened by **V** or the **folded-map rail icon**; the old top-bar FACTION MAP button is replaced by the rail icon. The F1 field manual lists V; no map/mode rule changed. See [SETTLEMENT_UI.md](SETTLEMENT_UI.md).
- Future: world/Europe locator when the map expands; more map modes (goals, terrain, supply); a fogged/explored-history 2D map mode (explored memory is currently shown on the 3D campaign map only).

## 6. Index

| Section | Link |
|---|---|
| Faction selection locator | [1](#1-faction-selection-locator) |
| Campaign faction map | [2](#2-campaign-faction-map) |
| What the map reads | [3](#3-what-the-map-reads) |
| Rivers on the 2D maps | [4](#4-rivers-on-the-2d-maps) |
| Limits/next steps | [5](#5-current-limits-and-next-steps) |
