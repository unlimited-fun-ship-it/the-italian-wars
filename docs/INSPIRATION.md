# Inspiration and clean-room notes

Siltcrown is an original game. This note records the references read for design inspiration and the boundary we keep.

## What was consulted

- The public **REX/M2EX build tooling** and configuration in the development environment, to locate the locally downloaded engine sources.
- The locally available **M2TW/RTW Resurrected** engine sources used by the REX/M2EX projects (Pannoniae's `m2tw` source and a local fork of it).
- General, publicly known grand-strategy design vocabulary: turn-based campaign, real-time tactical battles, province ownership, army stacks, morale, formations, flanking, auto-resolve.
- The **Larkspur** project's C++/raylib build pattern (CMake, raylib from source, headless tests) for project setup only.

## What was taken

Design ideas only, at the level of architecture and vocabulary:

- A large **3D campaign map** built on a heightfield, with provinces, borders, settlements and armies as readable 3D things.
- The idea of the campaign map as a **layered display**: terrain, ownership, borders, settlements, armies, labels, and UI on top.
- A **campaign-to-battle transition** as a first-class part of the game loop.
- A **card/panel UI** rather than a wall of numbers. The top bar and province card are inspired by the idea, not by any particular game's visuals.
- Keeping **simulation data and presentation separate**, so rules can be tested without a window.

## What was not taken

- **No code** was copied, ported or translated from the M2TW/RTW engine, the user's REX/M2EX fork, or any other project.
- **No assets** were copied: no models, textures, UI images, fonts, icons, audio, map data, text or names.
- **No reverse engineering** of Total War executables, data files or formats was performed for Siltcrown.
- **No Total War trademarks or trade dress** are used in the game's name, UI, world or art direction.

The M2TW/RTW source is an engine for commercial games owned by their rightsholders; it is read here only as reference for what a 3D campaign-map game needs to do. Everything that appears in Siltcrown is written, generated or licensed separately.

## What Siltcrown does differently

- Original low-poly art direction: a ring continent around an inland sea, bronze/iron-age, invented cultures and names.
- A small, complete scope: four factions, twelve provinces, one campaign, a small set of units.
- A C++20 + raylib implementation, not a DirectX/Windows engine.
- A clean licence stack compatible with the project's no-cost/share-alike terms: original code and assets under CC BY-NC-SA 4.0 + source availability, permissive libraries only.
- Built for AI-assisted development: small files, deterministic tests, explicit build/test commands, no GUI-only state.

## Local references (development machine only)

The sources located through the M2TW/Build configuration were:

- Pannoniae's `m2tw` source checkout (`clones/m2tw-2022` under the local pipeline root).
- The local `rex-m2ex-offshoot` fork checkout.

Those paths are intentionally not part of this repository. They are read-only references and are not shipped, linked or copied.
