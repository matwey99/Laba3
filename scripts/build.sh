#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT/build}"
PREFIX="${CMAKE_PREFIX_PATH:-$(brew --prefix 2>/dev/null || true)}"

cmake -S "$ROOT" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    ${PREFIX:+-DCMAKE_PREFIX_PATH="$PREFIX"}
cmake --build "$BUILD_DIR" -j "$(sysctl -n hw.ncpu 2>/dev/null || nproc)"
