# AGENTS.md — working on The Italian Wars

Read [docs/DESIGN.md](docs/DESIGN.md), [docs/INSPIRATION.md](docs/INSPIRATION.md), [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md) and [LICENSE](LICENSE) before making changes.

## Non-negotiables

- **Original game, original assets.** No Total War / Creative Assembly / SEGA code, data, maps, UI, models, textures, audio, names or icons. No reverse engineering of their executables or files. The game is inspired by the genre, not built from any Total War product.
- **Do not copy from the reference engine sources.** The locally available M2TW/RTW Resurrected sources and the `rex-m2ex-offshoot` fork are read-only inspiration. No code, assets, map data or text from them may enter this repository.
- **Do not reuse "The Broken Shore".** It is a separate earlier project, not a content source for this game.
- **Setting:** The Italian Wars, Italy, starting spring 1508. The player is France. Four powers (France, Venice, Papal States, Spain) and twelve provinces. Accuracy in the spirit of mainstream historical war games, not a scholarly simulation; the current simplifications (for example Tuscany grouped under the Papal sphere) are intentional and documented. Real historical names are used; art and writing remain original.
- **Licence:** CC BY-NC-SA 4.0 + source-availability requirement, gratis (no sales, fees, paywalls, ad-gating). Derivatives must use the same terms. Third-party components keep their own licences; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **Dependencies and data:** MIT / Apache-2.0 / BSD / zlib / CC0 / public-domain-compatible only. Do not add GPL or CC BY-SA code, assets or data. Keep source available and the project free. New map/geodata must be public-domain or compatibly licensed, and recorded in [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md).
- **3D campaign map from day one.** The campaign map stays a real 3D terrain map; do not replace it with a 2D placeholder. Battles are 3D too.
- **Keep simulation headless.** `src/world.*` (and future `campaign/`, `battle/` sim code) must not depend on raylib, DOM, or rendering. The client samples simulation state.
- **No fabricated claims.** Do not describe auto-resolve as a 3D battle, and do not claim features, save support, or historical completeness that are not implemented.

## Build, run, test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
./build/italian-wars
ctest --test-dir build --output-on-failure
```

Raylib 5.5 is fetched by CMake on the first configure. The local reference checkout can be used offline with `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=<path>`.

Headless-only build:

```sh
cmake -S . -B build-tests -DITALIAN_WARS_BUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build-tests -j4
./build-tests/italian-wars_tests
```

Screenshots:

```sh
./build/italian-wars --screenshot out.png --select 1
./build/italian-wars --screenshot out.png --select 1 --army
xvfb-run -a -s "-screen 0 1600x900x24" env LIBGL_ALWAYS_SOFTWARE=1 \
    ./build/italian-wars --screenshot docs/screenshots/campaign-map.png --select 1
```

## Layout

- `src/world.hpp`, `src/world.cpp` — deterministic campaign model, Italian map loading, factions, movement, AI, auto-resolve, turns. No raylib.
- `src/italy_map.hpp` — generated 160 x 160 Italy map: elevation vertices, province cells, seed cells. Do not hand-edit; regenerate with `tools/build_italy_map.py`.
- `src/main.cpp` — raylib client: terrain/water, settlements, 3D army markers, labels, camera, picking, UI, campaign actions, turn loop. Split into `render/`, `ui/`, `campaign/`, `battle/` as it grows.
- `tests/` — headless tests linked against `italian_wars_core`.
- `assets/` — original assets plus third-party fonts. `assets/fonts/LICENSE-DejaVu.txt`.
- `tools/` — map-generation script and data provenance.
- `docs/` — design, data sources, clean-room notes, screenshots.
- `third_party/` — third-party license texts.

## Style and guardrails

- C++20, `-Wall -Wextra -Wpedantic`; keep new warnings at zero. Avoid `rand()` and wall-clock time in simulation code.
- Keep the UI readable: faction colour, big settlement labels, few numbers. 1600×900 is the reference layout; keep 1024×640 usable.
- raylib text currently loads the default font character set (ASCII). Avoid non-ASCII glyphs in in-game text unless you also load those codepoints.
- Original art direction: original low-poly 3D settlements, armies, terrain shaders, UI and writing. Real historical place/person names are fine; never copy Total War UI, models, icons or text.
- Map rules: Natural Earth public-domain coastline; relief is a stylised original Alpine/Apennine model; 12 provinces and 4 factions; player France; capitals France/Milan, Venice/Venice, Papal/Rome, Spain/Naples. Keep the map playable and connected by land; no naval layer yet.
- Campaign rules: one army per faction, one move per season, attacks auto-resolve until the 3D battle layer exists; muster at the capital; AI acts on End Turn; victory by holding all enemy capitals; defeat if the player's capital falls.
- Any new third-party asset needs its license recorded in `THIRD_PARTY_NOTICES.md` (and `docs/DATA_SOURCES.md` for geodata), with a copy of the license if required.
- If you add a feature, add or extend a headless test where the rule allows it, and update the screenshot/docs if the visible game changes.
- Keep the project runnable at every commit: build + tests should pass before calling work done.
