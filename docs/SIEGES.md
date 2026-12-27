# Sieges

The Italian Wars has a two-slice siege system: **bombardment** (a one-season action) and **persistent siege investment** (a standing army that presses the province each season until it surrenders or is relieved). **v1.26.0 makes siege and bombardment tile-aware:** an army can bombard or invest only from a tile **four-neighbour adjacent** to the target province's settlement tile (`army_adjacent_to_settlement`). The old province-adjacency rule is gone. Walls, starvation, surrender, the `Siege: <province>` panel line and the save field remain.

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
5. If the besieging army is attacked and destroyed, or marches away or assaults something else, its investment ends. There is no bespoke relief-battle rule: an ordinary field attack on the besieging army can break the siege (under v1.25.0's AI field targeting an AI army may also attack a besieging army). AI relief is opportunistic, not a dedicated relief AI.

Starting a siege does not reduce Walls immediately; the first progress happens at the next End Turn. Bombardment remains available to the same tile-adjacent army while its siege is running and can speed the breach, but any order that moves or assaults ends that army's investment.

## Limits and notes

- The player can bombard and besiege; AI powers do not bombard or start persistent sieges. AI armies still attack settlements directly (auto-resolve, or a player **DEFENSE OF** prompt for the player's settlement), and AI field attacks may target a besieging army.
- No multiple-besieger mechanics, shared/combined siege, per-tile fortifications, siege equipment, artillery, ammunition, encirclement markers, or 3D wall/gate assault; Walls and garrison are abstracted. Each army has one siege target, and each province has one settlement tile.
- A province's buildings and base income are unchanged by a siege; only Walls and garrison change. Captured provinces keep their buildings.
- Besieging armies do not consume extra gold or supply, and there is no attrition on the besieger.
- Multi-army battles remain unimplemented; fog of war and the fixed-limit generalization remain future work; scripting stays frozen at API 1.

## Saves

Save format **v8** stores each army's `siege_target` as an extra field; v1–v7 saves load with no siege. A saved `siege_target` is validated only after the army's tile has been established, and it is kept only when the army is tile-adjacent to that settlement. A save whose siege no longer satisfies tile adjacency loses the investment on load (best-effort compatibility); the save format is unchanged. Pending defenses are transient and are not saved.

## Verification

Headless tests cover: bombardment and investment on a free tile adjacent to the settlement; spending remaining movement; refusal of bombardment/investment from a non-adjacent tile without spending movement or changing walls/siege state; walls falling each season; the garrison starving once walls are 0; surrender when garrison 0 and no owner army remains in the province; the besieger moving onto the settlement tile; moving away, advancing away and province capture clearing the investment; a siege target surviving save/load after tile placement; a v7 save without the field loading with no siege; and the earlier siege tests. C++ tests **3/3**, tool tests **10/10**, GUI self-test passed.

No new visual capture of the tile-aware bombardment/siege dialog or the surrender state was made for v1.26.0, and no new siege screenshot is added. The earlier manual dialog check (SIEGE OF VERONA with BOMBARD WALLS) remains a historical record from the earlier siege slice, not a v1.26.0 visual verification. No CI or release link is recorded here.

## Controls

- Pre-battle dialog: F fight, A auto-resolve, B bombard, S besiege (walled target and tile-adjacent army only), Esc cancel.
- Campaign: B/BUILD opens construction (different context; the modal captures B while open).
