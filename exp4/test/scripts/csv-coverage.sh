#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/environment.sh
args=()
if [[ -n "${CAMPUS_DEPS_ROOT:-}" ]]; then
  args+=("-DSQLite3_INCLUDE_DIR=$CAMPUS_DEPS_ROOT/include"
         "-DSQLite3_LIBRARY=$CAMPUS_DEPS_ROOT/lib/x86_64-linux-gnu/libsqlite3.a")
fi
build=build-csv-coverage
out=evidence/csv
mkdir -p "$out"
cmake -S . -B "$build" -DBUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_CXX_COMPILER=g++ \
  -DCMAKE_CXX_FLAGS="-O0 -g --coverage" "${args[@]}"
cmake --build "$build" --target csv_cell_tests -j2
obj="$build/CMakeFiles/campus_core.dir/src/database.cpp"
rm -f "$obj.gcda"
ctest --test-dir "$build" -R '^csv_cell$' -V | tee "$out/tests.log"
(cd "$build" && gcov -j CMakeFiles/campus_core.dir/src/database.cpp.gcno >gcov.log)
python3 - "$build/database.cpp.gcov.json.gz" <<'PY' | tee "$out/coverage.txt"
import gzip, json, sys
with gzip.open(sys.argv[1]) as stream:
    data = json.load(stream)
source, func = [(s, f) for s in data['files'] if s['file'].endswith('/database.cpp')
                for f in s['functions'] if f['demangled_name'].startswith('campus::CsvCell(')][0]
counts = {}
for line in source['lines']:
    if line.get('function_name') == func['name']:
        n = line['line_number']
        counts[n] = counts.get(n, 0) + line['count']
hits = sum(c > 0 for c in counts.values())
print('GCC', data['gcc_version'], 'campus::CsvCell calls:', func['execution_count'])
print(f'Line coverage: {hits}/{len(counts)} = {hits/len(counts):.2%}')
for n, count in sorted(counts.items()):
    print(f'src/database.cpp:{n} hits={count}')
if hits / len(counts) < 0.8:
    sys.exit(1)
PY
