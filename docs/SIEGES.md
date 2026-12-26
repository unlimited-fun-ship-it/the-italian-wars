# Sieges

The Italian Wars has a two-slice siege system: **bombardment** (a one-season action) and **persistent siege investment** (a standing army that presses the province each season until it surrenders or is relieved). Both are available from the pre-battle dialog when attacking a province with Walls above level 0.

## Pre-battle dialog

Against a walled province the dialog is titled **SIEGE OF <province>** and shows:

- **STORM / FIGHT** (F) or **AUTO-RESOLVE** (A): resolve the assault as before. Walls still add +2 defence per level and extra defender companies (one company = 10 men) in a 3D battle.
- **BOMBARD WALLS** (B): spend the attacking army's move to lower the target's Walls by one immediately; the army stays where it is. No fight, capture or move.
- **BESIEGE** (S): spend the army's move to begin a persistent siege; the army stays in its province and is marked `Siege: <province>` in the province panel.
- **CANCEL** (Esc).

A province with no Walls has no bombard/besiege options.

## Persistent siege

A besieging army remains in its own province (it must be adjacent to the target). At the end of each turn (when End Turn is clicked):

1. If the target is no longer enemy-owned, or the army has died, moved or is no longer adjacent, the siege ends silently.
2. If the target has Walls, its Walls level drops by one and an event is logged. (It does not also starve the garrison that turn.)
3. If the Walls are already 0, the garrison drops by one (starvation) and an event is logged.
4. If Walls and garrison are both 0 and no defending army remains in the province, the province **surrenders**: it changes owner, keeps one guardsman, and the besieging army moves in. A defending army in the province keeps it from surrendering even at garrison 0; storm it or starve/destroy the army.
5. If the besieging army is attacked and destroyed, or marches away/assaults something else, the siege ends. A relief force can therefore break a siege by defeating the besieger through the ordinary attack path. AI armies use the ordinary attack path and may attack a besieging army or its province.

Starting a siege does not reduce walls immediately; the first progress happens at the next End Turn. Bombardment is still available while a siege is running and can speed up the breach, but the standing siege is the pressure.

## Limits and notes

- The player can besiege; AI powers do not use the persistent siege action yet (they still auto-resolve attacks and may build Walls; they may attack a besieging army through the ordinary path). AI relief is therefore opportunistic, not a dedicated relief AI.
- No siege equipment, ammunition, encirclement/relief markers, or 3D wall/gate assault; walls/garrison are abstracted.
- A province's buildings and base income are unchanged by a siege; only Walls and garrison change. Captured provinces keep their buildings.
- Besieging armies do not consume extra gold or supply, and there is no attrition on the besieger.
- One army can besiege a province; multiple friendly armies can invest the same target (each reduces it at end of turn) though this is rarely useful.

## Saves

Save format **v8** stores each army's `siege_target` as an extra field; v1–v7 saves load with no siege. This is the only new dynamic field for the siege slice.

## Verification

Headless tests cover: investment sets siege target/spends move; walls fall each season; garrison starves once walls are 0; the province surrenders and the army moves in when no defender army remains; moving away breaks the siege; siege state survives save/load; a v7 save without the field loads with no siege; bombardment and earlier siege tests still pass. The earlier siege dialog was manually checked for SIEGE OF VERONA and BOMBARD WALLS; the BESIEGE button and the persistent siege state are covered by headless tests (the Xvfb dialog-load path is flaky around save loading, so the new button layout was not re-captured manually).

## Controls

- Pre-battle dialog: F fight, A auto-resolve, B bombard, S besiege (walled target only), Esc cancel.
- Campaign: B/BUILD opens construction (different context; the modal captures B while open).
