#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
go test -v ./... | tee task2/go/test_results.txt
go test -coverpkg=./... -coverprofile=task2/go/coverage.out ./...
go tool cover -html=task2/go/coverage.out -o task2/go/coverage.html
go test -run '^$' -bench=. -benchmem ./task2/go | tee report/assets/bench_go.txt
