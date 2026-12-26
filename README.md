# Siltcrown

**A 3D grand-strategy game inspired by the classic Total War formula: a turn-based campaign map, real-time battles, and an original world built from scratch.**

*Working title. Siltcrown is an original project; it is not affiliated with, endorsed by, or derived from Creative Assembly, SEGA, or any Total War game.*

![Siltcrown's 3D campaign map](docs/screenshots/campaign-map.png)

## Status

**v0.1.0 — first vertical slice (campaign map).** The 3D campaign map is playable: four factions, twelve provinces around the Silt Sea, 3D settlements and army banners, an orbitable map camera, province inspection, seasonal turns, treasury income, and an End Turn loop. Battles, army movement, AI and saves come next. See [docs/DESIGN.md](docs/DESIGN.md) for the Release 1 target.

This is a free/gratis, source-available game. See [Licence](#licence).

## The world

The Silt Sea is an inland sea ringed by a broken continent. Four powers hold its shores:

| Power | Seat | Colour | Character |
|---|---|---|---|
| **Reed Court** | Ninnu | teal | Old river kingdom of levees, priests and archers |
| **Bronze Host** | Tarkhun | ochre | Mountain cities of bronze-clad heavy infantry |
| **Wind Confederacy** | Ordu | rust | Horse clans of the southern steppe |
| **Salt League** | Veyr | blue | Harbour league of marines, mercenaries and coin |

The map, names, factions, settlements and every visual are original assets. No Total War files, data, maps, models, UI or audio are used. No reverse engineering was done for this project.

## Play

```sh
./run.sh
```

Or build manually:

```sh
sudo apt install build-essential cmake ninja-build libasound2-dev \
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
./build/siltcrown
```

Requirements: C++20 compiler, CMake ≥ 3.20, and network access the first time so CMake can fetch raylib 5.5. Tested with GCC 13.3, CMake 3.28 and raylib 5.5 on Linux.

### Controls

| Input | Action |
|---|---|
| Right mouse drag | Orbit the campaign camera |
| Mouse wheel | Zoom |
| W A S D / arrow keys | Pan |
| Left click a province | Inspect it |
| Esc | Clear selection |
| End Turn button | Advance the season, collect income |
| Window close | Quit |

Useful development flags:

```sh
./build/siltcrown --select 0                       # start with Ninnu selected
./build/siltcrown --screenshot out.png --select 0  # render a frame and exit
```

The screenshot helper needs a display; under Xvfb:

```sh
xvfb-run -a -s "-screen 0 1600x900x24" \
    env LIBGL_ALWAYS_SOFTWARE=1 ./build/siltcrown \
    --screenshot docs/screenshots/campaign-map.png --select 0
```

## Tests

```sh
ctest --test-dir build --output-on-failure
```

The headless world tests cover deterministic map generation, province ownership, land/sea classification, settlement placement, seasonal turns and income.

## Project layout

```
src/world.hpp       Campaign map data model and world generation API (no raylib)
src/world.cpp       Deterministic heightfield, province seeds, factions, armies, turns
src/main.cpp        raylib 3D client: terrain, water, settlements, UI, camera, input
tests/              Headless world tests
assets/fonts/       DejaVu fonts (third-party, licensed separately)
docs/               Design, inspiration notes, screenshots
CMakeLists.txt      C++20 + raylib build, tests
```

## Release 1

The first release is planned as a small, complete game:

- 3D campaign map from day one (no 2D fallback), with visible terrain, provinces, settlements, armies and borders.
- Turn-based campaign: move armies, recruit, manage income, resolve or fight battles, win by taking the enemy capitals.
- 3D real-time battles: low-poly soldiers in formations, flanking, morale, charges, routs and auto-resolve.
- Original low-poly art, sound and UI; no Total War assets.
- Public source under the licence below.

See [docs/DESIGN.md](docs/DESIGN.md) and [docs/INSPIRATION.md](docs/INSPIRATION.md), and read [AGENTS.md](AGENTS.md) before making changes.

## Licence

**Siltcrown** is licensed under **CC BY-NC-SA 4.0 plus a source-availability requirement** — the same terms used by the author's other public projects. In short: free to use, copy, share and adapt; derivatives must use the same terms; complete source must be available to recipients; nothing may be sold, charged for, paywalled or ad-gated. Read the full [LICENSE](LICENSE) for the exact terms and the legal code.

Third-party components (raylib, DejaVu fonts, build tooling) keep their own licences; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and [assets/fonts/LICENSE-DejaVu.txt](assets/fonts/LICENSE-DejaVu.txt).

This is free/gratis, source-available and share-alike. It is not OSI/FSF "open source" in the strict sense, because of the non-commercial and no-price terms; the project describes itself that way honestly.

Built with human direction and AI assistance (DeepSeek).
