#!/usr/bin/env python3
"""Run seven scoped ESBMC properties and retain complete logs and exit codes."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys
import time

project = Path(__file__).resolve().parents[1]
out = project / 'evidence/esbmc'
out.mkdir(parents=True, exist_ok=True)
subprocess.run([sys.executable, str(project/'formal/extract_rules.py')], check=True)
exe = os.environ.get('ESBMC') or shutil.which('esbmc')
if not exe:
    raise SystemExit('ESBMC not found; install the official release or set ESBMC=/path/to/esbmc')
version = subprocess.run([exe, '--version'], text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
(out/'version.txt').write_text(version.stdout)
if version.returncode: raise SystemExit('ESBMC --version failed')
properties = [
 ('F01','serialized_capacity','SUCCESSFUL'),
 ('F02','receipt_deadline','SUCCESSFUL'),
 ('F03','checkin_interval','SUCCESSFUL'),
 ('F04','transition_whitelist','SUCCESSFUL'),
 ('F05','expired_capacity','SUCCESSFUL'),
 ('F06','version_authorization','SUCCESSFUL'),
 ('F07','backup_retry','SUCCESSFUL'),
]
results = []
for number, (property_id, name, expected) in enumerate(properties, 1):
    cmd = [exe, 'formal/checks.cpp', '-I', 'formal', f'-DCASE={number}',
           '--64', '--unwind', '8', '--overflow-check', '--multi-property', '--z3']
    started = time.monotonic()
    try:
        run = subprocess.run(cmd, cwd=project, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, text=True, timeout=60)
        output, code = run.stdout, run.returncode
    except subprocess.TimeoutExpired as error:
        output = (error.stdout or b'')
        if isinstance(output, bytes): output = output.decode(errors='replace')
        output += '\nRUNNER TIMEOUT AFTER 60 SECONDS\n'
        code = 124
    elapsed = round(time.monotonic()-started, 3)
    log_name = f'{property_id}-{name}.log'
    (out/log_name).write_text(output)
    if 'VERIFICATION SUCCESSFUL' in output and code == 0:
        status = 'SUCCESSFUL'
    elif 'VERIFICATION FAILED' in output and f'{property_id} ' in output:
        # Assertion identifiers in counterexamples distinguish property failure from tool failure.
        status = 'FAILED'
    else:
        status = 'UNKNOWN_OR_TOOL_ERROR'
    result = {'id':property_id, 'name':name, 'command':cmd, 'exit_code':code,
              'seconds':elapsed, 'verdict':status, 'expected_for_current_model':expected,
              'log':log_name}
    results.append(result)
    print(property_id, status, 'exit='+str(code), flush=True)
summary = {'tool_version':version.stdout.strip(), 'results':results,
           'model_sha256':hashlib.sha256((project/'formal/checks.cpp').read_bytes()).hexdigest(),
           'unwind':8,'solver':'Z3','scope':'bounded scalar abstraction, not full Qt/SQLite application'}
(out/'summary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2)+'\n')
# Expected counterexamples are recorded findings, not runner failures.
sys.exit(0 if all(r['verdict']==r['expected_for_current_model'] for r in results) else 1)
