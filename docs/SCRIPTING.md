# Mod scripting — Squirrel API 1

The Italian Wars embeds [Squirrel 3.2](https://github.com/albertodemichelis/squirrel) (MIT) as its behaviour layer. This is an **original, small API** for mods — it is not REX's API and does not claim REX script compatibility.

This first slice is deliberately narrow: two event hooks, read-only game queries and two safe actions. Scripts run in the headless simulation path; the game client only displays the resulting state and messages. Script **state is not saved** and hooks are not run on load in this slice — derive behaviour from the exposed game state.

## Table of contents

1. [Layers and the mod folder](#1-layers-and-the-mod-folder)
2. [Enabling scripts in a mod](#2-enabling-scripts-in-a-mod)
3. [How scripts load and run](#3-how-scripts-load-and-run)
4. [Hooks](#4-hooks)
5. [API reference](#5-api-reference)
6. [Examples](#6-examples)
7. [Sandbox, determinism and limits](#7-sandbox-determinism-and-limits)
8. [Tooling and validation](#8-tooling-and-validation)
9. [Current status and roadmap](#9-current-status-and-roadmap)
10. [Index](#10-index)

## 1. Layers and the mod folder

- **C++ core** — simulation rules, determinism, battle tick, saves, UI.
- **JSON content** — powers, provinces, building lines, characters, company types and assets (see [MODDING_PLAN.md](plans/MODDING_PLAN.md)).
- **Squirrel scripts** — event behavior; no compiler needed.
- **Source forks** — deep engine changes/total conversions.

A mod folder looks like:

```
mods/my-mod/
  mod.json
  data/scenario.json
  assets/...            (optional; per-file overlay)
  scripts/events.nut    (optional; API 1)
```

## 2. Enabling scripts in a mod

In `mod.json`:

```json
{
  "schema_version": 1,
  "scripts": ["scripts"],
  "script_api": 1
}
```

- `scripts` is an optional list of script files or folders relative to the mod folder. Folders are scanned for `*.nut` files (non-recursive, sorted). Declared paths must exist and must be inside the mod folder.
- `script_api` is optional and defaults to `1`; any other value is rejected by the loader. The engine supports API 1.
- `scripts` is accepted by `iwmod validate-mod`; use `iwmod script-check --mod <dir>` to compile them without opening a window.

## 3. How scripts load and run

- With one or more `--mod` arguments (see [README.md](../README.md)), scripts from every mod in the resolved load order are compiled into one Squirrel VM. Later scripts can redefine hook functions (last definition wins), just as later asset files override earlier ones.
- Script files are read by the C++ engine and compiled from memory. Squirrel's standard libraries (`sqstdlib`: file, IO, system, time, etc.) are **not built or registered**. Only the core Squirrel base library plus the API below exist.
- The same VM runs all scripts. Scripts must not rely on closure/global state surviving a save/load; see [Sandbox, determinism and limits](#7-sandbox-determinism-and-limits).
- Scripts are loaded before the window opens; a compile error or a declaration problem exits with `SCRIPT: ...` and a non-zero exit code. They are not loaded from the base game (only from mods).

## 4. Hooks

Define a global function with one of these exact names:

| Hook | Called | Notes |
|---|---|---|
| `on_scenario_start()` | After a new campaign is created, and after a restart | Not called when loading a save in this slice. Chatty messages here may be replaced by AI turn events later. |
| `on_turn_end()` | After the player's End Turn (AI phase, construction, sieges and the turn advance have happened) | Messages appended with `send_message` appear in the end-turn toast alongside normal events. |

Both are called with no arguments. A hook that is not defined is ignored. A runtime error aborts that hook, logs `SCRIPT: ...`, and the game continues.

## 5. API reference

All functions are global. Factions and provinces are integer ids as used by the game; the helper `get_api_version()` returns `1`.

### Queries (read-only)

| Function | Returns |
|---|---|
| `get_api_version()` | `1` |
| `get_turn()` | current turn number |
| `get_year()` | current year |
| `get_season()` | `0` Spring, `1` Summer, `2` Autumn, `3` Winter |
| `get_season_name()` | `"Spring"`, `"Summer"`, `"Autumn"`, `"Winter"` |
| `get_player_faction()` | player's faction id |
| `get_result()` | `0` ongoing, `1` victory, `2` defeat |
| `get_faction_count()` | number of factions (4 in this slice) |
| `get_province_count()` | number of provinces (12 in this slice) |
| `get_faction_name(faction)` | power name |
| `get_faction_treasury(faction)` | treasury in gold |
| `get_faction_income(faction)` | income per turn |
| `get_faction_province_count(faction)` | owned provinces |
| `get_faction_army_count(faction)` | living field armies |
| `get_province_name(id)` | region name (e.g. `"Lombardy"`) |
| `get_province_settlement(id)` | settlement name (e.g. `"Milan"`) |
| `get_province_owner(id)` | owning faction id |
| `get_province_garrison(id)` | garrison strength |

Invalid ids and wrong argument types produce a Squirrel error caught by the engine.

### Actions

| Function | Effect |
|---|---|
| `send_message(text)` | Appends a message to `World.last_events`; the end-turn toast shows the last message (and counts older ones). Keep messages short. |
| `add_treasury(faction, amount)` | Adds an integer amount to a faction's treasury, clamped to `0..1000000000`. Negative amounts are allowed but cannot make the treasury negative. |

There are intentionally **no** file, network, process, clock, random, eval or save functions exposed. `print` exists from Squirrel's base library and writes to stderr with a `[script]` prefix; it is for debugging only.

## 6. Examples

The sample mod at `tools/iw_examples/sample-mod/scripts/events.nut`:

```squirrel
function on_scenario_start() {
    send_message("Sample mod: " + get_faction_name(get_player_faction()) + " begins in " +
                 get_season_name() + " " + get_year() + ".");
}

function on_turn_end() {
    if (get_turn() == 2) {
        send_message("Sample mod: the first full turn has ended.");
    }
}
```

A one-time treasury event derived from world state (no saved script state):

```squirrel
function on_turn_end() {
    // At the end of turn 1, the player's treasury has just received income.
    if (get_turn() == 2 && get_faction_treasury(get_player_faction()) < 100) {
        add_treasury(get_player_faction(), 50);
        send_message("A Florentine banker extends the Republic a loan.");
    }
}
```

This is why the first slice encourages conditions based on `get_turn()`, `get_year()` and other world state: script globals are not persisted.

## 7. Sandbox, determinism and limits

- **No Squirrel standard libraries** are built except the core language/base library. File, IO, OS, process, time and network libraries are absent. Only the API above is registered.
- **Step budget:** each script file load and each hook call has a 200,000-step VM budget. Exceeding it raises `script step budget exceeded` and unwinds through Squirrel's error path. A tight `while(true) {}` is stopped (covered by a C++ test).
- **No script state in saves:** closures/globals are not serialized. Saves load without running hooks in this slice. Do not rely on a global flag to remember that an event fired; use world state or wait for a later script-state/save slice.
- **No per-frame hooks:** scripts run at scenario start and turn end, not in the battle tick or per frame. This protects performance and determinism.
- **No OS randomness/clock:** the exposed API has none. If scripts need randomness later, the engine should provide a seeded RNG; do not use `time`/`rand` (they are not registered).
- **No native code:** scripts cannot load DLLs/so files. A native C ABI plugin SDK is not part of this slice (see the design discussion; optional later).
- **Errors:** compile errors stop mod loading with a clear message; runtime errors abort the hook and are logged; a missing hook is fine.
- **Save policy:** the game is WIP; previous saves are best-effort. Script state is not part of v8 saves.

## 8. Tooling and validation

- `python3 tools/iwmod.py validate-mod mods/<id>` — manifest/path/engine/script_api checks (does not compile `.nut` files).
- `python3 tools/iwmod.py script-check --mod mods/<id>` — runs the built Linux game with `--check-scripts`, compiles scripts and reports files, with no window. Repeat `--mod` in load order.
- `python3 tools/iwmod.py run -- --mod mods/<id>` — run the game with the mod.
- `python3 tools/iwmod.py new-mod "My Mod" --id my-mod` — scaffolds a folder including a sample `scripts/events.nut`.
- Engine direct: `./build-release/italian-wars --check-scripts --mod mods/<id> ...`.
- `tools/iwmod.py capabilities --json` lists `script-check` and the save versions.

## 9. Current status and roadmap

**Shipped (API 1, first slice):** Squirrel 3.2 vendored (MIT, core only), hooks `on_scenario_start`/`on_turn_end`, read queries listed above, `send_message`/`add_treasury`, step budget, sandbox without stdlib, sample script, `script-check` tooling, C++ tests.

**Not yet:**

- Persistent script state / event flags in saves.
- More hooks: turn start, province captured, battle resolved, construction complete, character events, diplomacy/agents/fleets (features that do not exist yet).
- Scriptable AI/diplomacy/custom rules; only event behavior is exposed now.
- Native C ABI plugins, C#, or DLL injection — deliberately out of scope.
- API compatibility promises: API 1 is WIP; expect changes and use `script_api` to gate future versions.

## 10. Index

| Section | Link |
|---|---|
| Layers and mod folder | [1](#1-layers-and-the-mod-folder) |
| Enabling scripts | [2](#2-enabling-scripts-in-a-mod) |
| Loading and running | [3](#3-how-scripts-load-and-run) |
| Hooks | [4](#4-hooks) |
| API reference | [5](#5-api-reference) |
| Examples | [6](#6-examples) |
| Sandbox/limits | [7](#7-sandbox-determinism-and-limits) |
| Tools | [8](#8-tooling-and-validation) |
| Status/roadmap | [9](#9-current-status-and-roadmap) |
