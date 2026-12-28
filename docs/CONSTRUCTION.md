# Construction and economy

**v1.41.0 current state:** the settlement BUILD tab now lists the **whole building catalogue** (3/page), like recruitment lists all unit types: unbuilt buildings show Level 0/3, dimmed art and **BUILD <cost>**; built ones show their level and **UPGRADE <cost>**; still one project per province, disabled when busy/max/not owned; clicking a card opens nothing new. **NEW BUILDING is removed** from BUILD; **B** and the hammer rail still open the full Workshops overlay. **REPAIR** remains built-buildings-only (fortification below max = REPAIR; other built = INTACT). No world/save change. **No count cap** on building types (minimum 1; v1.30.0 cap was 32); per-building levels stay 1–20, one project per province. Building descriptions appear in the building-card tooltip; map/province count is data (no upper cap; base map twelve provinces; one settlement per province). See [SETTLEMENT_UI.md](SETTLEMENT_UI.md) and [MAP_DATA.md](MAP_DATA.md).

**v1.40.0 state:** `building_types` has **no count cap** (minimum 1; the v1.30.0 cap was 32); per-building levels stay 1–20, and one project per province remains. Building descriptions appear in the building-card tooltip. The map/province count is data (no upper cap, one settlement per province; base map twelve provinces) and company/building catalogues are uncapped; see [MAP_DATA.md](MAP_DATA.md).

The Italian Wars has a small province development layer. Select one of your provinces and press **B** (or click the **hammer** rail icon) to open the Workshops of Italy; from v1.41.0 the settlement panel's **BUILD** tab itself lists the whole catalogue (unbuilt BUILD / built UPGRADE); **B**/hammer opens the full overlay and the NEW BUILDING button is gone. Since v1.30.0 the building catalogue is scenario data: the base game still has Market, Walls and Barracks, while a mod can add any number of building types (v1.40.0 removed the 32-type cap) with their own levels and effects. The core rule is still one project per province at a time.

![The Workshops of Italy, page 2/2 of a 4-building mod, showing Cathedral at level 0/4](screenshots/build-catalogue.png)

## Table of contents

