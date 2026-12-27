# Multi-army field battles

**v1.37.0** makes field battles multi-army. Every **living friendly army in the battle province** now joins a field battle on its side, in addition to the primary attacker or defender. This applies to the player's field attacks and field defenses, AI field attacks and AI-vs-AI field battles, both when a **3D battle is fought** and when it is **auto-resolved**. **Settlement attacks and sieges are unchanged** — they still use only the army on the settlement tile plus the garrison, walls and river; support does not join settlement assaults or settlement defenses.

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
- **Both fought and auto-resolved field battles** gather the full groups. A single-army side behaves exactly as before; groups of one army are the old case.
- **The field is still the enemy army's tile/province.** Battle sites, seeds, terrain and river flags are unchanged for a given battle. Groups do not change where the battle is fought.
- **No new screenshot was added.** The v1.37.0 work is headless group logic plus the existing battle screen showing the primary name with ` +N` when supporters join. The existing battle/field-defense screenshots remain the visual record; no multi-army battle capture should be claimed.

## 2. Group rules

Two helpers in `src/world.cpp` define the group:

- `field_battle_group(world, primary_index, province)` returns the primary army's index followed by **every other living field army of the same faction whose `Army.province` is the battle province**; an army standing on the battle province's settlement tile is reserved as that settlement's defender and does not join. It returns an empty vector for an invalid or dead primary. The primary is always included, even when the primary attacker stands outside the battle province. Same-faction armies of the same side that are in other provinces do **not** join; supporting armies in the primary attacker's own province do not join unless that province is also the battle province.
- `field_battle_group_strength(world, primary_index, province)` sums the strengths of that group.

The battle province is the defender's province. For a player field attack, the attacker's group is the primary plus French/own living armies already in the defender's province; the defender's group is the target defender plus the other living armies of the target's faction in that province. For a player field defense, the player's army is the defending primary and the AI attacker is the attacking primary; both groups gather the same way. AI field attacks and AI-vs-AI field battles use the same groups.

Other properties of the campaign still hold: **one army per tile**, any number of armies (even hostile) in one province on different tiles, and no same-tile stacking. A group therefore contains one primary plus same-faction armies on other tiles of the battle province.

## 3. Battle setup

For a field battle, each side is gathered from its group (`gather_field_side` in `src/main.cpp`):

- **Strength:** the sum of the group's strengths (the "side strength").
- **Companies:** the concatenation of each group army's company roster, type by type.
- **Command:** the **maximum** effective command across the group (no per-army command selection).
- **Morale bonus:** the **maximum** battle morale bonus across the group.
- **Name:** `group_battle_name` shows the primary army's name plus ` +N` for the number of supporters, for example `The Royal Army +1`. The same naming is used for both sides; a single-army side has no suffix.
- **BattleInfo:** title, factions and colours remain based on the primary armies; the displayed attacker/defender names use the group names. The river/garrison/site setup is otherwise unchanged.

