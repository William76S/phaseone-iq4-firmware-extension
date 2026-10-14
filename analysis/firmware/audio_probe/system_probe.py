#!/usr/bin/env python3
"""Inspect hash-bound stock IQ4 audio support, in memory only; never mount or execute."""
from pathlib import Path
import hashlib,importlib.util,json,re,stat,struct,zipfile,zlib
ROOT=Path(__file__).resolve().parents[3]
OUT=Path(__file__).resolve().parent
FWR=ROOT/'inputs/stock/IQ4_6.03.18.fwr'
BOOT_SHA='7a3a3d6f62c61e7d627a9f55d844d74be9111b26eb7a7fa42f5bdd7be7dabe9e'
FWR_SHA='a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300'
def digest(b):return hashlib.sha256(b).hexdigest()
raw=FWR.read_bytes();assert digest(raw)==FWR_SHA
with zipfile.ZipFile(FWR) as a:
 components=[{'name':i.filename,'bytes':i.file_size} for i in a.infolist()]
 boot=a.read('Boot_4.00.13.bin')
assert digest(boot)==BOOT_SHA
# The hash-bound boot image partition record at0x11c0: words0..2 size in32-bit words,
# word8 file offset in32-bit words; all16 words have the original complement sum.
part=struct.unpack_from('<16I',boot,0x11c0)
assert part[0]==part[1]==part[2] and sum(part)&0xffffffff==0xffffffff
kstart=part[8]*4;ksize=part[0]*4
assert kstart==0x97400 and boot[kstart+56:kstart+60]==b'ARM\x64'
kernel=boot[kstart:kstart+ksize]
kinfo={'partition_record_offset':'0x11c0','partition_record_hex':boot[0x11c0:0x1200].hex(),'header_complement_sum':'0xffffffff','file_offset':hex(kstart),'file_bytes':ksize,'sha256':digest(kernel),'arm64_image_declared_memory_size':struct.unpack_from('<Q',kernel,16)[0],'scope':'hash of original partition file bytes; Image declared memory size is not used as a file length'}
u=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
assert digest(u)=='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
user_strings={p.decode():u.find(p) for p in (b'/dev/mem',b'/dev/uio',b'/dev/iq4',b'/dev/snd',b'snd_pcm_',b'IQ4Buzzer')}

