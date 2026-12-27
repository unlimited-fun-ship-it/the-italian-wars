# Faction maps and map mode

The faction selection screen now shows where each power starts, and the campaign has a faction map-mode overlay.

## Table of contents

1. [Faction selection locator](#1-faction-selection-locator)
2. [Campaign faction map](#2-campaign-faction-map)
3. [What the map reads](#3-what-the-map-reads)
4. [Current limits and next steps](#4-current-limits-and-next-steps)
5. [Index](#5-index)

## 1. Faction selection locator

The start screen is now two columns: the four power cards in a 2×2 grid on the left and a **Where the powers stand** panel on the right.

Selecting a power:

- highlights that power's starting provinces and labels each starting settlement;
- marks the **goal settlements** — the rival capitals that must be held to win under the current victory rule — with gold rings;
- lists Seat, Start settlements and Goal settlements in the panel;
- shows the other powers dimmed, with a colour legend.

The layout works at 1600×900, 1920×1080 and the 1024×640 compact fallback. The locator shows the **entire playable campaign map** (Italy in Release 1); when the campaign map expands, the locator expands with it. It is not a map of Earth.

## 2. Campaign faction map

Open it with **V**, or the **FACTION MAP** button above BUILD. It shows a parchment-style 2D map of Italy with every province coloured by its current owner, every settlement labelled, the player's capital marked, a legend with each power's province count and treasury, and the selected power's Seat/Start/Goal information. Close with V or Esc.

Ownership is read when the overlay opens, so it reflects province captures after reopening.

## 3. What the map reads

- Province ownership comes from the scenario (start screen) or live `World.provinces` (campaign).
- Province colours and names come from the power/province data; the settlement markers use the scenario seeds.
- Goals use the current victory rule: hold every rival capital. If scenario-specific victory conditions are added later, the start-screen markers should read those conditions rather than hardcoded capitals.
- The 2D map is generated from the same 160×160 Italy grid as the 3D terrain, so province shapes match the campaign.

## 4. Current limits and next steps

- The map is Italy, not a world map.
- The campaign map mode is read-only: it is an overlay, not a map editor.
- Faction map ownership is current state, not a historical starting map.
- At compact window widths the map is smaller and settlement labels are dense; the Start/Goal list carries the selected-power detail.
- Future: world/Europe locator when the map expands; more map modes (goals, terrain, supply); fog of war; rivers on the 2D map.

## 5. Index

| Section | Link |
|---|---|
| Faction selection locator | [1](#1-faction-selection-locator) |
| Campaign faction map | [2](#2-campaign-faction-map) |
| What the map reads | [3](#3-what-the-map-reads) |
| Limits/next steps | [4](#4-current-limits-and-next-steps) |
