# Settlement UI, field manual, unit detail and shell (v1.42.0)

**v1.42.0** leaves the settlement UI unchanged; it refreshes the BUILD/REPAIR captures with the final visuals (terrain-through-fog, carved rivers, skydome/no HUD sun) — BUILD is a fresh campaign with unbuilt Level 0/BUILD 40/50/35 cards, REPAIR is the crafted built Lombardy save. **v1.41.0** changes the BUILD tab to list the whole building catalogue (unbuilt BUILD / built UPGRADE) and removes the NEW BUILDING button; REPAIR stays built-only. It also adds flat river ribbons, natural terrain, two-colour borders, sun/projected shadows, horizontal highlight rings and adjacent-region marching — see [RIVERS.md](RIVERS.md), [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md) and [DESIGN.md](DESIGN.md). **v1.38.0** redesigned the campaign interface around a left-edge **settlement panel**, an icon-first **bottom bar and side rail**, **Retrain** and the **F1 field manual**. **v1.40.0** replaces the base unit/building card art with realistic public-domain historical art and moves unit reading off the settlement cards: each RECRUIT/RETRAIN card now shows **one soldier**, without stats, a text name, a count badge or a hover tooltip. Clicking the card opens a centred **unit-detail scroll** with the large portrait, description and stats. This remains a client/UI release plus `retrain_army`; there is no new campaign state, no save-format change (still v8) and no 3D battle change.

## Table of contents

