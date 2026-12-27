# Content modding — characters, traits, ancillaries and names

v1.29.0 is the first **content-moddability slice**. Traits, ancillaries, automatic starting-trait rules, newborn name pools and explicit character traits/ancillaries are now scenario data. Adding a custom trait, ancillary, given name or character needs only JSON edits and a validation run, not an engine source change.

This guide covers what is data-driven in v1.29.0 and what is not. Buildings, unit types, powers, provinces, map geometry and whole campaigns remain fixed; see [What is still fixed](#9-what-is-still-fixed-and-next).

## Table of contents

1. [What is data-driven in v1.29.0](#1-what-is-data-driven-in-v1290)
2. [Where content lives and how to validate it](#2-where-content-lives-and-how-to-validate-it)
3. [Traits and ancillaries](#3-traits-and-ancillaries)
4. [Trait rules](#4-trait-rules)
5. [Name pools](#5-name-pools)
6. [Character records](#6-character-records)
7. [Worked example: a lucky trait, a crown, a name, a character](#7-worked-example-a-lucky-trait-a-crown-a-name-a-character)
8. [Effects, saves and unknown names](#8-effects-saves-and-unknown-names)
9. [What is still fixed and next](#9-what-is-still-fixed-and-next)
10. [Validator and schema reference](#10-validator-and-schema-reference)
11. [Index](#11-index)

## 1. What is data-driven in v1.29.0

The scenario JSON (base `assets/data/italy_1508.json`, or a mod's `data/scenario.json`) now has these optional character-content sections:

| Section | What it controls |
|---|---|
| `traits` | Trait definitions: name, optional description, command and morale effects. |
| `ancillaries` | Ancillary definitions with the same shape and effect ranges. |
| `trait_rules` | Automatic starting-trait assignment for each base Command 1–5: which traits/ancillaries a Captain, a newborn or a character with no explicit lists receives. |
| `name_pools` | Male and female given-name pools for newborn characters. |
| `characters[].traits` / `characters[].ancillaries` | Optional explicit lists for an initial character; an explicit list (including an empty one) is preserved at seed. |

The engine exposes `World.trait_defs`, `World.ancillary_defs`, `World.trait_rules`, `World.male_names` and `World.female_names`. `character_bonus(world, army)`, `effective_command(world, army)` and `battle_morale_bonus(world, army)` resolve effects from the definitions **by name**. Trait/ancillary effects remain command and morale only.

**Not data-driven yet:** building lines, unit/company types, powers, province count, map geometry and the campaign scenario itself are still fixed. This slice does not add locale/display-name separation (names are the keys), trait/ancillary acquisition during play, or new effects. Family templates remain the fallback for scenarios without `characters`.

## 2. Where content lives and how to validate it

The base game reads [`assets/data/italy_1508.json`](../assets/data/italy_1508.json). A mod can ship its own scenario at `data/scenario.json`; the sample mod is [`tools/iw_examples/sample-mod/data/scenario.json`](../tools/iw_examples/sample-mod/data/scenario.json). Both carry the v1.29.0 sections. Run the base or a scenario directly with `--scenario <path>`; run a mod with `--mod <mod-dir>`.

Validate a scenario file:

```sh
python3 tools/iwmod.py validate-scenario assets/data/italy_1508.json
python3 tools/iwmod.py validate-scenario tools/iw_examples/sample-mod/data/scenario.json
```

Validate a mod folder (manifest plus its scenario):

```sh
python3 tools/iwmod.py validate-mod tools/iw_examples/sample-mod
```

`tools/scenario.schema.json` documents the JSON shape; the validator reports field-level errors for the new sections and the existing fixed limits. `new-mod` copies the base scenario, so a fresh scaffold starts with valid v1.29.0 character content. The schema and validator are the reference for every constraint below; see [Validator and schema reference](#10-validator-and-schema-reference).

There is no new visual interface for editing content: edit the JSON, validate it, then run with `--scenario` or `--mod`. No new screenshot accompanies this data-only slice.

## 3. Traits and ancillaries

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

## 4. Trait rules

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

## 5. Name pools

`name_pools` is an object with two required arrays:

```json
{
  "male": ["Lorenzo", "Giovanni", "Testo"],
  "female": ["Isabella", "Beatrice", "Testina"]
}
```

Both `male` and `female` must be present, be arrays, and be **non-empty arrays of non-empty strings**. Each entry is at most 64 characters and must not contain pipes or control characters (including DEL); commas are allowed in names because they are written inside the pipe-separated character-name field. Each is a full replacement for the built-in pool (12 male and 12 female names; the base JSON carries the same values).

Pools affect **newborns** only: a child's given name is drawn deterministically from the appropriate pool and combined with the father's surname, with the existing unique-name handling. Existing characters, starting characters and the built-in family fallback templates are not renamed. Adding "Testo" therefore does not rename an existing Testo-less cast; it gives future sons a chance to receive that given name. An absent `name_pools` section keeps the built-in pools; it does not remove names.

## 6. Character records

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

## 7. Worked example: a lucky trait, a crown, a name, a character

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

5. **Add a character** with explicit lists (the full record from section 6), or omit `traits`/`ancillaries` to let the command-4 rule supply `Lucky` and `Crown`. To exercise the rule with the base cast, add the two keys from section 6 to `characters[0]` instead.

6. **Validate**:

   ```sh
   python3 tools/iwmod.py validate-scenario /path/to/your/scenario.json
   ```

With a base-Command-4 character carrying `Lucky` and `Crown`, the test expects effective Command **5** (base 4 + Lucky's 1 + Crown's 0, clamped 0–5) and a fought-battle morale bonus of **3** (Lucky 2 + Crown 1). With no explicit lists, the same command-4 rule produces the same `Lucky`/`Crown` lists. The test also checks that its custom male/female pools are stored in the world, and that explicit empty and one-sided lists survive save/load (an absent field in an older save is filled from the rule; a present empty field is preserved). The save format version remains **v8**; definitions, rules and pools are not saved (section 8).

There is no display-name/localisation layer here: "Lucky" is both the key and the shown name. Renaming a definition's `name` requires updating every rule and character reference. `description` is parsed/stored but reserved: changing it does not change any current visible presentation (no panel/roster/prompt descriptions or tooltip yet).

## 8. Effects, saves and unknown names

- **Effect lookup:** `character_bonus(world, army)` sums the matching trait and ancillary definitions by name; `effective_command` is `army.command + command bonus`, clamped 0–5; `battle_morale_bonus` returns the summed morale bonus. Existing uses (province panel/pre-battle/battle top bar, fought-battle starting morale and auto-resolve command modifiers) read these values. Effects are command and morale only.
- **Save format unchanged (v8):** saves store trait/ancillary **names** on characters/armies, not definitions or resolved bonuses, and they distinguish a present empty list from an absent one. The current v8 writer always writes both trait/ancillary fields, even when empty; the reader preserves present-empty (explicit empty) and present content, while older saves that omit a field still get the automatic rule for that category. Thus explicit empty and one-sided lists survive save/load. Load the save with the same scenario (or one that defines the same names) and the effects resolve from that scenario. A name not present in the loaded scenario adds nothing; no new error is made for it at runtime. The format version remains **v8**; definitions, rules and name pools are static scenario content and are not saved.
- **No new dynamic state:** definitions, rules and name pools are static scenario content, not saved. There is no trait acquisition, trait experience, cooldown or event state in this slice.
- **No save-version bump:** save v8 and the existing v1–v7 best-effort loading remain. A save made with the base game and loaded with a scenario that removed a trait can therefore keep a now-unknown trait name with no effect.
- **Validation catches bad data before play:** duplicate effect names, duplicate references (in rules or character lists), out-of-range or non-64-bit-range integers, unknown rule/character references, delimiter/control characters where forbidden, over-long names and empty name pools are rejected by `iwmod validate-scenario` and the C++ parser; the schema documents the field shapes/ranges.

## 9. What is still fixed and next

v1.29.0 deliberately does **not** make the whole game content-driven. These remain engine/fixed content:

- **Buildings:** still the three fixed lines (market/walls/barracks), fixed province fields and UI rows, max level 3. Only names/costs/turns/effects are data within those lines.
- **Units/companies:** still four fixed company types in fixed order and the fixed battle arrays/roster shape. Names, costs, shares, stats and matchups are data within them; adding a fifth type is not supported.
- **Powers and provinces:** still four powers and twelve provinces, with fixed ids/order and map geometry. The 160×160 Italy map is fixed.
- **Campaigns/map:** still Italy, spring 1508. There is no scenario switcher for new maps, no map data pipeline and no campaign editor.
- **Family templates:** still code when `characters` is absent; only an explicit `characters` array is data.
- **Names and effects:** no locale/display-name separation; trait/ancillary effects are only command/morale; `description` is parsed/stored but reserved and not displayed (no description UI/tooltip yet); no acquisition during play; automatic rules use exact Command only; Captains stay "Captain".
- **Loader/scripts:** the mod loader supports a scenario plus assets within these fixed limits; scripting stays at API 1 and script state is not saved.

**Next:** data-driven buildings, then companies/units, then campaigns/map and the remaining limits. See [ROADMAP.md](ROADMAP.md) and the plan docs ([MODDING_PLAN.md](plans/MODDING_PLAN.md), [ENGINE_PLAN.md](plans/ENGINE_PLAN.md)). Validation and tests still run on the base and sample scenarios (C++ 3/3, tools 10/10, GUI self-test for this slice).

## 10. Validator and schema reference

- **Schema:** [`tools/scenario.schema.json`](../tools/scenario.schema.json). It documents `traits`, `ancillaries`, `trait_rules`, `name_pools` and the optional `traits`/`ancillaries` arrays on `characters`, alongside the existing fixed-scenario fields. The schema documents field shapes/ranges; the validator and C++ parser enforce the full length/delimiter/duplicate rules.
- **Validator:** [`tools/iwmod.py`](../tools/iwmod.py) `validate-scenario <path>`; `validate-mod <dir>` for a mod folder. Both report the fixed scenario limits and the character-content errors. When `traits` or `ancillaries` is absent, the validator uses the built-in names for reference checks, so partial scenarios that reference Bold/Warhorse validate; the base and sample validate.
- **Example mod:** [`tools/iw_examples/sample-mod`](../tools/iw_examples/sample-mod).
- **Parser/engine:** `src/content.cpp` / `src/content.hpp` parse and validate the sections; `src/world.hpp` / `src/world.cpp` expose `World.trait_defs`, `World.ancillary_defs`, `World.trait_rules`, `World.male_names`, `World.female_names`, `character_bonus`, `effective_command` and `battle_morale_bonus`.
- **Rejected data:** non-object entries; missing/empty names; trait/ancillary names over 64 characters or containing commas/pipes/control characters; name-pool entries over 64 characters or containing pipes/control characters; character names over 96 characters or containing pipes/control characters; duplicate effect names; duplicate references within a rule or character list; non-integer, out-of-64-bit-range or out-of-range effects (`command` -10..10, `morale` -20..20); duplicate rule commands or commands outside 1–5; rule or character references to unknown names; a non-array/missing/empty `name_pools.male` or `.female`; and non-string pool entries. `description` must be a string when present but is otherwise reserved.
- **Fallback warnings:** the validator warns when `traits`/`ancillaries` are absent (built-in effects), when `characters` is absent (built-in family templates), and when `companies` is absent (built-in companies). These are compatibility fallbacks, not errors.

## 11. Index

| Section | Link |
|---|---|
| What is data-driven in v1.29.0 | [1](#1-what-is-data-driven-in-v1290) |
| Where content lives and how to validate it | [2](#2-where-content-lives-and-how-to-validate-it) |
| Traits and ancillaries | [3](#3-traits-and-ancillaries) |
| Trait rules | [4](#4-trait-rules) |
| Name pools | [5](#5-name-pools) |
| Character records | [6](#6-character-records) |
| Worked example | [7](#7-worked-example-a-lucky-trait-a-crown-a-name-a-character) |
| Effects, saves and unknown names | [8](#8-effects-saves-and-unknown-names) |
| What is still fixed and next | [9](#9-what-is-still-fixed-and-next) |
| Validator and schema reference | [10](#10-validator-and-schema-reference) |
| Index | [11](#11-index) |
