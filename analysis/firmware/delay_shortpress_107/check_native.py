#!/usr/bin/env python3
"""Execute native Delay short/long events with the compiled production adapter.

Native event dispatch, disabled getter and root binding execute unchanged ARM.
Property access, native-control construction/display and OS self-read are doubles.
"""
from pathlib import Path
import hashlib, importlib.util, json, struct, subprocess, tempfile
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *

ROOT=Path(__file__).resolve().parents[3]
spec=importlib.util.spec_from_file_location('timerabi107',ROOT/'tools/firmware/low_latency_preparation_96/test_timer_ui_abi.py')
abi=importlib.util.module_from_spec(spec);spec.loader.exec_module(abi)
STOCK=abi.stock
SERVICE_NAMES=['iq4_extensions_installation_stage_02','iq4_native_self_read_01','iq4_delay_bind_98',
 '__cxa_begin_catch','__cxa_end_catch','iq4_capture_mode_show_79','iq4_f4_native_current_02',
 'iq4_delay_get_98','iq4_f4_menu_new_03','iq4_l10n_copy_70','iq4_delay_apply_98',
 'iq4_melody_dialog_close_99','iq4_melody_menu_transition_99','iq4_ratio_grid_dispatch_wrapper_77',
 'iq4_delay_tool_label_wrapper_107','__gxx_personality_v0']
REGS=[UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2,UC_ARM64_REG_X3,UC_ARM64_REG_X4,UC_ARM64_REG_X5,UC_ARM64_REG_X6,UC_ARM64_REG_X7]

