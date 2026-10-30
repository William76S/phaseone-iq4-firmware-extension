import ctypes as C,json,time,statistics
from pathlib import Path
import numpy as np
import argparse
p=argparse.ArgumentParser();p.add_argument("--libraries",type=Path,required=True);p.add_argument("--output",type=Path,required=True);args=p.parse_args()
libs={}
for name in ['before','memo']:
 lib=C.CDLL(str((args.libraries/f'{name}.dylib').resolve()))
 lib.iq4_cube_parse_133.argtypes=[C.c_char_p,C.c_size_t,C.POINTER(C.c_uint)];lib.iq4_cube_parse_133.restype=C.c_void_p
 lib.iq4_lut_install_133.argtypes=[C.c_void_p];lib.iq4_lut_install_133.restype=C.c_int
 lib.iq4_lut_display_133.restype=C.c_uint64;lib.iq4_lut_release_133.argtypes=[C.c_uint64]
 lib.iq4_lut_lcd_133.argtypes=[C.c_uint64,C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_int]
 libs[name]=lib
rng=np.random.default_rng(149);scenes={}
noise=rng.integers(0,256,(480,800,4),dtype=np.uint8);scenes['random']=noise
x=np.arange(800)[None,:];y=np.arange(480)[:,None];gradient=np.zeros_like(noise);gradient[:,:,0]=127;gradient[:,:,1]=(x*255//799);gradient[:,:,2]=(y*255//479);gradient[:,:,3]=((x+y)*255//1278);scenes['gradient']=gradient
neutral=gradient.copy();neutral[:,:,2]=neutral[:,:,3]=neutral[:,:,1];scenes['neutral']=neutral
colored=np.clip(gradient.astype(np.int16)+rng.integers(-4,5,gradient.shape),0,255).astype(np.uint8);scenes['gradient_noise']=colored
results=[]
for n in [17,33,65]:
 # Smooth nonlinear table; arbitrary values/domain are covered separately.
 rows=[]
 for b in range(n):
  for g in range(n):
   for r in range(n):rows.append(f'{(r/(n-1))**.8:.9f} {(g/(n-1))**1.15:.9f} {(b/(n-1))**.9:.9f}')
 text=(f'LUT_3D_SIZE {n}\n'+'\n'.join(rows)+'\n').encode();keys={};load=[]
 for name,lib in libs.items():
  err=C.c_uint();start=time.perf_counter_ns();m=lib.iq4_cube_parse_133(text,len(text),C.byref(err));assert m and not err.value;assert lib.iq4_lut_install_133(m);load.append([name,(time.perf_counter_ns()-start)/1e6]);keys[name]=lib.iq4_lut_display_133()
 for scene,src in scenes.items():
  outputs={};times={}
  for name,lib in libs.items():
   dst=np.empty_like(src);runs=[]
   for _ in range(13):
    dst[:]=src;start=time.perf_counter_ns();assert lib.iq4_lut_lcd_133(keys[name],dst.ctypes.data,0,0,800,480);runs.append((time.perf_counter_ns()-start)/1e6)
   outputs[name]=dst.copy();times[name]=statistics.median(runs)
  equal=all(np.array_equal(outputs['before'],v) for v in outputs.values());assert equal
  results.append(dict(size=n,scene=scene,exact=equal,median_ms=times,r_axis_cache_bytes=n*n*256*12,memo_bytes=4096*8,total_extra_bytes=n*n*256*12+4096*8,load_ms=load));print(results[-1],flush=True)
 for name,lib in libs.items():lib.iq4_lut_release_133(keys[name])
args.output.write_text(json.dumps(results,indent=2)+'\n')
