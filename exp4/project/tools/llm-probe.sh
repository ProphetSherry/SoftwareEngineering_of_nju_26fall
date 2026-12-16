#!/usr/bin/env bash
# Post-repair regression; pre-repair evidence remains in analyze/ChatGPT.
set -euo pipefail
project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
source "$project_dir/tools/environment.sh"
mkdir -p "$project_dir/build-llm"
args=(-I"$project_dir/include")
if [[ -n "${CAMPUS_DEPS_ROOT:-}" ]]; then
 args+=(-I"$CAMPUS_DEPS_ROOT/include" -L"$CAMPUS_DEPS_ROOT/lib/x86_64-linux-gnu")
fi
c++ -std=c++17 "${args[@]}" "$project_dir/tests/repair_tests.cpp" \
 "$project_dir/src/service.cpp" "$project_dir/src/database.cpp" -lsqlite3 -lcrypt -o "$project_dir/build-llm/probe"
python3 "$project_dir/tools/run-repair-tests.py" "$project_dir/build-llm/probe"
