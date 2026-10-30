import subprocess,json
from pathlib import Path
root=Path.cwd();sdk=subprocess.check_output(['xcrun','--show-sdk-path'],text=True).strip();out=root/'build/perf146';results=[]
for case in json.load(open('tests/current_host_cases.json')):
 if case['name'] not in ('jpeg_probe_stream146','melody_runtime','jpeg_share_lifecycle146','de_display_mapping146'):continue
 objects=[]
 for i,source in enumerate(case.get('c_sources',[])):
  obj=out/(case['name']+f'-san-{i}.o')
  cmd=['clang','-isysroot',sdk,'-O1','-g','-std=c11','-fsanitize=address,undefined','-I.']+case['defines']+['-c',source,'-o',str(obj)]
  subprocess.run(cmd,check=True);objects.append(str(obj))
 cmd=['clang++' if case['cxx'] else 'clang','-isysroot',sdk]
 if case['cxx']:cmd+=['-isystem',sdk+'/usr/include/c++/v1']
 target=out/(case['name']+'-san')
 cmd+=['-O1','-g','-std=c++17' if case['cxx'] else '-std=c11','-fsanitize=address,undefined','-pthread','-I.']+case['defines']+case['sources']+objects+['-o',str(target)]
 subprocess.run(cmd,check=True)
 r=subprocess.run([str(target)],capture_output=True,text=True,timeout=30)
 results.append(dict(case=case['name'],exit=r.returncode,stdout=r.stdout,stderr=r.stderr));assert not r.returncode,r.stderr
# The native-style file+actual JPEG parser is also instrumented (vendor codec
# remains the previously built library; do not claim vendor internals ASan).
v=root/'build/repro7.6.0/jpegvendor';target=out/'codec-san'
subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-DIQ4_DECODER_HOST_TEST55','-I'+str(v),'tools/firmware/stock_jpeg_decode_55_memory/decode.c','tools/firmware/stock_jpeg_decode_55_memory/file.c','tools/firmware/stock_jpeg_gallery_55/exif.c','analysis/firmware/system_performance_146/fix_7_6/test_codec.c',str(out/'decode_before.o'),str(out/'jpeg/libjpeg.a'),'-o',str(target)],check=True)
for name in ['baseline','large_app','conflict_exif','truncated_entropy','malformed_app']:
 r=subprocess.run([str(target),str(out/(name+'.jpg'))],capture_output=True,text=True,timeout=30);results.append(dict(case='codec-'+name,exit=r.returncode,stdout=r.stdout,stderr=r.stderr));assert not r.returncode,r.stderr
(out/'SANITIZERS.json').write_text(json.dumps(dict(level='host ASan UBSan (project modules; vendor codec not instrumented)',camera_accessed=False,cases=results),indent=2)+'\n');print([(r['case'],r['exit']) for r in results])
