import ctypes as C, numpy as np, time, statistics, json
from pathlib import Path
libs=[]
for kind in ['before','after']:
 lib=C.CDLL(str(Path(f'build/perf146/lut_{kind}.dylib').resolve()))
 lib.iq4_cube_parse_133.argtypes=[C.c_char_p,C.c_size_t,C.POINTER(C.c_uint)];lib.iq4_cube_parse_133.restype=C.c_void_p
 lib.iq4_lut_install_133.argtypes=[C.c_void_p];lib.iq4_lut_install_133.restype=C.c_int
 lib.iq4_lut_capture_133.restype=C.c_uint64
 lib.iq4_lut_release_133.argtypes=[C.c_uint64]
 lib.iq4_lut_rgb_133.argtypes=[C.c_uint64,C.c_void_p,C.c_void_p,C.c_uint32,C.c_uint32,C.c_void_p]
 lib.iq4_lut_lcd_133.argtypes=[C.c_uint64,C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_int]
 libs.append(lib)
rng=np.random.default_rng(146)
# Exhaustive RGB8 cube at each supported strength for a nonlinear 33^3 table.
a=np.arange(16777216,dtype=np.uint32);source=np.empty((4096,4096,3),np.uint8)
for ch in range(3):source[:,:,ch]=((a>>(ch*8))&255).reshape(4096,4096)
outputs=[np.empty_like(source),np.empty_like(source)]
rows=rng.uniform(-.25,1.25,(33**3,3)).astype(np.float32)
text=('LUT_3D_SIZE 33\nDOMAIN_MIN -0.05 0.02 0\nDOMAIN_MAX 0.95 1.1 1\n'+'\n'.join('%.8f %.8f %.8f'%tuple(r) for r in rows)+'\n').encode()
for lib in libs:
 error=C.c_uint();m=lib.iq4_cube_parse_133(text,len(text),C.byref(error));assert m and not error.value;assert lib.iq4_lut_install_133(m)
equal=[]
for strength in [0,25,50,75,100]:
 for lib,out in zip(libs,outputs):
  assert lib.iq4_lut_set_strength_133(strength);key=lib.iq4_lut_capture_133()
  assert lib.iq4_lut_rgb_133(key,source.ctypes.data,out.ctypes.data,4096,4096,None);lib.iq4_lut_release_133(key)
 errors=np.count_nonzero(outputs[0]!=outputs[1]);equal.append(dict(strength=strength,compared_pixels=4096*4096,mismatched_bytes=int(errors)));assert errors==0
bench=[]
for w,h,fmt in [(800,480,'LCD'),(3840,2880,'RGB'),(5660,4245,'RGB')]:
 src=rng.integers(0,256,(h,w,4 if fmt=='LCD' else 3),np.uint8);out=np.empty_like(src);row={'width':w,'height':h,'format':fmt}
 for kind,lib in zip(['before','after'],libs):
  lib.iq4_lut_set_strength_133(100);key=lib.iq4_lut_capture_133();samples=[]
  for _ in range(7):
   if fmt=='LCD':out[:]=src
   start=time.perf_counter_ns()
   if fmt=='LCD':assert lib.iq4_lut_lcd_133(key,out.ctypes.data,0,0,w,h)
   else:assert lib.iq4_lut_rgb_133(key,src.ctypes.data,out.ctypes.data,w,h,None)
   samples.append((time.perf_counter_ns()-start)/1e6)
  row[kind]=dict(samples_ms=samples,median_ms=statistics.median(samples));lib.iq4_lut_release_133(key)
 bench.append(row)
result=dict(level='host only, same compiler -O2 -ffp-contract=off',camera_accessed=False,table='seed146 nonlinear33, out-of-range values and non-default DOMAIN',equivalence=equal,measurements=bench)
Path('build/perf146/LUT_COMPARE.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
