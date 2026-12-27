# Units and company types

**v1.40.0 current state:** the company catalogue has **no upper cap** (minimum 1; the v1.32.0 cap was 16), still over the four fixed engine battle archetypes; positional matchup rows may have up to the company count. `CompanyDef.description` is optional (max 1200 chars) and appears in the unit-detail scroll; the base crossbow portrait is now the anonymous *French Mounted Crossbowman*. Settlement cards show one soldier with no stats/name/count/tooltip; clicking opens the unit-detail scroll (see [SETTLEMENT_UI.md](SETTLEMENT_UI.md), [UNIT_ART.md](UNIT_ART.md)). Base map provenance/definitions in [MAP_DATA.md](MAP_DATA.md); tests are C++ 3/3 and tools 17/17.

v1.32.0 was the **fourth content-moddability slice**: the `companies` catalogue is general data rather than four fixed entries. At v1.32.0 a scenario could define **1–16 unit types** (v1.40.0 removes the 16-type cap; any number is accepted) over the four existing engine battle types (pikes, swords, crossbows and cavalry), each with its own name, labels, recruit cost, roster share, stats and matchup row. v1.33.0 adds shorter positional matchup rows and additive patch-only content; see [ADDONS.md](ADDONS.md). v1.34.0 makes the power count data (2–8, with the five-power 1521 campaign); the unit catalogue rules are unchanged and the 1521 campaign uses the base four company types. See [POWERS.md](POWERS.md). The base campaign, the 1512 campaign and the sample mod still ship exactly the original four types (with explicit `battle_type`); the screenshots here use a manual **five-unit test scenario** that is not shipped.

![The five-unit recruit page (pre-v1.38 UI, historical): the Companies line lists Pikes 2, Swords 2, Crossbows 2, Cavalry 2 and Arquebusiers 1; page hint COMPANY PAGE 1/2](screenshots/units-five.png)

## Table of contents

