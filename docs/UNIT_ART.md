# Unit and building art (v1.40.1)

**v1.40.1** carries the same art as v1.40.0 (the C++/save/map review fixes do not change it); **v1.40.0** (folding the v1.40.0 art/unit-detail work; v1.40 was not separately released) replaces the base unit-card illustrations with one **realistic single-soldier portrait** per engine battle archetype and replaces the three base building-card illustrations with realistic public-domain historical art. The art is **historical public-domain art**, not newly drawn original illustrations; it is cropped and, for the engravings, toned to aged paper/ink. The game's original code, UI, icons and 3D procedural art remain original project work. No Total War, REX or other game art is used, and no executable was reverse-engineered.

## Table of contents

1. [What changed](#1-what-changed)
2. [Unit portraits](#2-unit-portraits)
3. [Building cards](#3-building-cards)
4. [How the game chooses the art](#4-how-the-game-chooses-the-art)
5. [Provenance and licensing](#5-provenance-and-licensing)
6. [Regeneration and fallbacks](#6-regeneration-and-fallbacks)
7. [What is not claimed](#7-what-is-not-claimed)
8. [Index](#8-index)

## 1. What changed

- **Unit cards:** the settlement RECRUIT/RETRAIN unit cards now show **one soldier** from the period art — no group illustration, no cartoon style, no stats, no text name, no count badge and no hover tooltip. Clicking the card (not the RECRUIT button) opens the **unit-detail scroll** described in [SETTLEMENT_UI.md](SETTLEMENT_UI.md), where the large portrait, description and stats live.
- **Unit portraits** are in `assets/ui/units/{pikes,swords,crossbows,cavalry}.png` (720 px high, whole figure contained on a dark plate):
  - `pikes.png` — 393×720
  - `swords.png` — 400×720
  - `crossbows.png` — 572×720
  - `cavalry.png` — 425×720
- **Base building cards** in `assets/ui/cards/building_{market,walls,barracks}.png` are now 480×336 crops of public-domain historical works; the older cartoon building art is no longer the base-card art.
- **The old cartoon unit cards** in `assets/ui/cards/unit_{pikes,swords,crossbows,cavalry}.png` remain in the repository as **fallback** art when a new portrait is missing. Further catalogue unit/building types continue to use the existing fallback cards/coloured panels.
- **No rule change:** card art is presentation. The unit detail scroll reads the existing company data plus the new optional `CompanyDef.description`; it changes no state, saves nothing and is not part of the headless simulation.

## 2. Unit portraits

| Card | Source work | Form | Link |
|---|---|---|---|
| Pikes | Cesare Vecellio, *Habiti antichi, et moderni di tutto il mondo*, “Huomo di Alsatia” (1860 woodcut edition of the 1590s costume book) — a German soldier with a polearm | Woodcut, cropped to one figure, greyscale autocontrast, sepia-toned to aged paper/ink | <https://commons.wikimedia.org/wiki/File:Huomo_di_Alsatia_-_Vecellio_Cesare_-_1860.jpg> |
| Swords | Cesare Vecellio, same book, “Habito d'un armato dipinto del naturale” | Woodcut, cropped to one figure, sepia-toned | <https://commons.wikimedia.org/wiki/File:Habito_d%27un_armato_dipinto_del_naturale_-_Vecellio_Cesare_-_1860.jpg> |
| Cavalry | Cesare Vecellio, same book, “Cavallo leggiero armato” | Woodcut, cropped to the mounted figure, sepia-toned | <https://commons.wikimedia.org/wiki/File:Cavallo_leggiero_armato_-_Vecellio_Cesare_-_1860.jpg> |
| Crossbows | Anonymous 16th-century engraving, *French Mounted Crossbowman* (a single crossbowman with his crossbow clearly in hand) | Engraving, cropped and sepia-toned | <https://commons.wikimedia.org/wiki/File:FrenchMountedCrossbowman.JPG> |

The three Vecellio plates are from a 19th-century woodcut edition of a 16th-century costume book; the *French Mounted Crossbowman* is an anonymous 16th-century engraving. They are used as period atmosphere, not as literal portraits of the game's units. The unit cards crop the figure, remove the surrounding plate, and tone the engravings to warm paper/ink. (The earlier Lotto *Portrait of a Crossbowman* was replaced in v1.40.0 because it read like a gun rather than a crossbow.)

## 3. Building cards

| Base building | Source work | Link |
|---|---|---|
| Market | Canaletto (Giovanni Antonio Canal), *The Piazza San Marco in Venice* (c. 1723–24) | <https://commons.wikimedia.org/wiki/File:Canaletto_-_The_Piazza_San_Marco_in_Venice_-_Google_Art_Project.jpg> |
| Walls | *Figures Beneath the Walls of a City* (Italian; Walters Art Museum 37.749) | <https://commons.wikimedia.org/wiki/File:Italian_-_Figures_Beneath_the_Walls_of_a_City_-_Walters_37749.jpg> |
| Barracks | *A Military Camp in Slovenia*, from the 1553 frieze “Ces Moeurs et fachons de faire de Turcz” (Customs and Fashions of the Turks) | <https://commons.wikimedia.org/wiki/File:A_Military_Camp_in_Slovenia_from_the_frieze_Ces_Moeurs_et_fachons_de_faire_de_Turcz_(Customs_and_Fashions_of_the_Turks).jpg> |

All three are public-domain works. The scripts crop each image to the 480×336 card (Market 110,210–860,671; Walls 0,0–960,660; Barracks 40,0–920,561) and optionally adjust brightness (Walls ×1.35). The Market painting is a later Venetian view used as a period market image; the Walls and Barracks works are used as period images of fortification and camp life, not as literal depictions of the game's settlements.

## 4. How the game chooses the art

- `draw_unit_card(type, ...)` in `src/main.cpp` receives the engine battle archetype (`company_battle_type`): **pikes / swords / crossbows / cavalry**. It first tries the new `assets/ui/units/<archetype>.png` portrait, drawn whole on a dark plate; if that texture is missing or invalid it falls back to the older group card in `assets/ui/cards/unit_<archetype>.png`, then to the original company icon. The same function is used by settlement unit cards, the unit-detail scroll, the Army Roster and the battle selected-company panel.
- **Extra catalogue units reuse their `battle_type` portrait.** There is no per-unit-id portrait field and no `assets/ui/units/<id>.png` lookup yet; data-driven unit art per id is future work. The same is true of the old cards: extra types reuse the card for their archetype.
- Building cards use the base three `assets/ui/cards/building_{market,walls,barracks}.png`; further catalogue types use the existing generic fallback/coloured card (there are only three building artworks). A missing unit portrait falls back as above; a missing building card falls back to the coloured panel.
- The code-drawn campaign shell icons (hammer, map, tree, roster, coin, hourglass, scroll, etc.), unit icons, settlement/terrain/battle 3D models and UI textures are unchanged and remain original procedural work. The art change does not make the 3D soldiers, terrain or settlements photorealistic.

## 5. Provenance and licensing

- **Scripts:** [`tools/build_unit_art.py`](../tools/build_unit_art.py) and [`tools/build_building_art.py`](../tools/build_building_art.py) download the public-domain sources from Wikimedia Commons, crop/tone them and write the committed PNGs. Source URLs, crop boxes and tone settings are in those scripts.
- **Committed assets:** the generated PNGs are under `assets/ui/units/` and `assets/ui/cards/`; the game runs without network access or Python at runtime. Regenerating needs Pillow and network access.
- **Licence:** all seven source works are public domain (Canaletto, Vecellio, the anonymous *French Mounted Crossbowman*, the Walters painting and the 1553 frieze). They are not newly drawn original art and are not claimed as project copyright. The project's CC BY-NC-SA 4.0 + source-availability licence covers its own original code, UI, icons, 3D/procedural art and writing; the public-domain historical images are used as public-domain material. See [DATA_SOURCES.md](DATA_SOURCES.md) for the provenance ledger and [ART.md](ART.md) for the full art inventory.
- **No game art:** no Total War, Creative Assembly, SEGA, REX, Rome Remastered or other game art, UI, models, icons or reverse-engineered material is used.

## 6. Regeneration and fallbacks

```sh
python3 tools/build_unit_art.py       # downloads/crops the four unit portraits
python3 tools/build_building_art.py   # downloads/crops the three base building cards
```

Both scripts are development-only and require Pillow plus network access. The generated files are committed, so ordinary builds and runs need neither. The scripts' HTTP User-Agent is `The-Italian-Wars-art-build/1.0`.

- Old cartoon unit cards remain as fallback only; the base building card files were replaced. The fallback chain is: unit portrait → old group card → company icon; building art → coloured fallback panel (for extra catalogue types/missing texture).
- The unit-detail scroll uses the same portrait as the card and falls back the same way.

## 7. What is not claimed

- These are **historical public-domain artworks**, not original illustrations and not exact portraits of the game's companies; the Vecellio "Huomo di Alsatia" is a German soldier used for Pikes, and the anonymous *French Mounted Crossbowman* is a period crossbowman used for Crossbows.
- The art pass does **not** introduce data-driven per-unit-id art, per-unit 3D models, new battle archetypes, new animations, photorealistic 3D terrain/soldiers, a new style for the code-drawn shell/icons or new building card art for catalogue types beyond the base three.
- No new headless tests cover art; the existing C++ 3/3, tools 17/17 and GUI self-test record the build, and the new screenshots are manual visual checks. The unit-detail scroll is a client overlay with no new saved state.
- The old cartoon cards are still present as fallbacks and can be reused by mods/renames; no data field selects a custom portrait yet.

## 8. Index

| Section | Link |
|---|---|
| What changed | [1](#1-what-changed) |
| Unit portraits | [2](#2-unit-portraits) |
| Building cards | [3](#3-building-cards) |
| How the game chooses the art | [4](#4-how-the-game-chooses-the-art) |
| Provenance and licensing | [5](#5-provenance-and-licensing) |
| Regeneration and fallbacks | [6](#6-regeneration-and-fallbacks) |
| What is not claimed | [7](#7-what-is-not-claimed) |