def run(binary,kind,seconds,cached,patched=True,owned=True,disabled=False,label_window='stock'):
 data,loads,syms=abi.elf(binary);u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
 pages=sorted({p for _,ss in [(STOCK.data,STOCK.loads),(data,loads)] for s in ss for p in range(s[3]&~4095,(s[3]+s[6]+4095)&~4095,4096)})
 start=last=pages[0]
 for p in pages[1:]+[pages[-1]+8192]:
  if p!=last+4096:u.mem_map(start,last+4096-start);start=p
  last=p
 for blob,ss in [(STOCK.data,STOCK.loads),(data,loads)]:
  for s in ss:u.mem_write(s[3],blob[s[2]:s[2]+s[5]])
 u.mem_map(0x10000000,0x100000);u.mem_map(0x20000000,0x1000);u.mem_map(0x40000000,0x20000)
 control,tree,leaf,manager,dtos,q,raw=0x10000000,0x10010000,0x10020000,0x10030000,0x10040000,0x10060000,0x10050000
 dto=0x10070000+0x23e0;sentinel,getter,setter=0x20000000,0x20000020,0x20000030
 def put(p,f,*v):u.mem_write(p,struct.pack(f,*v))
 def qword(p):return struct.unpack('<Q',u.mem_read(p,8))[0]
 def word(p):return struct.unpack('<I',u.mem_read(p,4))[0]
 def branch(site,target,kind=0x94000000):
  d=target-site;assert d%4==0 and -(1<<27)<=d<(1<<27);put(site,'<I',kind|((d//4)&0x3ffffff))
 def string(p,maxlen=64):return bytes(u.mem_read(p,maxlen)).split(b'\0')[0]
 put(control+0x1e8,'<Q',manager);put(control+0x848,'<I',cached);put(tree+0x108,'<Q',leaf)
 put(dtos+0x28,'<Q',0x10070000);put(raw,'<Q',raw+0x1000);put(raw+0x1000+0x40,'<QQ',getter,setter);put(raw+0xc0,'<I',seconds)
 put(q,'<Q',0xb91f48);put(q+0x1c8,'<Q',manager);put(manager,'<QQ',0xb8f358,q)
 put(manager+0x58,'<QQ',manager+0x50,manager+0x50);put(manager+0x80,'<QQ',manager+0x78,manager+0x78)
 put(dto,'<QQQII',0xbb9f40,raw,0xf526f0,6,0x382);put(dto+0xf0,'<Q',0x10075000);put(0x10075004,'<I',int(disabled))
 embedded=control+0x390;put(embedded,'<Q',0xb931b0);put(embedded+0xb0,'<Q',manager);put(embedded+0x128,'<Q',0xb90020)
 style=0x10080000;put(style+8,'<QQ',0x10081000,0x10082000)
 for site,name in [(0x4eeb50,'iq4_delay_menu_ctor_lv_98'),(0x4f3bec,'iq4_delay_menu_ctor_camera_98'),(0x4e12f8,'iq4_capture_mode_show_79'),(0x4e1350,'iq4_melody_dialog_close_99'),(0x5651cc,'iq4_delay_shortcut_show_105'),(0x565290,'iq4_delay_shortcut_show_105'),(0x5650dc,'iq4_delay_shortpress_107')]:branch(site,syms[name])
 # This wrapper is an explicit, unused display-service alias in this isolated
 # proof. Check the actual whole production pin window both before and after
 # its declared B relocation; do not omit it from self-read or bypass pins().
 label_site=0x4ad4ec;label_target=syms['iq4_delay_tool_label_wrapper_107']
 assert word(label_site)==0xf9410fe0
 if label_window in ['exact_b','foreign_b','wrong_bl']:
  branch(label_site,label_target+(4 if label_window=='foreign_b' else 0),
         0x94000000 if label_window=='wrong_bl' else 0x14000000)
 elif label_window=='changed_neighbour':u.mem_write(label_site-4,bytes([u.mem_read(label_site-4,1)[0]^1]))
 else:assert label_window=='stock'
 window_expected=label_window in ['stock','exact_b']
 shown=[];writes=[];getter_calls=0;bind_raw=0;allocation=0x10090000;texts={};new_calls=0;new_hook=0;native_disabled_calls=0
 services={syms[n]:n for n in SERVICE_NAMES}
 def ret(v=0):u.reg_write(UC_ARM64_REG_X0,v&0xffffffffffffffff);u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_LR))
 def callback(_u,pc,_n,_context):
  nonlocal getter_calls,bind_raw,allocation,new_calls,new_hook,native_disabled_calls
  a=[u.reg_read(r) for r in REGS]
  if pc==syms['iq4_delay_shortpress_107']:new_hook+=1
  if pc==0x565be0:native_disabled_calls+=1
  if pc==getter:getter_calls+=1;ret(word(raw+0xc0))
  elif pc==setter:writes.append(a[1]);put(raw+0xc0,'<I',a[1]);ret()
  elif pc==0x4acc5c:ret(kind)
  elif pc==0x4e1a2c:ret(dtos)
  elif pc==0x501120:ret(tree)
  elif pc==0x4e756c:ret() # Navigator repaint; root store itself executes natively.
  elif pc==0x4e6560:put(a[0],'<Q',0xb8fd40);put(a[0]+0x18,'<Q',a[1]);ret()
  elif pc==0x545600:put(a[0],'<Q',0xba5f60);put(a[0]+0xb0,'<Q',manager);put(a[0]+0xd8,'<Q',0x10083000);ret()
  elif pc in [0x545768,0x4d2c90,0x457b58,0x4ac6a0]:ret()
  elif pc==0x4f6938:ret(style)
  elif pc==0x4d277c:put(a[0]+0x90,'<Q',0x10084000);ret()
  elif pc in [0x4ad164,0x4aee7c]:ret()
  elif pc==0x4ab898:put(a[1]+8,'<Q',a[0]);ret()
  elif pc==0x457b10:texts[a[0]]=string(a[1]).decode();ret()
  elif pc==0x4e12c8:
   shown.append(a[0]);node=a[0]+0x88;put(node+8,'<QQQ',manager+0x78,manager+0x78,a[0]);put(manager+0x80,'<QQ',node,node);ret()
  elif pc in services:
   name=services[pc]
   if name=='iq4_extensions_installation_stage_02':ret(100)
   elif name=='iq4_native_self_read_01':
    try:u.mem_write(a[2],bytes(u.mem_read(a[1],a[3])));ret(1)
    except Exception:ret(0)
   elif name=='iq4_f4_native_current_02':put(a[0],'<Q',q);ret(1)
   elif name=='iq4_delay_bind_98':bind_raw=a[0];ret(1)
   elif name=='iq4_delay_get_98':assert bind_raw==raw;put(a[0],'<I',word(raw+0xc0));ret(1)
   elif name=='iq4_f4_menu_new_03':put(a[1],'<Q',allocation);allocation+=0x1000;new_calls+=1;ret(1)
   elif name=='iq4_l10n_copy_70':s=string(a[2]);u.mem_write(a[0],s[:a[1]-1]+b'\0');ret(a[0])
   else:raise AssertionError('unexpected service '+name)
 u.hook_add(UC_HOOK_CODE,callback)
 def invoke(pc,args):
  for r,v in zip(REGS,args):u.reg_write(r,v)
  u.reg_write(UC_ARM64_REG_X30,sentinel);u.reg_write(UC_ARM64_REG_SP,0x4001f000);u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
  u.emu_start(pc,sentinel,count=2000000);assert u.reg_read(UC_ARM64_REG_PC)==sentinel and u.reg_read(UC_ARM64_REG_SP)==0x4001f000, (hex(u.reg_read(UC_ARM64_REG_PC)),hex(u.reg_read(UC_ARM64_REG_SP)))
 invoke(syms['iq4_delay_menu_ctor_lv_98'],[leaf,dto]);assert (qword(leaf)!=0xb8fd40)==window_expected
 if not owned:put(tree+0x108,'<Q',0x10021000) # A different leaf and DTO for the stock path.
 if not owned:
  dto_other=dto+0x200;put(dto_other,'<QQQII',0xbb9f40,raw,0xf526f0,6,0x382);put(dto_other+0xf0,'<Q',0x10075000)
  put(dtos+0x28,'<Q',dto_other-0x23e0)
 if not patched:branch(0x5650dc,0x565be0)
 invoke(0x564e48,[control,0,0x10085000,8])
 consumed=patched and owned and window_expected and not disabled and kind==1
 if disabled:assert shown==[] and writes==[]
 elif consumed:assert len(shown)==1 and shown[0]>=0x10090000 and writes==[] and getter_calls==0 and word(raw+0xc0)==seconds
 elif kind==32:assert len(shown)==1 and writes==[]
 elif seconds:assert shown==[] and writes==[0] and word(raw+0xc0)==0
 elif cached:assert shown==[] and writes==[cached] and word(raw+0xc0)==cached
 else:assert len(shown)==1 and writes==[]
 assert word(control+0x848)==cached
 return {'kind':kind,'seconds_before':seconds,'cached_restore_seconds':cached,'patched':patched,'owned':owned,'disabled':disabled,'seconds_after':word(raw+0xc0),'property_writes':writes,'stock_value_getter_calls':getter_calls,'production_shortpress_calls':new_hook,'native_disabled_getter_calls':native_disabled_calls,'numeric_editor_shown':bool(shown and shown[0]>=0x10090000),'editor_texts':list(texts.values()),'cached_restore_unchanged':True,
  'shared_label_window':{'site':hex(label_site),'variant':label_window,'original_word':'0xf9410fe0','observed_word':hex(word(label_site)),'declared_wrapper_alias':hex(label_target),'window_accepted':window_expected}}

def main():
 manifest=json.loads((ROOT/'tools/repro/recipes.json').read_text());recipe=next(v for v in manifest['objects'] if v['id']==182);zig=ROOT/'build/dependencies/zig-local/zig'
 with tempfile.TemporaryDirectory(prefix='iq4-shortpress107-') as d:
  out=Path(d);(out/'deps').mkdir();obj=out/'ui.o'
  args=[x.replace('${ROOT}',str(ROOT)).replace('${ZIG}',str(zig)).replace('${OUT}',str(out)).replace('${OBJECT}',str(obj)) for x in recipe['argv']];subprocess.run(args,check=True)
  asm=out/'services.S';asm.write_text('.text\n'+''.join('.global '+n+'\n'+n+':\n ret\n' for n in SERVICE_NAMES))
  ld=out/'layout.ld';ld.write_text('SECTIONS { . = 0x3000000; .text : { *(.text*) } .rodata : { *(.rodata*) } .eh_frame : { *(.eh_frame*) } .data : { *(.data*) } .bss : { *(.bss*) } }')
  binary=out/'ui.elf';subprocess.run([str(zig),'c++','-target','aarch64-linux-gnu.2.28','-nostdlib','-static','-Wl,--gc-sections,-e,iq4_delay_shortpress_107','-Wl,-u,iq4_delay_menu_ctor_lv_98','-Wl,-T,'+str(ld),str(obj),str(asm),'-o',str(binary)],check=True)
  cases=[run(binary,1,9,9,patched=False),run(binary,1,0,9,patched=False),run(binary,1,9,9),run(binary,1,0,9),run(binary,1,30,30),run(binary,1,0,0),run(binary,32,9,9),run(binary,1,9,9,owned=False),run(binary,1,9,9,disabled=True),
   run(binary,1,9,9,label_window='exact_b'),run(binary,1,0,9,label_window='exact_b'),run(binary,32,9,9,label_window='exact_b'),
   run(binary,1,9,9,label_window='foreign_b'),run(binary,1,9,9,label_window='wrong_bl'),run(binary,1,9,9,label_window='changed_neighbour')]
  object_sha=hashlib.sha256(obj.read_bytes()).hexdigest()
 result={'level':'original native ARM event with freshly compiled production ARM shortcut/editor and explicit peripheral services','camera_accessed':False,'hardware_acceptance':False,'stock_sha256':hashlib.sha256(STOCK.data).hexdigest(),'production_object_sha256':object_sha,'cases':cases,
  'shared_label_wrapper_contract':'Explicit display-service alias is linked into this standalone proof. The whole original text-draw pin window remains observable; its declared instruction can be stock or a B to this exact alias. Foreign B, BL and neighbouring mutation reject extension construction.',
  'limitation':'Native display/control construction, backend value access and OS services are doubles. The shared label wrapper is an identity alias only and is never executed by these shortcut cases; no camera rendering or persistence observed.'}
 Path(__file__).with_name('NATIVE_EXECUTION.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({'cases':len(cases),'production_object_sha256':object_sha}))
if __name__=='__main__':main()
