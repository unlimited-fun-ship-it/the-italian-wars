#!/usr/bin/env bash
# Cross-compile the Windows (MinGW-w64) Release build from Linux.
# Requires: x86_64-w64-mingw32-g++ and CMake. Raylib is fetched by CMake.
set -euo pipefail
cd "$(dirname "$0")/.."

cmake -S . -B build-windows \
    -DCMAKE_SYSTEM_NAME=Windows \
    -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
    -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
    -DCMAKE_BUILD_TYPE=Release
cmake --build build-windows -j"$(nproc)"

echo
echo "Built: build-windows/italian-wars.exe"
echo "Run it on Windows with the assets/ directory next to the exe."
