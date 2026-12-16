#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
ulimit -c 0
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/in"
printf 31 > "$work/in/start"
afl-g++ -O0 tests/fuzz_demo/counter.cpp -o "$work/counter"
AFL_NO_UI=1 AFL_NO_AFFINITY=1 AFL_SKIP_CPUFREQ=1 AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1 \
  afl-fuzz -V 5 -i "$work/in" -o "$work/out" -- "$work/counter" >"$work/run.log" 2>&1 ||
  { tail -20 "$work/run.log"; exit 1; }
python3 - "$work" <<'PY'
from pathlib import Path
import subprocess, signal, sys, shutil
root = Path(sys.argv[1])
out = root / 'out/default'
cases = sorted((out / 'crashes').glob('id:*'))
if not cases:
    sys.exit('No saved crash')
dest = Path('evidence/fuzz')
dest.mkdir(parents=True, exist_ok=True)
exe = root / 'plain'
subprocess.run(['g++', '-std=c++17', 'tests/fuzz_demo/counter.cpp', '-o', exe], check=True)
def replay(data):
    return subprocess.run([exe], input=data, capture_output=True)
if replay(b'31').returncode != 0:
    sys.exit('Seed failed')
lines = ['seed 31: exit 0']
for i, case in enumerate(cases, 1):
    data = case.read_bytes()
    result = replay(data)
    if result.returncode != -signal.SIGABRT or b'booked + remaining' not in result.stderr:
        sys.exit('Unexpected replay result')
    name = f'case-{i}.bin'
    (dest / name).write_bytes(data)
    lines.extend([case.name, f'{name} hex={data.hex()} SIGABRT', result.stderr.decode().strip()])
shutil.copyfile(out / 'fuzzer_stats', dest / 'fuzzer_stats')
(dest / 'replay.log').write_text('\n'.join(lines) + '\n')
print(*lines, sep='\n')
PY
