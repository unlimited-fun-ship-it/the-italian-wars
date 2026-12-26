# Conversion and import plan — open formats now, legacy Total War formats gated

Status: **working plan**, night shift 2026-12-26. See [README.md](README.md) (decisions D1-D4) and [MODDING_PLAN.md](MODDING_PLAN.md).

## Table of contents

1. [Bottom line](#1-bottom-line)
2. [What "convert a Total War/REX/Rome Remastered mod" would involve](#2-what-convert-a-total-warrexrome-remastered-mod-would-involve)
3. [Current constraints and why this is gated](#3-current-constraints-and-why-this-is-gated)
4. [What we can do now without violating the constraints](#4-what-we-can-do-now-without-violating-the-constraints)
5. [Import framework design](#5-import-framework-design)
6. [If D1 is later approved: rules of engagement](#6-if-d1-is-later-approved-rules-of-engagement)
7. [Possible converter phases (conditional)](#7-possible-converter-phases-conditional)
8. [Decision needed from the user](#8-decision-needed-from-the-user)
9. [Index](#9-index)

## 1. Bottom line

The user asked for tools that could convert "Rome Total War", "REX" and "Rome Remastered" mods, but placed that scope toward the end. That idea **conflicts with two standing hard constraints** from the project's start: **no reverse engineering** and **no Total War assets**. Under those constraints this work is **gated**: no format reverse engineering and no importing/redistributing Total War/REX assets has been started. The safe path is to build an **open-format import/export framework** and our own mod format first; a legacy converter needs an explicit decision (D1), a legal/ethical review and a separate clean-room plan.

## 2. What "convert a Total War/REX/Rome Remastered mod" would involve

At a high level, a converter would need to:

- Read proprietary/undocumented game formats for campaigns/maps, units, buildings, characters, scripts, text, models/textures, audio and UI.
- Resolve differences in semantics: settlements vs provinces, unit pools, battle stats, faction mechanics, events, scripts.
- Handle third-party assets (models, art, audio, text) that are usually copyrighted by their creators/publishers; conversion does not create a licence.
- Possibly derive formats via reverse engineering, which the project explicitly ruled out.
- Keep conversions working across game versions and engine versions.

Even a technically perfect converter could not make converted Total War/REX assets redistributable. Any tool would have to operate only on data the user is legally allowed to use, and distribution of converted content could still infringe. This is why it is not simply a tooling task.

## 3. Current constraints and why this is gated

| Constraint | Source | Consequence for conversion |
|---|---|---|
| No reverse engineering | User, project start; restated in plans | We do not reverse-engineer proprietary formats or memory/code. No format reverse engineering for Total War/REX/Rome Remastered |
| No Total War assets / original assets | User, project start; project licence/docs | No copying/importing/redistributing Total War, REX or M2EX art, audio, text, data or maps into this repository/releases |
| Original game | User, project start | All shipped content must be original or compatible third-party |
| Current licence CC BY-NC-SA + source availability | Repository LICENSE | Converted proprietary assets would not be covered and would violate the original-assets rule |
| "If you want" for converters | User, 2026-12-26 | Permissive suggestion, not an explicit revocation of the earlier hard constraints; needs clarification |

The safest reading: the new message **permits** exploring the idea, but does not explicitly lift the earlier rules. We therefore keep the converters **gated**, record the question in [README.md](README.md), and do not put converted Total War/REX/Rome Remastered content in the repo, releases, CI or tools by default.

## 4. What we can do now without violating the constraints

1. **Open-format import/export framework** (JSON, CSV, TOML-like manifests, glTF/OBJ, PNG, OGG/WAV, Markdown/text). This serves modders and can later be a target for converters.
2. **Our own mod format** and an engine content loader (Phases 1-3).
3. **Our own save inspector/validator** (already in the night-shift CLI).
4. **Asset/provenance/licence auditing tools** that flag unknown/licence-less assets.
5. **Documentation of external formats at a high level** without reverse engineering/copying.
6. **Generic spreadsheet/text conversion helpers**, e.g. CSV → our data JSON, with mapping templates; users can adapt these to data they own.
7. **A "bring your own legally owned data" import surface** later: e.g. a CSV/JSON schema for units/buildings/characters; users convert their own tables. No proprietary parser.
8. **Research notes** on what external total-conversion mods do mechanically, from public documentation only, to inform our original feature design (research questions RS-01..RS-04 in the backlog).

## 5. Import framework design

```
external/open source   →   importer adapter   →   validated content staging    →   our mod pack
  CSV / JSON / TOML          (pure data)          (schema + references)             (mods/…)
  glTF / PNG / OGG
  user-owned tables         mapping template        error report with source            optional manifest
```

- Adapters are **pure** (file in → our data structure out) and tested with synthetic/open fixtures.
- Every import produces a **report**: mapped fields, dropped fields, warnings, errors, source hashes, declared licences/provenance.
- No reverse-engineered parser is required for open formats. If a format is proprietary, the answer is "not supported" until D1 is explicitly changed.
- Importers are reversible where practical: our content can be exported to a documented JSON/CSV format for editing.
- Versioned mapping templates let users adapt their own data; tools don't ship copyrighted mappings/data.

## 6. If D1 is later approved: rules of engagement

If the user explicitly decides to revisit the no-reverse-engineering/no-Total-War-assets constraints for **their own legally owned data**, the work still needs:

1. A written decision in this folder (D1) with scope: which games/formats, personal use vs distribution, jurisdictions/ToS considerations.
2. Legal review; respect EULAs and local law. No distribution of proprietary game files or converted assets in this repo/releases/CI.
3. A clean-room/technical approach that does not copy code from other converters or games; document sources and methods.
4. Clear separation: converter tooling in a branch/tool, **not** shipped converted assets; user supplies their own game data and produces local conversions.
5. Strong warnings that converted mods remain subject to the original owners' rights and cannot be redistributed without permission.
6. Feature mapping that is original: imported values mapped to our content schema; no copying of game scripts/code; the result is a mod project the user can build locally.
7. Tests with synthetic/open fixtures only in CI; no copyrighted test vectors.

## 7. Possible converter phases (conditional)

| Phase | Work | Deliverable | Status |
|---|---|---|---|
| X0 | Open-format import adapters (CSV/JSON/glTF/PNG/OGG) | `tools/iw_import.py` + schema/mapping templates | Planned (not started) |
| X1 | Format feasibility research (public docs only) | Notes; no reverse engineering | Research, gated by D1 only for proprietary formats |
| X2 | Read-only campaign/mod metadata probe (user-owned data, local) | Local tool/report; no assets shipped | Gated |
| X3 | Units/buildings/characters/map import mapping | Converted content with reports; synthetic fixtures | Gated |
| X4 | Asset conversion (models/textures/audio/UI) | Local converter; provenance report; never redistributed | Gated; legal review required |
| X5 | Script/event mapping | Best-effort warnings; unsupported scripts reported | Gated; high complexity |
| X6 | Total-conversion packaging/guide | Local mod scaffold; not shipped with proprietary assets | Gated |

## 8. Decision needed from the user

**D1:** Do you explicitly want to revisit the earlier "no reverse engineering / no Total War assets" rule to allow converter tools for **your own legally owned** Rome Total War/REX/Rome Remastered mods? If yes, what is allowed: read-only research? local format probing? personal conversions only? distribution of tools but not assets? Which games/formats?

Default until answered: **no reverse engineering, no Total War/REX/M2EX assets, no legacy converters**. We continue with the open-format import framework and our own mod format, which are legal, useful and prerequisite anyway.

**D2 (related):** Engine/mod licensing. If you want an engine that hosts many third-party mods, a software licence for engine code plus a content policy may serve better than CC BY-NC-SA + source availability. Default: keep the current licence; document it clearly.

## 9. Index

| Index | Section |
|---|---|
| Bottom line | [1](#1-bottom-line) |
| What conversion would involve | [2](#2-what-convert-a-total-warrexrome-remastered-mod-would-involve) |
| Constraints table | [3](#3-current-constraints-and-why-this-is-gated) |
| Safe work now | [4](#4-what-we-can-do-now-without-violating-the-constraints) |
| Import framework | [5](#5-import-framework-design) |
| Conditional phases | [7](#7-possible-converter-phases-conditional) |
| Decision D1/D2 | [8](#8-decision-needed-from-the-user) |
