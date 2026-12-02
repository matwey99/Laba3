#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
"$ROOT/scripts/build.sh"
DB=/tmp/lr3_demo.bin
rm -f "$DB"
"$ROOT/build/dbms" --file "$DB" --query 'MCREATE arr 2'
"$ROOT/build/dbms" --file "$DB" --query 'MPUSH arr a'
"$ROOT/build/dbms" --file "$DB" --query 'MPUSH arr b'
"$ROOT/build/dbms" --file "$DB" --query 'MPRINT arr'
"$ROOT/build/dbms" --file "$DB" --query 'TINSERT tree root'
"$ROOT/build/dbms" --file "$DB" --query 'TINORDER tree'
