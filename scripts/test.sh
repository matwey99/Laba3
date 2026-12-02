#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT/build}"

"$ROOT/scripts/build.sh" "$BUILD_DIR"
ctest --test-dir "$BUILD_DIR" --output-on-failure
"$ROOT/task2/cpp/tests/cli_test.sh" "$BUILD_DIR/dbms"
