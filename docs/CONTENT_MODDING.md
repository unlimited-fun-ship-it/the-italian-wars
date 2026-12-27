# Content modding — campaigns, buildings, characters, traits, ancillaries and names

v1.31.0 is the **third content-moddability slice**: campaigns are data files selected with `--campaign`, and saves carry a campaign identity line. v1.30.0 added the data-driven building catalogue (1–32 buildings, per-building levels/costs/turns, income/defence/recruitment/fortification effects and optional extra construction slots), and v1.29.0 added data-driven traits, ancillaries, automatic starting-trait rules, newborn name pools and explicit character traits/ancillaries. Adding a campaign, a building or a character now needs JSON edits and a validation run, not an engine source change.

This guide covers all three slices. Units/company types, the four powers, province count and map geometry remain fixed; campaigns vary start settings and content within that frame. See [What is still fixed and next](#11-what-is-still-fixed-and-next).

## Table of contents

1. [What is data-driven in v1.31.0](#1-what-is-data-driven-in-v1310)
2. [Where content lives and how to validate it](#2-where-content-lives-and-how-to-validate-it)
3. [Buildings](#3-buildings)
4. [Campaigns](#4-campaigns)
5. [Traits and ancillaries](#5-traits-and-ancillaries)
6. [Trait rules](#6-trait-rules)
7. [Name pools](#7-name-pools)
8. [Character records](#8-character-records)
9. [Worked example: a lucky trait, a crown, a name, a character](#9-worked-example-a-lucky-trait-a-crown-a-name-a-character)
10. [Effects, saves and unknown names](#10-effects-saves-and-unknown-names)
11. [What is still fixed and next](#11-what-is-still-fixed-and-next)
12. [Validator and schema reference](#12-validator-and-schema-reference)
13. [Index](#13-index)

## 1. What is data-driven in v1.31.0

Campaigns are complete scenario JSON files: the base `assets/data/italy_1508.json`, additional files under `assets/data/campaigns/` and each active mod's `data/campaigns/` (selected with `--campaign`; see [Campaigns](#4-campaigns)). Each scenario carries these scenario, building and character-content sections:

| Section | What it controls |
|---|---|
| Campaign file identity (`id`, `title`, `year`, start settings) | A complete scenario under `assets/data/campaigns/` or a mod's `data/campaigns/`; selected by `--campaign <id>`; `id` is also the save identity (1–64 letters/digits/`_`/`-`/`.`), and `title` is display text (1–80 chars, no pipes/control) shown uppercased/fitted; `year`, season, treasury and starting strengths drive the start. |
| `building_types` | The building catalogue: 1–32 buildings, each with an id, name, optional reserved description, 1–20 cost/turn levels and optional closed-vocabulary effects. The first three indices map to the legacy market/walls/barracks fields and save slots; indices 3+ are extra buildings. |
| `provinces[].buildings` | Starting levels keyed by any building id; missing = 0, validated against that building's max level. |
| `traits` | Trait definitions: name, optional reserved description, command and morale effects. |
| `ancillaries` | Ancillary definitions with the same shape and effect ranges. |
| `trait_rules` | Automatic starting-trait assignment for each base Command 1–5: which traits/ancillaries a Captain, a newborn or a character with no explicit lists receives. |
| `name_pools` | Male and female given-name pools for newborn characters. |
| `characters[].traits` / `characters[].ancillaries` | Optional explicit lists for an initial character; an explicit list (including an empty one) is preserved at seed. |

The building engine exposes `World.building_defs`, `Province.extra_buildings`, `building_level`/`set_building_level`, `building_max_level`, `fortification_level`/`reduce_fortification`, and `building_cost`/`building_turns`. The character engine exposes `World.trait_defs`, `World.ancillary_defs`, `World.trait_rules`, `World.male_names` and `World.female_names`; `character_bonus(world, army)`, `effective_command(world, army)` and `battle_morale_bonus(world, army)` resolve character effects from definitions **by name**. Building and character effects use an engine-owned vocabulary; adding a new effect kind still needs engine work.

**Not data-driven yet:** unit/company types, powers, province count and map geometry are still fixed. Campaigns are data files within that frame: no custom map, victory conditions or starting-army compositions; no in-game chooser; no campaign-only mod (a manifest still requires `data/scenario.json`). There is no locale/display-name separation (names are keys), no building prerequisites/requirements or per-building unit unlocks, no trait/ancillary acquisition during play, and no building/character description display. Family templates remain the fallback for scenarios without `characters`.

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

`tools/scenario.schema.json` documents the JSON shape; the validator reports field-level errors for the building/character sections and the existing fixed limits. `new-mod` copies the base scenario, so a fresh scaffold starts with valid current content. The schema and validator are the reference for every constraint below; see [Validator and schema reference](#12-validator-and-schema-reference).

There is no new visual interface for editing content: edit the JSON, validate it, then run with `--campaign`, `--scenario` or `--mod`. The v1.31.0 start screen shows the campaign title, subtitle and starting strengths ([campaign-1512.png](screenshots/campaign-1512.png)); the v1.30.0 build overlay shows the data-driven catalogue ([build-catalogue.png](screenshots/build-catalogue.png)). Character-content changes in v1.29.0 added no visual capture.

## 3. Buildings

v1.30.0 makes the **building catalogue** data-driven. The base game still ships Market, Walls and Barracks, and their tile/province behaviour is unchanged; a scenario or mod can now add buildings, give each its own levels, and change income, defence, recruitment and fortification effects without editing C++.

### Catalogue shape

`building_types` must be an array of **1–32** building objects. Each has:

| Field | Required | Rule |
|---|---|---|
| `id` | yes | Unique non-empty string, at most 64 characters, with no commas, pipes or control characters (save/reference delimiter safety). |
| `name` | yes | Non-empty display name, at most 64 characters, with no pipes or control characters (commas are allowed). |
| `description` | no | String; parsed and stored but **reserved** — not displayed in the build overlay, province panel or prompts, and no tooltip. |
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
- Effects are a **closed vocabulary**: income, defence, recruitment discount, recruitment unlock and fortification. There are no prerequisites, requirements, per-building unit unlocks, unique buildings/wonders, localisation/display names, or building description display.
- Only the base three building-card artworks exist; other buildings use the generic fallback card and the base province panel/overlay picks its labels from the catalogue.
- Unit/company types remain four fixed types; powers remain four, provinces twelve, and map/campaign fixed. One project per province; AI picks the lowest-level affordable building. Mods are full-scenario scenarios, not additive content packs.
- **Next:** dynamic unit/company types, then variable powers/provinces/map (campaign packs arrived in v1.31.0). See [ROADMAP.md](ROADMAP.md).

Validation rejects bad building data: out-of-range or unequal `costs`/`turns`, duplicate/invalid ids (including a comma in an id; the validator now matches C++), names over 64 characters or containing pipes/control characters, unknown province building ids, over-level starting buildings, bad effect values and invalid unlock levels. The base and sample validate; the v1.30.0 headless test adds the Cathedral at starting level 1 (levels/max/income, project start/completion, save/load extra levels), adds a Keep fortification building and checks `reduce_fortification`, and adds an AI blocking-defender stall regression with a defence-only Cathedral (Walls 2, Cathedral 1; Venice 12 does not invest against France 9 on its capital). The tools test adds a valid fourth building plus unknown/over-level/duplicate errors and a comma-in-id rejection. C++ 3/3, tools 12/12, GUI self-test; manual 1600×900 checks covered build-overlay page 1 and page 2 (a page-indicator overlap was found and fixed; the current screenshot is the record). The province-panel truncation is code-checked and has no new visual capture.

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

The snippet shows only the identity/start fields; a campaign file is a **full scenario**, not a patch. The shipped [`campaigns/italy_1512.json`](../assets/data/campaigns/italy_1512.json) is the base scenario with `id`, `title`, `year`, treasury 170 and starting strengths France 10 / Venice 8 / Papal 7 / Spain 8 changed; the four powers, twelve provinces, map, characters and building/unit catalogues stay the same.

**Id/title rules:** a campaign/scenario `id` is **1–64 characters** of letters, digits, `_`, `-` or `.` (no spaces/control); `title` is **1–80 characters** with no pipes/control. The C++ parser and validator enforce both (the schema records the id pattern and title length), so the save `campaign <id>` token is always safe. Use a stable id; it is the CLI and save key. **Selecting:** `--campaign <id>` looks the id up in the registry (base plus active mods) and requires a following non-flag value (a missing or flag-like value errors). `--campaign` and `--scenario` are mutually exclusive. `--campaign` may be combined with `--mod`; mods still need their required `data/scenario.json`, so a campaign-only mod is not yet possible, and the mod log says `campaign selected by --campaign`. Without `--campaign`, existing behaviour is unchanged (base file, last mod scenario, or `--scenario <path>`). Unknown ids print the available ids and exit. There is no in-game campaign chooser. See [CAMPAIGNS.md](CAMPAIGNS.md#3-selecting-a-campaign).

**Authoring rule — start year:** set `year` at or after every character's `birth_year`. The base cast's latest birth year is 1502, so the example uses 1512; a copy of 1512 with year changed to 1494 is rejected at scenario load with `character '<name>' was born in <year>, after the campaign year <year>`, and the headless test checks it. The validator reports the same birth-year error. Programmatic `make_world` clamps future births to the start year so generated saves remain loadable. Either move the year forward or adjust the cast.

**Campaign identity in saves:** every new save writes `campaign <id>` after the `ITALIAN_WARS_SAVE 8` header. Loading checks it against the active scenario's id and rejects a mismatch with an explicit error; older saves without the line load under the active campaign. The format version stays **v8**; `World.campaign_id` holds the id and `iwmod inspect-save` prints the campaign and includes it in the save summary.

**UI:** the start-screen title is the campaign `title`, uppercased and fitted; the subtitle is still `ITALY, <year>`; the window title appends ` - <year>` only when the title does not already contain the year. The base game is unchanged (`THE ITALIAN WARS`). Other modal branding (`THE ITALIAN WARS`, `THE WORKSHOPS OF ITALY`, the family-tree title) remains fixed in this slice.

![The War of the League of Cambrai start screen: fitted title, ITALY, 1512 subtitle and starting strengths 10 / 8 / 7 / 8](screenshots/campaign-1512.png)

The tools tests validate both campaign files and reject bad ids, over-long titles and future births (`test_invalid_campaign_fields`); the headless test rejects a 1494 copy of 1512, while programmatic `make_world` clamps future births. **Limits:** powers remain four, provinces twelve, the Italy map fixed and company types four; no per-campaign victory conditions, starting-army compositions/extra armies or custom map; no in-game chooser, campaign editor or campaign-only mod; no campaign-local content overlay (full scenario only); older saves carry no campaign identity; other UI branding is fixed. **Next:** dynamic unit/company types, then variable powers/provinces/map.

## 5. Traits and ancillaries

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

## 6. Trait rules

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

## 7. Name pools

`name_pools` is an object with two required arrays:

```json
{
  "male": ["Lorenzo", "Giovanni", "Testo"],
  "female": ["Isabella", "Beatrice", "Testina"]
}
```

Both `male` and `female` must be present, be arrays, and be **non-empty arrays of non-empty strings**. Each entry is at most 64 characters and must not contain pipes or control characters (including DEL); commas are allowed in names because they are written inside the pipe-separated character-name field. Each is a full replacement for the built-in pool (12 male and 12 female names; the base JSON carries the same values).

Pools affect **newborns** only: a child's given name is drawn deterministically from the appropriate pool and combined with the father's surname, with the existing unique-name handling. Existing characters, starting characters and the built-in family fallback templates are not renamed. Adding "Testo" therefore does not rename an existing Testo-less cast; it gives future sons a chance to receive that given name. An absent `name_pools` section keeps the built-in pools; it does not remove names.

## 8. Character records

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

If `characters` is absent, the built-in family templates seed the campaign as before. That family-template topology is still code-side; v1.29.0 does not make it data-driven. Captains are still named **Captain** and use the rules for their Command.

## 9. Worked example: a lucky trait, a crown, a name, a character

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

## 10. Effects, saves and unknown names

- **Effect lookup:** `character_bonus(world, army)` sums the matching trait and ancillary definitions by name; `effective_command` is `army.command + command bonus`, clamped 0–5; `battle_morale_bonus` returns the summed morale bonus. Existing uses (province panel/pre-battle/battle top bar, fought-battle starting morale and auto-resolve command modifiers) read these values. Effects are command and morale only.
- **Save format unchanged (v8):** saves store trait/ancillary **names** on characters/armies, not definitions or resolved bonuses, and they distinguish a present empty list from an absent one. The current v8 writer always writes both trait/ancillary fields, even when empty; the reader preserves present-empty (explicit empty) and present content, while older saves that omit a field still get the automatic rule for that category. Thus explicit empty and one-sided lists survive save/load. Load the save with the same scenario (or one that defines the same names) and the effects resolve from that scenario. A name not present in the loaded scenario adds nothing; no new error is made for it at runtime. The format version remains **v8**; definitions, rules and name pools are static scenario content and are not saved.
- **No new dynamic state:** definitions, rules and name pools are static scenario content, not saved. There is no trait acquisition, trait experience, cooldown or event state in this slice.
- **No save-version bump:** save v8 and the existing v1–v7 best-effort loading remain. A save made with the base game and loaded with a scenario that removed a trait can therefore keep a now-unknown trait name with no effect.
- **Validation catches bad data before play:** duplicate effect names, duplicate references (in rules or character lists), out-of-range or non-64-bit-range integers, unknown rule/character references, delimiter/control characters where forbidden, over-long names and empty name pools are rejected by `iwmod validate-scenario` and the C++ parser; the schema documents the field shapes/ranges.

## 11. What is still fixed and next

v1.31.0 covers campaigns, buildings and character content, not the whole game. These remain engine/fixed content or bounded parts:

- **Campaigns:** data files under `assets/data/campaigns/` and mod `data/campaigns/` (base 1508 plus the 1512 example), selected with `--campaign`; saves carry the campaign id. The frame stays four powers, twelve provinces, the Italy map and four company types. No custom map, per-campaign victory conditions, starting-army compositions/extra armies, in-game chooser, campaign editor, campaign-only mod or campaign-local content overlay; older saves have no identity and other UI branding is fixed. See [Campaigns](#4-campaigns) and [CAMPAIGNS.md](CAMPAIGNS.md).

- **Buildings:** the catalogue is data (1–32 buildings, per-building levels and the closed effect vocabulary), but the first three indices still map the legacy market/walls/barracks fields and save slots (reordering them across saves is best-effort); indices 3+ are appended to the 10th province save field. There are no prerequisites/requirements, per-building unit unlocks, unique buildings/wonders, localisation or description display; only the base three building-card artworks exist, and the AI chooses the lowest-level building. See [Buildings](#3-buildings).
- **Units/companies:** still four fixed company types in fixed order and the fixed battle arrays/roster shape. Names, costs, shares, stats and matchups are data within them; adding a fifth type is not supported.
- **Powers and provinces:** still four powers and twelve provinces, with fixed ids/order and map geometry. The 160×160 Italy map is fixed.
- **Map:** still the fixed 160×160 Italy map. Multiple campaign files can vary the start within this frame, but there is no map data pipeline, scenario switcher for new maps or campaign editor.
- **Family templates:** still code when `characters` is absent; only an explicit `characters` array is data.
- **Names and effects:** no locale/display-name separation; trait/ancillary effects are only command/morale; `description` is parsed/stored but reserved and not displayed (no description UI/tooltip yet); no acquisition during play; automatic rules use exact Command only; Captains stay "Captain".
- **Loader/scripts:** the mod loader supports a scenario plus assets within these fixed limits; scripting stays at API 1 and script state is not saved.

**Next:** dynamic unit/company types, then variable powers/provinces/map and the remaining limits. See [ROADMAP.md](ROADMAP.md) and the plan docs ([MODDING_PLAN.md](plans/MODDING_PLAN.md), [ENGINE_PLAN.md](plans/ENGINE_PLAN.md)). Validation and tests run on the base, sample and campaign scenarios (C++ 3/3, tools 12/12, GUI self-test for this slice).

## 12. Validator and schema reference

- **Schema:** [`tools/scenario.schema.json`](../tools/scenario.schema.json). It documents `building_types`, `provinces[].buildings`, `traits`, `ancillaries`, `trait_rules`, `name_pools` and the optional `traits`/`ancillaries` arrays on `characters`, including the campaign identity/start fields used by campaign files. The schema documents field shapes/ranges; the validator and C++ parser enforce the full length/delimiter/duplicate and cross-reference rules.
- **Validator:** [`tools/iwmod.py`](../tools/iwmod.py) `validate-scenario <path>`; `validate-mod <dir>` for a mod folder. Both report the scenario limits and the building/character-content errors. The validator checks the campaign id/title limits and the birth-year rule, 1–32 buildings, unique safe ids, equal-length 1–20 cost/turn arrays, effect/unlock ranges, valid province building ids and starting levels against each building's max. When `traits` or `ancillaries` is absent, it uses the built-in names for reference checks, so partial character scenarios that reference Bold/Warhorse validate; the base, sample and both campaign files validate. Discovery (`discover_campaigns`) skips invalid campaign files; the validator reports their errors explicitly.
- **Example mod:** [`tools/iw_examples/sample-mod`](../tools/iw_examples/sample-mod).
- **Parser/engine:** `src/content.cpp` / `src/content.hpp` parse and validate the sections and expose `CampaignInfo`/`discover_campaigns`; `World.campaign_id` carries the scenario id into saves; `src/world.hpp` / `src/world.cpp` expose `World.building_defs`, `Province.extra_buildings`, `building_level`/`set_building_level`, `building_max_level`, `fortification_level`/`reduce_fortification`, plus `World.trait_defs`, `World.ancillary_defs`, `World.trait_rules`, `World.male_names`, `World.female_names`, `character_bonus`, `effective_command` and `battle_morale_bonus`. Campaign saves add the optional `campaign <id>` line after the v8 header and reject a mismatch on load.
- **Campaign files:** `id` 1–64 characters of letters/digits/`_`/`-`/`.` (no spaces/control); `title` 1–80 characters with no pipes/control; `year` at least 1; every character's `birth_year` at most the campaign year; the normal scenario validation; duplicate ids are allowed and the later registry file wins. Invalid campaign files are skipped by discovery (so use `validate-scenario`), and programmatic `make_world` clamps future births to the start year.
- **Rejected building data:** a non-array or empty/over-32 `building_types`; non-object entries; missing/empty names or names over 64 characters/with pipes or control characters; duplicate or over-64/unsafe ids; non-array or empty/over-20 `costs`/`turns`; non-integer, out-of-range or unequal-length cost/turn arrays; bad effect values, fortification outside 0/1 or unlock outside 0..max; and province `buildings` entries with unknown ids, non-integer values or levels above the building's max.
- **Rejected character data:** non-object entries; missing/empty names; trait/ancillary names over 64 characters or containing commas/pipes/control characters; name-pool entries over 64 characters or containing pipes/control characters; character names over 96 characters or containing pipes/control characters; duplicate effect names; duplicate references within a rule or character list; non-integer, out-of-64-bit-range or out-of-range effects (`command` -10..10, `morale` -20..20); duplicate rule commands or commands outside 1–5; rule or character references to unknown names; a non-array/missing/empty `name_pools.male` or `.female`; and non-string pool entries. `description` must be a string when present but is otherwise reserved.
- **Fallback warnings:** the validator warns when `traits`/`ancillaries` are absent (built-in effects), when `characters` is absent (built-in family templates), and when `companies` is absent (built-in companies). These are compatibility fallbacks, not errors.

## 13. Index

| Section | Link |
|---|---|
| What is data-driven in v1.31.0 | [1](#1-what-is-data-driven-in-v1310) |
| Where content lives and how to validate it | [2](#2-where-content-lives-and-how-to-validate-it) |
| Buildings | [3](#3-buildings) |
| Campaigns | [4](#4-campaigns) |
| Traits and ancillaries | [5](#5-traits-and-ancillaries) |
| Trait rules | [6](#6-trait-rules) |
| Name pools | [7](#7-name-pools) |
| Character records | [8](#8-character-records) |
| Worked example | [9](#9-worked-example-a-lucky-trait-a-crown-a-name-a-character) |
| Effects, saves and unknown names | [10](#10-effects-saves-and-unknown-names) |
| What is still fixed and next | [11](#11-what-is-still-fixed-and-next) |
| Validator and schema reference | [12](#12-validator-and-schema-reference) |
| Index | [13](#13-index) |
