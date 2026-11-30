#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

BUILD_DIR=build
if [[ -f "$BUILD_DIR/CMakeCache.txt" ]] &&
   ! grep -Fqx "CMAKE_HOME_DIRECTORY:INTERNAL=$(pwd)" "$BUILD_DIR/CMakeCache.txt"; then
    BUILD_DIR="build-$(basename "$PWD")"
fi

cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" -j"$(nproc)"
echo "Built: $BUILD_DIR/src/overloaded  (run scripts/runLinux.sh)"
