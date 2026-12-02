#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT/build}"
OUT="${2:-$ROOT/report/assets/bench_cpp.txt}"

"$ROOT/scripts/build.sh" "$BUILD_DIR"
mkdir -p "$(dirname "$OUT")"
"$BUILD_DIR/lr3_benchmarks" --benchmark_format=console \
    ${LR3_BENCH_TIME:+--benchmark_min_time="$LR3_BENCH_TIME"} | tee "$OUT"
