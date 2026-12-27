# Inspiration and clean-room notes

The Italian Wars is an original game. This note records the references read for design inspiration and the boundary we keep. The project was previously a fictional Bronze-Age-style prototype called Siltcrown; that invented world was replaced by the real historical setting of Italy in 1508, and none of its names, map data or assets remain.

## What was consulted

- The public **REX/M2EX build tooling** and configuration in the development environment, to locate the locally downloaded engine sources.
- The locally available **M2TW/RTW Resurrected** engine sources used by the REX/M2EX projects (Pannoniae's `m2tw` source and a local fork of it).
- General, publicly known grand-strategy design vocabulary: turn-based campaign, real-time tactical battles, province ownership, army stacks, morale, formations, flanking, auto-resolve.
- The **Larkspur** project's C++/raylib build pattern (CMake, raylib from source, headless tests) for project setup only.
- Public-domain **Natural Earth** 1:50m Admin 0 country data for the Italian mainland coastline. Only the coastline is used; see [DATA_SOURCES.md](DATA_SOURCES.md).
- General public historical knowledge of Italy and the Italian Wars: the powers, cities and broad 1508 situation. No modern book text, map scan or game content was copied.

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
- **No reverse engineering** of Total War executables, data files or formats was performed for The Italian Wars.
- **No content from "The Broken Shore"** was reused. It is a separate earlier project.
- **No map data from the M2TW/RTW engine, REX/M2EX or the reference checkout** was copied. The campaign map uses the public-domain Natural Earth coastline and original relief/province logic.
- **No Total War trademarks or trade dress** are used in the game's name, UI, world or art direction.

The M2TW/RTW source is an engine for commercial games owned by their rightsholders; it is read here only as reference for what a 3D campaign-map game needs to do. Everything that appears in The Italian Wars is written, generated or licensed separately, apart from the public-domain coastline and the third-party components recorded in the notices.

## What The Italian Wars does differently

- A real historical setting — Italy in 1508, with four real powers (France, Venice, the Papal States, Spain) and real cities — rather than a fantasy or pseudo-historical world.
- Original low-poly art direction: 3D campaign terrain, settlements, armies, banners, shaders and UI; all models and writing are original, not tied to any commercial game.
- A small, complete scope: four base factions (powers are data 2–8 from v1.34.0), twelve provinces, one base campaign, a small set of units.
- A C++20 + raylib implementation, not a DirectX/Windows engine.
- A clean licence stack compatible with the project's no-cost/share-alike terms: original code and assets under CC BY-NC-SA 4.0 + source availability, permissive libraries only.
- Built for AI-assisted development: small files, deterministic tests, explicit build/test commands, no GUI-only state.

## Local references (development machine only)

The sources located through the M2TW/Build configuration were:

- Pannoniae's `m2tw` source checkout (`clones/m2tw-2022` under the local pipeline root).
- The local `rex-m2ex-offshoot` fork checkout.

Those paths are intentionally not part of this repository. They are read-only references and are not shipped, linked or copied.
