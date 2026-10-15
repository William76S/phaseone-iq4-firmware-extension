#!/usr/bin/env python3
"""Execute original Delay widget ctor/enum lookup plus production map adapter."""
from pathlib import Path
import hashlib,importlib.util,json,struct,subprocess,tempfile
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE
from unicorn.arm64_const import *
ROOT=Path(__file__).resolve().parents[3]
sp=importlib.util.spec_from_file_location('iconabi108',ROOT/'tools/firmware/low_latency_preparation_96/test_timer_ui_abi.py')
abi=importlib.util.module_from_spec(sp);sp.loader.exec_module(abi)
STOCK=abi.stock
REGS=[UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2,UC_ARM64_REG_X3,UC_ARM64_REG_X4,UC_ARM64_REG_X5,UC_ARM64_REG_X6,UC_ARM64_REG_X7]

def run(binary,ms,patched=True,foreign_map=False,foreign_dto=False,pin_corrupt=False,wb_bridge='exact_bl'):
 b,loads,syms=abi.elf(binary);u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
 pages=sorted({p for _,ss in [(STOCK.data,STOCK.loads),(b,loads)] for s in ss for p in range(s[3]&~4095,(s[3]+s[6]+4095)&~4095,4096)})
 start=last=pages[0]
 for p in pages[1:]+[pages[-1]+8192]:
  if p!=last+4096:u.mem_map(start,last+4096-start);start=p
  last=p
 for data,ss in [(STOCK.data,STOCK.loads),(b,loads)]:
  for s in ss:u.mem_write(s[3],data[s[2]:s[2]+s[5]])
 u.mem_map(0x10000000,0x20000);u.mem_map(0x20000000,0x1000);u.mem_map(0x40000000,0x20000)
 control,child,raw,original_map,style,settings=0x10000000,0x10003000,0x10004000,0x10005000,0x10006000,0x10008000
 dto=settings+0x23e0;getter=0x20000020;name_getter=0x20000030;stop=0x564154;stack=0x4001e000
 def put(p,f,*v):u.mem_write(p,struct.pack(f,*v))
 def word(p):return struct.unpack('<I',u.mem_read(p,4))[0]
 def qword(p):return struct.unpack('<Q',u.mem_read(p,8))[0]
 def branch(site,target):
  d=target-site;assert d%4==0 and -(1<<27)<=d<(1<<27);put(site,'<I',0x94000000|((d//4)&0x3ffffff))
 put(raw,'<Q',raw+0x800);put(raw+0x800+0x40,'<Q',getter);put(raw+0x800+0x10,'<Q',name_getter);put(raw+0xc0,'<I',ms);u.mem_write(0x10010000,b'DelayCapture\0')
 put(dto,'<QQQII',0xbb9f40,raw,0xf526f0,6,0x381 if foreign_dto else 0x382)
 put(original_map,'<QII',0xbabdd0,20 if foreign_map else 21,0)
 put(style+8,'<Q',0x10006100);put(stack+0x270,'<Q',style);put(stack+0x258,'<Q',settings);put(stack+0x278,'<Q',original_map);put(stack+0x13c,'<I',90)
 if patched:branch(0x56414c,syms['iq4_delay_shortcut_icon_ctor_108'])
 assert word(0x4b81f4)==0x94000093
 if wb_bridge!='original':branch(0x4b81f4,syms['iq4_manual_wb_icon_init_84'])
 assert wb_bridge in ['original','exact_bl','foreign_bl','wrong_b','changed_neighbour']
 if pin_corrupt:u.mem_write(0x4b8440,bytes([u.mem_read(0x4b8440,1)[0]^1]))
 # The deliberate context mutation should reject the adapter but the mutated
 # original refresh cannot execute. Self-read alone receives that byte change;
 # executable image stays original, and the mismatch is explicitly reported.
 if pin_corrupt:u.mem_write(0x4b8440,STOCK.span(0x4b8440,4))
 images=[];logs=[];constructor_calls=0;property_getters=0;refresh_calls=0;virtual_ids=[];alias=syms['iq4_native_self_read_01']
 def ret(v=0):u.reg_write(UC_ARM64_REG_X0,v&0xffffffffffffffff);u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_LR))
 def call(_u,pc,_n,_ctx):
  nonlocal constructor_calls,property_getters,refresh_calls
  a=[u.reg_read(r) for r in REGS]
  if pc==0x4b80cc:constructor_calls+=1;assert a[:7]==[control,90,70,0x10006100,0x10006200,dto,original_map]
  if pc==0x4b8440:refresh_calls+=1
  # Negative bytes are installed after the original constructor returns,
  # before the production pin predicate. Do not execute a foreign/non-BL
  # replacement inside the native constructor merely to test its rejection.
  if pc==0x4b823c:
   if wb_bridge=='foreign_bl':branch(0x4b81f4,syms['iq4_manual_wb_icon_init_84']+4)
   elif wb_bridge=='wrong_b':
    target=syms['iq4_manual_wb_icon_init_84'];put(0x4b81f4,'<I',0x14000000|(((target-0x4b81f4)//4)&0x3ffffff))
   elif wb_bridge=='changed_neighbour':
    p=0x4b81f0;u.mem_write(p,bytes([u.mem_read(p,1)[0]^1]))
  if pc==0x5a1284:virtual_ids.append(word(a[0]))
  if pc==getter:property_getters+=1;ret(word(raw+0xc0))
  elif pc==name_getter:ret(0x10010000)
  elif pc==0x40c064:ret(0x10010000)
  elif pc==0x4af800:ret() # Generic button construction/client setup.
  elif pc==0x457940:u.mem_write(a[0],bytes(u.mem_read(a[1],8)));ret(a[0])
  elif pc==0x409e60:assert a[0]==0xa0;ret(child)
  elif pc==0x4ab740:ret() # Generic child graphics setup; Image ctor executes.
  elif pc==0x4ab898:put(a[1]+8,'<Q',a[0]);ret()
  elif pc==0x4afab4:put(a[0]+0xb8,'<Q',a[1]);ret() # Property subscriptions only.
  elif pc==0x40add0:assert a[0]==dto;ret(dto) # RTTI service; native DTO virtuals run.
  elif pc==0x4ae584:assert a[0]==child and a[2]==1;images.append(a[1]&0xffffffff);put(child+0x88,'<I',a[1]);ret()
  elif pc==0x74654c:logs.append(a[0]);ret()
  elif pc==alias:
   try:
    value=bytes(u.mem_read(a[1],a[3]));
    if pin_corrupt and a[1]<=0x4b8440<a[1]+a[3]:
     value=bytearray(value);value[0x4b8440-a[1]]^=1;value=bytes(value)
    u.mem_write(a[2],value);ret(1)
   except Exception:ret(0)
 u.hook_add(UC_HOOK_CODE,call)
 u.reg_write(UC_ARM64_REG_X19,control);u.reg_write(UC_ARM64_REG_X20,0x10006200);u.reg_write(UC_ARM64_REG_SP,stack);u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
 try:u.emu_start(0x56411c,stop,count=2000000)
 except Exception as e:raise RuntimeError((hex(u.reg_read(UC_ARM64_REG_PC)),hex(u.reg_read(UC_ARM64_REG_LR)))) from e
 assert u.reg_read(UC_ARM64_REG_PC)==stop and u.reg_read(UC_ARM64_REG_SP)==stack
 original_ms=[0,1000,2000,3000,4000,8000];native_image=0x55e if ms==0 else 0x55d if ms in original_ms else 0
 supported=patched and not foreign_map and not foreign_dto and not pin_corrupt and wb_bridge in ['original','exact_bl']
 expected=[native_image,0x55e if ms==0 else 0x55d] if supported else [native_image]
 assert images==expected,(images,expected);assert constructor_calls==1 and refresh_calls==len(expected)
 assert word(raw+0xc0)==ms and qword(control+0xb8)==dto and qword(stack+0x130)==control
 assert (qword(control+0xc0)!=original_map)==supported
 return {'milliseconds':ms,'patched':patched,'foreign_map':foreign_map,'foreign_dto':foreign_dto,'pin_corrupt_service_fixture':pin_corrupt,'original_ctor_calls':constructor_calls,'native_enum_refresh_calls':refresh_calls,'selected_native_image_ids':[hex(n) for n in images],'property_getters':property_getters,'native_enum_label_ids':[hex(n) for n in virtual_ids],'raw_value_unchanged':True,'dto_binding_unchanged':True,'private_map_installed':supported,'native_log_count':len(logs),
  'manual_wb_bridge':{'site':'0x4b81f4','variant':wb_bridge,'actual_instruction':hex(word(0x4b81f4)),'declared_target_alias':hex(syms['iq4_manual_wb_icon_init_84']),'negative_bytes_installed_after_original_constructor':wb_bridge not in ['original','exact_bl']}}

def main():
 zig=ROOT/'build/dependencies/zig-local/zig';contract=json.loads(Path(__file__).with_name('integration.json').read_text());manifest=json.loads((ROOT/'tools/repro/recipes.json').read_text());recipe=next(v for v in manifest['objects'] if v['id']==182)
 with tempfile.TemporaryDirectory(prefix='iq4-delay-icon108-') as d:
  out=Path(d);(out/'deps').mkdir();obj=out/'shortcut_icon.o'
  args=[v.replace('${ROOT}',str(ROOT)).replace('${ZIG}',str(zig)).replace('${OUT}',str(out)).replace('${OBJECT}',str(obj)).replace('/delay_capture_98/ui.cpp','/delay_capture_98/shortcut_icon_108.cpp') for v in recipe['argv']];subprocess.run(args,check=True)
  service=out/'service.S';service.write_text('.text\n.global iq4_native_self_read_01\niq4_native_self_read_01:\n ret\n.global iq4_manual_wb_icon_init_84\niq4_manual_wb_icon_init_84:\n mov x16,#0x8440\n movk x16,#0x4b,lsl #16\n br x16\n')
  ld=out/'layout.ld';ld.write_text('SECTIONS { . = 0x3000000; .text : { *(.text*) } .rodata : { *(.rodata*) } .eh_frame : { *(.eh_frame*) } .data : { *(.data*) } .bss : { *(.bss*) } }')
  binary=out/'adapter.elf';subprocess.run([str(zig),'c++','-target','aarch64-linux-gnu.2.28','-nostdlib','-static','-Wl,--gc-sections,-e,iq4_delay_shortcut_icon_ctor_108','-Wl,-T,'+str(ld),str(obj),str(service),'-o',str(binary)],check=True)
  cases=[run(binary,20000,patched=False),run(binary,5000,patched=False),run(binary,0,patched=False)]
  cases += [run(binary,n*1000) for n in [0,1,2,3,4,5,8,20,30]]
  cases += [run(binary,20000,foreign_map=True),run(binary,20000,foreign_dto=True),run(binary,20000,pin_corrupt=True)]
  cases += [run(binary,20000,wb_bridge=variant) for variant in ['original','foreign_bl','wrong_b','changed_neighbour']]
  sha=hashlib.sha256(obj.read_bytes()).hexdigest()
  seed=ROOT/'build/delay108-seed';seed.mkdir(exist_ok=True)
  if not (seed/'shortcut_icon.o').exists():(seed/'shortcut_icon.o').write_bytes(obj.read_bytes())
  elif hashlib.sha256((seed/'shortcut_icon.o').read_bytes()).hexdigest()!=sha:
   # The seed has become an immutable original_object role after integration.
   # A later pin-compatibility fix gets a separate inspection output.
   fresh=ROOT/'build/delay108-wbfix';fresh.mkdir(exist_ok=True);(fresh/'shortcut_icon.o').write_bytes(obj.read_bytes())
 result={'level':'native original ARM callsite, enum/Image constructors, metadata/index/map lookup and production ARM adapter; peripheral services explicitly doubled','camera_accessed':False,'hardware_acceptance':False,'stock_sha256':hashlib.sha256(STOCK.data).hexdigest(),'production_object_sha256':sha,'cases':cases,'original_metadata_milliseconds':[0,1000,2000,3000,4000,8000],'original_icon_mapping':{'off':'0x55e','native_enabled':'0x55d','unsupported_current_index':-1,'unmapped_fallback_property':'0x382','unmapped_image_id':0},
  'manual_wb_bridge_contract':'At 0x4b81f4 the existing BL is actually linked to an explicit Manual WB forwarding service alias. For this non-WB Delay DTO that alias executes the original enum refresh. Original or exact BL is accepted; wrong destination, B opcode and neighbouring byte changes reject the private map. Negative bytes are installed after original constructor execution, before pin checks.',
  'limitation':'Image assignment is observed, not pixels rendered. Generic widgets/OS property subscriptions, RTTI, logging and RAW property locking are doubles. The Manual WB alias forwards this non-WB control only; no WB glyph/picker logic is exercised. No camera operation performed.'}
 Path(__file__).with_name('NATIVE_EXECUTION.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({'cases':len(cases),'production_object_sha256':sha}))
if __name__=='__main__':main()
