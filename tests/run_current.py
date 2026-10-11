#!/usr/bin/env python3
"""Run selected current-module host regressions; never contacts a camera."""
from pathlib import Path
import hashlib, json, os, platform, subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build/current-host-tests'

def identity(relative):
    data = (ROOT / relative).read_bytes()
    return dict(path=relative, bytes=len(data), sha256=hashlib.sha256(data).hexdigest())

def main():
    OUT.mkdir(parents=True, exist_ok=True)
    sdk = subprocess.check_output(['xcrun','--show-sdk-path'],text=True).strip() if platform.system()=='Darwin' else None
    cases = json.loads((ROOT/'tests/current_host_cases.json').read_text())
    cases_identity = identity('tests/current_host_cases.json')
    runner_identity = identity('tests/run_current.py')
    # Bind explicit test units and registered production headers. This is not
    # presented as the host compiler's actual preprocessor dependency closure.
    members = {s for case in cases for s in case['sources'] + case.get('c_sources', [])}
    recipes = json.loads((ROOT/'tools/repro/recipes.json').read_text())
    members.update(v['path'].removeprefix('${ROOT}/') for v in recipes['project_source_header_closure'])
    tested_sources = [identity(p) for p in sorted(members)]
    def check_inputs():
        for original in [cases_identity, runner_identity] + tested_sources:
            if identity(original['path']) != original:
                raise ValueError('Host-test input changed during run: ' + original['path'])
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
        c_commands=[]
        c_results=[]
        c_objects=[]
        for index,source in enumerate(case.get('c_sources',[])):
            obj=OUT/(case['name']+'-c'+str(index)+'.o')
            c_args=[os.environ.get('CC','clang')]
            if sdk: c_args+=['-isysroot',sdk]
            c_args+=['-O2','-Wall','-Wextra','-Werror','-UNDEBUG','-std=c11','-I',str(ROOT)]
            c_args+=case['defines']+case.get('c_defines',[])+['-c',source,'-o',str(obj)]
            c_commands.append(c_args)
            c_result=subprocess.run(c_args,cwd=ROOT,capture_output=True,text=True)
            c_results.append(c_result)
            if c_result.returncode: break
            c_objects.append(str(obj))
        args+=case['defines']+case['sources']+c_objects+['-o',str(target)]
        compile_result=c_results[-1] if c_results and c_results[-1].returncode else subprocess.run(args,cwd=ROOT,capture_output=True,text=True)
        runs=[]
        if compile_result.returncode==0:
            for values in case.get('runs',[[]]):
                argv=[str(target)]+values
                result=subprocess.run(argv,cwd=ROOT,capture_output=True,text=True)
                runs.append(dict(args=values,exit=result.returncode,stdout=result.stdout,stderr=result.stderr))
                if result.returncode:
                    break
        def clean(text):
            text = text.replace(str(ROOT), '${ROOT}')
            return text.replace(sdk, '${HOST_SDK}') if sdk else text
        compile_outputs=c_results+([] if compile_result in c_results else [compile_result])
        result=dict(name=case['name'],compile_argv=[clean(v) for v in args],c_compile_commands=[[clean(v) for v in argv] for argv in c_commands],compile_exit=compile_result.returncode,compile_output=clean(''.join(r.stdout+r.stderr for r in compile_outputs)),run_exit=runs[-1]['exit'] if runs else None,stdout=clean(''.join(r['stdout'] for r in runs)),stderr=clean(''.join(r['stderr'] for r in runs)),runs=[dict(args=r['args'],exit=r['exit']) for r in runs])
        results.append(result)
        check_inputs()
        passed = len(results) == len(cases) and all(v['compile_exit'] == 0 and v['run_exit'] == 0 for v in results)
        (OUT/'RESULTS.json').write_text(json.dumps(dict(level='host',camera_accessed=False,hardware_acceptance=False,
            cases_manifest=cases_identity,runner=runner_identity,tested_source_members=tested_sources,
            all_passed=passed,tests=results),indent=2)+'\n')
        if compile_result.returncode or not runs or runs[-1]['exit']:
            print(result['compile_output']+result['stdout']+result['stderr'])
            raise SystemExit('FAIL '+case['name'])
        print('PASS '+case['name']+': '+result['stdout'].strip())

if __name__=='__main__': main()
