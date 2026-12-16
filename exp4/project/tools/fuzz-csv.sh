#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/environment.sh
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/in"
printf 'hello,"test"' > "$work/in/start"
args=(-Iinclude)
if [[ -n "${CAMPUS_DEPS_ROOT:-}" ]]; then
  args+=(-I"$CAMPUS_DEPS_ROOT/include" -L"$CAMPUS_DEPS_ROOT/lib/x86_64-linux-gnu")
fi
afl-g++ -std=c++17 -O0 "${args[@]}" tests/csv_fuzz.cpp src/database.cpp -lsqlite3 -o "$work/csv"
AFL_NO_UI=1 AFL_NO_AFFINITY=1 AFL_SKIP_CPUFREQ=1 AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1 \
 afl-fuzz -V 5 -i "$work/in" -o "$work/out" -- "$work/csv" > "$work/run.log" 2>&1
mkdir -p evidence/fuzz-csv
cp "$work/out/default/fuzzer_stats" evidence/fuzz-csv/
cp "$work/run.log" evidence/fuzz-csv/run.log
cp -r "$work/out/default/crashes" evidence/fuzz-csv/
