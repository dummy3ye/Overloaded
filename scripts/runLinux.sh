#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

BUILD_DIR=build
if [[ -f "$BUILD_DIR/CMakeCache.txt" ]] &&
   ! grep -Fqx "CMAKE_HOME_DIRECTORY:INTERNAL=$(pwd)" "$BUILD_DIR/CMakeCache.txt"; then
    BUILD_DIR="build-$(basename "$PWD")"
fi

exec "./$BUILD_DIR/src/overloaded" "$@"
