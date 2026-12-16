#!/usr/bin/env bash
# Run from any directory. Override CPPCHECK for a portable installation.
set -euo pipefail
project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
source "$project_dir/tools/environment.sh"
cd "$project_dir/.."
cppcheck_bin="${CPPCHECK:-cppcheck}"
"$cppcheck_bin" --version
cmake_args=(-S "$project_dir" -B "$project_dir/build-cppcheck" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DBUILD_GUI=ON -DBUILD_TESTING=ON)
include_args=()
if [[ -n "${CAMPUS_DEPS_ROOT:-}" ]]; then
  cmake_args+=(-DCMAKE_PREFIX_PATH="$CAMPUS_DEPS_ROOT")
  include_args+=(-I"$CAMPUS_DEPS_ROOT/include")
fi
cmake "${cmake_args[@]}"
output_dir="$project_dir/evidence/cppcheck"
mkdir -p "$output_dir"
"$cppcheck_bin" --version > "$output_dir/version.txt"
"$cppcheck_bin" --project="$project_dir/build-cppcheck/compile_commands.json" \
  --std=c++17 --platform=unix64 --library=qt --enable=all --inline-suppr \
  "${include_args[@]}" --xml --xml-version=2 --output-file="$output_dir/results.xml" \
  > "$output_dir/scan.log" 2>&1
python3 - "$output_dir" "$project_dir" <<'PY'
import collections
import hashlib
import json
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
out, project = map(Path, sys.argv[1:])
errors = ET.parse(out / 'results.xml').findall('.//error')
items = []
for e in errors:
    locations = e.findall('location')
    first = locations[0] if locations else None
    items.append({'severity': e.get('severity'), 'id': e.get('id'),
                  'file': first.get('file') if first is not None else '',
                  'line': first.get('line') if first is not None else '',
                  'message': e.get('msg')})
summary = {'version': (out / 'version.txt').read_text().strip(),
           'by_severity': dict(collections.Counter(i['severity'] for i in items)),
           'by_id': dict(collections.Counter(i['id'] for i in items)),
           'source_sha256': {str(p.relative_to(project)): hashlib.sha256(p.read_bytes()).hexdigest()
                             for d in ('src', 'include', 'tests', 'tools')
                             for p in sorted((project / d).rglob('*'))
                             if p.suffix in ('.cpp', '.h', '.hpp')}}
(out / 'summary.json').write_text(json.dumps(summary, ensure_ascii=False, indent=2) + '\n')
(out / 'diagnostics.txt').write_text(''.join(
    f"{i['file']}:{i['line']}: [{i['severity']}] {i['id']}: {i['message']}\n"
    for i in items), encoding='utf-8')
print(json.dumps(summary['by_severity'], ensure_ascii=False))
# Distinguish findings from configuration/parse failures; keep all diagnostics.
if any(i['severity'] == 'error' for i in items):
    sys.exit(1)
PY
