# Settlement UI, field manual and shell (v1.38.0)

**v1.38.0** redesigns the campaign interface around a left-edge **settlement panel**, an icon-first **bottom bar and side rail**, and a **F1 field manual**. It also adds **Retrain** (rebalance an army's companies for its current strength) and reserves **Repair** for fortification rebuilding/upgrading through the existing construction-project system. This is a client/UI release plus one small headless command; there is no new campaign state, no save-format change (still v8) and no 3D battle change.

## Table of contents

1. [What changed](#1-what-changed)
2. [Settlement panel](#2-settlement-panel)
3. [BUILD](#3-build)
4. [RECRUIT](#4-recruit)
5. [RETRAIN](#5-retrain)
6. [REPAIR](#6-repair)
7. [Icon-first shell](#7-icon-first-shell)
8. [F1 field manual](#8-f1-field-manual)
9. [Screenshots and provenance](#9-screenshots-and-provenance)
10. [Verification, limits and next](#10-verification-limits-and-next)
11. [Index](#11-index)

## 1. What changed

- A selected province opens a **left-edge settlement panel** with four mutually exclusive tabs: **BUILD**, **RECRUIT**, **REPAIR** and **RETRAIN**. The panel replaces the old province-panel action rows; the old full-width top bar is gone from the draw path.
- The **old full-width top bar** and **old province-panel drawing helper** remain in `src/main.cpp` but are no longer called. The campaign shell is now a compact bottom bar, a right-edge icon rail and a bottom-right **END TURN** button.
- **BUILD / REPAIR** show only buildings that currently exist (level > 0); the full catalogue stays in the existing **building-works overlay (B)**. **RECRUIT / RETRAIN** show the army in the province and its unit cards.
- **RETRAIN** calls the new headless `retrain_army(World&, province, faction, army_index)` and costs `kRetrainCost = 25` gold. It rebalances the army's companies to `default_composition(army.strength, world.company_defs)` at the **same strength** and adds no companies. It is not healing, upgrading or experience.
- **REPAIR** does not introduce a damage/destruction state. It starts the next construction level for a fortification building below its maximum, using the existing `start_build`/one-project-per-province rules and data costs/turns.
- **Unit cards are icon-first:** no text names or "in army" line on the card; they show the unit card art, count badge and compact icon stats (sword = melee, bow = ranged — 0 shown as "-", heart = morale, boot = speed). A hover tooltip over the card (or its RECRUIT button) carries the full unit name/`unit_name`, company count, recruit cost, melee/ranged/range, morale/speed/charge and battle archetype. Building cards keep name/level/effects text and gain a hover tooltip with description, next-level cost/turns and a build/repair note. **END TURN is now an icon-only hourglass** (no text) with the tooltip "End Turn (finish the season)"; the F1 manual's row key is "Hourglass".
- A new **F1 field manual** (or the F1 button on the bottom bar) opens a scrollable 22-row shortcut reference. The old bottom control-hint strip is removed.
- New screenshots: [settlement-buildings.png](screenshots/settlement-buildings.png), [settlement-recruit.png](screenshots/settlement-recruit.png), [settlement-repair.png](screenshots/settlement-repair.png), [settlement-retrain.png](screenshots/settlement-retrain.png) and [field-manual.png](screenshots/field-manual.png). Their provenance and caveats are in [section 9](#9-screenshots-and-provenance).

## 2. Settlement panel

- **Trigger and position:** clicking a province or settlement selects it and shows the settlement panel at **x = 0**, anchored at the **bottom of the screen above the bottom bar**. Width is at most **560 px**; height is at most **430 px** (and no more than the space above the bar). The 1024×640 layout fits (panel, cards, bar, rail and END TURN were checked live).
- **Header:** owner crest (or settlement-initial fallback), settlement name, owner and province name, province income (coin icon), garrison (shield icon) and a capital marker on the player's capital. The header is shown for **any** selected province.
- **Tabs:** four tabs — **BUILD**, **RECRUIT**, **REPAIR**, **RETRAIN** — are mutually exclusive; exactly one is active. **1–4** switch tabs, clicking a tab switches, and `[` / `]` page the active card list. The panel exists for any selected province, but actions are gated to provinces the player owns.
- **Gating:** ownership is checked when actions execute; a foreign or non-owned province still shows the panel and cards, but upgrade/repair, recruit/retrain, Muster and NEW BUILDING are disabled or refused. **Disabled controls are not called:** clicks on disabled buttons are consumed without calling `start_build`/`recruit_company_at`/`retrain_army` or producing a toast. The enabled state follows the world rules (owned, no project, below maximum or a fortification needing repair, `can_start_build`; owned + recruitment enabled + treasury + army under cap; owned + recruitment enabled + treasury + not already standard). This is consistent across BUILD, REPAIR, RECRUIT, RETRAIN and NEW BUILDING.
- **Paging:** BUILD/REPAIR show **3 building cards per page**; RECRUIT/RETRAIN show **4 unit cards per page**; a `PAGE n / m   [ ]` footer appears when there is more than one page, centred in the bottom row clear of SELECT ARMY / MUSTER / RETRAIN / NEW BUILDING. The catalogue caps are **32 building types** and **16 unit types**; both paginate.
- **Buildings shown:** BUILD and REPAIR list only currently existing buildings (`building_level > 0`). There is no destroyed-building state in the game yet, so "built" means built and not destroyed. Unbuilt catalogue entries are only in the B overlay.

## 3. BUILD

- **Cards:** each card uses the existing building card art when available (the base three have art) or a fallback colour panel for further catalogue types. It shows the building name, **Level x / y**, and an effect line where the data has one (for example `+1 gold / turn`, `+2 defence` or `Fortification 1`). Hovering the card/button also shows a tooltip with the building description, the next-level cost/turns (or "At maximum level"), and a note: "Build upgrades this building." in BUILD or "Repair restores or upgrades fortifications." in REPAIR.
- **Actions:** a per-card button shows **UPGRADE [cost]** (the next-level cost from data), **BUILDING** when that building is the province's active project, or **MAX LEVEL** at the catalogue maximum. UPGRADE is shown enabled only when `can_start_build` passes: the province is owned, no project is underway, the building is below maximum and the treasury covers the cost. It calls `start_build` only when enabled (one project per province); a disabled card/button click is consumed without calling it or showing a toast.
- **NEW BUILDING:** opens the existing full **building-works overlay (B)** only when the province is owned and no project is underway; otherwise it is disabled and its click does nothing. The B overlay and the B key remain the way to see and start the full building catalogue; BUILD intentionally lists only existing buildings.
- **Empty state:** with no standing buildings, the tab says "No buildings yet. Start a new building below." NEW BUILDING remains available for an owned province with no project. A province under construction shows the project card as **BUILDING** and its card line reads "Under construction - N turns".
- **What is unchanged:** costs, turns, effects, one project per province, project completion at End Turn, AI construction and building capture rules are unchanged. This release adds no demolish/cancel/queue; the full catalogue still lives in the B overlay.

## 4. RECRUIT

- **Army header:** shows the army in the province with the format `[army name] - [strength] companies - [general]`, plus `(full)` at the strength cap (14). With no army, the tab says "No army is standing in this province." and, at an owned capital where Muster is allowed, offers **MUSTER 35**.
- **Unit cards:** four per page. Cards are **icon-first**: the existing unit card art for the company's battle archetype (further catalogue types use their archetype's card), a company **count badge**, and compact icon stats — **sword = melee**, **bow = ranged** (0 shown as "-"), **heart = morale**, **boot = speed**. There is **no text name and no "in army" line** on the card; empty counts are dimmed. Hovering the card or its RECRUIT button shows the full tooltip: full unit name, `unit_name`, company count in this army, recruit cost (+10 men), melee/ranged/range, morale/speed/charge and the battle archetype. The base four are Pikes, Swords, Crossbows and Cavalry.
- **RECRUIT [cost]:** one button per card, using `recruit_cost_at(world, selected, type)` (the data recruit cost after any Barracks/recruitment discount). It is enabled only when the province is owned, recruitment is enabled there (`recruitment_enabled_at`: the capital always, or a building whose `recruitment_unlock_level` is reached; base Barracks 1), the treasury covers the cost and the army is below the strength cap. A disabled click is consumed without calling `recruit_company_at` or showing a toast; when enabled it adds one company and one strength and spends the gold.
- **MUSTER 35:** available at the player's **capital** when owned and `can_muster` allows it (reinforce a non-full army, or raise a strength-4 army at a free capital tile with fewer than four living armies). It is not shown in RETRAIN, and is not a RECRUIT-card action.
- **SELECT ARMY:** shown when an army is in the province and it is not the currently selected army; clicking it selects that army (and keeps/aligns the selected province). The army shown by the tabs follows `army_in_province_for_ui`, so the panel prefers the selected army when there are several.
- **Not in this tab:** no per-unit dismiss, no new healing, no roster reordering and no change to the 14-strength cap or 1–16 company catalogue.

## 5. RETRAIN

- **Purpose:** rebalance an existing army's company mix to the data default for its **current strength** (`default_composition(army.strength, world.company_defs)`), at the **same total strength**, without adding companies. It does not heal men, upgrade a company type, grant experience or change the roster total.
- **UI:** RETRAIN uses the same army header and icon-first four-per-page unit cards as RECRUIT (art, count badge, sword/bow/heart/boot stats; no text name or "in army"), but shows **no RECRUIT buttons**. It has a **RETRAIN 25** button at the bottom-left and **SELECT ARMY** when the selected army differs. Hovering a card shows the same full unit tooltip as RECRUIT (including the recruit cost for reference). With no army it shows the no-army message and does not offer Muster.
- **Button gating and label:** with an army present, the button reads **STANDARD ROSTER** and is disabled when `army.companies == default_composition(army.strength, world.company_defs)` (already standard); otherwise it reads **RETRAIN 25** and is enabled only when the province is owned, recruitment is enabled there, the treasury has at least `kRetrainCost` (25) and the army is not already standard. A disabled click is consumed without calling `retrain_army` or showing a toast. The headless command separately requires an ongoing campaign, a valid faction/province, a living army of that faction standing in that province, ownership and recruitment enabled.
- **Headless command:** `retrain_army(World&, int province, int faction, int army_index)` in `src/world.cpp` (the UI only calls it when enabled; the command also rejects invalid ids, wrong owner, recruitment disabled off the capital and a finished campaign, and those boundaries are tested):
  - returns "There is no army here to retrain." if the army is absent, dead, of another faction or in another province;
  - returns "That province is not ours." if not owned;
  - returns "Retraining needs a building that enables recruitment outside the capital." if recruitment is not enabled there;
  - reports `[army] is already drilled to the standard companies.` without charging when the roster already equals the default composition (this check precedes the gold check);
  - returns "Not enough gold to retrain." when the treasury is below 25;
  - otherwise spends **25 gold**, replaces the roster with the default composition and returns `[army] retrained to the standard companies for 25 gold.`
- **No new state:** the result is derived/settled through the existing army roster and treasury; nothing new is saved and the save format remains v8. The 3D battle and auto-resolve formulas are unchanged.
- **Tests:** the new C++ tests force France's 9-strength army to `{9,0,0,0}` with treasury 100; retraining spends 25 (treasury 75), leaves companies equal to `default_composition(9)` and strength 9; a second call reports "already drilled"; with the roster forced back and treasury 5, it reports "Not enough gold". Boundary tests also cover invalid faction/province/army, wrong owner, recruitment disabled away from the capital, and campaign over. The UI path for an already-standard army is the disabled STANDARD ROSTER button (no call); the "already drilled" message remains the headless command's result.
- **Limits:** rebalancing only. It is not a healing/replacement/upgrade/experience system, there is no per-unit HP and no company-type upgrade path; Retrain is available wherever recruitment is enabled (capital or a qualifying building), not only at the capital.

## 6. REPAIR

- **What "repair" means here:** fortification rebuilding/upgrading through the **existing construction project system**, not a separate damage model. There is still no building-destruction state, no separate damage meter and no repair resource.
- **Cards:** REPAIR shows the same existing building cards as BUILD. A building with `fortification_per_level > 0` and a level below its maximum gets **REPAIR [cost]** (the next-level data cost); other buildings show **INTACT**; the active project shows **REPAIRING** and its card line reads "Under construction - N turns".
- **What qualifies:** e.g. Walls at 1/3 after bombardment/siege reduction, or a fortification below its later levels, can be repaired/upgraded one level. A normal non-fortification building is not repairable here and shows INTACT. Because the card list is existing buildings only, an unbuilt fortification at level 0 is not listed in REPAIR; start it from the B catalogue.
- **Mechanics:** a REPAIR click goes through the same `can_start_build`/`start_build` path: owned province, no project underway, below maximum and enough gold; it starts the next level and obeys one project per province, the data cost/turns, project completion at End Turn and the usual construction messages. While any project is underway, other REPAIR/UPGRADE buttons are disabled and the active card shows REPAIRING (or BUILDING in BUILD).
- **Unchanged:** bombardment, siege reduction, capture, Walls defence and settlement battles are unchanged; "Repair" is only the UI name for rebuilding/upgrading the next fortification level. A repaired wall is not a new damage state.

## 7. Icon-first shell

- **Old top bar removed:** the full-width 76 px top bar is no longer drawn; its old drawing helper is unused. The old province-panel helper is also unused. The new shell uses compact icons and short labels rather than long text rows.
- **Bottom bar:** compact wood bar anchored at the **left edge**, max **760 px** wide (and no wider than the available space before the hourglass End Turn button), **54 px** high. It contains, left to right: power crest (or monogram fallback), faction name, date (year and season), coin icon + treasury, arrow icon + income, shield icon + province count, and the **F1 scroll button**. The F1 button opens the field manual.
- **END TURN:** a primary **hourglass-icon-only** button pinned at the **bottom-right** of the screen (not in the bar); it has no "END TURN" text. Hovering shows the tooltip **"End Turn (finish the season)"**. It is the only End Turn control. The F1 manual lists the key as **Hourglass** with the End Turn explanation.
- **Right-edge icon rail:** 44 px icon buttons at `x = width - 52`, above the bottom bar. From top to bottom: **hammer = Building works (B)**, **folded map = Faction map (V)**, **family tree = Family tree (C)**, and **roster = Army roster (R)**, the last shown only when the selected province has one of your armies. Hover shows a tooltip with the key letter. Building works via the rail/B still requires an owned selected province (otherwise the existing toast asks you to select one).
- **Icons:** original code-drawn line icons (hammer, map, tree/family, roster/scroll, coin, arrow, shield, capital, F1 scroll); no third-party art was added. Most header statistics, tabs and actions now use icons + short labels; the old top-bar function is unused.
- **Toast:** moved to **y = 92** at the top centre. The old bottom control-hint strip is removed; the F1 manual replaces it.
- **Layout:** the settlement panel, bottom bar, END TURN and side rail are laid out for 1600×900 and checked live at 1024×640; the panel/cards/rail fit. The shell change does not alter any campaign rule.

## 8. F1 field manual

- **Open:** press **F1** or click the **F1** scroll button on the bottom bar. It is available on the campaign when no modal is active. It pauses the campaign loop in its own overlay.
- **Content:** parchment/wood scroll titled **FIELD MANUAL** with **22 shortcut rows**, each a keycap-style label and a description: mouse selection/movement, right-drag orbit, wheel zoom, WASD/arrow pan, **1 2 3 4** settlement tabs, **[ ]** card pages, **B** full building catalogue, **C** family tree, **V** faction map, **R** army roster, **F5 / F9** save/load, **F1** manual, **F** fight, **A** auto-resolve, **B / S** bombard/begin siege, **Esc** cancel/close/leave, **M** mute, **Hourglass** for End Turn, heraldic crests, settlement tabs (Build/Repair summary) and Recruit/Retrain (25 gold rebalance).
- **Scroll:** mouse wheel, **Up / Down**, and the **12 px scrollbar track** (click or drag) move the list. The footer shows the visible range, e.g. `1 - 16 of 22`, and the scrollbar thumb tracks the position. The panel adapts its height on smaller windows.
- **Close:** **F1**, **Esc**, **Enter**, or the **CLOSE (ESC)** button. A mouse close click is consumed: `run_shortcuts_overlay` reports that it closed by mouse, and the F1-key and F1-button open paths set the input guard so the close click cannot fall through to END TURN, the settlement tabs or the map rail. Keyboard close (F1/Esc/Enter) is unchanged. The old control-hint strip is gone.
- **No game state:** the manual is client-side reference only; it saves nothing and changes no campaign values.

## 9. Screenshots and provenance

All captures are 1600×900 captures of the current v1.38.0 client, refreshed for the icon-first cards and hourglass End Turn. **No natural-play screenshot was taken**; the UI is client-side and there is no headless screenshot test. The building screenshots use a **crafted save loaded via F9** with Lombardy's Market, Walls and Barracks each at level 1 and the crafted full-explored memory line; this is not natural progress. The recruit/retrain shots use the same session as each other; the recruit capture shows RECRUIT with the Pikes unit tooltip, and the retrain capture shows RETRAIN with the disabled **STANDARD ROSTER** button and the Pikes tooltip (the army is already standard). The field manual is the F1 overlay. Earlier captures that showed text unit names/"in army" and text End Turn are superseded and should not be used.

![Settlement BUILD tab: Milan, France - Lombardy, Market/Walls/Barracks cards at level 1/3, UPGRADE buttons, NEW BUILDING, bottom bar and right rail](screenshots/settlement-buildings.png)

*BUILD tab (crafted save): Market Level 1/3, Walls Level 1/3 and Barracks Level 1/3; UPGRADE 80/95/75 and NEW BUILDING, with the Market hover tooltip. The panel is at the left edge with the four tabs; the compact bottom bar, F1 button, right rail and the hourglass End Turn icon (no text) are visible.*

![Settlement RECRUIT tab: The Royal Army, 9 companies, Charles d'Amboise, four unit cards with count badges, RECRUIT costs, MUSTER 35 and SELECT ARMY](screenshots/settlement-recruit.png)

*RECRUIT tab: the army header, icon-first unit cards (art, count badge, sword/bow/heart/boot stats), RECRUIT costs, MUSTER 35 at the capital and SELECT ARMY; with a unit tooltip/hover where captured.*

![Settlement RETRAIN tab: the same Army header and icon-first unit cards, with the disabled STANDARD ROSTER button, SELECT ARMY and no recruit buttons; Pikes tooltip](screenshots/settlement-retrain.png)

*RETRAIN tab: the same army header and icon-first cards, no recruit buttons; the already-standard army shows the disabled **STANDARD ROSTER** button and SELECT ARMY, with the Pikes hover tooltip (including recruit cost for reference).*

![Settlement REPAIR tab: Market and Barracks INTACT, Walls level 1/3 with REPAIR 95](screenshots/settlement-repair.png)

*REPAIR tab (crafted save): Walls below maximum shows REPAIR 95; Market and Barracks show INTACT. The project list and costs are the existing construction data; a card hover shows the building tooltip with "Repair restores or upgrades fortifications."*

![Field manual overlay: FIELD MANUAL title, keycap rows 1-16 of 22, scrollbar and CLOSE (ESC)](screenshots/field-manual.png)

*F1 field manual: rows 1–16 of 22 visible, scrollbar at the right, footer `1 - 16 of 22`, CLOSE (ESC). Wheel/Up/Down scroll to rows 17–22.*

The 1024×640 layout was checked live by resizing the window (panel, cards, bar and rail fit; the capture is black outside 1024×640). It was not committed as a new screenshot; the five files above are the 1600×900 captures.

## 10. Verification, limits and next

**Verification (v1.38.0):** **C++ 3/3** (world, battle, updater; the world test adds the Retrain checks above), **tools 16/16**, GUI self-test. Manual Xvfb checks: tabs by click and **1–4**, building cards and building tooltips on the crafted save, recruit/retrain cards with **unit tooltips and icon stats**, the **hourglass** End Turn button, F1 open/close and Down scroll, **scrollbar click/drag**, F1 button click, **F1 CLOSE click consumed** (no End Turn, no reopen), and the 1024×640 resize. No new headless UI tests were added; UI is client-side. No AI-turn/battle capture was made. No natural-play screenshot; no headless screenshot test.

**Limits:**
- **REPAIR** = fortification rebuilding/upgrading through the existing project system; no separate damage/destruction model, no repair resource, no cancel/queue.
- **RETRAIN** = rebalancing to the data default for the current strength; not healing, upgrades, experience, company-type changes or new companies. It costs 25 gold when not already standard and is gated by ownership, recruitment availability and treasury.
- **BUILD** lists existing buildings only; the full catalogue remains the **B** overlay and `NEW BUILDING`. The base three have card art; further catalogue building types use the fallback colour panel.
- **Paging:** 3 building cards per page for BUILD/REPAIR, 4 unit cards per page for RECRUIT/RETRAIN; catalogue caps are 32 buildings and 16 unit types. No per-unit HP.
- **Icons** are original procedural line drawings, not third-party art. No new campaign rules, no AI turn change and no 3D battle change.
- **Map:** the same fixed Italy map with 12 provinces; map geometry/province caps are the next release (variable provinces/map geometry).
- **Saves:** still **v8**; no new saved field. Retrain changes only the existing roster/treasury; the field manual, tab and page state are client-side and not saved.

**Next:** variable provinces/map geometry (map/province-cap work), then further battle/campaign depth. See [ROADMAP.md](ROADMAP.md) item 40 and [CONSTRUCTION.md](CONSTRUCTION.md), [UNITS.md](UNITS.md), [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md) and [FOG_OF_WAR.md](FOG_OF_WAR.md).

## 11. Index

| Section | Link |
|---|---|
| What changed | [1](#1-what-changed) |
| Settlement panel | [2](#2-settlement-panel) |
| BUILD | [3](#3-build) |
| RECRUIT | [4](#4-recruit) |
| RETRAIN | [5](#5-retrain) |
| REPAIR | [6](#6-repair) |
| Icon-first shell | [7](#7-icon-first-shell) |
| F1 field manual | [8](#8-f1-field-manual) |
| Screenshots and provenance | [9](#9-screenshots-and-provenance) |
| Verification, limits and next | [10](#10-verification-limits-and-next) |
