#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
go build -o build/go-dbms ./task3/go
DB=/tmp/lr3_demo.json
rm -f "$DB"
./build/go-dbms --file "$DB" --query 'MCREATE arr 2'
./build/go-dbms --file "$DB" --query 'MPUSH arr a'
./build/go-dbms --file "$DB" --query 'MPUSH arr b'
./build/go-dbms --file "$DB" --query 'MPRINT arr'
./build/go-dbms --file "$DB" --query 'TINSERT tree root'
./build/go-dbms --file "$DB" --query 'TINORDER tree'
