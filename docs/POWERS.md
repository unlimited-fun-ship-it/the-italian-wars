# Powers and the power count

**v1.40.0 current state:** powers have a **minimum of 2 and no upper cap**; the 2–8 wording below is the v1.34.0 historical slice. Start-screen cards paginate **four per page**: keys **1–4** choose on the current page, **`[`/`]`** or **Left/Right** page, the pager reads `POWERS a - b of N`, the legend shows the rows that fit then **`+ N more powers`**, and the Goal line lists six rival capitals then **`and N more`**. A 25×19, 9-power, 9-province custom fixture (`tests/data/small_test.json` + `tests/data/small_map`) exercises three pages; see `screenshots/custom-map-powers.png` and `screenshots/custom-map-powers-page2.png`. Provinces/settlements, map size, company and building counts are also uncapped from v1.40.0; the base map still has twelve provinces; one settlement per province and army cap 4 remain. Map/save details: [MAP_DATA.md](MAP_DATA.md).

v1.34.0 was the **sixth content-moddability slice**: it made the number of powers scenario data, then **2–8 powers** instead of exactly four, with a five-power example campaign (`italy_1521`, the Duchy of Milan). The history below describes that slice; v1.40.0 removed the upper cap and made provinces/map data (see the current-state note). At v1.34.0 the twelve-province Italy map, map geometry, province count and the four engine battle archetypes remain fixed. The power count drives the start screen, family tabs, faction map, locator goals, treasuries, armies, characters and saves.

![The five-power 1521 campaign start screen: five cards, Duchy of Milan with its monogram, a five-entry legend and the "1 - 5 choose" footer](screenshots/powers-five.png)

## Table of contents

