# The Italian Wars

**A 3D grand-strategy game inspired by classic historical war games, set in Italy at the start of the Italian Wars (1508).**

*An original project. It is not affiliated with, endorsed by, or derived from Creative Assembly, SEGA, or any Total War game, and it uses no Total War code, data, or assets.*

![The Italian Wars — 3D campaign map of Italy](docs/screenshots/campaign-map.png)

![The Italian Wars — 3D battle for Verona](docs/screenshots/battle.png)

## Status

**v0.3.0 — campaign and first 3D battle slice.** The 3D campaign map and campaign loop are playable: four powers, twelve provinces, a 3D map of the Italian mainland, moving armies, mustering, an AI turn, seasonal turns, income, and victory/defeat. A player attack now opens a **real-time 3D battle**: four companies a side, pike/sword/crossbow/horse matchups, flank and charge bonuses, morale, routs, pause and orders, and a result screen that returns losses and the province to the campaign. AI attacks still auto-resolve.

A manual Xvfb smoke test verified Select Army, attacking Verona, selecting a company, ordering an attack, running the battle to a result, returning to the campaign with Verona captured, End Turn and the AI event toast. The headless tests cover the campaign rules, the battle simulation and the campaign/battle handoff.

Still to come for Release 1: player auto-resolve fallback, save/load, faction selection, multiple armies, sound, and a final art/asset pass. See [docs/DESIGN.md](docs/DESIGN.md).

