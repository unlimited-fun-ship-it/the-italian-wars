# Third-party notices

The Italian Wars' own code, writing, models, textures, UI and audio are licensed under CC BY-NC-SA 4.0 + the source-availability requirement in [LICENSE](LICENSE). The following third-party components and data keep their own licenses.

## raylib 5.5

- Project: https://www.raylib.com/ — https://github.com/raysan5/raylib
- Used for: windowing, input, 3D rendering, font rasterisation, image output and build integration.
- License: zlib/libpng-style permissive license. Full text: [third_party/raylib-LICENSE.txt](third_party/raylib-LICENSE.txt).
- raylib is fetched by CMake at configure time; its source is not vendored in this repository.

## DejaVu fonts

- Files: `assets/fonts/DejaVuSans.ttf`, `assets/fonts/DejaVuSans-Bold.ttf`, `assets/fonts/DejaVuSerif-Bold.ttf`.
- Source: the DejaVu fonts project, https://dejavu-fonts.github.io/ (system package `fonts-dejavu-core`).
- License: Bitstream Vera / Arev / DejaVu license terms. Full text: [assets/fonts/LICENSE-DejaVu.txt](assets/fonts/LICENSE-DejaVu.txt).
- The fonts are third-party assets; they are not original The Italian Wars work and are not relicensed under CC BY-NC-SA 4.0.

## Period fonts (Cinzel, Cinzel Decorative, EB Garamond)

- Files: `assets/fonts/Cinzel.ttf` (Cinzel variable), `assets/fonts/CinzelDecorative-Bold.ttf`, `assets/fonts/EBGaramond.ttf` (EB Garamond variable).
- Source: Google Fonts, https://github.com/google/fonts/tree/main/ofl/cinzel , https://github.com/google/fonts/tree/main/ofl/cinzeldecorative , https://github.com/google/fonts/tree/main/ofl/ebgaramond (downloaded 2026-12-26).
- Licences: SIL Open Font License 1.1. Full texts: [assets/fonts/OFL-Cinzel.txt](assets/fonts/OFL-Cinzel.txt), [assets/fonts/OFL-CinzelDecorative.txt](assets/fonts/OFL-CinzelDecorative.txt), [assets/fonts/OFL-EBGaramond.txt](assets/fonts/OFL-EBGaramond.txt).
- Used for: Cinzel for engraved headings/map labels; Cinzel Decorative for main titles/battle results; EB Garamond for body text, labels, buttons and numbers. DejaVu remains the fallback.

## nlohmann/json

- Files: `third_party/nlohmann/json.hpp` (v3.11.3 single header) and `third_party/nlohmann/LICENSE.MIT`.
- Source: https://github.com/nlohmann/json (downloaded 2026-12-26).
- License: MIT. Full text: [third_party/nlohmann/LICENSE.MIT](third_party/nlohmann/LICENSE.MIT).
- Used for: parsing Phase 1 scenario/powers data (`src/content.cpp`). The header is vendored so the headless core and source builds do not require an extra network fetch; it is not fetched by CMake.

## Squirrel 3.2

- Files: `third_party/squirrel/` — core language sources (`squirrel/*.cpp`, `squirrel/*.h`), `include/squirrel.h`, `include/sqconfig.h`, `COPYRIGHT` and `README.italian-wars.md`.
- Source: https://github.com/albertodemichelis/squirrel (3.2 stable, downloaded 2026-12-27).
- License: MIT. Full text: [third_party/squirrel/COPYRIGHT](third_party/squirrel/COPYRIGHT).
- Used for: mod event scripting (API 1) in `src/scripting.*`. Only the language core is built; the `sqstdlib` file/IO/system/time libraries are not compiled or registered.
- Local modifications (see `README.italian-wars.md`): an abort flag/API and a per-instruction execution budget (`sq_abortvm`, `sq_setexecutionbudget`) so the engine can stop a runaway script. No upstream code was removed; no REX or Total War code is used.

## stb_image (map data loading)

- Project: https://github.com/nothings/stb — `stb_image.h` (public domain / MIT dual licence; see the header).
- Used for: reading the elevation and province-map PNG data grids in the headless map loader (v1.40.0), compiled with `STB_IMAGE_STATIC`; no image decoding is added to the client for these grids.
- Vendored as `third_party/stb_image.h`; its licence text is in the header. See [docs/MAP_DATA.md](docs/MAP_DATA.md).

## Natural Earth map data

- Dataset: Natural Earth 1:50m Admin 0 – Countries (`ne_50m_admin_0_countries`), https://www.naturalearthdata.com/ — public domain.
- Used for: the Italian mainland coastline in the base map data `assets/data/maps/italy_1508/` (largest polygon of Italy, rasterised to a 160×160 grid; the elevation PNG is a grayscale vertex grid). The coastline is the only Natural Earth-derived element; terrain relief, province boundaries, seeds and all game logic are original.
- The source data is not vendored; the generated map data files are in the repository. The generation script is `tools/build_italy_map.py`; map PNGs are data grids, not hand-painted art. See [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md) and [docs/MAP_DATA.md](docs/MAP_DATA.md).
- Natural Earth asks for no attribution but it is credited here and in the README.

