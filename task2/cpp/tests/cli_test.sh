#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/dbms}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
FILE="$TMP/db.bin"

fail() {
    echo "CLI TEST FAILED: $*" >&2
    exit 1
}

expect_eq() {
    local actual="$1"
    local expected="$2"
    local label="$3"
    if [[ "$actual" != "$expected" ]]; then
        fail "$label: expected '$expected', got '$actual'"
    fi
}

run_query() {
    "$BIN" --file "$FILE" --query "$1"
}

expect_eq "$("$BIN" --help | head -n 1)" "Usage: $BIN [--file <path>] [--format auto|binary|text] [--query <command>]" "help"

if "$BIN" --unknown >/dev/null 2>&1; then
    fail "unknown argument must fail"
fi

expect_eq "$(run_query 'MCREATE arr 2')" "-> OK" "MCREATE"
expect_eq "$(run_query 'MPUSH arr a')" "-> a" "MPUSH a"
expect_eq "$(run_query 'MPUSH arr b')" "-> b" "MPUSH b"
expect_eq "$(run_query 'MINSERT arr 1 x')" "-> x" "MINSERT"
expect_eq "$(run_query 'MGET arr 1')" "-> x" "MGET"
expect_eq "$(run_query 'MSET arr 1 y')" "-> y" "MSET"
expect_eq "$(run_query 'MPRINT arr')" "-> [a, y, b]" "MPRINT"
expect_eq "$(run_query 'MDEL arr 1')" "-> y" "MDEL"
expect_eq "$(run_query 'MLEN arr')" "-> 2" "MLEN"
expect_eq "$(run_query 'PRINT arr')" "-> [a, b]" "PRINT"

expect_eq "$(run_query 'FCREATE fl')" "-> OK" "FCREATE"
expect_eq "$(run_query 'FPUSHHEAD fl b')" "-> b" "FPUSHHEAD"
expect_eq "$(run_query 'FPUSHHEAD fl a')" "-> a" "FPUSHHEAD"
expect_eq "$(run_query 'FPUSHTAIL fl c')" "-> c" "FPUSHTAIL"
expect_eq "$(run_query 'FPUSHBEFORE fl b x')" "-> x" "FPUSHBEFORE"
expect_eq "$(run_query 'FPUSHAFTER fl b y')" "-> y" "FPUSHAFTER"
expect_eq "$(run_query 'FPRINT fl')" "-> [a -> x -> b -> y -> c]" "FPRINT"
expect_eq "$(run_query 'FPRINTREV fl')" "-> [c -> y -> b -> x -> a]" "FPRINTREV"
expect_eq "$(run_query 'FFIND fl b')" "-> TRUE" "FFIND"
expect_eq "$(run_query 'FGET fl 2')" "-> b" "FGET"
expect_eq "$(run_query 'FDELBEFORE fl b')" "-> x" "FDELBEFORE"
expect_eq "$(run_query 'FDELAFTER fl b')" "-> y" "FDELAFTER"
expect_eq "$(run_query 'FDELVAL fl b')" "-> b" "FDELVAL"
expect_eq "$(run_query 'FREVERSE fl')" "-> OK" "FREVERSE"
expect_eq "$(run_query 'FPRINT fl')" "-> [c -> a]" "FPRINT reversed"
expect_eq "$(run_query 'FDELHEAD fl')" "-> c" "FDELHEAD"
expect_eq "$(run_query 'FDELTAIL fl')" "-> a" "FDELTAIL"

expect_eq "$(run_query 'LCREATE ll')" "-> OK" "LCREATE"
expect_eq "$(run_query 'LPUSHTAIL ll a')" "-> a" "LPUSHTAIL"
expect_eq "$(run_query 'LPUSHTAIL ll b')" "-> b" "LPUSHTAIL"
expect_eq "$(run_query 'LPRINTREV ll')" "-> [b <-> a]" "LPRINTREV"

