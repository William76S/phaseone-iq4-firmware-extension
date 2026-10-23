#!/usr/bin/env python3
"""Hash-bound offline PC-sync input survey. No target execution or device I/O."""
from pathlib import Path
import hashlib,importlib.util,json,re,stat,struct,zipfile,zlib
from capstone import Cs,CS_ARCH_ARM64,CS_MODE_LITTLE_ENDIAN

ROOT=Path(__file__).resolve().parents[3]
OUT=Path(__file__).resolve().parent

def sha(b):return hashlib.sha256(b).hexdigest()
def mod(name,path):
 s=importlib.util.spec_from_file_location(name,ROOT/path);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m

def main():
 cpu=mod('cpu115','analysis/firmware/cpu_frequency_115/probe.py')
 bp=mod('boot128','tools/firmware/inspect_boot.py')
 fwr=(ROOT/'inputs/stock/IQ4_6.03.18.fwr').read_bytes();assert sha(fwr)==cpu.FWR_SHA
 with zipfile.ZipFile(ROOT/'inputs/stock/IQ4_6.03.18.fwr') as z:
  boot=z.read('Boot_4.00.13.bin')
  bitstreams=[dict(name=n,bytes=len(z.read(n)),sha256=sha(z.read(n))) for n in
   ['PL_gth_1.18.0.bin','PL_gth_ac_1.18.0.bin','PL_lvds_1.18.0.bin','Igloo_1.06.3.bin']]
 assert sha(boot)==cpu.BOOT_SHA
 user=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes();assert sha(user)==cpu.USER_SHA
 read=lambda a,n:cpu.elf_read(user,a,n)
 md=Cs(CS_ARCH_ARM64,CS_MODE_LITTLE_ENDIAN)
 arrays=[]
 # These are the actual contiguous field-definition records, not kernel GPIO
 # names, source-level port numbers, or arbitrary text-search hits.
 for start,count in [(0xf589d8,242),(0xf5a870,248),(0xf5d638,474)]:
  rows=[]
  for i in range(count):
   va=start+i*32;raw=read(va,32);number,offset,field8,field12,mask,name=struct.unpack('<4I2Q',raw)
   text=read(name,160).split(b'\0',1)[0].decode('ascii')
   assert re.fullmatch('[A-Z][A-Z0-9_]{2,90}',text)
   assert offset<=0x100000 and mask<=0xffffffff
   rows.append(dict(va=hex(va),id=number,register_index=offset,mask=hex(mask),name=text))
  selected=[r for r in rows if any(t in r['name'] for t in ['FLASH','MULTI_CON_STATUS','MULTI_CON_XTRIG','XTRIG_CTRL_USE_LEMO'])]
  arrays.append(dict(va=hex(start),records=count,bytes=count*32,sha256=sha(read(start,count*32)),selected_fields=selected,
   PC_or_flash_input_name_hits=[r for r in rows if re.search(r'(?:PC_SYNC|FLASH_SYNC|FLASH_TRIG).*(?:INPUT|STATUS|DIR|SENSE|READ)|(?:INPUT|STATUS|DIR|SENSE).*FLASH_(?:SYNC|TRIG)',r['name'])]))
 flash=[r for r in arrays[-1]['selected_fields'] if r['name'].startswith('FLASH_TRIG_')];assert len(flash)==6
 assert not any(a['PC_or_flash_input_name_hits'] for a in arrays)
 # All direct calls in the ordinary constructor, before exception handlers.
 # Decode argument literals statically; do not execute the constructor/stubs.
 cfg=list(md.disasm(read(0x441dd4,0x53c),0x441dd4));pins=[]
 for i,ins in enumerate(cfg):
  if ins.mnemonic!='bl':continue
  target=int(ins.op_str[1:],16);assert target in (0x4430b0,0x442b84,0x7b13e0)
  window=cfg[max(0,i-6):i+1];w={}
  for op in window[:-1]:
   m=re.fullmatch(r'w([123]), #(?:0x([0-9a-f]+)|([0-9]+))',op.op_str)
   if op.mnemonic=='mov' and m:w[int(m[1])]=int(m[2],16) if m[2] else int(m[3])
  offsets=[int(m[1],0) for op in window if op.mnemonic=='add' and (m:=re.fullmatch(r'x0, x0, #(0x[0-9a-f]+|[0-9]+)',op.op_str))]
  assert len(offsets)==1,(hex(ins.address),offsets)
  pins.append(dict(call=hex(ins.address),object_offset=hex(offsets[-1]),kind='MIO' if target==0x4430b0 else 'Register-backed GPIO' if target==0x442b84 else 'PCAL6408A GPIO',argument_literals=w))
 counts={name:sum(p['kind']==name for p in pins) for name in ['MIO','Register-backed GPIO','PCAL6408A GPIO']}
 # Fixed expected counts make incomplete/incorrect constructor extraction fail.
 assert counts=={'MIO':19,'Register-backed GPIO':29,'PCAL6408A GPIO':7},counts
 windows=[]
 for name,a,n in [('gpio_config_normal',0x441dd4,0x53c),('mio_initializer',0x443100,0x7c),
                  ('mio_mode_dispatch',0x4431d4,0xc0),('generic_gpio_read',0x442c3c,0x58),
                  ('flash_config',0x786230,0xcc),('manual_flash_output',0x786300,0x44)]:
  windows.append(dict(name=name,va=hex(a),bytes=n,sha256=sha(read(a,n))))
 instructions=[]
 for a,m,o in [(0x443154,'cmp','w0, #2'),(0x443158,'b.eq','#0x443170'),
  (0x786308,'mov','w1, #0xc8'),(0x786324,'mov','w1, #0xc7'),(0x786330,'mov','w2, #0')]:
  ins=next(md.disasm(read(a,4),a));assert (ins.mnemonic,ins.op_str)==(m,o)
  instructions.append(dict(va=hex(a),before=ins.bytes.hex(),mnemonic=m,operands=o))
 trees=[]
 for at in [0x86430,0xdd4440]:
  dt,meta=bp.device_tree(boot,at);by={}
  for p in meta['properties']:by.setdefault(p['path'],{})[p['name']]=p['hex']
  selected=[]
  for path,props in by.items():
   if 'gpio' in path.lower() or 'uio' in path.lower() or path in ['/amba_pl@0/top_level@80000000','/firmware/zynqmp-firmware/pinctrl']:
    selected.append(dict(path=path,properties={k:v for k,v in props.items() if k in ['compatible','status','reg','interrupts','gpio-line-names','gpio-controller','gpio-mask-high','gpio-mask-low','emio-gpio-width']}))
  hit=[dict(path=path,name=n) for path,props in by.items() for n,v in props.items()
       if re.search(rb'pc.?sync|flash.?sync|flash.?trig',path.encode()+b' '+n.encode()+b' '+bytes.fromhex(v),re.I)]
  trees.append(dict(boot_offset=hex(at),sha256=sha(dt),selected_nodes=selected,PC_flash_sync_bindings=hit))
  assert not hit
 # Readonly survey of actual regular rootfs files. Preserve only metadata.
 a=bp.UIMAGE_OFFSET;head=bytearray(boot[a:a+64]);magic,hcrc,t,size,la,entry,dcrc,*_=struct.unpack('>7I4B32s',head)
 head[4:8]=bytes(4);gz=boot[a+64:a+64+size]
 assert magic==0x27051956 and zlib.crc32(head)==hcrc and zlib.crc32(gz)==dcrc
 rootfs=zlib.decompress(gz,31);files=0;hits=[]
 for node,data in bp.Ext2(rootfs).walk():
  if not stat.S_ISREG(node['mode']):continue
  files+=1
  tokens=[t.decode() for t in [b'FLASH_TRIG',b'XTRIG',b'flash_sync',b'pc_sync',b'/sys/class/gpio',b'/dev/mem'] if t.lower() in data.lower()]
  if tokens:hits.append(dict(path=node['path'],sha256=node['sha256'],tokens=tokens))
 report=dict(schema='iq4_pc_sync_input_128_static_v1',date='2026-10-22',level='hash_bound_static_only',
  camera_accessed=False,target_executed=False,production_modified=False,
  inputs=dict(User_sha256=cpu.USER_SHA,Boot_sha256=cpu.BOOT_SHA,FWR_sha256=cpu.FWR_SHA,rootfs_sha256=sha(rootfs)),
  analysis_tools={name:sha((ROOT/name).read_bytes()) for name in ['analysis/firmware/pc_sync_input_128/probe.py','analysis/firmware/cpu_frequency_115/probe.py','tools/firmware/inspect_boot.py']},
  descriptor_arrays=arrays,GPIO_constructor=dict(va='0x441dd4',counts=counts,pins=pins,
   limit='Argument literals are not rear-PC pin assignments; mode2 skip alone is not a confirmed input configuration.'),
  selected_original_windows=windows,checked_instructions=instructions,device_trees=trees,
  rootfs=dict(regular_files=files,literal_hits=hits),FPGA_and_Igloo_components=bitstreams,
  production_release=json.loads((ROOT/'tools/repro/release.json').read_text()),
  conclusions=[
   'Three contiguous descriptor arrays inspected:242+248+474 named field records. Flash-output fields are distinct from MultiConn status/IRQ fields.',
   'The relevant recorded descriptor arrays and two stock DTs expose no identified PC-flash-socket external-input/status/direction binding.',
   'Original55 GPIO object constructions were decoded, including19 MIO,29 register-backed and7 PCAL6408A objects. None alone provides a physical PC-socket net mapping.',
   'Generic GPIO read functionality and output-control register readback do not establish a connector external-level sensing circuit.',
   'No board schematic, netlist, RTL/pin constraints or electrical measurements resolve rear-PC wiring in this survey. The physical input path remains unproven; firmware-only conversion is not established.'
  ],limits=[
   'No live GPIO/pad state, voltage/current, interrupt or shutter timing was measured.',
   'Names missing from these tables do not prove no undocumented field, hardwired PL route, GPIO net or alternative revision exists.',
   'FPGA/Igloo component identities were checked; fabric routing and physical PCB wiring were not recovered.',
   'No output drive, shorting test, pin-mode change, MMIO access, SDK session or firmware candidate was attempted.'
  ])
 (OUT/'EVIDENCE.json').write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps(dict(static='PASS',descriptor_records=964,GPIO_objects=sum(counts.values()),rootfs_regular_files=files,PC_input_path='unproven',production_modified=False)))

if __name__=='__main__':main()