## Map-generation tools (development only)

- `tools/build_italy_map.py` uses NumPy (BSD-3-Clause), SciPy (BSD-3-Clause) and Shapely (BSD-3-Clause) when regenerating the map data files. These packages are not shipped with the game and do not affect the game's licence.
- The Natural Earth GeoJSON is downloaded from the Natural Earth Vector repository at generation time; it is not committed.

## Original 2D art and UI textures

- Files: `assets/ui/crest_france.png`, `crest_venice.png`, `crest_papal.png`, `crest_spain.png`, `icon_pikes.png`, `icon_swords.png`, `icon_crossbows.png`, `icon_cavalry.png`, `game_icon.png`, `game_icon.ico`, `wood.jpg`, `parchment.jpg`, `corner_tl.png`, `corner_tr.png`, `corner_bl.png`, `corner_br.png`, `divider.png`.
- Source: drawn from scratch by `tools/build_art.py` (Pillow and NumPy used for development reproduction). No downloaded images, clip-art or third-party art. The crests are stylised, not reproductions of specific historical coats of arms. The wood and parchment textures are procedural noise/grain, not photographs.
- Licence: original project work, CC BY-NC-SA 4.0 + the source-availability requirement in [LICENSE](LICENSE). See [docs/ART.md](docs/ART.md).
- 3D campaign/battle art is built procedurally in `src/main.cpp`; the crest PNGs are also used there as billboards.

## Title-screen painting

- File: `assets/ui/title_background.jpg` (1920 x 1080 crop of the original).
- Work: Paolo Uccello, *Niccolò Mauruzi da Tolentino at the Battle of San Romano* (c. 1438-1440), National Gallery, London.
- Source: Wikimedia Commons, [File:San Romano Battle (Paolo Uccello, London) 01.jpg](https://commons.wikimedia.org/wiki/File:San_Romano_Battle_(Paolo_Uccello,_London)_01.jpg); original is 6074 x 3435. The crop/resize can be reproduced with `tools/build_title_art.py`.
- Status: **public domain** (the artist died in 1475; the Wikimedia Commons metadata records "Public domain"). The painting is a third-party visual asset and is not relicensed under CC BY-NC-SA 4.0; the original painting remains public domain.
- Used only as a darkened background on the main menu. It is a 15th-century Italian painting, not a depiction of the exact 1508 campaign.

## Unit and building art (v1.40.0)

- **Files:** `assets/ui/units/{pikes,swords,crossbows,cavalry}.png` and `assets/ui/cards/building_{market,walls,barracks}.png`.
- **Works:** Cesare Vecellio, *Habiti antichi, et moderni di tutto il mondo* (“Huomo di Alsatia”, “Habito d'un armato dipinto del naturale”, “Cavallo leggiero armato”; 1860 woodcut edition); Anonymous 16th-century engraving, *French Mounted Crossbowman*; Canaletto, *The Piazza San Marco in Venice* (c. 1723–24); *Figures Beneath the Walls of a City* (Italian; Walters Art Museum 37.749); *A Military Camp in Slovenia* from the 1553 frieze “Ces Moeurs et fachons de faire de Turcz”.
- **Source:** Wikimedia Commons; individual file links, crops and tone settings are in [docs/UNIT_ART.md](docs/UNIT_ART.md), [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md) and the build scripts `tools/build_unit_art.py` / `tools/build_building_art.py`.
- **Status:** all public domain; they are third-party historical visual assets and are not relicensed under CC BY-NC-SA 4.0. Used as period unit/building card art, not exact depictions of the game's companies or settlements. No Total War or other game art is used.
- **Fallbacks:** the older cartoon unit cards in `assets/ui/cards/unit_*.png` remain fallback assets when a unit portrait is missing; further catalogue building types use the existing coloured fallback card.

## Original audio

- Files: `assets/audio/title_theme.wav`, `campaign_theme.wav`, `battle_theme.wav`, `battle_horn.wav`, `ui_click.wav`.
- Source: synthesized from scratch by `tools/build_audio.py` (NumPy only for development reproduction). No samples, recordings, stock music, soundfonts or third-party audio are used.
- Licence: original project work, CC BY-NC-SA 4.0 + the source-availability requirement in [LICENSE](LICENSE). See [docs/AUDIO.md](docs/AUDIO.md).
- The generated WAVs are committed so the game requires no audio-generation tooling to run.

## Build time

CMake, GCC/Clang, the C++ standard library and the X11/OpenGL development packages are build tools, not shipped as part of the game. They retain their own licenses.

No Creative Assembly, SEGA or Total War code, data, models, textures, UI, audio, names or other assets are included in The Italian Wars.

## Runtime tools used by the auto-updater

The auto-updater does not bundle any HTTP, archive or JSON library. It invokes tools supplied by the operating system: `curl` and `tar` (and PowerShell on Windows) to download/unpack releases, and a small PowerShell helper on Windows to install a staged update. Those tools are not distributed with the game and remain under their own licences. The release feed is the public GitHub REST API for `unlimited-fun-ship-it/the-italian-wars`; the game sends no account credentials or telemetry.
