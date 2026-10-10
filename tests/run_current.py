#!/usr/bin/env python3
"""Run selected current-module host regressions; never contacts a camera."""
from pathlib import Path
import json, os, platform, subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build/current-host-tests'

def main():
    OUT.mkdir(parents=True, exist_ok=True)
    sdk = subprocess.check_output(['xcrun','--show-sdk-path'],text=True).strip() if platform.system()=='Darwin' else None
    cases = json.loads((ROOT/'tests/current_host_cases.json').read_text())
    results=[]
    for case in cases:
        cxx=case['cxx']
        compiler=os.environ.get('CXX' if cxx else 'CC', 'clang++' if cxx else 'clang')
        args=[compiler]
        if sdk:
            args+=['-isysroot',sdk]
            if cxx: args+=['-isystem',sdk+'/usr/include/c++/v1']
        args+=['-O2','-Wall','-Wextra','-Werror','-UNDEBUG','-std=c++17' if cxx else '-std=c11','-I',str(ROOT)]
        if cxx: args+=['-pthread']
        target=OUT/case['name']
        args+=case['defines']+case['sources']+['-o',str(target)]
        compile_result=subprocess.run(args,cwd=ROOT,capture_output=True,text=True)
        run_result=subprocess.run([str(target)],cwd=ROOT,capture_output=True,text=True) if compile_result.returncode==0 else None
        clean=lambda text:text.replace(str(ROOT),'${ROOT}')
        result=dict(name=case['name'],compile_argv=[clean(v) for v in args],compile_exit=compile_result.returncode,compile_output=clean(compile_result.stdout+compile_result.stderr),run_exit=run_result.returncode if run_result else None,stdout=clean(run_result.stdout) if run_result else '',stderr=clean(run_result.stderr) if run_result else '')
        results.append(result)
        (OUT/'RESULTS.json').write_text(json.dumps(dict(level='host',camera_accessed=False,hardware_acceptance=False,tests=results),indent=2)+'\n')
        if compile_result.returncode or not run_result or run_result.returncode:
            print(result['compile_output']+result['stdout']+result['stderr'])
            raise SystemExit('FAIL '+case['name'])
        print('PASS '+case['name']+': '+result['stdout'].strip())

if __name__=='__main__': main()
