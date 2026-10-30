from pathlib import Path
from PIL import Image
import numpy as np, subprocess,hashlib,json,shutil
root=Path.cwd();out=root/'build/perf146';v=root/'build/repro7.6.0/jpegvendor'
source='tools/firmware/stock_jpeg_decode_55_memory/decode.c'
old=subprocess.check_output(['git','show','1062313207994e69294e3a41b8401c08c8101143:'+source]);expected=next(x['sha256'] for x in json.load(open('docs/verification_7.5.20/SOURCE_LOCK.json'))['members'] if x['path']==source);assert hashlib.sha256(old).hexdigest()==expected
baseline=out/'decode_before.c';baseline.write_bytes(old)
subprocess.run(['clang','-O2','-I'+str(root/'tools/firmware/stock_jpeg_decode_55_memory'),'-I'+str(v),'-Diq4_stock_jpeg_probe_bytes_55=old_probe146','-Diq4_stock_jpeg_decode_rgb_55=old_decode146','-Diq4_stock_jpeg_decode_crop_rgb_55=old_crop146','-c',str(baseline),'-o',str(out/'decode_before.o')],check=True)
common=['clang','-O2','-Wall','-Wextra','-Werror','-DIQ4_DECODER_HOST_TEST55','-I'+str(v),source,'tools/firmware/stock_jpeg_decode_55_memory/file.c','tools/firmware/stock_jpeg_gallery_55/exif.c','analysis/firmware/system_performance_146/fix_7_6/test_codec.c',str(out/'decode_before.o'),str(out/'jpeg/libjpeg.a'),'-o',str(out/'codec-check')]
subprocess.run(common,check=True)
rng=np.random.default_rng(146);pixels=rng.integers(0,256,(3000,4000,3),dtype=np.uint8);im=Image.fromarray(pixels)
ex=Image.Exif();ex[274]=6;im.save(out/'real4000.jpg',quality=96,exif=ex)
base=(out/'real4000.jpg').read_bytes();fixtures={'baseline':base,'truncated_entropy':base[:len(base)//2-2]+b'\xff\xd9','bad_tail':base[:-1]+b'\x00','large_app':base[:2]+(b'\xff\xe2\xff\xff'+b'Z'*65533)*4+base[2:]}
# Conflicting second EXIF orientation must be rejected like the former parser.
app=base.find(b'Exif\0\0');assert app>=0
length=int.from_bytes(base[app-2:app],'big');segment=bytearray(base[app-4:app-2+length]);
# Pillow TIFF is big endian here, tag at known primary IFD is located explicitly.
tag=segment.find(b'\x01\x12\x00\x03\x00\x00\x00\x01');assert tag>=0;segment[tag+8:tag+10]=b'\x00\x03'
fixtures['conflict_exif']=base[:2]+bytes(segment)+base[2:]
fixtures['malformed_app']=b'\xff\xd8\xff\xe1\x00\x01'+base[2:]
im.resize((753,499)).save(out/'progressive.jpg',progressive=True,quality=92)
fixtures['progressive']=(out/'progressive.jpg').read_bytes()
im.resize((753,499)).convert('L').save(out/'gray.jpg');fixtures['gray']=(out/'gray.jpg').read_bytes()
results=[]
for name,data in fixtures.items():
 path=out/(name+'.jpg');path.write_bytes(data)
 r=subprocess.run([str(out/'codec-check'),str(path)],capture_output=True,text=True,check=True)
 result=json.loads(r.stdout);result['case']=name;results.append(result)
result={'level':'host actual libjpeg codec + POSIX file mapping','camera_accessed':False,'baseline_source_sha256':expected,'cases':results}
(out/'CODEC_COMPARE.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
