# Family trees and characters

The Italian Wars now has a **permanent character system**. Every general is a World-level character with a life, family links, traits, ancillaries and a command history. Press **C** in the campaign (or click **FAMILY TREE** above End Turn) to open the family trees of Italy; use **1–4** to switch between France, Venice, the Papal States and Spain; **C** or **Esc** closes.

## What the view shows

- Four family groups per power, rooted at its historical commanders (for example Charles d'Amboise, Louis de la Tremoille, Gian Giacomo Trivulzio and Robert de la Marck for France). Spouses and children sit under their root; children may be arranged over two rows as families grow.
- A node shows the character's name, current age and, for command-capable characters, base Command. A gold frame and the army name mark the character currently commanding an army in the field. Living adult non-commanders are marked **available**.
- Dead characters remain in the tree, greyed, with **Died YYYY**.
- New armies draw their general from the available adult family characters (historical pool first, then adult relatives). If no one is available, a Captain with Command 2 is created.
- Ages follow the campaign year. The family tree is now built from the live character records, not a static table.

## Character life cycle

At the turn of each campaign year (after Winter), the character phase runs deterministically:

- **Aging:** every living character's age advances by one year.
- **Death:** each character has a deterministic lifespan between 62 and 82; at or beyond it they die. Their death is recorded for the family tree.
- **Command succession:** when a commanding general dies, an adult son (if one is free) takes command; otherwise the next available adult character of that power takes over; if none exists, a new Captain is created. The army keeps its name, strength, roster and position.
- **Marriage:** unmarried living adults (18–50 for men, 18–45 for women) in the same power may marry within that power's court, excluding parents/children and siblings. Existing spouses are respected.
- **Births:** married couples may have children (up to four per couple); children are added to the permanent cast with their own names, genders, later traits and family links. Male children become potential commanders at 18.

Death, marriage and birth are automatic and deterministic; the player does not yet arrange marriages or choose heirs. Events appear in the campaign's season message.

## Limits

- The initial family names and links are period-flavoured historical drama, not a complete scholarly genealogy; some relatives and ages are invented. The same is true of generated children and spouses.
- There is no wounding, capture, ransom, loyalty, office or player-arranged marriage yet; death and succession are automatic. Characters do not have separate 3D models or portraits.
- Traits and ancillaries are assigned deterministically from the exact base Command by the scenario `trait_rules` (v1.29.0); their definitions, automatic rules and newborn name pools are data, and `characters` may carry explicit lists. The army carries a snapshot for the panel/battle code. The built-in family templates remain the fallback for old scenarios; see [CONTENT_MODDING.md](CONTENT_MODDING.md). There are no trait-gain, ageing-stat or ancillary-acquisition events yet.
- Character records live in save **v7**; see the README for the format and compatibility.
- The family view is read-only.

## Viewing it

- Campaign: click **FAMILY TREE** (above End Turn) or press **C**.
- Tabs: **1 France, 2 Venice, 3 Papal States, 4 Spain**; the view opens on your power.
- Close: **C** or **Esc**. The game pauses behind the overlay; the campaign state does not change.

## Data sources

Initial character templates live in `src/family.*`. The live records, yearly phase, succession and save/load code are in `src/world.*`.
