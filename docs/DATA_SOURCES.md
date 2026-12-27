# Data sources and provenance

The Italian Wars uses original code, UI and writing, plus original art and the public-domain historical art, coastline data and third-party components listed below. (The v1.40.0 base unit portraits and building cards are public-domain historical art, not original illustrations; see the unit/building art section.) Nothing in this repository comes from Creative Assembly, SEGA, Total War, the M2TW/RTW engine, the REX/M2EX projects or "The Broken Shore".

## Campaign map

- **Natural Earth 1:50m Admin 0 – Countries** (`ne_50m_admin_0_countries`), used for the base map's Italian mainland coastline.
  - Source: Natural Earth, https://www.naturalearthdata.com/downloads/50m-cultural-vectors/50m-admin-0-countries-2/
  - Terms: public domain (Natural Earth states the data is free to use, no attribution required; credit is given voluntarily).
  - Used for: the Italian mainland coastline only of the base 160×160 map. The Italy feature's largest polygon (the mainland) is rasterised; islands and other countries are excluded.
  - In the repository: not vendored. `assets/data/maps/italy_1508/` contains the generated data: `map.json` (id, size, province ids, palette, sea, PNG paths, stylised rivers), `elevation.png` (161×161 grayscale vertices) and `provinces.png` (160×160 palette/sea cells). The old `src/italy_map.hpp` header is removed (v1.40.0).
  - Regeneration: `tools/build_italy_map.py` downloads the GeoJSON from the Natural Earth Vector repository and writes the map data files. Do not hand-edit the map files; the base data was generated from the old fixed arrays (same cells/elevation/seeds).
- **Relief:** an original stylised model in the generator — low coastal shelf, Po plain, Alpine arc in the north and the Apennine spine — not surveyed elevation data. The map is not a geodetic projection; it is a square lon/lat-style framing of the Italian mainland for gameplay.
- **Province boundaries and seeds:** original Voronoi regions around twelve real city positions, with settlements snapped to dry cells in their own province.
- **Historical setting:** the conflict and its broad 1508 powers (France, Venice, the Papal States, Spain). Historical names are facts; all game text, rules, UI, code and art are original. Tuscany is grouped under the Papal sphere for the four-power map; this is documented in [DESIGN.md](DESIGN.md).
- **Map data grids are not art:** `elevation.png` and `provinces.png` are data grids (grayscale heights and palette-coloured province cells), not hand-painted maps or third-party map tiles. The visible terrain is the client shading this data.
- **Custom maps:** a scenario's optional `map` can load scenario-relative/data-path maps (25×19 9-province `tests/data/small_map` fixture); map geometry/province data is scenario content. Validation and save identity: [MAP_DATA.md](MAP_DATA.md).
- **No modern map tiles, OpenStreetMap, Google, Total War maps or engine map files** are used.

## Fonts and title painting

- **Cinzel / Cinzel Decorative / EB Garamond** — Google Fonts (SIL Open Font License 1.1). Files and OFL texts in `assets/fonts/`; used for the period UI typography. Not original project work.
- **Title-screen painting** — Paolo Uccello, *Niccolò Mauruzi da Tolentino at the Battle of San Romano* (c. 1438-1440), National Gallery, London; public domain. Wikimedia Commons file `File:San Romano Battle (Paolo Uccello, London) 01.jpg`; cropped/resized to 1920x1080 in `assets/ui/title_background.jpg` by `tools/build_title_art.py`. Used only as a darkened main-menu background; not relicensed by the project. See [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) and [ART.md](ART.md).

## Unit and building art (v1.40.0)

These are **historical public-domain artworks**, cropped and (for the engravings) toned by the art build scripts; they are not newly drawn original illustrations. Full source links, crop boxes and fallback/mapping notes are in [UNIT_ART.md](UNIT_ART.md). None is game art from Total War, Creative Assembly, SEGA, REX or any other game.

