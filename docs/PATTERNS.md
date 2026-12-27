# Game Programming Patterns review

This is a short, honest review of The Italian Wars against Robert Nystrom's *Game Programming Patterns* (<https://gameprogrammingpatterns.com/contents.html>), read while adding the auto-updater. It is a map of what is already used, what is deliberately not used at this scale, and what could change if the game grows. It is not a claim that every pattern in the book is implemented.

## Patterns already in the code

| Pattern | Where it appears | Notes |
|---|---|---|
| **Game Loop** | `run_start_screen`, the campaign loop and `run_battle_screen` in `src/main.cpp` | raylib supplies the frame loop; the game polls input, updates, renders and runs at 60 FPS. The campaign is turn-based but the title/map/battle screens still animate and respond every frame. |
| **Update Method** | `update_battle` in `src/battle.cpp`; `update_audio` and the per-frame clients | Battle companies are simulated one company at a time from one loop. Companies are homogeneous structs, so a component hierarchy would be more machinery than this slice needs. |
| **State** | `UpdateState` in `src/updater.cpp`; `BattleOutcome`; the `PendingAttack` modal in the client | The updater is an explicit state machine: Idle -> Checking -> Downloading -> Ready / UpToDate / Failed. The UI reads a snapshot instead of changing the worker; the background worker changes state instead of the render loop. This follows the book's advice to prefer one explicit state over a pile of booleans. |
| **Type Object** | `BattleUnitStats` selected by `BattleUnitType` in `src/battle.cpp`; province/faction tables in `src/world.cpp` | Unit kinds share stats through a data lookup rather than a subclass per type. Province and map data are table/header data. |
| **Command (partial)** | `order_army_move`, `order_attack`, `order_move_company` etc. are funnelled through a small number of action functions | These are commands in the general sense (UI calls an action), but there is no command object, undo stack or replay log. The turn state and seeded randomness make the campaign deterministic, so a future replay/undo layer could be added without changing the rules. |
| **Flyweight/data sharing** | Shared unit stats, army-name tables and map data | There are few objects, so sharing is mostly about keeping stats/data in one place rather than memory pressure. |
| **Data Locality (small-scale)** | `std::vector<BattleUnit>`, `std::vector<Army>` and the company vectors are walked linearly | At the base four company blocks a side (and up to sixteen data types from v1.32.0) this is irrelevant to performance; it is listed because the data is already contiguous and iterated, which leaves room for a larger battle later. |
| **Service Locator (light)** | `g_fonts`, `g_art`, `g_audio`, `g_scene` in `src/main.cpp` | The client's assets/audio are effectively global services. The book warns that this hides dependencies; for a single-client small game it avoids threading a context through every draw helper. The game rules (`World`, `Battle`) do not depend on these globals and are instantiated directly in headless tests. If the client grows, pass a context struct instead. |

## Deliberately not used (yet)

- **Singleton:** the campaign world and battle are values passed explicitly; the headless tests create several worlds. The client globals above are the only shared state, and they are client services, not a world singleton.
- **Component / ECS:** the battle has four engine archetypes and 1–16 data company types with homogeneous unit data; an ECS would add indirection without helping the current rule set. Revisit if artillery, detachments or per-soldier state arrive.
- **Observer / Event Queue:** the AI and battle routines currently return strings/events that the client buffers into a toast. That is a simple event list. A proper event queue would be the next step if events need to trigger animations, sound or multiple listeners; the auto-updater check is polled from the title screen for the same reason (one consumer, no need for an event bus).
- **Command objects / undo:** the campaign is turn-based and deterministic, but actions are immediately applied. A command queue becomes worthwhile when turn resolution needs animation or replay.
- **Double Buffer:** no simulation is interpolated between frames; the campaign is discrete and the battle renders current positions directly.
- **Bytecode / Subclass Sandbox / Prototype:** no data-driven behaviour scripts or cloned entity prototypes; not needed for this rule set.
- **Dirty Flag:** the world is small and recomputed when displayed; no cached derived state to invalidate.
- **Object Pool / Spatial Partition:** at most sixteen data company types a side (base four), brute-force nearest-target scans are clear and fast enough. Revisit with larger battles.
- **Service Locator for game rules / Save system:** the save format and rules are plain functions and a `World` value, not global services.

## Auto-updater design notes (applied in v1.0.2)

- The network check, download, unpack and staging run on a **background thread**, never in the render loop. The title screen polls `update_status()` once per frame. This is the book's "don't block the game loop" concern, implemented with a worker and a mutex-protected snapshot.
- The updater is a **small state machine** (`Idle`, `Checking`, `Downloading`, `Ready`, `UpToDate`, `Failed`) rather than a set of booleans. `U` is only accepted in `Ready`.
- The **Game Loop** remains the only place that mutates UI state; the worker only publishes a state/version snapshot. The install step exits the title loop and lets a detached helper wait for the process, copy the staged package, and start the new version. The Windows helper uses PowerShell hidden via `CreateProcess`; the Linux helper is a small `sh` script using `setsid`.
- **Not done:** no event queue for update progress, no download progress bar, no checksum/signature verification, no automatic install without the `U` confirmation. Those are the honest limits of this pass.

## Reference

- *Game Programming Patterns* table of contents and chapters: <https://gameprogrammingpatterns.com/contents.html> (Game Loop, Update Method, State, Command, Type Object, Service Locator, Observer, Event Queue, Component, Data Locality, etc.).
- The review above uses only the pattern names and ideas; it does not copy the book's text.