The river bonus remains as before: on a river province the defending side (or the player's side in a field defense) still gets the one extra defender company and the +4 site starting morale through the existing site-morale path; there is still no +1 auto-resolve field bonus. Settlement garrisons and walls are not part of a field group. The battle seed is unchanged, so adding support does not change the deterministic battle setup beyond the gathered side data.

## 4. Auto-resolve

`resolve_field_battle` now resolves the groups:

- It uses the **side strengths** (sums) and the **maximum effective command** on each side in the existing field formula. The same attack/defense/loss rolls are used.
- The **primary attacker** spends its remaining movement and clears its `siege_target`; **supporting attackers keep their movement and siege state**.
- On attacker victory, the **entire defender group is destroyed** (every defender-group army reaches strength 0); the primary attacker moves onto the defender primary's tile. Supporting attackers remain on their own tiles. Survivor totals are allocated across the whole side by largest remainder with per-army caps, reserving one survivor for the primary attacker on a victory (and for the primary defender on a repulse); the old single-army 15%/20% floors and minimum-one primary/defender guarantees are preserved, and a supporting army can reach 0.
- On a repulse, **both groups take losses in proportion to their side's total survival**: each group army's strength is scaled and its companies are settled proportionally; supporting attackers keep their tiles and no army moves.
- On victory the attacker group's survival fraction scales **all** attacking armies, not just the primary; the primary still ends on the defender primary's tile.

## 5. Fought battles

`fight_player_field_battle` (player field attack) and `fight_field_defense_battle` (player field defense) gather the same groups and pass the combined strength, companies, maximum command and maximum morale bonus to `BattleSetup`. The battle UI uses the ` +N` group names; the player still commands one side and there is no per-army support control.

The result is applied through `apply_field_battle_result`, which gathers the groups at result time and:

- On attacker victory, destroys the **whole defender group**, scales the whole attacker group by the attacker survival fraction (existing floor 15%) and moves the primary attacker onto the defender primary's tile; supporting attackers stay on their own tiles.
- On a repulse, scales each group by its side's survival fraction (existing defender floor 20%, attacker survival) and leaves all armies on their tiles.
- Spends the primary attacker's movement and clears its siege target; supporting armies keep their movement/siege state.

The fought result therefore follows the same group/survival rules as auto-resolve. Existing single-army field tests continue to pass unchanged.

## 6. AI and prompts

- **AI field target strength:** `run_ai_turn` now uses `field_battle_group_strength(world, target_army, target_province)` for a field target, so the AI's strength estimate includes the defender's supporting armies in the province. Settlement estimates still use the settlement's defence (garrison + walls + river bonus).
- **AI attacks:** when an AI army attacks a field army, its own same-province living friendly armies join its attacking group. The AI's existing strong-enough test still compares the **attacking primary's** strength against the target group's strength (it does not use its own support group as the attack estimate); the supports join once the attack happens.
- **AI-vs-AI field battles** auto-resolve with both groups, using the same rules.
- **Player field-defense prompt:** the prompt still names the primary target army (`DEFENSE OF <player army name>`) rather than listing all supporters; the battle screen then shows the gathered group names with ` +N` for supporters. The prompt does not list supports separately and offers no support choice.
- **No new AI coordination** beyond the target strength estimate and the automatic joining of the AI's own supports. No new AI targeting rules, and no AI movement stacks.

## 7. Unchanged behaviour and limits

- **Field battles only.** Settlement attacks, bombardment, siege investment, siege surrender, settlement defense, garrisons, walls and the river's settlement +1 defence are unchanged; supporting armies do not join settlement assaults or settlement defenses.
- **Automatic joining.** Every living same-faction army whose province is the battle province joins; the player cannot decline a support, choose which armies join, or position them separately. There is no separate support UI list.
- **The primary attacker is the only mover.** Supporting attackers stay on their original tiles (but share the side's survival scaling). On attacker victory, every defender-group army is destroyed, not just the target. There is no partial destruction of the defender group and no retreat.
- **Command is a side maximum.** No per-army command choice; the highest effective command in the group applies. The highest battle morale bonus in the group applies; the river company/morale bonus keeps its existing side/rule.
- **No multi-army movement stacks.** One army per tile remains; several armies of one side can be in a province on different tiles and form a group.
- **No new save state.** The group is derived at battle time from the existing armies and province; the save format remains **v8** and no armies/rosters are merged or rewritten. Starting companies and rosters still belong to individual armies; results settle each army's roster.
- **No settlement/siege multi-army support** and no new siege/relief mechanics.
- **No new screenshot or visual capture.** The existing battle UI shows ` +N`; the new test coverage is headless. Existing battle/field-defense screenshots are not multi-army captures.
- **Next:** variable provinces/map geometry (12 provinces and the fixed Italy map remain) or further battle depth. Field multi-army support is the v1.37.0 slice; settlement multi-army support is not included.

## 8. Verification and no screenshot

- **New C++ multi-army test (C++ 3/3):** two French defenders (strength 3 + 2, with a support in Lombardy) against Spain (strength 14): the French group strength is 5, Spain wins, both French armies reach strength 0, and Spain survives and stays in Lombardy. Then two French armies (6 + 3) in Venice attack Venice (strength 2): the attacker group strength is 9, France wins, the primary moves onto Venice's tile, and the supporting French Wing stays on its original tile and survives. All prior field-battle tests pass; single-army minimum-one/15%-20% survivor guarantees are preserved by group allocation.
- **Tools 16/16**, GUI self-test; base 1508, 1512, 1521 and the sample validate.
- **No new screenshot and no visual capture of a multi-army battle.** The new coverage is headless; the ` +N` group names are shown by the existing battle UI, not captured. Existing field-defense/attack/battle screenshots remain the earlier visual record and should not be described as showing multi-army support.
- The new test drives auto-resolve (`resolve_field_battle`); the fought path (`apply_field_battle_result`) shares the group helpers and group survival scaling. There is no separate headless assertion that decodes the 3D battle screen's ` +N` labels; that naming is client-side UI.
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
