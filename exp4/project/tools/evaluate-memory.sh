#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
out=evidence/evaluation
mkdir -p "$out"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/probe"; rmdir "$tmp"' EXIT
src=tests/memory_faults.cpp
check=${CPPCHECK:-cppcheck}
"$check" --version > "$out/versions.txt"
g++ -dumpfullversion >> "$out/versions.txt"
"$check" --std=c++17 --enable=warning,style --quiet "$src" 2>"$out/cppcheck.log"
g++ -std=c++17 -O0 -fanalyzer -Wno-use-after-free -c "$src" -o /dev/null 2>"$out/gcc.log"
g++ -std=c++17 -g -O0 -no-pie -fsanitize=address -fno-omit-frame-pointer "$src" -o "$tmp/probe"
failed=0
for i in 1 2 3; do
  log="$out/asan-$i.log"
  if ASAN_OPTIONS=detect_leaks=1 "$tmp/probe" "$i" >"$log" 2>&1; then
    failed=1
  fi
  grep -q 'ERROR: .*Sanitizer:' "$log" || failed=1
done
exit "$failed"