1. [What changed](#1-what-changed)
2. [Settlement panel](#2-settlement-panel)
3. [BUILD](#3-build)
4. [RECRUIT](#4-recruit)
5. [RETRAIN](#5-retrain)
6. [Unit cards and the unit-detail scroll](#6-unit-cards-and-the-unit-detail-scroll)
7. [REPAIR](#7-repair)
8. [Icon-first shell](#8-icon-first-shell)
9. [F1 field manual](#9-f1-field-manual)
10. [Screenshots and provenance](#10-screenshots-and-provenance)
11. [Verification, limits and next](#11-verification-limits-and-next)
12. [Index](#12-index)

## 1. What changed

- A selected province opens a **left-edge settlement panel** with four mutually exclusive tabs: **BUILD**, **RECRUIT**, **REPAIR** and **RETRAIN**. The panel replaces the old province-panel action rows; the old full-width top bar is gone from the draw path.
- The **old full-width top bar** and **old province-panel drawing helper** remain in `src/main.cpp` but are no longer called. The campaign shell is a compact bottom bar, a right-edge icon rail and a bottom-right **hourglass END TURN** button.
- **BUILD / REPAIR** show only buildings that currently exist (level > 0); the full catalogue stays in the existing **building-works overlay (B)**. **RECRUIT / RETRAIN** show the army in the province and its unit cards.
- **RETRAIN** calls `retrain_army(World&, province, faction, army_index)` and costs `kRetrainCost = 25` gold. It rebalances the army's companies to `default_composition(army.strength, world.company_defs)` at the **same strength** and adds no companies. It is not healing, upgrading or experience.
- **REPAIR** does not introduce a damage/destruction state. It starts the next construction level for a fortification building below its maximum, using the existing `start_build`/one-project-per-province rules and data costs/turns.
- **Unit cards are single-soldier (v1.40.0):** each settlement RECRUIT/RETRAIN card shows one **realistic public-domain soldier portrait** — no stats, no text name, no count badge and **no hover tooltip**. The RECRUIT button below still shows coin + cost. **Clicking the card** (not the button) opens the **unit-detail scroll**. The older icon-first sword/bow/heart/boot cards and unit tooltips from v1.38.0 are gone.
- **New realistic art (public domain):** four unit portraits (`assets/ui/units/{pikes,swords,crossbows,cavalry}.png`, 720 px high) from Cesare Vecellio and the anonymous *French Mounted Crossbowman*, and three base building cards (`assets/ui/cards/building_{market,walls,barracks}.png`, 480×336) from Canaletto, *Figures Beneath the Walls of a City* and the 1553 Turkish-customs frieze. Full provenance: [UNIT_ART.md](UNIT_ART.md). The older cartoon unit cards remain fallback assets when a portrait is missing; further catalogue types use fallback panels. No Total War or other game art.
- **Unit descriptions are data:** `CompanyDef.description` is optional (max 1200 characters, no pipe/control characters); the base four descriptions are in the 1508/1512/1521 data and built-in defaults. The detail scroll shows the description, or a generic fallback if empty.
- **Building cards** keep their visual text (name, Level x/y, effects) and their hover tooltip (description, next-level cost/turns, build/repair note); their artwork is now the new realistic public-domain art.
- **END TURN** is a compact **68×50 dark ink button** pinned bottom-right with a bright **33 px amber hourglass**, a thin gold ring and the hover tooltip "End Turn (finish the season)"; on hover the button turns amber with a dark icon. The F1 manual's row key is "Hourglass". The **F1 field manual** (F1 key or the F1 scroll button) is a 22-row scrollable reference; the old control-hint strip is removed.
- New/refreshed screenshots: [settlement-buildings.png](screenshots/settlement-buildings.png), [settlement-recruit.png](screenshots/settlement-recruit.png), [settlement-repair.png](screenshots/settlement-repair.png), [settlement-retrain.png](screenshots/settlement-retrain.png), [field-manual.png](screenshots/field-manual.png) and the new [unit-detail.png](screenshots/unit-detail.png). Their provenance and caveats are in [section 10](#10-screenshots-and-provenance).

## 2. Settlement panel

- **Trigger and position:** clicking a province or settlement selects it and shows the settlement panel at **x = 0**, anchored at the **bottom of the screen above the bottom bar**. Width is at most **560 px**; height is at most **430 px** (and no more than the space above the bar). The 1024×640 layout fits (panel, cards, bar, rail and END TURN were checked live).
- **Header:** owner crest (or settlement-initial fallback), settlement name, owner and province name, province income (coin icon), garrison (shield icon) and a capital marker on the player's capital. The header is shown for **any** selected province.
- **Tabs:** four tabs — **BUILD**, **RECRUIT**, **REPAIR**, **RETRAIN** — are mutually exclusive; exactly one is active. **1–4** switch tabs, clicking a tab switches, and `[` / `]` page the active card list. The panel exists for any selected province, but actions are gated to provinces the player owns.
- **Gating:** ownership is checked when actions execute; a foreign or non-owned province still shows the panel and cards, but build/upgrade/repair, recruit/retrain and Muster are disabled or refused. **Disabled controls are not called:** clicks on disabled buttons are consumed without calling `start_build`/`recruit_company_at`/`retrain_army` or producing a toast. The enabled state follows the world rules (owned, no project, below maximum or a fortification needing repair, `can_start_build`; owned + recruitment enabled + treasury + army under cap; owned + recruitment enabled + treasury + not already standard). This is consistent across BUILD, REPAIR, RECRUIT and RETRAIN. Clicking a unit card is not a RECRUIT action: it opens the read-only detail scroll.
- **Paging:** BUILD/REPAIR show **3 building cards per page**; RECRUIT/RETRAIN show **4 unit cards per page**; a `PAGE n / m   [ ]` footer appears when there is more than one page, centred in the bottom row clear of SELECT ARMY / MUSTER / RETRAIN. Catalogue counts have no caps from v1.40.0; both lists paginate.
- **Buildings shown (v1.41.0):** **BUILD lists the whole building catalogue** (like RECRUIT lists all unit types), 3 cards per page; unbuilt entries show Level 0/3, dimmed art and BUILD <cost>, built entries show their level and UPGRADE <cost>. **REPAIR lists only currently existing buildings** (`building_level > 0`): fortification below max shows REPAIR, other built buildings INTACT, unbuilt entries are not listed. There is no destroyed-building state yet.

## 3. BUILD

- **Cards:** each card uses the new v1.40.0 realistic building art for the base three (Canaletto Market, *Figures Beneath the Walls of a City* for Walls, *A Military Camp in Slovenia* for Barracks) or a fallback colour panel for further catalogue types. It shows the building name, **Level x / y**, and an effect line where the data has one (for example `+1 gold / turn`, `+2 defence` or `Fortification 1`).
- **Tooltip:** hovering the card/button shows the building description, next-level cost/turns (or "At maximum level"), and a note: "Build upgrades this building." or "Build this building." (unbuilt) in BUILD, or "Repair restores or upgrades fortifications." in REPAIR.
- **Actions:** a per-card button shows **BUILD [cost]** for an unbuilt building, **UPGRADE [cost]** for a built one, **BUILDING** when that building is the province's active project, or **MAX LEVEL** at the catalogue maximum. It is enabled only when `can_start_build` passes: the province is owned, no project is underway, the building is below maximum and the treasury covers the cost. It calls `start_build` only when enabled (one project per province); a disabled card/button click is consumed without calling it or showing a toast. Clicking a card itself opens nothing new.
- **NEW BUILDING removed:** the button is gone from BUILD in v1.41.0. The full **building-works overlay** remains on the **B** key and the **hammer rail icon** (with BUILD/cost cards and one project per province); BUILD itself now shows the whole catalogue.
- **Empty/under-construction state:** with no standing buildings the tab still lists the whole catalogue at Level 0 (BUILD buttons; dimmed art), not an empty-state message. A province under construction shows the project card as **BUILDING** and its card line reads "Under construction - N turns".
- **What is unchanged:** costs, turns, effects, one project per province, project completion at End Turn, AI construction and building capture rules are unchanged. This release adds no demolish/cancel/queue and no world/save change; the full catalogue is also in the B overlay.

## 4. RECRUIT

- **Army header:** shows the army in the province with the format `[army name] - [strength] companies - [general]`, plus `(full)` at the strength cap (14). With no army, the tab says "No army is standing in this province." and, at an owned capital where Muster is allowed, offers **MUSTER 35**.
- **Unit cards:** four per page, each showing **one realistic soldier portrait** for the company's engine `battle_type` (Pikes, Swords, Crossbows, Cavalry) and **nothing else**: no stats, no text name, no count badge, no "in army" line, no hover tooltip. The card has a dark plate and an amber hover border; clicking the card (not the RECRUIT button) opens the unit-detail scroll. Further catalogue units reuse their archetype's portrait.
- **RECRUIT [cost]:** one button per card, using `recruit_cost_at(world, selected, type)` (the data recruit cost after any Barracks/recruitment discount); the button shows the coin icon and cost. It is enabled only when the province is owned, recruitment is enabled there (`recruitment_enabled_at`: the capital always, or a building whose `recruitment_unlock_level` is reached; base Barracks 1), the treasury covers the cost and the army is below the strength cap. A disabled click is consumed without calling `recruit_company_at` or showing a toast; when enabled it adds one company and one strength and spends the gold.
- **MUSTER 35:** available at the player's **capital** when owned and `can_muster` allows it (reinforce a non-full army, or raise a strength-4 army at a free capital tile with fewer than four living armies). It is not shown in RETRAIN, and is not a RECRUIT-card action.
- **SELECT ARMY:** shown when an army is in the province and it is not the currently selected army; clicking it selects that army (and keeps/aligns the selected province). The army shown by the tabs follows `army_in_province_for_ui`, so the panel prefers the selected army when there are several.
- **Not in this tab:** no per-unit dismiss, no new healing, no roster reordering and no change to the 14-strength cap or the company catalogue (any number of types from v1.40.0; the v1.38.0 16-type cap is gone).

## 5. RETRAIN

- **Purpose:** rebalance an existing army's company mix to the data default for its **current strength** (`default_composition(army.strength, world.company_defs)`), at the **same total strength**, without adding companies. It does not heal men, upgrade a company type, grant experience or change the roster total.
- **UI:** RETRAIN uses the same army header and the same single-soldier, four-per-page unit cards as RECRUIT, but shows **no RECRUIT buttons**. The cards still open the unit-detail scroll when clicked; types the army does not hold are dimmed. It has a **RETRAIN 25** button at the bottom-left and **SELECT ARMY** when the selected army differs. With no army it shows the no-army message and does not offer Muster.
- **Button gating and label:** with an army present, the button reads **STANDARD ROSTER** and is disabled when `army.companies == default_composition(army.strength, world.company_defs)` (already standard); otherwise it reads **RETRAIN 25** and is enabled only when the province is owned, recruitment is enabled there, the treasury has at least `kRetrainCost` (25) and the army is not already standard. A disabled click is consumed without calling `retrain_army` or showing a toast.
- **Headless command:** `retrain_army(World&, int province, int faction, int army_index)` in `src/world.cpp` (the UI only calls it when enabled; the command also rejects invalid ids, wrong owner, recruitment disabled off the capital and a finished campaign, and those boundaries are tested):
  - returns "There is no army here to retrain." if the army is absent, dead, of another faction or in another province;
  - returns "That province is not ours." if not owned;
  - returns "Retraining needs a building that enables recruitment outside the capital." if recruitment is not enabled there;
  - reports `[army] is already drilled to the standard companies.` without charging when the roster already equals the default composition (this check precedes the gold check; the UI path for this state is the disabled STANDARD ROSTER button, not a call);
  - returns "Not enough gold to retrain." when the treasury is below 25;
  - otherwise spends **25 gold**, replaces the roster with the default composition and returns `[army] retrained to the standard companies for 25 gold.`
- **No new state:** the result is derived/settled through the existing army roster and treasury; nothing new is saved and the save format remains v8. The 3D battle and auto-resolve formulas are unchanged.
- **Tests:** the new C++ tests force France's 9-strength army to `{9,0,0,0}` with treasury 100; retraining spends 25 (treasury 75), leaves companies equal to `default_composition(9)` and strength 9; a second call reports "already drilled"; with the roster forced back and treasury 5, it reports "Not enough gold". Boundary tests also cover invalid faction/province/army, wrong owner, recruitment disabled away from the capital, and campaign over.
- **Limits:** rebalancing only. It is not a healing/replacement/upgrade/experience system, there is no per-unit HP and no company-type upgrade path; Retrain is available wherever recruitment is enabled (capital or a qualifying building), not only at the capital.

## 6. Unit cards and the unit-detail scroll

- **Card face (v1.40.0):** one realistic single-soldier portrait chosen by the engine `battle_type`, on a dark plate with an amber hover border. **No stats, no text name, no count badge, no "in army" line and no hover tooltip.** The RECRUIT button below keeps its coin icon + cost. Card clicks open the detail scroll; RECRUIT-button clicks recruit (when enabled); clicking elsewhere in the panel does not open the scroll.
- **Opening:** click the unit card in RECRUIT or RETRAIN. The overlay is centred (up to 960×680; fits 1024×640) and is deliberately unlike the dark settlement panel: a **light parchment scroll with wooden rollers**.
- **Layout:** a large portrait on the left (the same single-soldier art, whole figure), the title **`[name] Company`** (e.g. **Pikes Company**), the subtitle **`unit_name - army name`**, then a right column headed **"Company details"** with these rows:
  - **Soldiers** — `companies × 10`, with "(N companies in this army)";
  - **Army strength** — the army's strength in companies;
  - **Recruit cost** — the company's data recruit cost per company;
  - **Melee attack**, **Missile attack**, **Range**, **Morale**, **Speed**, **Charge bonus** — the company's data stats (formatted);
  - **Battle type** — the engine archetype (`pikes`, `swords`, `crossbows`, `cavalry`, ...).
- Below the rows, a **Description** heading and paragraph read `CompanyDef.description`; if it is empty the scroll shows the generic fallback: "A company of [name] serving in the Italian wars. Its qualities are set by the campaign's data." The base four have authored descriptions; the field is optional, at most 1200 characters and rejects pipes/control characters. This is the only place the unit's description appears and the only place unit stats/description appear from a settlement card; the existing Army Roster and battle selected-company panel keep their own stat readouts.
- **Closing:** the **CLOSE** button, **Esc**, **Enter** (including keypad Enter) or **Space**. A mouse CLOSE click is consumed and the overlay reports that it closed by mouse, so the close click cannot reach the settlement tabs, map or END TURN. Keyboard close is unchanged. The scroll pauses the campaign loop while open.
- **No state:** the overlay reads the current army/company data and changes nothing; it is client-side and not saved. The 3D soldier/terrain models are still procedural and low-poly; this art pass does not make them photorealistic. Art provenance, per-archetype mapping and fallbacks are in [UNIT_ART.md](UNIT_ART.md).

## 7. REPAIR

- **What "repair" means here:** fortification rebuilding/upgrading through the **existing construction project system**, not a separate damage model. There is still no building-destruction state, no separate damage meter and no repair resource.
- **Cards:** REPAIR shows the existing built building cards only, with the new realistic public-domain base art (see [UNIT_ART.md](UNIT_ART.md)). A building with `fortification_per_level > 0` and a level below its maximum gets **REPAIR [cost]** (the next-level data cost); other buildings show **INTACT**; the active project shows **REPAIRING** and its card line reads "Under construction - N turns". Hovering a card/button shows the building tooltip with description, next-level cost/turns and "Repair restores or upgrades fortifications."
- **What qualifies:** e.g. Walls at 1/3 after bombardment/siege reduction, or a fortification below its later levels, can be repaired/upgraded one level. A normal non-fortification building is not repairable here and shows INTACT. Because the card list is existing buildings only, an unbuilt fortification at level 0 is not listed in REPAIR; start it from the B catalogue.
- **Mechanics:** a REPAIR click goes through the same `can_start_build`/`start_build` path only when its button is enabled: owned province, no project underway, below maximum and enough gold; it starts the next level and obeys one project per province, the data cost/turns, project completion at End Turn and the usual construction messages. A disabled click is consumed without calling `start_build` or showing a toast. While any project is underway, other REPAIR/UPGRADE buttons are disabled and the active card shows REPAIRING (or BUILDING in BUILD).
- **Unchanged:** bombardment, siege reduction, capture, Walls defence and settlement battles are unchanged; "Repair" is only the UI name for rebuilding/upgrading the next fortification level.

## 8. Icon-first shell

- **Old top bar removed:** the full-width 76 px top bar is no longer drawn; its old drawing helper is unused. The old province-panel helper is also unused. The new shell uses compact icons and short labels rather than long text rows.
- **Bottom bar:** compact wood bar anchored at the **left edge**, max **760 px** wide (and no wider than the available space before the hourglass End Turn button), **54 px** high. It contains, left to right: power crest (or monogram fallback), faction name, date (year and season), coin icon + treasury, arrow icon + income, shield icon + province count, and the **F1 scroll button**. The F1 button opens the field manual.
- **END TURN:** a compact **68×50 dark ink button** pinned at the **bottom-right** of the screen (not in the bar); it has no "END TURN" text. A bright **33 px amber hourglass** and thin gold ring stand out against the dark button; on hover the button turns amber with a dark icon. Hovering shows the tooltip **"End Turn (finish the season)"**. It is the only End Turn control. The F1 manual lists the key as **Hourglass** with the End Turn explanation.
- **Right-edge icon rail:** 44 px icon buttons at `x = width - 52`, above the bottom bar. From top to bottom: **hammer = Building works (B)**, **folded map = Faction map (V)**, **family tree = Family tree (C)**, and **roster = Army roster (R)**, the last shown only when the selected province has one of your armies. Hover shows a tooltip with the key letter. Building works via the rail/B still requires an owned selected province (otherwise the existing toast asks you to select one).
- **Icons:** original code-drawn line icons (hammer, map, tree/family, roster/scroll, coin, arrow, shield, capital, hourglass, F1 scroll); no third-party icons. Most header statistics, tabs and actions use icons + short labels; the old top-bar function is unused.
- **Toast:** at **y = 92** at the top centre. The old bottom control-hint strip is removed; the F1 manual replaces it.
- **Layout:** the settlement panel, bottom bar, END TURN and side rail are laid out for 1600×900 and checked live at 1024×640; the panel/cards/rail fit. The shell change does not alter any campaign rule.

## 9. F1 field manual

- **Open:** press **F1** or click the **F1** scroll button on the bottom bar. It is available on the campaign when no modal is active. It pauses the campaign loop in its own overlay.
- **Content:** parchment/wood scroll titled **FIELD MANUAL** with **22 shortcut rows**, each a keycap-style label and a description: mouse selection/movement, right-drag orbit, wheel zoom, WASD/arrow pan, **1 2 3 4** settlement tabs, **[ ]** card pages, **B** full building catalogue, **C** family tree, **V** faction map, **R** army roster, **F5 / F9** save/load, **F1** manual, **F** fight, **A** auto-resolve, **B / S** bombard/begin siege, **Esc** cancel/close/leave, **M** mute, **Hourglass** for End Turn, heraldic crests, settlement tabs (Build/Repair summary) and Recruit/Retrain (25 gold rebalance).
- **Scroll:** mouse wheel, **Up / Down**, and the **12 px scrollbar track** (click or drag) move the list. The footer shows the visible range, e.g. `1 - 16 of 22`, and the scrollbar thumb tracks the position. The panel adapts its height on smaller windows.
- **Close:** **F1**, **Esc**, **Enter**, or the **CLOSE (ESC)** button. A mouse close click is consumed: `run_shortcuts_overlay` reports that it closed by mouse, and the F1-key and F1-button open paths set the input guard so the close click cannot fall through to END TURN, the settlement tabs or the map rail. Keyboard close (F1/Esc/Enter) is unchanged. The old control-hint strip is gone.
- **No game state:** the manual is client-side reference only; it saves nothing and changes no campaign values.

## 10. Screenshots and provenance

All captures are 1600×900 of the current v1.42.0 client (final visuals). **No natural-play screenshot was taken**; the UI is client-side and there is no headless screenshot or art test. **BUILD** (`settlement-buildings.png`) is a **fresh campaign** (Milan/Lombardy unbuilt, final v1.42 visuals): Market 0/3 BUILD 40, Walls 0/3 BUILD 50, Barracks 0/3 BUILD 35, no NEW BUILDING; it also shows natural terrain/fog/sun. **REPAIR** (`settlement-repair.png`) remains a **crafted save loaded via F9** with Lombardy's Market, Walls and Barracks each at level 1 and a crafted full-explored memory line (not natural progress); Walls 1/3 shows REPAIR; final v1.42 visuals. The recruit/retrain shots use the same session as each other; the recruit shows the single-soldier cards, and the retrain shot shows the disabled **STANDARD ROSTER** button. The new [unit-detail.png](screenshots/unit-detail.png) is the overlay after clicking the Pikes card. The field manual is the F1 overlay. The new [campaign-natural.png](screenshots/campaign-natural.png) is a separate **crafted full-explored F9 save** (not natural play). Earlier v1.38 captures with cartoon group cards, icon stats, count badges or unit tooltips are superseded.

![v1.41 settlement BUILD tab from a fresh campaign: unbuilt Market 0/3 BUILD 40, Walls 0/3 BUILD 50, Barracks 0/3 BUILD 35, no NEW BUILDING button, natural terrain/fog/sun](screenshots/settlement-buildings.png)

*BUILD tab (fresh campaign): Lombardy's unbuilt Market Level 0/3 BUILD 40, Walls 0/3 BUILD 50 and Barracks 0/3 BUILD 35 with dimmed art; no NEW BUILDING button. Natural terrain/fog, the sun, compact bottom bar, F1 button and right rail are visible.*

![v1.41 settlement RECRUIT tab: The Royal Army with four single-soldier unit cards and RECRUIT buttons, no stats](screenshots/settlement-recruit.png)

*RECRUIT tab: one soldier per card, no stats/name/count; RECRUIT 8/9/9/12 buttons, MUSTER 35, SELECT ARMY. Clicking a card opens the detail scroll.*

![v1.40 settlement RETRAIN tab: single-soldier cards, disabled STANDARD ROSTER, SELECT ARMY](screenshots/settlement-retrain.png)

*RETRAIN tab: the same single-soldier cards, no RECRUIT buttons; the already-standard army shows the disabled **STANDARD ROSTER** button and SELECT ARMY.*

![v1.40 unit detail scroll for Pikes: large Vecellio soldier portrait, "Pikes Company", Company details rows and Description](screenshots/unit-detail.png)

*Unit-detail scroll (Pikes card): the large portrait, title "Pikes Company", subtitle "Pike Block - The Royal Army", Company details rows (Soldiers 30 (3 companies in this army), Army strength 9, Recruit cost 8, Melee 1.9, Missile 0.0, Range 0.0, Morale 88, Speed 2.5, Charge 1.0, Battle type pikes) and the authored Description.*

![v1.40 settlement REPAIR tab with new building art, Walls REPAIR 95, Market/Barracks INTACT and tooltip](screenshots/settlement-repair.png)

*REPAIR tab (crafted save): Walls below maximum shows REPAIR 95; Market and Barracks show INTACT; hovering a card shows the description, next-level cost/turns and repair note.*

![v1.41 F1 field manual overlay: keycap rows 1–16 of 22, scrollbar and CLOSE (ESC)](screenshots/field-manual.png)

*F1 field manual: rows 1–16 of 22 visible, scrollbar at the right, footer `1 - 16 of 22`, CLOSE (ESC). Wheel/Up/Down/scrollbar drag scroll to rows 17–22, including the Hourglass End Turn row.*

The 1024×640 layout was checked live by resizing the window (panel, cards, bar and rail fit; the capture is black outside 1024×640). It was not committed as a new screenshot; the six files above are the 1600×900 captures. New unit/building art provenance and public-domain caveats: [UNIT_ART.md](UNIT_ART.md).

## 11. Verification, limits and next

**Verification (v1.41.0):** **C++ 3/3** (including the new adjacent-region movement test), **tools 17/17**, GUI self-test; `--check-scenario` base 1508, 1512, 1521, `small_test` and `large_test`. Manual Xvfb: fresh-campaign BUILD at Level 0 with BUILD 40/50/35 and no NEW BUILDING, crafted-save REPAIR Walls 1/3, F1 wording, natural terrain, two-colour borders, flat river ribbons, sun/projected shadows, horizontal rings and adjacent-region move. No headless visual/shader tests. The world tests include the Retrain tests and boundaries above, the Pikes description and non-empty built-in company descriptions, plus the v1.40.0 custom-map/save/explored tests (not UI tests). Manual Xvfb checks: RECRUIT single-soldier cards, clicking Pikes to open the unit-detail scroll, RETRAIN with disabled STANDARD ROSTER, the new building art and building tooltips, F1, tabs 1–4, scrollbar drag, F1 CLOSE consumed and the 1024×640 resize. No new headless UI or art tests; no AI-turn/battle capture. No natural-play screenshot.

**Limits:**
- **REPAIR** = fortification rebuilding/upgrading through the existing project system; no separate damage/destruction model, no repair resource, no cancel/queue.
- **RETRAIN** = rebalancing to the data default for the current strength; not healing, upgrades, experience, company-type changes or new companies. It costs 25 gold when not already standard and is gated by ownership, recruitment availability and treasury.
- **BUILD** lists the whole catalogue (unbuilt Level 0/BUILD, built UPGRADE); REPAIR lists built buildings only. The full overlay remains on B/hammer; the NEW BUILDING button is removed. The base three have the new realistic art; further catalogue building types use the fallback colour panel.
- **Unit cards:** settlement RECRUIT/RETRAIN cards show only the single-soldier portrait and open the detail scroll on click; no stats/count/name/tooltip on the card. The Army Roster and battle selected-company panel keep their existing stat readouts. Further catalogue units reuse their `battle_type` portrait; per-unit-id art is not supported yet. Older cartoon unit cards remain fallbacks; buildings use the fallback card for extra types.
- **Paging:** 3 building cards per page for BUILD/REPAIR, 4 unit cards per page for RECRUIT/RETRAIN; catalogue counts have no caps from v1.40.0 (previously 32 buildings and 16 unit types). No per-unit HP.
- **Art:** the new base unit/building art is historical **public-domain** material, not original illustrations and not exact portraits of the game's companies; cropped/toned, with provenance in [UNIT_ART.md](UNIT_ART.md). Icons/shell and 3D soldiers/terrain remain original procedural work; no claim that they are photorealistic.
- **Map:** the map is data from v1.40.0 (base Italy 160×160 with 12 provinces; any map size/province count, powers minimum 2/no cap; one settlement per province). This guide covers the settlement UI, which is unchanged by map size aside from the map-scaled 3D; see [MAP_DATA.md](MAP_DATA.md).
- **Saves:** still **v8**. This UI adds no saved state: retrain changes only the existing roster/treasury; the field manual, tabs, pages, detail scroll and unit descriptions are client-side/data presentation and not saved. The v1.40.0 save change is the shared optional `map <id> <w> <h> <count> <hash>` line after `campaign` and dynamic `explored` memory (see [MAP_DATA.md](MAP_DATA.md)); old saves load under the active map.

**Next:** further battle/campaign depth and the remaining limits. v1.41.0 adds construction/natural-look/sun/ring/movement polish; see [ROADMAP.md](ROADMAP.md) item 43 and [CONSTRUCTION.md](CONSTRUCTION.md), [UNITS.md](UNITS.md), [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md), [FOG_OF_WAR.md](FOG_OF_WAR.md) and [UNIT_ART.md](UNIT_ART.md).

## 12. Index

| Section | Link |
|---|---|
| What changed | [1](#1-what-changed) |
| Settlement panel | [2](#2-settlement-panel) |
| BUILD | [3](#3-build) |
| RECRUIT | [4](#4-recruit) |
| RETRAIN | [5](#5-retrain) |
| Unit cards and the unit-detail scroll | [6](#6-unit-cards-and-the-unit-detail-scroll) |
| REPAIR | [7](#7-repair) |
| Icon-first shell | [8](#8-icon-first-shell) |
| F1 field manual | [9](#9-f1-field-manual) |
| Screenshots and provenance | [10](#10-screenshots-and-provenance) |
| Verification, limits and next | [11](#11-verification-limits-and-next) |
