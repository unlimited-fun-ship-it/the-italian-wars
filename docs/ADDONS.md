# Add-ons and additive content patches

**v1.40.0 current state:** company-type and building-type catalogue counts have no cap (previously 16 and 32); positional `matchup` rows may have up to the company count, and tags/seed/colour/cost arrays keep only their structural limits. A mod can ship maps through scenario-relative/data paths (`data/maps/...` with `map.json`, elevation and province PNGs; maps are not a separate registry/overlay), but map **PNG geometry** is validated by the engine, while the tools validate map JSON/province ids. Powers/provinces/settlements/map size are uncapped with one settlement per province; see [MAP_DATA.md](MAP_DATA.md). Additive patches still merge by id/name and can add companies/buildings/maps; `map` is not a patch-merge key (use a full scenario/campaign for a custom map).

v1.33.0 is the **fifth content-moddability slice**: a mod no longer has to ship a complete scenario copy. A mod can add **additive content patches** in `data/patches/*.json`, and a mod can now be **patch-only** (no `data/scenario.json`), **campaign-only** (only `data/campaigns/*.json`) or still a full-scenario mod. Patches are partial scenario objects applied on top of whichever base, full scenario or campaign is active.

![A patch-only mod on the base campaign (pre-v1.38 UI, historical): Companies includes Arquebusiers 1, Buildings includes Cathedral 1, the old top bar shows +47 income, and the old recruit page hint is in its own row](screenshots/addon-patch.png)

## Table of contents

