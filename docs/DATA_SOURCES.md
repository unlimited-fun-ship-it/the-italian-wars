# Data sources and provenance

The Italian Wars uses original code, art, UI and writing, plus the public-domain coastline data and third-party components listed below. Nothing in this repository comes from Creative Assembly, SEGA, Total War, the M2TW/RTW engine, the REX/M2EX projects or "The Broken Shore".

## Campaign map

- **Natural Earth 1:50m Admin 0 – Countries** (`ne_50m_admin_0_countries`).
  - Source: Natural Earth, https://www.naturalearthdata.com/downloads/50m-cultural-vectors/50m-admin-0-countries-2/
  - Terms: public domain (Natural Earth states the data is free to use, no attribution required; credit is given voluntarily).
  - Used for: the Italian mainland coastline only. The Italy feature's largest polygon (the mainland) is rasterised to a 160 x 160 grid; islands and other countries are excluded.
  - In the repository: not vendored. The generated header `src/italy_map.hpp` contains the rasterised coastline, elevation bytes, province ids and seed cells.
  - Regeneration: `tools/build_italy_map.py` (downloads the GeoJSON from the Natural Earth Vector repository, writes the header). Do not hand-edit the generated header.
- **Relief:** an original stylised model in the generator — low coastal shelf, Po plain, Alpine arc in the north and the Apennine spine — not surveyed elevation data. The map is not a geodetic projection; it is a square lon/lat-style framing of the Italian mainland for gameplay.
- **Province boundaries and seeds:** original Voronoi regions around twelve real city positions, with settlements snapped to dry cells in their own province.
- **Historical setting:** the conflict and its broad 1508 powers (France, Venice, the Papal States, Spain). Historical names are facts; all game text, rules, UI, code and art are original. Tuscany is grouped under the Papal sphere for the four-power map; this is documented in [DESIGN.md](DESIGN.md).
- **No modern map tiles, OpenStreetMap, Google, Total War maps or engine map files** are used.

## Fonts and title painting

- **Cinzel / Cinzel Decorative / EB Garamond** — Google Fonts (SIL Open Font License 1.1). Files and OFL texts in `assets/fonts/`; used for the period UI typography. Not original project work.
- **Title-screen painting** — Paolo Uccello, *Niccolò Mauruzi da Tolentino at the Battle of San Romano* (c. 1438-1440), National Gallery, London; public domain. Wikimedia Commons file `File:San Romano Battle (Paolo Uccello, London) 01.jpg`; cropped/resized to 1920x1080 in `assets/ui/title_background.jpg` by `tools/build_title_art.py`. Used only as a darkened main-menu background; not relicensed by the project. See [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) and [ART.md](ART.md).

## Generated header format

`src/italy_map.hpp` is produced by the generator and contains:

- `kItalyMapW`, `kItalyMapH` — 160 x 160.
- `kItalyElevation` — 161 x 161 bytes; elevation scaled to 0..255.
- `kItalyProvince` — 160 x 160 bytes; 255 = sea, 0..11 = province.
- `kItalySeeds` — 12 x 2 grid cells; settlements.

Runtime code reads only this header; the game does not need network access or Natural Earth at build or run time except for CMake fetching raylib.

## Development tools for regenerating the map

`tools/build_italy_map.py` requires Python 3.10+, NumPy, SciPy and Shapely. Their licences:

- NumPy — BSD-3-Clause.
- SciPy — BSD-3-Clause.
- Shapely — BSD-3-Clause.

These are development-only tools; they are not shipped, linked into the game, or required to build it. The generated header is derived from public-domain Natural Earth data and original generation code.

## Map generation dependencies vs. game dependencies

The game itself depends on raylib (zlib licence), the DejaVu fallback fonts (Bitstream Vera / Arev / DejaVu licence), the OFL Cinzel/Cinzel Decorative/EB Garamond fonts, and one public-domain Uccello painting. See [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md). CMake, the compiler and the X11/OpenGL development packages are build tools, not shipped.

## Licence compatibility

The project's own code and assets are CC BY-NC-SA 4.0 + source availability. The map coastline is public domain; raylib is zlib; the fonts are permissively licensed. No GPL, AGPL or CC BY-SA material is included. If you add data or assets, record the source, licence and what was used here and in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).
