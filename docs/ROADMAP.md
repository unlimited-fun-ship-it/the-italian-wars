# Roadmap

The Italian Wars is a small, finished Release 1. This is the informal order for the next feature batches, inspired by the parts of RTW/REX and M2TW/M2EX the player enjoys. Nothing here is a promise of a date; items are picked up in this order unless playtesting says otherwise.

## Shipped

1. **Release 1** — 3D campaign map, four powers, twelve provinces, campaign loop, 3D battles, saves, art/audio, Windows build, auto-updater.
3. **Renaissance interface and playtest fixes (v1.1.0)** — captured-province colour, A/D camera direction, title painting, walnut/vellum/gold UI.
4. **Generals and command (v1.2.0)** — named commanders per army, Command 1–5, province/pre-battle/battle UI, morale and auto-resolve effects, save v3, 1920x1080 layout check.
5. **Character traits and ancillaries (v1.3.0)** — traits (Bold, Cautious, Drillmaster, Sickly, Pious) and ancillaries (Warhorse, Spyglass, Chronicler, Reliquary) on each general; they modify effective Command and starting battle morale, are shown on the province panel and saved in v4.
6. **Family trees — first slice (v1.4.0)** — family groups for each power, spouses/children, ages shown by year, commander markers, and new generals drawn from available family candidates (historical pool first, then adult relatives). Press C or click FAMILY TREE. Family links are static period-flavoured data; full character records, marriage/death/succession remain follow-up work. See [FAMILY_TREES.md](FAMILY_TREES.md).
7. **Recruitment and unit rosters (v1.5.0)** — each army carries Pikes/Swords/Crossbows/Cavalry companies (one company = ten men); recruit individual companies at the capital for 8/9/9/12 gold, or Muster for a balanced reinforcement. Battles use the actual rosters, including the garrison's companies; losses scale rosters proportionally. Save v5 stores the companies; v1-v4 still load. See the README for costs, starting rosters and limits.
8. **Character records and succession (v1.6.0)** — permanent World-level Character records for generals, traits, ancillaries and family links; yearly aging, death, command succession (adult son → next available adult → Captain), marriages within each court and births; live family-tree view; save v6 stores all characters and general ids. Initial family data is period-flavoured drama, not a complete genealogy; player-arranged marriage and heir choice are not in yet. See [FAMILY_TREES.md](FAMILY_TREES.md).
9. **Construction and economy (v1.7.0)** — province Market/Walls/Barracks lines (levels 0–3) with upfront costs and 2–4 turn projects, one project per province; markets add income, walls add fortification/defenders, barracks enable recruitment away from the capital and discount companies. Build overlay (B/BUILD) and province building line; save v7 stores buildings. See [CONSTRUCTION.md](CONSTRUCTION.md).
10. **Sieges — first slice (v1.8.0)** — attacking a walled province opens SIEGE OF <province> with BOMBARD WALLS (B): spend the army's move to lower Walls by one, then storm or auto-resolve when breached. Walls already add defence and defender companies. No persistent siege state, relief, attrition or 3D wall assault yet. See [SIEGES.md](SIEGES.md).
11. **Stronger AI — development slice (v1.9.0)** — AI powers reinforce an army at their capital, proactively raise a second army when wealthy and start one province project per turn with a 40-gold reserve. They still attack cautiously, do not bombard walls and do not recruit individual companies outside Muster. Save v7 unchanged.
12. **Deeper sieges (v1.10.0)** — BESIEGE (S) begins a persistent siege; each End Turn lowers Walls then starves the garrison; with walls+garrison at 0 and no defending army the province surrenders and the army moves in; moving/assaulting/being destroyed ends it; relief by the ordinary attack path. AI does not start persistent sieges yet. Save v8 stores the siege target. See [SIEGES.md](SIEGES.md).
13. **Modding foundation (v1.11.0)** — long-range plans in [docs/plans/README.md](plans/README.md) (engine, modding, tools, conversion, feature backlog, night log); `tools/iwmod.py` CLI (build/test/package/doctor/storage/save inspector/manifest tools), `tools/iwmod_gui.py` IW Mod Studio, mod manifest schema, example manifest and tool tests.
14. **Engine Phase 1 — scenario/powers data (v1.12.0)** — `assets/data/italy_1508.json` drives start screen + campaign power names/armies/seats/colours/capitals/starting strengths/province counts/taglines/year/treasury; `--scenario <path>`; built-in fallback; `tools/scenario.schema.json` and `iwmod validate-scenario`; base-equivalence and modified-scenario tests. Still only 4 powers; provinces/buildings/units/characters/map remain in code; no full mod loader/overlay yet.
15. **Engine Phase 2A — province data (v1.13.0)** — the scenario `provinces` array drives the 12 provinces (id, name, settlement, owning power, base income, garrison, seed, starting Market/Walls/Barracks), with ownership/capital/count validation; `--scenario`, the start screen and save/load use it. Limits: exactly 4 powers and 12 provinces; buildings, companies, characters and map geometry still code. Save v8.
16. **Engine Phase 2B — building catalogue data (v1.14.0)** — `building_types` in `assets/data/italy_1508.json` drives the three building lines' names, 3-level costs/turns and per-level effects; build rules, AI, build overlay, income, walls and recruitment use the data. Limits: three fixed building lines, max level 3, fixed map. Save v8.
17. **Engine Phase 3A — data-only mod loader (v1.15.0)** — `--mod <dir>` loads `mod.json` + `data/scenario.json` after manifest/engine-range validation; `new-mod`, `validate-mod`, sample mod and scenario schema. Limits: one data-only mod; dependencies, asset overlay and scripts not yet. Save v8.
18. **Engine Phase 2C — initial-character data (v1.16.0)** — optional scenario `characters` array seeds the 45 initial characters (name, faction, birth year, command, can-command, gender, family links); family overlay, general assignment, lifecycle and save/load use them; absent falls back to the built-in family templates. Limits: map geometry and company/roster stats still code. Save v8.
19. **Engine Phase 2D — company/roster data (v1.17.0)** — scenario `companies` gives the four company types their names, short labels, battlefield names, recruit costs, default shares, battle stats and matchup rows; recruitment, rosters, battles and UI use the data. Limits: four fixed company types and order. Save v8.
20. **Engine Phase 3B — mod asset overlay (v1.18.0)** — `--mod` overlays a mod's `assets/` files (fonts/UI/audio) over base assets per file, with base fallback; missing files are harmless. Limits: one mod; dependencies/load order and scripts not yet. Save v8.
21. **Engine Phase 3B — mod load order and dependencies (v1.19.0)** — repeatable `--mod`; dependencies are auto-discovered and ordered, `load_after`/`load_before` hint order, every mod ships a complete scenario and the last-loaded scenario wins; asset overlays layer in load order. Limits: scripts and save metadata still not loaded. Save v8.
22. **Engine Phase 3C — Squirrel mod scripting, API 1 (v1.20.0)** — embedded Squirrel 3.2 core (MIT, no sqstdlib) with `on_scenario_start`/`on_turn_end` hooks, read queries and `send_message`/`add_treasury`; no file/IO/system/network/clock; 200k-step VM budget; script state is not saved; `--check-scripts` and `iwmod script-check`. Limits: two hooks, no scriptable AI/diplomacy/custom rules yet; API 1 WIP. Save v8.
23. **Faction maps (v1.21.0)** — start-screen two-column layout with the **Where the powers stand** locator (selected starting provinces/settlements, goal capitals, legend); campaign read-only faction map overlay via **V**/**FACTION MAP** with owner colours, labels, the player's capital and a province-count/treasury legend; shared 2D renderer from the Italy grid. Limits: Italy only, read-only, goals are the rival capitals; no fog/rivers yet. See [FACTION_MAPS.md](FACTION_MAPS.md). Save v8.
24. **Portraits, unit cards and building cards (v1.22.0)** — original generated art by `tools/build_cards.py` (Pillow): 56 character portraits (32 male, 24 female; 128×160), 4 unit cards and 3 building cards (160×112), no external/stock/AI images. Portraits use sex + an FNV-1a name hash (no save change; fallback medallion) and appear framed in the family tree, the pre-battle/siege dialog and the Army Roster; the BUILD overlay shows building cards; the battle selected-company panel uses framed unit cards; **R** or **ARMY ROSTER** opens the read-only Army Roster (general on the left; four company cards with count, men, melee/range, morale, charge; empty types dimmed; R/Esc closes). No rules, save format (v8) or data-model changes; the three building lines and four company types remain fixed. See [CARDS_AND_PORTRAITS.md](CARDS_AND_PORTRAITS.md).

## Engine and modding program

The engine/modding program runs alongside the gameplay roadmap. Start at the [plan index](plans/README.md): [engine architecture and phases](plans/ENGINE_PLAN.md), [mod model/schema](plans/MODDING_PLAN.md), [tools plan](plans/TOOLS_PLAN.md), [feature backlog](plans/FEATURE_BACKLOG.md) and [conversion plan](plans/CONVERSION_PLAN.md). Phase 1 (scenario/power data) shipped in v1.12.0; Phase 2A (province data) in v1.13.0, Phase 2B (building catalogue) in v1.14.0, Phase 3A (data-only mod loader) in v1.15.0, Phase 2C (initial-character data) in v1.16.0, Phase 2D (company/roster data) in v1.17.0, Phase 3B asset overlay in v1.18.0 and load order/dependencies in v1.19.0, Phase 3C Squirrel scripting (API 1) in v1.20.0, faction maps in v1.21.0 and portraits/unit/building cards in v1.22.0. The data-driven Phase 2 domains are complete for the fixed content limits. Next: rivers, then fog of war and the fixed-limit generalization; scripting stays at API 1 for now. Total War/REX/Rome Remastered converters are gated by the no-reverse-engineering/no-Total-War-assets constraints; see the conversion plan and decisions D1/D2.

## Next feature batches

1. **Diplomacy** — relations, peace/war/alliance, perhaps tribute; kept small and readable.
2. **Agents** — a small agent layer (e.g. captain/diplomat/spy-like roles) that supports the campaign without becoming a second game.
3. **Fleets and naval movement** — a later, larger change; the current campaign is mainland-only.
4. **Stronger AI** — dedicated relief/siege AI, individual recruitment, more aggressive army building, and less predictable campaigns; refine alongside the batches above.
5. **Siege presentation** — siege equipment/ammunition and a 3D wall/gate assault; the current siege is abstracted.

## Community

- GitHub Discussions is enabled: https://github.com/unlimited-fun-ship-it/the-italian-wars/discussions — use it for feedback, feature ideas, playtest reports and showing campaigns. A welcome thread covers the current state and this roadmap.

## Far future / experimental

- **Optional globe or spheroid campaign map.** The player has asked for an optional globe/spheroid view, and it is deliberately placed near the bottom of the list. It is a large rendering/camera/input and map-projection change; the default remains the current 3D Italian mainland map. If built, it should be a selectable globe mode, not a replacement that makes the flat relief map disappear. Not required for Release 1.

## Quality / presentation backlog

- More battle depth (artillery, objectives, campaign-terrain blending, stronger battle AI).
- Final sculpted 3D models/animations and more unit/building visual variety.
- More period UI art (laurels, painted panels, map decorations) and audio cues.
- 1920x1080 and larger-display UI scaling polish; 1600x900 and 1024x640 are checked reference layouts, and a 1920x1080 layout check is part of v1.2.0.
- Settings screen, key rebinding, save slots/autosave, checksum/signature verification for the updater.

## Design guardrails

- Keep the campaign readable: no busywork just to look like a bigger game.
- Original assets and clear provenance; no Total War assets or reverse engineering.
- Every rule change gets a headless test where feasible; UI/layout changes get a screenshot check at the reference resolutions.
