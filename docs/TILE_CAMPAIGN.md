# Tile campaign, defensive battles and sieges

v1.24.0 moved the campaign armies from province nodes onto **campaign land tiles**, the classic RTW-style model: **tile > province**. A province is still a region of tiles and a source of ownership, income, buildings and garrison, but armies now stand on individual tiles, several armies (even from different factions) can be in one province on different tiles, and a battle is fought on the tile where it happens. The v1.24.0 batch added the first defensive-battle slice: an AI attack on a settlement owned by the player prompts **DEFENSE OF** with **FIGHT BATTLE** or **AUTO-RESOLVE**. **v1.25.0** added **AI field attacks and field defensive battles**: AI armies target enemy field armies as well as settlements, AI attacks on the player's field army queue a field **DEFENSE OF <player army name>** prompt, and a fought field defense puts the player in command of the defending army. **v1.26.0** makes **bombardment and siege investment tile-aware**: BOMBARD WALLS and BESIEGE require the army's tile to be four-neighbour adjacent to the target settlement tile, not province adjacency. **v1.27.0** adds **AI siege use**: an AI army already adjacent to a walled enemy settlement it is not strong enough to assault invests it, while the AI still never bombards. Field battles and field defenses never change province ownership; province ownership can change through a settlement assault or a tile-aware siege surrender. Save format and scripting API 1 are unchanged.

## Table of contents

