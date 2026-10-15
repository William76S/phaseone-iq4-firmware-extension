#!/usr/bin/env python3
"""Host-only cropped JPEG cold catalog + real entropy decoder check.
Reuses the current production cold-gallery fixtures and pinned vendor codec.
Does not modify production files, access any camera, or reuse target objects.
"""
from pathlib import Path
import concurrent.futures, hashlib, json, subprocess
ROOT=Path(__file__).resolve().parents[3]
OUT=Path(__file__).resolve().parent/'replay_host'
OUT.mkdir(exist_ok=True)
old=json.loads((ROOT/'analysis/firmware/jpeg_7680_80/ui_host/REPLAY_DECODE_HOST.json').read_text())
vendor='build/repro7.1.18/jpegvendor'
if not (ROOT/vendor/'jpeglib.h').is_file():
 vendor='build/repro7.1.17/jpegvendor'
s=(ROOT/'tools/firmware/stock_jpeg_gallery_55/test_cold_scan.cpp').read_text()
s=s.replace('#include "../double_exposure_gallery_78/gallery.cpp"', '#include "tools/firmware/double_exposure_gallery_78/gallery.cpp"\n#include "tools/firmware/jpeg_crop_112/crop.h"\n#include <stdarg.h>\n#include <fcntl.h>\n#include <sys/syscall.h>\n#include <stdio.h>\n#include <jpeglib.h>')
s=s.replace('extern "C" int iq4_stock_jpeg_decoder_bound_55(){return 1;}','')
a=s.index('extern "C" int iq4_stock_jpeg_probe_file_55(')
b=s.index('/* Real, private temporary directories',a)
s=s[:a]+'''extern "C" int iq4_real_probe_file_112(const char*,int(*)(void*),void*,Iq4JpegDecodeResult55*);
extern "C" int iq4_stock_jpeg_probe_file_55(const char*path,int(*guard)(void*),void*ctx,Iq4JpegDecodeResult55*out){
 assert(!locks55&&lease55&&!search55&&!native_file55);++probes55;probed_paths55.emplace_back(path);
 return iq4_real_probe_file_112(path,guard,ctx,out);
}
''' + s[b:]
s=s.replace('int main(){unsigned cases=0;','int original_fixture_scenarios(){unsigned cases=0;')
# Old main had implicit main-only return; now make the unused function well-formed.
s=s.rstrip();assert s.endswith('}');s=s[:-1]+' return 0;\n}\n'
r=(ROOT/'tools/firmware/jpeg_8k_80/test_replay_decode.c').read_text()
a=r.index('static char fixture_path');b=r.index('int main(void)',a)
r=r[a:b]
r=r.replace('long iq4_gallery_syscall_55(long op,...)','extern "C" long iq4_gallery_syscall_55(long op,...)')
r=r.replace('assert(!strcmp(path,"/run/media/xqdcard/DCIM/100PHASE/CF123456.JPG")||\n               !strcmp(path,"/run/media/sdcard/DCIM/100PHASE/CF123456.JPG"));','assert(strstr(path,"/DCIM/100PHASE/")&&strstr(path,".JPG"));')
r=r.replace('unsigned char *row=malloc(', 'unsigned char *row=(unsigned char*)malloc(')
s+='\n'+r+'''
int main(){
 strcpy(fixture_path,"/tmp/iq4-jpeg-crop112-XXXXXX");int f=mkstemp(fixture_path);assert(f>=0&&!close(f));
 const char*path="/run/media/xqdcard/DCIM/100PHASE/IMG0002.JPG";
 unsigned total=0;
 for(unsigned size=0;size<2;++size)for(unsigned mode=0;mode<=8;++mode)for(bool portrait:{false,true}){
  const uint32_t sw=size?5660u:3840u,sh=size?4245u:2880u;
  Iq4JpegCrop112 crop{};assert(iq4_jpeg_crop_plan_112(portrait?sh:sw,portrait?sw:sh,mode,&crop));
  unsigned long bytes=0;unsigned char*encoded=jpeg(crop.width,crop.height,1,&bytes);assert(encoded&&bytes>64);
  write_fixture(encoded,bytes);free(encoded);
  reset55("cropped_actual_probe");
  files55[1]={{"IMG0001.JPG"},{"IMG0002.JPG"}};
  unsigned char raw_before[80];memcpy(raw_before,(void*)testrecords55,sizeof raw_before);
  assert(iq4_stock_jpeg_gallery_bind_55(testcat55)==1);drain55();
  assert(native_count55==3&&probes55==2);own55("IMG0002.JPG",11);
  const Entry55*entry=entry_named55("IMG0002.JPG");
  assert(entry&&entry->width==crop.width&&entry->height==crop.height&&entry->orientation==1);
  unchanged_raw55(raw_before);assert(!entry_named55("IMG0001.JPG"));
  assert(value55<uint8_t>(record_named55("IMG0001.IIQ")+0xe)==18);
  unsigned thumbw=0,thumbh=0,lcdw=0,lcdh=0;
  for(unsigned bound:{180u,800u}){
   const uint32_t maxh=bound==180?180:480,stride=bound*3+16;const size_t capacity=(size_t)stride*maxh;
   uint8_t*rgb=(uint8_t*)malloc(capacity);assert(rgb);memset(rgb,0x55,capacity);
   Iq4JpegDecodeResult55 decoded{};
   assert(iq4_stock_jpeg_decode_file_55(path,rgb,capacity,stride,bound,maxh,guard,(void*)0x1234,&decoded)==1);
   assert(decoded.source_width==crop.width&&decoded.source_height==crop.height&&decoded.source_orientation==1);
   assert(decoded.width&&decoded.width<=bound&&decoded.height&&decoded.height<=maxh&&decoded.rows==decoded.height);
   for(uint32_t y=0;y<decoded.height;++y){
    assert(rgb[y*stride+6]>rgb[y*stride+8]+150);
    assert(rgb[y*stride+(decoded.width-3)*3+2]>rgb[y*stride+(decoded.width-3)*3]+150);
    for(uint32_t x=decoded.width*3;x<stride;++x)assert(rgb[y*stride+x]==0x55);
   }
   if(bound==180){thumbw=decoded.width;thumbh=decoded.height;}else{lcdw=decoded.width;lcdh=decoded.height;}
   assert(iq4_stock_jpeg_decode_crop_file_55(path,0,0,crop.width/2,crop.height,rgb,capacity,stride,bound,maxh,guard,(void*)0x1234,&decoded)==1);
   assert(decoded.source_width==crop.width&&decoded.source_height==crop.height&&decoded.rows==decoded.height);
   free(rgb);
  }
  printf("size=%u crop=%u portrait=%u SOF=%ux%u bytes=%lu catalog=%ux%u thumb=%ux%u LCD=%ux%u RAW=unchanged\\n",size,mode,portrait,crop.width,crop.height,bytes,entry->width,entry->height,thumbw,thumbh,lcdw,lcdh);++total;
 }
 for(auto r:memory55)free((void*)r.p);memory55.clear();
 for(const auto&mount:mounts55)std::filesystem::remove_all(mount);
 assert(!unlink(fixture_path));assert(opens&&reads);
 printf("PASS %u actual baseline JPEG files: real SOF cold catalog, entropy thumb/LCD/zoom, paired RAW untouched; native handles simulated, host only\\n",total);
}
'''
harness=OUT/'gallery_replay.cpp';harness.write_text(s)
sdk=subprocess.check_output(['xcrun','--show-sdk-path'],text=True).strip()
base=['-isysroot',sdk,'-O2','-UNDEBUG','-I',str(ROOT),'-I',str(ROOT/vendor)]
sources=[v.replace('build/repro7.0.2/jpegvendor',vendor) for v in old['compile_argv'] if v.endswith('.c') and not v.endswith('test_replay_decode.c')]
sources+=['tools/firmware/stock_jpeg_gallery_55/geometry.c']
commands=[]
for i,src in enumerate(sources):
 commands.append(['clang','-std=c11']+base+['-DIQ4_DECODER_HOST_TEST55','-DC_ARITH_CODING_SUPPORTED','-Diq4_stock_jpeg_probe_file_55=iq4_real_probe_file_112','-c',str(ROOT/src),'-o',str(OUT/f'{i}.o')])
