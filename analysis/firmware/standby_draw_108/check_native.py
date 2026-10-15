#!/usr/bin/env python3
"""Original TechCam constructor/layout/state/timer/draw execution, offline only."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,struct,subprocess,tempfile
from unicorn import UcError
from unicorn.arm64_const import *
ROOT=Path(__file__).resolve().parents[3]
def module(name,path):
 s=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
draw=module('native_draw108',ROOT/'analysis/firmware/standby_draw_106/check_native_draw.py')
abi=module('elf108',ROOT/'tools/firmware/low_latency_preparation_96/test_timer_ui_abi.py')

def build(out):
 zig=ROOT/'build/dependencies/zig-local/zig';integration=json.loads((ROOT/'tools/firmware/low_latency_preparation_96/timer_integration.json').read_text());(out/'deps').mkdir();timer=out/'timer.o'
 args=[a.replace('${ROOT}',str(ROOT)).replace('${ZIG}',str(zig)).replace('${OUT}',str(out)).replace('${OBJECT}',str(timer)) for a in integration['objects'][0]['argv_template']];subprocess.run(args,check=True)
 wrapper=out/'wrapper.o';subprocess.run([str(zig),'cc','-target','aarch64-linux-gnu.2.28','-c',str(ROOT/'tools/firmware/low_latency_preparation_96/draw_wrappers.S'),'-o',str(wrapper)],check=True)
 deps=out/'deps.S';names=['iq4_standby_active_103','iq4_delay_countdown_107','iq4_native_self_read_01','memcmp','__gxx_personality_v0','__cxa_begin_catch','__cxa_end_catch']
 deps.write_text('.text\n'+''.join('.global '+n+'\n'+n+':\n ret\n' for n in names)+'.global iq4_standby_button_draw_continue_106\n.set iq4_standby_button_draw_continue_106,0x54a2b4\n.global iq4_standby_button_draw_return_106\n.set iq4_standby_button_draw_return_106,0x54a7a0\n.global iq4_standby_image_draw_continue_108\n.set iq4_standby_image_draw_continue_108,0x4addf4\n.global iq4_standby_image_draw_return_108\n.set iq4_standby_image_draw_return_108,0x4ae044\n')
 elf=out/'adapter.elf';subprocess.run([str(zig),'cc','-target','aarch64-linux-gnu.2.28','-nostdlib','-static',str(timer),str(wrapper),str(deps),'-Wl,-e,iq4_standby_button_draw_wrapper_106','-o',str(elf)],check=True)
 return elf,{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in [timer,wrapper,elf]}

class Machine(draw.Machine):
 def __init__(self,binary,active=1,ticket=0,old_report=None):
  super().__init__();blob,loads,symbols=abi.elf(binary);mapped={p for lo,hi,_ in self.u.mem_regions() for p in range(lo,hi+1,4096)}
  for s in loads:
   for page in range(s[3]&~4095,(s[3]+s[6]+4095)&~4095,4096):
    if page not in mapped:self.u.mem_map(page,4096);mapped.add(page)
   self.u.mem_write(s[3],blob[s[2]:s[2]+s[5]])
  self.symbols=symbols;self.active=active;self.ticket=ticket;self.cursor=0x10018000;self.stop=None;self.guard=[];self.mode_queries=0;self.services={symbols[n]:n for n in ['iq4_standby_active_103','iq4_native_self_read_01']}
  if 'iq4_delay_countdown_107' in symbols:self.services[symbols['iq4_delay_countdown_107']]='iq4_delay_countdown_107'
  if old_report:
   for name in ['memcmp','memcpy']:
    if name in old_report['original_import_bindings']:self.services[old_report['original_import_bindings'][name]['va']]=name
   if 'iq4_delay_tool_draw_107' in symbols:self.services[symbols['iq4_delay_tool_draw_107']]='tool_draw_not_registered'
  else:self.services[symbols['memcmp']]='memcmp'
  self.canvas,self.box,self.clip,self.outbox=0x10008000,0x10008100,0x10008200,0x10008300
  self.root=0x10004000;self.settings=0x1000c000;self.xf=0x10015000;self.manager=0x10016000;self.style=0x10017000
  self.put(self.root+0x20,'<Q',self.settings);self.put(self.style+8,'<QQ',self.fonts,self.texture)
  self.numeric=self.settings+0x28e0;self.dto=self.settings+0x29c0;self.remote=self.xf+0xe0
  self.gate=False;self.constructor_trace=[];self.abi_stop=False
  if not old_report:
   target=symbols['iq4_standby_button_draw_wrapper_106'];self.put(0x54a2b0,'<I',0x14000000|(((target-0x54a2b0)//4)&0x3ffffff))
   target=symbols['iq4_standby_image_draw_wrapper_108'];self.put(0x4addf0,'<I',0x14000000|(((target-0x4addf0)//4)&0x3ffffff))
 def trash(self):
  for i in range(1,19):self.u.reg_write(getattr(draw,'UC_ARM64_REG_X%d'%i),0xdead000000000000+i)
  for i in range(32):self.u.reg_write(getattr(draw,'UC_ARM64_REG_Q%d'%i),0xdeadbeef001122330102030400000000+i)
  self.u.reg_write(UC_ARM64_REG_NZCV,0xa0000000)
 def intercept(self,u,pc,size,c):
  a=[self.u.reg_read(r) for r in draw.GPRS]
  if self.stop==pc:self.u.emu_stop();return
  if pc==self.symbols.get('iq4_standby_button_overlay_106'):self.guard.append(a[0])
  if pc in self.services:
   name=self.services[pc];result=0
   if name=='iq4_standby_active_103':self.mode_queries+=1;result=self.active
   elif name=='iq4_delay_countdown_107':assert a[0]==self.remote;self.put(a[1],'<I',self.ticket);result=int(bool(self.ticket))
   elif name=='iq4_native_self_read_01':
    try:self.u.mem_write(a[2],bytes(self.u.mem_read(a[1],a[3])));result=1
    except UcError:result=0
   elif name=='memcmp':result=int(bytes(self.u.mem_read(a[0],a[2]))!=bytes(self.u.mem_read(a[1],a[2])))
   elif name=='memcpy':self.u.mem_write(a[0],bytes(self.u.mem_read(a[1],a[2])));result=a[0]
   self.trash();self.ret(result);return
  if pc==0x480ab0 and a[1]==0x560:
   self.lookup.append(a[1]);self.put(a[2],'<6I',0,32,32,0,0,0);self.ret(1);return
  if pc==0x4783a8:
   self.images.append({'resource':self.lookup[-1],'call':hex(self.u.reg_read(UC_ARM64_REG_LR)-4)});self.ret();return
  if pc==0x409e60:
   if a[0]==0xe8:self.ret(self.child)
   else:p=self.cursor;self.cursor+=(a[0]+15)&~15;assert self.cursor<0x1001e000;self.ret(p)
   return
  if pc in [0x7117c0,0x711cfc,0x40ab60,0x40c310,0x40c340]:self.ret();return
  if pc==0x4e1a2c:assert a[0]==self.manager;self.ret(self.root);return
  if pc==0x715948:self.ret();return
  if pc==0x4f6938:assert a[0]==self.manager;self.ret(self.style);return
  if pc==0x409f30:
   fmt=bytes(self.u.mem_read(a[2],12)).split(b'\0')[0];assert fmt in [b'%us',b'%ds'];text=(str(a[3]&0xffffffff)+'s').encode();assert len(text)<a[1];self.u.mem_write(a[0],text+b'\0');self.ret(len(text));return
  # Execute original primitive DTO construction and its real typed getters.
  if pc in [0x415354,0x414b28]:return
  if pc in [0x414a60,0x581d24,0x549d78,0x4ae624,0x4cffa4,0x4ab898,0x4d0288,0x5653a0,0x565474,0x56565c]:self.constructor_trace.append(hex(pc))
  super().intercept(u,pc,size,c)
 def until(self,start,stop):
  self.stop=stop;self.u.reg_write(UC_ARM64_REG_SP,self.stack);self.u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20);self.u.emu_start(start,self.end,count=100000);assert self.u.reg_read(UC_ARM64_REG_PC)==stop;self.stop=None
 def construct_techcam(self,state=1):
  self.run(0x414a60,[self.numeric,0xbb1638,0,1]);self.run(0x415354,[self.remote,0xbd4d58,0,1]);self.run(0x415354,[0x100120e8,0xbd4d58,1,1]);self.run(0x581d24,[self.dto,0xbb1650,state,0,1])
  assert self.word(self.numeric)==0x9f1c50 and self.word(self.numeric+0x10)==0xbb1638
  assert self.word(self.remote)==0x9f18e0 and self.word(self.remote+0x10)==0xbd4d58
  assert self.word(self.dto)==0xbb2078
  self.run(0x4ab740,[self.parent,800,480,0]);self.put(self.stack+0xa8,'<Q',self.parent);self.put(self.stack+0x90,'<Q',self.manager);self.until(0x5633fc,0x5634cc)
  assert self.word(self.parent)==0xbac0a8 and self.word(self.parent+0x1d0)==self.numeric and self.word(self.parent+0x1d8)==self.dto
  for f,args in [(0x4ae624,[0x10007000,800,480,0x10009000]),(0x4cffa4,[0x10006000,300,480,0,0x10009000]),(0x4ae624,[0x10005000,200,480,0x10009000]),(0x4ab898,[self.parent,0x10007000,0,0,15,0]),(0x4ab898,[0x10007000,0x10006000,0,0,0,0]),(0x4d0288,[0x10006000,0x10005000])]:self.run(f,args)
  for off,value in [(0xa8,self.parent),(0x270,self.style),(0x1e0,self.texture),(0x250,self.xf),(0x260,0x10012000),(0x128,0x10005000)]:self.put(self.stack+off,'<Q',value)
  self.u.reg_write(UC_ARM64_REG_X19,self.child);self.until(0x564260,0x564330)
  assert self.word(self.parent+0xa8)==self.child and self.word(self.child+0x90)==self.remote
  chain=[];p=self.child
  for _ in range(4):p=self.word(p+8);chain.append({'pointer':hex(p),'vtable':hex(self.word(p))})
  assert [x['vtable'] for x in chain]==['0xb84aa0','0xb8b3f8','0xb84aa0','0xbac0a8']
  # The reported foreground is display input; no claim of native timer scheduling.
  self.u.mem_write(self.parent+0xb6,b'3s\0')
  self.run(0x54ab50,[self.child,self.parent+0xb6])
  self.run(0x5659d0,[self.child,0])
  self.run(0x54aa0c,[self.child,0x560,self.fonts])
  text=bytes(self.u.mem_read(self.parent+0xb6,32)).split(b'\0')[0].decode()
  assert self.integer(self.child+0xa8)==0x518 and self.word(self.child+0x98)==0 and text=='3s'
  return {'control_vtable':hex(self.word(self.parent)),'hierarchy':chain,'numeric_name':hex(self.word(self.numeric+0x10)),'state':state,'native_foreground_image':hex(self.integer(self.child+0xa8)),'nested_image':hex(self.word(self.child+0xd8)),'native_text':text,'native_original_paths':sorted(set(self.constructor_trace))}
 def draw_now(self):
  self.put(self.box,'<6I',0,0,50,50,170,170);self.put(self.clip,'<6I',0,0,0,0,800,480);self.lookup,self.images,self.texts=[],[],[];before=bytes(self.u.mem_read(self.parent,0x900))+bytes(self.u.mem_read(self.child,0xe8))
  self.run(0x549f24,[self.child,self.canvas,self.box,self.clip],self.outbox);assert before==bytes(self.u.mem_read(self.parent,0x900))+bytes(self.u.mem_read(self.child,0xe8));assert bytes(self.u.mem_read(self.outbox,24))==bytes(self.u.mem_read(self.box,24));assert self.guard==[self.child]
  nested=self.word(self.child+0xd8);self.put(self.box,'<Q4I',0xb73b98,122,79,32,32);image_before=bytes(self.u.mem_read(nested,0xa0));self.run(0x4add30,[nested,self.canvas,self.box,self.clip],self.outbox);assert bytes(self.u.mem_read(nested,0xa0))==image_before;image_rect=bytes(self.u.mem_read(self.outbox,24)).hex();assert image_rect==bytes(self.u.mem_read(self.box,24)).hex()
  return {'active_service':self.active,'actual_delay_ticket_ms':self.ticket,'images':self.images,'text':self.texts,'mode_queries':self.mode_queries,'button_UI_memory_and_return_rectangle_unchanged':True,'nested_image_memory_and_return_rectangle_unchanged':True,'nested_return_rectangle':image_rect}

def bridge_cases(binary):
 cases=[]
 for kind in ['button','image']:
  for active in [0,1]:
   m=Machine(binary,active=active);m.construct_techcam();arg=m.child if kind=='button' else m.word(m.child+0xd8)
   start=m.symbols['iq4_standby_button_draw_wrapper_106' if kind=='button' else 'iq4_standby_image_draw_wrapper_108']
   expected_pc=(0x54a7a0 if active else 0x54a2b4) if kind=='button' else (0x4ae044 if active else 0x4addf4)
   regs={getattr(draw,'UC_ARM64_REG_X%d'%i):0xabcdefff00000000+i for i in range(31)}
   vectors={getattr(draw,'UC_ARM64_REG_Q%d'%i):0xaabbccddeeff11220102030400000000+i for i in range(32)}
   for r,v in dict(regs,**{}).items():m.u.reg_write(r,v)
   for r,v in vectors.items():m.u.reg_write(r,v)
   m.u.reg_write(UC_ARM64_REG_NZCV,0x60000000);m.put(m.stack+0x48,'<Q',arg)
   m.until(start,expected_pc)
   if not active:regs[UC_ARM64_REG_X2 if kind=='button' else UC_ARM64_REG_X0]=arg
   for r,v in regs.items():assert m.u.reg_read(r)==v,(kind,active,r,hex(m.u.reg_read(r)),hex(v))
   for r,v in vectors.items():assert m.u.reg_read(r)==v,(kind,active,r)
   assert m.u.reg_read(UC_ARM64_REG_SP)==m.stack and m.u.reg_read(UC_ARM64_REG_NZCV)==0x60000000
   cases.append({'wrapper':kind,'active':active,'branch':hex(expected_pc),'GPR_0_30_Q_0_31_SP_NZCV_preserved_except_replaced_load':True})
 return cases

def main():
 ap=argparse.ArgumentParser();ap.add_argument('--previous-user',type=Path,required=True);ap.add_argument('--previous-report',type=Path);a=ap.parse_args();previous=a.previous_user.resolve();report=json.loads((a.previous_report or previous.with_name('LINK_REPORT.json')).read_text());assert hashlib.sha256(previous.read_bytes()).hexdigest()==report['candidate_sha256'];cases=[]
 with tempfile.TemporaryDirectory(prefix='standby108-') as name:
  current,objects=build(Path(name));bridges=bridge_cases(current)
  old=Machine(previous,old_report=report);construction=old.construct_techcam();result=old.draw_now();assert result['text']==['3s'] and len(result['images'])==3;cases.append({'case':'released7114_exact_TechCam_path','construction':construction,'draw':result})
  for title,kwargs,st,hidden in [('Always On',{},1,True),('Black Ref',{},3,False),('Original',{'active':0},1,False),('real Delay',{'ticket':3000},1,False),('unknown state',{},5,False)]:
   m=Machine(current,**kwargs);construction=m.construct_techcam(st);result=m.draw_now();assert (not result['text'] and len(result['images'])==1)==hidden;cases.append({'case':title,'construction':construction,'draw':result})
  m=Machine(current);m.construct_techcam();m.put(0x10006000,'<Q',0xb8b3f0);result=m.draw_now();assert result['text']==['3s'] and len(result['images'])==3;cases.append({'case':'foreign layout keeps native','draw':result})
 result={'level':'original native DTO constructors, TechCam source/child-constructor blocks, actual native layout attachments, real typed StateTime getter, native text/image binding and full BoolButton and separately dispatched nested UiImageControl draw with released/fresh production gates','stock_sha256':hashlib.sha256(draw.STOCK.data).hexdigest(),'previous_User_sha256':report['candidate_sha256'],'fresh_objects_sha256':objects,'cases':cases,'compiled_bridge_abi_cases':bridges,'camera_accessed':False,'hardware_acceptance':False,'limits':'Mode and exact delay-ticket services, self-read, global OS object registration, lock/condition init and access, timer scheduling, allocation and image/text graphics are explicit doubles. The iris and 3s text are explicit display inputs bound by original UI setters; complete TechCam timer/event scheduling is not executed. No UI pixels or complete app startup/device capture are observed.'};Path(__file__).with_name('NATIVE_EXECUTION.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({'cases':len(cases),'released_defect_reproduced':True,'fresh_TechCam_layers_hidden':True,'nested_iris_control_covered':True,'bridge_cases':len(bridges),'objects':objects}))
if __name__=='__main__':main()
