# Content modding — powers, patches, units, campaigns, buildings, characters, traits, ancillaries and names

**v1.40.0 current state:** the number of powers has **no upper cap** (minimum 2), and provinces/settlements, map size, company types and building types are uncapped too; the base map still has twelve provinces and the four engine battle types remain fixed. One settlement per province, army cap 4, four engine battle archetypes/four base crest slots and per-building max level 20 remain. A scenario can select a map with optional `"map"` (directory/map.json path; base `maps/italy_1508`; custom fixture `small_map`); `map.json` defines the grid/province ids/palette/sea/PNGs/rivers, and scenario `provinces` must match it in order/count. Map data, validation and saves: [MAP_DATA.md](MAP_DATA.md).

v1.34.0 was the **sixth content-moddability slice**: it made the number of powers scenario data (then 2–8) on the then-fixed twelve-province map, with a five-power 1521 example (v1.40.0 removes the upper caps and makes the map data; see the current-state note above); `make_world` also sets the campaign year before seeding characters, so later-year commanders age correctly. v1.33.0 was the fifth slice: mods can ship additive `data/patches/*.json` partial scenarios, patch-only and campaign-only mods are possible, shorter positional matchup rows are accepted, and `--check-scenario` validates the merged result. v1.32.0 made the scenario's `companies` array a 1–16 unit-type catalogue with a `battle_type`, data names/costs/shares/stats and array/object matchups. v1.31.0 made campaigns data files with a campaign identity line, v1.30.0 added the data-driven building catalogue (1–32 buildings, per-building levels/costs/turns, income/defence/recruitment/fortification effects and optional extra construction slots), and v1.29.0 added data-driven traits, ancillaries, automatic starting-trait rules, newborn name pools and explicit character traits/ancillaries. Adding a unit, campaign, building or character now needs JSON edits and a validation run, not an engine source change.

