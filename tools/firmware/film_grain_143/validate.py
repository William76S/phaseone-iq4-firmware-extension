#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Reproducible JPEG-grain comparisons and host-only performance measurements."""
import ctypes as C
import hashlib
import json
from pathlib import Path
import platform
import statistics
import subprocess
import time
import numpy as np
from PIL import Image

ROOT=Path(__file__).resolve().parents[3]
HERE=Path(__file__).resolve().parent
OUT=ROOT/'build/grain143'


def run(*args):subprocess.run(list(map(str,args)),cwd=ROOT,check=True)


def main():
    OUT.mkdir(parents=True,exist_ok=True)
    run('clang','-O2','-fPIC','-c',HERE/'test_store_stub.c','-o',OUT/'store_stub.o')
    run('clang++','-std=c++17','-O2','-shared','-fPIC',HERE/'core.cpp',OUT/'store_stub.o','-o',OUT/'libgrain.dylib')
    lib=C.CDLL(str(OUT/'libgrain.dylib'));fn=lib.iq4_grain_rgb_143
    fn.argtypes=[C.c_uint64,C.c_void_p,C.c_size_t,C.c_size_t,C.c_void_p,C.c_size_t,C.c_size_t,C.c_uint32,C.c_uint32,C.c_void_p];fn.restype=C.c_int
    lib.iq4_grain_workspace_143.argtypes=[C.c_uint32,C.c_uint32,C.c_uint64];lib.iq4_grain_workspace_143.restype=C.c_size_t
    def process(a,level,size=0,seed=143):
        b=a.copy();h,w,_=a.shape;cfg=(seed<<32)|level|(size<<2)
        start=time.perf_counter_ns();result=fn(cfg,a.ctypes.data,a.nbytes,w*3,b.ctypes.data,b.nbytes,w*3,w,h,None);elapsed=(time.perf_counter_ns()-start)/1e6
        assert result==(1 if level else 2)
        return b,elapsed
    images={}
    yy,xx=np.mgrid[:768,:1536]
    gray=np.clip(xx//6,0,255).astype(np.uint8);images['gray-step-ramp']=np.repeat(gray[...,None],3,axis=2)
    chart=np.zeros((768,1536,3),np.uint8)
    colors=[(0,0,0),(255,255,255),(128,128,128),(32,32,32),(224,224,224),(160,80,40),(50,170,80),(80,100,210)]
    for i,color in enumerate(colors):chart[(i//4)*384:(i//4+1)*384,(i%4)*384:(i%4+1)*384]=color
    images['tone-and-color']=chart
    sources=[]
    meta=json.loads((ROOT/'analysis/firmware/halation_142/PHOTO_SOURCES.json').read_text())
    for name in ('neon.jpg','street-lamp.jpg','daylight-metal.jpg'):
        row=next(r for r in meta if r['file']==name);path=ROOT/'build/halation142/fixtures'/name
        assert hashlib.sha256(path.read_bytes()).hexdigest()==row['sha256']
        img=Image.open(path).convert('RGB');img.thumbnail((3840,2880));images[path.stem]=np.array(img);sources.append(row)
    output=OUT/'comparisons';output.mkdir(exist_ok=True);figures=[];results=[]
    for name,a in images.items():
        h,w,_=a.shape;variants=[a]+[process(a,l,s)[0] for l,s in ((1,0),(2,0),(3,0),(2,1))]
        labels=['Original','Fine weak','Fine medium','Fine strong','Coarse medium'];thumbs=[];crops=[]
        cx,cy=w//2,h//2;box=(max(0,cx-192),max(0,cy-160),min(w,cx+192),min(h,cy+160))
        for i,b in enumerate(variants):
            Image.fromarray(b).save(output/f'{name}-{i}.png')
            Image.fromarray(b).save(output/f'{name}-{i}.jpg',quality=100,subsampling=0)
            # Crop first, then nearest-neighbour enlarge: exact same coordinates.
            crop=Image.fromarray(b).crop(box);crop.resize((crop.width*2,crop.height*2),Image.Resampling.NEAREST).save(output/f'{name}-{i}-crop.png')
            thumbs.append(f'<figure><figcaption>{labels[i]}</figcaption><a href="comparisons/{name}-{i}.png"><img src="comparisons/{name}-{i}.png"></a></figure>')
            crops.append(f'<figure><figcaption>{labels[i]} · 200%</figcaption><img src="comparisons/{name}-{i}-crop.png"></figure>')
        figures.append(f'<h2>{name} · {w} × {h}</h2><div class="row">'+''.join(thumbs)+'</div><div class="row">'+''.join(crops)+'</div>')
        delta=variants[2].astype(np.int16)-a.astype(np.int16)
        assert np.array_equal(delta[:,:,0],delta[:,:,1]) and np.array_equal(delta[:,:,1],delta[:,:,2])
        results.append(dict(name=name,width=w,height=h,jpeg_bytes=[(output/f'{name}-{i}.jpg').stat().st_size for i in range(5)],mean_change=float(delta.mean()),rms_change=float(np.sqrt(np.mean(delta.astype(np.float64)**2))),channel_differences_preserved=True))
    measurements=[]
    for w,h in ((3840,2880),(5660,4245)):
        a=np.full((h,w,3),128,np.uint8)
        for size in (0,1):
            samples=[process(a,2,size)[1] for _ in range(3)]
            measurements.append(dict(width=w,height=h,size='coarse' if size else 'fine',median_ms=statistics.median(samples),samples_ms=samples,scratch_bytes=lib.iq4_grain_workspace_143(w,h,(143<<32)|2|(size<<2)),conditional_rgb_copy_bytes=a.nbytes))
    # Stationarity: no strong 2-pixel contrast grid from bilinear interpolation.
    a=np.full((1024,1536,3),128,np.uint8);b,_=process(a,3,1)
    d=b[:,:,0].astype(np.int16)-128
    phases=[float(d[y::2,x::2].std()) for y in range(2) for x in range(2)]
    assert max(phases)/min(phases)<1.1
    try:processor=subprocess.check_output(['sysctl','-n','machdep.cpu.brand_string'],text=True,stderr=subprocess.DEVNULL).strip() if platform.system()=='Darwin' else platform.processor()
    except subprocess.CalledProcessError:processor='unavailable in sandbox'
    report=dict(level='host_algorithm',machine=platform.machine(),processor=processor,camera_measured=False,comparisons=results,performance=measurements,coarse_phase_stddev=phases,source_photos=sources,
      limitations=['Host RGB algorithm timing only; not IQ4 timing, render, JPEG encode or card I/O.','Already encoded display RGB; no claim of physical film emulsion simulation.','Fine grain can be reduced by JPEG compression; compressed sizes measured separately.'])
    evidence=ROOT/'analysis/firmware/film_grain_143';evidence.mkdir(parents=True,exist_ok=True);(evidence/'RESULTS.json').write_text(json.dumps(report,indent=2)+'\n')
    credits=''.join('<li>'+str(r)+'</li>' for r in sources)
    (OUT/'comparison.html').write_text('<!doctype html><meta charset="utf-8"><title>IQ4 JPEG film grain</title><style>body{font:16px system-ui;background:#161616;color:#eee;margin:24px}.row{display:flex;gap:8px;overflow:auto}figure{margin:0;min-width:280px;flex:1}img{width:100%}h2{margin-top:40px}a{color:#8cd}</style><h1>IQ4 JPEG 胶片颗粒</h1><p>原图 / 细弱 / 细中 / 细强 / 粗中。下排同一区域200%放大；点击上排查看全图。PNG用于隔离算法结果，不代表相机JPEG已验收。</p>'+''.join(figures)+'<h2>Source photographs</h2><ul>'+credits+'</ul>')
    print(json.dumps(measurements,indent=2));print(OUT/'comparison.html')


if __name__=='__main__':main()