This is a free/gratis, source-available game. See [Licence](#licence).

## The world: Italy, 1508

The Italian Wars are about to pull Italy apart. Four powers hold the field:

| Power | Seat | Colour | On the map |
|---|---|---|---|
| **France** | Milan | royal blue | Piedmont, Lombardy, Liguria |
| **Venice** | Venice | sea green | Venetia, Verona, Friuli |
| **Papal States** | Rome | ivory and gold | Romagna, Tuscany, Latium |
| **Spain** | Naples | crimson | Naples, Apulia, Calabria |

Twelve provinces: **Piedmont** (Turin), **Lombardy** (Milan), **Liguria** (Genoa), **Venetia** (Venice), **Verona** (Verona), **Friuli** (Aquileia), **Romagna** (Bologna), **Tuscany** (Florence), **Latium** (Rome), **Naples** (Naples), **Apulia** (Bari), **Calabria** (Cosenza).

The player commands **France**. The campaign runs from spring 1508. Take Venice, Rome and Naples to win; lose Milan and the campaign is over.

This is a game, not a scholarly simulation: it follows the period at roughly the level of accuracy expected of historical war games. Tuscany is grouped under the Papal sphere for the four-power setup, the borders and cities are simplified, and several powers and events of the real Italian Wars are deliberately left out. The map uses the real Italian mainland coastline; the relief is a stylised Alpine/Apennine model.

All art, models, UI, writing and code are original. The coastline comes from the public-domain Natural Earth dataset — see [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md). No Total War files, maps, data, names, models, UI or audio are used, and no reverse engineering was done for this project.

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
./build/italian-wars
```

Requirements: C++20 compiler, CMake ≥ 3.20, and network access the first time so CMake can fetch raylib 5.5. Tested with GCC 13.3, CMake 3.28 and raylib 5.5 on Linux.

### Controls and the campaign

| Input | Action |
|---|---|
| Right mouse drag | Orbit the campaign camera |
| Mouse wheel | Zoom |
| W A S D / arrow keys | Pan |
| Left click a province | Inspect it |
| **Select Army** (province panel) | Choose the French army in that province |
| Click an adjacent province | March to a friendly province, or attack an enemy one (a player attack opens a 3D battle) |
| **Muster -35** (capital panel) | Spend 35 gold to add 4 strength at Milan |
| End Turn | Enemy powers act, income is collected, the season advances |
| Esc | Cancel army orders / clear selection |
| Window close | Quit |

Armies have one move per season. Player attacks are fought in a real-time 3D battle; AI attacks are resolved by the headless auto-resolve. If an army is destroyed, the capital can raise a new host with Muster.

### Battle controls

| Input | Action |
|---|---|
| SPACE | Start / pause / resume the battle |
| Left click one of your companies | Select it |
| Right click ground | Move the selected company there |
| Right click (or left click) an enemy company | Attack it with the selected company |
| Q | Order every active company to attack its nearest enemy |
| TAB | Cycle through your companies |
| MMB drag | Orbit the battle camera |
| Mouse wheel | Zoom |
| W A S D / arrow keys | Pan |
| Esc | Deselect |
| Continue (after the result) | Return to the campaign with the battle's losses and province result |
| Window close | Quit |

The first battle slice has four companies per side, drawn as original procedural low-poly formations: a pike block, a sword company, a crossbow company and a horse company. Pikes are strong against cavalry, cavalry is strong against crossbows, and flank/rear attacks and cavalry charges hit harder. Companies that lose their morale rout; once a side has no effective companies left, the battle ends. Starting the battle paused gives time to read the field and issue orders in Total War-style pause-and-command fashion. The battle terrain is a deterministic rolling field seeded from the encounter; the campaign map's province heightfield is not yet blended into it. Battles are currently available only when the player attacks; there is no player auto-resolve button yet.

Useful development flags:

```sh
./build/italian-wars --select 1                      # start with Lombardy/Milan selected
./build/italian-wars --select 1 --army               # ... and the French army selected
./build/italian-wars --screenshot out.png --select 1 # render a frame and exit
```

The screenshot helper needs a display; under Xvfb:

```sh
xvfb-run -a -s "-screen 0 1600x900x24" \
    env LIBGL_ALWAYS_SOFTWARE=1 ./build/italian-wars \
    --screenshot docs/screenshots/campaign-map.png --select 1
```

## Tests

```sh
ctest --test-dir build --output-on-failure
```

The headless tests cover deterministic world loading, province ownership, the Italian province graph, movement, auto-resolved attacks, mustering, the AI turn, seasonal turns, income, victory/defeat, the battle simulation (orders, victory/defeat, determinism) and the campaign/battle handoff.

Two test executables are built: `italian-wars_tests` (campaign) and `italian-wars_battle_tests` (battle).

## Project layout

```
src/italy_map.hpp   Generated map: elevation, province cells and seed cells
src/world.hpp       Campaign model and world API (no raylib)
src/world.cpp       Factions, provinces, armies, movement, AI, auto-resolve, turns
src/battle.hpp      Headless real-time battle model (no raylib)
src/battle.cpp      Battlefield, units, orders, morale, melee/missile, routs, result
src/main.cpp        raylib client: campaign map, 3D battle screen, UI, camera, input
tests/              Headless campaign and battle tests
tools/              The map-generation script (Natural Earth coastline -> header)
assets/fonts/       DejaVu fonts (third-party, licensed separately)
docs/               Design, data sources, clean-room notes, screenshots
CMakeLists.txt      C++20 + raylib build, tests
```

## Release 1

The first release is planned as a small, complete game:

- 3D campaign map from day one (no 2D fallback), with visible terrain, provinces, settlements, armies and borders.
- Turn-based campaign: move armies, muster, collect income, resolve or fight battles, win by taking the enemy capitals.
- 3D real-time battles: pike blocks, shot, horse and artillery in formation; flanking, morale, charges, routs, terrain; player auto-resolve still available.
- Campaign/battle handoff: a player attack opens a battle; losses and province ownership return to the campaign.
- Original low-poly art, sound and UI; no Total War assets.
- Public source under the licence below.

Current gaps toward that release: the battle layer is a first slice (four companies, four types, no artillery, no player auto-resolve button, no siege), player faction is fixed to France, there is no save/load, and faction selection, sound and the final art pass are still open.

See [docs/DESIGN.md](docs/DESIGN.md) and [docs/INSPIRATION.md](docs/INSPIRATION.md), and read [AGENTS.md](AGENTS.md) before making changes.

## Licence

**The Italian Wars** is licensed under **CC BY-NC-SA 4.0 plus a source-availability requirement** — the same terms used by the author's other public projects. In short: free to use, copy, share and adapt; derivatives must use the same terms; complete source must be available to recipients; nothing may be sold, charged for, paywalled or ad-gated. Read the full [LICENSE](LICENSE) for the exact terms and the legal code.

Third-party components (raylib, DejaVu fonts, Natural Earth data, build tooling) keep their own licences; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), [assets/fonts/LICENSE-DejaVu.txt](assets/fonts/LICENSE-DejaVu.txt) and [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md).

This is free/gratis, source-available and share-alike. It is not OSI/FSF "open source" in the strict sense, because of the non-commercial and no-price terms; the project describes itself that way honestly.

Built with human direction and AI assistance (DeepSeek).
