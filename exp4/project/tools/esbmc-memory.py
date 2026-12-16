#!/usr/bin/env python3
"""Verify intentional memory defects separately from the application build."""
from pathlib import Path
import json,os,shutil,subprocess
project=Path(__file__).resolve().parents[1]
tool=os.environ.get('ESBMC') or shutil.which('esbmc')
if not tool: raise SystemExit('Install ESBMC or set ESBMC=/path/to/esbmc')
out=project/'evidence/memory-esbmc';out.mkdir(parents=True,exist_ok=True)
results=[]
for mode in (1,2,3):
 command=[tool,'formal/memory_harness.cpp',f'-DMODE={mode}','--64','--unwind','8','--memory-leak-check','--multi-property','--z3']
 run=subprocess.run(command,cwd=project,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=60)
 (out/f'memory-{mode}.log').write_text(run.stdout)
 assert run.returncode!=0 and 'VERIFICATION FAILED' in run.stdout
 results.append({'mode':mode,'command':command,'exit_code':run.returncode})
command=[tool,'tests/memory_faults_fixed.cpp','--64','--unwind','8','--memory-leak-check','--multi-property','--z3']
run=subprocess.run(command,cwd=project,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=60)
(out/'fixed.log').write_text(run.stdout)
assert run.returncode==0 and 'VERIFICATION SUCCESSFUL' in run.stdout
(out/'summary.json').write_text(json.dumps(results,indent=2)+'\n')
print('Three intentional defects found; corrected sample verified')
