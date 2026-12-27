# The Italian Wars

**A 3D grand-strategy game inspired by classic historical war games, set in Italy at the start of the Italian Wars (1508).**

*An original project. It is not affiliated with, endorsed by, or derived from Creative Assembly, SEGA, or any Total War game, and it uses no Total War code, data, or assets.*

![The Italian Wars — 3D campaign map of Italy](docs/screenshots/campaign-map.png)

After a captured province changes hands, its terrain takes the new owner's colour — Verona in French blue:

![Verona recoloured French blue after capture](docs/screenshots/province-captured.png)

![The Italian Wars — 3D battle for Verona](docs/screenshots/battle.png)

![The Italian Wars — choosing to fight or auto-resolve](docs/screenshots/attack-modal.png)

![The Italian Wars — choose a power](docs/screenshots/choose-power.png)

The same screens were checked at 1920×1080 (title group and footer reflow):

![The Italian Wars at 1920x1080](docs/screenshots/title-1920x1080.png)

Recruiting companies at the capital (the Companies line updates immediately):

![Recruiting a pike company at Milan](docs/screenshots/recruiting-companies.png)

The construction overlay (press B or click Build in the campaign):

![The workshops of Italy](docs/screenshots/construction.png)

The family-tree view (press C or click Family Tree in the campaign):

![The family trees of Italy](docs/screenshots/family-tree.png)

The new character portraits, unit cards and building cards (v1.22.0):

![Original character portraits, unit cards and building cards](docs/screenshots/cards-contact-sheet.png)

The Army Roster (press R or click ARMY ROSTER with an army selected):

![The Army Roster — general portrait and four unit cards](docs/screenshots/army-roster.png)

A battle company card (the selected-company panel during a fought battle):

![The battle selected-company panel with the Pike Block unit card](docs/screenshots/battle-unit-card.png)

Rivers on the campaign map (v1.23.0):

![Rivers on the 3D campaign map](docs/screenshots/river-map.png)

The campaign faction map and start locator draw the rivers as light-blue lines:

![Rivers on the campaign faction map](docs/screenshots/river-faction-map.png)