1. [What a patch is](#1-what-a-patch-is)
2. [Discovery and apply order](#2-discovery-and-apply-order)
3. [The patch object and merge rules](#3-the-patch-object-and-merge-rules)
4. [Mod manifests and mod types](#4-mod-manifests-and-mod-types)
5. [Shorter matchup rows](#5-shorter-matchup-rows)
6. [Campaigns and `--campaign`](#6-campaigns-and---campaign)
7. [Validation and `--check-scenario`](#7-validation-and---check-scenario)
8. [Logs, UI and the screenshot](#8-logs-ui-and-the-screenshot)
9. [Saves and compatibility](#9-saves-and-compatibility)
10. [Worked example: a patch-only add-on](#10-worked-example-a-patch-only-add-on)
11. [Limits and next](#11-limits-and-next)
12. [Index](#12-index)

## 1. What a patch is

A **patch** is a JSON object that changes part of a scenario. It can add or override:

- campaign identity and start values: `id`, `title`, `year`, `season`, `starting_treasury`;
- `powers`, `provinces`, `building_types` and `companies` (merged by `id`);
- `characters`, `traits` and `ancillaries` (merged by `name`);
- `trait_rules` (merged by `command`);
- `name_pools` (`male`/`female` names append; other fields replace);
- any other allowed top-level field by replacement/recursive merge.

It is **not** a new scenario format and not a full file. After all patches are merged, the usual scenario parser validates the result completely: powers must be 2–8 (v1.34.0), provinces twelve, companies 1–16, buildings 1–32, references must resolve, and so on. A patch that produces invalid data is rejected by the normal loader.

The allowed top-level keys are exactly:

`id`, `title`, `year`, `season`, `starting_treasury`, `powers`, `provinces`, `building_types`, `companies`, `characters`, `traits`, `ancillaries`, `trait_rules`, `name_pools`.

Any other top-level key — including a stray `schema_version` or a typo such as `bogus` — is an explicit error (`Patch <path>: unknown top-level key '...'`). Patches have no `schema_version` field.

There is a **shipped patch-only example** at [`tools/iw_examples/addon-example`](../tools/iw_examples/addon-example): `mod.json` plus `data/patches/additions.json`, with `data: ["data"]`, `assets: []`, `scripts: []` and no `data/scenario.json`. It adds the fifth company Arquebusiers, the Cathedral building, the Firebrand trait, one male name (Ascanio) and Lombardy's starting Cathedral. The screenshots and manual `/tmp` checks use a similar add-on; the C++ test uses the name Ascanio and a Pikes matchup override.

Patches cover scenario **content**. Assets and scripts remain separate mod mechanisms: a mod's `assets/` files overlay base assets per file and its `scripts/` Squirrel files load through the normal script path. A patch cannot add or override an asset or a script.

## 2. Discovery and apply order

The engine finds patches at:

- `<mod>/data/patches/*.json` for each active mod, sorted by filename within that mod.

Files in subdirectories are not scanned. Patches from all active mods are collected in **resolved mod load order** (dependencies first, then `load_after`/`load_before`), so a later mod's patch applies after an earlier mod's patch. `ModManifest.patch_paths` records the files.

The selected scenario is established first, then every patch is applied in order:

1. the active scenario — the base `assets/data/italy_1508.json`, or the last-loaded full-scenario mod's `data/scenario.json`, or the campaign file chosen with `--campaign`;
2. base campaign patches, then each active mod's patches in mod load order (each mod sorted by filename);
3. the merged object is parsed and validated by the normal scenario loader.

Full-scenario mods still follow **last scenario wins** for the scenario itself. Their patches — and every other active mod's patches — still apply on top of that selected scenario. A patch-only mod never replaces the scenario; it only layers content. A campaign-only mod adds a selectable campaign and does not change the base scenario unless one of its patches does.

`--mod` with no `data/scenario.json` anywhere in the chain therefore loads the base scenario plus all patches. `--campaign` plus `--mod` loads the selected campaign plus all patches. `--scenario <path>` remains the direct-file, no-mods route: it does not load mods or patches.

## 3. The patch object and merge rules

All keyed sections merge by their stable key; existing entries are deep-merged field by field, new entries append at the end of the array, and existing entries keep their order. Arrays nested inside an entry replace; objects merge recursively. Scalar values replace.

| Patch section | Merge key | Behaviour |
|---|---|---|
| `powers` | `id` | Existing power fields merge; new powers append. The merged scenario must have 2–8 valid powers (v1.34.0); no deletion or reorder, and each power still needs a unique capital it owns with a matching `starting_provinces` count. |
| `provinces` | `id` | Existing province fields merge; `buildings` is a nested object and merges by building id; new provinces append (the final parser still requires twelve). |
| `building_types` | `id` | Existing definition fields merge; `costs`/`turns` arrays replace when supplied; new buildings append. |
| `companies` | `id` | Existing company fields merge. A `matchup` array replaces the row when supplied (it may be shorter; see section 5); an object row merges target by target against the existing row (a base positional row is first converted to a target-id object so unspecified base multipliers survive). New companies append. |
| `characters` | `name` | Existing character fields merge; new characters append. See the index caveat below. |
| `traits` | `name` | Existing definitions merge; new traits append. |
| `ancillaries` | `name` | Existing definitions merge; new ancillaries append. |
| `trait_rules` | `command` | Existing rule fields merge; new commands append. |
| `name_pools` | `male` / `female` | Names append if not already present; other `name_pools` fields replace. |
| `id`, `title`, `year`, `season`, `starting_treasury` | — | Replace with the patch value. |

Examples of the merge in the shipped test: a patch adds the fifth company `arquebusiers`, appends the trait `Firebrand`, appends the male name `Ascanio`, appends a fourth building `cathedral`, and merges `provinces` entry `lombardy` with `buildings: {"cathedral": 1}` — the existing Lombardy building map is kept and the new cathedral key is added. The merged scenario has five companies, four building types and Lombardy's Cathedral at level 1.

**Characters use array indices for family links, but merge by name.** The final scenario loader resolves `father_id`/`mother_id`/`spouse_id`/`children` as positions in the merged `characters` array. Adding characters appends at the end, so authors adding relatives must calculate and use their final indices; changing or removing characters that other records point to needs the index links updated. Removing an entry is not part of this merge: patches add or override entries, and there is no deletion syntax — use a full scenario if you need to remove or reorder records.

**Company matchup special case.** For an existing company, a patch `matchup` object merges by target id: if the base row is still a positional array, it is converted to a target-id object (base positions keep their values, missing positions 1.0) before the object is merged, so a patch can change one multiplier without restating the others. For example, `{"companies":[{"id":"pikes","matchup":{"cavalry":2.0}}]}` on the base keeps pikes' base swords 0.92 and other targets and sets cavalry to 2.0; the C++ test checks pikes `[1]=0.92`, `[3]=2.0` and `[4]=1.0` after the merge. Supplying a `matchup` **array** instead replaces the whole row (the final parser pads a shorter row with 1.0; an empty array is rejected). New companies take their object row as-is; the final parser fills targets not named to 1.0.

**No deletion.** There is no remove/delete patch operation. Replacing a top-level scalar or an array field (for example `costs`) replaces the value; keyed entries can only be merged or appended. Reordering a keyed array is not possible by patch; add new entries and live with append order, or ship a full scenario.

Merge happens on the JSON object **before** the normal scenario parser runs, so all final validation (IDs, ranges, references, family links, share sums, matchup targets, 2–8 powers/twelve provinces, and so on) applies to the merged result. A patch may append a power (for example at index 4) within the 2–8 cap; it cannot delete/reorder powers. The patch files themselves are not independently validated as complete scenarios.

## 4. Mod manifests and mod types

A mod manifest (`mod.json`) still needs the normal required fields (`schema_version`, `id`, `title`, `version`, `engine_version`, `license`) and the **`data` and `assets` arrays are still required**. `scripts` is optional. The data-directory rule changed in v1.33.0: a mod now needs **at least one** of:

- `data/scenario.json` — a full-scenario mod (the previous model, still supported);
- `data/patches/*.json` — a patch-only (or add-on) mod;
- `data/campaigns/*.json` — a campaign-only mod (or a mod that provides both campaigns and patches).

The engine error when none exists is `mod: needs data/scenario.json, data/patches/*.json or data/campaigns/*.json (none found in ...)`. From v1.33.0 `iwmod validate-mod` enforces the same minimums: `data` and `assets` arrays are required, and at least one of `data/scenario.json`, `data/patches/*.json` or `data/campaigns/*.json` must exist; the tools test `test_partial_mod_manifest_minimums` covers patch-only ok, campaign-only ok, no-content error and missing `data`/`assets` errors. `tools/mod.schema.json` now requires `data` and `assets` as well.

| Mod type | Ships | What `--mod` does without `--campaign` |
|---|---|---|
| Full-scenario | `data/scenario.json` (plus optional patches/campaigns/assets/scripts) | Last full scenario in load order supplies the world; all mods' patches still apply on top. |
| Patch-only | `data/patches/*.json` (no scenario) | Base scenario + all patches. |
| Campaign-only | `data/campaigns/*.json` (no scenario) | Base scenario + patches; the campaign file is registered for `--campaign`, but not selected automatically. |
| Mixed | Any combination | Last full scenario if present (otherwise base), plus all patches; campaign files are registered. |

A patch-only mod therefore needs no copy of the base scenario. It only ships the delta. A campaign-only mod is now possible: its campaign file is discovered by `discover_campaigns` when the mod is active, appears in the `--campaign` available list, and can be selected with `--campaign <id>` without any `data/scenario.json` in that mod.

`--scenario` still cannot be combined with `--mod` or `--campaign`; use it for a complete file with no mods. `--mod` may be combined with `--campaign` (the campaign supplies the scenario; mods supply patches/campaign files/assets/scripts).

## 5. Shorter matchup rows

The v1.33.0 company parser relaxes positional `matchup` arrays: an array row may have **between 1 and N entries** where N is the number of companies in the final catalogue. Missing target positions default to **1.0**; an empty array is rejected, and a row longer than N remains an error. Object rows remain sparse and keyed by target id (missing target 1.0; unknown target rejected).

This is what makes a patch practical: adding a fifth company no longer forces the base four 4-entry rows to be rewritten. After the patch appends the fifth company, the base rows are padded to five positions with 1.0. The tools test leaves the base rows at four and adds the fifth with an object row; the C++ patch test does the same, and the merged rows are five entries. The earlier v1.32.0 full-scenario test with an explicit five-entry array row still works.

The normal ranges still apply: array entries are numbers 0–10; an array must have at least one and at most N entries; object targets must exist in the same catalogue. See [UNITS.md](UNITS.md) for the full company/matchup rules.

## 6. Campaigns and `--campaign`

Campaign files are still complete scenarios (base, extra files, and campaign files from campaign-only mods). A patch is applied to **whichever scenario is selected**, including a campaign:

```sh
./build/italian-wars --campaign italy_1512 --mod /path/to/addon
./build/italian-wars --check-scenario --campaign italy_1512 --mod /path/to/addon
```

The order is: campaign selected -> all active mods' patches applied -> final parse. A campaign file is not a patch and does not inherit from the base by itself; it is a full scenario. There is **no per-campaign patch directory** and no way to make a patch apply only to one campaign: patches are selected by the active mods and apply to whichever scenario is active. A patch can change `id`/`title`/`year`/`treasury`/start values or content, but if it changes `id`, that becomes the active campaign identity (the campaign lookup itself happens against the campaign file's pre-patch id). A patch cannot add a new campaign to the registry — campaign files live under `data/campaigns/`.

The campaign-only mod manual check adds `/tmp/iw_campmod/data/campaigns/italy_patchcamp.json` (id `italy_patchcamp`, title `The Italian Wars, 1512`, year 1512, treasury 175) with no scenario. Running `--mod /tmp/iw_campmod --campaign italy_patchcamp` loads it, logs `campaign selected by --campaign; additive patches: 0`, and shows the campaign title and `ITALY, 1512` on the start screen. `--check-scenario` reports 4 companies, 3 building types and 0 patches. See [CAMPAIGNS.md](CAMPAIGNS.md) for the campaign-file rules.

## 7. Validation and `--check-scenario`

Because a patch is partial and the merge is the operation that creates a real scenario, the engine has a new CLI flag. **`--check-scenario` is truly headless:** scenario selection, patch merge and parsing happen before `InitWindow`, fonts, art and audio initialization; it opens no window, needs no DISPLAY/WAYLAND_DISPLAY, and needs no `--no-audio`. The manual headless check is:

```sh
env -u DISPLAY -u WAYLAND_DISPLAY ./build/italian-wars --check-scenario --mod /tmp/iw_addon --no-audio
# SCENARIO: italy_1508 (The Italian Wars), year 1508, 5 companies, 4 building types, 1 additive patch(es)
```

```sh
./build/italian-wars --check-scenario --mod /path/to/addon
./build/italian-wars --check-scenario --campaign italy_1512 --mod /path/to/addon
```

`--check-scenario` loads the active scenario exactly as the game would (including full-scenario selection, `--campaign`, and all active mods' patches), merges and parses it, prints:

```
SCENARIO: <id> (<title>), year <year>, <N> companies, <M> building types, <P> additive patch(es)
```

and exits 0. Errors (malformed JSON, unknown patch top-level key, invalid merged data, unknown campaign, and so on) are reported and exit non-zero. The patch count is the number of patch files applied. An unknown-key patch in the manual patch-only mod makes `--check-scenario --mod /tmp/iw_addon` print `SCENARIO: Patch ...: unknown top-level key 'bogus'` and exit 1. `--check-scripts` now loads/validates the scenario first; `--check-scenario --check-scripts` validates both and prints the `SCENARIO:` summary plus the `SCRIPT: ... compiled` lines, then exits 0.

**No silent fallback:** a scenario/patch load failure is explicit for a patch-only `--mod` launch, when patches are present, for an explicit `--scenario` file, and for `--check-scenario`: the engine prints `SCENARIO: <error>` and exits 1 instead of starting the built-in default scenario. A full-scenario mod's own load failure is likewise explicit (`MOD:` error, no fallback). The legacy fallback to the built-in base scenario remains only for a base-only launch with no patches, no explicit `--scenario` and no `--check-scenario` (for example if the base data asset is missing). For the manual `/tmp/iw_addon` it reports 5 companies, 4 building types and 1 patch; for the campaign-only `/tmp/iw_campmod` it reports 4 companies, 3 building types and 0 patches. With no `--mod` it checks the active base/campaign/`--scenario` file; `--check-scenario` takes no argument itself.

The existing tools remain narrower:

- **`iwmod validate-scenario <path>`** validates **one complete scenario file**. It does not read, merge or apply patches; passing a patch file to it is not the validation path for that patch.
- **`iwmod validate-mod <dir>`** validates the **manifest** (schema, version, engine range, path safety, the required `data`/`assets` arrays and at least one of `data/scenario.json`, `data/patches/*.json`, `data/campaigns/*.json`) and checks that JSON under `data/` parses. It does not run the patch merge or the full scenario parser.
- **`--check-scenario`** is the authoritative "will this mod + its patches load?" check. Use it after editing a patch, a patch-only mod or a campaign-only mod.

The C++ tests cover the merge (see section 10); there is no separate tools test for patch merging. `tools/tests/test_iwmod.py` has **16** tests in v1.34.0 (`test_power_count_range` covers 2–8; the earlier 14 include the patch/manifest/company checks): the new `test_partial_mod_manifest_minimums` covers patch-only/campaign-only mods, no content and missing `data`/`assets`; `test_dynamic_company_validator` uses shorter base rows; `test_example_mod_validates` also checks the shipped add-on example.

## 8. Logs, UI and the screenshot

The mod log in the client reports where the scenario came from and how many additive patches were applied:

```
MOD: loaded 1 mod(s) [iw_addon]; scenario from 'base'; additive patches: 1; asset overlays: 0
MOD: loaded 1 mod(s) [iw_campmod]; campaign selected by --campaign; additive patches: 0; asset overlays: 0
```

For a full-scenario mod, `scenario from '<mod>'` names the last-loaded full scenario; with only patch/campaign-only mods it says `'base'`. With `--campaign`, the log says `campaign selected by --campaign` instead of naming a scenario source. Full-scenario selection and patches are independent: a full-scenario mod can also ship patches and all patches still apply.

There is **no new in-game UI** for patches; the existing screens show the merged data (the v1.38.0 settlement panel is the current UI; the screenshot below is pre-v1.38 and historical). The screenshot uses the manual patch-only `/tmp/iw_addon` on the base campaign: the Companies line includes `Arquebusiers 1`, Buildings includes `Cathedral 1`, the top bar shows `+47` income, and the recruit row shows the `COMPANY PAGE 1/2 [ ]` hint in its reserved row above the buttons. The patch's Firebrand trait and Ascanio name are validated by the C++ test and the load check but are not visibly exercised by this screenshot. No other new visual capture.

![Army roster and campaign panel of the patch-only add-on](screenshots/addon-patch.png)

## 9. Saves and compatibility

The save format stays **`ITALIAN_WARS_SAVE 8`** and the campaign line is unchanged. Patches are static scenario content: the save stores the resulting dynamic state, not the patch files or a record of which patches were applied.

- Load a save made under a patched world **with the same active content** (base/campaign plus the same mods/patches). Definitions are rebuilt from the selected scenario and its patches.
- A patch that adds a fifth company makes the army roster use the 11th `id=count,...` field (because the catalogue is no longer the exact legacy four ids). Loading that save without the patch leaves an unknown company id and is rejected explicitly; the normal `id=count` and malformed-field rules still apply. See [UNITS.md](UNITS.md#8-saves-and-compatibility).
- Changing a patch's costs/shares/stats does not invalidate an existing roster; changing/removing company ids can. A patch that changes a campaign `id` changes the save's `campaign <id>` identity. A patch's trait/ancillary/building names follow the existing v1.29/v1.30 save rules (unknown trait names add nothing; building levels are saved by index plus the extra-level field).
- There is no "missing patch" diagnostic beyond the existing unknown-company/campaign-mismatch errors; keep the mod chain that produced a save available when loading it.

## 10. Worked example: a patch-only add-on

The shipped example is [`tools/iw_examples/addon-example`](../tools/iw_examples/addon-example): a folder with `mod.json` (`data: ["data"]`, `assets: []`, `scripts: []`) and one patch, no scenario. Its patch adds Arquebusiers, Firebrand, Cathedral, the male name **Ascanio** and Lombardy Cathedral 1. The manual `/tmp/iw_addon` check uses the same shape with **Lorenzo** (already in the base pool, so a no-op there); the C++ test also adds the Pikes matchup override. Run/validate it with:

```sh
python3 tools/iwmod.py validate-mod tools/iw_examples/addon-example
./build/italian-wars --check-scenario --mod tools/iw_examples/addon-example
./build/italian-wars --mod tools/iw_examples/addon-example
```

The manual add-on is a folder with `mod.json` and one patch, no scenario. Its manifest needs `data` and `assets` arrays (the sample uses `"data": ["data"]`, `"assets": []`) and no `data/scenario.json`. The patch is:

```json
{
  "companies": [{
    "id": "arquebusiers",
    "name": "Arquebusiers",
    "short_name": "ARQUEBUS",
    "unit_name": "Arquebusier Company",
    "battle_type": "crossbows",
    "recruit_cost": 10,
    "default_share": 0.15,
    "speed": 2.4,
    "melee_dps": 0.6,
    "ranged_dps": 2.4,
    "range": 19,
    "reload": 3.0,
    "morale": 72,
    "charge": 0.9,
    "matchup": {"pikes": 0.5, "swords": 0.5, "crossbows": 1.0, "cavalry": 0.5}
  }],
  "traits": [{"name": "Firebrand", "description": "A patch-added trait.", "command": 1, "morale": 2}],
  "building_types": [{
    "id": "cathedral",
    "name": "Cathedral",
    "description": "Patch-added.",
    "costs": [60, 120, 160, 200],
    "turns": [2, 2, 3, 3],
    "income_per_level": 2,
    "defence_per_level": 1,
    "recruitment_discount_per_level": 0,
    "fortification_per_level": 0,
    "recruitment_unlock_level": 0
  }],
  "name_pools": {"male": ["Ascanio"]},
  "provinces": [{"id": "lombardy", "buildings": {"cathedral": 1}}]
}
```

The shipped example uses `"male": ["Ascanio"]`; the rest is the same. Applied to the base scenario, it yields five companies (the base four 4-entry rows are padded to five with 1.0 and the fifth has an object row), four building types with Cathedral starting at level 1 in Lombardy, the Firebrand trait, and the male name Ascanio appended. The starting army gains one Arquebusier through the base share distribution, which is what the Companies line shows. No base scenario copy is edited.

The C++ test uses this shape (with the Pikes matchup override), checks the merged five companies/four buildings, the padded base row, pikes `[1]=0.92`, `[3]=2.0`, `[4]=1.0`, the appended trait/name, `make_world` with 5 companies and Lombardy Cathedral level 1, and rejects a patch containing the unknown top-level key `bogus` (`unknown top-level key 'bogus'`). The manual check confirms that variant prints `SCENARIO: Patch ...: unknown top-level key 'bogus'` and exits 1 under `--check-scenario --mod`; it does not start a fallback campaign. The manual browser check is the screenshot above. The shipped example is the patch-only folder above; the manual `/tmp` folders and screenshots are not part of the repository.

## 11. Limits and next

- Patches cover only the allowed scenario content sections above. They cannot change assets, scripts, save format, game rules or code.
- **Add/override only:** keyed merge cannot delete entries or reorder existing ones. Existing characters' family links are array indices; adding/removing/reordering characters needs care, and removal/reordering means a full scenario.
- A patch applies to whichever scenario/campaign is active; there is **no per-campaign patch file** and no patch that targets only one campaign. Campaign files remain full scenarios and do not inherit from the base except through patches.
- Full-scenario mods still use last-scenario-wins; patches layer on top. `--scenario` remains a no-mods direct-file route.
- `--check-scenario` is the headless merge validator (no window/DISPLAY); `--check-scripts` loads the scenario first and `--check-scenario --check-scripts` validates both; `iwmod validate-scenario` remains one complete file and `validate-mod` checks the manifest minimums/JSON syntax. There is no GUI patch editor or merge preview, and no tools unit test for the merge itself.
- Powers are data from v1.34.0 within 2–8 (the base 1508/1512 campaigns have four; 1521 has five); provinces remain twelve and the Italy map is fixed; the base game has four company types. Company/matchup limits, 16-type/14-strength caps, four engine archetypes/art and patch array/object rules still apply. The C++ tests are **3/3**, tools **17/17**, GUI self-test; base/1512/sample validate. There is no save-version bump.
- **Next:** variable provinces/map geometry (the v1.37.0 multi-army field battles and v1.36.0 explored-memory fog are in; AI fogging remains). See [ROADMAP.md](ROADMAP.md), [FOG_OF_WAR.md](FOG_OF_WAR.md), [CONTENT_MODDING.md](CONTENT_MODDING.md), [UNITS.md](UNITS.md) and [CAMPAIGNS.md](CAMPAIGNS.md).

## 12. Index

| Topic | Section |
|---|---|
| What a patch is and what it can change | [1](#1-what-a-patch-is) |
| Patch discovery, order and scenario selection | [2](#2-discovery-and-apply-order) |
| Allowed keys, merge rules and character-index caveat | [3](#3-the-patch-object-and-merge-rules) |
| Manifest requirements, patch-only and campaign-only mods | [4](#4-mod-manifests-and-mod-types) |
| Shorter positional matchup rows | [5](#5-shorter-matchup-rows) |
| Campaigns, `--campaign` and patches | [6](#6-campaigns-and---campaign) |
| `--check-scenario` versus tools validation | [7](#7-validation-and---check-scenario) |
| Logs, UI and the `addon-patch.png` screenshot | [8](#8-logs-ui-and-the-screenshot) |
| Saves under patched content | [9](#9-saves-and-compatibility) |
| Patch-only add-on JSON example | [10](#10-worked-example-a-patch-only-add-on) |
| Limits and next | [11](#11-limits-and-next) |

See also [CONTENT_MODDING.md](CONTENT_MODDING.md), [UNITS.md](UNITS.md), [CAMPAIGNS.md](CAMPAIGNS.md), [ROADMAP.md](ROADMAP.md) and the plan documents in [plans/README.md](plans/README.md).