This guide covers all six slices. The four engine battle types (and their mechanics/models/cards), the twelve-province count and the Italy map geometry remain fixed; powers are data from v1.34.0 (2–8), campaigns vary start settings and content within that frame, and a scenario may vary its company catalogue. See [POWERS.md](POWERS.md). See [What is still fixed and next](#13-what-is-still-fixed-and-next). Full unit detail is in [UNITS.md](UNITS.md) and the patch/mod-type guide is in [ADDONS.md](ADDONS.md).

## Table of contents

1. [What is data-driven in v1.34.0](#1-what-is-data-driven-in-v1340)
2. [Where content lives and how to validate it](#2-where-content-lives-and-how-to-validate-it)
3. [Buildings](#3-buildings)
4. [Campaigns](#4-campaigns)
5. [Units and company types](#5-units-and-company-types)
6. [Additive patches and partial mods](#6-additive-patches-and-partial-mods)
7. [Traits and ancillaries](#7-traits-and-ancillaries)
8. [Trait rules](#8-trait-rules)
9. [Name pools](#9-name-pools)
10. [Character records](#10-character-records)
11. [Worked example: a lucky trait, a crown, a name, a character](#11-worked-example-a-lucky-trait-a-crown-a-name-a-character)
12. [Effects, saves and unknown names](#12-effects-saves-and-unknown-names)
13. [What is still fixed and next](#13-what-is-still-fixed-and-next)
14. [Validator and schema reference](#14-validator-and-schema-reference)
15. [Index](#15-index)

## 1. What is data-driven in v1.34.0

Campaigns are complete scenario JSON files: the base `assets/data/italy_1508.json`, additional files under `assets/data/campaigns/` and each active mod's `data/campaigns/` (selected with `--campaign`; see [Campaigns](#4-campaigns)). Each scenario carries these scenario, building and character-content sections:

| Section | What it controls |
|---|---|
| `powers` | The power list (v1.34.0): **2–8** powers per scenario, each with id/name/army_name/seat/color/capital_province/starting_strength/starting_provinces/three taglines. Every power needs a unique capital it owns; `starting_provinces` must match owned provinces; power ids resolve province owners and character factions; a character's faction index is the power order. The base/1512 files use four, the 1521 example five. See [Powers](#powers-and-the-2-8-catalogue). |
| Campaign file identity (`id`, `title`, `year`, start settings) | A complete scenario under `assets/data/campaigns/` or a mod's `data/campaigns/`; selected by `--campaign <id>`; `id` is also the save identity (1–64 letters/digits/`_`/`-`/`.`), and `title` is display text (1–80 chars, no pipes/control) shown uppercased/fitted; `year`, season, treasury and starting strengths drive the start. |
| `data/patches/*.json` | Additive partial-scenario patches (v1.33.0): allowed top-level sections merge by id/name/command into the active scenario, then the merged result is fully re-parsed. See [Additive patches](#6-additive-patches-and-partial-mods). |
| `companies` | The unit catalogue (v1.32.0; shorter rows v1.33.0; optional description v1.40.0): 1–16 unit types, each with a strict id, name/short_name/unit_name, optional `description` (max 1200 chars, shown in the unit-detail scroll), `battle_type` (one of four engine archetypes), recruit cost, default share, stats and an array (up to N) or target-id object `matchup` row. See [Units](#5-units-and-company-types). |
| `building_types` | The building catalogue: 1–32 buildings, each with an id, name, optional reserved description, 1–20 cost/turn levels and optional closed-vocabulary effects. The first three indices map to the legacy market/walls/barracks fields and save slots; indices 3+ are extra buildings. |
| `provinces[].buildings` | Starting levels keyed by any building id; missing = 0, validated against that building's max level. |
| `traits` | Trait definitions: name, optional reserved description, command and morale effects. |
| `ancillaries` | Ancillary definitions with the same shape and effect ranges. |
| `trait_rules` | Automatic starting-trait assignment for each base Command 1–5: which traits/ancillaries a Captain, a newborn or a character with no explicit lists receives. |
| `name_pools` | Male and female given-name pools for newborn characters. |
| `characters[].traits` / `characters[].ancillaries` | Optional explicit lists for an initial character; an explicit list (including an empty one) is preserved at seed. |

The building engine exposes `World.building_defs`, `Province.extra_buildings`, `building_level`/`set_building_level`, `building_max_level`, `fortification_level`/`reduce_fortification`, and `building_cost`/`building_turns`. The character engine exposes `World.trait_defs`, `World.ancillary_defs`, `World.trait_rules`, `World.male_names` and `World.female_names`; `character_bonus(world, army)`, `effective_command(world, army)` and `battle_morale_bonus(world, army)` resolve character effects from definitions **by name**. Building and character effects use an engine-owned vocabulary; adding a new effect kind still needs engine work.

**Not data-driven yet:** the twelve-province count and map geometry are still fixed; powers are data (2–8) from v1.34.0; the four engine battle archetypes, their mechanics and their models/cards stay engine-side. Campaigns are data files within that frame: no custom map, victory conditions or starting-army compositions; no in-game chooser; no campaign-local overlay except additive patches. Mods may now be patch-only or campaign-only (v1.33.0); assets and scripts stay separate overlay/script mechanisms. There is no locale/display-name separation (names are keys), no building prerequisites/requirements or per-building unit unlocks, no trait/ancillary acquisition during play, and no building/character description display. Family templates remain the fallback for scenarios without `characters`.

## 2. Where content lives and how to validate it

The base game reads [`assets/data/italy_1508.json`](../assets/data/italy_1508.json). Additional campaigns are `*.json` under `assets/data/campaigns/` (the example is [`assets/data/campaigns/italy_1512.json`](../assets/data/campaigns/italy_1512.json)) and under each active mod's `data/campaigns/`; run one with `--campaign <id>` or test a file directly with `--scenario <path>`. A mod can ship its own scenario at `data/scenario.json`; the sample mod is [`tools/iw_examples/sample-mod/data/scenario.json`](../tools/iw_examples/sample-mod/data/scenario.json). Run a mod with `--mod <mod-dir>`. Campaign files use the same building and character-content sections.

Validate a scenario file:

```sh
python3 tools/iwmod.py validate-scenario assets/data/italy_1508.json
python3 tools/iwmod.py validate-scenario assets/data/campaigns/italy_1512.json
python3 tools/iwmod.py validate-scenario tools/iw_examples/sample-mod/data/scenario.json
```

Validate a mod folder (manifest plus its scenario):

```sh
python3 tools/iwmod.py validate-mod tools/iw_examples/sample-mod
```

`tools/scenario.schema.json` documents the JSON shape; the validator reports field-level errors for the company/building/character sections and the existing fixed limits. `new-mod` copies the base scenario, so a fresh scaffold starts with valid current content. The schema and validator are the reference for every constraint below; see [Validator and schema reference](#14-validator-and-schema-reference).

A patch-only or campaign-only mod needs a different check because there may be no standalone complete scenario: use the engine CLI **`--check-scenario --mod <dir>`** (optionally `--campaign <id>`) to load, merge and fully validate the effective scenario. It prints `SCENARIO: <id> (<title>), year <year>, <N> companies, <M> building types, <P> additive patch(es)` and exits 0; an unknown top-level key, invalid merged data or other load error prints `SCENARIO: <error>` and exits 1, with no fallback to built-in defaults. `iwmod validate-scenario <path>` still validates **one complete scenario file** and does not apply patches; `iwmod validate-mod <dir>` remains the manifest/JSON-syntax check. See [Additive patches](#6-additive-patches-and-partial-mods) and [ADDONS.md](ADDONS.md).

There is no new visual interface for editing content: edit the JSON, validate it, then run with `--campaign`, `--scenario` or `--mod`. The v1.31.0 start screen shows the campaign title, subtitle and starting strengths ([campaign-1512.png](screenshots/campaign-1512.png)); the v1.30.0 build overlay shows the data-driven catalogue ([build-catalogue.png](screenshots/build-catalogue.png)). Character-content changes in v1.29.0 added no visual capture.

## 3. Buildings

v1.30.0 makes the **building catalogue** data-driven. The base game still ships Market, Walls and Barracks, and their tile/province behaviour is unchanged; a scenario or mod can now add buildings, give each its own levels, and change income, defence, recruitment and fortification effects without editing C++.

### Catalogue shape

`building_types` must be an array of **1–32** building objects. Each has:

| Field | Required | Rule |
|---|---|---|
| `id` | yes | Unique non-empty string, at most 64 characters, with no commas, pipes or control characters (save/reference delimiter safety). |
| `name` | yes | Non-empty display name, at most 64 characters, with no pipes or control characters (commas are allowed). |
| `description` | no | String; from v1.38.0 displayed in the settlement BUILD/REPAIR building-card tooltip (with next-level cost/turns). The B overlay, province header and prompts do not display it. |
| `costs` | yes | Array of 1–20 integers, each 0–100000. The length is the building's maximum level. |
| `turns` | yes | Array of 1–20 integers, each 1–100, with the same length as `costs`. Entry `n` is the cost/turns for level `n+1`. |
| `income_per_level` | no | Integer 0–100; default 0. Added per level to that province's income. |
| `defence_per_level` | no | Integer 0–100; default 0. Added per level to the province's defence strength and the defender companies in a fought battle. |
| `recruitment_discount_per_level` | no | Integer 0–100; default 0. Each level above the first reduces recruitment cost by this amount. |
| `fortification_per_level` | no | 0 or 1; default 0. This building contributes to the **fortification pool** used by bombardment and siege; it is separate from `defence_per_level`. |
| `recruitment_unlock_level` | no | Integer 0 to the building's maximum level; default 0. At or above this level the building enables recruitment outside the capital. |

**First three indices are legacy positions.** Building indices 0, 1 and 2 still map to the province's legacy `market`, `walls` and `barracks` fields and their save slots; indices 3 and above are stored as extra buildings in order. The base catalogue is exactly the old three at indices 0–2, so the base game and its saves are unchanged. Reordering or replacing the first three building definitions between saves with different catalogues remains best-effort under the WIP save policy.

**Legacy inference:** in scenarios without the new fields, fortification 1 is inferred only for a building whose id is exactly `walls`, and unlock level 1 is inferred for a building whose id is exactly `barracks` — regardless of whether it has a discount. No other old building gets fortification or unlock inferred from its effects. Explicit values always win; new buildings that want recruitment must set `recruitment_unlock_level` explicitly, and other buildings default fortification/unlock to 0.

**Starting levels** live in each province's `buildings` object, keyed by building id. Missing keys mean level 0. Every key must name a catalogue building, and every value must be an integer between 0 and that building's maximum level; unknown ids and over-level starts are validation errors.

### Example: add a fourth building

Append this object to `building_types` (after the base three, or in a scenario whose catalogue you control):

```json
{
  "id": "cathedral",
  "name": "Cathedral",
  "description": "A new building from data.",
  "costs": [60, 120, 150, 200],
  "turns": [1, 1, 2, 2],
  "income_per_level": 2,
  "defence_per_level": 1
}
```

That building has maximum level 4. Give a province its starting level by adding the id to its `buildings` map, for example:

```json
"buildings": { "market": 0, "walls": 0, "barracks": 0, "cathedral": 1 }
```

The base JSON and sample mod still carry the three base buildings with explicit descriptions, effects and fortification/unlock fields. Building ids are stable keys: a save keeps levels positionally for indices 3+ and by the first-three legacy slots, not by id.

### Fortification and the wall pool

`fortification_per_level` is the engine's siege wall pool. A province's **fortification level** is the sum of `level × fortification_per_level` over all buildings. Bombardment and each siege turn remove one level from the **highest-level fortification building** that has any levels; when the total reaches 0 the walls are breached and the garrison can starve. For the AI's blocking-defender estimate, only the defence of buildings with `fortification_per_level > 0` is removed from post-wall defence; permanent defence from non-fortification buildings (for example a Cathedral with `defence_per_level`) still counts. A regression test covers Walls 2 plus a defence-only Cathedral 1 with the French army (strength 9) on its capital and Venice at 12: the AI does not invest. A province is "walled" for bombardment/siege and AI targeting iff its fortification level is above 0. The HUD and attack modal now say **Fortification N**. With the base Walls definition (`defence_per_level: 2`, `fortification_per_level: 1`) this is exactly the old wall behaviour.

An extra fortification building works the same way:

```json
{
  "id": "keep",
  "name": "Keep",
  "costs": [20],
  "turns": [1],
  "defence_per_level": 2,
  "fortification_per_level": 1
}
```

The test adds this Keep and checks that its level contributes to `fortification_level` and that `reduce_fortification` lowers it. Defence (`defence_per_level`) still adds to combat defence and defender companies; fortification only controls whether/how bombardment and siege reduce the wall pool.

### Effects, projects and UI

- **Income:** `province_income` sums base income plus every building's `level × income_per_level`; faction totals use that. The old hardcoded `market × 3` income path is gone.
- **Defence:** `defence_strength` adds every building's `level × defence_per_level`; a fought battle also gets the corresponding extra defender companies. Fortification is tracked separately as above.
- **Recruitment discount:** each building contributes `max(0, level − 1) × recruitment_discount_per_level`; the resulting cost is clamped at 4 gold. Base Barracks therefore gives discounts of 1 at level 2 and 2 at level 3.
- **Recruitment unlock:** recruitment is enabled at the capital, or in a province where any building reaches its `recruitment_unlock_level`. Base Barracks unlocks at level 1. The building id is not hardcoded.
- **Projects:** one project per province; `build_type` stores a building index, including indices 3+, and `build_target`/`build_turns` carry the level and remaining turns. `building_cost`/`building_turns` read the next level's entry; `building_max_level` is the costs array length.
- **AI:** the AI iterates the whole catalogue, skips maxed buildings and candidates whose next cost plus the 40-gold reserve exceeds the treasury, and prefers the lowest current level among the **affordable** candidates (content order on ties). It starts one project per turn while keeping a 40-gold reserve; capital is preferred, then other owned provinces. An unaffordable extra building therefore no longer blocks a base upgrade.
- **Panel truncation:** the province panel's building line truncates with `...` when it would exceed the 418px panel; the build overlay keeps its name-fit handling. This truncation is code-checked, not visually captured.
- **Overlay:** the Workshops paginate three buildings per page. Left/Right change page; a `Page N / M (Left / Right)` indicator shows at the top right, and each card shows the building's name, `Level n / max`, its current effect text, next cost/turns and BUILD button (or MAX LEVEL/BUSY). Only the base three have building card art; indices 3+ (or a missing texture) use the generic coloured fallback card. The province panel lists every building's name and level; it no longer uses the old `M/W/B` abbreviations.
- **Screenshot:** a 4-building mod with Cathedral on page 2/2 at 1600×900, showing the generic fallback card:

![The Workshops of Italy, page 2/2 of a 4-building mod, showing Cathedral at level 0/4](screenshots/build-catalogue.png)

### Buildings and saves

The save header remains `ITALIAN_WARS_SAVE 8`. A province line keeps its existing nine space-separated fields. When the catalogue has more than three buildings, the writer appends a **10th optional field**: a comma-separated list of levels for building indices 3+ in order. Older nine-field saves still load (extra buildings default to 0); base saves are unchanged. A project can target an extra building (`build_type >= 3`). Extra levels, project completion and fortification reduction are covered by the headless test; changing/reordering the first three definitions across loads remains best-effort.

### Building limits

- The first three indices still occupy the legacy market/walls/barracks fields and save slots; only indices 3+ are appended. Reordering the first three across saves is best-effort.
- Effects are a **closed vocabulary**: income, defence, recruitment discount, recruitment unlock and fortification. There are no prerequisites, requirements, per-building unit unlocks, unique buildings/wonders, localisation/display names or a dedicated description panel (v1.38.0 shows the description in the settlement building-card tooltip).
- Only the base three building-card artworks exist; other buildings use the generic fallback card and the base province panel/overlay picks its labels from the catalogue.
- Unit/company types are data from v1.32.0 (1–16 types over four engine archetypes; see [Units](#5-units-and-company-types)); powers are data from v1.34.0 (2–8; base/1512 four, 1521 five), provinces remain twelve, and the map is fixed. One project per province; AI picks the lowest-level affordable building. Mods may now be full-scenario, patch-only or campaign-only (v1.33.0); patches apply content deltas to the active scenario. The building catalogue itself is still bounded as above.
- **Next:** variable provinces and map geometry (powers are data from v1.34.0; the unit catalogue arrived in v1.32.0 and campaign packs in v1.31.0). See [ROADMAP.md](ROADMAP.md).

Validation rejects bad building data: out-of-range or unequal `costs`/`turns`, duplicate/invalid ids (including a comma in an id; the validator now matches C++), names over 64 characters or containing pipes/control characters, unknown province building ids, over-level starting buildings, bad effect values and invalid unlock levels. The base and sample validate; the v1.30.0 headless test adds the Cathedral at starting level 1 (levels/max/income, project start/completion, save/load extra levels), adds a Keep fortification building and checks `reduce_fortification`, and adds an AI blocking-defender stall regression with a defence-only Cathedral (Walls 2, Cathedral 1; Venice 12 does not invest against France 9 on its capital). The tools test adds a valid fourth building plus unknown/over-level/duplicate errors and a comma-in-id rejection. C++ 3/3, tools 12/12 at v1.30.0 (the current suite is 17/17), GUI self-test; manual 1600×900 checks covered build-overlay page 1 and page 2 (a page-indicator overlap was found and fixed; the current screenshot is the record). The province-panel truncation is code-checked and has no new visual capture.

## 4. Campaigns

v1.31.0 makes **campaigns** data files. A campaign is a complete scenario JSON file with its own `id`, `title`, `year` and start settings (`season`, `starting_treasury`, each power's `starting_strength` and the rest of the existing scenario shape). The base file remains [`assets/data/italy_1508.json`](../assets/data/italy_1508.json); additional campaigns are `*.json` under [`assets/data/campaigns/`](../assets/data/campaigns/) and under each active mod's `data/campaigns/`.

The registry is discovered at run time — there is **no index or registry file**. `discover_campaigns(base_data_dir, mod_dirs)` adds the base file, then base campaign files sorted by filename, then each active mod's campaign files in mod load order (sorted by filename inside each directory). **A later file with the same `id` wins.** Invalid campaign files are skipped during discovery, so validate them. Discovery is documented in full in [CAMPAIGNS.md](CAMPAIGNS.md).

```json
{
  "schema_version": 1,
  "id": "italy_1512",
  "title": "The War of the League of Cambrai",
  "year": 1512,
  "season": 0,
  "starting_treasury": 170
}
```

The snippet shows only the identity/start fields; a campaign file is a **full scenario**, not a patch. The shipped [`campaigns/italy_1512.json`](../assets/data/campaigns/italy_1512.json) is the base scenario with `id`, `title`, `year`, treasury 170 and starting strengths France 10 / Venice 8 / Papal 7 / Spain 8 changed; the four powers, twelve provinces, map, characters and building/unit catalogues stay the same. The v1.34.0 [`campaigns/italy_1521.json`](../assets/data/campaigns/italy_1521.json) has five powers (the base four plus the Duchy of Milan), France's capital in Piedmont and 46 characters (the 45 base characters plus Francesco Sforza); see [POWERS.md](POWERS.md#3-the-five-power-1521-example). A campaign file may vary its power list (2–8), company catalogue (1–16, from v1.32.0) and content; from v1.33.0 active mods' additive patches apply on top.

**Id/title rules:** a campaign/scenario `id` is **1–64 characters** of letters, digits, `_`, `-` or `.` (no spaces/control); `title` is **1–80 characters** with no pipes/control. The C++ parser and validator enforce both (the schema records the id pattern and title length), so the save `campaign <id>` token is always safe. Use a stable id; it is the CLI and save key. **Selecting:** `--campaign <id>` looks the id up in the registry (base plus active mods) and requires a following non-flag value (a missing or flag-like value errors). `--campaign` and `--scenario` are mutually exclusive. `--campaign` may be combined with `--mod`; from v1.33.0 a mod no longer needs `data/scenario.json`, so campaign-only and patch-only mods are possible, and the mod log says `campaign selected by --campaign`. Without `--campaign`, existing behaviour is unchanged (base file, last mod scenario, or `--scenario <path>`). Unknown ids print the available ids and exit. There is no in-game campaign chooser. See [CAMPAIGNS.md](CAMPAIGNS.md#3-selecting-a-campaign).

**Authoring rule — start year:** set `year` at or after every character's `birth_year`. The base cast's latest birth year is 1502, so the examples use 1512 and 1521; a copy of 1512 with year changed to 1494 is rejected at scenario load with `character '<name>' was born in <year>, after the campaign year <year>`, and the headless test checks it. The validator reports the same birth-year error. Programmatic `make_world` clamps future births to the start year so generated saves remain loadable. **Seeding fix (v1.34.0):** `make_world` now sets `world.year`/`world.season` before seeding characters and assigning generals, so ages and command eligibility use the campaign year; this is what makes Francesco Sforza (born 1495) Milan's general in 1521 rather than a Captain, and makes 1512 ages use 1512. Either move the year forward or adjust the cast.

**Campaign identity in saves:** every new save writes `campaign <id>` after the `ITALIAN_WARS_SAVE 8` header. Loading checks it against the active scenario's id and rejects a mismatch with an explicit error; older saves without the line load under the active campaign. The format version stays **v8**; `World.campaign_id` holds the id and `iwmod inspect-save` prints the campaign and includes it in the save summary.

**UI:** the start-screen title is the campaign `title`, uppercased and fitted; the subtitle is still `ITALY, <year>`; the window title appends ` - <year>` only when the title does not already contain the year. The base game is unchanged (`THE ITALIAN WARS`). Other modal branding (`THE ITALIAN WARS`, `THE WORKSHOPS OF ITALY`, the family-tree title) remains fixed in this slice.

![The War of the League of Cambrai start screen: fitted title, ITALY, 1512 subtitle and starting strengths 10 / 8 / 7 / 8](screenshots/campaign-1512.png)

The tools tests validate all three campaign files and reject bad ids, over-long titles and future births (`test_invalid_campaign_fields`); `test_power_count_range` covers the 2–8 range; the headless test rejects a 1494 copy of 1512, while programmatic `make_world` clamps future births. **Limits at v1.31.0:** powers remained four, provinces twelve, the Italy map fixed and company types four; from v1.33.0 campaign files may come from campaign-only mods and active mods' patches apply on top; no per-campaign victory conditions, starting-army compositions/extra armies or custom map. The v1.34.0 power count is 2–8 with the 1521 example; next is variable provinces/map geometry.

### Powers and the 2-8 catalogue

v1.34.0 makes the `powers` array **2–8** entries instead of four. A scenario's power records still carry `id`, `name`, `army_name`, `seat`, `color` (three RGB integers), `capital_province`, `starting_strength`, `starting_provinces` and three `taglines`. The parser requires twelve provinces, unique power ids, a unique capital per power, each power owning its own capital, `starting_provinces` equal to the provinces it actually owns, and every province `owner`/character `faction` resolving to a power id. A character's faction index is its power's array position. The base 1508 and 1512 files keep four powers; the new 1521 example adds `milan` in fifth place (Lombardy, seat Milan, colour 150,72,166, "The Milanese Army", 8 strength, 1 province). A new power with no eligible `can_command` character still starts with a Captain. The start screen, family tabs, faction map, locator, treasuries, armies and save validation use the count; see [POWERS.md](POWERS.md) for the full guide and screenshots. Limits: 2–8 sanity cap, twelve provinces/fixed map, only four base crest textures (position-based; new powers use the monogram/colour fallback and index ≥ 4 has no crest billboard), no per-power mechanics/religions/governments, no custom map.

## 5. Units and company types

v1.32.0 makes the scenario's **`companies`** array a unit catalogue of **1–16 types**, replacing the four fixed entries while keeping the four engine battle archetypes. A full guide with examples is in [UNITS.md](UNITS.md); this section is the summary for the content-modding flow.

Each company has a unique `id` (1–64 ASCII letters/digits/`_`/`-`/`.`; no `=`, comma, pipe, space or control), `name` (max 64), `short_name` (max 24), `unit_name` (max 64), an optional `description` (max 1200; no pipes/control; shown in the v1.40.0 unit-detail scroll, empty uses a generic fallback), `battle_type` (`pikes`/`swords`/`crossbows`/`cavalry`), `recruit_cost` 0–1000, `default_share` 0–1 (sum > 0), stats (`speed`, `melee_dps`, `ranged_dps` 0–20; `range` 0–100; `reload` 0–20; `morale` 0–100; `charge` 0–5) and a required `matchup` row. The row is either a positional array in catalogue order with **1 to N** numbers (v1.33.0; missing targets 1.0, empty and longer than N rejected) or an object keyed by target company id (missing target 1.0; unknown target rejected; values 0–10).

**`battle_type`** picks the engine behaviour, procedural model and unit card; it does not replace the company's own stats or matchup. It is required for non-legacy ids and inferred from the legacy ids (`pikes`, `swords`, `crossbows`, `cavalry`) when absent, so old scenarios load. Any number of data units may share one `battle_type`; the four archetypes and four cards/models are the only ones. `elephants` and other new values are rejected.

**Runtime:** `World.company_defs` is the catalogue; `Army.companies` is one count per entry; `default_composition` distributes by `default_share` (one of each when strength >= N, then largest remainders), one company = ten men and the army cap is 14. Recruit costs/labels, Muster, AI Muster, fought battles and vector roster scaling use the catalogue. The UI and rules share `recruitment_enabled_at(world, province, faction)`: the capital always allows recruitment; elsewhere **any building whose level reaches its `recruitment_unlock_level`** enables it (not only the legacy Barracks slot; base Barracks at level 1). Barracks discounts are unchanged. `BattleSetup`/`Battle` carry company defs and vector rosters; one BattleUnit is created per type with men, keeping the data company index and engine type. The battle selected panel shows the data `unit_name` and company `name`, using the `battle_type` card. Auto-resolve keeps the strength/defence/command formula and does not read unit stats.

**UI (v1.32.0 record; current v1.40.0):** the old recruit row showed four entries per page with `[`/`]` and a `COMPANY PAGE x/y [ ]` hint; the old province Companies line listed all N. From v1.38.0/v1.40.0 the settlement RECRUIT/RETRAIN tabs show four **single-soldier** public-domain portraits per page (no stats/name/count/tooltip); clicking a card opens the **unit-detail scroll** with the large portrait, Company details and the optional `description`; extra units reuse their `battle_type` portrait. The Army Roster/battle panel keep their own readouts. The old five-unit screenshots use a manual five-unit test scenario (not shipped and historical): [units-five.png](screenshots/units-five.png) and [units-roster-five.png](screenshots/units-roster-five.png).

**Saves:** v8 is unchanged. A catalogue that is exactly the legacy four ids `pikes,swords,crossbows,cavalry` in order (base/1512/sample) keeps the old four-count field and writes no 11th field; a patch adding a company changes the merged catalogue and therefore uses the id-map roster field. Any other catalogue (N != 4, a custom four-company rename/reorder, fewer than four, or more than four) appends an optional 11th army pipe field `id=count,...`, which the loader prefers by id and rejects unknown ids against the loaded catalogue. A present-but-malformed 11th field is an explicit load error (`Save file has a malformed army roster field.`) for a bad pair, empty value, non-digits/trailing junk, duplicate id, trailing comma or out-of-range count; it does not fall back to the four counts. Older four-count saves under a larger catalogue put counts in the first four types and extras at 0; under N < 4 the loader rebalances the saved strength into the available types instead of shrinking it. Definitions are static scenario content and are not saved; changing ids/removing types can break old roster saves, while changing costs/shares/stats does not. The campaign `<id>` line still applies; `inspect-save` prints `roster=id=count,...` when the field is present.

**Limits:** four engine archetypes/mechanics, four public-domain archetype portraits and four procedural models, the 16-type and 14-strength caps, **no per-unit-id art** and no per-unit 3D models; company `description` is supported and shown in the unit-detail scroll; old cartoon cards remain fallbacks; no per-campaign starting-company rosters, no in-game unit/campaign chooser or editor; powers are data from v1.34.0 (2–8), provinces/map fixed. Unit content may now be supplied by full scenarios, campaign files or additive patch-only mods (v1.33.0). Validation covers the catalogue below; the C++ parser and validator are the authority for the cross-field rules (array lengths 1–N, conditional `battle_type`, target ids and share sum). The tools test `test_dynamic_company_validator` covers a valid fifth unit and strict id/name validation; the C++ tests cover the five-unit catalogue, malformed roster, custom four-company id map, legacy N < 4 rebalance and the recruitment helper; full detail is in [UNITS.md](UNITS.md#10-validation-tests-and-verification).

## 6. Additive patches and partial mods

v1.33.0 lets a mod ship **additive patches** in `data/patches/*.json` instead of (or as well as) a complete scenario. Patches are sorted by filename inside each mod and applied in resolved mod load order **after** the active scenario is selected: base, the last-loaded full-scenario mod, or the `--campaign` file. Full-scenario selection still uses last-scenario-wins; every active mod's patches still layer on top, and `--scenario` remains the direct-file/no-mods route. The full guide, worked example, merge table, manifest types, logs and `addon-patch.png` are in [ADDONS.md](ADDONS.md).

A patch is a partial scenario object. Allowed top-level keys are exactly `id`, `title`, `year`, `season`, `starting_treasury`, `powers`, `provinces`, `building_types`, `companies`, `characters`, `traits`, `ancillaries`, `trait_rules` and `name_pools`; any other key (including `schema_version`) is an error. `powers`/`provinces`/`building_types`/`companies` merge by `id`, `traits`/`ancillaries`/`characters` by `name`, and `trait_rules` by `command`. Existing entries deep-merge (nested objects merge, nested arrays replace), new entries append, and existing order is kept. For an existing company, a patch `matchup` **object** merges target by target against the base row (a base positional row is converted to a target-id object first, so unspecified base values survive); a patch `matchup` **array** replaces the row. `name_pools.male`/`.female` names append if not already present; other `name_pools` fields replace. There is no deletion or reorder operation. Characters merge by name while family links are array indices, so adding/removing/reordering characters needs index care. The merged JSON is then fully parsed and validated by the normal scenario loader.

A manifest no longer requires `data/scenario.json`: it needs **at least one** of `data/scenario.json`, `data/patches/*.json` or `data/campaigns/*.json` (the `data` and `assets` arrays are still required; `scripts` is optional). Patch-only mods load base + patches; campaign-only mods register their campaigns for `--campaign`; both may also ship assets/scripts as separate overlays/scripts. `--mod` logs `scenario from 'base'|'<mod>'` and `additive patches: N`, or `campaign selected by --campaign; additive patches: N`.

Shorter positional `matchup` rows (v1.33.0) are accepted: arrays may have fewer than N entries, missing target positions default to 1.0 and an array longer than N is an error. This is what lets a patch append a company without rewriting every base row; object rows remain sparse keyed maps. See [Units](#5-units-and-company-types) and [UNITS.md](UNITS.md).

**Validating patches:** use the engine flag **`--check-scenario`** with `--mod` (and optionally `--campaign`): it loads, merges and parses the effective scenario, prints `SCENARIO: <id> (<title>), year <year>, <N> companies, <M> building types, <P> additive patch(es)` and exits 0. A patch that is not a full scenario cannot be checked with `iwmod validate-scenario`; that tool still validates **one complete file** and does not apply patches. `iwmod validate-mod` checks the manifest minimums (required `data`/`assets` and at least one of `data/scenario.json`, `data/patches/*.json` or `data/campaigns/*.json`) and JSON syntax. Patch-only and campaign-only mods should be validated with `--check-scenario`, which is headless (no window/DISPLAY).

**Load failures are explicit:** with a patch-only or patched `--mod` launch, an explicit `--scenario`, or `--check-scenario`, an invalid patch/scenario prints `SCENARIO: <error>` and exits 1; it does not fall back to the built-in scenario (for example `SCENARIO: Patch ...: unknown top-level key 'bogus'`). A full-scenario mod's own load failure remains an explicit `MOD:` error. The legacy fallback to the built-in base remains only for a base-only launch with no patches, no explicit scenario and no `--check-scenario`.

**Limits:** patches cover only the allowed content sections; assets and scripts remain separate overlay/script mechanisms; no deletion or reordering; character family links are index-sensitive; no per-campaign patch files/target selection and campaign files remain full scenarios (patches apply to whichever campaign is active); no GUI patch editor; the merged result must still satisfy the active rules — **2–8 powers**, twelve provinces and the fixed Italy map. `powers` may append/merge entries within 2–8; no deleting or reordering. `--scenario` cannot be combined with `--mod`/`--campaign`. Save format is unchanged, and patches are static content that must be active when loading a save.

## 7. Traits and ancillaries

Each entry in `traits` and `ancillaries` is an object with:

| Field | Required | Rule |
|---|---|---|
| `name` | yes | Non-empty string, at most 64 characters; unique within its own list. It must not contain commas, pipes or control characters (including DEL): commas and pipes are save delimiters. Names are stable keys, not display strings with a locale layer. |
| `description` | no | String. Currently **parsed and stored but reserved**: it is not displayed in the province panel, Army Roster or prompts, and there is no description tooltip. Reserved for a later UI pass. |
| `command` | no | Integer from -10 to 10; default 0. |
| `morale` | no | Integer from -20 to 20; default 0. |

Add a trait by adding an object to the existing `traits` array:

```json
{
  "name": "Lucky",
  "description": "Fortune favours the bold.",
  "command": 1,
  "morale": 2
}
```

Add an ancillary the same way to `ancillaries`:

```json
{
  "name": "Crown",
  "description": "A token of royal favour.",
  "command": 0,
  "morale": 1
}
```

How definitions fall back and combine:

- An **absent** `traits` section uses the built-in five traits (Bold, Cautious, Drillmaster, Sickly, Pious). An **absent** `ancillaries` section uses the built-in four (Warhorse, Spyglass, Chronicler, Reliquary). The base JSON carries those same values, so the base game is unchanged.
- A supplied section is a **full replacement array**, not an additive merge. If you remove a built-in definition, update every `trait_rules` entry and every explicit character list that referenced it; otherwise validation rejects the unknown name.
- Duplicate names within the same list are rejected. A trait and an ancillary may share a name; keep names distinct in practice.
- Effects are summed by matching the names stored on the army/character. Unknown names (for example from a save made with another scenario) add nothing at runtime; normal data is protected by validation.
- There is no trait/ancillary acquisition during play, no event/age/action gain, and no separation between key and localised display name.

The base game's starting lists still assign two traits and one ancillary per general through the built-in command rules; custom rules may assign any number, including none.

## 8. Trait rules

`trait_rules` is an array of objects. Each rule applies to one **base Command** value 1–5:

| Field | Required | Rule |
|---|---|---|
| `command` | yes | Integer 1–5; at most one rule per command. |
| `traits` | no | Array of trait names that must exist in the effective `traits` list. |
| `ancillaries` | no | Array of ancillary names that must exist in the effective `ancillaries` list. |

An example rule for base Command 4:

```json
{
  "command": 4,
  "traits": ["Lucky"],
  "ancillaries": ["Crown"]
}
```

Rules are used to give automatic starting traits/ancillaries to:

- a Captain;
- a newborn character;
- an initial character that does not have an explicit list for that category.

The assignment is deterministic and uses the **exact base Command** (`army.command`, clamped 1–5 for the lookup), not effective Command. There is no randomness and no inheritance from parents. A command value with no rule gets an empty automatic list.

Fallback rules are intentionally sharp:

- If neither `traits` nor `ancillaries` is supplied and `trait_rules` is absent, an old scenario uses the built-in definitions **and** the built-in rules.
- If `traits` or `ancillaries` is supplied but `trait_rules` is absent, automatic assignment is **empty**. Explicit per-character traits/ancillaries still work; Captains/births get no automatic lists.
- If `trait_rules` is supplied, it is authoritative for automatic assignment; remove or replace the entries you do not want. An empty rule list means no automatic assignment.
- A rule may reference built-in names when the corresponding definition section is absent (for example a custom rule using built-in traits). The validator uses the built-in trait/ancillary names when that definition section is absent, so a partial scenario that omits `traits` but references Bold in rules/characters validates; the base and sample still validate.
- Names are validated against the effective definitions: unknown rule or character names are errors, not ignored.
- A name may appear at most once in a rule's `traits` list and once in its `ancillaries` list, and at most once in each per-character list. Duplicate references are rejected (there is no double stacking).

To suppress automatic assignment while keeping explicit lists, supply `traits`/`ancillaries` (or an empty `trait_rules` array) and set explicit `traits`/`ancillaries` on the characters you care about. To keep the old built-in behaviour, omit both definition sections and let the built-in rules apply.

## 9. Name pools

`name_pools` is an object with two required arrays:

```json
{
  "male": ["Lorenzo", "Giovanni", "Testo"],
  "female": ["Isabella", "Beatrice", "Testina"]
}
```

Both `male` and `female` must be present, be arrays, and be **non-empty arrays of non-empty strings**. Each entry is at most 64 characters and must not contain pipes or control characters (including DEL); commas are allowed in names because they are written inside the pipe-separated character-name field. Each is a full replacement for the built-in pool (12 male and 12 female names; the base JSON carries the same values).

Pools affect **newborns** only: a child's given name is drawn deterministically from the appropriate pool and combined with the father's surname, with the existing unique-name handling. Existing characters, starting characters and the built-in family fallback templates are not renamed. Adding "Testo" therefore does not rename an existing Testo-less cast; it gives future sons a chance to receive that given name. An absent `name_pools` section keeps the built-in pools; it does not remove names.

## 10. Character records

`characters` remains an optional array of initial character records. Each requires the existing fields: `name`, `faction`, `birth_year`, `command`, `can_command`, `female`, `father`, `mother`, `spouse` and `children`. Positions are runtime character ids; family links use those indexes. Character names are at most 96 characters and must not contain pipes or control characters (including DEL); commas are allowed. All integer fields are parsed and range-checked as 64-bit values before narrowing, so huge JSON integers are rejected rather than truncated/wrapped.

v1.29.0 adds two optional fields:

| Field | Rule |
|---|---|
| `traits` | Array of trait names from the effective `traits` definitions. |
| `ancillaries` | Array of ancillary names from the effective `ancillaries` definitions. |

An explicit list is preserved at seed, **including an empty list** (`"traits": []` means no automatic traits for that character). The two categories are independent: for example, explicit `traits` with no `ancillaries` key keeps the explicit traits and fills ancillaries from the applicable rule. With neither key, both categories come from the rules. Without an explicit list for a category, the rule for the character's base Command supplies it. The explicit-empty/one-sided state also survives save/load: the current v8 writer always writes both fields (possibly empty), and the reader preserves a present empty field while older saves that omit a field still get the automatic rule for it. Each list must be duplicate-free, and each name must exist in the effective definition list.

A new character record (append it to `characters`, or insert it and update any family indexes that shift):

```json
{
  "name": "Lucky Captain",
  "faction": "france",
  "birth_year": 1470,
  "command": 4,
  "can_command": true,
  "female": false,
  "father": -1,
  "mother": -1,
  "spouse": -1,
  "children": [],
  "traits": ["Lucky"],
  "ancillaries": ["Crown"]
}
```

To add custom lists to an existing record, add just these two keys to its object:

```json
"traits": ["Lucky"],
"ancillaries": ["Crown"]
```

To let the command-4 rule fill both lists instead, omit `traits` and `ancillaries` from the record. The new character joins the cast and the existing general-assignment order applies; adding a record does not make it an army's commander automatically.

If `characters` is absent, the built-in four-power family templates seed the campaign **only when the powers are exactly the base four ids in base order** (france, venice, papal_states, spain). Any other power layout (2-8, reordered or renamed, including the five-power 1521 campaign) must ship an explicit `characters` array; the parser and validator reject the absence with `characters is required when powers are not the four base powers in base order`. That family-template topology is still code-side; Captains are still named **Captain** and use the rules for their Command.

## 11. Worked example: a lucky trait, a crown, a name, a character

This example follows the same shape as the headless test (Lucky/Crown, explicit lists and the command-4 rule). It assumes a copy of the base scenario (or a mod scenario) where the base traits/ancillaries remain, and modifies the command-4 rule. The test uses a smaller custom name pool; the example below keeps the base pools and adds `Testo`.

1. **Add the trait** to the `traits` array (keep the existing entries):

   ```json
   {
     "name": "Lucky",
     "description": "Fortune favours the bold.",
     "command": 1,
     "morale": 2
   }
   ```

2. **Add the ancillary** to the `ancillaries` array (keep the existing entries):

   ```json
   {
     "name": "Crown",
     "description": "A token of royal favour.",
     "command": 0,
     "morale": 1
   }
   ```

3. **Replace the command-4 rule** in `trait_rules` with:

   ```json
   {
     "command": 4,
     "traits": ["Lucky"],
     "ancillaries": ["Crown"]
   }
   ```

   Keep the command-1,-2,-3 and -5 rules if you want automatic assignment for those values. Because both definition arrays still contain the base entries, existing rule references remain valid.

4. **Add a male given name** by replacing `name_pools` with this complete object (the full base pools plus `Testo`):

   ```json
   {
     "male": ["Lorenzo", "Giovanni", "Federico", "Ludovico", "Pietro", "Alessandro",
              "Carlo", "Francesco", "Galeazzo", "Rinaldo", "Ottaviano", "Ercole", "Testo"],
     "female": ["Isabella", "Beatrice", "Lucrezia", "Caterina", "Bianca", "Ippolita",
                "Costanza", "Violante", "Ginevra", "Sofonisba", "Diana", "Lavinia"]
   }
   ```

5. **Add a character** with explicit lists (the full record from section 8), or omit `traits`/`ancillaries` to let the command-4 rule supply `Lucky` and `Crown`. To exercise the rule with the base cast, add the two keys from section 8 to `characters[0]` instead.

6. **Validate**:

   ```sh
   python3 tools/iwmod.py validate-scenario /path/to/your/scenario.json
   ```

With a base-Command-4 character carrying `Lucky` and `Crown`, the test expects effective Command **5** (base 4 + Lucky's 1 + Crown's 0, clamped 0–5) and a fought-battle morale bonus of **3** (Lucky 2 + Crown 1). With no explicit lists, the same command-4 rule produces the same `Lucky`/`Crown` lists. The test also checks that its custom male/female pools are stored in the world, and that explicit empty and one-sided lists survive save/load (an absent field in an older save is filled from the rule; a present empty field is preserved). The save format version remains **v8**; definitions, rules and pools are not saved (section 10).

There is no display-name/localisation layer here: "Lucky" is both the key and the shown name. Renaming a definition's `name` requires updating every rule and character reference. `description` is parsed/stored but reserved: changing it does not change any current visible presentation (no panel/roster/prompt descriptions or tooltip yet).

## 12. Effects, saves and unknown names

- **Effect lookup:** `character_bonus(world, army)` sums the matching trait and ancillary definitions by name; `effective_command` is `army.command + command bonus`, clamped 0–5; `battle_morale_bonus` returns the summed morale bonus. Existing uses (province panel/pre-battle/battle top bar, fought-battle starting morale and auto-resolve command modifiers) read these values. Effects are command and morale only.
- **Save format unchanged (v8):** saves store trait/ancillary **names** on characters/armies, not definitions or resolved bonuses, and they distinguish a present empty list from an absent one. The current v8 writer always writes both trait/ancillary fields, even when empty; the reader preserves present-empty (explicit empty) and present content, while older saves that omit a field still get the automatic rule for that category. Thus explicit empty and one-sided lists survive save/load. Load the save with the same scenario (or one that defines the same names) and the effects resolve from that scenario. A name not present in the loaded scenario adds nothing; no new error is made for it at runtime. The format version remains **v8**; definitions, rules and name pools are static scenario content and are not saved.
- **No new dynamic state:** definitions, rules and name pools are static scenario content, not saved. There is no trait acquisition, trait experience, cooldown or event state in this slice.
- **No save-version bump:** save v8 and the existing v1–v7 best-effort loading remain. A save made with the base game and loaded with a scenario that removed a trait can therefore keep a now-unknown trait name with no effect.
- **Validation catches bad data before play:** duplicate effect names, duplicate references (in rules or character lists), out-of-range or non-64-bit-range integers, unknown rule/character references, delimiter/control characters where forbidden, over-long names and empty name pools are rejected by `iwmod validate-scenario` and the C++ parser; the schema documents the field shapes/ranges.

## 13. What is still fixed and next

v1.34.0 covers powers, additive patches/partial mods, units, campaigns, buildings and character content, not the whole game. These remain engine/fixed content or bounded parts:

- **Campaigns:** data files under `assets/data/campaigns/` and mod `data/campaigns/` (base 1508 plus the 1512 and five-power 1521 examples), selected with `--campaign`; saves carry the campaign id. Powers are data (2–8) from v1.34.0; the frame keeps twelve provinces and the fixed Italy map; the company catalogue is data from v1.32.0 (1–16 types over four engine archetypes), and a campaign file is a full scenario so it may vary it. There are no per-campaign starting-company rosters beyond the data `default_share` and starting strength. No custom map, per-campaign victory conditions, starting-army compositions/extra armies, in-game chooser, campaign editor, campaign-local content overlay or per-campaign patch files; campaign-only mods and additive patches are now possible (v1.33.0); older saves have no identity and other UI branding is fixed. See [Campaigns](#4-campaigns) and [CAMPAIGNS.md](CAMPAIGNS.md).

- **Buildings:** the catalogue is data (1–32 buildings, per-building levels and the closed effect vocabulary), but the first three indices still map the legacy market/walls/barracks fields and save slots (reordering them across saves is best-effort); indices 3+ are appended to the 10th province save field. There are no prerequisites/requirements, per-building unit unlocks, unique buildings/wonders or localisation; building descriptions appear only in the settlement card tooltip; only the base three building-card artworks exist (v1.40.0 public-domain art), and the AI chooses the lowest-level building. See [Buildings](#3-buildings).
- **Units/companies:** data from v1.32.0 (1–16 types over four engine archetypes, data names/costs/shares/stats; positional arrays up to N with missing 1.0 from v1.33.0, or object matchups; vector rosters and saves). Limits: four engine archetypes and their mechanics, four public-domain archetype portraits (v1.40.0; no per-unit-id art) and four procedural models, 16-type and 14-strength caps, four entries per recruit/roster page, auto-resolve ignores unit stats, and there are no per-campaign starting-company rosters or per-unit models. The v1.40.0 unit-detail scroll shows the optional company description and stats; portraits map by `battle_type`. See [Units](#5-units-and-company-types).
- **Powers and provinces:** powers are data from v1.34.0 within **2–8** (the 1521 example has five; the base/1512 files four); provinces remain twelve and the 160×160 Italy map/map geometry is fixed. Power ids/order are per-campaign, not global. Limits: only four base crest textures (position-based), monogram/colour fallback for new powers, no 3D crest billboard for index ≥ 4, no per-power mechanics, a new power with no eligible commander gets a Captain, and 1521 has one Milanese character. See [Powers](#powers-and-the-2-8-catalogue) and [POWERS.md](POWERS.md).
- **Map:** still the fixed 160×160 Italy map. Multiple campaign files can vary the start within this frame, but there is no map data pipeline, scenario switcher for new maps or campaign editor.
- **Family templates:** still code; the built-in fallback is allowed only when the powers are the base four ids in base order. Any other power layout must supply an explicit `characters` array (the validator reports `characters is required when powers are not the four base powers in base order`).
- **Names and effects:** no locale/display-name separation; trait/ancillary effects are only command/morale; `description` is parsed/stored but reserved and not displayed (no description UI/tooltip yet); no acquisition during play; automatic rules use exact Command only; Captains stay "Captain".
- **Add-ons/patches:** additive `data/patches/*.json` (v1.33.0) merge into the active scenario; patch-only and campaign-only mods are supported. Limits: only the listed content sections, no deletion/reorder, characters merge by name with index-sensitive family links, no per-campaign patch files or campaign inheritance beyond patches, no GUI patch editor, and campaign files remain full scenarios. `--check-scenario` is the merge validator; `validate-scenario` is single-file and `validate-mod` is manifest/JSON syntax. See [Additive patches](#6-additive-patches-and-partial-mods).
- **Loader/scripts:** the mod loader supports full scenarios, patches, campaigns and assets within these fixed limits; scripting stays at API 1 and script state is not saved.

**Next:** variable provinces/map geometry (the v1.37.0 multi-army field battles and v1.36.0 explored-memory fog are in), and the remaining limits. See [ROADMAP.md](ROADMAP.md) and the plan docs ([MODDING_PLAN.md](plans/MODDING_PLAN.md), [ENGINE_PLAN.md](plans/ENGINE_PLAN.md)). Validation and tests run on the base, sample and all three campaign scenarios plus the additive-patch and power-count tests (C++ 3/3, tools 17/17, GUI self-test for this slice).

## 14. Validator and schema reference

- **Schema:** [`tools/scenario.schema.json`](../tools/scenario.schema.json). It documents `companies`, `building_types`, `provinces[].buildings`, `traits`, `ancillaries`, `trait_rules`, `name_pools` and the optional `traits`/`ancillaries` arrays on `characters`, including the campaign identity/start fields used by campaign files. The company schema requires `id` and applies the strict id charset/length and name pipe/control patterns. The schema documents field shapes/ranges, including `powers` (2–8, minItems/maxItems), `companies` (required `id`/fields, 1–16, strict id pattern, name patterns, battle_type and matchup forms, with positional arrays up to 16 entries); the validator and C++ parser enforce the full length/delimiter/duplicate and cross-reference rules.
- **Validator:** [`tools/iwmod.py`](../tools/iwmod.py) `validate-scenario <path>`; `validate-mod <dir>` for a mod folder. Both report the scenario limits and the unit/building/character-content errors. The validator checks the campaign id/title limits and the birth-year rule, **2–8 powers** (`powers must be an array of 2-8 powers`) with unique ids/capitals/ownership/`starting_provinces` counts, 1–16 companies with required unique ids (1–64 letters/digits/`_`/`-`/`.`, no `=`/comma/pipe/space/control), name lengths and pipe/control safety, battle_type, arrays no longer than N (shorter rows pad to 1.0; longer error) or object matchups and a positive share sum, 1–32 buildings, unique safe ids, equal-length 1–20 cost/turn arrays, effect/unlock ranges, valid province building ids and starting levels against each building's max. When `traits` or `ancillaries` is absent, it uses the built-in names for reference checks, so partial character scenarios that reference Bold/Warhorse validate; the base, sample and all three campaign files validate. Discovery (`discover_campaigns`) skips invalid campaign files; the validator reports their errors explicitly.
- **Patch/mod validation:** `--check-scenario --mod <dir>` (optionally `--campaign <id>`) is the engine check for a patch-only/campaign-only mod because it performs discovery, merge and full parsing; it is headless (no window/DISPLAY), prints the `SCENARIO: ...` summary or `SCENARIO: <error>` and exits accordingly. `tools/iwmod.py validate-mod` checks the manifest minimums (required `data`/`assets` and at least one of scenario/patches/campaigns) and JSON syntax; `validate-scenario` checks one complete file and does not apply patches. There is no tools test for the patch merge (C++ covers it). `test_power_count_range` rejects 1 power and accepts 1521's 5; `test_campaign_files_validate` covers 1508, 1512 and 1521; the tools suite is 17/17.
- **Example mod:** [`tools/iw_examples/sample-mod`](../tools/iw_examples/sample-mod) (full scenario) and [`tools/iw_examples/addon-example`](../tools/iw_examples/addon-example) (patch-only).
- **Parser/engine:** `src/content.cpp` / `src/content.hpp` parse and validate the sections and expose `CampaignInfo`/`discover_campaigns`; `World.campaign_id` carries the scenario id into saves; `src/world.hpp` / `src/world.cpp` expose `World.company_defs`, vector `Army.companies`, `default_composition`, `company_name`/`company_battle_type`, `recruitment_enabled_at` (shared by rules and UI) as well as `World.building_defs`, `Province.extra_buildings`, `building_level`/`set_building_level`, `building_max_level`, `fortification_level`/`reduce_fortification`, plus `World.trait_defs`, `World.ancillary_defs`, `World.trait_rules`, `World.male_names`, `World.female_names`, `character_bonus`, `effective_command` and `battle_morale_bonus`. Campaign saves add the optional `campaign <id>` line after the v8 header and reject a mismatch on load. A 11th army `id=count,...` roster field is written for every non-legacy-four-id catalogue; malformed fields and unknown ids are explicit load errors.
- **Campaign files:** `id` 1–64 characters of letters/digits/`_`/`-`/`.` (no spaces/control); `title` 1–80 characters with no pipes/control; `year` at least 1; every character's `birth_year` at most the campaign year; 2–8 powers; the normal scenario validation; duplicate ids are allowed and the later registry file wins. The campaign year is set before character seeding (v1.34.0), so ages/eligibility use it. Invalid campaign files are skipped by discovery (so use `validate-scenario`), and programmatic `make_world` clamps future births to the start year.
- **Rejected company data:** a non-array or empty/over-16 `companies`; non-object entries; missing/empty/invalid ids (must be 1–64 ASCII letters/digits/`_`/`-`/`.`; no `=`, comma, pipe, space or control), duplicate ids; missing or over-long names/unit_names/short_names, or pipes/control in names; a missing/invalid `battle_type` (except legacy inference) or a non-legacy id without one; `recruit_cost` outside 0–1000 or non-integer; `default_share` outside 0–1 or a total share <= 0; stats outside their ranges or non-numeric; a missing `matchup`; an array longer than N or with entries outside 0–10 (shorter arrays are valid and pad to 1.0); an object whose target is unknown or value outside 0–10. The tools test `test_dynamic_company_validator` covers a valid fifth unit with shorter base rows, invalid battle_type, an unknown target, a duplicate id, the strict id/name rules (`foot=1`, a 65-character id, `A|B` name) and a missing id.
- **Rejected building data:** a non-array or empty/over-32 `building_types`; non-object entries; missing/empty names or names over 64 characters/with pipes or control characters; duplicate or over-64/unsafe ids; non-array or empty/over-20 `costs`/`turns`; non-integer, out-of-range or unequal-length cost/turn arrays; bad effect values, fortification outside 0/1 or unlock outside 0..max; and province `buildings` entries with unknown ids, non-integer values or levels above the building's max.
- **Rejected character data:** non-object entries; missing/empty names; trait/ancillary names over 64 characters or containing commas/pipes/control characters; name-pool entries over 64 characters or containing pipes/control characters; character names over 96 characters or containing pipes/control characters; duplicate effect names; duplicate references within a rule or character list; non-integer, out-of-64-bit-range or out-of-range effects (`command` -10..10, `morale` -20..20); duplicate rule commands or commands outside 1–5; rule or character references to unknown names; a non-array/missing/empty `name_pools.male` or `.female`; and non-string pool entries. `description` must be a string when present but is otherwise reserved.
- **Fallback warnings/errors:** the validator warns when `traits`/`ancillaries` are absent (built-in effects) and when `companies` is absent (built-in companies). An absent `characters` is a warning only for the base four powers in base order; for any other power layout it is an error (`characters is required when powers are not the four base powers in base order`).

## 15. Index

| Section | Link |
|---|---|
| What is data-driven in v1.34.0 | [1](#1-what-is-data-driven-in-v1340) |
| Where content lives and how to validate it | [2](#2-where-content-lives-and-how-to-validate-it) |
| Buildings | [3](#3-buildings) |
| Campaigns | [4](#4-campaigns) |
| Powers and the 2–8 catalogue | [Powers](#powers-and-the-2-8-catalogue) |
| Units and company types | [5](#5-units-and-company-types) |
| Additive patches and partial mods | [6](#6-additive-patches-and-partial-mods) |
| Traits and ancillaries | [7](#7-traits-and-ancillaries) |
| Trait rules | [8](#8-trait-rules) |
| Name pools | [9](#9-name-pools) |
| Character records | [10](#10-character-records) |
| Worked example | [11](#11-worked-example-a-lucky-trait-a-crown-a-name-a-character) |
| Effects, saves and unknown names | [12](#12-effects-saves-and-unknown-names) |
| What is still fixed and next | [13](#13-what-is-still-fixed-and-next) |
| Validator and schema reference | [14](#14-validator-and-schema-reference) |
| Index | [15](#15-index) |
