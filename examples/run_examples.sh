#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
cc=./build/cwj.exe
if [[ ! -x "$cc" ]]; then ./build.sh; fi
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
check() {
    local name=$1
    shift
    "$cc" -S -o "$tmp/$name.s" "examples/$name.c"
    gcc "$tmp/$name.s" -o "$tmp/$name"
    timeout 5s "$tmp/$name" > "$tmp/actual"
    printf '%s\n' "$@" > "$tmp/expected"
    diff -u "$tmp/expected" "$tmp/actual"
    echo "PASS $name"
}
check 01_hello 42
check 02_arithmetic 45 60
check 03_control_flow 12 10
check 04_functions 7
check 05_recursion 120
check 06_arrays 14
check 07_pointers 9
check 08_struct 42
check 09_switch 1
rc=0
"$cc" -o "$tmp/error.s" examples/10_diagnostics.c 2>"$tmp/error.log" || rc=$?
cat "$tmp/error.log"
[[ $rc == 1 && ! -e "$tmp/error.s" ]]
grep -Fq '[E300]' "$tmp/error.log"
echo 'PASS 10_diagnostics (expected E300)'