1. [The tile model](#1-the-tile-model)
2. [Armies, tiles and provinces](#2-armies-tiles-and-provinces)
3. [Movement](#3-movement)
4. [Selection and the interface](#4-selection-and-the-interface)
5. [Field battles](#5-field-battles)
6. [Province attacks and defensive battles](#6-province-attacks-and-defensive-battles)
7. [AI, turn flow and pending defenses](#7-ai-turn-flow-and-pending-defenses)
8. [Tile-aware sieges and bombardment](#8-tile-aware-sieges-and-bombardment)
9. [Saves](#9-saves)
10. [Verification and screenshots](#10-verification-and-screenshots)
11. [Current limits and next steps](#11-current-limits-and-next-steps)
12. [Index](#12-index)

## 1. The tile model

- **Armies stand on tiles.** Each living army has `tile_x`/`tile_z` on the 160×160 Italian land grid; its `province` field is derived from that tile. A province is a region of many tiles.
- **One army per tile.** No two armies can occupy the same tile. A province can hold several armies — any factions, including hostile ones — as long as they are on different tiles. This replaces the old "one friendly army per province" stack rule.
- **Provinces still matter.** The twelve provinces, four powers, province ownership, income, buildings, garrison and victory conditions remain. Province ownership changes only by attacking the **settlement tile** (the province's seed tile) or through a tile-aware siege surrender (section 8); standing on another tile of an enemy province does not change its owner.
- **Battles happen on tiles.** A player field attack is fought on the enemy army's tile; a field defense is fought on the player army's tile. A province attack and a settlement defense are fought on the settlement tile. The battlefield elevation is sampled from the campaign map around the battle tile (`campaign_battle_site_tile`), not from a generic encounter seed.

## 2. Armies, tiles and provinces

- **Army fields:** `Army.tile_x`/`tile_z` hold the campaign tile; `Army.province` is derived from it (`place_army_on_tile` updates the province and world position). The old `moves_left` field remains for legacy province-adjacency APIs; the tile campaign uses `Army.movement`.
- **Settlement tile:** `settlement_tile_x`/`settlement_tile_z` map a province's settlement seed to its tile. That tile is the province's capital point: attacking it is a province attack, and losing it loses the province. A tile-aware siege surrender can also change ownership (see section 8).
- **Starting armies:** each power starts with one army on a free tile in its capital province (the settlement tile is preferred; a nearby free tile is used if the capital tile is occupied). Each starts with 12 movement points.
- **Muster:** at the capital province, Muster reinforces a non-full friendly army in that province, or — if the capital province has a free tile and the power has fewer than four living armies — raises a new strength-4 army on a free tile there. A new army starts with 0 movement that season. Muster is still capital-only and costs 35 gold.
- **No same-tile stacking:** the move order (`order_army_move_to_tile`) refuses a tile held by another friendly army; in the UI, clicking another friendly army selects it instead. A hostile army tile (field battle) or an enemy settlement tile (province attack) is attacked rather than occupied. Two armies cannot share a tile.

## 3. Movement

- **Budget:** each army gets **12 movement points per season** (`kArmyMovementPoints`), reset on End Turn.
- **Pathing:** movement uses a BFS over four-neighbour land tiles (`tile_path`), one movement point per tile step. The path may not pass through tiles occupied by another army; the destination may be occupied only when it is being attacked. An army cannot enter sea tiles, and a march may not route through an enemy settlement tile (entering one is an attack); only the destination may be an enemy settlement.
- **Range:** a destination is reachable if the shortest path needs no more than the army's remaining movement. Out-of-range clicks show "That tile is out of reach this season." and do not move the army. A tile held by another of your armies is not a move destination: clicking it switches selection (section 4).
- **Enemy land:** an army may enter an enemy-owned **non-settlement** tile; tile ownership does not exist, so province ownership stays with the owner. Enemy armies on other tiles of the same province can coexist with yours. A path may cross enemy-owned land.
- **Costs:** moving to an empty tile spends the path steps from the army's movement. Starting a field battle or a province attack, or bombarding/besieging a tile-adjacent settlement, spends the attacking army's remaining movement. There is no road, terrain or zone-of-control movement cost yet.
- **AI movement:** AI armies use the same tile path and movement points; they target enemy settlements and enemy field armies (section 7).

## 4. Selection and the interface

- **No army selected:** clicking a tile with one of your armies selects that army; clicking any other tile selects the province for the province panel.
- **With an army selected:** clicking the selected army's own tile deselects it; clicking another of your armies' tiles switches selection; clicking a reachable empty or enemy-owned non-settlement tile moves there; clicking a hostile army's tile opens a **field battle** prompt; clicking an enemy settlement tile opens a **province attack** prompt.
- **Province panel:** prefers the selected army over other armies in the province. The selected-army line shows strength and remaining movement points (`Selected: The Royal Army - 9 | moves 2`); with no army selected, the army line still shows strength and movement (`Army: The Royal Army - 9 | moves 12`). The **Select Army** button chooses an army in the province.
- **Army Roster:** `R` or **ARMY ROSTER** uses the selected army (or the first friendly army in the selected province when the selected army is elsewhere); the roster button appears when the selected province contains one of your armies.
- **Hostile armies and defense:** hostile armies are visible on the map; an AI attack on a player settlement or field army produces a **DEFENSE OF** prompt during the End Turn sequence (section 6): `DEFENSE OF <province>` for a settlement and `DEFENSE OF <player army name>` for a field defense.

## 5. Field battles

- **Trigger:** with an army selected, click a tile held by a **hostile army** within reach. If that tile is the enemy's settlement tile, the click is a province attack instead of a field battle.
- **Pre-battle choice:** the modal is titled **FIELD BATTLE IN <province>** and shows both armies, their strengths, generals/portraits and the river line when the province has a river. Keys: **F** Fight Battle, **A** Auto-Resolve, **Esc** Cancel. There are no BOMBARD/BESIEGE options in a field battle.
- **Fought field battle:** `fight_player_field_battle` starts a 3D battle on the tile where the enemy army stands. The player commands the attacking side; the defender is the enemy army. The battlefield uses `campaign_battle_site_tile` at that tile; a river province adds the river band and the river rule for the defending side (one extra defender company and +4 starting morale).
- **Auto-resolve:** `resolve_field_battle` uses the deterministic campaign formula with the generals' effective Command; it never launches the 3D battle.
- **Result:** `apply_field_battle_result` applies the survival fractions. A winning attacker destroys the defending army and takes its tile; a losing attacker keeps its survivors on its own tile. **The province owner never changes in a field battle** — only the armies and their tile positions change.
- **Scope:** one army against one army. Other armies in the province — even on adjacent tiles — do not join. Player field battles are initiated by clicking a hostile army tile; AI attacks on the player's field army are handled as field defenses (section 6), and AI-vs-AI field attacks auto-resolve. A field defense that the player fights is also a 3D field battle, but the player commands the defending side.

## 6. Province attacks and defensive battles

- **Province attack (player attacker):** with an army selected, click an enemy **settlement tile** within reach (or click a hostile army standing on that settlement tile). The modal is **BATTLE FOR <province>**, or **SIEGE OF <province>** when Walls are above 0 **and** the army's tile is four-neighbour adjacent to the settlement, with the usual **STORM / FIGHT**, **AUTO-RESOLVE**, **BOMBARD WALLS** (B), **BESIEGE** (S) and **CANCEL** (Esc) choices. FIGHT/AUTO still work from any in-range tile; B/S and the SIEGE OF title require the tile adjacency (section 8).
- **Defenders at the settlement:** the defender is the province owner's army **standing on the settlement tile**, plus the province garrison, Walls defenders and the river company/bonus when the province has a river. An owner army on another tile of the province, a hostile army elsewhere, or a third party does not join the defense.
- **Fought province attack:** `fight_player_battle` fights on the settlement tile (`campaign_battle_site_tile`). **Auto-resolve:** `resolve_province_attack_tile`. **Result:** `apply_province_battle_result_tile`; a win captures the province and moves the attacking army onto the settlement tile, a loss leaves the owner in place.
- **Defensive battles (AI attacker, player defender; settlement v1.24.0, field v1.25.0):** there are two forms, and both are queued and resolved after the AI phase.
- **Settlement defense (v1.24.0):**
  1. During the AI phase, an AI attack on a player-owned settlement is queued in `World.pending_defenses` instead of resolving immediately.
  2. After the AI phase on End Turn, `run_defense_phase` presents **DEFENSE OF <province>** for each pending attack in order. It lists the enemy attacker, the defending army (or garrison), strengths, generals/portraits and the settlement river line when the province has a river.
  3. The prompt offers **FIGHT BATTLE** (F) and **AUTO-RESOLVE** (A); there is no cancel.
  4. **Fought defense:** `fight_defense_battle` launches the 3D battle with the **player as the defending side** — the settlement's owner army on the settlement tile, garrison, Walls companies and river company as the player's companies, against the enemy army. `apply_defense_battle_result` applies the outcome to the campaign.
  5. **Auto-resolve:** `resolve_province_attack_tile` resolves the AI attack with the campaign formula.
  6. If the defense is lost, the province falls, the enemy army moves onto the settlement tile, any defending army on the tile is destroyed and the garrison is reduced to a survivor fraction (at least 1); if it holds, the province and defenders remain with losses applied.
- **Field defense (v1.25.0):**
  1. During the AI phase, an AI attack on a player field army is queued as a `PendingDefense` with `field = true` and `defender_army` set to the player army. Its `province`, `tile_x` and `tile_z` are the player army's province and tile.
  2. After the AI phase, `run_defense_phase` presents **DEFENSE OF <player army name>** for that pending attack. The settlement defense keeps `DEFENSE OF <province>`. The field prompt shows the enemy attacker against the player army and general, a field-specific description and the field river line (`River <name>: +1 defender company and +4 morale in a fought battle`; no +1 auto-resolve claim).
  3. The prompt offers **FIGHT BATTLE** (F) and **AUTO-RESOLVE** (A); there is no cancel.
  4. **Fought defense:** `fight_field_defense_battle` launches the 3D battle with the **player commanding the defending army**. The player's side is the attacked army with its companies, Command, traits and ancillaries, plus the river company and +4 starting morale on a river province; the AI army is the enemy side. The site is `campaign_battle_site_tile` at the player's tile, and the 3D battle top bar reads `FIELD DEFENSE IN <province>`. The result is applied with `apply_field_battle_result(world, AI attacker, player defender, !player_won, Enemy survival, Player survival)`.
  5. **Auto-resolve:** `resolve_field_battle(world, AI attacker, player defender)` resolves it; field auto-resolve gets no river +1 defence.
  6. **Outcome:** if the defense is lost, the player army is destroyed and the AI army takes its tile; if it holds, the AI attacker is repelled and the player army keeps its tile with losses. **Field battles and field defenses never change province ownership.**
- **Mixed queue:** field and settlement defenses are processed in the same queued order; the queue is cleared after the phase. The AI still never attacks a player army standing on a settlement tile as a field battle — it reaches it through the settlement target and province-attack flow.
- **What is not in this slice:** multi-army battles and other armies joining a defense. AI-vs-AI field attacks auto-resolve and never create a prompt. Tile-aware sieges and bombardment are covered in section 8.

## 7. AI, turn flow and pending defenses

- **Targeting:** each AI army compares the nearest reachable enemy **settlement** and the nearest reachable enemy **field army** (any enemy faction, not only the player) by tile path and picks the shorter path; a settlement wins a tie. Armies standing on a settlement tile are excluded as field targets — those are reached through the settlement target and the province-attack flow. A field attack is made when the path fits the AI's remaining movement and `strength × 10 >= target army strength × 9`; settlement attacks keep `strength × 10 >= settlement defense × 7`. If it cannot attack, the AI advances toward the chosen target and stops before the target tile; march paths avoid enemy settlement transit.
- **AI siege investment (v1.27.0):** when the chosen target is a settlement, the army is already adjacent (path steps == 1), it is **not strong enough to assault** (`strength × 10 < defense × 7`), the target has Walls > 0 and it is not already investing that target, `run_ai_turn` calls `begin_siege` instead of simply stopping. This spends its remaining movement (`movement = 0`, legacy `moves_left = 0`), sets `siege_target` and pushes the "... has invested ..." event to `last_events` for the End Turn toast. An army already investing that target waits; a target with no Walls still means waiting/stopping when the army is not strong enough. If strong enough, it attacks directly as before (AI-vs-AI auto-resolves; a player target queues a defense). The AI never calls `bombard_walls`.
- **AI siege prompts:** a player settlement under siege gets **no `DEFENSE OF` prompt for the investment itself**. Only a later assault, if the AI becomes strong enough, queues `DEFENSE OF <province>`. The End Turn toast/event is the warning for the investment. AI-vs-AI sieges can progress to surrender.
- **AI vs AI:** attacks between AI powers auto-resolve immediately, whether settlement or field.
- **AI vs the player:** in the client, AI attacks on a player settlement or field army are queued (`run_ai_turn(world, true)`) and resolved through `run_defense_phase` prompts before `end_turn` collects income and resets movement. In the headless `play_turn` / `run_ai_turn(world)` path, those attacks are auto-resolved with no prompt.
- **Multiple defenses:** all pending attacks for the turn — field and settlement — are processed in order; the prompt appears for each one that is still valid. Pending defenses are transient and are not stored in saves.
- **No prompt for AI-vs-AI:** an AI-on-AI field battle or settlement attack is resolved by auto-resolve; only attacks on the player produce a DEFENSE OF prompt.
- **Other AI actions:** AI powers still Muster at the capital, may raise a second army when wealthy and start one province project per turn; those rules are unchanged from the earlier AI slice.
- **Sieges and AI:** the AI can invest a walled settlement when adjacent and not strong enough (v1.27.0), never bombards, and still attacks settlements directly when strong enough (auto-resolve, or a player `DEFENSE OF` prompt). Its field attacks may target a besieging army; the player can break an AI siege by an ordinary field attack on the besieger (or otherwise). There is no dedicated relief battle, player sortie/sally prompt or AI retreat. See section 8 for the tile-aware siege rules.

## 8. Tile-aware sieges and bombardment

- **Tile adjacency, not province adjacency:** `bombard_walls` and `begin_siege` require the army's tile to be **four-neighbour adjacent** to the target province's settlement tile (`army_adjacent_to_settlement`), and both require an enemy-owned target. The army may be on a neighbouring tile of the target province or on a tile of another province that borders the settlement; merely being in an adjacent province is no longer enough.
- **Cost and effect:** both actions spend the army's **remaining movement** (`movement = 0`, legacy `moves_left = 0`) and leave it on its tile. BOMBARD WALLS lowers Walls by one with no fight, capture or move; BESIEGE sets `siege_target` and marks the panel `Siege: <province>`. Both require Walls > 0. A missing tile adjacency returns "That army is not adjacent to the settlement."
- **Modal:** clicking an enemy settlement within movement opens the modal and FIGHT/AUTO work from any in-range tile. `can_bombard_target` checks tile adjacency, so BOMBARD WALLS/BESIEGE (and the **SIEGE OF <province>** title) appear only when the army is tile-adjacent to a walled settlement; otherwise the modal is **BATTLE FOR <province>** without B/S. A settlement with no Walls never offers B/S.
- **Per End Turn (`advance_sieges`, before movement reset):** an investment is cleared if the target changed owner (it is now owned by the besieger), or the army is dead or no longer tile-adjacent; moving or assaulting through `order_army_move_to_tile` clears that army's own `siege_target`. An army that makes a field or province attack (fought or auto-resolved) also clears its own investment; a defender attacked in the field keeps its own siege if it survives. Otherwise: Walls drop by 1 (no starvation that turn while Walls > 0); once Walls are 0, the garrison drops by 1; the province surrenders when Walls are 0, garrison is 0 and **no army of the province owner is anywhere in the province** (`find_army_in_province`, still a province-level lookup; an owner army on another tile still blocks surrender). Surrender changes owner, sets garrison to 1, moves the besieger onto the settlement tile via `place_army_on_tile`, sets its movement to 0, clears the siege and refreshes totals/events.
- **Relief and AI:** there is no bespoke relief battle or player sortie/sally prompt (the player cannot sally out), and the AI does not retreat; an ordinary field attack on the besieging army can end the investment (AI field attacks can target it). From v1.27.0 the AI can invest a walled settlement when already adjacent and not strong enough, but never bombards; a strong enough AI still attacks settlements directly through auto-resolve or the player's `DEFENSE OF` prompt. A player settlement under siege gets no `DEFENSE OF` prompt for the investment itself; only a later assault can prompt. AI-vs-AI sieges can surrender. The End Turn event is the warning.
- **Limits:** AI siege use is the simple cautious adjacency case, not a dedicated siege AI. No multiple-besieger mechanics, relief battles, player sortie/sally prompts, AI retreats, AI siege engines, artillery or per-tile fortifications; one army's siege state and one settlement tile per province; multi-army battles remain unimplemented; fog of war and the fixed-limit generalization remain future work; scripting stays frozen at API 1. See [SIEGES.md](SIEGES.md) for the full siege rules.

## 9. Saves

- **Format:** the save stays **`ITALIAN_WARS_SAVE 8`**. Army lines append optional tile and movement fields (`tile_x`, `tile_z`, `movement`) after the existing siege target.
- **Older saves:** v1–v7 saves lack those fields; each army loads at its saved province's settlement tile (or the nearest free tile in that province) with full movement points. The WIP best-effort save policy is unchanged.
- **Siege validation:** `siege_target` is still saved, but on load it is validated only after the army's tile has been established and kept only if the army is tile-adjacent to that settlement and the target is still enemy-owned. A save whose siege no longer satisfies tile adjacency or enemy ownership loses the investment (best-effort); the save format is unchanged by v1.26.0 and v1.27.0.
- **Not saved:** `pending_defenses` (field and settlement defenses; a transient End Turn queue carrying `field`/`defender_army` for field cases) and the derived battle site (computed when a battle starts). The save format is unchanged by v1.25.0, v1.26.0 and v1.27.0. Province ownership, armies, tile positions, movement and valid siege targets are saved; static map/river data is rebuilt from the scenario.

## 10. Verification and screenshots

Verification for **v1.27.0** passed: **C++ tests 3/3**, **tool tests 10/10**, GUI self-test OK. The new headless test places Venice's army adjacent to France's capital (Walls 2, garrison 7, strength 5), where it is not strong enough to assault; `run_ai_turn(world, true)` leaves it investing (`siege_target == target`) rather than attacking or queueing a defense; `advance_sieges` removes one Walls level and France keeps the province. Prior tile-siege tests remain (adjacency, movement spend, refusal, attack/defender clearing and save validation). No new visual capture was made in v1.27.0; no new screenshot was added.

Verification for **v1.26.0** passed: **C++ tests 3/3**, **tool tests 10/10**, GUI self-test OK. The bombard and siege tests place each army on a free tile adjacent to its target settlement and check movement costs; a new test refuses bombardment and investment from a non-adjacent tile without spending movement or changing Walls/siege state; siege save/load works after tile placement; moving away, advancing away and province-capture clearing are preserved. Review tests also cover the attacker clearing its own siege on a field or province attack, a field defender keeping its own siege if it survives, and a saved target that is now owned by the besieging faction being dropped. No new visual capture of the tile-aware bombard/siege dialog or surrender was made in v1.26.0; earlier siege-dialog notes are historical, and no new siege screenshot was added. The v1.26.0 batch changes no screenshot.

Verification for **v1.25.0** passed: **C++ tests 3/3**, **tool tests 10/10**, GUI self-test OK. The new headless test places a player army on a field tile near Venice, runs `run_ai_turn(world, true)`, asserts a field defense is queued with the player army as defender, then auto-resolves it and asserts the player army is destroyed, the AI takes its tile and the province owner is unchanged. No new visual capture of the field-defense prompt was made in v1.25.0; the v1.24.0 settlement `DEFENSE OF` prompt, fought settlement defense and auto-resolved defeat screenshots remain the visual record, and the field prompt reuses that modal. The fought field-defense path has no new visual record either. The earlier river/site tests remain.

Verification for v1.24.0 is recorded here: **C++ tests 3/3**, **tool tests 10/10**, GUI self-test OK, and manual 1600×900 checks of tile movement (moves 12 → 2), AI tile movement across turns, the settlement defensive prompt (FIGHT/AUTO), fought defensive battle launch and auto-resolved defense leading to the DEFEAT of Lombardy to Venice; no runtime errors were seen. New headless tests at v1.24.0 cover tile initial positions and movement points, raising a second army on a free capital tile with Muster, tile movement costing movement, and a field battle preserving the province owner; the previous river/site tests remain.

Screenshots (v1.24.0 settlement visuals; unchanged in v1.25.0, v1.26.0 and v1.27.0):

- [tile-campaign.png](screenshots/tile-campaign.png) — the Royal Army has marched; the province panel shows `moves 2`.
- [tile-armies.png](screenshots/tile-armies.png) — armies of several powers on campaign tiles.
- [defensive-prompt.png](screenshots/defensive-prompt.png) — the settlement **DEFENSE OF LOMBARDY** prompt with FIGHT BATTLE / AUTO-RESOLVE.
- [defensive-battle.png](screenshots/defensive-battle.png) — a fought settlement defense of Lombardy (the player commands the defending side).
- [defensive-defeat.png](screenshots/defensive-defeat.png) — the DEFEAT screen after Lombardy falls to Venice.

No new screenshot was captured for the v1.25.0 field-defense prompt (it reuses the **DEFENSE OF** modal), the v1.26.0 tile-aware siege/bombardment dialog or surrender states, or the v1.27.0 AI siege use. Earlier siege-dialog notes are historical; the settlement and tile screenshots above remain the visual record.

## 11. Current limits and next steps

- **One army per tile, several per province:** no same-tile stacking; armies on other tiles of the province do not join a battle; no multi-army battles; no merging or reorganisation of armies.
- **Defensive battles are single-army:** the player gets a DEFENSE OF prompt for an AI attack on a settlement or a field army, but other armies in the province do not join. AI attacks on a player army standing on a settlement tile go through the settlement/province flow, not a field battle.
- **AI targeting is heuristic:** AI armies choose between the nearest reachable enemy settlement and nearest reachable enemy field army by tile path (settlement wins ties), with `strength × 10 >= target army strength × 9` for field attacks and `strength × 10 >= settlement defense × 7` for settlements; they advance toward the target when they cannot attack, and march paths avoid enemy settlement transit. When adjacent to a walled settlement they cannot assault, they invest it (v1.27.0); AI siege use is part of this same simple heuristic. AI-vs-AI attacks auto-resolve, and attacks on the player go through the DEFENSE OF prompt; an AI investment itself produces no prompt. There is no diplomacy/alliance system.
- **Province ownership is still province-level:** taking the settlement tile takes the province (or a tile-aware siege surrender, section 8); standing on enemy land does not. Tile control, forts and tile improvements are not modelled.
- **Sieges are tile-aware but abstract:** BOMBARD WALLS/BESIEGE require a tile four-neighbour adjacent to the settlement and spend remaining movement; FIGHT/AUTO still work from range. The AI can invest when adjacent and not strong enough (v1.27.0) but never bombards; there are no multiple-besieger mechanics, relief battles, player sortie/sally prompts, AI retreats, AI siege engines, artillery or per-tile fortifications; one army's siege state and one settlement tile per province. Each End Turn reduces Walls then starves the garrison, and an owner army anywhere in the province blocks surrender. A saved `siege_target` is kept only if tile-adjacent and still enemy-owned on load.
- **Movement is flat:** 12 points per season, BFS over 4-neighbour land tiles, one point per step; no roads, terrain costs, zone of control or naval movement.
- **Battle sites are local:** `campaign_battle_site_tile` samples 64×64 heights within ±10 world units of the battle tile, kept on that tile's province land and normalised to 1.15–3.10. That is not a whole-province heightfield, and there are no towns/fortifications on the battlefield yet.
- **Next:** multi-army battles, relief battles and multiple-besieger mechanics, dedicated siege/relief AI, and AI/diplomacy improvements. See [RIVERS.md](RIVERS.md) for the river rules that apply on these tiles and [ROADMAP.md](ROADMAP.md).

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
| Tile-aware sieges and bombardment | [8](#8-tile-aware-sieges-and-bombardment) |
| Saves | [9](#9-saves) |
| Verification and screenshots | [10](#10-verification-and-screenshots) |
| Limits/next steps | [11](#11-current-limits-and-next-steps) |
