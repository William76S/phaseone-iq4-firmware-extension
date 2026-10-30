import ctypes as C,json,time
from pathlib import Path
import numpy as np
import argparse
p=argparse.ArgumentParser();p.add_argument("--libraries",type=Path,required=True);p.add_argument("--output",type=Path,required=True);args=p.parse_args()
libs={}
for name,filename in [('before','before'),('after','memo')]:
 lib=C.CDLL(str((args.libraries/f'{filename}.dylib').resolve()))
 lib.iq4_cube_parse_133.argtypes=[C.c_char_p,C.c_size_t,C.POINTER(C.c_uint)];lib.iq4_cube_parse_133.restype=C.c_void_p
 lib.iq4_lut_install_133.argtypes=[C.c_void_p];lib.iq4_lut_install_133.restype=C.c_int
 lib.iq4_lut_display_133.restype=C.c_uint64;lib.iq4_lut_capture_133.restype=C.c_uint64;lib.iq4_lut_release_133.argtypes=[C.c_uint64]
 lib.iq4_lut_lcd_133.argtypes=[C.c_uint64,C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_int]
 lib.iq4_lut_rgb_133.argtypes=[C.c_uint64,C.c_void_p,C.c_void_p,C.c_uint32,C.c_uint32,C.c_void_p]
 libs[name]=lib
rng=np.random.default_rng(149);count=1<<24;chunk=800*480
source=np.empty((480,800,4),np.uint8);outputs={k:np.empty_like(source) for k in libs};records=[]
for n in [2,33,65]:
 rows=rng.uniform(-.3,1.4,(n**3,3))
 text=(f'LUT_3D_SIZE {n}\nDOMAIN_MIN -0.02 0.01 0\nDOMAIN_MAX 0.98 1.03 1\n'+'\n'.join('%.9g %.9g %.9g'%tuple(x) for x in rows)+'\n').encode()
 for lib in libs.values():
  error=C.c_uint();m=lib.iq4_cube_parse_133(text,len(text),C.byref(error));assert m and not error.value and lib.iq4_lut_install_133(m)
 for strength in [1,25,50,75,99,100]:
  keys={};start=time.monotonic()
  for name,lib in libs.items():assert lib.iq4_lut_set_strength_133(strength);keys[name]=lib.iq4_lut_display_133()
  for offset in range(0,count,chunk):
   ids=np.arange(offset,offset+chunk,dtype=np.uint32).reshape(480,800);source[:,:,0]=(ids*17+23)&255
   for c in range(3):source[:,:,c+1]=(ids>>(8*c))&255
   for name,lib in libs.items():
    outputs[name][:]=source;assert lib.iq4_lut_lcd_133(keys[name],outputs[name].ctypes.data,0,0,800,480)
   assert np.array_equal(outputs['before'],outputs['after']),(n,strength,offset)
  # Independent JPEG entry continues to match the previous production model.
  src=np.ascontiguousarray(source[:,:,1:]);a=np.empty_like(src);b=np.empty_like(src)
  assert libs['before'].iq4_lut_rgb_133(keys['before'],src.ctypes.data,a.ctypes.data,800,480,None)
  assert libs['after'].iq4_lut_rgb_133(keys['after'],src.ctypes.data,b.ctypes.data,800,480,None)
  assert np.array_equal(a,b)
  for name,lib in libs.items():lib.iq4_lut_release_133(keys[name])
  records.append(dict(grid=n,strength=strength,rgb8_values=count,lcd_mismatched_bytes=0,jpeg_mismatched_bytes=0));print(records[-1],flush=True)
args.output.write_text(json.dumps(dict(level='host full RGB8 domain against previous production library',camera_accessed=False,cases=records),indent=2)+'\n')
