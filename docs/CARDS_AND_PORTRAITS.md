# Portraits, unit cards and building cards

This document began as the v1.22.0 batch of original 2D presentation art (character portraits, building cards, unit cards, Army Roster). v1.32.0 made the roster paginate four cards per page across 1–16 data company types. **v1.40.0 supersedes the base unit and building card art:** the settlement RECRUIT/RETRAIN cards now show one realistic public-domain soldier portrait per archetype and clicking a card opens a unit-detail scroll; the base building cards are now realistic public-domain historical art. See [UNIT_ART.md](UNIT_ART.md) for provenance and the current state.

The **character portraits** and the **older cartoon unit/building fallback cards** remain original art generated from scratch by [`tools/build_cards.py`](../tools/build_cards.py) with Pillow. The **v1.40.0 base unit portraits and building cards** are crops of public-domain historical art (see [UNIT_ART.md](UNIT_ART.md), [DATA_SOURCES.md](DATA_SOURCES.md), [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)); no Total War/REX/game art, AI generators or reverse-engineered material are used.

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

The base building cards are now realistic public-domain art (v1.40.0): Canaletto for Market, *Figures Beneath the Walls of a City* for Walls and *A Military Camp in Slovenia* for Barracks. They appear on the settlement BUILD/REPAIR cards and in the Workshops of Italy (BUILD) overlay; the existing name, level, effects, next-level cost and buttons stay. Extra catalogue buildings still use the coloured fallback card. The unit/building detail tooltips and card text are unchanged by the art swap. Historical provenance: [UNIT_ART.md](UNIT_ART.md).

## 3. Unit cards and the Army Roster

- **Unit cards (v1.40.0 current):** the base unit cards now show one realistic public-domain soldier per archetype — pikes, swords, crossbows, cavalry — instead of the older cartoon group card. They appear in the settlement **RECRUIT/RETRAIN** unit cards, the **unit-detail scroll**, the **battle selected-company panel** and the **Army Roster**. The settlement cards show only the soldier (no stats, text name, count badge or hover tooltip); clicking a card opens the detail scroll with the large portrait, description and stats. The Army Roster continues to list the card counts/stats beside the card. The older group cards remain fallbacks when a portrait is missing; extra data units reuse their archetype's portrait. The old square company icon is still the final fallback.
- **Army Roster:** open with **R**, or the **roster rail icon** on the right edge when the selected province holds one of your armies (the pre-v1.38 ARMY ROSTER button is historical).
  - Left: the commanding general's portrait, name, command, traits and ancillaries.
  - Right: unit cards in pages of four (one per data company type from v1.32.0) with the v1.40.0 soldier portrait and the roster's text count/stats beside it. Empty company types are dimmed but still shown. `[` / `]` change pages and `Page x / y` shows when the catalogue has more than four types; with the base four there is one page. The footer includes `[ ] page` in all cases. From v1.32.0 each card uses the company's `name` and the artwork for its `battle_type`, so a custom unit such as Arquebusiers uses the crossbow card.
  - Close with R or Esc. It is a read-only viewer; no reorganisation or recruitment happens in it.
- The roster shows the current army's counts for **all data company types**, four cards per page; with the base four it is one page of Pikes, Swords, Crossbows and Cavalry. Records are three lines and summaries use the existing company definitions.

## 4. Generation and assets

- `tools/build_cards.py` generates the 56 character portraits and the older cartoon unit/building fallback cards deterministically; run from the repository root with Pillow installed.
- `tools/build_unit_art.py` builds the four v1.40.0 public-domain unit portraits in `assets/ui/units/`; `tools/build_building_art.py` builds the three v1.40.0 public-domain base building cards. Both need Pillow + network access; the generated PNGs are committed. See [UNIT_ART.md](UNIT_ART.md).
- Portraits: `assets/ui/portraits/male_00.png` … `male_31.png`; `female_00.png` … `female_23.png`.
- Old cartoon unit cards (fallback): `assets/ui/cards/unit_pikes.png`, `unit_swords.png`, `unit_crossbows.png`, `unit_cavalry.png` (160×112).
- v1.40.0 unit portraits: `assets/ui/units/pikes.png`, `swords.png`, `crossbows.png`, `cavalry.png` (720 px high).
- v1.40.0 building cards: `assets/ui/cards/building_market.png`, `building_walls.png`, `building_barracks.png` (480×336, public-domain art).
- Visual contact sheet: `docs/screenshots/cards-contact-sheet.png`.
- The game loads these as textures at startup and unloads them at exit; missing files fall back cleanly. Edit [`docs/ART.md`](ART.md) for provenance and where assets appear.

## 5. Limits and next steps

- These are presentation cards for the **three base building entries** and the **four engine company types**. From v1.30.0 the building catalogue can hold 1–32 buildings, but only the base market/walls/barracks entries have card art; other buildings use the generic coloured fallback card, and the build overlay paginates three per page. From v1.32.0 the unit catalogue can hold 1–16 types; v1.40.0 gives each of the four engine archetypes one public-domain soldier portrait, and extra data units reuse the portrait for their `battle_type`. There is still no per-unit-id art; the old group cards/icons remain fallbacks. The roster paginates four per page.
- Portraits are stylised and deterministic, not historical likenesses; per-character portrait ids and a portrait picker belong with the wider character/data expansion.
- The roster is read-only. Reorganising companies, unit selection inside roster and recruitment cards belong with a larger army UI.
- The v1.22.0 batch added no rules; unit cards and building cards are purely presentation. v1.40.0 likewise adds only the optional unit description data and the detail scroll; existing rules, save format and 3D battle are unchanged. The map/faction-map, scripting, save (v8) and WIP save policy were unchanged by it. The v1.32.0 unit-catalogue slice changes roster/catalogue rules but adds no new art; see [UNITS.md](UNITS.md).

## Screenshots

- [Family tree with portraits](screenshots/family-tree.png)
- [Army Roster — general portrait and four unit cards](screenshots/army-roster.png)
- [Workshops with building cards](screenshots/construction.png)
- [Pre-battle dialog with general portraits](screenshots/attack-modal.png)
- [Battle selected-company unit card](screenshots/battle-unit-card.png)
- [Five-unit recruit page (v1.32.0, manual test scenario)](screenshots/units-five.png)
- [Army Roster page 2/2 with Arquebusiers using the crossbow card (v1.32.0, manual test scenario)](screenshots/units-roster-five.png)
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
