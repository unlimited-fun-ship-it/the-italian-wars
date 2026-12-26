# Third-party notices

Siltcrown's own code, world, writing, models, textures, UI and audio are licensed under CC BY-NC-SA 4.0 + the source-availability requirement in [LICENSE](LICENSE). The following third-party components keep their own licenses.

## raylib 5.5

- Project: https://www.raylib.com/ — https://github.com/raysan5/raylib
- Used for: windowing, input, 3D rendering, font rasterisation, image output and build integration.
- License: zlib/libpng-style permissive license. Full text: [third_party/raylib-LICENSE.txt](third_party/raylib-LICENSE.txt).
- raylib is fetched by CMake at configure time; its source is not vendored in this repository.

## DejaVu fonts

- Files: `assets/fonts/DejaVuSans.ttf`, `assets/fonts/DejaVuSans-Bold.ttf`, `assets/fonts/DejaVuSerif-Bold.ttf`.
- Source: the DejaVu fonts project, https://dejavu-fonts.github.io/ (system package `fonts-dejavu-core`).
- License: Bitstream Vera / Arev / DejaVu license terms. Full text: [assets/fonts/LICENSE-DejaVu.txt](assets/fonts/LICENSE-DejaVu.txt).
- The fonts are third-party assets; they are not original Siltcrown work and are not relicensed under CC BY-NC-SA 4.0.

## Build time

CMake, GCC/Clang, the C++ standard library and the X11/OpenGL development packages are build tools, not shipped as part of the game. They retain their own licenses.

No Creative Assembly, SEGA or Total War code, data, models, textures, UI, audio, names or other assets are included in Siltcrown.