- **Unit portraits — Pikes:** Cesare Vecellio, *Habiti antichi, et moderni di tutto il mondo*, “Huomo di Alsatia” (1860 woodcut edition), Wikimedia Commons [file](https://commons.wikimedia.org/wiki/File:Huomo_di_Alsatia_-_Vecellio_Cesare_-_1860.jpg). Public domain; cropped/toned to `assets/ui/units/pikes.png` by `tools/build_unit_art.py`.
- **Unit portraits — Swords:** Cesare Vecellio, same book, “Habito d'un armato dipinto del naturale”, [file](https://commons.wikimedia.org/wiki/File:Habito_d%27un_armato_dipinto_del_naturale_-_Vecellio_Cesare_-_1860.jpg). Public domain; `swords.png`.
- **Unit portraits — Cavalry:** Cesare Vecellio, same book, “Cavallo leggiero armato”, [file](https://commons.wikimedia.org/wiki/File:Cavallo_leggiero_armato_-_Vecellio_Cesare_-_1860.jpg). Public domain; `cavalry.png`.
- **Unit portraits — Crossbows:** Anonymous 16th-century engraving, *French Mounted Crossbowman*, [file](https://commons.wikimedia.org/wiki/File:FrenchMountedCrossbowman.JPG). Public domain; cropped/toned to `crossbows.png` (the Lotto portrait was replaced in v1.40.0).
- **Building card — Market:** Canaletto, *The Piazza San Marco in Venice* (c. 1723–24), [file](https://commons.wikimedia.org/wiki/File:Canaletto_-_The_Piazza_San_Marco_in_Venice_-_Google_Art_Project.jpg). Public domain; cropped to `assets/ui/cards/building_market.png`.
- **Building card — Walls:** *Figures Beneath the Walls of a City* (Italian; Walters Art Museum 37.749), [file](https://commons.wikimedia.org/wiki/File:Italian_-_Figures_Beneath_the_Walls_of_a_City_-_Walters_37749.jpg). Public domain; cropped/brightened to `building_walls.png`.
- **Building card — Barracks:** *A Military Camp in Slovenia*, from the frieze “Ces Moeurs et fachons de faire de Turcz” (1553), [file](https://commons.wikimedia.org/wiki/File:A_Military_Camp_in_Slovenia_from_the_frieze_Ces_Moeurs_et_fachons_de_faire_de_Turcz_(Customs_and_Fashions_of_the_Turks).jpg). Public domain; cropped to `building_barracks.png`.
- **Regeneration:** `python3 tools/build_unit_art.py` and `python3 tools/build_building_art.py` (development-only; Pillow + network). The generated PNGs are committed; runtime needs neither. No new headless art tests.

## Map data files (v1.40.0)

`assets/data/maps/italy_1508/` is produced by the generator and contains:

- `map.json` — id, 160×160 width/height, ordered twelve `province_ids`, palette (`#RRGGBB` per province), sea colour, elevation/province PNG paths and the nine stylised rivers with their full final points. v1.40.1 validates the id (1–64 letters/digits/`_-.`) and hashes the map strongly (see [MAP_DATA.md](MAP_DATA.md)).
- `elevation.png` — 161×161 grayscale vertex heights (0–255, scaled to 0..1).
- `provinces.png` — 160×160 cells: sea colour or a province's palette colour.

Scenario `provinces` carry the settlement/seed/owner records and must match the map's `province_ids` in order/count; the seeds remain the same cells. Runtime reads these data files (no `src/italy_map.hpp` or `src/rivers.hpp` remains); the game does not need network access or Natural Earth at build or run time except for CMake fetching raylib. The map loader uses the vendored public-domain `third_party/stb_image.h` (`STB_IMAGE_STATIC`) for PNGs and has no raylib dependency.

## Development tools for regenerating the map

`tools/build_italy_map.py` requires Python 3.10+, NumPy, SciPy and Shapely. Their licences:

- NumPy — BSD-3-Clause.
- SciPy — BSD-3-Clause.
- Shapely — BSD-3-Clause.

These are development-only tools; they are not shipped, linked into the game, or required to build it. The generated map data files are derived from public-domain Natural Earth data and original generation code.

## Map generation dependencies vs. game dependencies

The game itself depends on raylib (zlib licence), the vendored public-domain `stb_image` header for map data loading, the DejaVu fallback fonts (Bitstream Vera / Arev / DejaVu licence), the OFL Cinzel/Cinzel Decorative/EB Garamond fonts, and one public-domain Uccello painting. See [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md). CMake, the compiler and the X11/OpenGL development packages are build tools, not shipped.

## Licence compatibility

The project's own code and assets are CC BY-NC-SA 4.0 + source availability. The map coastline is public domain; the map PNG grids are generated game data; stb_image is public domain/MIT; raylib is zlib; the fonts are permissively licensed. No GPL, AGPL or CC BY-SA material is included. If you add data or assets, record the source, licence and what was used here and in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).
