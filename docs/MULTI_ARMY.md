# Multi-army field battles

**v1.37.0** makes field battles multi-army. Every **living friendly field army in the battle province** now joins a field battle on its side, in addition to the primary attacker or defender; an army standing on the battle province's settlement tile is reserved and does not join. This applies to the player's field attacks and field defenses, AI field attacks and AI-vs-AI field battles, both when a **3D battle is fought** and when it is **auto-resolved**. **Settlement attacks and sieges are unchanged** — they still use only the army on the settlement tile plus the garrison, walls and river; support does not join settlement assaults or settlement defenses. Because the settlement-tile army is reserved from the field group, a field battle cannot pull in or destroy that settlement defender.

This is an automatic group, not a player choice: there is no prompt to decline support, no tactical positioning and no separate support UI list. The new style is field battles only. See [TILE_CAMPAIGN.md](TILE_CAMPAIGN.md) for the tile rules, [FOG_OF_WAR.md](FOG_OF_WAR.md) for what the defender's side may know, and [ROADMAP.md](ROADMAP.md) for the next steps.

## Table of contents

1. [What changed](#1-what-changed)
2. [Group rules](#2-group-rules)
3. [Battle setup](#3-battle-setup)
4. [Auto-resolve](#4-auto-resolve)
5. [Fought battles](#5-fought-battles)
6. [AI and prompts](#6-ai-and-prompts)
7. [Unchanged behaviour and limits](#7-unchanged-behaviour-and-limits)
8. [Verification and no screenshot](#8-verification-and-no-screenshot)
9. [Index](#9-index)

## 1. What changed

- **Before v1.37.0:** field battles and field defenses were one army a side; other armies in the province did not join. This is the historical rule in older release notes and roadmap items.
- **From v1.37.0:** both sides of a field battle are groups. The **primary** attacker is the army the player clicked with (or the AI army making the attack); the **primary** defender is the target army. The primary attacker may be in a different province and attack into the battle province.
- **Both fought and auto-resolved field battles** gather the full groups. Single-army minimum behaviour is preserved (a group of one army is the old minimum case), while survivor totals for a group are allocated as a group total rather than each army at an exact side fraction.
- **The field is still the enemy army's tile/province.** Battle sites, seeds, terrain and river flags are unchanged for a given battle. Groups do not change where the battle is fought.
- **No new screenshot was added.** The v1.37.0 work is headless group logic plus the existing battle screen showing the primary name with ` +N` when supporters join. The existing battle/field-defense screenshots remain the visual record; no multi-army battle capture should be claimed.

## 2. Group rules

Two helpers in `src/world.cpp` define the group:

- `field_battle_group(world, primary_index, province)` returns the primary army's index followed by **every other living field army of the same faction whose `Army.province` is the battle province**; an army standing on the battle province's settlement tile is reserved as that settlement's defender and does not join. It returns an empty vector for an invalid or dead primary. The primary is always included, even when the primary attacker stands outside the battle province. Same-faction armies of the same side that are in other provinces do **not** join; supporting armies in the primary attacker's own province do not join unless that province is also the battle province.
- `field_battle_group_strength(world, primary_index, province)` sums the strengths of that group.

The battle province is the defender's province. For a player field attack, the attacker's group is the primary plus French/own living field armies already in the defender's province (excluding its settlement-tile army); the defender's group is the target defender plus the other living field armies of the target's faction in that province (excluding its settlement-tile army). For a player field defense, the player's army is the defending primary and the AI attacker is the attacking primary; both groups gather the same way. AI field attacks and AI-vs-AI field battles use the same groups.

Other properties of the campaign still hold: **one army per tile**, any number of armies (even hostile) in one province on different tiles, and no same-tile stacking. A group therefore contains one primary plus same-faction field armies on other tiles of the battle province; the army on the battle province's settlement tile is never a supporter. AI field targeting already excludes settlement-tile armies, and `field_battle_group_strength` follows the same exclusion, so a field estimate or field battle cannot use/destroy the settlement defender.

## 3. Battle setup

For a field battle, each side is gathered from its group (`gather_field_side` in `src/main.cpp`):

- **Strength:** the sum of the group's strengths (the "side strength").
- **Companies:** the concatenation of each group army's company roster, type by type.
- **Command:** the **maximum** effective command across the group (no per-army command selection).
- **Morale bonus:** the **maximum** battle morale bonus across the group.
- **Name:** `group_battle_name` shows the primary army's name plus ` +N` for the number of supporters, for example `The Royal Army +1`. The same naming is used for both sides; a single-army side has no suffix.
- **BattleInfo:** title, factions and colours remain based on the primary armies; the displayed attacker/defender names use the group names. The river/garrison/site setup is otherwise unchanged.
- **Pre-battle UI:** the field attack modal and the field-defense prompt use the group names (` +N`), summed group strengths and group maximum command for **both** sides; the portraits and primary-specific title remain primary-based. Settlement prompts remain primary/garrison/walls/river. This is code-verified and has no new visual capture.

The river bonus remains as before: on a river province the defending side (or the player's side in a field defense) still gets the one extra defender company and the +4 site starting morale through the existing site-morale path; there is still no +1 auto-resolve field bonus. Settlement garrisons and walls are not part of a field group. The battle seed is unchanged, so adding support does not change the deterministic battle setup beyond the gathered side data.

## 4. Auto-resolve

`resolve_field_battle` now resolves the groups:

- It uses the **side strengths** (sums) and the **maximum effective command** on each side in the existing field formula. The same attack/defense/loss rolls are used.
- The **primary attacker** spends its remaining movement and clears its `siege_target`; **supporting attackers keep their movement and siege state**.
- **Group survivor allocation:** survivors are allocated as a **group total** by largest remainder with per-army caps, reserving one survivor for the primary when that side has survivors. Armies in a group are not each scaled by the exact same fraction; a supporting army can reach 0, and the primary is never rounded to 0 when its side has survivors. The single-army minimum-one/15%-20% guarantees are preserved. On attacker victory the target is `max(1, total - losses)` for the attacker group, so the primary attacker always survives; the **entire defender group is destroyed** (strength 0), the primary attacker moves onto the defender primary's tile, and supporting attackers remain on their own tiles.
- **On a repulse:** the attacker target can be 0 (`max(0, total - losses)`); the defender target is `max(1, total - losses)`, so the primary defender always keeps a survivor. Each group's total is allocated by the same largest-remainder/caps/primary-reservation rule; no army moves. (The supporting side is not guaranteed a survivor.)

## 5. Fought battles

`fight_player_field_battle` (player field attack) and `fight_field_defense_battle` (player field defense) gather the same groups and pass the combined strength, companies, maximum command and maximum morale bonus to `BattleSetup`. The battle UI uses the ` +N` group names; the player still commands one side and there is no per-army support control.

The result is applied through `apply_field_battle_result`, which gathers the groups at result time and:

- **Attacker victory:** the defender group is destroyed (strength 0). The attacker group total is `max(1, lround(total * max(0.15, attacker_survival)))`, so the primary attacker always survives; the primary moves onto the defender primary's tile, supporting attackers stay on their own tiles.
- **Defender victory:** the defender group total is `max(1, lround(total * max(0.20, defender_survival)))`, so the primary defender always survives; the attacker group total is `max(0, lround(total * attacker_survival))`. No army moves.
- **Allocation:** each side's target total is allocated across its group by largest remainder with per-army caps and a reserved survivor for the primary; a supporting army can reach 0, and armies are not each scaled by the exact side fraction.
- Spends the primary attacker's movement and clears its siege target; supporting armies keep their movement/siege state.

The fought result therefore uses the same group-total allocation and primary reservation as auto-resolve. Single-army minimum behaviour is preserved; existing prior field tests pass.

## 6. AI and prompts

- **AI field target strength:** `run_ai_turn` now uses `field_battle_group_strength(world, target_army, target_province)` for a field target, so the AI's strength estimate includes the defender's supporting field armies in the province. The settlement-tile army is reserved from that group, consistent with AI field targeting; settlement estimates still use the settlement's defence (garrison + walls + river bonus).
- **AI attacks:** when an AI army attacks a field army, its own same-province living friendly armies join its attacking group. The AI's existing strong-enough test still compares the **attacking primary's** strength against the target group's strength (it does not use its own support group as the attack estimate); the supports join once the attack happens.
- **AI-vs-AI field battles** auto-resolve with both groups, using the same rules.
- **Player field-defense prompt:** the prompt title remains `DEFENSE OF <player army name>` (primary-based), but its attacker/defender lines use the gathered group names (` +N`), summed group strengths and group maximum command for both sides; portraits remain primary-based. The battle screen likewise shows group names. There is no separate support list and no support choice. Settlement prompts keep the primary/garrison/walls/river presentation.
- **No new AI coordination** beyond the target strength estimate and the automatic joining of the AI's own supports. No new AI targeting rules, and no AI movement stacks.

## 7. Unchanged behaviour and limits

- **Field battles only.** Settlement attacks, bombardment, siege investment, siege surrender, settlement defense, garrisons, walls and the river's settlement +1 defence are unchanged; supporting armies do not join settlement assaults or settlement defenses.
- **Automatic joining.** Every living same-faction field army whose province is the battle province joins, except the army on that province's settlement tile; the primary is always included. The player cannot decline a support, choose which armies join, or position them separately. There is no separate support UI list.
- **The primary attacker is the only mover.** Supporting attackers stay on their original tiles and receive a share of the group's allocated survivor total, not a guaranteed exact fraction. On attacker victory, every defender-group field army is destroyed; the reserved settlement-tile army is not in the group and remains. There is no partial destruction of the defender group on victory and no retreat.
- **Command is a side maximum.** No per-army command choice; the highest effective command in the group applies. The highest battle morale bonus in the group applies; the river company/morale bonus keeps its existing side/rule.
- **No multi-army movement stacks.** One army per tile remains; several armies of one side can be in a province on different tiles and form a group.
- **No new save state.** The group is derived at battle time from the existing armies and province; the save format remains **v8** and no armies/rosters are merged or rewritten. Starting companies and rosters still belong to individual armies; results settle each army's roster.
- **No settlement/siege multi-army support** and no new siege/relief mechanics.
- **No new screenshot or visual capture.** The field pre-battle panels and battle screen show group names, summed strengths, group maximum command and ` +N`; the new test coverage is headless. Existing battle/field-defense screenshots are not multi-army captures.
- **Next:** variable provinces/map geometry (12 provinces and the fixed Italy map remain) or further battle depth. Field multi-army support is the v1.37.0 slice; settlement multi-army support is not included.

## 8. Verification and no screenshot

- **C++ multi-army tests (C++ 3/3):** two French defenders (3 + 2, with a support in Lombardy) against Spain (14): group strength 5, Spain wins, both French armies reach 0, and Spain survives and stays in Lombardy. Two French armies (6 + 3) in Venice attack Venice (2): group strength 9, France wins, the primary moves onto Venice's tile, and French Wing stays on its original tile and survives. A fought low-survival primary (French attacker 2 at 0.15 survival) wins, keeps at least one survivor and occupies Spain's tile (Spain reaches 0). Settlement reservation: Venetian settlement army 3 + Venetian field army 2 in Venice gives field group strength 2; France 7 attacks, destroys the field army, and the settlement army remains 3. All prior field-battle tests pass; single-army minimum behaviour is preserved while survivor totals are group-allocated.
- **Tools 17/17**, GUI self-test; base 1508, 1512, 1521 and the sample validate.
- **No new screenshot and no visual capture of a multi-army battle.** The new coverage is headless; the field pre-battle panels and battle UI show group names, summed strengths, group maximum command and ` +N`, not captured. Existing field-defense/attack/battle screenshots remain the earlier visual record and should not be described as showing multi-army support.
- The tests cover auto-resolve (`resolve_field_battle`), the fought low-survival path (`apply_field_battle_result`) and the settlement-tile reservation; the fought multi-army survivor maths uses the group-total allocation. Pre-battle group names/strengths/command are code-verified client-side; there is no separate headless assertion decoding the UI ` +N` labels.
- Save format stays **v8**; no new saved field, no change to the campaign/map, no new assets or scripts.

## 9. Index

| Section | Link |
|---|---|
| What changed | [1](#1-what-changed) |
| Group rules | [2](#2-group-rules) |
| Battle setup | [3](#3-battle-setup) |
| Auto-resolve | [4](#4-auto-resolve) |
| Fought battles | [5](#5-fought-battles) |
| AI and prompts | [6](#6-ai-and-prompts) |
| Unchanged behaviour and limits | [7](#7-unchanged-behaviour-and-limits) |
| Verification and no screenshot | [8](#8-verification-and-no-screenshot) |
| Index | [9](#9-index) |
