# Tile campaign and defensive battles

v1.24.0 moves the campaign armies from province nodes onto **campaign land tiles**, the classic RTW-style model: **tile > province**. A province is still a region of tiles and a source of ownership, income, buildings and garrison, but armies now stand on individual tiles, several armies (even from different factions) can be in one province on different tiles, and a battle is fought on the tile where it happens. The batch also adds the first defensive-battle slice: an AI attack on a settlement owned by the player now prompts **DEFENSE OF** with **FIGHT BATTLE** or **AUTO-RESOLVE**.

## Table of contents

1. [The tile model](#1-the-tile-model)
2. [Armies, tiles and provinces](#2-armies-tiles-and-provinces)
3. [Movement](#3-movement)
4. [Selection and the interface](#4-selection-and-the-interface)
5. [Field battles](#5-field-battles)
6. [Province attacks and defensive battles](#6-province-attacks-and-defensive-battles)
7. [AI, turn flow and pending defenses](#7-ai-turn-flow-and-pending-defenses)
8. [Sieges and legacy province checks](#8-sieges-and-legacy-province-checks)
9. [Saves](#9-saves)
10. [Verification and screenshots](#10-verification-and-screenshots)
11. [Current limits and next steps](#11-current-limits-and-next-steps)
12. [Index](#12-index)

## 1. The tile model

- **Armies stand on tiles.** Each living army has `tile_x`/`tile_z` on the 160×160 Italian land grid; its `province` field is derived from that tile. A province is a region of many tiles.
- **One army per tile.** No two armies can occupy the same tile. A province can hold several armies — any factions, including hostile ones — as long as they are on different tiles. This replaces the old "one friendly army per province" stack rule.
- **Provinces still matter.** The twelve provinces, four powers, province ownership, income, buildings, garrison and victory conditions remain. Province ownership changes only by attacking the **settlement tile** (the province's seed tile) or through the legacy siege surrender path (section 8); standing on another tile of an enemy province does not change its owner.
- **Battles happen on tiles.** A field battle is fought on the enemy army's tile. A province attack and a settlement defense are fought on the settlement tile. The battlefield elevation is sampled from the campaign map around the battle tile (`campaign_battle_site_tile`), not from a generic encounter seed.

## 2. Armies, tiles and provinces

- **Army fields:** `Army.tile_x`/`tile_z` hold the campaign tile; `Army.province` is derived from it (`place_army_on_tile` updates the province and world position). The old `moves_left` field remains for legacy province-adjacency APIs; the tile campaign uses `Army.movement`.
- **Settlement tile:** `settlement_tile_x`/`settlement_tile_z` map a province's settlement seed to its tile. That tile is the province's capital point: attacking it is a province attack, and losing it loses the province. The legacy siege surrender path can still change ownership (see section 8).
- **Starting armies:** each power starts with one army on a free tile in its capital province (the settlement tile is preferred; a nearby free tile is used if the capital tile is occupied). Each starts with 12 movement points.
- **Muster:** at the capital province, Muster reinforces a non-full friendly army in that province, or — if the capital province has a free tile and the power has fewer than four living armies — raises a new strength-4 army on a free tile there. A new army starts with 0 movement that season. Muster is still capital-only and costs 35 gold.
- **No same-tile stacking:** the move order (`order_army_move_to_tile`) refuses a tile held by another friendly army; in the UI, clicking another friendly army selects it instead. A hostile army tile (field battle) or an enemy settlement tile (province attack) is attacked rather than occupied. Two armies cannot share a tile.

## 3. Movement

- **Budget:** each army gets **12 movement points per season** (`kArmyMovementPoints`), reset on End Turn.
- **Pathing:** movement uses a BFS over four-neighbour land tiles (`tile_path`), one movement point per tile step. The path may not pass through tiles occupied by another army; the destination may be occupied only when it is being attacked. An army cannot enter sea tiles, and a march may not route through an enemy settlement tile (entering one is an attack); only the destination may be an enemy settlement.
- **Range:** a destination is reachable if the shortest path needs no more than the army's remaining movement. Out-of-range clicks show "That tile is out of reach this season." and do not move the army. A tile held by another of your armies is not a move destination: clicking it switches selection (section 4).
- **Enemy land:** an army may enter an enemy-owned **non-settlement** tile; tile ownership does not exist, so province ownership stays with the owner. Enemy armies on other tiles of the same province can coexist with yours. A path may cross enemy-owned land.
- **Costs:** moving to an empty tile spends the path steps from the army's movement. Starting a field battle or a province attack spends the attacking army's remaining movement. There is no road, terrain or zone-of-control movement cost yet.
- **AI movement:** AI armies use the same tile path and movement points; they target enemy settlements only (section 7).

## 4. Selection and the interface

- **No army selected:** clicking a tile with one of your armies selects that army; clicking any other tile selects the province for the province panel.
- **With an army selected:** clicking the selected army's own tile deselects it; clicking another of your armies' tiles switches selection; clicking a reachable empty or enemy-owned non-settlement tile moves there; clicking a hostile army's tile opens a **field battle** prompt; clicking an enemy settlement tile opens a **province attack** prompt.
- **Province panel:** prefers the selected army over other armies in the province. The selected-army line shows strength and remaining movement points (`Selected: The Royal Army - 9 | moves 2`); with no army selected, the army line still shows strength and movement (`Army: The Royal Army - 9 | moves 12`). The **Select Army** button chooses an army in the province.
- **Army Roster:** `R` or **ARMY ROSTER** uses the selected army (or the first friendly army in the selected province when the selected army is elsewhere); the roster button appears when the selected province contains one of your armies.
- **Hostile armies and defense:** hostile armies are visible on the map; an AI attack on a player settlement produces the **DEFENSE OF** prompt during the End Turn sequence (section 6).

## 5. Field battles

- **Trigger:** with an army selected, click a tile held by a **hostile army** within reach. If that tile is the enemy's settlement tile, the click is a province attack instead of a field battle.
- **Pre-battle choice:** the modal is titled **FIELD BATTLE IN <province>** and shows both armies, their strengths, generals/portraits and the river line when the province has a river. Keys: **F** Fight Battle, **A** Auto-Resolve, **Esc** Cancel. There are no BOMBARD/BESIEGE options in a field battle.
- **Fought field battle:** `fight_player_field_battle` starts a 3D battle on the tile where the enemy army stands. The player commands the attacking side; the defender is the enemy army. The battlefield uses `campaign_battle_site_tile` at that tile; a river province adds the river band and the river rule for the defending side (one extra defender company and +4 starting morale).
- **Auto-resolve:** `resolve_field_battle` uses the deterministic campaign formula with the generals' effective Command; it never launches the 3D battle.
- **Result:** `apply_field_battle_result` applies the survival fractions. A winning attacker destroys the defending army and takes its tile; a losing attacker keeps its survivors on its own tile. **The province owner never changes in a field battle** — only the armies and their tile positions change.
- **Scope:** one army against one army. Other armies in the province — even on adjacent tiles — do not join. The AI never attacks field armies, so field battles are player-initiated only; there is no field defensive prompt yet.

## 6. Province attacks and defensive battles

- **Province attack (player attacker):** with an army selected, click an enemy **settlement tile** within reach (or click a hostile army standing on that settlement tile). The modal is **BATTLE FOR <province>**, or **SIEGE OF <province>** when Walls are above 0, with the usual **STORM / FIGHT**, **AUTO-RESOLVE**, **BOMBARD WALLS** (B), **BESIEGE** (S) and **CANCEL** (Esc) choices.
- **Defenders at the settlement:** the defender is the province owner's army **standing on the settlement tile**, plus the province garrison, Walls defenders and the river company/bonus when the province has a river. An owner army on another tile of the province, a hostile army elsewhere, or a third party does not join the defense.
- **Fought province attack:** `fight_player_battle` fights on the settlement tile (`campaign_battle_site_tile`). **Auto-resolve:** `resolve_province_attack_tile`. **Result:** `apply_province_battle_result_tile`; a win captures the province and moves the attacking army onto the settlement tile, a loss leaves the owner in place.
- **Defensive battles (AI attacker, player defender):** the first defensive slice covers **settlement defense only**.
  1. During the AI phase, an AI attack on a player-owned settlement is **queued** in `World.pending_defenses` instead of resolving immediately.
  2. After the AI phase on End Turn, `run_defense_phase` presents **DEFENSE OF <province>** for each pending attack in order. It lists the enemy attacker, the defending army (or garrison), strengths, generals/portraits and the river line when the province has a river.
  3. The prompt offers **FIGHT BATTLE** (F) and **AUTO-RESOLVE** (A); there is no cancel.
  4. **Fought defense:** `fight_defense_battle` launches the 3D battle with the **player as the defending side** — the settlement's owner army on the settlement tile, garrison, Walls companies and river company as the player's companies, against the enemy army. `apply_defense_battle_result` applies the outcome to the campaign.
  5. **Auto-resolve:** `resolve_province_attack_tile` resolves the AI attack with the campaign formula.
  6. If the defense is lost, the province falls, the enemy army moves onto the settlement tile, any defending army on the tile is destroyed and the garrison is reduced to a survivor fraction (at least 1); if it holds, the province and defenders remain with losses applied. Multiple pending defenses are processed in order and the queue is cleared after the phase.
- **What is not in this slice:** AI attacks on player **field** armies, field defensive prompts and multi-army battles. AI attacks target settlements only; if the AI is not attacking a settlement it does not attack field armies.

## 7. AI, turn flow and pending defenses

- **Targeting:** each AI army finds the nearest reachable enemy **settlement** by tile path. It attacks when the path fits its remaining movement and its strength × 10 is at least the settlement's defense × 7; otherwise it advances along the path toward the settlement (stopping before an enemy settlement tile). It never targets field armies.
- **AI vs AI:** attacks between AI powers auto-resolve immediately.
- **AI vs the player:** in the client, AI attacks on a player settlement are queued (`run_ai_turn(world, true)`) and resolved through `run_defense_phase` prompts before `end_turn` collects income and resets movement. In the headless `play_turn` / `run_ai_turn(world)` path, AI attacks on the player are auto-resolved with no prompt.
- **Multiple defenses:** all pending attacks for the turn are processed in order; the prompt appears for each one that is still valid. Pending defenses are transient and are not stored in saves.
- **AI field battles:** not implemented. The AI never attacks field armies; player field battles are player-initiated only.
- **Other AI actions:** AI powers still Muster at the capital, may raise a second army when wealthy and start one province project per turn; those rules are unchanged from the earlier AI slice.

## 8. Sieges and legacy province checks

- **Bombardment and persistent sieges** are still available from the province-attack modal when Walls > 0, but they still use the **legacy province-adjacency and `moves_left` checks**, not the tile movement budget and not tile positions.
- `bombard_walls`, `begin_siege` and `advance_sieges` still work on `Army.province`/`are_adjacent` and old `moves_left`. They are **not fully tile-integrated**: a tile-positioned army can be adjacent in province terms while not respecting tile movement, and the siege surrender path can change ownership outside a settlement-tile attack.
- Treat the legacy siege/bombard rules as a compatibility layer until a later batch moves them onto tiles; tile movement, field battles and defensive battles do not depend on those legacy checks.

## 9. Saves

- **Format:** the save stays **`ITALIAN_WARS_SAVE 8`**. Army lines append optional tile and movement fields (`tile_x`, `tile_z`, `movement`) after the existing siege target.
- **Older saves:** v1–v7 saves lack those fields; each army loads at its saved province's settlement tile (or the nearest free tile in that province) with full movement points. The WIP best-effort save policy is unchanged.
- **Not saved:** `pending_defenses` (a transient End Turn queue) and the derived battle site (computed when a battle starts). Province ownership, armies, tile positions and movement are saved; static map/river data is rebuilt from the scenario.

## 10. Verification and screenshots

Verification for v1.24.0 is complete: **C++ tests 3/3**, **tool tests 10/10**, GUI self-test OK, and manual 1600×900 checks of tile movement (moves 12 → 2), AI tile movement across turns, the defensive prompt (FIGHT/AUTO), fought defensive battle launch and auto-resolved defense leading to the DEFEAT of Lombardy to Venice; no runtime errors were seen. New headless tests cover tile initial positions and movement points, raising a second army on a free capital tile with Muster, tile movement costing movement, and a field battle preserving the province owner; the previous river/site tests remain.

Screenshots:

- [tile-campaign.png](screenshots/tile-campaign.png) — the Royal Army has marched; the province panel shows `moves 2`.
- [tile-armies.png](screenshots/tile-armies.png) — armies of several powers on campaign tiles.
- [defensive-prompt.png](screenshots/defensive-prompt.png) — the **DEFENSE OF LOMBARDY** prompt with FIGHT BATTLE / AUTO-RESOLVE.
- [defensive-battle.png](screenshots/defensive-battle.png) — a fought defense of Lombardy (the player commands the defending side).
- [defensive-defeat.png](screenshots/defensive-defeat.png) — the DEFEAT screen after Lombardy falls to Venice.

## 11. Current limits and next steps

- **One army per tile, several per province:** no same-tile stacking; armies on other tiles of the province do not join a battle; no multi-army battles; no merging or reorganisation of armies.
- **Defensive battles are settlement-only:** the player gets a DEFENSE OF prompt only when the AI attacks a player-owned **settlement**; AI attacks on field armies and field defensive prompts are not implemented.
- **AI is settlement-focused:** AI armies target enemy settlements only and never attack field armies; AI-vs-AI attacks auto-resolve, and AI attacks on a player settlement go through the player's DEFENSE OF prompt. The AI does not initiate field battles or fought battles of its own.
- **Province ownership is still province-level:** taking the settlement tile takes the province; standing on enemy land does not. Tile control, forts and tile improvements are not modelled.
- **Sieges/bombardment are legacy:** they still use province adjacency and `moves_left`, not tile movement; the siege surrender path is the one ownership change outside a settlement-tile attack.
- **Movement is flat:** 12 points per season, BFS over 4-neighbour land tiles, one point per step; no roads, terrain costs, zone of control or naval movement.
- **Battle sites are local:** `campaign_battle_site_tile` samples 64×64 heights within ±10 world units of the battle tile, kept on that tile's province land and normalised to 1.15–3.10. That is not a whole-province heightfield, and there are no towns/fortifications on the battlefield yet.
- **Next:** field defensive battles (AI attacks on player field armies with the same DEFENSE OF flow), multi-army battles, tile-aware sieges/bombardment, and AI field attacks. See [RIVERS.md](RIVERS.md) for the river rules that apply on these tiles and [ROADMAP.md](ROADMAP.md).

## 12. Index

| Section | Link |
|---|---|
| The tile model | [1](#1-the-tile-model) |
| Armies, tiles and provinces | [2](#2-armies-tiles-and-provinces) |
| Movement | [3](#3-movement) |
| Selection and the interface | [4](#4-selection-and-the-interface) |
| Field battles | [5](#5-field-battles) |
| Province attacks and defensive battles | [6](#6-province-attacks-and-defensive-battles) |
| AI, turn flow and pending defenses | [7](#7-ai-turn-flow-and-pending-defenses) |
| Sieges and legacy checks | [8](#8-sieges-and-legacy-province-checks) |
| Saves | [9](#9-saves) |
| Verification and screenshots | [10](#10-verification-and-screenshots) |
| Limits/next steps | [11](#11-current-limits-and-next-steps) |
