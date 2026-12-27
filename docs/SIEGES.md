# Sieges

The Italian Wars has a two-slice siege system: **bombardment** (a one-season action) and **persistent siege investment** (a standing army that presses the province each season until it surrenders or is relieved). **v1.26.0 makes siege and bombardment tile-aware:** an army can bombard or invest only from a tile **four-neighbour adjacent** to the target province's settlement tile (`army_adjacent_to_settlement`). The old province-adjacency rule is gone. Walls, starvation, surrender, the `Siege: <province>` panel line and the save field remain. **v1.27.0 adds AI siege use:** an AI army adjacent to a walled enemy settlement it is not strong enough to assault invests it only when no blocking owner defender is present, or it can beat that defender once the Walls fall; otherwise it stops/waits. The AI still never bombards.

## Tile adjacency and modal

- `army_adjacent_to_settlement(world, army, province)` is true when `abs(army.tile_x - settlement_tile_x) + abs(army.tile_z - settlement_tile_z) == 1`. This is **tile adjacency, not province adjacency**: the army may stand on a neighbouring tile of the target province or on a tile of another province that borders the settlement.
- Clicking an enemy settlement tile within the army's movement range still opens the province-attack modal. The army may be several tiles from the settlement and still assault it.
- **FIGHT BATTLE / STORM / FIGHT (F)** and **AUTO-RESOLVE (A)**, plus **CANCEL (Esc)**, work from any in-range tile.
- **BOMBARD WALLS (B)** and **BESIEGE (S)** are offered only when the attacking army is tile-adjacent to the target settlement and the target has Walls > 0 (`can_bombard_target` checks `army_adjacent_to_settlement`). The dialog is titled **SIEGE OF <province>** only in that case; otherwise a walled target opens **BATTLE FOR <province>** without B/S. A province with no Walls never offers B/S.
- `bombard_walls` and `begin_siege` enforce the same requirements: target enemy-owned, army tile-adjacent, Walls > 0, and movement left. A missing tile adjacency returns "That army is not adjacent to the settlement." Both actions spend the attacking army's **remaining movement** (`movement = 0`, legacy `moves_left = 0`) and leave it on its tile.

## Pre-battle dialog

Against a tile-adjacent walled settlement the dialog is titled **SIEGE OF <province>** and shows:

- **STORM / FIGHT** (F) or **AUTO-RESOLVE** (A): resolve the assault as before. Walls still add +2 defence per level and extra defender companies (one company = 10 men) in a 3D battle.
- **BOMBARD WALLS** (B): spend the army's remaining movement to lower the target's Walls by one immediately; the army stays on its tile. No fight, capture or move.
- **BESIEGE** (S): spend the army's remaining movement to begin a persistent siege; the army stays on its adjacent tile and is marked `Siege: <province>` in the province panel.
- **CANCEL** (Esc).

A walled settlement that is not tile-adjacent to the attacking army opens **BATTLE FOR <province>** with F/A/Cancel but no B/S. A province with no Walls has no bombard/besiege options.

## Persistent siege

A besieging army remains on its tile and must stay tile-adjacent to the target settlement. At the end of each turn (`advance_sieges` runs in `end_turn`, before movement is reset):

1. If the target changed owner (it is now owned by the besieging faction), or the army has died, or the army is no longer tile-adjacent to the settlement, the investment ends. Moving or assaulting through `order_army_move_to_tile` also clears that army's own `siege_target`.
2. If the target has Walls, its Walls level drops by one and an event is logged. It does not also starve the garrison that turn.
3. If the Walls are already 0, the garrison drops by one (starvation) and an event is logged.
4. If Walls are 0, the garrison is 0, and **no army of the province's owner is anywhere in the province** (`find_army_in_province`, still a legacy province-level lookup; the owner's army does not have to stand on the settlement tile to block surrender), the province **surrenders**: its owner becomes the besieger, its garrison is set to 1, the besieging army is moved onto the settlement tile with `place_army_on_tile`, its movement is set to 0, the siege target is cleared, faction totals are refreshed and an event is logged. A defending army anywhere in the province keeps the province from surrendering even at garrison 0; storm it or defeat it.
5. If the besieging army is attacked and destroyed, or marches away or assaults something else, its investment ends. An army that makes a field or province attack (fought or auto-resolved) clears its own investment; a defender attacked in the field keeps its own siege if it survives. There is no bespoke relief-battle rule: an ordinary field attack on the besieging army can break the siege (AI field attacks may target a besieging army). AI relief is opportunistic, not a dedicated relief AI.

Starting a siege does not reduce Walls immediately; the first progress happens at the next End Turn. Bombardment remains available to the same tile-adjacent army while its siege is running and can speed the breach, but any order that moves or assaults ends that army's investment.

## AI siege use (v1.27.0)

The AI uses the same investment path as the player, but only in a cautious case, and only when the siege can finish. It still chooses the nearest reachable enemy settlement or enemy field army by tile path. When the chosen target is a **settlement**:

