# Plans and night-shift index

This folder holds the long-range plans for turning **The Italian Wars** from a complete small game into a moddable historical grand-strategy **engine**, plus the night-shift log and tooling plans. The short-term gameplay roadmap stays in [../ROADMAP.md](../ROADMAP.md).

## Table of contents

1. [How to read these plans](#how-to-read-these-plans)
2. [Plan index](#plan-index)
3. [Status and conventions](#status-and-conventions)
4. [Current assessment](#current-assessment)
5. [Night-shift log](#night-shift-log)
6. [Open decisions](#open-decisions)

## How to read these plans

- **Engine plan** — the target architecture and phase sequence.
- **Modding plan** — what a mod is, the content model, load order, compatibility and licensing.
- **Tools plan** — CLI, GUI, auto-build and agent-facing tools.
- **Conversion plan** — importers and the Total War/REX/Rome Remastered conversion question.
- **Feature backlog** — the "everything from the Total War family" inventory, prioritised.
- **Night log** — what was actually done, tested, released and cleaned up each shift.

Each document has its own table of contents and index tables. Plans are working documents, not release promises; update them in the same commit as the code or decision they describe.

## Plan index

| # | Document | What it answers | Owner track |
|---|---|---|---|
| P0 | [ENGINE_PLAN.md](ENGINE_PLAN.md) | What engine are we building, in what order, with what acceptance gates? | Lead/architecture |
| P1 | [MODDING_PLAN.md](MODDING_PLAN.md) | What is a mod, what can be changed, how is it loaded/validated, and what are the licence boundaries? | Engine/content |
| P2 | [TOOLS_PLAN.md](TOOLS_PLAN.md) | Which CLI/GUI/agent tools exist or are planned (the M2TW Auto Build Tool analogue)? | Tooling |
| P3 | [CONVERSION_PLAN.md](CONVERSION_PLAN.md) | How do imports work, and why are Total War/REX/Rome Remastered converters gated? | Conversion |
| P4 | [FEATURE_BACKLOG.md](FEATURE_BACKLOG.md) | Which features from the Total War family, REX and M2EX do we want, and in what priority? | Game design |
| P5 | [NIGHT_LOG.md](NIGHT_LOG.md) | What did the night shift actually ship, test and clean? | Log |

## Status and conventions

- Status values: **done** (shipped and tested), **in progress**, **planned**, **research** (needs investigation or a decision), **gated** (blocked on a user/legal/architecture decision).
- Priority: **P0** must-have foundation, **P1** high-value next, **P2** later, **P3** long-term/far-future. P0 here is engine-foundation priority, not the game's current release scope.
- "Total War", "REX", "M2EX" and game titles are used only as feature references. No code, assets, data, text or maps from those games may be copied; all implementation is original and clean-room.
- The current hard constraints from the user: no reverse engineering, no Total War assets, original game and assets. The current licence is **CC BY-NC-SA 4.0 + source availability** for original work. Any change to those rules needs an explicit decision recorded in [NIGHT_LOG.md](NIGHT_LOG.md) or an ADR in this folder.
- Tests are the contract: a feature without a headless test (or a documented manual check for visual/input code) is not done.

## Current assessment

The goal makes sense as a **multi-release engine program**, not as a single to-do item.

- It is actionable if split into phases: plans/tooling → data-driven content → mod SDK and loader → content/asset pipeline → feature depth → import framework → optional legacy converters.
- "Better than every Total War / REX / M2EX" is a direction and a quality bar, not a verifiable claim. The plans turn it into measurable engine properties: content coverage and reload, validation and error messages, deterministic tests, build/test automation, documented schemas, branch/packaging workflow, performance and clean-room provenance.
- "Add every feature from every Total War game" is an open-ended backlog. [FEATURE_BACKLOG.md](FEATURE_BACKLOG.md) records the inventory; it is explicitly not a promise to replicate any specific game.
- Total War/REX/Rome Remastered mod conversion conflicts with the standing **no reverse engineering** and **no Total War assets** rules. It is recorded as **gated** at the end of the conversion plan; no converter work has started. A decision is needed before any work on that class of tool.
- The night-shift foundation is shipped (v1.11.0): plans plus CLI/GUI tools. v1.38.0 adds the settlement UI redesign, F1 field manual, icon-first shell and Retrain; v1.40.0 adds single-soldier unit cards, the unit-detail scroll and realistic public-domain unit/building art. Since then, scenario data loading for powers (2–8 from v1.34.0), provinces, campaign files, additive patches, the building catalogue, companies, characters and character content (v1.12.0–v1.34.0), `--campaign`, `--mod` loading, `--check-scenario`, asset overlays/load order, Squirrel scripting, the v1.35.0 terrain fog overlay/hidden settlement models and the v1.36.0 explored-memory fog/saved exploration are implemented within fixed limits. This is not yet a full conversion pipeline: powers are data from v1.34.0 (2–8; base four, five in the 1521 example), the company catalogue from v1.32.0 (1–16 types over four engine archetypes, with four cards/models and 16-type/14-strength caps), additive patches/patch-only/campaign-only mods arrived in v1.33.0 (content sections only, no deletion/reorder, character family links index-sensitive), while provinces (twelve), the Italy map/custom maps, per-campaign victory conditions/starting-army compositions, per-campaign patch files and new engine battle mechanics/art remain fixed; campaign files are full scenarios with validated ids/titles/birth years (campaign title shown on the start screen; other branding fixed), campaign-only mods are possible and `--check-scenario` validates merged content, and there is no in-game chooser; the building catalogue has closed effects, first-three legacy slots and only three base card artworks; the built-in family fallback is still code. The current guides are [POWERS.md](../POWERS.md), [ADDONS.md](../ADDONS.md), [UNITS.md](../UNITS.md), [CAMPAIGNS.md](../CAMPAIGNS.md), [CONTENT_MODDING.md](../CONTENT_MODDING.md) and [CONSTRUCTION.md](../CONSTRUCTION.md); variable provinces and map geometry or further battle depth are next (the v1.37.0 field multi-army support and v1.36.0 explored-memory fog are in; settlement/siege multi-army support, AI fogging and 2D map fog remain), and the remaining limits.
- The current CC BY-NC-SA + source-availability licence is unusual for an engine people would write third-party mods for. It can support open, non-commercial mods, but broad engine adoption likely needs a deliberate licence decision (for example a software licence for engine code and a separate content policy). Nothing is changed without the user's choice.

## Night-shift log

The running record is in [NIGHT_LOG.md](NIGHT_LOG.md). It records scope, tests, releases, tool checks and storage.

## Open decisions

| ID | Decision | Why it matters | Default until decided |
|---|---|---|---|
| D1 | Revisit the "no reverse engineering / no Total War assets" rule for user-owned Total War/REX/Rome Remastered mods? | Converters for those mods would require reading proprietary formats and handling third-party assets; conflicts with the current hard constraint. | **No reverse engineering; no Total War assets.** Only open/own formats. |
| D2 | Licence for a reusable engine + mods (current CC BY-NC-SA + source availability vs a software licence plus content terms)? | Mod authors and engines need predictable, compatible terms; NC/share-alike may limit adoption. | Keep current licence until the user decides. |
| D3 | Which external total-conversion properties are the design references (REX, M2EX, Rome Remastered, others)? | Determines feature inventory, import formats and acceptance examples. | Use the public names in the backlog; no proprietary data. |
| D4 | How far should mods go — data packs only, scripts, or a full code SDK/fork model? | Drives sandbox, load order, save compatibility and validation work. | Start with data/asset packs and source forks; see MODDING_PLAN. |

See [NIGHT_LOG.md](NIGHT_LOG.md) for the current date-stamped state of these decisions.
