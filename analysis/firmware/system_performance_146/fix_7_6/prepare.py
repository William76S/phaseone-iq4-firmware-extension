#!/usr/bin/env python3
"""Prepare host comparison dependencies after a full 7.6 source build.
Does not access the camera or network. Run from the repository root.
"""
from pathlib import Path
import concurrent.futures, hashlib, json, subprocess
root=Path.cwd();folder=root/'analysis/firmware/system_performance_146/fix_7_6'
out=root/'build/perf146';out.mkdir(exist_ok=True);jpeg=out/'jpeg';jpeg.mkdir(exist_ok=True)
vendor=root/'build/repro7.6.0/jpegvendor';assert vendor.is_dir(),'Run the complete 7.6 source build first'
baseline=json.loads((folder/'BASELINE.json').read_text())
source='tools/firmware/cube_lut_133/core.cpp'
original=subprocess.check_output(['git','show',baseline['commit']+':'+source])
assert hashlib.sha256(original).hexdigest()==baseline['matches_7_5_20_source_lock'][source]
(out/'lut_before.cpp').write_bytes(original.replace(b'#include "lut.h"',b'#include "../../tools/firmware/cube_lut_133/lut.h"'))
for src,name in [(out/'lut_before.cpp','before'),(root/source,'after')]:
 subprocess.run(['clang++','-std=c++17','-O2','-ffp-contract=off','-dynamiclib',str(src),'-o',str(out/f'lut_{name}.dylib')],check=True)
recipe=next(x for x in json.loads((root/'tools/repro/recipes.json').read_text())['objects'] if x['id']==20)
units=[(u['name'],False) for u in recipe['units']]
# Encoder exists only to generate test inputs; production uses its original
# native encoder. The dependency's C_ARITH switch is enabled for host tests.
units += [(n,True) for n in 'jcapimin jcapistd jccoefct jccolor jcdctmgr jchuff jcinit jcmainct jcmarker jcmaster jcparam jcphuff jcprepct jcsample jctrans jdatadst jerror jfdctflt jfdctfst jfdctint jcarith'.split()]
def compile(unit):
 name,encoder=unit;target=jpeg/(name+'.o')
 subprocess.run(['clang','-O2','-I'+str(vendor)]+(['-DC_ARITH_CODING_SUPPORTED'] if encoder else [])+['-c',str(vendor/(name+'.c')),'-o',str(target)],check=True)
 return str(target)
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:objects=list(pool.map(compile,units))
subprocess.run(['ar','rcs',str(jpeg/'libjpeg.a')]+objects,check=True)
print('Prepared host-only LUT/codec comparisons in build/perf146')
