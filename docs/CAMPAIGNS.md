# Campaigns

v1.31.0 is the **third content-moddability slice**: campaigns are data, and saves carry campaign identity. The base game still starts in **spring 1508**; the new example campaign `italy_1512` starts four years later, with its own title, year, starting treasury and starting strengths. Both have the same four powers, twelve provinces, Italy map, characters, building catalogue and four shipped unit types. **v1.32.0** then makes the company catalogue variable (1–16 types over the four engine battle archetypes), so a campaign file can now vary its units too; the shipped 1508 and 1512 files still use the original four. See [UNITS.md](UNITS.md).

![The War of the League of Cambrai start screen: title "THE WAR OF THE LEAGUE OF CAMBRAI", subtitle "ITALY, 1512", starting strengths 10 / 8 / 7 / 8](screenshots/campaign-1512.png)

## Table of contents

1. [What a campaign is](#1-what-a-campaign-is)
2. [Campaign files and discovery](#2-campaign-files-and-discovery)
3. [Selecting a campaign](#3-selecting-a-campaign)
4. [The two shipped campaigns](#4-the-two-shipped-campaigns)
5. [Authoring a campaign](#5-authoring-a-campaign)
6. [Campaign identity in saves](#6-campaign-identity-in-saves)
7. [Start screen and window title](#7-start-screen-and-window-title)
8. [Validation, tests and verification](#8-validation-tests-and-verification)
9. [Limits and next](#9-limits-and-next)
10. [Index](#10-index)

## 1. What a campaign is

A **campaign** is a complete scenario JSON file: powers, provinces, buildings, characters, companies, traits/ancillaries and name pools, plus the identity fields `id`, `title`, `year` and the start settings (`season`, `starting_treasury`, each power's `starting_strength`, and the other existing scenario fields). It is the same format used by the base [`italy_1508.json`](../assets/data/italy_1508.json) and by a mod's `data/scenario.json`, so all v1.29 character-content and v1.30 building-catalogue rules apply unchanged.

Campaigns are compared by `id`, displayed by `title`, and start at `year`; the existing scenario shape supplies everything else. The fixed frame is still:

- **Four powers** in their existing order and with their existing ids (France, Venice, Papal States, Spain).
- **Twelve provinces** and the fixed Italy map/geometry.
- **Four engine battle types** (pike, sword, crossbow, cavalry) with their fixed mechanics, models and cards. The company catalogue is data from v1.32.0: 1–16 types, each choosing one of those four via `battle_type`; the shipped campaigns keep the original four (Pikes, Swords, Crossbows, Cavalry).
- The same victory/defeat rules: hold all three rival capitals; lose your own capital and the campaign is over.

There is no campaign-specific victory condition, map, rules script or content overlay yet. Changing any of those needs engine work, not another campaign file.

## 2. Campaign files and discovery

`discover_campaigns(base_data_dir, mod_dirs)` in `src/content.cpp` builds the registry at run time:

1. The base file **`<base_data_dir>/italy_1508.json`** is added first.
2. Every **`*.json`** file directly under **`<base_data_dir>/campaigns/`** is added, sorted by filename.
3. For each active mod in load order, every **`*.json`** file directly under that mod's **`data/campaigns/`** is added, sorted by filename.

There is **no registry or index file**: adding a campaign means adding a JSON file in one of those directories. Files in subdirectories are not scanned. A campaign file is loaded and validated to read its `id` and `title`; **invalid campaign files are skipped during discovery**, so the campaign will not be selectable with `--campaign`. Validate files explicitly before shipping.

**Duplicate ids: the later file wins.** Later means: after the base file come base campaign files in filename order, then each mod's campaign files in mod load order and filename order. A later file with the same `id` replaces the earlier entry and becomes the campaign that `--campaign` loads. The base campaign itself can therefore be replaced by a later file with id `italy_1508`, though doing that is a deliberate override; use a distinct id for a separate campaign.

The **id** is the stable selection and save key: **1–64 characters** of letters, digits, `_`, `-` or `.`, with no spaces or control characters. The **title** is display text, **1–80 characters**, with no pipes or control characters. The C++ parser and validator enforce both rules (the schema records the id pattern and title length), so the save `campaign <id>` token is always safe. The id need not match the filename; the filename only affects load order within a directory.

A mod's campaigns are discovered only when that mod is active in the resolved `--mod` chain. From v1.33.0 a mod no longer needs a `data/scenario.json`: campaign-only mods (campaigns only), patch-only mods and mixed mods are valid — see [Mods and campaigns](#mods-and-campaigns).

## 3. Selecting a campaign

Use **`--campaign <id>`** at start-up:

```sh
./build/italian-wars --campaign italy_1512
./build/italian-wars --campaign italy_1512 --faction 1
./build/italian-wars --campaign italy_1512 --screenshot out.png --faction 0
```

- The id is looked up in the registry from section 2 (base plus active mods). `--campaign` requires a following non-flag value; a missing or flag-like value (for example `--campaign --mod x`) exits with `CAMPAIGN: --campaign requires a campaign id.` Because of that rule, an id intended for `--campaign` should not begin with `-`, even though `-` is allowed inside an id.
- `--campaign` and **`--scenario`** are mutually exclusive; using both exits with a `CAMPAIGN:` error.
- `--campaign` may be combined with `--mod`: the mods' `data/campaigns/` files are discovered, their assets/scripts remain active, and their `data/patches/*.json` are applied on top of the selected campaign. From v1.33.0 a mod does not need `data/scenario.json`; campaign-only and patch-only mods work here. The selected campaign file, not the last mod scenario, supplies the world under `--campaign`. The mod log says `campaign selected by --campaign` and the additive patch count instead of naming a mod scenario source.
- An **unknown or invalid** id prints `CAMPAIGN: unknown or invalid campaign '<id>'. Available: ...` and exits without opening the window. The list is the discovered ids in registry order (base first).
- Without `--campaign`: the base `italy_1508.json` is used (plus active mods' patches), or the last-loaded full-scenario mod's `data/scenario.json` (plus all patches), or the direct `--scenario <path>` file (no mods/patches). Patch-only and campaign-only mods leave the base as the scenario.
- `--scenario <path>` remains the direct-file escape hatch. It loads that file without discovery; its `id` must still satisfy the same 1–64 token rule and becomes the campaign identity used by a save made from it. `--scenario` cannot be combined with `--mod` or `--campaign`.
- Victory, defeat and the rest of the campaign rules are unchanged by the selector.

There is **no in-game campaign chooser**. The registry is used only for `--campaign` and its validation message; the start screen still lets you choose one of the four powers inside the already-selected campaign. Active mods' additive patches apply after the campaign is selected; see [ADDONS.md](ADDONS.md).

## 4. The two shipped campaigns

### Base: `italy_1508`

[`assets/data/italy_1508.json`](../assets/data/italy_1508.json) is the base campaign and keeps its old behaviour:

| Field | Value |
|---|---|
| `id` | `italy_1508` |
| `title` | `The Italian Wars` |
| `year` / `season` | 1508 / spring |
| `starting_treasury` | 160 |
| Starting strengths (France / Venice / Papal States / Spain) | 9 / 8 / 8 / 9 |

### Example: `italy_1512`

[`assets/data/campaigns/italy_1512.json`](../assets/data/campaigns/italy_1512.json) is a second campaign that uses the existing scenario shape. Compared with the base file it changes only:

| Field | Base 1508 | Example 1512 |
|---|---|---|
| `id` | `italy_1508` | `italy_1512` |
| `title` | `The Italian Wars` | `The War of the League of Cambrai` |
| `year` | 1508 | 1512 |
| `starting_treasury` | 160 | 170 |
| Starting strengths (France / Venice / Papal States / Spain) | 9 / 8 / 8 / 9 | 10 / 8 / 7 / 8 |

It keeps the same four powers, twelve provinces, map, characters, building catalogue and four shipped unit types (from v1.32.0 a campaign file may instead ship a different 1–16 unit catalogue within the four engine archetypes). The 1512 start screen in the screenshot shows the fitted title `THE WAR OF THE LEAGUE OF CAMBRAI`, the `ITALY, 1512` subtitle and strengths 10 / 8 / 7 / 8 at 1600×900.

**Why 1512?** A character born after the campaign year is rejected when the scenario loads: `character '<name>' was born in <year>, after the campaign year <campaign year>`. The base cast's latest birth year is 1502, so 1512 clears it; a copy of the 1512 file with `year` changed to 1494 fails to load (the headless test checks this). The validator reports the same birth-year error. Programmatic `make_world` calls clamp a future birth year to the start year so a save built that way remains loadable. See the authoring rule below.

## 5. Authoring a campaign

1. Start from a complete existing scenario (for example the base file or `italy_1512`) and copy it.
2. Put it in `assets/data/campaigns/<name>.json`, or in `data/campaigns/<name>.json` inside a mod. From v1.33.0 the mod may be campaign-only (no `data/scenario.json`); it still needs the required manifest `data` and `assets` arrays.
3. Set a unique, stable **`id`** (1–64 letters/digits/`_`/`-`/`.`; no spaces/control), a display **`title`** (1–80 chars, no pipes/control), and the desired **`year`**, **`season`**, **`starting_treasury`**, starting strengths and content.
4. Follow the **birth-year rule:** `year` must be at least every character's `birth_year`. With the base cast, that means 1502 or later; the example uses 1512. If you use a custom cast, either move the year forward or adjust the characters. Scenario load rejects a future birth with `character '<name>' was born in <year>, after the campaign year <year>`; the validator also reports it. Programmatic `make_world` clamps a future birth to the start year to keep generated saves loadable.
5. Validate the file with the normal scenario validator, then run it with `--campaign` (or test the exact file with `--scenario` first):

```sh
python3 tools/iwmod.py validate-scenario assets/data/campaigns/italy_1512.json
./build/italian-wars --campaign italy_1512
```

For a campaign inside a campaign-only mod (no standalone `data/scenario.json`), use `--check-scenario --mod <dir> --campaign <id>` as the merged check; `validate-scenario` remains for one complete file.

6. Keep the fixed frame: four powers, twelve provinces and the Italy map. The company catalogue is also part of the full scenario (1–16 types over four engine battle archetypes from v1.32.0; no per-campaign starting-company rosters beyond `default_share` and starting strength). A campaign file is a **full scenario**, not an additive patch; it does not inherit content from the base file. To vary content, include the full `building_types`, `characters`, `companies`, `traits`, `ancillaries`, `trait_rules` and `name_pools` sections you want. From v1.33.0, active mods' `data/patches/*.json` can layer content on top of the selected campaign (there is no per-campaign patch file and no campaign-local inheritance beyond patches; see [ADDONS.md](ADDONS.md)).

Useful rules: `id` and `title` must be non-empty strings; `year` is at least 1; `season` is 0–3. Character names, trait names and other fields keep all the v1.29/v1.30 rules and limits. The schema is [`tools/scenario.schema.json`](../tools/scenario.schema.json); the full content rules are in [CONTENT_MODDING.md](CONTENT_MODDING.md).

The campaign files are static data (not saved) and are included with the assets in the Linux source/release and Windows packages. The registry has no separate manifest or index to update.

### Mods and campaigns

A mod may add `data/campaigns/*.json`. From v1.33.0 a **campaign-only mod is possible**: the manifest needs at least one of `data/scenario.json`, `data/patches/*.json` or `data/campaigns/*.json` (the `data` and `assets` arrays are still required; `scripts` is optional), so a mod that only provides a campaign file is valid and its campaign appears in the `--campaign` registry when the mod is active.

Under `--campaign`, the chosen campaign supplies the scenario, while active mods still contribute campaign files, patches, assets and scripts. A campaign-only mod selected with `--mod` alone does not auto-select its campaign: the base scenario loads (plus any patches), and the campaign is merely registered. Without `--campaign`, the scenario is the last-loaded full-scenario mod's `data/scenario.json` if any, otherwise the base file; all active patches apply in load order. A patch-only mod has no scenario and leaves the base (or campaign) selected. See [ADDONS.md](ADDONS.md) for the mod-type, patch-merge and `--check-scenario` details.

## 6. Campaign identity in saves

The save format stays **`ITALIAN_WARS_SAVE 8`**, but every new save writes a campaign line immediately after the header:

```text
ITALIAN_WARS_SAVE 8
campaign italy_1512
player 0
...
```

- The value is the active scenario's **id** (`World.campaign_id`), not its title or file path. It is written for the base campaign too (`campaign italy_1508`).
- On load, a present campaign line must match the active scenario's id. Otherwise loading fails, leaves the current campaign untouched, and reports: `Save belongs to campaign 'italy_1512'; active campaign is 'italy_1508'.`
- A save from `--campaign italy_1512` therefore needs that same id active when it is loaded. A save from a direct `--scenario` file uses that file's id; changing the id changes the save's identity.
- **Older saves without the line load under whichever campaign is active** (best-effort, per the WIP save policy). They carry no identity and are not pinned to 1508. The old v1–v7 loaders and the campaign-less save path remain; the format version did not change.
- `iwmod inspect-save` prints the `campaign` field and includes it in the save summary (empty for an older save without the line).
- The line stores only the id. A renamed title or moved file with the same id stays compatible; a changed id is a mismatch.

Keep campaign ids stable once players have saves. See [docs/plans/MODDING_PLAN.md](plans/MODDING_PLAN.md#9-saves-and-compatibility) for the current save boundary and the target save-metadata work.

## 7. Start screen and window title

- The start screen's **title** is the scenario's `title`, uppercased and fitted to the available width. The base campaign is unchanged (`THE ITALIAN WARS`); the 1512 example shows `THE WAR OF THE LEAGUE OF CAMBRAI`.
- The subtitle remains `ITALY, <year>`: the example shows `ITALY, 1512`. The map is still Italy.
- The **window title** is `scenario.title`, with ` - <year>` appended only when the title does not already contain the year text: the base shows `The Italian Wars - 1508`; the 1512 example shows `The War of the League of Cambrai - 1512`.
- The rest of the interface branding is still fixed/Italy-branded in this slice: `THE ITALIAN WARS` on the campaign/modal headers, `THE WORKSHOPS OF ITALY`, the family-tree title and other modal strings do not come from the campaign file. Only the start-screen title/subtitle and window title are campaign-driven.
- Faction cards, colours, seats, army names, taglines, starting strengths and capitals still come from the existing scenario power records (so they can be edited per campaign), but the four powers' ids/order and the four-card layout stay fixed.
- No new visual elements beyond the title/subtitle were added; the only new capture is the current v1.31.0 [campaign-1512.png](screenshots/campaign-1512.png) at 1600×900.

## 8. Validation, tests and verification

Campaign files use the same validator as any scenario:

```sh
python3 tools/iwmod.py validate-scenario assets/data/campaigns/italy_1512.json
```

Discovery itself is lenient (invalid files are skipped). Validation is strict and is the way to catch a broken campaign before it disappears from `--campaign`. For a campaign in a campaign-only mod or with patches, use `./build/italian-wars --check-scenario --campaign <id> --mod <dir>`; `validate-scenario` still expects one complete campaign file and does not merge patches. Invalid patch/scenario loads print `SCENARIO: <error>` and exit 1 (no fallback) when patches are present, `--scenario` is explicit or `--check-scenario` is set; see [ADDONS.md](ADDONS.md). The C++ parser and validator enforce the id/title and birth-year rules; the schema records the id pattern and title length. Campaign `.json` files under `assets/data/campaigns/` are covered by the tools test `test_campaign_files_validate` (both `italy_1508.json` and `italy_1512.json`); `test_invalid_campaign_fields` rejects a bad id, an over-long title and a future birth year.

Headless tests cover:

- `discover_campaigns` finds both `italy_1508` and `italy_1512` in the base data directory.
- Loading `italy_1512` gives id `italy_1512`, title `The War of the League of Cambrai`, year 1512 and the expected content; `make_world` starts in 1512 with `World.campaign_id == "italy_1512"`.
- A 1512 save contains `campaign italy_1512`, round-trips under the 1512 scenario and keeps the campaign id.
- Loading that save under the base scenario is rejected with a campaign-mismatch error (the message names `campaign 'italy_1512'`).
- A save with the campaign line removed loads under the base scenario (older-save best-effort).
- A copy of the 1512 file with the year changed to 1494 is rejected at load with the "after the campaign year" error.
- The tools campaign test validates both shipped campaign files, and `test_invalid_campaign_fields` rejects bad ids/titles/future births; `inspect-save` prints and parses the campaign line (the save summary includes it). Independently of the loader, programmatic `make_world` clamps a future birth year to the start year so a save built that way remains loadable.

Verification for v1.31.0: **C++ 3/3**, **tools 12/12** (new `test_campaign_files_validate` and `test_invalid_campaign_fields`), GUI self-test; base, sample and campaign files validate. Manual 1600×900 capture of the 1512 start screen: title `THE WAR OF THE LEAGUE OF CAMBRAI`, subtitle `ITALY, 1512`, strengths 10 / 8 / 7 / 8; current v1.31.0 capture [campaign-1512.png](screenshots/campaign-1512.png). No other new visual capture. At v1.32.0 the campaign frame gains the variable company catalogue (same four engine archetypes; base/1512/sample still four). At v1.33.0 campaign-only and patch-only mods are possible and additive patches apply to the selected campaign; current totals are **C++ 3/3, tools 13/13**, with unit tests in [UNITS.md](UNITS.md#10-validation-tests-and-verification) and patch tests in [ADDONS.md](ADDONS.md#10-worked-example-a-patch-only-add-on).

## 9. Limits and next

- Powers remain exactly four (fixed ids/order), provinces exactly twelve, the map is still the fixed Italy 160×160 grid. The company catalogue is data from v1.32.0: **1–16 types over the four engine battle archetypes**, so a campaign may vary its units; the shipped campaigns use four. Campaigns vary start year/season, starting treasury, starting strengths, title and content **within those fixed limits**.
- No per-campaign victory conditions, explicit starting-company rosters, extra starting armies or custom map. Starting army names/strengths still come from the existing scenario power fields; starting companies follow the catalogue `default_share` and starting strength. Unit limits (four engine archetypes/models/cards, 16-type cap, 14-strength cap, no per-unit art) are in [UNITS.md](UNITS.md).
- No in-game campaign chooser; selection is the `--campaign` command-line flag. No campaign editor.
- Campaign-only mods are now possible (v1.33.0): a mod may ship only `data/campaigns/*.json`; patch-only mods are also possible. There is no per-campaign patch file or patch target selection, and campaign files themselves remain full scenarios; active mods' patches apply to whichever scenario/campaign is selected. No campaign-local vs global content overlay beyond patches.
- Older saves have no campaign identity and load under the active campaign (best-effort). Mismatched newer saves are rejected explicitly.
- Other modal/interface branding remains fixed/Italy-branded; only the start-screen title/subtitle and window title are campaign-driven.
- Additive content patches are supported (v1.33.0; content sections only, no deletion/reorder, character family links index-sensitive; see [ADDONS.md](ADDONS.md)). Full-scenario mods remain supported and still use last-scenario-wins.
- **Next:** variable powers/provinces/map, then deeper fog of war and multi-army battles. See [ROADMAP.md](ROADMAP.md).

## 10. Index

| Section | Link |
|---|---|
| What a campaign is | [1](#1-what-a-campaign-is) |
| Campaign files and discovery | [2](#2-campaign-files-and-discovery) |
| Selecting a campaign | [3](#3-selecting-a-campaign) |
| The two shipped campaigns | [4](#4-the-two-shipped-campaigns) |
| Authoring a campaign | [5](#5-authoring-a-campaign) |
| Campaign identity in saves | [6](#6-campaign-identity-in-saves) |
| Start screen and window title | [7](#7-start-screen-and-window-title) |
| Validation, tests and verification | [8](#8-validation-tests-and-verification) |
| Limits and next | [9](#9-limits-and-next) |
| Index | [10](#10-index) |
