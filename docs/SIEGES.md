# Sieges — first slice

The first siege slice is **bombardment**. When you attack a province whose Walls level is above zero, the pre-battle dialog becomes **SIEGE OF <province>** and offers a **BOMBARD WALLS** action in addition to STORM/FIGHT and AUTO-RESOLVE.

## How it works

- A walled province gets `+2` defence per Walls level in auto-resolve and in the pre-battle comparison, and its walls add extra companies (one company = 10 men) to the defender in a fought 3D battle.
- **BOMBARD WALLS** (button or **B** in the dialog) spends the attacking army's move for the season, lowers the target province's Walls level by one, and does not fight, capture or move the army. The army stays in its province.
- Bombardment can be repeated each season until the walls reach level 0. When they are breached, the dialog returns to BATTLE FOR <province> with no wall companies; storm or auto-resolve the province then.
- Bombardment does not reduce the garrison, the defending army, or the province's income. It only lowers Walls. The Walls building itself can be rebuilt by the owner later.
- A province with no Walls has no bombardment option. Bombardment requires an adjacent enemy province and an army with a move left.
- AI powers do not bombard yet; they still attack with auto-resolve.

## Limits (first slice)

- This is **not a persistent siege state**: there is no besieging army flagged on the map, no encirclement, no siege lines, no attrition/starvation, no relief force, and no 3D wall/gate assault. Bombardment is a repeatable season action; you can walk away and the walls stay where they are.
- There is no siege equipment, ammunition or artillery unit; the action is abstracted.
- It is available to the player only. AI attacks and AI walls use the ordinary attack path.
- Save format stays **v7** because only existing Walls levels change; no new dynamic state is stored.

## Verification

Headless tests cover: bombarding reduces Walls by one, spends the move, leaves ownership and army strength unchanged, lowers `defense_strength`, refuses a second bombardment without a move, and refuses a province with no walls. The pre-battle dialog was manually checked to show SIEGE OF VERONA, the walls line and BOMBARD WALLS when the target has Walls.

## Controls

- Pre-battle dialog: **F** fight, **A** auto-resolve, **B** bombard (when the target has walls), **Esc** cancel.
- Campaign: **B** or **BUILD** opens the construction overlay (different context; the modal captures B while it is open).