![Rivers and the selected power's rivers on the start locator](docs/screenshots/river-start.png)

A river province in the pre-battle dialog:

![The river defence and starting-morale line in the pre-battle dialog](docs/screenshots/river-attack.png)

A fought battle on a river province (the campaign battle site and its river band):

![The battle site for a river province, with a blue river band across the centre](docs/screenshots/river-battle.png)

The tile campaign (v1.24.0): armies stand on land tiles, several armies can share a province, and movement points are shown in the province panel:

![The tile campaign — the Royal Army has marched and has 2 movement points left](docs/screenshots/tile-campaign.png)

Army banners on campaign tiles — armies of several powers can be in one province on different tiles:

![Armies of several powers on campaign tiles](docs/screenshots/tile-armies.png)

Fog of war first slice (v1.28.0) — in the French starting campaign only TURIN, MILAN and GENOA labels are shown; the other province labels and all non-player field-army banners are hidden, while towns, ownership colours, borders and rivers remain visible:

![Fog of war in the French starting campaign](docs/screenshots/fog-campaign.png)

Settlement defensive battles (v1.24.0) — the AI attacks a player settlement and the player chooses:

![Defense of Lombardy — FIGHT BATTLE or AUTO-RESOLVE](docs/screenshots/defensive-prompt.png)

![The fought defense of Lombardy](docs/screenshots/defensive-battle.png)

An auto-resolved settlement defense that lost Lombardy:

![Defeat after Lombardy falls to Venice](docs/screenshots/defensive-defeat.png)

## Status

**v1.28.0 — Release 1 with fog of war first slice (player-only vision from own provinces and living armies within 6 tiles; province labels wait for their settlement tile, and enemy field-army banners and hidden enemy army details are concealed outside vision while towns, ownership, borders, rivers and the 2D faction map stay visible), on top of v1.27.0 AI siege use (AI armies already adjacent to a walled settlement they are not strong enough to assault invest it only when no blocking owner defender is present, or they can beat that defender once the Walls fall; otherwise they stop; the AI still never bombards), v1.26.0 tile-aware siege and bombardment (BOMBARD WALLS and BESIEGE only from a tile four-neighbour adjacent to the target settlement, with FIGHT/AUTO still available from range), v1.25.0 AI field attacks and field defensive battles (AI armies target enemy field armies as well as settlements; field `DEFENSE OF` prompts and fought field defenses with the player commanding the defending army) and the v1.24.0 tile campaign and defensive battles (armies on campaign land tiles, 12 movement points a season, several armies per province on different tiles, field battles on army tiles and settlement DEFENSE OF prompts), rivers on the 3D campaign map and 2D locator/faction maps (optional province river data, +1 defence in settlement auto-resolve, one extra defender company and +4 defender starting morale in battle) and campaign battle sites (fought battles sample the battle tile, with a river band on river provinces), original character portraits, unit cards, building cards and the read-only Army Roster, the faction selection locator and campaign faction map mode, embedded Squirrel mod scripting (API 1), Phase 3B mod load order/dependencies (full-scenario last-wins), asset overlay, Phase 2D company/roster data, Phase 2C initial-character data, Phase 3A mod loader, Phase 2B building data, Phase 2A province data, Phase 1 scenario/powers data, the curated More works title overlay, modding foundation (CLI + Mod Studio tools, engine/modding plans), deeper sieges (persistent investment, starvation, surrender, save v8), stronger AI development, construction and economy, the full character system, recruitment and unit rosters, family trees, generals, traits and ancillaries, plus the Renaissance interface and playtest fixes.** The game opens on a **power-selection screen** with original heraldic crests: choose France, Venice, the Papal States or Spain, then run the 3D campaign map and campaign loop — twelve provinces, multiple field armies, mustering, an AI turn, seasonal turns, income, and victory/defeat. A power can raise up to four living armies; armies stand on land tiles (one per tile), several armies can share a province on different tiles, and new armies must be raised at a free capital tile. A player attack opens a **pre-battle choice**: fight a **real-time 3D battle** (four companies a side, pike/sword/crossbow/horse matchups, flank and charge bonuses, morale, routs, pause and orders, and a result screen), **auto-resolve** it with the campaign formula, or — against a walled province — **bombard its walls** or **begin a persistent siege**. Clicking an enemy army tile is a **field battle**; clicking an enemy settlement tile is a province attack. AI attacks target enemy settlements and field armies: attacks on your settlement or field army are queued and shown as a **DEFENSE OF** prompt (settlement `DEFENSE OF <province>`, field `DEFENSE OF <player army name>`; fight as the defending side or auto-resolve), while AI-vs-AI attacks auto-resolve. When an AI army is adjacent to a walled settlement it is not strong enough to assault, it invests it only if no blocking owner defender is present, or it can beat that defender once the Walls fall; otherwise it stops (v1.27.0; siege warnings are prioritized in the End Turn toast); the AI never bombards. Fog of war (v1.28.0) hides province labels and enemy field-army banners outside the player's live vision; settlements, ownership colours, borders, rivers and the 2D faction map remain visible. A fought field defense puts you in command of the defending army; field battles and field defenses never change province ownership. A played battle returns losses to the campaign: a province attack or lost settlement defense can change province ownership. The campaign can be **saved and loaded** (F5 / F9, or `~/.local/share/italian-wars/campaign.save`). Provinces can be improved with Markets, Walls and Barracks, and walls can be bombarded before an assault. **Original heraldic crests** appear on the power cards, top bars and 3D army/battle banners; the battle company panel now shows framed illustrated unit cards (company icons remain the fallback), the workshops show building cards, and family-tree and commander contexts show portraits. **Original music and sound effects** play on the title, campaign and battle screens, with a mute toggle.

A manual Xvfb smoke test verified choosing Venice on the start screen, starting the Venetian campaign with the correct colour, capital and army, moving the Royal Army off Milan, raising **The Royal Army II** at the now-free Milan and seeing it selected, both pre-battle paths (Fight Battle and Auto-Resolve), a full battle to victory with a campaign return, End Turn and the AI toast, F5 save, End Turn, and F9 loading the saved spring 1508 state. Under Xvfb the audio device initialized and **M** produced the expected "Sound off." toast; playback was not audibly evaluated. `--no-audio` disables audio. Headless tests cover all four powers, save/load, the campaign rules, the battle simulation and the campaign/battle handoff.

**v1.2.0 added generals and command; v1.3.0 adds character traits and ancillaries.** Every army has a named commander with a base **Command** rating of 1–5, two **traits** and one **ancillary**, all shown on the province panel and used by the battle/pre-battle screens. Traits: Bold (+4 battle morale), Cautious (+1 Command), Drillmaster (+1 Command), Sickly (-1 Command), Pious (+2 battle morale). Ancillaries: Warhorse (+3 battle morale), Spyglass (+1 Command), Chronicler (+1 Command), Reliquary (+2 battle morale). Effective Command (base + trait/ancillary bonuses, clamped 0–5) adds +3 starting morale per point in a 3D battle, and +2.5% per point in auto-resolve; the listed morale bonuses are added on top in a fought battle. Starting and new generals get deterministic traits/ancillaries based on their Command. Generals are army commanders, not separate map pieces; the character fields are saved in `ITALIAN_WARS_SAVE 4`, while v3/v2/v1 saves still load with missing details assigned. The title/campaign/battle/modal layouts are checked at **1600×900, 1920×1080 and 1024×640**.

**Recruitment and unit rosters (v1.5.0):** every army now carries a real roster — **Pikes, Swords, Crossbows and Cavalry** companies, one company = ten men. With an army at your capital, four buttons in the province panel recruit a company: **PIKE 8, SWORD 9, CROSSBOW 9, HORSE 12** gold. That adds one company and one strength (cap 14) and is reflected immediately in the panel's Companies line. **Muster -35** still reinforces the army at the capital with four balanced companies, or raises a new army of four companies (one of each) if the capital is free. Starting rosters are Pikes 3 / Swords 2 / Crossbows 2 / Cavalry 2 for France and Spain (strength 9), and 2 of each for Venice and the Papal States (strength 8). Battles deploy the actual companies in each army (a company with no men does not take the field); the defender's roster also includes the province garrison's companies. Fought battles and auto-resolve scale each roster proportionally when men are lost. The company roster is stored in save **v5** and **v6**; older saves still load and derive a default roster from strength. See the control table below.

**Scenario, powers and province data — engine Phases 1/2A (v1.12.0–v1.13.0):** the start screen and campaign read power names, armies, seats, colours, capitals, starting strengths/province counts, taglines, year and starting treasury **and the twelve provinces** (id, name, settlement, owning power, base income, starting garrison, settlement seed, starting Market/Walls/Barracks levels) from **`assets/data/italy_1508.json`**. Run the base game unchanged; pass **`--scenario <path>`** to try another scenario file. Changing data changes title cards, campaign factions/armies, province names/settlements/owners/incomes/garrisons/starting buildings, and save/load with that scenario. `tools/iwmod.py validate-scenario` checks it; `tools/scenario.schema.json` documents the draft schema. **Building data — engine Phase 2B (v1.14.0):** the same scenario file's **`building_types`** array gives the three building lines their names, three-level costs/turns and per-level effects (Market income, Walls defence, Barracks recruitment discount). The build overlay, AI, battle wall defenders, income and recruitment use those values. **Character data — engine Phase 2C (v1.16.0):** the same scenario file's optional **`characters`** array now seeds the 45 initial characters: name, faction, birth year, command, can-command, gender, father/mother/spouse indexes and children. The family-tree overlay, general assignment, aging/succession/marriage/births and save/load use those records. If `characters` is absent, the built-in family templates are used (compatibility). **Limits:** roster/company stats remain code-side; the family templates remain the fallback.

**Company/roster data — engine Phase 2D (v1.17.0):** the scenario's **`companies`** array now gives the four company types their names/short labels/battlefield names, recruit costs, default roster shares, battle stats (speed, melee/ranged damage, range, reload, morale, charge) and each attacker's 4-way matchup multipliers. Campaign recruitment, starting/Muster rosters and fought battles use this data; the battle UI shows data-driven company and type names. **Limits:** the four company types (pikes, swords, crossbows, cavalry) and their order remain fixed; map geometry is still code.

**Data-only mod loader — engine Phase 3A (v1.15.0):** run **`--mod <mod-dir>`** to load a mod folder with `mod.json` (manifest) and `data/scenario.json`. The engine validates the manifest, checks the `engine_version` range against the running engine, loads the scenario and starts the game from it. `iwmod new-mod` scaffolds such a folder (copying the base scenario); `iwmod validate-mod` checks it; `iwmod run -- --mod mods/<id>` runs it. **Asset overlay — engine Phase 3B (v1.18.0):** a mod's `assets/` folder overlays base assets **per file**: fonts, UI textures (crests, icons, wood/parchment, title background, corners, game icon), and audio (music/SFX) are resolved from the mod first and fall back to base files individually; with several mods the later-loaded mod wins. The manifest's first existing `assets` path (or `assets/`) is used.

**Fog of war first slice (v1.28.0):** this is a follow-up to v1.27.0. Visibility is player-only and **live**. Own province land is always visible; elsewhere a land tile is visible if and only if a living army of that faction is within Chebyshev distance 6 (`kArmyVisionRadius = 6`). Sea is never visible. `tile_visible_to_faction`, `province_visible_to_faction` and `army_visible_to_faction` live in `world`; a province is visible if owned or if any of its tiles is visible. `army_visible_to_faction` keeps a living own army always visible, shows a living enemy army only on a visible tile and hides dead armies; it drives both the 3D enemy banners and the province panel (`army_in_province_for_ui`). AI powers see all and are not fogged. Province labels mark settlements and are drawn only when the **settlement tile itself** is visible; a province can still be selected and panelled from a visible border tile while its label is hidden. Enemy field-army banners are not drawn on non-visible tiles; a partially visible enemy province never shows a hidden enemy army's name, strength, general, traits, companies or siege in the province panel. Living player armies are always drawn. Settlement 3D town models/flags, terrain ownership colours, borders, rivers and the 2D faction map remain fully visible — there is no fog overlay or darkening. `pick_tile` distinguishes a hidden-land hit from a true miss: clicking unseen land is a no-op that keeps the current province/army selection, while true misses and sea clear it; hidden tiles cannot be selected, though a province with any visible tile can be. A selected province/army is cleared when its province leaves vision (for example after the scouting army leaves or End Turn). There is no explored memory, no watchtower/spy/settlement vision beyond owned province land, no new saved state (save v8 unchanged) and the tooltip/hint is unchanged. The France-start screenshot shows only TURIN, MILAN and GENOA labels and hides all non-player field-army banners; no enemy settlement tile is visible at the start, so it stays valid. See [docs/FOG_OF_WAR.md](docs/FOG_OF_WAR.md) and the caption below.

**AI siege use (v1.27.0):** this is a follow-up to v1.26.0. In `run_ai_turn`, when an AI army's chosen target is a settlement and it is already adjacent (path steps == 1), not strong enough to assault (`army.strength × 10 < defense × 7`), the target has Walls > 0, and it is not already investing that target, the AI considers `begin_siege` instead of simply stopping. If an owner army blocks the settlement tile, it invests only when `army.strength × 10 >= (defense_strength_at_tile - walls_bonus) × 7`; otherwise it does not start the siege and stops or waits. With no blocking defender, or one it can beat once the Walls fall, it invests and can finish. It can still get stuck adjacent to a too-strong defended settlement without investing; that is pre-existing cautious-AI behavior, not an active siege. An investment spends the army's remaining movement (`movement = 0`, legacy `moves_left = 0`), sets `siege_target`, and records the "... has invested ..." event in `last_events`. The End Turn toast explicitly prefers the latest siege event (`" invested "`, `" surrendered "` or `" siege of "`) over ordinary construction/character events and appends it to a defense summary when both occur, so an investment or surrender warning is not buried. An army already investing waits if still not strong enough; a target with no Walls still means waiting/stopping when not strong enough; a strong enough army attacks directly as before (AI-vs-AI auto-resolve; player **DEFENSE OF** prompt). The AI never calls `bombard_walls` and still uses the simple nearest-target/strength heuristic. AI powers may invest other AI settlements and AI-vs-AI surrender is possible. A player settlement under siege gets **no DEFENSE OF prompt for the investment itself**; only a later assault, if the AI becomes strong enough, prompts. The player can break an AI siege by an ordinary field attack on the besieging army (or otherwise). No dedicated relief battle; the player cannot sally out; no AI retreat, AI siege engines or multiple-besieger mechanics; multi-army battles remain unimplemented; at v1.27.0 fog of war and the fixed-limit generalization remained future work — v1.28.0 adds the fog first slice while the fixed-limit generalization remains future; scripting API 1 is frozen. Save format v8 is unchanged: a saved `siege_target` is validated after tile placement and kept only if the army is tile-adjacent to that settlement and the target is still enemy-owned. No new visual capture was made for this batch and no new screenshot is added. See [docs/SIEGES.md](docs/SIEGES.md).

**Tile-aware siege and bombardment (v1.26.0):** this is a follow-up to v1.25.0. BOMBARD WALLS and BESIEGE now require the army's tile to be **four-neighbour adjacent** to the target province's settlement tile (`army_adjacent_to_settlement`), not merely in an adjacent province. FIGHT BATTLE / STORM and AUTO-RESOLVE still work from any in-range tile, and clicking an enemy settlement within movement opens the modal; B/S (and the **SIEGE OF <province>** title) are offered only when the army is tile-adjacent to a walled settlement. Both actions spend the army's remaining movement (`movement = 0`, legacy `moves_left = 0`) and leave it on its tile; bombardment lowers Walls by one with no fight or capture, and investment sets `siege_target`. Missing adjacency returns "That army is not adjacent to the settlement." Each End Turn: Walls drop by one (no starvation that turn while Walls > 0), then the garrison starves by one once Walls are 0, then the province surrenders when the garrison is 0 and no army of the province owner is anywhere in the province (`find_army_in_province` is a legacy province-level lookup; an owner army on another tile still blocks surrender); on surrender the owner changes, garrison is set to 1, the besieger moves onto the settlement tile via `place_army_on_tile`, its movement is set to 0 and the siege is cleared. Moving or assaulting through `order_army_move_to_tile` ends that army's own investment; an army that makes a field or province attack clears its own investment (a field defender keeps its own siege if it survives); at v1.26.0 the AI did not bombard or besiege and still attacked settlements directly, while v1.27.0 adds AI siege use (see above) and the AI still never bombards. No relief battles, multiple-besieger mechanics, siege engines, artillery or per-tile fortifications; one army's siege state and one settlement tile per province; multi-army battles remain unimplemented; scripting API 1 is frozen. Save format v8 is unchanged: a saved `siege_target` is validated after tile placement and kept only if the army is tile-adjacent to that settlement and the target is still enemy-owned (older saves that fail lose the investment, best-effort). No new visual capture of the tile-aware bombard/siege dialog or surrender was made, and no new screenshot is added. See [docs/SIEGES.md](docs/SIEGES.md).

**AI field attacks and field defensive battles (v1.25.0):** this is a follow-up to the v1.24.0 tile campaign. AI armies now compare the nearest reachable enemy **settlement** with the nearest reachable enemy **field army** (any enemy faction, not only the player) and take the shorter path; a settlement wins a tie. Armies on settlement tiles are excluded as field targets — the AI attacks those settlements through the province flow. A field attack is made when the path fits the AI's remaining movement and `army.strength × 10 >= target army strength × 9`; settlement attacks keep `defense × 7`. If the AI cannot attack, it advances toward the target and stops before the target tile; march paths avoid enemy settlement transit. AI-vs-AI field attacks auto-resolve. An AI attack on your field army is queued as a field defense: the prompt is titled `DEFENSE OF <player army name>` (settlement prompts remain `DEFENSE OF <province>`), shows the enemy attacker against your army and general, and offers FIGHT BATTLE (F) or AUTO-RESOLVE (A). A fought field defense (`fight_field_defense_battle`) puts you in command of the defending army — its companies, Command, traits, ancillaries and, on a river province, the extra company and +4 starting morale — on a battlefield at its tile; the battle top bar reads `FIELD DEFENSE IN <province>`. Auto-resolve uses `resolve_field_battle`; field auto-resolve gets no river +1 defence. **Field battles and field defenses never change province ownership.** Mixed field and settlement defenses are processed in order. Settlement attack/defense prompts and the existing settlement screenshots are unchanged; at v1.25.0 multi-army battles and tile-aware sieges remained unimplemented, v1.26.0 makes sieges tile-aware (see above) and v1.27.0 adds AI siege use (see above) while multi-army battles remain unimplemented. AI field attacks use the simple nearest-target/strength heuristic, and there is no diplomacy or alliance system. Save format and scripting API 1 are unchanged. No new screenshot was captured for the field-defense prompt (it reuses the settlement modal). See [docs/TILE_CAMPAIGN.md](docs/TILE_CAMPAIGN.md) and [docs/RIVERS.md](docs/RIVERS.md).

**Tile campaign and defensive battles (v1.24.0):** armies now stand on individual campaign land tiles (`tile_x`/`tile_z`); a province is a region of tiles and `Army.province` is derived from the tile. One army can occupy a tile, but several armies — even hostile ones — can be in one province on different tiles, replacing the old one-per-province stack. Each army has **12 movement points per season**, spent by a BFS path over land tiles; occupied tiles block paths, and an army may enter enemy-owned non-settlement tiles without changing ownership. Clicking your own army's tile selects it; clicking a destination within range moves it, attacks an enemy army on that tile (a **field battle**), or attacks an enemy settlement tile (a **province attack** at the province seed tile). The province panel prefers the selected army, the Army Roster opens the selected army, and the province panel's army/selected line shows remaining movement (`moves N`). Field battles open a **FIELD BATTLE IN <province>** pre-battle choice (Fight Battle / Auto-Resolve / Cancel), are fought on terrain sampled at the **battle tile**, and never change province ownership; only the settlement tile changes ownership (apart from the siege surrender path, tile-aware from v1.26.0). At v1.24.0, AI attacks targeted enemy settlements only; attacks on your settlements were queued and shown as a **DEFENSE OF <province>** prompt (FIGHT BATTLE / AUTO-RESOLVE), and a fought defense put you in command of the defending side. Multiple pending defenses were processed in order. Field defensive battles (AI attacking your field army), multi-army battles and tile-integrated sieges were not yet implemented; v1.25.0 added field attacks and field defenses (see above), v1.26.0 added tile-aware sieges and v1.27.0 adds AI siege use (see above), while multi-army battles remain unimplemented. See [docs/TILE_CAMPAIGN.md](docs/TILE_CAMPAIGN.md) and the screenshots above.

**Rivers (v1.23.0):** each province now has an optional static **`river`** name (at most 32 characters) in the scenario data: Po in Piedmont, Lombardy and Venetia; Adige in Verona; Tagliamento in Friuli; Reno in Romagna; Arno in Tuscany; Tiber in Latium; Volturno in Naples; Ofanto in Apulia; Crati in Calabria; Liguria has none. A river province gives **+1 defence in auto-resolve** in settlement defence strength; in a fought battle the defending side gets **one extra company** (10 men via `default_composition`) and **+4 starting morale**, a site bonus applied outside the trait/ancillary morale clamp. Movement and adjacency are unchanged. The province panel appends `River <name> (+1 def)` to the Buildings line. Field battles and field defenses have no +1 auto-resolve bonus and their prompts show `River <name>: +1 defender company and +4 morale in a fought battle`; settlement attack/siege and settlement defense prompts show `River <name>: +1 defence in auto-resolve; +1 defender company and +4 morale in battle`. Nine stylised original courses in `src/rivers.hpp` are drawn on the 3D campaign map as a dark-blue ribbon with a light highlight and as light-blue lines on the start locator and campaign faction map; there are no river labels on the 2D maps or in 3D. On wide layouts the start locator lists the selected power's `Rivers: ...` and the campaign faction map legend ends with a wrapped `Rivers:` list. Rivers are static scenario content, not saved state: the save format stays **v8**; the parser and `iwmod validate-scenario` enforce the optional string's type and 32-character limit, and `tools/scenario.schema.json` documents the optional `river` property. The base and sample-mod scenario JSON and the built-in fallback scenario carry the same data. See [docs/RIVERS.md](docs/RIVERS.md). Limits: fixed stylised courses rather than data-driven paths, no bridges/ferries/crossing movement, no 3D river labels (a visual river band is drawn in a fought field/province/defense battle; see Campaign battle sites).

**Campaign battle sites (v1.23.0; tile-based in v1.24.0; field defenses in v1.25.0):** live campaign battles derive their 3D battlefield from the campaign terrain at the battle tile. `campaign_battle_site_tile(world, tile_x, tile_z)` samples a 64×64 grid covering ±10 world units around the battle tile (the enemy army's tile for a player field battle, the player's army tile for a field defense, the settlement tile for a province attack or settlement defense), keeps every sample on that tile's province land and normalises the heights to 1.15–3.10. The earlier province-seed helper `campaign_battle_site` (±19 around the settlement seed, all 12 provinces tested) remains for its test/API. If the battle's province has a river, the battlefield gets a blue **river band** across its centre; the defending side gets one extra company (10 men) and +4 starting morale (a site bonus outside the trait/ancillary clamp). The +1 defence remains settlement defence strength only (settlement prompts and settlement auto-resolve); field battle and field defense prompts show only the fought-battle river line. `BattleSetup` takes optional `site_elevation`/`site_river` and `Battlefield` stores the river band fields; without a site, the generic seeded rolling field remains the fallback (tests/API). Player-fought field battles, province attacks, player-defended settlements and player-defended field armies use the site; AI-vs-AI and auto-resolved attacks do not create one. The site is a local sample around the battle tile, not a province-wide heightfield, and the river band is visual only — a straight east-west strip, not the river's map course, with no movement or crossing penalty. Screenshot: [docs/screenshots/river-battle.png](docs/screenshots/river-battle.png). See [docs/RIVERS.md](docs/RIVERS.md).

**Portraits, unit cards and building cards (v1.22.0):** original generated art by [`tools/build_cards.py`](tools/build_cards.py) (Pillow) adds **56 character portraits** (32 male, 24 female; 128×160) and **4 unit cards** plus **3 building cards** (160×112); no external, stock or AI images are used. A portrait is selected deterministically from the character's sex and an FNV-1a hash of the name (no save change, no per-character portrait field yet; a missing file falls back to a medallion). Portraits appear framed at the left of **family-tree** nodes (dead characters dimmed, gold frame for an army commander), in the **pre-battle/siege confirmation dialog** for the attacking and defending generals (a garrison-only defender has none), and in the **Army Roster**. The **Workshops of Italy** (BUILD) overlay shows an illustrated card beside each Market/Walls/Barracks row; the existing text, costs and buttons are unchanged. The battle **selected-company panel** now uses a framed illustrated unit card, and **R** or the new **ARMY ROSTER** button opens a read-only overlay: the commanding general's portrait, name, command, traits and ancillaries on the left, and four cards for Pikes, Swords, Crossbows and Cavalry (company count, men, melee/range, morale, charge; empty types dimmed) on the right. R or Esc closes it. The button stack is **ARMY ROSTER, FACTION MAP, BUILD, FAMILY TREE, END TURN**, and the control hint includes R. No rules, save format (v8) or data-model changes: these are presentation cards for the existing three building lines and four company types. See [docs/CARDS_AND_PORTRAITS.md](docs/CARDS_AND_PORTRAITS.md) and [docs/ART.md](docs/ART.md); the contact sheet is [docs/screenshots/cards-contact-sheet.png](docs/screenshots/cards-contact-sheet.png).

**Faction maps (v1.21.0):** the faction selection screen now pairs the four power cards with a **Where the powers stand** locator map: the selected power's starting provinces are highlighted and its starting settlements and goal settlements (the rival capitals required for victory) are marked, with the others dimmed. In the campaign, **V** or the **FACTION MAP** button opens a read-only faction map overlay coloured by current owner, with labelled settlements, the player's capital, and a legend showing each power's province count and treasury. See [docs/FACTION_MAPS.md](docs/FACTION_MAPS.md).

**Squirrel mod scripting — engine Phase 3C (v1.20.0):** mods can include Squirrel 3.2 (MIT) event scripts under `scripts/` (`script_api`: 1). API 1 exposes **`on_scenario_start`** and **`on_turn_end`** hooks, read-only queries (turn/year/season/factions/provinces/treasury/owners/etc.) and two safe actions (`send_message`, `add_treasury`). Scripts run in the headless game path; no Squirrel stdlib is built or registered, only the core language and this API. A 200,000-step VM budget stops runaway scripts; runtime errors are caught. **Script state is not saved** and hooks do not run on load in this slice. See [docs/SCRIPTING.md](docs/SCRIPTING.md) for the full API, examples, sandbox rules and limits. `iwmod script-check --mod <dir>` compiles scripts without opening a window; `new-mod` creates a sample `scripts/events.nut`.

**Mod load order and dependencies — engine Phase 3B (v1.19.0):** pass `--mod` more than once. Every mod ships a complete `data/scenario.json`; after dependency ordering, **the last-loaded mod's scenario wins** (full-scenario mods, no partial merges). Dependencies are ordered first; missing dependencies are auto-discovered from a sibling folder (the mod's parent directory) or `mods/<dependency-id>`; `load_after`/`load_before` hints order mods present in the chain (missing hints are ignored). Asset overlays layer in the same order, later mods overriding earlier ones. Cycles/missing dependencies fail with a clear `MOD:` error. **Limits:** scripts and save metadata are not loaded yet; dependencies must have a complete scenario like any other mod. A bad explicit scenario falls back to the built-in defaults and logs an error. See [docs/plans/ENGINE_PLAN.md](docs/plans/ENGINE_PLAN.md).

