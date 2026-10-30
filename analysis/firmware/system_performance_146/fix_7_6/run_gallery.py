from pathlib import Path
import subprocess,json,hashlib
root=Path.cwd();out=root/'build/perf146';v=root/'build/repro7.6.0/jpegvendor';sdk=subprocess.check_output(['xcrun','--show-sdk-path'],text=True).strip()
lock={m['path']:m['sha256'] for m in json.load(open('docs/verification_7.5.20/SOURCE_LOCK.json'))['members']}
paths=['tools/firmware/double_exposure_gallery_78/gallery.cpp','tools/firmware/stock_jpeg_decode_55_memory/file.c','tools/firmware/stock_jpeg_decode_55_memory/decode.c']
oldfiles={}
for path in paths:
 data=subprocess.check_output(['git','show','1062313207994e69294e3a41b8401c08c8101143:'+path]);assert hashlib.sha256(data).hexdigest()==lock[path]
 target=out/('baseline_'+Path(path).name);target.write_bytes(data);oldfiles[path]=target
results=[]
for kind in ['before','after']:
 objs=[]
 for i,path in enumerate(['tools/firmware/stock_jpeg_decode_55_memory/file.c','tools/firmware/stock_jpeg_decode_55_memory/decode.c','tools/firmware/stock_jpeg_gallery_55/exif.c','tools/firmware/stock_jpeg_gallery_55/geometry.c']):
  src=str(oldfiles[path]) if kind=='before' and path in oldfiles else path
  obj=out/f'gallery_{kind}_{i}.o'
  subprocess.run(['clang','-O2','-std=c11','-DIQ4_DECODER_HOST_TEST55','-I'+str(v),'-Itools/firmware/stock_jpeg_decode_55_memory','-c',src,'-o',str(obj)],check=True);objs.append(str(obj))
 test=Path('tools/firmware/double_exposure_gallery_78/test_gallery.cpp').read_text()
 gallery=oldfiles[paths[0]] if kind=='before' else root/paths[0]
 test=test.replace('#include "gallery.cpp"','#include "'+str(gallery)+'"')
 test=test.replace('done:\n','done:\n { uint64_t h=146;for(unsigned k=0;k<2;++k){ Image55 im=get<Image55>((k?preview[1]:thumb[1])+0x20);const uint8_t*p=(const uint8_t*)im.pixels;for(unsigned y=0;y<im.height;++y)for(unsigned x=0;x<im.width*3;++x)h=(h^p[y*im.stride+x])*UINT64_C(1099511628211); }printf("pixel_hash=%llx\\n",(unsigned long long)h);}\n')
 src=out/f'gallery_{kind}_test.cpp';src.write_text(test);target=out/f'gallery_{kind}'
 args=['clang++','-isysroot',sdk,'-isystem',sdk+'/usr/include/c++/v1','-O2','-std=c++17','-DIQ4_REAL_JPEG_REPLAY77','-Itools/firmware/double_exposure_gallery_78',str(src)]+objs+[str(out/'jpeg/libjpeg.a'),'-o',str(target)]
 subprocess.run(args,check=True)
 for case in ['metadata','thumb_then_fit','zoom']:
  r=subprocess.run([str(target),case,str(out/'real4000.jpg')],capture_output=True,text=True,check=True)
  results.append(dict(kind=kind,case=case,output=r.stdout));print(kind,case,r.stdout)
for case in ['metadata','thumb_then_fit','zoom']:
 a=next(x['output'].splitlines()[0] for x in results if x['kind']=='before' and x['case']==case)
 b=next(x['output'].splitlines()[0] for x in results if x['kind']=='after' and x['case']==case);assert a==b
(out/'GALLERY_COMPARE.json').write_text(json.dumps(dict(camera_accessed=False,level='host real file/entropy + synthetic native pools',fixture='generated 4000x3000 noise, EXIF6',results=results),indent=2)+'\n')
