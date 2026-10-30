#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Additional independent image properties, using the same compiled core."""
import ctypes as C
import json
import numpy as np
from validate import apply, LIB, P, OUT


def scene(w,h):
    y,x=np.ogrid[:h,:w];a=np.full((h,w,3),11,np.uint8)
    a[(x-w*.5)**2+(y-h*.5)**2<(min(w,h)*.07)**2]=(255,244,228)
    a[(x-1)**2+(y-1)**2<(min(w,h)*.03)**2]=(240,255,220)
    return a


def main():
    result={}
    a=scene(1280,960)
    for mode in (1,2):
        levels=[apply(a,mode=mode,strength=s)[0] for s in range(3)]
        assert np.all(levels[1]>=levels[0]) and np.all(levels[2]>=levels[1])
        result['strength_monotone_'+str(mode)]=True
        landscape=levels[1]
        rotated=np.ascontiguousarray(np.rot90(a));portrait,_=apply(rotated,mode=mode)
        difference=np.abs(landscape.astype(int)-np.rot90(portrait,3).astype(int))
        # Integer separable-box rounding can depend on x/y pass order.
        assert difference.max()<=2
        result['rotation_'+str(mode)]={'max_code_difference':int(difference.max()),'mean_code_difference':float(difference.mean())}
    ratios=[]
    for w,h in [(640,480),(960,640),(960,540),(960,360),(566,425),(425,566)]:
        src=scene(w,h);dst,_=apply(src)
        assert dst.shape==src.shape and np.all(dst>=src)
        assert np.array_equal(dst[0,-1],src[0,-1])  # outside diffusion support
        ratios.append([w,h])
    result['aspect_sizes']=ratios
    # Nonzero ROI origin, padded parent stride and explicit byte spans.
    parent=scene(421,311);before=parent.copy();out=np.full_like(parent,0xa5)
    x0,y0,w,h=7,11,297,203;stride=parent.strides[0];offset=y0*stride+x0*3
    srcptr=C.cast(C.c_void_p(parent.ctypes.data+offset),P);dstptr=C.cast(C.c_void_p(out.ctypes.data+offset),P)
    ret=LIB.iq4_glow_rgb_142(0x55,srcptr,parent.nbytes-offset,stride,dstptr,out.nbytes-offset,stride,w,h,3,None)
    assert ret==1
    packed,_=apply(np.ascontiguousarray(parent[y0:y0+h,x0:x0+w]))
    assert np.array_equal(packed,out[y0:y0+h,x0:x0+w]) and np.array_equal(parent,before)
    mask=np.ones(parent.shape[:2],bool);mask[y0:y0+h,x0:x0+w]=False
    assert np.all(out[mask]==0xa5)
    result['ROI']={'origin':[x0,y0],'size':[w,h],'parent_stride':int(stride),'matches_packed':True,'outside_unchanged':True,'source_unchanged':True}
    result['level']='host properties, no camera access'
    (OUT/'QUALITY.json').write_text(json.dumps(result,indent=2)+'\n')
    print('PASS strength monotonicity, rotated scene, aspect sizes and nonzero padded ROI')


if __name__=='__main__':main()