- If the AI army is already adjacent (path steps == 1), is **not strong enough to assault** (`army.strength*10 < defense*7`), the target has Walls > 0, and the army is not already investing that target, `run_ai_turn` considers `begin_siege` instead of simply stopping, subject to the blocking-defender check below.
- **Blocking-defender check:** if an army of the settlement's owner stands on the settlement tile, the AI computes `defense_after_walls = defense_strength_at_tile - walls_bonus` and invests only if `army.strength*10 >= defense_after_walls*7`. If the blocking owner defender is too strong even with the Walls gone, it does **not** begin the siege and instead stops or waits. With no blocking defender, or a defender it can beat once the Walls fall, it invests and can finish (surrender or a later assault). When it invests, this spends the army's remaining movement (`movement = 0`, legacy `moves_left = 0`), sets `siege_target`, and pushes the "... has invested ..." event to `last_events`; the End Turn toast is the player's warning. It can still get stuck adjacent to a too-strong defended settlement without investing; that is the pre-existing cautious-AI behavior, not an active siege.
- If it is already investing that target and still not strong enough, it waits. If the target has no Walls, it still waits or stops when not strong enough. If it is strong enough, it attacks directly as before: a province attack, with a player **DEFENSE OF** prompt for a player target or auto-resolve for AI-vs-AI. The AI still never calls `bombard_walls`.
- AI powers may also invest other AI settlements; an AI-vs-AI siege can progress to surrender. A player settlement under siege gets **no DEFENSE OF prompt for the investment itself**; only a later assault, if the AI becomes strong enough, queues `DEFENSE OF <province>`.
- **End Turn warning:** the toast explicitly prefers the latest siege event (`" invested "`, `" surrendered "` or `" siege of "`) in `last_events` over ordinary construction/character events, and appends it to a defense summary when both occur, so an AI investment or surrender warning is not buried by a later event.
- The player can break an AI investment by an ordinary field attack on the besieging army (or otherwise). There is no dedicated relief battle and no player sortie/sally prompt (the player cannot sally out); the AI does not retreat. A surviving field defender keeps its own siege.

## Limits and notes

- The player can bombard and besiege; from v1.27.0 the AI can invest, but never bombards. AI armies still attack settlements directly when strong enough (auto-resolve, or a player **DEFENSE OF** prompt for the player's settlement) and may invest a walled settlement when adjacent and not strong enough. It does not invest a settlement held by a blocking owner defender it could not beat after the Walls fall, and it can still stop adjacent to such a settlement without an active siege (pre-existing cautious AI). AI field attacks may target a besieging army. AI siege use is the same simple cautious rule, not a dedicated siege AI.
- No multiple-besieger mechanics, shared/combined siege, per-tile fortifications, siege equipment, artillery, ammunition, encirclement markers, or 3D wall/gate assault; no player sortie/sally prompt, AI retreat or dedicated relief-battle rule; Walls and garrison are abstracted. Each army has one siege target, and each province has one settlement tile.
- A province's buildings and base income are unchanged by a siege; only Walls and garrison change. Captured provinces keep their buildings.
- Besieging armies do not consume extra gold or supply, and there is no attrition on the besieger.
- Multi-army battles remain unimplemented; at v1.27.0 fog of war and the fixed-limit generalization remained future work — v1.28.0 adds the fog first slice (see [FOG_OF_WAR.md](FOG_OF_WAR.md)) while the fixed-limit generalization remains future; scripting stays frozen at API 1.

## Saves

Save format **v8** stores each army's `siege_target` as an extra field; v1–v7 saves load with no siege. A saved `siege_target` is validated only after the army's tile has been established, and it is kept only when the army is tile-adjacent to that settlement and the target is still enemy-owned. A save whose siege no longer satisfies tile adjacency or enemy ownership loses the investment on load (best-effort compatibility); the save format is unchanged. Pending defenses are transient and are not saved.

## Verification

Headless tests cover: bombardment and investment on a free tile adjacent to the settlement; spending remaining movement; refusal of bombardment/investment from a non-adjacent tile without spending movement or changing walls/siege state; walls falling each season; the garrison starving once walls are 0; surrender when garrison 0 and no owner army remains in the province; the besieger moving onto the settlement tile; moving away, advancing away and province capture clearing the investment; an army clearing its own investment when it makes a field or province attack (fought or auto-resolved), while a field defender keeps its own siege if it survives; a siege target surviving save/load after tile placement and being dropped when the target became friendly-owned; a v7 save without the field loading with no siege; and the earlier siege tests. **AI siege use:** a non-capital Papal province (owner 2, Walls 2, garrison 2, no defender on the settlement) is invested by an adjacent Venetian army of strength 3; the "invested" event is present, and iterating `run_ai_turn`/`advance_sieges` reaches Venetian ownership within 10 turns (through siege or assault). A defended France-capital case (Walls 2, garrison 7, the French army on the settlement tile, Venice strength 5) asserts the AI does **not** invest (`siege_target == -1`), France keeps the province and the Walls remain 2. C++ tests **3/3**, tool tests **10/10**, GUI self-test passed. Review fixes: prevented doomed defended sieges, bounded the no-defender AI siege success test (10 turns), added the defended no-invest test, and made the siege-event toast priority explicit.

No new visual capture was made for v1.27.0; the v1.26.0 tile-aware bombard/siege dialogue/surrender note and the earlier manual dialog check (SIEGE OF VERONA with BOMBARD WALLS) remain historical, and no new siege screenshot is added. No CI or release link is recorded here.

## Controls

- Pre-battle dialog: F fight, A auto-resolve, B bombard, S besiege (walled target and tile-adjacent army only), Esc cancel.
- Campaign: B/BUILD opens construction (different context; the modal captures B while open).