1. [What is data-driven in v1.32.0](#1-what-is-data-driven-in-v1320)
2. [The company record](#2-the-company-record)
3. [Battle types and the four engine archetypes](#3-battle-types-and-the-four-engine-archetypes)
4. [The matchup matrix](#4-the-matchup-matrix)
5. [Rosters, recruitment and Muster](#5-rosters-recruitment-and-muster)
6. [Fought battles](#6-fought-battles)
7. [Interface and screenshots](#7-interface-and-screenshots)
8. [Saves and compatibility](#8-saves-and-compatibility)
9. [Worked example: a fifth unit](#9-worked-example-a-fifth-unit)
10. [Validation, tests and verification](#10-validation-tests-and-verification)
11. [Limits and next](#11-limits-and-next)
12. [Index](#12-index)

## 1. What is data-driven in v1.32.0

The scenario's **`companies`** array is the unit catalogue. It is optional: when absent, the built-in base four are used. When present it must contain **1–16** entries, in order, each a complete company definition. The four legacy ids (`pikes`, `swords`, `crossbows`, `cavalry`) are optional; any other ids are allowed.

What is data:

- the four display strings: **`name`** (roster, province panel, pickers), **`short_name`** (recruit buttons and compact labels), **`unit_name`** (the battlefield unit heading and selected-company panel), and **`id`** (the save key and matchup key);
- **`recruit_cost`**, **`default_share`** and the battle stats **`speed`**, **`melee_dps`**, **`ranged_dps`**, **`range`**, **`reload`**, **`morale`**, **`charge`**;
- the optional **`description`** (max 1200 chars; shown in the unit-detail scroll; generic fallback if empty);
- the per-company **`matchup`** row, as a positional array (up to N entries; missing targets 1.0 from v1.33.0) or an object keyed by target id;
- the engine archetype **`battle_type`**, which chooses behaviour, presentation, model and card from the four fixed engine types. Any number of data units may share one `battle_type`.

What is still engine-side: the four battle archetypes themselves and their mechanics, the four procedural 3D models, the four **public-domain archetype portraits**, and the engine code that reads stats/matchups. There is no per-unit-id portrait field yet. A new data unit is a new **name, economy, roster share, stat line and matchup row over one of those four behaviours**, not a new battle mechanic.

The base `assets/data/italy_1508.json`, `assets/data/campaigns/italy_1512.json` and `tools/iw_examples/sample-mod/data/scenario.json` each carry four companies and explicit `battle_type` fields. They remain interchangeable with old saves.

## 2. The company record

Every entry is an object. All fields below are required except `battle_type`, which is conditional as described in section 3.

| Field | Type and limit | Meaning |
|---|---|---|
| `id` | string, 1–64 chars | Unique catalogue key and save key. ASCII letters/digits mixed with `_`, `-` or `.`; no `=`, comma, pipe, space or control characters. |
| `name` | string, 1–64 chars | Display name used in the province Companies line, roster cards and pickers. No pipes or control characters; commas allowed. |
| `short_name` | string, 1–24 chars | Compact label used on the recruit button (`SHORT_NAME cost`). No pipes or control characters. |
| `unit_name` | string, 1–64 chars | Battlefield unit name shown in the selected-company panel, battle labels and unit-detail subtitle. No pipes or control characters. |
| `description` | optional string, max 1200 chars | v1.40.0 unit-detail paragraph; no pipes/control characters. Empty/absent uses the generic scroll fallback. |
| `battle_type` | `pikes` / `swords` / `crossbows` / `cavalry` | Engine archetype. Required for non-legacy ids; inferred from a legacy id when absent (section 3). |
| `recruit_cost` | integer 0–1000 | Gold cost before Barracks discounts. |
| `default_share` | number 0–1 | Starting/Muster share used by `default_composition`. Shares must sum to more than 0. |
| `speed` | number 0–20 | Movement speed. |
| `melee_dps` | number 0–20 | Melee damage per second. |
| `ranged_dps` | number 0–20 | Missile damage per second. |
| `range` | number 0–100 | Missile range. |
| `reload` | number 0–20 | Seconds between missile volleys. |
| `morale` | number 0–100 | Starting morale before command, traits, site and river bonuses. |
| `charge` | number 0–5 | Cavalry-charge multiplier. |
| `matchup` | array of 1 to N numbers 0–10, or object of target id → number 0–10 | Damage multiplier against each target company. An array is positional in catalogue order; shorter arrays pad missing positions with 1.0; an empty array or one longer than N is rejected. An object may omit targets (missing = 1.0). |

Names are display text and may contain spaces and commas; `id` is the safe key. There is no description field for a company, no icon/model path and no per-unit battle script. The schema records the field shape and numeric ranges; the C++ parser and validator enforce the cross-field rules (count, uniqueness, 1–N arrays with missing targets 1.0, target ids, conditional `battle_type`, positive share sum).

## 3. Battle types and the four engine archetypes

`battle_type` selects the engine's behaviour and presentation; it does **not** select the unit's stats or matchup, which always come from the company record. The four values map to the engine types as follows:

| `battle_type` | Engine type | Behaviour and presentation |
|---|---|---|
| `pikes` | Pikes | Pike block; melee formation; the base pike matchup row. |
| `swords` | Swords | Sword company; melee formation; the base sword matchup row. |
| `crossbows` | Crossbows | Crossbow company; missile fire with `range`/`reload`/`ranged_dps`; the base crossbow matchup row. |
| `cavalry` | Cavalry | Horse company; speed/charge behaviour; the base cavalry matchup row. |

The **model, animation and unit card** also come from this engine type. A fifth data unit therefore reuses one of the four existing procedural 3D models and one of the four existing card artworks (`unit_pikes.png`, `unit_swords.png`, `unit_crossbows.png`, `unit_cavalry.png`); no new art is generated for it.

Rules for the field:

- If `battle_type` is present, it must be one of the four values. It is used even when the id is a legacy id.
- If `battle_type` is absent and the id is exactly `pikes`, `swords`, `crossbows` or `cavalry`, the archetype is inferred from the id. This keeps old four-unit scenarios valid.
- If `battle_type` is absent and the id is anything else, validation fails (`battle_type is required for a non-legacy company (pikes, swords, crossbows or cavalry)`).
- **Any number of data units may share one `battle_type`.** The five-unit test's Arquebusiers uses `crossbows`, so it behaves and looks like a crossbow unit but has its own name, cost, share, stats and matchup row.
- New mechanics are not created by a new `battle_type` value: `elephants`, for example, is rejected. A true gunpowder model or a new archetype needs engine work.

## 4. The matchup matrix

Each company has one row. The row may be written in either form:

- **Array:** positional numbers in catalogue order, **up to N** numbers (v1.33.0). An N-company catalogue accepts rows with fewer than N entries; the missing target positions default to **1.0**, and a row longer than N is rejected. The base/1512/sample rows are four numbers; after a fifth company is added they remain four entries and are padded to five with 1.0.
- **Object:** keys are target company ids and values are multipliers; an omitted target means **1.0**. An object key that does not name a company in the same catalogue is rejected.

Values must be numbers from 0 to 10. The matrix is the attacker's multiplier against the target: the battle damage code multiplies the attacker's damage by `matchup[attacker_company][target_company]`. The base game's rows reproduce the original pikes/swords/crossbows/cavalry relationships; a custom row changes them only where specified.

The tools test now leaves the base four rows at four entries and adds the fifth company with an object row; the C++ additive-patch test does the same (and checks base row padding to 1.0); the earlier v1.32 five-unit C++ test uses an explicit five-entry array row. Shorter arrays, full-length arrays and object rows are all valid and can be mixed.

## 5. Rosters, recruitment and Muster

`World.company_defs` is the loaded catalogue; every `Army.companies` is a vector with **one count per catalogue entry** in catalogue order. `default_composition(strength, company_defs)` produces the starting/Muster roster:

- it clamps strength to the army cap of **14**;
- when strength is at least the number of unit types **N**, every type gets at least one company; any remainder is distributed by each type's `default_share` using largest remainders (content order breaks ties);
- when strength is below N, the shares distribute the available companies without the one-each guarantee;
- when all shares are zero the data is invalid; valid catalogues sum to more than zero.

One company is **ten men**; the roster counts sum to the army's strength. The base starting strengths, shares and costs are unchanged, so the base game starts with Pikes 3 / Swords 2 / Crossbows 2 / Cavalry 2 for France and Spain and 2 of each for Venice and the Papal States, at 8/9/9/12 gold per company.

Recruitment uses the catalogue throughout: **one RECRUIT button per company type**, with the data cost (Barracks discounts still apply; the v1.38.0/v1.40.0 settlement UI shows the cost on a coin RECRUIT button below the card). The UI and rules share **`recruitment_enabled_at(world, province, faction)`**: the capital always allows recruitment; elsewhere **any owned building whose level reaches its `recruitment_unlock_level`** enables it — not only the legacy Barracks slot. In the base catalogue that is Barracks level 1. Recruiting adds one company and one strength, up to the cap of 14. From v1.38.0/v1.40.0 the recruit row is the settlement panel's **RECRUIT** tab: four **single-soldier** unit cards per page (one realistic public-domain portrait per `battle_type`; no stats, text name, count badge or hover tooltip), `RECRUIT [cost]` per type, and a `PAGE n / m   [ ]` indicator when there is more than one page. **Clicking a card** (not the button) opens the unit-detail scroll (section 7), which is where the portrait is shown large alongside the description and stats. The Army Roster and battle selected-company panel keep their own stat readouts. The old province-panel recruit row/`COMPANY PAGE` hint (pre-v1.38) is historical.

**MUSTER 35** still reinforces a non-full army at the capital by +4 strength, or raises a new strength-4 army on a free capital tile; both use `default_composition` with the data catalogue. In the v1.38.0 settlement UI it appears in the RECRUIT tab at the capital when allowed, and in the no-army RECRUIT state where allowed; it is not shown in RETRAIN. AI armies also use Muster, not individual recruitment. The old province-panel Companies line (pre-v1.38) is historical; the settlement cards no longer show counts — the unit-detail scroll reports the company count and soldiers, and the Army Roster reports counts/stats.

**Retrain (v1.38.0):** the RETRAIN tab shows the same army header and four-per-page unit cards but no recruit buttons. **RETRAIN 25** calls `retrain_army(world, province, faction, army_index)` (`kRetrainCost = 25`), which requires an owned province, recruitment enabled there and a living army of that faction in the province, and replaces the roster with `default_composition(army.strength, world.company_defs)` — **same total strength, no new companies**. It reports "already drilled" without charging when the roster already matches, and "Not enough gold" below 25; otherwise it spends 25 gold. In the UI an already-standard army shows a disabled **STANDARD ROSTER** button (the headless command still returns already drilled); otherwise the button reads RETRAIN 25 and is enabled only when owned, recruitment enabled and treasury >= 25; disabled clicks are consumed without an API call or toast. Boundary tests cover invalid faction/province/army, wrong owner, recruitment disabled off the capital and campaign over. It is rebalancing only, not healing, company-type upgrades, experience or per-unit HP. No new state is saved (v8 unchanged), and the 3D battle/auto-resolve formulas are unchanged. New C++ test: France's 9-strength army forced to `{9,0,0,0}`, 100 gold → retrain → 75 gold, `default_composition(9)`, strength 9; second call already drilled; 5 gold → not enough gold. Guide: [SETTLEMENT_UI.md](SETTLEMENT_UI.md).

## 6. Fought battles

`BattleSetup` now carries a `company_defs` vector and attacker/defender rosters with one count per catalogue entry. The campaign copies the scenario's catalogue into the setup. A battle deploys **one BattleUnit per company type whose count is above zero**, so a five-unit roster can field up to five blocks a side (three in the five-unit test: two attacker blocks, one defender block). `BattleUnit` keeps both the data `company` index and the engine `type`; the company supplies name, stats and matchup, while `battle_type` supplies behaviour, model and card.

- The selected-company panel shows the data unit's **`unit_name`** as the heading, its **`name`** and men in the line below, and the card for its `battle_type`. The screen label remains `YOUR COMPANY` / `ENEMY COMPANY`; the engine archetype is not shown as the unit's name.
- The base four deploy at the unchanged positions; other counts are spread evenly across the line. The base movement/melee/missile/morale/rout/charge code is unchanged for the four base archetypes.
- The base matchup relationships (pikes strong against cavalry, cavalry strong against crossbows, swords strong against crossbows) describe the **base** rows; a data row can override them. A base crossbow unit fires every 2.8 seconds at range 17; a data crossbow-archetype unit can set its own `range`, `reload` and `ranged_dps`.
- River, garrison and Walls defenders still add their extra companies through `default_composition` and the data catalogue. The river still adds one extra defender company (10 men) via the applicable site rules.
- The 5-unit test checks: a `{1,0,0,0,1}` vs `{1,0,0,0,0}` setup yields three units (Pikes, the Arquebusiers block using the crossbow archetype at company index 4, and the enemy Pikes), with the unit name `Arquebusier Company`, and the custom matchup is read.
- **Auto-resolve** keeps the existing campaign strength/defence/command formula; it does not simulate the data stats or matchup rows. Fought battles and auto-resolve both rescale the vector roster after losses.

The battle AI, orders and Q/all-attack logic are unchanged; they operate over the vector of BattleUnits. The legacy `battle_unit_type_name` helper now resolves to the **first company whose `battle_type` matches the requested archetype** (so it no longer assumes the slot at that archetype's fixed index in custom/reordered catalogues); the selected panel and labels use the data names.

Base balance and behaviour are unchanged: the base tests pass with the same company names, shares, stats, costs and battle results.

## 7. Interface and screenshots

- **RECRUIT/RETRAIN tabs (v1.38.0; cards v1.40.0):** four single-soldier unit cards per page, `[` / `]` page keys, a `PAGE n / m   [ ]` indicator when N > 4, one realistic public-domain portrait per `battle_type` and **no stats/text name/count badge/hover tooltip**; `RECRUIT [cost]` in RECRUIT; `RETRAIN 25` (or disabled `STANDARD ROSTER` when already standard) plus `SELECT ARMY` when needed in RETRAIN; no RECRUIT buttons in RETRAIN. **Clicking the card** opens the unit-detail scroll (large portrait, `<name> Company`, `unit_name - army name`, Company details rows and Description; CLOSE/Esc/Enter/Space; mouse close consumed). The old province-panel recruit row/`COMPANY PAGE x/y` hint is historical (pre-v1.38).
- **Army Roster:** opened with R or the roster rail icon; cards paginate four per page with `[` / `]`; `Page x / y [ ]` shows when there is more than one page. The roster footer always includes the `[ ] page` key hint; with one page it is a no-op. Each card uses the company `name`, count, men, melee/range, morale and charge, and the `battle_type` artwork. Roster card names, recruit button labels and the battle selected line are fitted to the available width.
- **Old province panel (pre-v1.38):** `Companies: Name n, Name n, ...` listed all N and clipped with `...` when too wide; the v1.38.0 settlement panel replaces it with RECRUIT/RETRAIN cards.
- **Battle selected panel:** data `unit_name`, data company `name` with men, and `battle_type` card (section 6).
- **Art (v1.40.0):** the base single-soldier portraits are public-domain historical art (Vecellio/anonymous crossbowman) in `assets/ui/units/`; base building cards are public-domain art too. Extra data units reuse the portrait for their `battle_type`; the older cartoon unit cards remain fallbacks and further catalogue buildings use fallback cards. No per-unit-id art and no new 3D models. See [UNIT_ART.md](UNIT_ART.md).

The screenshots below are **historical v1.32.0 captures** of the manual five-unit test scenario (the fifth unit, Arquebusiers, uses `crossbows`; no five-unit campaign is shipped). The first shows the old recruit page 1 with the old Companies line and `COMPANY PAGE 1/2 [ ]` hint; the second shows roster page 2/2. The current RECRUIT/RETRAIN cards are single-soldier cards; see [SETTLEMENT_UI.md](SETTLEMENT_UI.md) and [UNIT_ART.md](UNIT_ART.md). The pages were captured at 1600×900; recruitment page 2 was checked manually but is not separately captured, and the fifth unit's battle selected-panel name was checked headlessly, not visually. The `units-five.png` capture was refreshed for the reserved hint row above the recruit buttons; the roster capture is unchanged by that move.

![Army Roster page 2/2 showing Arquebusiers with the crossbow card, 1 company, 10 men, melee 0.6, range 19, morale 72, charge 0.9](screenshots/units-roster-five.png)

## 8. Saves and compatibility

The save format stays **`ITALIAN_WARS_SAVE 8`**; the `campaign <id>` line is unchanged. Company definitions are **static scenario content** and are not stored: a save stores roster counts, and loading needs the same catalogue ids.

- **Legacy four-id catalogue (`pikes, swords, crossbows, cavalry` in that exact order — the base, 1512 and sample):** the army line is unchanged, with the existing four-count `companies` field. No 11th field is written, and those saves remain byte-identical old four-count lines.
- **Any other catalogue (N != 4, a custom four-company rename or reorder, fewer than four, or more than four):** the writer appends an optional **11th pipe field** `id=count,id=count,...` with one entry per catalogue type, in catalogue order. The loader prefers that field, matches ids against the loaded catalogue, ignores the legacy counts, and rejects an unknown id with an explicit error. So a renamed four-company catalogue (`pikes` → `infantry`) writes `infantry=...`, loads under the renamed catalogue and is rejected under the base ids (`Save roster references unknown company 'infantry'.`). Reordering the four legacy ids also switches to the id map.
- **Present-but-malformed roster field:** a non-empty 11th field is validated strictly; a bad pair, an empty value, non-digits or trailing junk, a duplicate id, a trailing comma or an out-of-range count (outside 0–14) rejects the load with `Save file has a malformed army roster field.` instead of falling back to the legacy counts. The legacy four-count field is still used only when no roster field is present.
- **Older four-count saves under a larger N:** the four legacy counts fill the first four catalogue entries and the new types start at **0**.
- **Older four-count saves under N < 4:** the four counts cannot be represented directly; the loader now preserves the saved strength by rebalancing it with `default_composition(strength, company_defs)` into the available types instead of silently shrinking the army.
- **Old saves under a different catalogue:** if the id list does not match (for example, loading a save that contains `arquebusiers` under a four-unit scenario), the loader rejects the unknown id. The campaign id line is checked separately and can also reject a save made under another campaign.
- **Changing shares/stats/costs** does not invalidate an existing save: the roster counts stay, and future recruitment/Muster uses the new data. Changing **ids** or removing types can make existing roster saves unknown; keep ids stable.
- **Inspection:** `iwmod inspect-save` prints `roster=id=count,...` for an army whose 11th field is present.

The save tests maintain: base/1512/sample legacy four-id save lines byte-identical with no roster field; 1512 round-trip; five-unit roster count retained with `id=count`; a malformed roster field rejected (the five-unit test); a custom four-company renamed catalogue writing `infantry=...`, round-tripping under the renamed catalogue and being rejected under the base ids; older four-count saves under a larger catalogue putting counts in the first four slots with extras 0; and a legacy four-count save under a two-company catalogue preserving strength by rebalancing. Friendly full-scenario save compatibility remains best-effort under the project's WIP policy.

## 9. Worked example: a fifth unit

Starting from the base scenario (which has four companies and four-entry array rows), add:

```json
{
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
  "matchup": {
    "pikes": 0.5,
    "swords": 0.5,
    "crossbows": 1.0,
    "cavalry": 0.5
  }
}
```

This is the catalogue entry used by the tests and the manual five-unit scenario. Its object row omits `arquebusiers` itself, so its multiplier against another Arquebusier block is **1.0**. With v1.33.0 shorter rows, the existing base rows need no edit: a four-entry base row is padded to five with 1.0 when the fifth company is appended. You can also append a fifth number to every base `matchup` array or convert base rows to objects keyed by target id; all forms are valid and can be mixed.

With `default_share` 0.15 and the base shares, `default_composition(10, ...)` yields 5 entries totalling 10, with Arquebusiers 2; recruiting one Arquebusier at the capital costs 10 gold. The worked example is a **data-only** change: no C++ edit, no new art and no battle-rule edit. Validate a complete scenario with `python3 tools/iwmod.py validate-scenario <file>`; a fifth company added through a patch-only mod is checked with `--check-scenario --mod <dir>` instead (see [ADDONS.md](ADDONS.md)). The tools test constructs this entry with an object row and leaves the base rows at four entries; the C++ additive-patch test does the same and checks the padded row; the earlier v1.32 C++ five-unit test constructs an explicit five-entry array row.

## 10. Validation, tests and verification

The C++ parser, validator and schema enforce: 1–16 entries; required non-empty `id`/`name`/`short_name`/`unit_name` (the schema now requires `id`); a unique `id` of 1–64 ASCII letters/digits/`_`/`-`/`.` (no `=`, comma, pipe, space or control); name/unit-name max 64 and short-name max 24, none containing pipes/control; a valid `battle_type` (or legacy inference from the four legacy ids); `recruit_cost` integer 0–1000; `default_share` 0–1 with a positive total; the seven stat ranges; the optional `description` (string, max 1200, no pipes/control); and a required `matchup` that is either an array of 1 to N numbers 0–10 (shorter rows pad with 1.0; empty or longer than N rejected) or an object of target id → number 0–10 with every target known. The parser and validator are the authority for the cross-field rules (array length 1–N, conditional `battle_type`, target ids and the share sum); the schema carries the id pattern/length, required `id`, name patterns and the matchup forms.

Verification for v1.40.0: **C++ 3/3**, **tools 17/17**, GUI self-test. The C++ test checks the Pikes description and that every built-in company description is non-empty; the schema/validator cover the optional description. Unit cards are single-soldier portraits and clicking opens the unit-detail scroll; no new headless UI/art tests. Manual Xvfb: RECRUIT cards, click Pikes, RETRAIN, new building art, F1. The five-unit screenshots below are historical.
Verification for v1.32.0: **C++ 3/3**, **tools 13/13**, GUI self-test; base, 1512 and the sample validate. At v1.34.0 the totals are C++ 3/3 and tools 17/17, with the 1521 five-power campaign/test added; the unit catalogue, roster and matchup rules are unchanged by the power count. The C++ patch test's Pikes object-matchup merge is described in [ADDONS.md](ADDONS.md); the tools suite includes `test_power_count_range`. The tools test `test_dynamic_company_validator` builds a valid fifth Arquebusiers entry (leaving the base rows at four entries and adding an object row) and rejects `battle_type: elephants`, an unknown matchup target and a duplicate id; it also covers the strict id/name validation (`foot=1` id, a 65-character id, an `A|B` name, and a missing `id`). The C++ four-entry-base additive-patch test checks the merged five companies/four buildings, the padded base row, Firebrand, Ascanio, Lombardy Cathedral 1 and rejection of an unknown top-level key (see [ADDONS.md](ADDONS.md)); the C++ five-unit test checks: five loaded definitions; `company_name`/`company_battle_type` for the fifth; `default_composition(10)` has five entries, sums to 10 and gives Arquebusiers 2; recruiting one at the capital costs 10 from 500; save/load retains five definitions and the fifth count; a `{1,0,0,0,1}` vs `{1,0,0,0,0}` battle makes Pikes, the crossbow-archetype Arquebusier block at company 4 and enemy Pikes with the custom matchup; a malformed 11th roster field is rejected; and a legacy four-count save under a two-company catalogue rebalances to preserve strength. The separate C++ scenario tests cover a custom four-company rename (`pikes` → `infantry`): its save writes `infantry=...`, round-trips under the renamed catalogue and is rejected under the base ids. The recruitment helper test checks the capital is enabled, a non-capital province is disabled until a Barracks level 1 is set, and the UI/rules use that same helper. The base compatibility test keeps the base names/shares/stats and battle behaviour; the existing roster test compares vectors. The object matchup row is covered by the tools test and the manual/visual scenario; the C++ five-unit battle uses an array row. Manual 1600×900 checks of the five-unit test scenario covered recruit page 1 and page 2, roster page 2/2, and no crash; the refreshed `units-five.png` and `units-roster-five.png` are the visual record.

## 11. Limits and next

- **Four engine archetypes only:** pikes, swords, crossbows and cavalry. New data units reuse those behaviours, the four procedural 3D models and the four public-domain archetype portraits. No new mechanics (for example true gunpowder rules), no per-unit models/animations, no per-unit-id art and no new 3D art; old cartoon unit cards remain fallbacks. Card art is presentation only.
- **Sixteen unit types maximum** (sanity cap); an army's strength cap is **14**, so a single army cannot field all sixteen types at once. The base game and all three shipped campaigns (1508, 1512, 1521) use four.
- **Recruit and roster pages** show four entries per page. The v1.40.0 settlement RECRUIT/RETRAIN tabs show four single-soldier cards per page (no stats/name/count/tooltip; clicking opens the unit-detail scroll), and the old province Companies line is historical. The unit description is shown only in the detail scroll (generic fallback if empty); the Army Roster/battle panel keep their own stat readouts. Retrain rebalances only; it is not healing/upgrades/experience, and no per-unit HP exists. The roster is read-only.
- **Matchups** are positional arrays of 1 to N entries (shorter rows pad missing targets with 1.0 from v1.33.0; an empty array or one longer than N is rejected) or sparse target-id objects. When a patch supplies an object `matchup` for an existing company, it merges target by target over the base row (a base positional row is converted to a target-id object first); an array patch replaces the row. Unknown targets are rejected; missing object targets are 1.0. There are no conditional, per-terrain or per-faction matchup rules.
- **Auto-resolve** uses the campaign strength/defence/command formula, not unit stats. AI armies use Muster with the data shares; they do not individually recruit.
- **Saves** stay v8. The base/1512/sample four-id saves are unchanged old four-count lines; any other catalogue (N != 4, or a custom four-company rename/reorder) writes the 11th `id=count` field. A malformed 11th field is an explicit load error; unknown ids are explicit errors; a legacy four-count save under N < 4 rebalances to preserve strength. Definitions are not saved; load with the same catalogue ids. The campaign line still applies and older saves remain best-effort.
- **Still fixed:** powers are data from v1.34.0 (2–8; the 1521 example has five), while provinces stay twelve and the Italy map is fixed; no in-game campaign chooser or campaign editor; no per-campaign starting-company rosters (the catalogue, `default_share` and starting strength drive the start). Other UI branding is fixed. Content may be delivered by full scenarios, campaign files, additive patch-only mods (v1.33.0) or campaign-only mods; see [ADDONS.md](ADDONS.md). The legacy `battle_unit_type_name` helper now resolves the first company matching the requested archetype.
- **Next:** data-driven map geometry/provinces/map size and no power cap (separate release); the v1.40.0 unit cards/unit detail and v1.38.0 settlement UI/Retrain do not change the underlying unit rules. Per-unit-id art is future work. See [UNIT_ART.md](UNIT_ART.md). See [ROADMAP.md](ROADMAP.md), [CONTENT_MODDING.md](CONTENT_MODDING.md) and [MODDING_PLAN.md](plans/MODDING_PLAN.md).

## 12. Index

| Topic | Section |
|---|---|
| Catalogue, limits and data types | [1](#1-what-is-data-driven-in-v1320) |
| Company fields and ranges | [2](#2-the-company-record) |
| `battle_type`, legacy inference and reuse of art/models | [3](#3-battle-types-and-the-four-engine-archetypes) |
| Matchup arrays and objects | [4](#4-the-matchup-matrix) |
| Rosters, recruitment, Muster, pagination | [5](#5-rosters-recruitment-and-muster) |
| Battles, names, auto-resolve | [6](#6-fought-battles) |
| UI and screenshots | [7](#7-interface-and-screenshots) |
| v8 save format and compatibility | [8](#8-saves-and-compatibility) |
| Arquebusiers JSON example | [9](#9-worked-example-a-fifth-unit) |
| Parser, validator, tests and verification | [10](#10-validation-tests-and-verification) |
| Limits and next | [11](#11-limits-and-next) |

See also [CONTENT_MODDING.md](CONTENT_MODDING.md) for the full scenario authoring flow, [CAMPAIGNS.md](CAMPAIGNS.md) for campaign files and [ART.md](ART.md) for the four original unit cards.
