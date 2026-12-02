#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="$ROOT/build-coverage"
COVERAGE_DIR="$ROOT/task2/cpp/coverage_report"
PREFIX="${CMAKE_PREFIX_PATH:-$(brew --prefix 2>/dev/null || true)}"

rm -rf "$BUILD_DIR" "$COVERAGE_DIR"
cmake -S "$ROOT" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Debug \
    -DLR3_ENABLE_COVERAGE=ON \
    -DLR3_BUILD_BENCHMARKS=OFF \
    ${PREFIX:+-DCMAKE_PREFIX_PATH="$PREFIX"}
cmake --build "$BUILD_DIR" -j "$(sysctl -n hw.ncpu 2>/dev/null || nproc)"

ctest --test-dir "$BUILD_DIR" --output-on-failure
"$ROOT/task2/cpp/tests/cli_test.sh" "$BUILD_DIR/dbms"

mkdir -p "$COVERAGE_DIR"
gcovr -r "$ROOT" --merge-lines --filter 'task1/cpp/|task3/cpp/' \
    --html --html-details -o "$COVERAGE_DIR/index.html" \
    --txt "$COVERAGE_DIR/summary.txt" \
    --json "$COVERAGE_DIR/summary.json" \
    --lcov "$COVERAGE_DIR/lcov.info"
genhtml "$COVERAGE_DIR/lcov.info" -o "$COVERAGE_DIR/lcov-html" \
    --ignore-errors inconsistent,corrupt,unsupported >/dev/null

cat "$COVERAGE_DIR/summary.txt"
