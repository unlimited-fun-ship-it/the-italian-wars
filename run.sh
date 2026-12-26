#!/usr/bin/env bash
# Build and run The Italian Wars.
set -euo pipefail
cd "$(dirname "$0")"

if [ ! -d build ]; then
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
fi
cmake --build build -j"$(nproc)"
exec ./build/italian-wars "$@"
