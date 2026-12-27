# Portraits, unit cards and building cards

This batch adds original 2D presentation art and the UI that shows it: character portraits in the family tree and commander contexts, illustrated building cards in the workshops, illustrated unit cards in the battle company panel and a new **Army Roster** overlay.

All art is original and generated from scratch by [`tools/build_cards.py`](../tools/build_cards.py) with Pillow; no external images, stock art, AI generators, Total War/REX assets or reverse-engineered material are used.

## Table of contents

1. [Portraits](#1-portraits)
2. [Building cards](#2-building-cards)
3. [Unit cards and the Army Roster](#3-unit-cards-and-the-army-roster)
4. [Generation and assets](#4-generation-and-assets)
5. [Limits and next steps](#5-limits-and-next-steps)
6. [Index](#6-index)

## 1. Portraits

- **56 original portraits:** 32 male and 24 female, 128×160, generated with varied faces, hair, headwear, beards, collars, clothing and muted period palettes.
- **Character binding:** a portrait is chosen deterministically from the character's sex and a hash of the character's name — no save-format change. The same character keeps the same portrait across saves and sessions; a mod's character gets a portrait too (there is no per-character portrait field yet).
- **Family tree:** every node now has a small framed portrait on the left, with the name and details to its right. Dead characters are dimmed; a gold frame still marks the army commander.
- **Commander context:** the pre-battle/siege confirmation dialog shows the attacker's and defender's portraits beside the general line, and the Army Roster shows the commanding general's portrait. A defender with only a garrison has no general portrait.
- **Fallback:** if a portrait file is missing, the UI draws a simple medallion with the character's initial and no rules depend on the image.

## 2. Building cards

The **Workshops of Italy** overlay (BUILD) now places an illustrated card beside each building row: market stalls for Market, walls/towers for Walls, and a muster yard for Barracks. The existing name, level, effects, next-level cost and buttons stay. The image is decorative; if a building-card file is missing the old coloured fallback card is used.

## 3. Unit cards and the Army Roster

- **Unit cards:** four illustrations — pikes, swords, crossbows, cavalry — are shown in:
  - the **battle selected-company panel**, replacing the old square company icon with a framed illustrated card;
  - the new **Army Roster** overlay.
- **Army Roster:** open with **R**, or the **ARMY ROSTER** button that appears above FACTION MAP when the selected province holds one of your armies.
  - Left: the commanding general's portrait, name, command, traits and ancillaries.
  - Right: four cards (one per company type) with illustration, company count, men, melee/range, morale and charge. Empty company types are dimmed but still shown.
  - Close with R or Esc. It is a read-only viewer; no reorganisation or recruitment happens in it.
- The roster always shows the four fixed company types and the army's current counts. Records are three lines and summaries use the existing company definitions.

## 4. Generation and assets

- `tools/build_cards.py` generates `assets/ui/portraits/` and `assets/ui/cards/` deterministically; run from the repository root with Pillow installed.
- Portraits: `assets/ui/portraits/male_00.png` … `male_31.png`; `female_00.png` … `female_23.png`.
- Unit cards: `assets/ui/cards/unit_pikes.png`, `unit_swords.png`, `unit_crossbows.png`, `unit_cavalry.png` (160×112).
- Building cards: `assets/ui/cards/building_market.png`, `building_walls.png`, `building_barracks.png` (160×112).
- Visual contact sheet: `docs/screenshots/cards-contact-sheet.png`.
- The game loads these as textures at startup and unloads them at exit; missing files fall back cleanly. Edit [`docs/ART.md`](ART.md) for provenance and where assets appear.

## 5. Limits and next steps

- These are presentation cards for the **three base building entries** and four company types. From v1.30.0 the building catalogue can hold 1–32 buildings, but only the base market/walls/barracks entries have card art; other buildings use the generic coloured fallback card, and the build overlay paginates three per page. Extra unit types still require generalizing the fixed battle arrays/roster.
- Portraits are stylised and deterministic, not historical likenesses; per-character portrait ids and a portrait picker belong with the wider character/data expansion.
- The roster is read-only. Reorganising companies, unit selection inside roster and recruitment cards belong with a larger army UI.
- No new rules are added by this batch; unit cards and building cards are purely presentation. The map/faction-map, scripting, save (v8) and WIP save policy are unchanged.

## Screenshots

- [Family tree with portraits](screenshots/family-tree.png)
- [Army Roster — general portrait and four unit cards](screenshots/army-roster.png)
- [Workshops with building cards](screenshots/construction.png)
- [Pre-battle dialog with general portraits](screenshots/attack-modal.png)
- [Battle selected-company unit card](screenshots/battle-unit-card.png)
- [Compact 1024×640 family tree](screenshots/portraits-family-1024.png)
- [Contact sheet of all generated portraits and cards](screenshots/cards-contact-sheet.png)

## 6. Index

| Section | Link |
|---|---|
| Portraits | [1](#1-portraits) |
| Building cards | [2](#2-building-cards) |
| Unit cards and Army Roster | [3](#3-unit-cards-and-the-army-roster) |
| Generation/assets | [4](#4-generation-and-assets) |
| Limits/next | [5](#5-limits-and-next-steps) |