1. [What changed](#1-what-changed)
2. [Power data and rules](#2-power-data-and-rules)
3. [The five-power 1521 example](#3-the-five-power-1521-example)
4. [Start screen](#4-start-screen)
5. [Campaign UI](#5-campaign-ui)
6. [The campaign-year seeding fix](#6-the-campaign-year-seeding-fix)
7. [Validation and tests](#7-validation-and-tests)
8. [Saves](#8-saves)
9. [Limits and next](#9-limits-and-next)
10. [Index](#10-index)

## 1. What changed

- `ScenarioDef.powers` is a vector; `kScenarioPowerMin` = 2 and `kScenarioPowerMax` = 8 replace the old fixed four (`kScenarioPowerCount`). `World.factions` was already a vector and is now sized and validated from the power count.
- The parser accepts **2–8** power records and rejects fewer than two or more than eight. It still requires twelve provinces, unique power ids, a unique capital per power, each power owning its own capital, `starting_provinces` equal to the number of provinces the power actually owns, every province `owner` resolving to a power id, and every character `faction` resolving to a power id.
- A character's faction index is the power's position in the `powers` array. The same order indexes treasuries, start-screen cards, family tabs, faction-map colours and 3D banner colours.
- `powers` is still the full list of powers for **one campaign**. A campaign file is a complete scenario and carries its own power list; there is no per-campaign overlay of powers from the base file. Additive patches may append or merge `powers` entries (by `id`), as long as the merged result still has 2–8 valid powers; see [ADDONS.md](ADDONS.md).
- A power beyond the four base slots can be played immediately with the data-driven fallback UI: a monogram/colour circle on the start screen and the v1.38 bottom bar (older screenshots show the pre-v1.38 top bar), its colour on the map, and no new crest art. See [Limits](#9-limits-and-next).

The base `1508` and `1512` campaigns still have their original four powers (France, Venice, Papal States, Spain). The new `1521` example has five (the same four plus the Duchy of Milan). A campaign with 2, 3, 6, 7 or 8 powers is accepted by the loader and tools, although only 1508, 1512 and 1521 ship. Any power list other than the base four in base order must ship its own `characters` array (section 2); a 2- or 3-power campaign cannot reuse the built-in family templates.

## 2. Power data and rules

Every `powers[]` entry keeps the existing fields:

| Field | Rule |
|---|---|
| `id` | Unique power id; 1–64 characters of letters, digits, `_`, `-` or `.` (the safe-id rule; schema pattern `^[A-Za-z0-9_.-]+$`). Referenced by `provinces[].owner` and `characters[].faction`. |
| `name` | Display name; 1–64 characters, no pipes/control characters. |
| `army_name` | Starting army name; 1–64 characters, no pipes/control characters. |
| `seat` | Display seat/capital label; 1–64 characters, no pipes/control characters. |
| `color` | Three integers 0–255: red, green, blue. Used for the card, map, legend, fraction totals and 3D banner colour. |
| `capital_province` | Index 0–11 of the power's capital; must be unique across powers and must be owned by this power. |
| `starting_strength` | Starting army strength, 1–14. |
| `starting_provinces` | 1–12; must equal the number of provinces whose `owner` is this power. |
| `taglines` | Exactly three non-empty display strings; each up to 80 characters, no pipes/control characters. |

The fixed map and province frame:

- `provinces` still has exactly **12** entries; the Italy map geometry, adjacency and settlement seeds are engine-side and fixed.
- Every province has exactly one **owner**, resolved against any power `id` in the same file. There is no "neutral" owner.
- Exactly one power owns each capital, and each capital is a valid province index. Two powers cannot share a capital.
- The sum of `starting_provinces` is 12; a campaign cannot leave provinces unowned by giving a power a smaller number.
- All power ids are unique; the first matching id resolves a province/character reference. Keep ids stable for saves.
- There is no requirement that any particular id exists. `milan` is the new example's fifth id; the base four ids/order are unchanged in 1508 and 1512.

The **2–8 count is a sanity bound**, not a promise about every map or all historical wars. It covers two-player and larger multi-power campaigns while preserving the fixed 12 provinces/Italy map. A 2-power campaign has one rival capital; an 8-power campaign has seven rival capitals.

Validation also enforces safe power ids, names/army names/seats up to 64 characters without pipes/control characters, and three non-empty taglines up to 80 characters each without pipes/control characters. Errors are of the form `scenario: powers must contain 2-8 entries (found 1)` in the C++ parser and `powers must be an array of 2-8 powers` in `tools/iwmod.py`; the other ownership/capital/count/field checks report field-specific errors.

**Characters with a non-base power list.** The built-in family templates fit only the four base powers in base order (`france`, `venice`, `papal_states`, `spain`). If `characters` is absent from a scenario whose powers are not those four in base order, loading/validation fails with `characters is required when powers are not the four base powers in base order (the built-in family fallback only fits those four)` (tools: `characters is required when powers are not the four base powers in base order`). A four-power base-order scenario may still omit `characters` and use the built-in cast. The 1521 file includes its full 46-character cast.

## 3. The five-power 1521 example

[`assets/data/campaigns/italy_1521.json`](../assets/data/campaigns/italy_1521.json) is a complete scenario file, not a patch. It keeps the base world's 12 provinces and map, adds a fifth power, and changes France's capital and province count:

| Field | 1521 |
|---|---|
| `id` | `italy_1521` |
| `title` | `The Italian Wars, 1521` |
| `year` / `season` | 1521 / spring |
| `starting_treasury` | 170 |
| Starting strengths | France 9 / Venice 8 / Papal States 8 / Spain 9 / Duchy of Milan 8 |
| Powers | `france`, `venice`, `papal_states`, `spain`, `milan` (in that order) |
| France | Capital Piedmont (Turin); owns Piedmont and Liguria (2 provinces) |
| Venice | Capital Venetia (Venice); owns Venetia, Verona, Friuli (3) |
| Papal States | Capital Latium (Rome); owns Romagna, Tuscany, Latium (3) |
| Spain | Capital Naples (Naples); owns Naples, Apulia, Calabria (3) |
| Duchy of Milan | `id` `milan`, seat Milan, colour 150,72,166, capital Lombardy, owns Lombardy (1), army "The Milanese Army", strength 8 |

The fifth power's three taglines are:

- "The Sforza claim to Lombardy."
- "Milanese militia and"
- "the Guelph banner."

Its capital is **Lombardy** (`lombardy`, settlement Milan); France's capital moves from Lombardy to **Piedmont** (`piedmont`, settlement Turin). The start locator for France therefore lists `Start: Turin, Genoa` and `Goal: hold Venice, Rome, Naples, Milan`.

**Characters.** The file has **46** character records: all 45 base characters unchanged, plus **Francesco Sforza** appended as the single Milanese character:

- `name`: `Francesco Sforza`
- `faction`: `milan`
- `birth_year`: 1495
- `command`: 3; `can_command`: true
- `father`/`mother`/`spouse`: -1; `children`: empty
- all other base characters keep their base birth years and faction ids; all birth years are at or before 1521

Because `make_world(4, italy_1521)` seeds the calendar before character seeding (section 6), Sforza is 26 at the 1521 start, eligible to command, and becomes the general of the fifth army. Before the seeding fix his age was computed against the year's 1508 default (13) and he was skipped, leaving Milan with a Captain. His family tree shows only him, with the "The Milanese Army" command label. A power whose supplied cast has no eligible `can_command` character still starts with a Captain; a non-base power list with no `characters` array at all is rejected as above, not given a Captain.

**What 1521 does not change:** the twelve provinces, Italy map, building catalogue, four company types (Pikes/Swords/Crossbows/Cavalry), traits/ancillaries, victory/defeat rules, start/treasury mechanics and save format. The 1521 campaign uses five field armies (one per power), five treasuries (170 each) and 46 characters.

**Why not 1508?** The 1521 file starts after every character's birth year; 1508 and 1512 remain their own campaigns. The 1521 file is the example of a larger power list, not a replacement for the base campaign.

## 4. Start screen

The start screen is now a **dynamic two-column grid** sized by the active campaign's power count:

- **Four powers:** the original 2×2 card grid and layout are preserved (1508, 1512).
- **Five or six powers:** a third row is added and cards shrink to fit (1521 has five cards: France and Venice on row 1, Papal States and Spain on row 2, Duchy of Milan on row 3).
- **Seven or eight powers:** four rows; each card is smaller.
- Card rendering uses height tiers: **seat is shown at ≥110 px; tagline 1 at ≥140 px; tagline 2 at ≥150 px; tagline 3 at ≥185 px**; lines below their threshold are hidden. Below 110 px the seat is also hidden and the Army/province detail moves past the crest, beside the name. Cards under 300 px use the smaller card layout.
- The base four-power 1600×900 cards keep all three taglines. The 5-power 1521 cards at 1600×900 show the seat and two taglines; the same campaign at 1024×640 keeps the seat but hides taglines. The 8-power layout was checked at 1600×900 (seat, no taglines), 1920×1080 (two taglines, no overlap), 1280×760 and 1024×640 (no seat/taglines; Army/province detail shifted past the crest). All fit without overlap.
- The locator map on the right spans the same content height and uses all powers' colours, starting settlements, goal rings and legend entries. No 4-entry clamp remains.
- Keys **1–8** select a power (the keys present in the campaign), mouse clicking works, and **Enter**/BEGIN CAMPAIGN starts. The footer reads **`1 - N choose`** (for example `1 - 5 choose` for 1521).
- The selected power's card reads `CHOSEN`; its locator info lists `Seat`, `Start` and `Goal`, and the legend lists every power. The goal list is every **rival** capital, not a fixed three.
- `--faction N` is validated against the active power count (0-based; `0` France, `4` Duchy of Milan in 1521). An out-of-range index exits 1 with, for example, `FACTION: --faction 9 is not one of the 5 power indices (0-4).`; a negative index errors too. Without the flag the menu opens normally. Screenshot mode still skips the start screen.
- A power beyond the four base crest slots uses the existing **monogram/colour-circle fallback** (the Duchy of Milan's purple circle with `D`), both on its card and in the v1.38 bottom bar (older screenshots show the pre-v1.38 top bar). The four base crest textures remain position-indexed in their existing order; no new crest art was added. See section 9 for the position-based limitation.

The 1521 start screen at 1600×900 (pre-v1.38 campaign UI in the other screenshots) is [powers-five.png](screenshots/powers-five.png): title `THE ITALIAN WARS, 1521`, subtitle `ITALY, 1521`, five cards including `DUCHY OF MILAN` with the `D` monogram (the narrow five-power cards show two taglines), the five-power locator/legend and footer `1 - 5 choose` (v1.34.0 footer). Choosing the fifth card (key 5, then Enter) starts Milan.

## 5. Campaign UI

**Shell (v1.38.0).** The full-width top bar is replaced by the compact bottom bar and right icon rail; the player's crest, name and colour come from the active faction, the fifth power uses the monogram/colour-circle fallback, and the bottom bar carries treasury/income/provinces plus F1. Settlement tabs, the right rail and the field manual are described in [SETTLEMENT_UI.md](SETTLEMENT_UI.md). Older v1.34.0 screenshots show the pre-v1.38 top bar. Starting armies are named from each power's `army_name`; the fifth is "The Milanese Army" (led by Francesco Sforza in 1521).

**Army Roster.** The roster's faction lookup is clamped to `world.factions.size()` (the old four-faction clamp is gone). In the 1521 manual check, pressing R on Milan's army shows `The Milanese Army - Duchy of Milan` in the header, not Spain. This is a UI fix only; no save or roster-format change. There is no new roster screenshot.

**Family overlay.** Tabs are now **one per power in data order**, 1–8, with names read from the active campaign (not the old hardcoded four). Tab widths shrink to fit; long names are fitted. The footer reads `1-N switch power` (for example `1-5 switch power`), and keys **1–8** switch tabs. The selected power's characters are drawn as before. A power whose explicit cast has no eligible `can_command` character gets a Captain (a non-base power list must still ship `characters`). The 1521 screenshot [family-five.png](screenshots/family-five.png) shows the five tabs (`1 France`, `2 Venice`, `3 Papal States`, `4 Spain`, `5 Duchy of Milan`), the subtitle `Duchy of Milan - 1521`, the single Francesco Sforza card (`Age 26 - Command 3`, `The Milanese Army`) and the `1-5 switch power` footer. The family-tree title and other branding remain hardcoded.

**Faction map.** Both the start locator and the campaign faction map now read the full power list:

- the map texture colours come from a `vector<Rgb>` built from the active power list (no 4-colour clamp);
- the start locator labels every power's starting provinces, rings every rival capital and lists all rivals in the selected power's goal;
- the campaign faction map's `POWERS` list, legend, province/treasury counts, selected-power info and `Rivers:` block are sized by the power count;
- the selected power's info still shows Seat, Start, Goal and (on wide layouts) the selected power's rivers;
- the selected power can be any of the 2–8 powers.

[faction-map-five.png](screenshots/faction-map-five.png) is the 1521 Milan faction map: five colours/legend entries (France, Venice, Papal States, Spain, Duchy of Milan), the purple `DUCHY OF MILAN` info block, `Seat: Milan`, `Start: Milan`, `Goal: hold Turin, Venice, Rome, Naples`, the five-power `POWERS` list with province/treasury counts, and the rivers list. The start locator for France in the same campaign rings Venice, Rome, Naples and Milan.

**3D crest/banner art.** The original four crest textures are still used for the four base positions; they remain indexed by position, not by power id. A fifth power (index ≥ 4) uses its flag colour on the 3D army banner but has **no crest billboard** because there is no fifth texture; there are also no new crest/battle-banner textures. The 2D faction-map and locator colours are fully data-driven. The fifth unit/building cards and the four unit/company archetypes are unaffected.

**Victory/defeat.** The rule is unchanged but now counts all rivals: hold **every enemy capital** (three in the four-power campaigns; four in 1521) and lose if your own capital falls. In 1521 as Milan, the goals are Turin, Venice, Rome and Naples. No new victory conditions, diplomacy, religions or per-power mechanics were added.

## 6. The campaign-year seeding fix

`make_world` used to seed characters and assign generals while `world.year` was still its default 1508, and only set the campaign's year/season at the end. Character ages and the "adult/eligible to command" test therefore used 1508 for every campaign.

Now `world.year` and `world.season` are set **before** character seeding and general assignment. Consequences:

- In 1521, Francesco Sforza (born 1495) is 26, not 13; he is eligible and becomes the Milanese general (Command 3 + traits) instead of a Captain. The C++ five-power campaign test checks the army's general is `Francesco Sforza`, the world year is 1521 and the fifth army/general survive save/load.
- The 1512 campaign now computes its characters' ages (and any eligibility decision) against 1512 rather than 1508. This is a seeding-order fix, not a change to the cast or the 1512 starting data.
- Saves are unaffected in format; a save always stored the year and character birth years. Old saves keep their recorded year, and `deserialize_world` validates character births against the loaded save year.

This fix is why the 1521 example starts with the historical Milanese commander rather than the Captain fallback. A power whose supplied cast has no eligible `can_command` character gets a Captain; a non-base power list must supply `characters` (section 2).

## 7. Validation and tests

**Parser/schema/validator.**
- `src/content.cpp` accepts 2–8 powers and still parses the same fields, twelve provinces, unique capitals, capital ownership, `starting_provinces` counts and character factions.
- `tools/scenario.schema.json` records `powers` `minItems: 2`, `maxItems: 8` (the field shape and existing id/title patterns remain).
- `iwmod validate-scenario` reports `powers must be an array of 2-8 powers` for 1 or 9 powers; it resolves power ids and checks the 1521 five-power file.
- The parser's error for the count is `scenario: powers must contain 2-8 entries (found N)`.
- `--check-scenario` validates the merged base/full-scenario/campaign + patches, including the 2–8 power rule (it prints companies/buildings/patch counts, not a power count).

**C++ (3/3).** The campaign test now discovers three base campaigns and includes `italy_1521`:
- `discover_campaigns` finds `italy_1521`; loading it yields 5 powers (`powers[4].id == "milan"`);
- `make_world(4, campaign_1521)` has 5 factions, player 4, year 1521, 5 armies, army 4's general `Francesco Sforza` (the year-fix check), and Lombardy owner 4;
- a five-power save round-trips (5 factions, player 4, Sforza retained) and is rejected under the base scenario with the campaign-mismatch error.

The existing test cases continue to cover all four base powers/capitals/victory/defeat. The five-power save is rejected under the base campaign with the exact reason `Save belongs to campaign 'italy_1521'; active campaign is 'italy_1508'.` (campaign mismatch is checked before treasury/power-count validation); the C++ test asserts that string.

**Tools (17/17).** New `test_power_count_range` rejects a one-power copy of the base file with `2-8 powers` and accepts the 1521 file with 5 powers. New `test_power_field_and_character_fallback_validation` rejects a pipe/long `army_name`, an over-long tagline and a non-base power list without `characters`, while accepting base-order four-power data without `characters`. `test_campaign_files_validate` now validates all three shipped campaigns (1508, 1512, 1521). The other 14 tests cover the earlier v1.33 validator/mod/patch cases. GUI `--self-test` passes.

**Manual 1600×900 checks.**
- Start `--campaign italy_1521`: 5 cards, 5-entry legend and `1 - 5 choose`; key 5 then Enter selects and starts the Duchy of Milan. `--faction 9` on 1521 exits 1 with `FACTION: --faction 9 is not one of the 5 power indices (0-4).`; no flag opens the menu. The 8-power layout was also checked at 1600×900, 1920×1080 (2 taglines), 1280×760 and 1024×640 (no seat/taglines; Army detail shifted); 5-power was checked at 1600×900 and 1024×640.
- Milan Army Roster (R): header `The Milanese Army - Duchy of Milan` (not Spain).
- Family overlay: 5 tabs, `1-5 switch power`, Francesco Sforza age 26 / Command 3 / The Milanese Army.
- Faction map: 5 colours, `DUCHY OF MILAN` info, `Start: Milan`, `Goal: hold Turin, Venice, Rome, Naples`, five-power list.
- F5 save inspected: campaign `italy_1521`, player 4, 5 treasuries (170 each), 12 provinces, 5 armies, 46 characters, the Milanese army led by Sforza.
- Screenshots: [powers-five.png](screenshots/powers-five.png), [family-five.png](screenshots/family-five.png), [faction-map-five.png](screenshots/faction-map-five.png). Base 1508 and 1512 start screens are unchanged.

Verification for v1.34.0: **C++ 3/3**, **tools 17/17**, GUI self-test; base 1508, 1512, 1521 and the sample validate.

## 8. Saves

Save format stays **`ITALIAN_WARS_SAVE 8`**; no new fields were added for the power count.

- The campaign line (`campaign italy_1521`) is the campaign identity as before. A five-power save loaded under the base scenario is rejected by the campaign-mismatch check **before** treasury/power-count checks, with `Save belongs to campaign 'italy_1521'; active campaign is 'italy_1508'.` Loading it under the same `italy_1521` identity succeeds.
- The file stores **one treasury per power**, the player power index, and every province owner, character faction and army faction. On load these are validated against the active scenario's power count: `player` must be in `0..N-1`; the treasuries line must contain exactly N values; every owner/character/army faction must be in `0..N-1`; the save's armies/characters remain consistent. An out-of-range value is an explicit load error, not a silent clamp.
- In the 1521 manual check the save contains five treasuries of 170, player 4, five armies and 46 characters. A 1508/1512 save still contains four treasuries and remains compatible with its campaign identity.
- Old v1–v7 saves remain best-effort; all older-version loaders still run. Save metadata remains the campaign id, not the power count; changing a campaign file's power list while keeping its id can make a save's treasure/faction indices invalid (the loader rejects it explicitly). Keep campaign ids and power order stable once players have saves.
- `iwmod inspect-save` prints the campaign and summary; it reads the saved counts.

## 9. Limits and next

- Powers are limited to **2–8** (sanity cap), **12 provinces** and the fixed Italy map geometry remain. A custom map, different province count or map-specific power layouts are future work.
- Only the **four base crest textures** exist. They are position-based (slots 0–3, original order); a fifth power uses the monogram/colour fallback on cards/the bottom bar (pre-v1.38 screenshots show the top bar) and has no crest billboard in 3D. A custom power placed in a base slot would show that slot's base crest; there is no per-power crest path or new crest art. `--faction`/keys still cover up to 8, but there are no extra eyes/pennants/animations.
- No per-power unique mechanics, religions, governments, unit stats or victory conditions. AI and victory/defeat are the existing shared rules; 1521 simply has one more AI power and one more rival capital.
- The 1521 example adds **one** Milanese character (Francesco Sforza) and no Milanese family tree beyond him. A power whose cast has no eligible `can_command` character gets a Captain; a non-base power list must ship `characters`, because the built-in family fallback only fits the four base powers in base order.
- Campaigns and powers remain **full-scenario data** (a campaign file carries its whole power list; no base-power inheritance), with no chooser/campaign editor and no per-campaign patch file. Additive patches can merge/append `powers` by id within 2–8, but cannot delete/reorder them; character family links remain index-sensitive.
- The 1521 campaign is a data example, not a historical simulation: it keeps the same twelve provinces and four company types and adds the Duchy of Milan as a fifth power. The base 1508 and 1512 campaigns are unchanged.
- **Next:** variable provinces/map geometry (the v1.37.0 multi-army field battles and v1.36.0 explored-memory fog do not change power data). See [ROADMAP.md](ROADMAP.md), [CAMPAIGNS.md](CAMPAIGNS.md), [CONTENT_MODDING.md](CONTENT_MODDING.md) and [ADDONS.md](ADDONS.md).

## 10. Index

| Section | Link |
|---|---|
| What changed | [1](#1-what-changed) |
| Power data and rules | [2](#2-power-data-and-rules) |
| The five-power 1521 example | [3](#3-the-five-power-1521-example) |
| Start screen | [4](#4-start-screen) |
| Campaign UI | [5](#5-campaign-ui) |
| The campaign-year seeding fix | [6](#6-the-campaign-year-seeding-fix) |
| Validation and tests | [7](#7-validation-and-tests) |
| Saves | [8](#8-saves) |
| Limits and next | [9](#9-limits-and-next) |
| Index | [10](#10-index) |