1. [The building catalogue](#1-the-building-catalogue)
2. [Effects and province rules](#2-effects-and-province-rules)
3. [Projects, AI and saves](#3-projects-ai-and-saves)
4. [Build overlay and interface](#4-build-overlay-and-interface)
5. [Limits and next](#5-limits-and-next)
6. [Controls](#6-controls)
7. [Index](#7-index)

## 1. The building catalogue

`building_types` in the scenario is an array of **1–32** buildings. Each building has a stable `id` (unique, at most 64 characters, free of commas/pipes/control characters) and a `name` (non-empty, at most 64 characters, free of pipes/control characters; commas are allowed in names). `costs` and `turns` are equal-length arrays of 1–20 integers: their length is that building's maximum level. `costs` entries are 0–100000 and `turns` entries 1–100. The optional `description` is parsed and stored but **reserved** — it is not shown in the overlay, province panel or prompts. Effects are optional and default to 0. The full editable shape and examples are in [docs/CONTENT_MODDING.md](CONTENT_MODDING.md#3-buildings).

The base game/sample catalogue keeps the three familiar buildings, now with explicit descriptions and effect fields:

| Base building | Cost (level 1 / 2 / 3) | Turns (1 / 2 / 3) | Effects |
|---|---|---|---|
| **Market** | 40 / 80 / 140 | 2 / 3 / 4 | `income_per_level: 3` — +3 income per level in that province |
| **Walls** | 50 / 95 / 160 | 2 / 3 / 4 | `defence_per_level: 2`, `fortification_per_level: 1` — +2 defence per level and one fortification level per level |
| **Barracks** | 35 / 75 / 125 | 2 / 3 / 4 | `recruitment_discount_per_level: 1`, `recruitment_unlock_level: 1` — level 1 enables recruitment outside the capital; levels 2/3 discount companies by 1/2 |

Costs and turns are per next level: buying level `n` uses entry `n` of the arrays. A building's maximum level is the array length; there is no shared fixed max. Starting levels are per province under `provinces[].buildings`, keyed by building id; missing ids mean level 0. Unknown ids and levels above that building's max are validation errors.

**Legacy mapping:** the first three catalogue indices still correspond to the province's legacy `market`, `walls` and `barracks` fields and save slots. The base catalogue is those three in indices 0–2, so base saves and behaviour are unchanged. Buildings at indices 3+ use `Province.extra_buildings` and a 10th save field (section 3). Reordering or replacing the first three definitions across saves with different catalogues remains best-effort under the WIP save policy.

## 2. Effects and province rules

- **Income:** `province_income` is base income plus every building's `level × income_per_level`; the faction total sums that. There is no hardcoded `market × 3` path. Income is collected at the start of each turn; a Market finished at the end of a season raises income from the next turn.
- **Defence:** `defence_per_level` adds to the province's defence strength (`defense_strength`, used by auto-resolve and pre-battle comparisons) and adds defender companies in a fought 3D battle. Walls are the base defence building.
- **Fortification (the siege wall pool):** `fortification_per_level` is separate from defence. A province's fortification level is the sum of `level × fortification_per_level`; it counts as walled for bombardment/siege and AI targeting only while that total is above 0. Bombardment and each siege turn remove one level from the highest-level fortification building. The attack modal and HUD show **Fortification N**, not "Walls". For the AI's blocking-defender estimate, only the defence of buildings with `fortification_per_level > 0` is removed from post-wall defence; permanent defence from non-fortification buildings (for example a Cathedral with `defence_per_level`) still counts. A test guards this: Walls 2 plus a defence-only Cathedral 1 with the French army (strength 9) on the capital and Venice at 12 does not invest. Base Walls has both `defence_per_level: 2` and `fortification_per_level: 1`, reproducing the old wall behaviour; a custom Keep can add fortification without being the Market/Walls/Barracks id.
- **Recruitment:** a non-capital province can recruit when any building reaches its `recruitment_unlock_level`; the capital can always recruit. Base Barracks unlocks at level 1. Discounts sum `max(0, level − 1) × recruitment_discount_per_level` across the catalogue and are clamped at 4 gold; base Barracks gives 1 gold at level 2 and 2 gold at level 3. An army must be present in the province; Muster remains capital-only and costs 35 gold.
- **Projects and capture:** one project per province, paid up front and finishing at the end of the listed seasons; a captured province keeps its buildings. Starting an extra building uses its catalogue index as the project type. Buildings survive capture; no demolish, cancel, repair, capture damage or queue exists.
- **Legacy inference:** for scenarios without the new fields, fortification 1 is inferred only for a building whose id is exactly `walls`; unlock level 1 is inferred for a building whose id is exactly `barracks`, regardless of whether it has a discount. No other old building gets fortification or unlock inferred from its effects. Explicit fields always win, and new buildings that want recruitment must set `recruitment_unlock_level` explicitly; other buildings default to no fortification/unlock.

## 3. Projects, AI and saves

- **AI:** AI powers build too — one project per power per turn, keeping a 40-gold reserve. They iterate the whole catalogue, skip maxed buildings and candidates whose next cost plus the 40-gold reserve exceeds the treasury, choose the lowest current level among the **affordable** candidates (content order on ties), prefer the capital and then other owned provinces. An unaffordable extra building therefore no longer blocks a base upgrade. AI still does not recruit individual companies outside Muster and does not bombard.
- **Saves:** format **v8** with the same header. Province lines keep the previous nine fields; when the catalogue has more than three buildings, a **10th optional field** appends a comma-separated list of the extra building levels for indices 3+ in order. Older nine-field saves load with extra buildings at level 0; base saves (three buildings) are unchanged. A saved project can target an extra building index. Changing/reordering the first three building definitions across loads is best-effort under the WIP save policy.
- **Runtime:** `World.building_defs` holds the catalogue; `Province.extra_buildings` holds indices 3+. Helpers `building_level`/`set_building_level`, `building_max_level`, `fortification_level`/`reduce_fortification`, `building_cost`/`building_turns` and `province_income` use the catalogue.

## 4. Build overlay and interface

- **B** or the hammer rail icon opens the Workshops; **B**/**Esc** closes it. From v1.41.0 the settlement BUILD tab lists the whole catalogue itself and the NEW BUILDING button is removed; B/hammer remain the full overlay. The overlay pauses the campaign logic while open.
- The overlay paginates **three buildings per page**, with **Left/Right** (arrow keys) and a `Page N / M (Left / Right)` indicator at the top right. The hint lists the closing keys and "one project per province"; effects come from scenario data.
- Each card shows the building name, `Level n / max`, its current effect text, the next gold/turn cost or `Maximum level`, and BUILD/MAX LEVEL/BUSY. Only the base three buildings have card art; extra buildings (or a missing texture) use the generic coloured fallback card.
- At v1.30.0 (pre-v1.38) the province panel listed every building's name and level; it no longer used the old `M/W/B` abbreviations and truncated at 418px. From v1.38.0 the settlement panel's **BUILD**/**REPAIR** tabs show existing buildings as cards (Level x / y, effects; 3 per page); the old province-panel helper is unused. The attack modal's wall line reads **Fortification N**.
- **Screenshot:** [build-catalogue.png](screenshots/build-catalogue.png) shows a 4-building mod's page 2/2 with Cathedral at level 0/4 and the generic fallback card, 1600×900.
- **Realistic building art (v1.40.0):** the three base building cards now use public-domain historical art — Canaletto's *The Piazza San Marco in Venice* (Market), *Figures Beneath the Walls of a City* (Walls; Walters 37.749) and *A Military Camp in Slovenia* from the 1553 frieze “Ces Moeurs et fachons de faire de Turcz” (Barracks) — built by `tools/build_building_art.py`; provenance in [UNIT_ART.md](UNIT_ART.md). Cards keep their text and tooltips. Further catalogue types still use the fallback colour card; old cartoon building cards are no longer the base art. No crafting rule changed.
- **Settlement BUILD/REPAIR tabs (v1.41.0):** the left-edge settlement panel's **BUILD** tab lists the **whole building catalogue** (3/page) — building card art/fallback, name, Level x/y, effect, and **BUILD [cost]** (Level 0, dimmed art) / **UPGRADE [cost]** / **BUILDING** when it is the project / **MAX LEVEL**. Buttons are disabled when a project is underway, at maximum, the province is not owned or the treasury is short. **NEW BUILDING is removed**; B/hammer still open the full overlay. **REPAIR** lists built buildings only; a building with `fortification_per_level > 0` and level below its maximum shows **REPAIR [next cost]**, other buildings **INTACT**, and the active project **REPAIRING** with its "Under construction - N turns" line. REPAIR calls the existing `start_build` path only when its button is enabled (owned, no project, below maximum, affordable) and obeys one project per province and data costs/turns; a disabled button click is consumed without calling `start_build` or showing a toast; it is fortification rebuilding/upgrading, not a new damage/destruction model. An unbuilt level-0 fortification is not listed in REPAIR (start it from the B catalogue). Empty states read "No buildings yet. Start a new building below." and "No buildings stand here to repair." Building cards (base art now public-domain historical art) keep their text (name/Level/effects) and add a hover tooltip with the description, next-level cost/turns (or at-maximum note) and a build/repair note. Cards page 3 at a time with `[` / `]`. The B overlay's own three-per-page Left/Right controls are unchanged. Guide: [SETTLEMENT_UI.md](SETTLEMENT_UI.md).
- **Multi-army field battles (v1.37.0):** field-battle support does not change construction, buildings, garrisons/defence or settlement battles. Supporting armies auto-join **field** battles only; settlement attacks/sieges still use the settlement-tile army + garrison/walls/river, and the BUILD overlay/settlement rules are unchanged. See [MULTI_ARMY.md](MULTI_ARMY.md).
- **Fog of war (v1.36.0):** the three-state explored-memory overlay does not change construction. A province whose settlement is remembered or unseen can still be selected through a **live-visible** border tile, and the BUILD overlay/settlement rules work normally for the selected province; remembered-only provinces cannot be selected, remembered tiles are not clickable, and a remembered town/label is view-only. The overlay dims remembered/unseen land only; ownership borders, rivers, the 2D faction map and the selected ring rule are unchanged. See [FOG_OF_WAR.md](FOG_OF_WAR.md).

## 5. Limits and next

- The first three indices remain the legacy market/walls/barracks fields and save slots; indices 3+ are appended, and reordering the first three across saves is best-effort.
- Effects are a closed vocabulary: income, defence, recruitment discount, recruitment unlock and fortification. No prerequisites, requirements, per-building unit unlocks, unique buildings/wonders, localisation/display names or description display; only three base building-card artworks exist.
- Units are data: any number of company types (v1.40.0; v1.32.0 had 1–16) over four engine battle archetypes; powers are data (minimum 2, no upper cap from v1.40.0; base/1512 four, 1521 five); provinces, map size and company/building counts are data with no caps from v1.40.0 (base map twelve provinces; one settlement per province); rectangular map grids, no map registry. v1.40.2 removed the loader's arbitrary >100,000-cell map-size rejection (only overflow/memory/PNG limits remain). Campaign packs are data within that frame from v1.31.0 (base 1508 plus the 1512 and 1521 examples; each is a full scenario, so its building catalogue and unit catalogue must be included in that file), and no power/province/map expansions exist yet. One project per province; the AI picks the lowest-level affordable building. v1.41.0's BUILD tab lists the whole catalogue (REPAIR stays built-only); REPAIR is fortification rebuilding/upgrading through the existing project system, not a damage model, and there is still no demolish/cancel/queue or capture damage. From v1.33.0 mods may be full-scenario, patch-only (`data/patches/*.json` partial scenarios layered onto the active scenario) or campaign-only (see [ADDONS.md](ADDONS.md)); full-scenario last-wins remains for the scenario itself.
- **Next:** further battle/campaign depth and the remaining limits. Data-driven maps/no caps shipped in v1.40.0; v1.41.0 adds whole-catalogue BUILD, natural terrain/borders, flat rivers, sun/shadows and adjacent-region movement. The v1.38.0 settlement UI/Retrain, v1.37.0 multi-army field battles and v1.36.0 explored-memory fog are in; powers/provinces/maps are data, and the unit catalogue arrived in v1.32.0 and campaign packs in v1.31.0. See [ROADMAP.md](ROADMAP.md), [UNITS.md](UNITS.md) and [CONTENT_MODDING.md](CONTENT_MODDING.md#3-buildings).

Verification for v1.30.0: C++ 3/3 tests, tools 10/10, GUI self-test; base and sample scenarios validate. The headless building test adds a fourth Cathedral (costs 60/120/150/200, turns 1/1/2/2, income 2, defence 1, starting level 1), checks level/max/income, project start/completion and save/load of the extra level, and adds a Keep fortification building with `reduce_fortification` checked. The tools test adds a valid fourth building, rejects unknown/over-level/duplicate data, and now also rejects a comma in a building id (validator matches C++). An AI blocking-defender stall regression adds a defence-only Cathedral (Walls 2, Cathedral 1) and checks that Venice at 12 does not invest against the French army at 9 on its capital. Manual 1600×900 checks covered overlay page 1 and page 2; a page-indicator overlap was found and fixed, and the current screenshot is the record. The panel truncation change has no new visual capture and is code-checked only.

## 6. Controls

- **B** or the hammer rail icon: open the full Workshops overlay for the selected owned province; the settlement panel's BUILD tab lists the whole catalogue (BUILD/UPGRADE); NEW BUILDING was removed in v1.41.0.
- **Left/Right**: change build-overlay page when the catalogue has more than three buildings.
- **B** / **Esc**: close the overlay.
- **Settlement panel:** **1–4** switch BUILD/RECRUIT/REPAIR/RETRAIN; **`[` / `]`** page the active building/unit card list; **BUILD**/**UPGRADE**/**REPAIR** start the next level through the existing project rules; the full B overlay is on B/hammer.
- RECRUIT/RETRAIN: at your capital or a province with an unlocking building, with an army present.

## 7. Index

| Section | Link |
|---|---|
| The building catalogue | [1](#1-the-building-catalogue) |
| Effects and province rules | [2](#2-effects-and-province-rules) |
| Projects, AI and saves | [3](#3-projects-ai-and-saves) |
| Build overlay and interface | [4](#4-build-overlay-and-interface) |
| Limits and next | [5](#5-limits-and-next) |
| Controls | [6](#6-controls) |
| Index | [7](#7-index) |