![A modded scenario at the start screen — Modded France, year 1520](docs/screenshots/modded-scenario.png)

![Modded province data in the campaign — Lombardy (Modded), base income 30, garrison 11, starting Market 2/Walls 1/Barracks 3](docs/screenshots/province-data.png)

![Modded building data in the build overlay — Bazaar (10 gold, 1 turn, +5 income per level), Ramparts (+4 defence) and Drill Hall (2-gold recruitment discount per level)](docs/screenshots/building-data.png)

![The data-only mod loader — a mod folder with Mod Loader France, year 1521](docs/screenshots/mod-loader.png)

![Modded character data — Charles the Modded in the family tree](docs/screenshots/character-data.png)

![Modded roster data — Landsknechts (cost 20) in the army panel and recruit row](docs/screenshots/roster-data.png)

![Asset overlay — a mod's own France crest and title background are shown](docs/screenshots/asset-overlay.png)

![Mod load order — dependency lib's crest, total's scenario year 1530 and title background](docs/screenshots/mod-load-order.png)

![Squirrel event script — the end-turn toast reports the sample mod's message](docs/screenshots/script-event.png)

![Faction selection locator — selected power's starting provinces and goal settlements](docs/screenshots/faction-select.png)

![Campaign faction map overlay — provinces coloured by current owner](docs/screenshots/faction-map.png)

**Modding foundation and engine plans (v1.11.0):** the long-range engine/modding program is written up in [docs/plans/README.md](docs/plans/README.md) (index) with [ENGINE_PLAN.md](docs/plans/ENGINE_PLAN.md), [MODDING_PLAN.md](docs/plans/MODDING_PLAN.md), [TOOLS_PLAN.md](docs/plans/TOOLS_PLAN.md), [CONVERSION_PLAN.md](docs/plans/CONVERSION_PLAN.md), [FEATURE_BACKLOG.md](docs/plans/FEATURE_BACKLOG.md) and [NIGHT_LOG.md](docs/plans/NIGHT_LOG.md). New tools: **`tools/iwmod.py`** (doctor, status, configure, build, test, package, run, inspect-save, storage, new-mod, validate-mod, capabilities) and **`tools/iwmod_gui.py`** (IW Mod Studio / auto-build GUI), plus `tools/mod.schema.json`, an example manifest and tool tests. **Important limit:** the engine does **not** load content packs yet; `new-mod`/`validate-mod` are manifest scaffolding, and a source fork is still the working route for gameplay changes. The engine data-driven migration is Phase 1-3 in [docs/plans/ENGINE_PLAN.md](docs/plans/ENGINE_PLAN.md). Legacy Total War/REX/Rome Remastered converters are gated by the existing no-reverse-engineering/no-Total-War-assets rules; see [CONVERSION_PLAN.md](docs/plans/CONVERSION_PLAN.md).

**Deeper sieges (v1.10.0; tile-aware from v1.26.0):** clicking an enemy settlement within movement opens the province attack dialog; **BOMBARD WALLS** (B) and **BESIEGE** (S) (and the **SIEGE OF <province>** title) are offered only when the army is on a tile four-neighbour adjacent to the settlement and the settlement has Walls. **FIGHT BATTLE / STORM** and **AUTO-RESOLVE** still work from range. Besieging spends the army's remaining movement, leaves it on its adjacent tile and marks the panel `Siege: <province>`; each End Turn reduces the target's Walls by one, then starves its garrison once the walls are down. If walls and garrison reach 0 and no army of the province owner remains anywhere in the province, the province surrenders and the besieging army moves onto the settlement tile. Moving, assaulting another target or being destroyed ends the siege; there is no dedicated relief battle (an ordinary field attack can break it). AI powers do not bombard; AI siege investment arrived in v1.27.0 (see above). Save **v8** stores the siege target, validated on load only if the army is still tile-adjacent and the target is still enemy-owned. See [docs/SIEGES.md](docs/SIEGES.md).

**Stronger AI — development slice (v1.9.0):** AI powers now **reinforce the army at their capital** each turn when they can afford Muster, **raise a second army proactively** when their capital is free, they already have one army and they are wealthy (at least 45 gold above the Muster cost, so 80+), and **start one province construction project per turn** while keeping a 40-gold reserve. They still attack cautiously, use the ordinary auto-resolve, do not bombard walls and do not recruit individual companies outside Muster yet. This makes enemy provinces grow markets, walls and barracks, and makes AI armies recover instead of staying at their starting strength. Save v7 is unchanged. See [docs/ROADMAP.md](docs/ROADMAP.md).

**Sieges — first slice (v1.8.0; tile-aware from v1.26.0):** clicking a walled settlement from a tile four-neighbour adjacent to it opens **SIEGE OF <province>** instead of an ordinary battle dialog. Alongside STORM/FIGHT and AUTO-RESOLVE there is **BOMBARD WALLS** (or **B**): it spends the army's remaining movement, lowers the target's Walls level by one, and leaves the army on its tile. Bombard again each season until the walls are breached, then storm or auto-resolve the province with no wall defenders. The walls already add +2 defence per level and extra defender companies in a fought battle. AI powers do not bombard. See [docs/SIEGES.md](docs/SIEGES.md).

**Construction and economy (v1.7.0):** select one of your provinces and press **B** or click **BUILD** above Family Tree to open the workshops. Each province has three building lines, levels 0–3: **Market** (+3 income per level; 40/80/140 gold; 2/3/4 turns), **Walls** (+2 fortification per level, adding defenders in auto-resolve and as extra companies in a fought battle; 50/95/160 gold; 2/3/4 turns), and **Barracks** (level 1 enables recruitment in that province with an army present; levels 2/3 discount company costs by 1/2; 35/75/125 gold; 2/3/4 turns). One project per province, paid up front; projects finish at the end of the season. The province panel shows `Buildings: M n  W n  B n` and any active project. Recruitment now runs at the capital **or** at a province with Barracks (army present); Muster stays capital-only. See [docs/CONSTRUCTION.md](docs/CONSTRUCTION.md).

**Characters and family trees (v1.6.0):** every general is now a permanent character record with family links, traits, ancillaries, age and a life cycle. Press **C** or click **FAMILY TREE** above End Turn to see the live trees: ages follow the year, gold frames mark commanders, dead characters remain greyed, and new commanders come from available adult family members. At the turn of each year, characters age; characters past their deterministic lifespan die; a dead commanding general is succeeded by an adult son or the next available adult, or a new Captain; unmarried adults may marry within their court, and married couples may have children. Initial family data is period-flavoured historical drama with some invented relatives; see [docs/FAMILY_TREES.md](docs/FAMILY_TREES.md). Save **v6** stores the character records; v1–v5 saves still load and are seeded with the initial cast. The optional globe/spheroid campaign map remains far down [docs/ROADMAP.md](docs/ROADMAP.md).

**Community:** questions, bug reports and feature ideas are welcome in [GitHub Discussions](https://github.com/unlimited-fun-ship-it/the-italian-wars/discussions).

**v1.1.0 fixes two playtest bugs and gives the game a period interface.** Captured provinces now visibly change to the new owner's colour (the terrain vertex-colour buffer is refreshed whenever ownership changes, and the political tint is stronger); **A/D** now pan the camera left/right in the direction the player expects; the main menu has a public-domain Uccello painting behind the cards; and the HUD uses carved walnut frames, vellum panels, gold corner flourishes, Cinzel/Cinzel Decorative/EB Garamond type and a heraldic title. The campaign and battle UI remain fully playable at 1600x900, 1920x1080 and 1024x640; the title screen reflows for taller windows and both HUDs were captured at 1920x1080.

**Release 1 is complete; v1.0.2 added the self-updater.** Post-release work now follows [docs/ROADMAP.md](docs/ROADMAP.md): recruitment/unit rosters, construction/economy, sieges, diplomacy, agents, fleets and stronger AI; an optional globe/spheroid campaign map is deliberately far down the list. See [RELEASE_NOTES.md](RELEASE_NOTES.md) for the exact included scope and known limitations, and [docs/DESIGN.md](docs/DESIGN.md) for the design notes.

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

At the start you choose one of the four powers; the other three are AI. Each power begins with its own capital, army and three provinces. The campaign runs from spring 1508. Take the three enemy capitals to win; lose your own capital and the campaign is over.

This is a game, not a scholarly simulation: it follows the period at roughly the level of accuracy expected of historical war games. Tuscany is grouped under the Papal sphere for the four-power setup, the borders and cities are simplified, and several powers and events of the real Italian Wars are deliberately left out. The map uses the real Italian mainland coastline; the relief is a stylised Alpine/Apennine model.

All code, writing, 3D art, UI layout and generated 2D art are original. Visual inputs from elsewhere are the public-domain Natural Earth coastline, one public-domain Renaissance painting used as the title-screen background (Uccello's *Battle of San Romano*), and the OFL-licensed Cinzel/Cinzel Decorative/EB Garamond fonts. See [docs/ART.md](docs/ART.md) and [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md). No Total War files, maps, data, names, models, UI or audio are used, and no reverse engineering was done for this project.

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
| Left click a tile | Inspect its province; with no army selected, a tile holding one of your armies selects that army |
| **Select Army** (province panel) | Choose one of your armies in that province; the province panel prefers the selected army |
| Click a destination with a selected army | Move within the 12 movement points; a hostile army tile opens **FIELD BATTLE IN <province>** (Fight Battle / Auto-Resolve / Cancel); an enemy settlement tile opens the province attack/siege dialog (BOMBARD WALLS/BESIEGE only when the army is tile-adjacent to the settlement); clicking another of your armies switches selection |
| **Muster -35** (capital province panel) | Reinforce a non-full army in the capital province with four balanced companies (up to strength 14), or raise a new strength-4 army on a free tile there if the capital province has a free tile and you have fewer than four living armies |
| **PIKE 8 / SWORD 9 / CROSSBOW 9 / HORSE 12** (owned province panel, army present, capital or Barracks) | Recruit one company of that arm for the army there; costs gold (discounted by a level-2/3 Barracks), adds one company/strength, capped at 14 |
| **BUILD** (above Family Tree) / B | Open the workshops for the selected owned province: Market, Walls, Barracks, each with an illustrated building card; one project per province |
| **ARMY ROSTER** (above FACTION MAP, shown when the selected province has one of your armies) / R | Open the read-only roster overlay for the selected army (or the first friendly army in the selected province): commanding general's portrait, name, command, traits and ancillaries, and four framed unit cards (Pikes, Swords, Crossbows, Cavalry) with company count, men, melee/range, morale and charge; empty types are dimmed. R or Esc closes |
| **FACTION MAP** (above BUILD) / V | Open the read-only faction map overlay: provinces coloured by current owner, labelled settlements, the player's capital, and a legend with each power's province count and treasury; V or Esc closes |
| `--scenario <path>` (start the game) | Load a scenario JSON instead of `assets/data/italy_1508.json`; invalid explicit files fall back to the built-in defaults and log an error |
| `--check-scripts` | Compile/validate the selected mods' Squirrel scripts and exit without opening a window (used by `iwmod script-check`) |
| `--mod <mod-dir>` (start the game) | Load a mod folder (`mod.json` + `data/scenario.json`); validates the manifest/engine range and exits with an error if invalid. Its `assets/` files overlay base fonts/UI/audio per file. Repeat `--mod` to load several: dependencies/order resolve, later assets override earlier, and the last scenario wins. Cannot be combined with `--scenario`. |
| Pre-battle dialog: B | From a tile four-neighbour adjacent to a walled enemy settlement: bombard, spending the army's remaining movement to lower Walls by one (see docs/SIEGES.md) |
| Pre-battle dialog: S | From a tile four-neighbour adjacent to a walled enemy settlement: begin a persistent siege; it progresses each End Turn |
| **DEFENSE OF prompt: F / A** | When the AI attacks one of your settlements or field armies on End Turn: **FIGHT BATTLE** (you command the defending side; for a field defense, your defending army) or **AUTO-RESOLVE**. Settlement prompts are `DEFENSE OF <province>`, field prompts `DEFENSE OF <player army name>`; mixed pending defenses are handled in order |
| Family Tree (above End Turn) / C | Open the family trees of the four powers; 1-4 switch power, C/Esc closes |
| End Turn | Enemy powers act: AI may invest a walled settlement it is adjacent to but not strong enough to assault, only if no blocking owner defender is present, or it can beat that defender once the Walls fall (otherwise it stops); siege/surrender warnings are prioritized in the toast and appended to any defense summary. Attacks on your settlements or field armies produce DEFENSE OF prompts first; then income is collected and the season advances |
| F5 | Save the campaign |
| F9 | Load the saved campaign |
| M | Mute / unmute music and effects |
| Esc | Cancel army orders / clear selection |
| Window close | Quit |

At the start screen: **1-4** or click a power card to choose, **Enter** or **BEGIN CAMPAIGN** to start, **Esc** to quit. When the footer says an update is downloaded, **U** restarts and installs it (see [Automatic updates](#automatic-updates)). After starting, the campaign controls above apply; the player's capital is selected initially and the top-left crest shows the chosen power.

Armies are field forces — one banner, a name, a company roster, a position and a **named general** with traits and ancillaries. Provinces can be developed with Markets, Walls and Barracks; the province panel shows the building levels and any active project. A company is ten men; the roster (Pikes, Swords, Crossbows, Cavalry) sums to the army's strength. You can recruit individual companies at your capital, or use Muster for a balanced reinforcement or a new army. The general is a permanent character record; the army keeps a snapshot for the panel and battle code. Characters age, die and are succeeded, and may marry and have children each campaign year. Generals are commanders attached to armies, not separate map pieces. The starting generals are Charles d'Amboise (France), Bartolomeo d'Alviano (Venice), Fabrizio Colonna (Papal States) and Gonzalo Fernandez de Cordoba (Spain); new armies draw the next available adult commander from that power's characters (historical pool first, then adult relatives), or a Captain. Generals have a deterministic lifespan (62–82) and age with the year; when a general dies, an adult son or the next available adult succeeds, otherwise a Captain takes over. Unmarried adult characters may marry and married couples may have children; deaths, marriages and births are recorded in the yearly events. Effective Command 1–5 adds starting morale in 3D battles and a small modifier in auto-resolve; trait/ancillary morale bonuses apply in fought battles. The starting armies are The Royal Army, The Venetian Army, The Papal Guard and The Spanish Army. Each power starts with one field army and may have up to **four living armies**. Armies stand on campaign land tiles: one army per tile, but any number of armies — even hostile ones — can be in one province on different tiles. Muster at the capital province reinforces a non-full friendly army there, or raises a new strength-4 army on a free tile if you have fewer than four living armies; new armies cost 35 gold and start with no movement that season. A player attack opens a pre-battle panel: **FIGHT BATTLE** enters the real-time 3D battle, **AUTO-RESOLVE** uses the campaign formula, and **CANCEL** leaves the army selected (F/A/Esc). Clicking an enemy army tile is a field battle; clicking an enemy settlement tile is a province attack. AI attacks target enemy settlements and field armies: an attack on your settlement or field army is queued and shown as a **DEFENSE OF** prompt where **FIGHT BATTLE** puts you in command of the defending side (for a field defense, your defending army) and **AUTO-RESOLVE** uses the campaign formula. Settlement prompts are titled `DEFENSE OF <province>`, field prompts `DEFENSE OF <player army name>`. Field battles and field defenses never change province ownership. If an army is destroyed, the capital can raise a new army with Muster.

The save file is versioned text (`ITALIAN_WARS_SAVE 8`) and stores the campaign state, not the static map, faction names or colours. It stores every province's **market/walls/barracks levels and active project**, every character (id, faction, birth year, command, eligibility, gender, alive/death year, parents, spouse, children, name, traits and ancillaries) and every army (faction, strength, province, legacy moves, **tile_x/tile_z and 12-point movement**, base command, name, general, traits and ancillaries, four-company roster, general id and siege target), and still loads v7 (no tile/movement or siege fields), v6 (no building fields), v5 (no character records; seeded and linked by general name), v4 (character details without rosters), v3 (generals/command without character details), v2 (named armies without generals) and v1 (one army per power, no names); older saves without tile fields place each army at its province's settlement or nearest free tile with full movement, and missing characters/generals/traits/ancillaries/rosters/buildings/sieges are reconstructed from the initial cast, pools, strength or zero. F5 writes it; F9 loads it and selects the player's capital. If there is no save, F9 reports an error instead of changing the campaign. There is no autosave yet. A saved siege target is validated after the army's tile is established and kept only if the army is tile-adjacent to that settlement and the target is still enemy-owned. A province's river name is static scenario content and is not stored in the save. Fog of war visibility is derived at runtime from ownership and army positions and is not stored. Pending defensive battles are a transient End Turn queue and are not saved.

![Raising a second army at Milan](docs/screenshots/raising-a-second-army.png)

The screenshot above shows a second French army raised at Milan after the Royal Army marched to Piedmont. Each living army has its own banner, name, strength and movement points; the province panel prefers the selected army, and the Army Roster opens it.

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
| M | Mute / unmute music and effects |
| Continue (after the result) | Return to the campaign with the battle's losses and province result |
| Window close | Quit |

The first battle slice has four companies per side (plus one extra defender company on a river province), drawn as original procedural low-poly formations: a pike block, a sword company, a crossbow company and a horse company. Pikes are strong against cavalry, cavalry is strong against crossbows, and flank/rear attacks and cavalry charges hit harder. Companies that lose their morale rout; once a side has no effective companies left, the battle ends. Starting the battle paused gives time to read the field and issue orders in Total War-style pause-and-command fashion. A fought campaign battle uses a battlefield sampled from the campaign terrain at the battle tile — the enemy army's tile for a player field battle, the player's army tile for a field defense, or the settlement tile for a province attack or settlement defense — with a blue river band across the centre when the battle's province has a river; the deterministic seeded rolling field remains the fallback when no campaign site is supplied (tests/API). Player attacks can be fought or auto-resolved; AI attacks on your settlements or field armies open a **DEFENSE OF** prompt where a fought battle puts you in command of the defending side (for a field defense, your defending army). Field defenses use the same prompt modal as settlement defenses; no separate field-defense screenshot was captured in v1.25.0. Auto-resolve is chosen before the battle or in the defense prompt; there is no in-battle auto-resolve button or retreat yet.

### Automatic updates

When launched normally (not with `--faction` or `--screenshot`), the title screen checks the project's public GitHub releases in the background. If a newer version exists, it downloads the platform archive, unpacks it into the per-user update folder, and changes the title-screen footer to `Update vX downloaded - press U to restart and install`. Press **U** to let a detached helper wait for the game to close, copy the staged files over the installed game, and relaunch it. The game never restarts without that keypress; starting a campaign instead leaves the staged update for the next launch.

- Latest release feed: `https://api.github.com/repos/unlimited-fun-ship-it/the-italian-wars/releases/latest`; downloads use the release's `italian-wars-<version>-linux-x86_64.tar.gz` or `italian-wars-<version>-windows-x86_64.zip` asset.
- Updates only come from the official GitHub release over HTTPS. No account, API key or telemetry is used. The check/download needs a system `curl` (Linux; Windows 10+ ships `curl.exe`), and extraction uses `tar` (Windows 10+; PowerShell `Expand-Archive` is a fallback). The Windows installer helper uses PowerShell; the Linux helper is a small shell script.
- `--no-update` disables the check for that launch. Running from a read-only directory will fail to install; use the installed `~/Games/italian-wars` copy or the release archive.
- Not yet done: download progress percentage, checksum/signature verification, and automatic install without the `U` keypress. Updates are for the title screen; a campaign in progress is not interrupted.

See [docs/PATTERNS.md](docs/PATTERNS.md) for the reviewed design patterns and how the updater fits the game loop.

### Windows build

A Windows x86_64 GUI build is produced by cross-compiling with MinGW-w64 from Linux:

```sh
sudo apt install g++-mingw-w64-x86-64 cmake
./tools/build_windows.sh
```

This produces `build-windows/italian-wars.exe` with assets in `build-windows/assets/`. It is a GUI-subsystem executable with the C++/GCC runtime linked statically, so no MinGW DLLs are needed next to it. The executable has a Windows icon/version resource and saves the campaign under `%APPDATA%\italian-wars\campaign.save`. On Windows, unzip the release's Windows archive and run `italian-wars.exe` with the `assets` folder beside it.

The Windows binary is cross-compiled and was smoke-tested under Wine (launch, campaign screenshot); it has not been tested on a native Windows installation. Native MSVC is not supported/tested; use the MinGW build.

### Linux desktop shortcut

```sh
./tools/install_linux_desktop.sh
```

This installs the Linux build under `~/Games/italian-wars` and creates **The Italian Wars** desktop shortcut and application-menu entry (`~/.local/share/applications/the-italian-wars.desktop`), using the game's own icon. It is safe to re-run; it copies the binary/assets and replaces the shortcut.

Useful development flags:

```sh
./build/italian-wars --faction 1                     # skip the start screen; play Venice
./build/italian-wars --faction 2 --select 8          # Papal States, start on Rome
./build/italian-wars --faction 3 --army              # Spain, with the army selected
./build/italian-wars --no-audio                      # run silently (also useful under Xvfb)
./build/italian-wars --screenshot out.png --faction 0 --select 1 # render a frame and exit
```

The screenshot helper needs a display; under Xvfb:

```sh
xvfb-run -a -s "-screen 0 1600x900x24" \
    env LIBGL_ALWAYS_SOFTWARE=1 ./build/italian-wars \
    --screenshot docs/screenshots/campaign-map.png --select 1
```

## Art

The visual style is a 1508 Renaissance dispatch: carved walnut, aged vellum, old gold, heraldic roundels and engraved capitals. The interface uses:

- **OFL period fonts:** Cinzel (engraved headings), Cinzel Decorative (main titles/battle results) and EB Garamond (body, labels, buttons, numbers), with DejaVu as fallback. Licences and provenance are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **Original generated art:** the four power crests, company icons, game icon, and the wood grain, parchment, gold corner flourishes and divider, all produced by [`tools/build_art.py`](tools/build_art.py) in `assets/ui/`.
- **Original portraits and cards:** 56 character portraits (32 male, 24 female; 128×160) in `assets/ui/portraits/`, plus 4 unit cards and 3 building cards (160×112) in `assets/ui/cards/`, generated from scratch by [`tools/build_cards.py`](tools/build_cards.py) with Pillow. No external, stock or AI images. The contact sheet is [docs/screenshots/cards-contact-sheet.png](docs/screenshots/cards-contact-sheet.png); see [docs/CARDS_AND_PORTRAITS.md](docs/CARDS_AND_PORTRAITS.md).
- **Title background:** Paolo Uccello, *Niccolò Mauruzi da Tolentino at the Battle of San Romano* (c. 1438-1440), public domain, cropped/resized by [`tools/build_title_art.py`](tools/build_title_art.py) to `assets/ui/title_background.jpg`; it sits behind a dark overlay on the main menu.
- **3D art:** campaign terrain/water, stylised rivers, low-poly towns, army banners, soldiers, battle terrain, crest billboards and shaders are original procedural C++ meshes. The river courses are original simplified drawings in `src/rivers.hpp` (not a hydrographic survey or external map data); the 2D maps draw the same courses as light-blue lines. For player-fought field battles and province attacks and player-defended settlements the battle terrain is sampled from that campaign heightfield around the battle tile (enemy army tile for a field battle; settlement tile for a province attack or defense), and a river province draws a blue river band across the centre; the seeded rolling field remains the fallback.

Crests appear on power cards, top bars, 3D army/battle banners and the desktop/exe icon. The battle selected-company panel and Army Roster show framed original unit cards; the workshops show building cards; family-tree nodes, the pre-battle/siege/defense dialogs and the Army Roster show character portraits (selected deterministically from sex and name, not historical likenesses). Parchment panels replace the old flat dark boxes for province and company details; walnut frames, corners and dividers are used for cards, top bars, dialogs and toasts. If a texture is missing the client falls back to its earlier procedural UI (a letter medallion for portraits, the company icon for unit cards, a coloured card for buildings). No heraldry clip-art, stock art, Total War art or AI image generators are used. See [docs/ART.md](docs/ART.md) for the assets, where they appear, and regeneration.

## Music and sound

All music and sound effects are original, synthesized from scratch by [`tools/build_audio.py`](tools/build_audio.py): a title theme, campaign theme, battle theme, a battle horn and a UI click. There are no samples, stock tracks, soundfonts or third-party audio files. The WAVs are committed under `assets/audio/` and are covered by the same licence as the other original assets.

The title theme plays while choosing a power, the campaign theme on the map, and the battle theme plus a horn when a 3D battle opens. **M** mutes/unmutes; the campaign shows a short "Sound on/off" toast, or "No audio device" if the system has none. `--no-audio` starts silently. See [docs/AUDIO.md](docs/AUDIO.md) for the composition, files and regeneration notes.

## Tests

```sh
ctest --test-dir build --output-on-failure
```

The headless tests cover deterministic world loading, all four playable powers with their capitals and victory/defeat conditions, province ownership, the Italian province graph, movement, auto-resolved attacks, multiple armies (raising, reinforcing, one army per tile, replacement AI armies), tile positions/movement points, fog of war visibility (own capital visible; hidden enemy province and army; scouting army reveal; far capital remains hidden; army's own tile visible; `army_visible_to_faction` own/far/revealed/dead cases; sea never visible), Muster on a free capital tile, tile movement costing movement, field battles preserving province ownership, AI field targeting and queued field-defense auto-resolve, AI siege investment when it can finish and no-invest against a blocking owner defender it cannot beat after the Walls fall, tile-adjacent siege/bombardment checks and siege save validation (tile adjacency and enemy ownership), family templates (unique names, four roots per power, valid parent/child links, every starting general present), permanent character records (generals linked by id, snapshots in sync, parent/spouse links), aging death and command succession, marriage and births, generals/command, traits/ancillaries and their command/morale effects, building costs/turns, Market income, Walls defence, Barracks recruitment/discounts, one-project rule, recruitment costs/limits/roster sync and Muster composition, the AI turn, seasonal turns, income, victory/defeat, save/load round-trips (v7 and all prior versions) and malformed-save rejection, the battle simulation (orders, victory/defeat, determinism, command/trait morale, company rosters and unit deployment), post-battle roster scaling, and the campaign/battle handoff. Art/audio loading is client-side and not part of the headless tests; the generators are in `tools/` (`build_art.py`, `build_cards.py`, `build_audio.py`). Audio playback is device-dependent and is not part of the headless tests; `tools/build_audio.py` regenerates the WAVs.

Two test executables are built: `italian-wars_tests` (campaign) and `italian-wars_battle_tests` (battle).

For v1.28.0, verification passed: **3/3 C++ tests**, **10/10 tool tests** and the GUI self-test. The new headless fog tests cover: the player's own capital province visible; Spain's capital province and the Spanish army hidden initially; placing the French army on a free tile within 3 tiles of the Spanish settlement makes the settlement tile, the enemy army tile and Spain's province visible; a far-away Papal capital remains hidden; and an army's own tile is visible. Additional tests cover `army_visible_to_faction` (living own army visible, far enemy hidden, enemy revealed near a player army, dead army hidden) and sea never visible. Manual 1600×900 check: the France starting campaign shows only TURIN, MILAN and GENOA labels, with the other province labels and all non-player field-army banners hidden, and no runtime errors. New screenshot: [docs/screenshots/fog-campaign.png](docs/screenshots/fog-campaign.png); prior settlement/field screenshots remain unchanged. The v1.27.0 AI-siege, v1.26.0 tile-siege, v1.25.0 field-defense and v1.24.0 tile-campaign verification is recorded in [RELEASE_NOTES.md](RELEASE_NOTES.md).

## Project layout

```
src/italy_map.hpp   Generated map: elevation, province cells and seed cells
src/world.hpp       Campaign model and world API (no raylib)
src/world.cpp       Factions, provinces, armies, tile movement, AI field/settlement targeting, auto-resolve, turns, field/settlement defense results, battle site
src/battle.hpp      Headless real-time battle model (no raylib)
src/battle.cpp      Battlefield (optional campaign site/river band), units, orders, morale, melee/missile, routs, result
src/rivers.hpp      Stylised river courses for the 3D campaign map and 2D maps
src/main.cpp        raylib client: start screen, campaign map with tile armies, field/settlement DEFENSE OF prompts, 3D battle screen (campaign site terrain, river band), UI, camera, input
src/updater.hpp/.cpp  GitHub release update check, download/stage, install helper
tests/              Headless campaign and battle tests
tools/              Map/audio/art/card/title-art generators; Windows cross-build and Linux desktop installers; data provenance
assets/fonts/       DejaVu, Cinzel, Cinzel Decorative and EB Garamond fonts (third-party, licensed separately)
assets/audio/       Original synthesized music and sound effects
assets/ui/          Original crests/icons/UI textures, character portraits, unit and building cards; public-domain title painting
docs/               Design, roadmap, construction, sieges, family trees, portraits/cards, rivers, tile campaign, art, audio, data sources, patterns review, clean-room notes, screenshots
CMakeLists.txt      C++20 + raylib build, tests
RELEASE_NOTES.md    Release 1 scope, verification and known limitations
```

## Release 1

Release 1 is a small, complete game; v1.28.0 adds the fog of war first slice (player-only live vision from own provinces and living armies within 6 tiles; province labels wait for their settlement tile, and enemy field-army banners and hidden enemy army details are concealed outside vision while towns, ownership, borders, rivers and the 2D faction map stay visible), on top of v1.27.0 AI siege use (an AI army already adjacent to a walled settlement it is not strong enough to assault invests it only if no blocking owner defender is present or it can beat that defender once the Walls fall; otherwise it stops; the AI still never bombards); v1.26.0 added tile-aware siege and bombardment (BOMBARD WALLS/BESIEGE only from a tile four-neighbour adjacent to the target settlement; FIGHT/AUTO from range; tile-validated siege saves); v1.25.0 added AI field attacks and field defensive battles (field target selection, field DEFENSE OF prompts and fought field defenses; a follow-up to v1.24.0); v1.24.0 added the tile campaign and defensive battles (armies on land tiles, 12 movement points a season, multiple armies per province on different tiles, field battles on army tiles and settlement DEFENSE OF prompts); v1.23.0 added rivers (optional province river data, defence, company and morale effects, panel and dialog lines, and original 3D/2D map art) and campaign battle sites (fought battles sample the battle tile, with a river band); v1.22.0 added original character portraits, unit cards, building cards and the read-only Army Roster; v1.21.0 added faction maps; v1.20.0 added Squirrel mod scripting (API 1); v1.19.0 added Phase 3B mod load order/dependencies; v1.18.0 added the mod asset overlay; v1.17.0 added Phase 2D company/roster data; v1.16.0 added Phase 2C initial-character data; v1.15.0 added the Phase 3A data-only mod loader; v1.14.0 added Phase 2B building data; v1.13.0 added Phase 2A province data; v1.12.0 added Phase 1 scenario/powers data and the More works overlay; v1.11.0 added the modding foundation (CLI/GUI tools and engine plans); v1.10.0 added deeper sieges (persistent investment, starvation, surrender); v1.9.0 added AI development (construction, reinforcement, second armies); v1.8.0 added the siege first slice; v1.7.0 added construction and economy; v1.6.0 added the full character system (aging, death, succession, marriage, births); v1.5.0 added recruitment and unit rosters; v1.4.0 added the family-tree first slice; v1.3.0 added character traits and ancillaries; v1.2.0 added generals and command; v1.1.0 added the period interface and playtest fixes; v1.0.2 added the auto-updater, Windows build and army terminology cleanup. Included:

- 3D campaign map from day one (no 2D fallback), with visible terrain, provinces, rivers, settlements, armies and borders.
- Turn-based campaign: choose one of four powers, move multiple armies on land tiles with 12 movement points a season, muster, collect income, fight field battles and province attacks, besiege adjacent settlements, defend settlements and field armies, win by taking the enemy capitals.
- 3D real-time battles: pike blocks, swords, crossbows and horse in company formations; flanking, morale, charges, routs, terrain; campaign battle sites sampled at the battle tile (a river band for river provinces); player attacks and settlement/field defenses can be fought or auto-resolved.
- Campaign/battle handoff: field battles and field defenses leave province ownership unchanged; province attacks, lost settlement defenses and siege surrenders can capture a province; losses and armies return to the campaign.
- Save/load for the campaign (`ITALIAN_WARS_SAVE 8`; older v1–v7 saves load best-effort, with armies placed at the settlement or a free tile; a saved siege target is kept only if the army is still tile-adjacent to that settlement and the target is still enemy-owned).
- Original low-poly 3D art, original 2D crest/icon/UI/portrait/card art, original music/sound and UI, with a public-domain title painting and OFL fonts; no Total War assets.
- Public source under the licence below; Linux and Windows x86_64 builds; automatic release updates from the title screen.

**Not in Release 1** (post-release): agents, diplomacy, naval movement; multi-army battles; a full fog-of-war layer (terrain/ownership/town overlay, explored memory, AI vision); AI bombardment, siege engines, player sorties, relief battles and multiple-besieger mechanics; artillery and deeper formation/cohesion mechanics; stronger AI; a settings screen; sculpted 3D models and animations; autosave/save slots. The full scope, verification record and limitations are in [RELEASE_NOTES.md](RELEASE_NOTES.md).

See [docs/DESIGN.md](docs/DESIGN.md), [docs/ROADMAP.md](docs/ROADMAP.md), the [plan index](docs/plans/README.md) and [docs/INSPIRATION.md](docs/INSPIRATION.md), and read [AGENTS.md](AGENTS.md) before making changes. Modding tools: [tools/README.md](tools/README.md). Community discussion: [GitHub Discussions](https://github.com/unlimited-fun-ship-it/the-italian-wars/discussions).

## Licence

**The Italian Wars** is licensed under **CC BY-NC-SA 4.0 plus a source-availability requirement** — the same terms used by the author's other public projects. In short: free to use, copy, share and adapt; derivatives must use the same terms; complete source must be available to recipients; nothing may be sold, charged for, paywalled or ad-gated. Read the full [LICENSE](LICENSE) for the exact terms and the legal code.

Third-party components (raylib, DejaVu fallback fonts, Cinzel/Cinzel Decorative/EB Garamond fonts, the public-domain Uccello title painting, Natural Earth data and build tooling) keep their own licences; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), [assets/fonts/LICENSE-DejaVu.txt](assets/fonts/LICENSE-DejaVu.txt) and [docs/DATA_SOURCES.md](docs/DATA_SOURCES.md).

This is free/gratis, source-available and share-alike. It is not OSI/FSF "open source" in the strict sense, because of the non-commercial and no-price terms; the project describes itself that way honestly.

Built with human direction and AI assistance (DeepSeek).

## More works

The title screen has a **W — more works** overlay listing the other game by this author and the full public portfolio. It is hardcoded and opens links in your browser on request:

![More works overlay](docs/screenshots/more-works.png)

- [local-game-hub](https://github.com/unlimited-fun-ship-it/local-game-hub) — little games.
- [All public projects](https://github.com/unlimited-fun-ship-it?tab=repositories).