spec=importlib.util.spec_from_file_location('iq4_boot',ROOT/'tools/firmware/inspect_boot.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
config=zlib.decompress(boot[0x891de0:],31)
assert b'# CONFIG_SOUND is not set\n' in config
sound_lines=[x.strip() for x in config.decode().splitlines() if x.startswith('CONFIG_SOUND=') or x=='# CONFIG_SOUND is not set']
assert sound_lines==['# CONFIG_SOUND is not set']
sound_enabled=any(x in ('CONFIG_SOUND=y','CONFIG_SOUND=m') for x in sound_lines)
config_lines=[{'line':i,'text':s} for i,s in enumerate(config.decode().splitlines(),1) if re.search(r'CONFIG_(SOUND|SND|I2S|HDMI|USB_AUDIO|USB_GADGET|USB_CONFIGFS_F_UAC|USB_F_UAC|INPUT.*BEEP|INPUT.*TONE|PWM|DRM_ZYNQMP|DRM_XILINX_DP)',s)]
# Read only fixed uImage into memory, retaining original CRC validation.
at=m.UIMAGE_OFFSET;h=bytearray(boot[at:at+64]);vals=struct.unpack('>7I4B32s',h);magic,hcrc,ts,size,load,entry,dcrc,*rest=vals;h[4:8]=bytes(4)
gz=boot[at+64:at+64+size]
assert magic==0x27051956 and zlib.crc32(h)==hcrc and zlib.crc32(gz)==dcrc
disk=zlib.decompress(gz,31);ext=m.Ext2(disk)
audio_path=re.compile(r'alsa|audio|sound|(^|/)(aplay|amixer|speaker-test|ffplay|ffmpeg|mplayer|mpg123)(/|$)|lib(avcodec|avformat|avutil|asound|FLAC|flac|mad|mpg123|opus|vorbis|faad|mp3lame)',re.I)
files=[];matches=[];modules=[];libraries=[];dev=[];software_hits=[]
for n,b in ext.walk():
 p=n['path'];rec={k:n[k] for k in ('path','mode','size','sha256')};files.append(rec)
 if audio_path.search(p):matches.append(rec)
 if p.endswith('.ko'):modules.append(rec)
 if stat.S_ISREG(n['mode']) and re.search(r'/lib[^/]*\.so',p):libraries.append(rec)
 if p.startswith('/dev/'):dev.append(rec)
 if stat.S_ISREG(n['mode']) and (p.startswith(('/bin/','/sbin/','/usr/bin/','/usr/sbin/','/lib/','/usr/lib/'))) and b.startswith(b'\x7fELF'):
  hits=[x.decode() for x in (b'snd_pcm_open',b'snd_pcm_writei',b'/dev/snd/',b'libasound.so',b'avcodec_send_packet',b'mpg123_decode') if x in b]
  if hits:software_hits.append({'path':p,'sha256':n['sha256'],'matched_strings':hits})
trees=[]
for at in (0x86430,0xdd4440):
 data,meta=m.device_tree(boot,at)
 wanted=[p for p in meta['properties'] if re.search(r'audio|sound|snd|i2s|codec|buzzer|beep|hdmi',p['path']+' '+p['name']+' '+str(p['printable']),re.I)]
 ancestors=set()
 for p in wanted:
  parts=p['path'].split('/')
  for j in range(2,len(parts)+1):ancestors.add('/'.join(parts[:j]))
 states=[p for p in meta['properties'] if p['path'] in ancestors and p['name'] in ('status','compatible','device_type')]
 trees.append({'boot_offset':hex(at),'bytes':len(data),'sha256':digest(data),'audio_related_properties':wanted,'ancestor_states':states})
report={'schema':'iq4_stock_audio_system_probe_01','evidence_level':'static_analysis','date':'2026-10-15','camera_access':False,'target_execution':False,'network_access':False,'firmware_modified':False,'fwr':{'path':str(FWR.relative_to(ROOT)),'sha256':FWR_SHA,'bytes':len(raw),'components':components},'boot':{'sha256':BOOT_SHA,'bytes':len(boot)},'kernel_partition':kinfo,'original_user_string_offsets':user_strings,'config':{'gzip_offset':hex(0x891de0),'bytes':len(config),'sha256':digest(config),'relevant_lines':config_lines,'sound_enabled':sound_enabled},'rootfs':{'format':'ext2','bytes':len(disk),'sha256':digest(disk),'uimage_header_and_data_crc_valid':True,'entries':len(files),'inventory_sha256':digest(json.dumps(files,sort_keys=True).encode()),'audio_named_paths':[x for x in matches if not x['path'].startswith('/usr/share/mime/')],'audio_mime_count':sum(x['path'].startswith('/usr/share/mime/') for x in matches),'audio_mime_examples':[x for x in matches if x['path'].startswith('/usr/share/mime/')][:3],'shared_library_count':len(libraries),'shared_library_inventory_sha256':digest(json.dumps(libraries,sort_keys=True).encode()),'audio_named_shared_libraries':[x for x in libraries if audio_path.search(x['path'])],'module_count':len(modules),'module_inventory_sha256':digest(json.dumps(modules,sort_keys=True).encode()),'audio_named_modules':[x for x in modules if audio_path.search(x['path'])],'static_dev_entry_count':len(dev),'static_dev_entry_inventory_sha256':digest(json.dumps(dev,sort_keys=True).encode()),'elf_audio_api_string_hits':software_hits,'caution':'Static /dev listing is not a runtime enumeration; audio MIME descriptors and generic udev rules are not audio drivers or decoders.'},'device_trees':trees,'limits':['SOUND is disabled in exact stock Boot; custom direct FPGA/MMIO audio would need a separately proven interface.','SoC DisplayPort audio nodes do not prove board routing, active driver, local speaker DAC, HDMI audio or current runtime device identity.','No audio decoding libraries or players under surveyed names/APIs in rootfs; not proof no custom decoder could be compiled.','Squashfs payload was not independently re-extracted; no full on-device runtime filesystem census.']}
(OUT/'system_evidence.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
(OUT/'system_kernel_audio_config.txt').write_text('\n'.join(f"{x['line']}: {x['text']}" for x in config_lines)+'\n')
print(json.dumps({'kernel_sound':sound_enabled,'rootfs_entries':len(files),'modules':len(modules),'audio_non_mime_paths':[x['path'] for x in matches if not x['path'].startswith('/usr/share/mime/')],'audio_api_elf_hits':software_hits,'evidence_sha256':digest((OUT/'system_evidence.json').read_bytes())},ensure_ascii=False))
