#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build-memory evidence/repair
c++ -std=c++17 -g -O0 -no-pie -fsanitize=address -fno-omit-frame-pointer tests/memory_faults_fixed.cpp -o build-memory/fixed
ASAN_OPTIONS=detect_leaks=1 build-memory/fixed > evidence/repair/memory-fixed.log 2>&1