expect_eq "$(run_query 'SPUSH st one')" "-> one" "SPUSH"
expect_eq "$(run_query 'SPUSH st two')" "-> two" "SPUSH"
expect_eq "$(run_query 'SPEEK st')" "-> two" "SPEEK"
expect_eq "$(run_query 'SPOP st')" "-> two" "SPOP"
expect_eq "$(run_query 'SPRINT st')" "-> top -> [one]" "SPRINT"

expect_eq "$(run_query 'QPUSH qu one')" "-> one" "QPUSH"
expect_eq "$(run_query 'QPUSH qu two')" "-> two" "QPUSH"
expect_eq "$(run_query 'QPEEK qu')" "-> one" "QPEEK"
expect_eq "$(run_query 'QPOP qu')" "-> one" "QPOP"
expect_eq "$(run_query 'QPRINT qu')" "-> front -> [two] -> back" "QPRINT"

expect_eq "$(run_query 'HCREATE ht 4')" "-> OK" "HCREATE"
expect_eq "$(run_query 'HSET ht key value')" "-> value" "HSET"
expect_eq "$(run_query 'HGET ht key')" "-> value" "HGET"
expect_eq "$(run_query 'HCONTAINS ht key')" "-> TRUE" "HCONTAINS"
expect_eq "$(run_query 'HLEN ht')" "-> 1" "HLEN"

expect_eq "$(run_query 'CCREATE ct 4')" "-> OK" "CCREATE"
expect_eq "$(run_query 'CSET ct key value')" "-> value" "CSET"
expect_eq "$(run_query 'CGET ct key')" "-> value" "CGET"
expect_eq "$(run_query 'CCONTAINS ct key')" "-> TRUE" "CCONTAINS"

expect_eq "$(run_query 'TINSERT tree a')" "-> a" "TINSERT"
expect_eq "$(run_query 'TINSERT tree b')" "-> b" "TINSERT"
expect_eq "$(run_query 'TINSERT tree c')" "-> c" "TINSERT"
expect_eq "$(run_query 'TINORDER tree')" "-> b a c" "TINORDER"
expect_eq "$(run_query 'TISCOMPLETE tree')" "-> TRUE" "TISCOMPLETE"
expect_eq "$(run_query 'TISFULL tree')" "-> TRUE" "TISFULL"

expect_eq "$(run_query 'HELP' | cut -c1-9)" "-> comman" "HELP"

printf 'not a database' >"$TMP/bad.bin"
if "$BIN" --file "$TMP/bad.bin" --query 'MCREATE arr' >/dev/null 2>&1; then
    fail "corrupt database must fail"
fi
if "$BIN" --file "$FILE" --query 'MGET absent 0' >/dev/null 2>&1; then
    fail "missing container must fail"
fi

INTERACTIVE="$(printf 'MPUSH arr c\nMPRINT arr\nEXIT\n' | "$BIN" --file "$FILE")"
if [[ "$INTERACTIVE" != *"-> [a, b, c]"* ]]; then
    fail "interactive mode did not append and print the array: $INTERACTIVE"
fi

expect_eq "$("$BIN" --file="$FILE" --query='MPRINT arr')" "-> [a, b, c]" "equals syntax"

TEXT_FILE="$TMP/db.txt"
expect_eq "$("$BIN" --file "$TEXT_FILE" --format text --query 'MPUSH arr textvalue')" "-> textvalue" "text format push"
expect_eq "$(head -n 1 "$TEXT_FILE")" "LR3TEXT 1" "text format header"
expect_eq "$("$BIN" --file "$TEXT_FILE" --query 'MGET arr 0')" "-> textvalue" "text format auto load"
expect_eq "$("$BIN" --file="$TEXT_FILE" --format=text --query='MPRINT arr')" "-> [textvalue]" "text format equals syntax"

if "$BIN" --file "$TEXT_FILE" --format binary --query 'MGET arr 0' >/dev/null 2>&1; then
    fail "binary format must not accept a text database"
fi

echo "CLI tests passed"
