# Family trees

The Italian Wars now has a **family-tree first slice**. Press **C** in the campaign (or click **FAMILY TREE** above End Turn) to open the family trees of Italy. Use **1–4** to switch between France, Venice, the Papal States and Spain; **C** or **Esc** closes the view.

## What the view shows

- Each power has four family groups, rooted at its historical commanders (for example Charles d'Amboise, Louis de la Tremoille, Gian Giacomo Trivulzio and Robert de la Marck for France). Spouses and children sit under their root.
- A node shows the character's name, age in the current campaign year and, for characters who can command, their base Command. A gold frame marks a character who currently commands an army in the field; the army name is shown on the node. Adult characters not yet commanding are marked **available**.
- **New armies draw their general from the available family candidates**: the original historical pool first, then adult sons/nephews/relatives. Starting generals and the historical pool names are unchanged.
- Ages increase with the campaign year. The data is static period-flavoured material, and the links are shown on a parchment card in the walnut/wood interface.

## Current limits (important)

- This is **not yet a full character-record system**. Family links are fixed period-flavoured data; some spouses, children and ages are dramatised or invented to give each power a playable family. It is not a complete scholarly genealogy. The historical commanders and the broad Colonna/Vitelli/d'Amboise/Trivulzio/della Rovere/d'Avalos names are used as a starting point.
- Family relationships are not currently saved as dynamic state, because they do not change yet. What is saved is each army's general (and that general's traits/ancillaries); the family view matches the army's general name to a known family member. Save format is now `ITALIAN_WARS_SAVE 5`; family links remain static data, not a saved dynamic character record.
- There is no aging death, marriage, birth, wounding, inheritance or succession event yet. The **next character step** is to move these into permanent character records, then add aging/death/marriage and command succession.
- Traits and ancillaries still live on the army commander (an `Army`), not on non-commanding relatives; they are shown on the province panel and applied in battle/auto-resolve. They will move onto character records when the deeper character system lands.
- The family view is read-only: you cannot reassign commanders or arrange marriages yet.

## Viewing it

- Campaign: click **FAMILY TREE** (above End Turn) or press **C**.
- Tabs: **1 France, 2 Venice, 3 Papal States, 4 Spain**; the view always opens on your power.
- Close: **C** or **Esc**. The game is paused behind the overlay; the campaign state does not change.

## Why this shape

A full character refactor (World-level character records, army `general_id`, save v5, succession) is a larger change. The first slice gives the player the visual family trees and ties new commander appointments to family members, while keeping save v4 and the existing traits/ancillaries stable. The roadmap records the deeper character system as follow-up work.
