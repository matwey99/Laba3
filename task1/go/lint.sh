#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
gofmt -w task1/go
go vet ./task1/go
golangci-lint run ./task1/go/...