developer=subprocess.check_output(['xcode-select','-p'],text=True).strip()
def normalized(value):
 if isinstance(value,str):
  return value.replace(sdk,'${MACOS_SDK}').replace(str(ROOT),'${ROOT}').replace(developer,'${MACOS_DEVELOPER}').replace(str(Path.home()),'${USER_HOME}')
 if isinstance(value,list):return [normalized(v) for v in value]
 if isinstance(value,dict):return {k:normalized(v) for k,v in value.items()}
 return value
def run(command):
 p=subprocess.run(command,cwd=ROOT,text=True,capture_output=True)
 return normalized(dict(argv=command,exit=p.returncode,stdout=p.stdout,stderr=p.stderr))
def identity(relative):
 content=(ROOT/relative).read_bytes()
 return dict(path=relative,bytes=len(content),sha256=hashlib.sha256(content).hexdigest())
binary=OUT/'gallery-replay'
try:
 with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:results=list(pool.map(run,commands))
 if all(r['exit']==0 for r in results):
  command=['clang++','-std=c++17','-isystem',sdk+'/usr/include/c++/v1']+base+[str(harness)]+[str(OUT/f'{i}.o') for i in range(len(sources))]+['-o',str(binary)]
  r=run(command);results.append(r);print('compile',r['exit'],r['stderr'],flush=True)
  if not r['exit']:
   r=run([str(binary)]);results.append(r);print(r['stdout'],r['stderr'],flush=True)
 inputs=sources+['tools/firmware/stock_jpeg_gallery_55/test_cold_scan.cpp','tools/firmware/jpeg_8k_80/test_replay_decode.c','tools/firmware/double_exposure_gallery_78/gallery.cpp','tools/firmware/stock_jpeg_gallery_55/cold_scan.inc','tools/firmware/jpeg_crop_112/crop.h',str(harness.relative_to(ROOT)),str(Path(__file__).resolve().relative_to(ROOT))]
 inputs += [vendor+'/'+name for name in ('jconfig.h','jconfigint.h','jmorecfg.h','jpeglib.h','jpegint.h') if (ROOT/vendor/name).is_file()]
 passed=all(r['exit']==0 for r in results) and 'PASS 36 actual baseline JPEG files:' in results[-1]['stdout']
 evidence=dict(level='host',camera_accessed=False,hardware_acceptance=False,native_ports_simulated=True,actual_codec_and_files=True,all_passed=passed,vendor_source=vendor,path_placeholders={'${ROOT}':'Checkout root','${MACOS_SDK}':'xcrun --show-sdk-path','${MACOS_DEVELOPER}':'xcode-select -p','${USER_HOME}':'Current user home'},inputs=[identity(v) for v in inputs],results=results)
 if binary.is_file():evidence['executed_binary']={**identity(str(binary.relative_to(ROOT))),'retained':False}
 result_path=OUT/'RESULTS.json';result_path.write_text(json.dumps(normalized(evidence),indent=2)+'\n')
 review_path=OUT.parent/'REPLAY_REVIEW.json'
 if review_path.is_file():
  review=json.loads(review_path.read_text());review['host_result']['passed']=passed
  review['host_result']['script']=identity(str(Path(__file__).resolve().relative_to(ROOT)))
  review['host_result']['evidence_identity']=identity(str(result_path.relative_to(ROOT)))
  review['host_result']['vendor_source']=vendor
  review_path.write_text(json.dumps(normalized(review),indent=2,ensure_ascii=False)+'\n')
finally:
 for obj in OUT.glob('*.o'):obj.unlink()
 if binary.is_file():binary.unlink()
raise SystemExit(0 if evidence['all_passed'] else 1)
