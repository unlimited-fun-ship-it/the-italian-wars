# Feature backlog — the Total War / REX / M2EX feature inventory

Status: **working backlog**, night shift 2026-12-26. This is an inventory and prioritisation tool, not a promise to reproduce any specific game. All work is original; no code/assets/data from Total War, REX or M2EX. See [README.md](README.md) for decisions and [ENGINE_PLAN.md](ENGINE_PLAN.md) for the phase sequence.

## Table of contents

1. [How to use this backlog](#1-how-to-use-this-backlog)
2. [Reference titles](#2-reference-titles)
3. [Status and priority legend](#3-status-and-priority-legend)
4. [Campaign map and movement](#4-campaign-map-and-movement)
5. [Settlements, construction and economy](#5-settlements-construction-and-economy)
6. [Recruitment, armies and war](#6-recruitment-armies-and-war)
7. [Characters and family](#7-characters-and-family)
8. [Diplomacy and agents](#8-diplomacy-and-agents)
9. [Battles and sieges](#9-battles-and-sieges)
10. [Naval](#10-naval)
11. [AI](#11-ai)
12. [Events, objectives and scenario rules](#12-events-objectives-and-scenario-rules)
13. [UI, UX, audio and accessibility](#13-ui-ux-audio-and-accessibility)
14. [Modding, tools and engine](#14-modding-tools-and-engine)
15. [Multiplayer and technical](#15-multiplayer-and-technical)
16. [REX / M2EX-specific research](#16-rex--m2ex-specific-research)
17. [Priority summary and next steps](#17-priority-summary-and-next-steps)
18. [Index of tables](#18-index-of-tables)

## 1. How to use this backlog

- Pick the highest-priority items that fit the current engine phase; do not add a feature as hard-coded C++ if it belongs in a content domain scheduled for Phase 1-2.
- Items with a **research** status need a written note (what it is, why we want it, how to implement it originally) before coding.
- "All features from all Total War games" is treated as this inventory; many items are intentionally broad. Split them into smaller tasks as they are scheduled.
- Dates are deliberately absent; the engine phase and release roadmap decide ordering.

## 2. Reference titles

Feature references: **Shogun** (2000), **Medieval: Total War**, **Rome: Total War**, **Medieval II: Total War**, **Empire: Total War**, **Napoleon: Total War**, **Shogun 2: Total War**, **Rome II: Total War**, **Attila: Total War**, **Total War: Warhammer I/II/III**, **Three Kingdoms**, **Troy**, **Pharaoh**, plus **Rome Remastered**, **REX** and **M2EX** as named total-conversion/mod references from the user. This list is for feature inspiration only; we have not inspected or imported any of their data.

## 3. Status and priority legend

| Code | Meaning |
|---|---|
| **done** | Shipped and tested in the current game |
| **partial** | A first slice exists; see the feature notes |
| **planned** | Wanted; not started |
| **research** | Needs a design/research note or a user decision |
| **gated** | Blocked on a licence/constraint decision (e.g. Total War conversion) |

P0 = foundation for the moddable engine; P1 = high-value next gameplay/engine; P2 = later; P3 = long-term/far-future. Priority is separate from status.

## 4. Campaign map and movement

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| CMP-01 | 3D relief campaign map, camera orbit/pan/zoom | Rome, M2, REX | done | — | 12 provinces; 160x160 Italy map |
| CMP-02 | Regions/provinces with named settlements, capitals, ownership | All | done | — | 12 provinces; powers 2–8 from v1.34.0 (base/1512 four, 1521 five) |
| CMP-03 | Movement points per army/season, adjacency movement | Rome/M2 | done | — | one move per army per season |
| CMP-04 | Fog of war and line of sight | Rome/M2, REX | partial | P2 | v1.28.0 first slice + v1.35.0 overlay + v1.36.0 explored memory: player-only live vision (own provinces + living armies radius 6) and permanent player-only explored bitmap; 160×160 three-state mask white/live, grey 130/remembered, black/unseen; `fog_overlay_mask` 2/1/0, `fog_visibility_mask` live-only; towns/labels shown live or remembered (dim when remembered-only), remembered tiles not selectable, enemy armies and selected ring live-only, selection requires live tile and clears when live vision leaves; save v8 optional `explored` line after player (old saves derive live; malformed explicit); no decay/forget, no AI memory/fogging, no fog on 2D/rivers/borders/sea, no watchtower/spy; key/memory/mask helpers headless-tested; no natural-play memory capture (crafted full-explored fog-memory.png loaded via F9); next multi-army battles/variable provinces (see docs/FOG_OF_WAR.md) |
| CMP-05 | Roads, ports, river crossings and trade routes on the map | Rome/M2 | planned | P2 | 3D markers/paths |
| CMP-06 | Map resources and trade goods | Rome/M2, REX | planned | P2 | Needs data-driven economy |
| CMP-07 | Seasons, year and weather on the campaign map | M2/REX | partial | P1 | Seasons/year exist; visuals and effects limited |
| CMP-08 | Watchtowers, forts and map structures | Rome/M2 | planned | P2 | Buildings data + map objects |
| CMP-09 | Mini-map and map overlays/filters | M2, Rome II | planned | P2 | UI layer |
| CMP-10 | Campaign map zoom-to-settlement / labels / tooltips | All | partial | P2 | Labels/selection work; overlays missing |
| CMP-11 | Editable campaign map in a mod | Rome/M2, REX | research | P1 (engine) | Map data format, heightmap/province masks |
| CMP-12 | Optional globe/spheroid campaign view | User request | planned | P3 | Far down; selectable mode; not a replacement |
| CMP-13 | Multiple theatres/campaigns | Empire/Napoleon/Shogun 2 | partial | P3 | v1.31.0: campaign files (full scenarios, `--campaign`, base 1508 + 1512 example) within the fixed Italy map; multiple theatres/custom maps remain research |

## 5. Settlements, construction and economy

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| ECO-01 | Province income and faction treasury | All | done | — | base income + markets; seasonal income |
| ECO-02 | Province buildings with levels and effects | Rome/M2, REX | done | — | v1.30.0: 1–32 buildings, per-building cost/turn levels, closed income/defence/recruitment/fortification effects; legacy first-three slots |
| ECO-03 | Build costs, construction turns and one project per province | Rome/M2 | done | — | 2-4 turns; one project per province |
| ECO-04 | Build overlay and province panel | — | done | — | B/BUILD; 1600/1024 checked |
| ECO-05 | Tax rates and public order | Rome/M2, REX | planned | P1 | Needs happiness/order state |
| ECO-06 | Population growth and settlement size | Rome/M2 | planned | P2 | Needs population model |
| ECO-07 | Trade income, trade goods and routes | Rome/M2, Empire | planned | P2 | Data-driven resources |
| ECO-08 | Building prerequisites and tech/culture requirements | All | planned | P2 | Content data |
| ECO-09 | Repair/damage/demolish/cancel/queue | M2, Rome II | partial | P2 | v1.38.0 adds REPAIR of fortifications through existing projects (and Retrain rebalancing); no separate damage/destruction, demolish, cancel or queue; one project |
| ECO-10 | Recruitment buildings and unit availability | Rome/M2 | partial | P1 | Barracks enables/gives discounts; unit availability by building TBD |
| ECO-11 | Mercenary pools and hiring costs | Rome/M2, REX | planned | P2 | Economy/character data |
| ECO-12 | Upkeep and supply costs for armies/units | Rome/M2, REX | planned | P1 | Treasury currently has no upkeep |
| ECO-13 | Corruption/administration/agents economy | Rome/M2 | planned | P3 | Needs characters/agents |
| ECO-14 | Faction-specific economy mechanics | REX/M2EX research | research | P3 | Define only after REX/M2EX research |
| ECO-15 | Construction AI (build priorities, reserve) | M2, REX | done | — | v1.9.0 AI builds one project/turn, 40-gold reserve |
| ECO-16 | A data-driven building catalogue in a mod | Engine goal | done | — | v1.30.0: `building_types`/`provinces[].buildings`, closed effects, extra save levels, paginated overlay and generic fallback cards; first-three legacy slots and no prerequisites/requirements/unit unlocks/wonders/localisation/description display |

## 6. Recruitment, armies and war

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| ARM-01 | Named field armies with banners and generals | Rome/M2 | done | — | up to 4 living armies/power; no stacking |
| ARM-02 | Per-army company rosters (pikes/swords/crossbows/cavalry) | Rome/M2, REX | done | — | v1.5.0; roster sum = strength |
| ARM-03 | Recruit companies at capital/Barracks; costs/discounts | M2/REX | done | — | v1.7.0; base Barracks enables recruitment outside the capital; from v1.32.0 the shared `recruitment_enabled_at` helper uses any building whose `recruitment_unlock_level` is reached (capital always) |
| ARM-04 | Muster (raise/reinforce) with balanced companies | Rome/M2 | done | — | 35 gold; capital only |
| ARM-05 | Army movement, attack, auto-resolve | All | done | — | one stack rule; auto-resolve with command |
| ARM-06 | Unit upkeep and disbanding | Rome/M2, REX | planned | P1 | Needs economy |
| ARM-07 | Mercenaries and local recruitment pools | Rome/M2, REX | planned | P2 | Data-driven units/pools |
| ARM-08 | Army stances (forced march, ambush, fortify, raid) | Rome II, Attila | planned | P2 | Needs stance state/UI |
| ARM-09 | Reinforcements from nearby armies in battle | M2/REX | planned | P2 | Battle setup/UI |
| ARM-10 | Army supply/attrition in hostile territory | Rome/M2, REX | planned | P2 | Ties to seasons/terrain |
| ARM-11 | Manpower/recruitment caps per power | REX/M2EX research | research | P3 | After REX/M2EX research |
| ARM-12 | AI reinforcement and proactive second army | REX/M2EX | done | — | v1.9.0; AI only uses Muster |
| ARM-13 | AI individual recruitment/army composition | REX/M2EX | planned | P2 | Dedicated AI depth |
| ARM-14 | Unit experience/chevrons and upgrades | Rome/M2, REX | planned | P2 | Per-company state; save field |
| ARM-15 | Army/unit roster data in mods | Engine goal | planned | P1 | Phase 2 |

## 7. Characters and family

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| CHR-01 | Named generals with Command 1-5 | Rome/M2, REX | done | — | v1.2.0 |
| CHR-02 | Traits (Bold/Cautious/Drillmaster/Sickly/Pious) | Rome/M2, REX | done | — | v1.29.0: definitions and rules data-driven (add custom traits in JSON); still deterministic from base Command, no acquisition events |
| CHR-03 | Ancillaries (Warhorse/Spyglass/Chronicler/Reliquary) | Rome/M2, REX | done | — | v1.29.0: definitions/rules data-driven; base gives one per general; no acquisition events yet |
| CHR-04 | Family trees (parents/spouse/children) | Rome/M2, REX | done | — | v1.6.0; initial data dramatised |
| CHR-05 | Aging, death, succession (adult son → next adult → Captain) | M2/REX | done | — | deterministic lifespan 62-82 |
| CHR-06 | Marriage and births | Rome/M2, REX | done | — | automatic within court; up to 4 children/couple |
| CHR-07 | Player-arranged marriages and heir choice | M2, REX | planned | P1 | Needs diplomacy/family UI |
| CHR-08 | Character portraits, biographies and family tree art | M2, REX | planned | P2 | Original art + asset overlay |
| CHR-09 | Trait/ancillary gain through events, age, actions | M2, REX | planned | P1 | Event layer; trait/ancillary content data exists from v1.29.0, acquisition rules do not |
| CHR-10 | Loyalty, ambition, bribery and rebellion | Rome/M2, REX | planned | P2 | Character state + AI |
| CHR-11 | Wounds, death in battle, ransom, captivity | M2/REX | planned | P2 | Needs battle character link |
| CHR-12 | Offices, titles, retinue and court positions | Rome/M2, REX | planned | P2 | Faction/character data |
| CHR-13 | Adopt/coming-of-age education | Rome/M2 | planned | P3 | Family lifecycle expansion |
| CHR-14 | Character data in mods | Engine goal | planned | P0/P1 | Phase 2 |
| CHR-15 | REX/M2EX character mechanics | REX/M2EX research | research | P3 | Research note first |

## 8. Diplomacy and agents

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| DIP-01 | War/peace state between powers | All | planned | P1 | All powers currently permanently at war; needs state + victory handling |
| DIP-02 | Relations and attitude | Rome/M2/REX | planned | P1 | Data-driven initial relations |
| DIP-03 | Alliances, military access and trade agreements | Rome/M2 | planned | P2 | Needs AI/diplomacy UI |
| DIP-04 | Tributes, gifts and demands | Rome/M2 | planned | P2 | Economy integration |
| DIP-05 | Marriage alliances and royal marriages | M2/REX | planned | P2 | Family + diplomacy integration |
| DIP-06 | Vassals/protectorates | Rome II/Attila | planned | P3 | Later |
| DIP-07 | Casus belli, reputation, war weariness | Rome II/Attila | planned | P3 | Later |
| DIP-08 | Diplomacy AI and acceptance logic | All | planned | P1 | Needs state model first |
| DIP-09 | Diplomacy overlay/UI and notifications | All | planned | P1 | Design after state |
| AGT-01 | Agent layer (spy/diplomat/merchant/priest analogues) | Rome/M2, REX | planned | P2 | A small original agent system; not a second game |
| AGT-02 | Agent recruitment, movement, actions and traits | Rome/M2 | planned | P2 | Uses character/agent data |
| AGT-03 | Assassination, sabotage, espionage and counter-intelligence | Rome/M2 | planned | P3 | Needs agents, diplomacy, AI |
| AGT-04 | Agents in mods | Engine goal | planned | P2 | Content schema |
| DIP-10 | REX/M2EX diplomacy/agent specifics | REX/M2EX research | research | P3 | Research note first |

## 9. Battles and sieges

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| BAT-01 | Real-time 3D battles with pikes/swords/crossbows/horse | Rome/M2, REX | done | — | first slice; 4 companies/side at v1.17.0; v1.32.0 catalogues 1–16 data types over the four engine archetypes |
| BAT-02 | Morale, routs, flank/rear, charge, missiles | Rome/M2 | done | — | first slice |
| BAT-03 | Battle orders, pause, select, move/attack, Q all-attack, auto-defend | Rome/M2 | done | — | UI/controls |
| BAT-04 | Campaign/battle handoff with losses and province capture | All | done | — | auto-resolve and 3D |
| BAT-05 | Units/battle stats data-driven | REX/M2EX | done | — | v1.32.0: 1–16 company types, data stats/matchups, `battle_type`, vector rosters; four engine archetypes/mechanics, cards and models remain fixed |
| BAT-06 | Siege battles and wall/gate assault in 3D | Rome/M2 | planned | P3 | Current sieges abstracted; 3D walls is a big presentation step |
| BAT-07 | Siege equipment/artillery and ammunition | Rome/M2 | planned | P3 | After battlefield siege model |
| BAT-08 | Battlefield maps tied to campaign terrain | M2/REX | planned | P2 | Current seeded rolling field |
| BAT-09 | More engine battle archetypes, formations, abilities and special units | All | planned | P2 | v1.32.0 provides data unit types over the four existing archetypes (stats/matchups); new archetypes/mechanics, per-unit models and special abilities remain future |
| BAT-10 | Battle AI improvements (flanking, reserves, focus fire) | All | planned | P2 | Battle test harness needed |
| BAT-11 | Reinforcements and multi-army battles | M2 | partial | P2 | v1.37.0: field battles and field defenses include every living friendly army in the battle province on both sides (auto-join; group strength/companies/command/morale; primary ` +N`; whole defender group destroyed on attacker victory; supports stay and keep movement/siege; AI target group strength); settlement/siege support, support choice/tactical positioning, per-army command and multi-army movement stacks remain out; no new screenshot |
| BAT-12 | Night/weather/time-of-day and terrain effects | M2/Rome II | planned | P3 | Visual + rules |
| BAT-13 | Battle map editor | Rome/M2 | research | P3 | Tools/asset pipeline |
| BAT-14 | Cinematic camera, battle replays and screenshots | Rome/M2 | planned | P3 | Nice-to-have |
| BAT-15 | Larger battles and performance scaling | all | planned | P2 | Performance budgets |

## 10. Naval

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| NAV-01 | Fleets, ports and transport on campaign map | Rome/M2 | planned | P2 | Current campaign mainland-only |
| NAV-02 | Naval battles | Rome/M2/Empire | planned | P3 | Big; separate battle domain |
| NAV-03 | Blockades, trade routes and amphibious moves | Rome/M2 | planned | P3 | Depends on economy/map |
| NAV-04 | Naval data in mods | Engine goal | planned | P3 | After fleet domain |

## 11. AI

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| AI-01 | Campaign AI: cautious attacks, auto-resolve | All | done | — | first slice; attack when strength ratio favourable |
| AI-02 | AI capital reinforcement, second army, construction | REX/M2EX | done | — | v1.9.0; reserves 40 gold |
| AI-03 | AI individual recruitment and army composition | REX/M2EX | planned | P2 | Uses company rosters |
| AI-04 | Dedicated AI siege/relief behaviour | M2/REX | planned | P2 | Basic cautious investment (only when finishable) added in v1.27.0; no AI bombardment, dedicated relief/sortie or sally-out AI yet |
| AI-05 | AI diplomacy (peace, alliances, tribute) | All | planned | P2 | After diplomacy model |
| AI-06 | AI construction priorities by role/personality | M2/REX | planned | P2 | Current lowest-level affordable building (v1.30.0) |
| AI-07 | AI agents/espionage | Rome/M2 | planned | P3 | After agents |
| AI-08 | Difficulty levels and AI bonuses | All | planned | P2 | Settings/UI |
| AI-09 | Player-side automation/auto-manage options | Rome/M2 | planned | P3 | Keep readable/simple |
| AI-10 | REX/M2EX AI specifics | REX/M2EX research | research | P3 | Research note first |

## 12. Events, objectives and scenario rules

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| EVT-01 | Victory/defeat conditions (all enemy capitals / own capital falls) | Rome/M2/REX | done | — | 2–8 powers, 12 provinces; 3 rival capitals in the base four-power campaigns, 4 in 1521 |
| EVT-02 | Seasonal events and year rollover | M2/REX | partial | P1 | Character life events exist; no historical events |
| EVT-03 | Historical/narrative events with choices | M2/REX | planned | P1 | Event layer/content |
| EVT-04 | Missions/objectives and rewards | M2, Rome II | planned | P2 | Data-driven objectives |
| EVT-05 | Scenario start dates and starting positions | REX/M2EX | planned | P1 | Engine Phase 1 |
| EVT-06 | Scripted triggers/conditions/effects | M2/Rome II | planned | P2 | Sandboxed scripting design |
| EVT-07 | Victory types (short/long/domination) | M2/REX | planned | P2 | Scenario data |
| EVT-08 | Papal/religious/culture mechanics for Italy | M2/REX | research | P2 | Needs design; no direct copy |
| EVT-09 | Campaign replay/statistics | Rome II | planned | P3 | Nice-to-have |

## 13. UI, UX, audio and accessibility

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| UI-01 | Original Renaissance-themed start/campaign/battle/family/build/siege UI | REX/M2EX | done | — | walnut/parchment/gold; 1600/1920/1024 checks |
| UI-02 | Tooltips and better affordability/project feedback | M2/Rome II | partial | P1 | Build/siege buttons explain; broad tooltips missing |
| UI-03 | Encyclopedia/help and in-game manual | Rome/M2 | partial | P1 | F1 field manual (22 shortcuts) from v1.38.0; full encyclopedia/search still future |
| UI-04 | Notifications/log and event toasts | M2/Rome II | partial | P1 | Toasts exist; persistent log missing |
| UI-05 | Settings, key rebinding, volume controls | All | planned | P1 | Current mute only; resolution/UI scale |
| UI-06 | Save slots, autosave, load menu | M2/Rome II | planned | P1 | Single save path and F5/F9 |
| UI-07 | Multiple resolutions and UI scaling (4K) | All | partial | P2 | 1600/1920/1024 checked; 4K not |
| UI-08 | Localisation and translated text | All | planned | P2 | Text in code today |
| UI-09 | Accessibility (font size, colour-blind, key rebinding, screen reader/contrast) | modern games | planned | P2 | Needs design |
| UI-10 | Portraits, heraldry and unit art variety | REX/M2EX | partial | P2 | Original character portraits/icons/procedural 3D; v1.40.0 uses public-domain historical unit portraits by `battle_type` and new building cards; per-unit-id art, per-unit 3D and more assets future |
| UI-11 | Tutorial/advisor | M2/Rome II | planned | P2 | New-player guidance |
| UI-12 | Loading screens, transitions and polish | All | partial | P2 | Title painting; no loading screens |
| AUD-01 | Original music and sound effects | All | done | — | synthesized loops; volume/mute |
| AUD-02 | Voice lines, ambient beds and positional audio | M2 | planned | P3 | Needs assets/audio engine |
| AUD-03 | Moddable audio/music packs | Engine goal | planned | P2 | Asset overlay |

## 14. Modding, tools and engine

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| MOD-01 | Data-driven scenario, powers, provinces, buildings, units, characters | REX/M2EX/M2 | partial | P0/P1 | v1.34.0: powers (2–8; base 1508/1512 four, 1521 five; unique ids/capitals, starting-provinces counts, character faction power order; dynamic start grid/family/faction-map UI; 1521 Duchy of Milan and Francesco Sforza; year-before-seeding fix), provinces (12), campaign files (base 1508 + 1512 + 1521; fixed Italy map), additive scenario patches (content sections; add/override, no deletion/reorder), the building catalogue (1–32 buildings; first three legacy slots/closed effects), companies (1–16 types with strict ids over four engine archetypes; vector rosters and saves), characters and character content are scenario data; variable provinces/maps and new engine battle archetypes/models remain Phase 2-3 |
| MOD-02 | Mod manifest, loader, load order, validation | M2/REX | partial | P0 | Manifest schema/validator, `--mod` scenario/patch/campaign/asset/script loading and `--check-scenario` merge validation work within fixed limits; patch-only and campaign-only mods allowed (v1.33.0); powers 2–8 and the 1521 example (v1.34.0); validate-mod minimums and tools 17/17; save metadata/missing-content errors, model overlays and dependency validation details remain |
| MOD-03 | Asset overlay for portraits/icons/UI/audio | M2/REX | partial | P1 | `--mod` per-file assets/fonts/UI/audio overlay works; models are still procedural/code-side |
| MOD-04 | Mod SDK/docs/sample mod/guide | REX/M2EX | partial | P1 | Current power, add-on/patch, unit/campaign/building/character-content guides [POWERS.md](../POWERS.md), [ADDONS.md](../ADDONS.md), [UNITS.md](../UNITS.md), [CAMPAIGNS.md](../CAMPAIGNS.md), [CONTENT_MODDING.md](../CONTENT_MODDING.md), [CONSTRUCTION.md](../CONSTRUCTION.md) + sample and add-on examples; total-conversion guide/tools future |
| MOD-05 | CLI + GUI mod/auto-build studio | M2TW Auto Build Tool analogue | partial | P0 | `iwmod` CLI + GUI (build/test/package/validate/run/inspect-save); content editor later |
| MOD-06 | Save inspector/validator and save editor | modder tools | partial | P0/P1 | CLI inspect-save; save editor later |
| MOD-07 | Content editor GUI | M2/REX | planned | P2 | Power/province/building/unit/character editing |
| MOD-08 | Asset/provenance/licence auditor | clean-room goal | partial | P1 | Share-audit process exists; tools plan adds manifest auditor |
| MOD-09 | Character content data (traits, ancillaries, starting rules, name pools, explicit lists) | REX/M2EX | done | — | v1.29.0 first content slice; description reserved/not displayed; command/morale effects only, no locale or acquisition; explicit empty lists survive save; units (v1.32.0) and campaigns (v1.31.0) followed |
| MOD-09 | Mod packer and deterministic `.iwmod` archives | modding workflow | planned | P2 | After loader |
| MOD-10 | Import framework for open formats (JSON/CSV/glTF/PNG/OGG) | tooling | planned | P2 | Phase 7 |
| MOD-11 | Total War/REX/Rome Remastered mod converters | user request | gated | P3 | Conflicts with no-reverse-engineering/no-Total-War-assets constraints; requires explicit decision + legal review |
| MOD-12 | Scripting/event API sandbox | M2/REX | research | P2 | Design after event model |
| MOD-13 | Multi-game/mod "engine" branding and SDK versioning | user goal | research | P1 | Engine licence decision D2 needed |
| MOD-14 | Source fork/worktree helper | mod workflow | planned | P2 | CLI `fork` planned |
| MOD-15 | Sample total-conversion seed | user goal | planned | P2 | After Phase 2 |
| MOD-16 | Mod compatibility/version diagnostics | modder tools | planned | P1 | Save metadata later |
| MOD-17 | Building catalogue data (1–32 buildings, levels, closed effects, extra save slots, paginated overlay) | REX/M2EX | done | — | v1.30.0 second content slice; first-three legacy slots, narrow `walls`/`barracks` legacy inference, name/id delimiter rules, AI lowest-level affordable, blocking estimate removes only fortification buildings' defence; no prerequisites/requirements/unit unlocks/wonders/localisation/description display, only three base card artworks |
| MOD-18 | Campaign packs and campaign identity (campaign files, `--campaign`, save campaign line/title) | REX/M2EX | done | — | v1.31.0 third content slice; base 1508 + 1512 example (v1.34.0 adds five-power 1521); registry from base + active mods (later id wins); `--campaign` non-flag value; ids 1–64 token chars, titles 1–80 no pipes/control; birth-year rule enforced at load (1494 test) + make_world clamp; full scenarios only, no chooser/campaign-only mod/custom map/per-campaign victory conditions; start-screen/window title campaign-driven (year suffix only if title lacks it), other branding fixed; 3/3 C++/12 tools at v1.31.0 (current totals 13 tools with v1.32.0); dynamic unit types delivered in v1.32.0 |
| MOD-19 | Unit/company catalogue data (1–16 types, battle_type, up-to-N array/object matchups, vector rosters, 4/page UI, roster id-map save field) | REX/M2EX | done | — | v1.32.0 fourth content slice; ids 1–64 letters/digits/`_`/`-`/`.` (required in schema; parser/validator/schema enforce; no `=`), validator name safety/lengths; base/1512/sample still four with explicit battle_type; four engine archetypes/mechanics, four cards/models, 16-type/14-strength caps; no per-unit art/models, no per-campaign starting rosters, powers/provinces/map fixed at v1.32.0 (v1.34.0 makes powers 2–8); 11th `id=count` save field only when not exact legacy four ids (malformed/unknown explicit; N < 4 legacy saves rebalance); shared `recruitment_enabled_at`; recruit hint reserved row + fitted labels; C++ 3/3, tools 13/13 at v1.32.0 (strict id/name/missing-id cases, object row), GUI self-test at that version; custom four-company `infantry` round-trip/base rejection, malformed roster, two-company rebalance, recruitment helper; manual five-unit recruit page 1/2 + roster page 2/2; refreshed units-five.png and units-roster-five.png |
| MOD-20 | Additive content patches, patch-only/campaign-only mods, shorter matchup rows, `--check-scenario` | REX/M2EX | done | — | v1.33.0 fifth content slice; `data/patches/*.json` partial scenarios merge by id/name/command onto the selected base/full scenario/campaign; full-scenario last-wins; manifest needs at least one of scenario/patches/campaigns (data/assets arrays still required, scripts optional); patch-only and campaign-only mods; campaigns from campaign-only mods in `--campaign`; shorter positional matchup arrays 1–N (missing 1.0; empty/longer error); `--check-scenario` prints SCENARIO summary; explicit load failures under patches/explicit --scenario/--check-scenario print `SCENARIO:` exit 1 with no fallback (base-only no-patch fallback retained; full-scenario MOD errors explicit); `validate-scenario` single-file, `validate-mod` manifest/JSON; content-only, no deletion/reorder, characters index-sensitive, no per-campaign patches/targeting; C++ 3/3 (additive-patch test incl. Pikes object-matchup merge, unknown top-level key), tools 14/14 (`test_partial_mod_manifest_minimums`; add-on example check), GUI; addon-patch.png; manual patch-only/campaign-only `/tmp` mods |

| MOD-21 | Data-driven power count (2–8), five-power 1521 campaign, campaign-year seeding fix | REX/M2EX | done | — | v1.34.0 sixth content slice; `ScenarioDef.powers` 2–8; properties/capital/ownership/`starting_provinces`/character-faction validation; `World.factions` vector, make_world/AI/save/treasuries use count; 1521 five-power campaign (France capital Piedmont/2 provinces, Duchy of Milan/Lombardy/1, 46 characters incl. Francesco Sforza); make_world sets year/season before character seeding (Sforza 26 and general; 1512 ages fixed); dynamic start grid/keys 8/footer, family tabs 1–8, faction map/locator colours/legends/goals, `--faction` count validation; monogram fallback, position-based base crests/no 3D billboard index ≥ 4; C++ 3/3, tools 17/17 (`test_power_count_range`, campaign files include 1521), GUI; manual 1600×900 + F5 save (player 4, five treasuries, five armies, 46 characters); powers-five/family-five/faction-map-five screenshots; limits 2–8 sanity cap, 12 provinces/fixed map, no per-power mechanics/religions/governments, 1521 one Milanese character, Captain fallback, victory counts all rival capitals, full-scenario powers, no custom map; next variable provinces/map geometry |

## 15. Multiplayer and technical

| ID | Feature | Reference inspiration | Current | Priority | Notes |
|---|---|---|---|---|---|
| TEC-01 | Deterministic headless simulation and tests | engine goal | done | — | 3 ctest binaries |
| TEC-02 | Auto-updater | user request | done | — | GitHub releases; Linux E2E; Windows untested native |
| TEC-03 | Linux + MinGW Windows build/CI | user request | done | — | GitHub Actions build/tests/windows-cross |
| TEC-04 | Hotseat/play-by-email | M2/REX | planned | P3 | Needs serializable turns/players |
| TEC-05 | LAN/internet multiplayer and mod sync | Total War series | research | P3 | Huge; out of scope near-term |
| TEC-06 | Replays and deterministic battle replay | Rome II | planned | P3 | Useful for tests/content |
| TEC-07 | Crash logs/diagnostics and opt-in telemetry | modern games | planned | P2 | Privacy-respecting; local logs |
| TEC-08 | Performance profiling/benchmarks | engine goal | partial | P2 | Frame rate and headless timing |
| TEC-09 | Release automation and packaging | engine goal | partial | P0/P1 | CLI package in night shift; signing/checksum later |
| TEC-10 | Native Windows test and installer | user request | planned | P2 | Wine smoke tests only today |
| TEC-11 | 64-bit large-content scaling and loading times | engine goal | planned | P2 | Remote/content loading |
| TEC-12 | Accessibility/controller support | modern games | planned | P3 | Key rebinding first |

## 16. REX / M2EX-specific research

The user references **REX** and **M2EX** but the project has not inspected them, and no borrowed data may be used. Research notes are needed before any feature claims or conversion work.

| ID | Research question | Output | Priority | Gate |
|---|---|---|---|---|
| RS-01 | What are the defining mechanics/content of REX and M2EX that players value? | Original feature notes; no copied data | P2 | Public descriptions only |
| RS-02 | Which of those features fit a Renaissance Italy engine vs a total-conversion framework? | Mapping into this backlog | P2 | Research note |
| RS-03 | Which external formats would be needed to import user-owned Total War/REX/Rome Remastered mods? | Technical/legal assessment | P3 | D1 explicit decision; no reverse engineering before that |
| RS-04 | What would "better than REX/M2EX" mean for a player? | Measurable criteria/playtest plan | P2 | Design/playtest |

## 17. Priority summary and next steps

| Priority | Items to schedule soon | Why |
|---|---|---|
| P0/P1 engine | Data-driven scenario/powers/provinces/buildings/units/characters; mod loader/validator; CLI/GUI editor foundation | Without these, "engine for mods" remains a fork-only model |
| P1 gameplay | Diplomacy state/UI/AI; events/objectives; save slots/settings; upkeep; player-arranged marriage/heir; trait/ancillary events; AI recruitment/siege | Most requested and most structural next steps; avoid hard-coded features that the data migration will have to redo |
| P1 tools | `iwmod` CLI/GUI, validate-mod, save inspector, package, storage/doctor, CI tool tests, auto-build | Night-shift foundation; makes everything else cheaper |
| P2 | Deeper sieges presentation (3D walls), agents, fleets/naval, AI depth, mod asset overlay, editor GUI, import framework | Big but natural after content model |
| P3 | Multiplayer, full 3D siege assault, globe map, legacy converters (gate D1), voice/3D art | Long-term/research; not needed for the engine core |

Immediate next steps after this night shift:

1. Finish and test the CLI/GUI tools, plan docs and CI wiring.
2. Implement Phase 1 (scenario/power data + loader) on a branch; keep the base game deterministic and unchanged.
3. Move provinces/buildings/rosters/characters to data (Phase 2), then wire the mod loader (Phase 3).
4. Keep gameplay roadmap moving in parallel where it does not hard-code new content (diplomacy/events/UI settings).
5. Record every decision and night-shift result in [NIGHT_LOG.md](NIGHT_LOG.md).

## 18. Index of tables

| Index | Section |
|---|---|
| Reference titles | [2](#2-reference-titles) |
| Status/priority legend | [3](#3-status-and-priority-legend) |
| Campaign map | [4](#4-campaign-map-and-movement) |
| Construction/economy | [5](#5-settlements-construction-and-economy) |
| Armies/recruitment | [6](#6-recruitment-armies-and-war) |
| Characters/family | [7](#7-characters-and-family) |
| Diplomacy/agents | [8](#8-diplomacy-and-agents) |
| Battles/sieges | [9](#9-battles-and-sieges) |
| Naval | [10](#10-naval) |
| AI | [11](#11-ai) |
| Events/objectives | [12](#12-events-objectives-and-scenario-rules) |
| UI/audio/accessibility | [13](#13-ui-ux-audio-and-accessibility) |
| Modding/tools/engine | [14](#14-modding-tools-and-engine) |
| Multiplayer/technical | [15](#15-multiplayer-and-technical) |
| REX/M2EX research | [16](#16-rex--m2ex-specific-research) |
| Priority summary | [17](#17-priority-summary-and-next-steps) |
