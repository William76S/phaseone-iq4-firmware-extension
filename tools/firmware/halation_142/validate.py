#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Compare original GR C/TS, IQ4 RGB variants, images and HOST-only cost.

Requires libglow.dylib (core.cpp + reference_host.c), Node25, numpy/Pillow.
No target camera access. Downloaded originals remain in ignored build files.
"""
import ctypes as C
import hashlib
import html
import io
import json
import os
import platform
from pathlib import Path
import re
import subprocess
import time
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageCms

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / 'build/halation142'
LIB = C.CDLL(str(OUT / 'libglow.dylib'))
P = C.POINTER(C.c_uint8)
U16 = C.POINTER(C.c_uint16)
LIB.iq4_glow_rgb_142.argtypes = [C.c_uint32,P,C.c_size_t,C.c_size_t,P,C.c_size_t,C.c_size_t,C.c_uint32,C.c_uint32,C.c_uint32,C.c_void_p]
LIB.iq4_glow_rgb_142.restype = C.c_int
LIB.iq4_glow_workspace_142.argtypes = [C.c_uint32]*3
LIB.iq4_glow_workspace_142.restype = C.c_size_t
LIB.iq4_ricoh_reference142.argtypes = [P,P,C.c_uint32,C.c_uint32,C.c_uint32,C.c_uint32,C.c_uint32,U16,P]
LIGHT = np.fromfile(OUT/'light.bin',dtype='<u2').copy()
LIFT = np.fromfile(OUT/'lift.bin',dtype=np.uint8)


def ptr(a):
    assert a.flags.c_contiguous
    return a.ctypes.data_as(P)


def apply(a, mode=1, variant=3, strength=1):
    b=a.copy();h,w=a.shape[:2];cfg=mode|(strength<<2)|(1<<4)|(1<<6)
    start=time.perf_counter_ns()
    result=LIB.iq4_glow_rgb_142(cfg,ptr(b),b.nbytes,w*3,ptr(b),b.nbytes,w*3,w,h,variant,None)
    elapsed=(time.perf_counter_ns()-start)/1e6
    assert result in (1,2),(result,w,h)
    return b,elapsed


def ycc(a):
    r,g,b=[a[:,:,i].astype(np.float64) for i in range(3)]
    y=np.clip(np.floor(.299*r+.587*g+.114*b+.5),0,255).astype(np.uint8)
    cb=128-.168736*r-.331264*g+.5*b;cr=128+.5*r-.418688*g-.081312*b
    c=np.zeros_like(y);c[:,::2]=np.clip(np.floor((cb[:,::2]+cb[:,1::2])/2+.5),0,255)
    c[:,1::2]=np.clip(np.floor((cr[:,::2]+cr[:,1::2])/2+.5),0,255)
    return y,c


def reference(a,mode=1,strength=1):
    h,w=a.shape[:2];assert not w%2
    y,c=ycc(a);yy=y.copy();cc=c.copy()
    start=time.perf_counter_ns()
    assert LIB.iq4_ricoh_reference142(ptr(y),ptr(c),w,h,w,strength+1,int(mode==2),LIGHT.ctypes.data_as(U16),ptr(LIFT))==1
    ms=(time.perf_counter_ns()-start)/1e6
    # Upstream TS RGBA preview restores the YCC delta, not a full roundtrip.
    dy=y.astype(float)-yy;dc=c.astype(float)-cc
    cb=np.repeat(dc[:,::2],2,axis=1);cr=np.repeat(dc[:,1::2],2,axis=1)
    delta=np.stack([dy+1.402*cr,dy-.344136*cb-.714136*cr,dy+1.772*cb],axis=-1)
    return np.clip(np.rint(a.astype(float)+delta),0,255).astype(np.uint8),ms


def baseline_equivalence():
    results=[];rng=np.random.default_rng(142)
    for w,h in [(256,192),(1026,50),(2050,128)]:
        # Same exact plane bytes into both original implementations.
        y=rng.integers(0,256,(h,w),dtype=np.uint8);c=rng.integers(0,256,(h,w),dtype=np.uint8)
        for mode in (1,2):
            for level in (1,2,3):
                yy=y.copy();cc=c.copy();inputfile=OUT/'reference-input.bin';output=OUT/'reference-output.bin'
                inputfile.write_bytes(y.tobytes()+c.tobytes())
                subprocess.run(['node',str(OUT/'reference.ts'),str(inputfile),str(output),str(w),str(h),str(level),'red' if mode==1 else 'bloom'],check=True,capture_output=True)
                assert LIB.iq4_ricoh_reference142(ptr(yy),ptr(cc),w,h,w,level,int(mode==2),LIGHT.ctypes.data_as(U16),ptr(LIFT))==1
                expected=output.read_bytes();actual=yy.tobytes()+cc.tobytes()
                assert expected==actual,(w,h,mode,level)
                results.append(dict(width=w,height=h,mode=mode,level=level,bytes=len(actual),sha256=hashlib.sha256(actual).hexdigest(),bit_exact=True))
    return results


def synthetics():
    h,w=768,3072;y,x=np.ogrid[:h,:w]
    dark=np.zeros((h,w,3),np.uint8)
    yield 'dark',dark
    a=dark.copy();a[h//2,w//2]=255;yield 'white-point',a
    a=dark.copy()
    for cx,cy,r in [(0,0,40),(400,350,2),(800,350,8),(1200,350,25),(1700,350,75),(2400,350,180),(3071,767,60)]:
        a[(x-cx)**2+(y-cy)**2<=r*r]=255
    yield 'white-disks-and-edges',a
    a=dark.copy()
    for channel in range(3):a[:,:,channel][(x-(600+channel*850))**2+(y-350)**2<90**2]=255
    yield 'RGB-lights',a
    a=dark.copy();a[101:667:2,999,:]=255;a[333,1601:2701:2,:]=255;yield 'thin-filaments',a
    a=np.full_like(dark,35);a[:,:w//2]=245;yield 'bright-background',a
    a=np.broadcast_to(np.linspace(0,255,w).astype(np.uint8)[None,:,None],(h,w,3)).copy();yield 'steps',a
    a=np.broadcast_to(np.linspace(80,150,w).astype(np.uint8)[None,:,None],(h,w,3)).copy();yield 'low-contrast',a


def metrics(a,b):
    d=b.astype(np.int16)-a.astype(np.int16)
    return dict(changed_pixels=int(np.any(d,axis=2).sum()),mean_delta_rgb=d.mean(axis=(0,1)).tolist(),min_delta=int(d.min()),max_delta=int(d.max()))


def font(size):
    try:return ImageFont.truetype('/System/Library/Fonts/Supplemental/Arial.ttf',size)
    except OSError:return ImageFont.load_default(size=size)


def cpu_name():
    try:return subprocess.check_output(['sysctl','-n','machdep.cpu.brand_string'],text=True,stderr=subprocess.DEVNULL).strip()
    except (OSError,subprocess.CalledProcessError):return os.environ.get('IQ4_BENCHMARK_CPU',platform.machine()+'; CPU model unavailable')


def panel(items,path,box=None):
    tiles=[]
    for name,a in items:
        im=Image.fromarray(a)
        if box:im=im.crop(box)
        im.thumbnail((560,420),Image.Resampling.LANCZOS)
        tile=Image.new('RGB',(580,470),(20,20,24));tile.paste(im,((580-im.width)//2,40+(420-im.height)//2))
        ImageDraw.Draw(tile).text((12,9),name,fill='white',font=font(19));tiles.append(tile)
    output=Image.new('RGB',(580*len(tiles),470),(20,20,24))
    for i,t in enumerate(tiles):output.paste(t,(580*i,0))
    output.save(path)


SOURCES={
 'neon':('neon.jpg','JINDONG H','CC0-1.0','https://commons.wikimedia.org/wiki/File:Neon_streets_(Unsplash).jpg'),
 'street-lamp':('street-lamp.jpg','Kanimozhi Vennila','CC0-1.0','https://commons.wikimedia.org/wiki/File:Street_Light_at_Night.jpg'),
 'daylight-metal':('daylight-metal.jpg','Nenad Stojković / Shixart1985','CC-BY-2.0','https://commons.wikimedia.org/wiki/File:Metal_frames_are_stacked_at_a_construction_site_during_the_day_under_clear_skies_with_visible_sunlight_shining_down.jpg'),
 'reference-chart':('ricoh-preview.jpg','Ricoh-GRMod sample; visible DPReview test chart','individual image license not established; local analysis only','https://github.com/Maxwooow/Ricoh-GRMod/blob/12c58a5d26f4fe045ada8bc926726c2c83012b4e/ui/src/assets/preview.jpg'),
}


def photos():
    for name,(filename,author,license,url) in SOURCES.items():
        path=OUT/'fixtures'/filename;im=Image.open(path).convert('RGB');icc=Image.open(path).info.get('icc_profile')
        color='sRGB display-code assumption; no profile supplied'
        if icc:
            im=ImageCms.profileToProfile(im,ImageCms.ImageCmsProfile(io.BytesIO(icc)),ImageCms.createProfile('sRGB'),outputMode='RGB');color='embedded ICC converted to sRGB with Pillow/LittleCMS'
        im.thumbnail((3072,2304),Image.Resampling.LANCZOS)
        # The original YCC422 reference requires even width.
        if im.width%2:im=im.crop((0,0,im.width-1,im.height))
        yield name,np.asarray(im).copy(),dict(author=author,license=license,url=url,sha256=hashlib.sha256(path.read_bytes()).hexdigest(),color=color,comparison_size=im.size)


def main():
    dest=OUT/'comparisons';dest.mkdir(exist_ok=True)
    equivalence=baseline_equivalence();print('Original C/TS bit-exact cases:',len(equivalence),flush=True)
    # Independently check generated Standard E14 table against original TS.
    source=(ROOT/'tools/firmware/halation_142/tables.inc').read_text()
    rows=re.findall(r'\{([0-9,]+)\}',source)
    assert np.array_equal(LIGHT,np.array(list(map(int,rows[1].split(','))),np.uint16))
    results=[];credits={};sections=[]
    inputs=[(name,a,None) for name,a in synthetics()]+list(photos())
    for name,a,credit in inputs:
        if credit:credits[name]=credit
        ref,rms=reference(a);rgb0,t0=apply(a,variant=0);rgb1,t1=apply(a,variant=1);q16,tq=apply(a,variant=2);improved,t2=apply(a);bloom,tb=apply(a,2)
        items=[('Original',a),('GR reference: red',ref),('IQ4: red',improved),('IQ4: color bloom',bloom)]
        for label,b in [('original',a),('reference',ref),('rgb-baseline',rgb0),('full-area',rgb1),('q16-floor',q16),('improved',improved),('bloom',bloom)]:Image.fromarray(b).save(dest/f'{name}-{label}.png')
        panel(items,dest/f'{name}-panel.jpg')
        l=a.max(axis=2);yy,xx=np.unravel_index(np.argmax(l),l.shape)
        x0=max(0,min(a.shape[1]-320,int(xx)-160));y0=max(0,min(a.shape[0]-240,int(yy)-120));box=(x0,y0,min(a.shape[1],x0+320),min(a.shape[0],y0+240))
        panel(items,dest/f'{name}-detail.png',box)
        if name=='white-point':assert np.any(improved!=a)
        if name in ('dark','low-contrast'):assert np.array_equal(a,improved) and np.array_equal(a,bloom)
        assert np.all(improved[a.min(axis=2)==255]==255)
        row=dict(name=name,width=a.shape[1],height=a.shape[0],detail_box=box,
          host_ms=dict(original_C_ycc_only=rms,rgb_baseline=t0,full_area=t1,full_Q16_floor=tq,full_Q16_interpolated=t2,color_bloom=tb),
          differences={k:metrics(a,b) for k,b in [('original_C',ref),('rgb_baseline',rgb0),('full_area',rgb1),('full_Q16_floor',q16),('full_Q16_interpolated',improved),('bloom',bloom)]})
        results.append(row)
        sections.append(f'<section><h2>{html.escape(name)}</h2><img src="comparisons/{name}-panel.jpg"><details><summary>Same-area detail {box}</summary><img src="comparisons/{name}-detail.png"></details></section>')
        print(name,round(t2,1),'ms',flush=True)
    alias=[]
    for phase in range(4):
        a=np.zeros((192,3072,3),np.uint8);a[1:191:2,1000+phase]=255
        old,_=apply(a,variant=0);new,_=apply(a)
        alias.append(dict(phase=phase,baseline_added_energy=int((old.astype(int)-a).sum()),improved_added_energy=int((new.astype(int)-a).sum())))
    assert all(x['baseline_added_energy']==0 for x in alias)  # all rows were skipped
    assert all(x['improved_added_energy']>0 for x in alias)
    # Same continuous scene at each performance size; these are resampled test
    # inputs, NOT evidence of camera resolution or target throughput.
    base=Image.open(OUT/'fixtures/neon.jpg').convert('RGB');bench=[]
    for w,h in [(3840,2880),(5660,4245)]:
        a=np.asarray(base.resize((w,h),Image.Resampling.LANCZOS)).copy()
        for mode in (1,2):
            apply(a,mode)  # warmup not included
            for variant in (0,1,2,3):
                values=[apply(a,mode,variant)[1] for _ in range(3)]
                scratch=LIB.iq4_glow_workspace_142(w,h,0x54|mode)
                if variant<3:scratch-=(3 if mode==1 else 1)*65536
                bench.append(dict(width=w,height=h,mode=mode,variant=variant,ms=values,median_ms=float(np.median(values)),scratch_bytes=scratch,
                    max_extra_bytes_without_private_input=scratch+w*h*3,max_extra_bytes_with_private_input=scratch))
                print('bench',w,h,mode,variant,round(float(np.median(values)),1),flush=True)
    report=dict(schema='iq4_halation_validation142',level='host_only',camera_accessed=False,target_hardware_timing=False,
        host=dict(platform=platform.platform(),cpu=cpu_name()),
        numerical_calibration='sRGB neutral-axis assumption on already rendered RGB8; unknown IQ4 style inversion not fabricated',
        original_C_TS_equivalence=equivalence,synthetic_and_photo_results=results,alias_phase_test=alias,benchmark=bench,photo_sources=credits)
    (OUT/'RESULTS.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
    table='<table><tr><th>Size</th><th>Mode</th><th>Variant</th><th>Median ms (Mac only)</th><th>Scratch MiB</th></tr>'+''.join(f'<tr><td>{r["width"]}×{r["height"]}</td><td>{"red" if r["mode"]==1 else "color bloom"}</td><td>{r["variant"]}</td><td>{r["median_ms"]:.1f}</td><td>{r["scratch_bytes"]/1048576:.2f}</td></tr>' for r in bench)+'</table>'
    credits_html='<ul>'+''.join(f'<li><a href="{html.escape(v["url"])}">{k}</a> — {html.escape(v["author"])}; {html.escape(v["license"])}. Resized/cropped and glow applied for comparison.</li>' for k,v in credits.items())+'</ul>'
    page='<!doctype html><meta charset="utf-8"><title>IQ4 Halation — offline comparison</title><style>body{background:#15161a;color:#eee;font:16px system-ui;margin:32px auto;max-width:1600px;padding:0 20px}img{width:100%;height:auto}section{margin:48px 0}a{color:#88bfff}td,th{padding:10px;border-bottom:1px solid #444}p{line-height:1.65}</style><h1>IQ4 胶片红晕与彩色柔光</h1><p>离线图像比较。原厂 GR C 与 TS 的18组输入逐字节相同；IQ4 候选使用 JPEG 前 RGB8。主机耗时不能当作 IQ4 耗时。对比强度18、起点220（机内启用默认弱档12）、两尺度0.0035/0.012，sRGB灰阶假定。</p><p>GR参考列采用原始YCC422算法，并按其TS预览方式将变化量加回RGB。IQ4列直接处理RGB，改为完整能量采样、Q16扩散与插值查表；两者不是声称同一传感器或同一实际色彩管线。</p>'+table+''.join(sections)+'<h2>Photograph credits</h2>'+credits_html
    (OUT/'comparison.html').write_text(page)
    print('Saved RESULTS.json and comparison.html',flush=True)


if __name__=='__main__':
    main()
