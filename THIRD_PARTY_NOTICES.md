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

## Natural Earth map data

- Dataset: Natural Earth 1:50m Admin 0 – Countries (`ne_50m_admin_0_countries`), https://www.naturalearthdata.com/ — public domain.
- Used for: the Italian mainland coastline in `src/italy_map.hpp` (largest polygon of Italy, rasterised to a 160 x 160 grid). The coastline is the only Natural Earth-derived element; terrain relief, province boundaries, seeds and all game logic are original.
- The source data is not vendored; the generated header is in the repository. The generation script is `tools/build_italy_map.py`. See [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md).
- Natural Earth asks for no attribution but it is credited here and in the README.

## Map-generation tools (development only)

- `tools/build_italy_map.py` uses NumPy (BSD-3-Clause), SciPy (BSD-3-Clause) and Shapely (BSD-3-Clause) when regenerating the map header. These packages are not shipped with the game and do not affect the game's licence.
- The Natural Earth GeoJSON is downloaded from the Natural Earth Vector repository at generation time; it is not committed.

## Original 2D art

- Files: `assets/ui/crest_france.png`, `crest_venice.png`, `crest_papal.png`, `crest_spain.png`, `icon_pikes.png`, `icon_swords.png`, `icon_crossbows.png`, `icon_cavalry.png`, `game_icon.png`, `game_icon.ico`.
- Source: drawn from scratch by `tools/build_art.py` (Pillow used for development reproduction). No downloaded images, clip-art or third-party art. The art is stylised, not a reproduction of specific historical coats of arms.
- Licence: original project work, CC BY-NC-SA 4.0 + the source-availability requirement in [LICENSE](LICENSE). See [docs/ART.md](docs/ART.md).
- 3D campaign/battle art is built procedurally in `src/main.cpp`; the crest PNGs are also used there as billboards.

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
