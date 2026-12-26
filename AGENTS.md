# AGENTS.md — working on Siltcrown

Read [docs/DESIGN.md](docs/DESIGN.md), [docs/INSPIRATION.md](docs/INSPIRATION.md) and [LICENSE](LICENSE) before making changes.

## Non-negotiables

- **Original game, original assets.** No Total War / Creative Assembly / SEGA code, data, maps, UI, models, textures, audio, names or icons. No reverse engineering of their executables or files.
- **Do not copy from the reference engine sources.** The locally available M2TW/RTW Resurrected sources and the `rex-m2ex-offshoot` fork are read-only inspiration. No code, assets, map data or text from them may enter this repository.
- **Licence:** CC BY-NC-SA 4.0 + source-availability requirement, gratis (no sales, fees, paywalls, ad-gating). Derivatives must use the same terms. Third-party components keep their own licences; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **Dependencies:** MIT / Apache-2.0 / BSD / zlib / CC0-compatible only. Do not add GPL or CC BY-SA code/assets. Keep source available and the project free.
- **3D campaign map from day one.** The campaign map stays a real 3D terrain map; do not replace it with a 2D placeholder. Battles are 3D too.
- **Keep simulation headless.** `src/world.*` (and future `campaign/`, `battle/` sim code) must not depend on raylib, DOM, or rendering. The client samples simulation state.

## Build, run, test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
./build/siltcrown
ctest --test-dir build --output-on-failure
```

Raylib 5.5 is fetched by CMake on the first configure. The local reference checkout can be used offline with `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=<path>`.

Screenshots:

```sh
./build/siltcrown --screenshot out.png --select 0
xvfb-run -a -s "-screen 0 1600x900x24" env LIBGL_ALWAYS_SOFTWARE=1 \
    ./build/siltcrown --screenshot docs/screenshots/campaign-map.png --select 0
```

## Layout

- `src/world.hpp`, `src/world.cpp` — deterministic campaign model and world generation. No raylib.
- `src/main.cpp` — raylib client: terrain/water, settlements, 3D labels, camera, picking, UI, turn loop. Split into `render/`, `ui/`, `campaign/`, `battle/` as it grows.
- `tests/` — headless tests linked against `siltcrown_core`.
- `assets/` — original assets plus third-party fonts. `assets/fonts/LICENSE-DejaVu.txt`.
- `docs/` — design, clean-room notes, screenshots.
- `third_party/` — third-party license texts.

## Style and guardrails

- C++20, `-Wall -Wextra -Wpedantic`; keep new warnings at zero. Avoid `rand()` and wall-clock time in simulation code.
- Keep the UI readable: faction colour, big labels, few numbers. 1600×900 is the reference layout; keep 1024×640 usable.
- raylib text currently loads the default font character set (ASCII). Avoid non-ASCII glyphs in in-game text unless you also load those codepoints.
- Use original names and art direction. The world is an original ring continent around the Silt Sea with four factions; do not reuse "The Broken Shore" or Total War names.
- Any new third-party asset needs its license recorded in `THIRD_PARTY_NOTICES.md` and a copy of the license if required.
- If you add a feature, add or extend a headless test where the rule allows it, and update the screenshot/docs if the visible game changes.
- Keep the project runnable at every commit: build + tests should pass before calling work done.
