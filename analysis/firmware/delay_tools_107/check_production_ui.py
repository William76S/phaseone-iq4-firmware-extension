#!/usr/bin/env python3
"""Execute production tool UI ARM bridges within exact native construction/draw.

OS queue delivery, graphics, backend ticket and UI-current/thread accessors are
explicit service doubles. Original UI constructor/attachment, property setter,
client subscription, callback, invalidation and draw instructions execute.
"""
from pathlib import Path
import hashlib,importlib.util,json,subprocess,tempfile
from unicorn import UcError
from unicorn.arm64_const import *

ROOT=Path(__file__).resolve().parents[3]
def module(name,path):
 s=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
original=module('original106',ROOT/'analysis/firmware/standby_draw_106/check_native_draw.py')
abi=module('abi96',ROOT/'tools/firmware/low_latency_preparation_96/test_timer_ui_abi.py')

class Test(original.Machine):
 def __init__(self,binary,kind):
  super().__init__();blob,loads,self.symbols=abi.elf(binary)
  mapped={p for lo,hi,_ in self.u.mem_regions() for p in range(lo,hi+1,4096)}
  for s in loads:
   for p in range(s[3]&~4095,(s[3]+s[6]+4095)&~4095,4096):
    if p not in mapped:self.u.mem_map(p,4096);mapped.add(p)
   self.u.mem_write(s[3],blob[s[2]:s[2]+s[5]])
  self.kind=kind;self.remaining=3000;self.current=True;self.subscriptions=[];self.notifications=[];self.wakes=[]
  self.u.mem_map(0x30000000,0x20000)
  self.manager,self.root,self.dialog,self.xf,self.frame,self.ui_thread,self.label,self.panel,self.settings=[0x30000000+i*0x1000 for i in range(9)]
  self.settings=0x30010000;self.ttc=self.settings+0x28e0
  self.remote=self.xf+0xe0;self.start=self.frame+0x290 if kind==1 else self.remote
  self.put(self.manager,'<Q',0xb8f358);self.put(self.root+0x40,'<Q',self.xf);self.put(self.root+0x238,'<Q',self.frame);self.put(self.root+0x20,'<Q',self.settings)
  self.put(self.dialog,'<Q',0xba1d98 if kind==1 else 0xba2608);self.put(self.dialog+0xb0,'<Q',self.manager)
  self.put(self.xf,'<Q',0xbd5758);self.put(self.frame,'<Q',0xbf8660)
  for p,name in [(self.remote,0xbd4d58),(self.frame+0x290,0xbf8438),(self.frame+0x368,0xbf8450),(self.frame+0x440,0xbf8468)]:self.put(p,'<QQQ',0x9f18e0,0x9f1920,name)
  self.put(self.ttc,'<QQQ',0x9f1c50,0x9f1cf8,0xbb1638)
  self.put(self.label,'<Q',0xb846f0);self.put(self.label+8,'<Q',self.dialog);self.put(self.panel+0x6f,'<B',1)
  self.put(self.dialog+0x3f0,'<Q',self.label);self.put(self.dialog+0x3e8,'<Q',self.panel)
  self.service_names={self.symbols[n]:n for n in ['iq4_native_self_read_01','iq4_delay_countdown_107','memcmp']}
  self.stop_at=None;self.bridge_override=None;self.override_value=0
  self.render_colors=[]
  self.event_getters=0;self.native_dirty_calls=[]
  for va,name in [(0x533c60,'iq4_delay_tool_fa_ctor_wrapper_107'),(0x536fac,'iq4_delay_tool_dual_ctor_wrapper_107'),
                  (0x54a638,'iq4_delay_tool_draw_wrapper_107'),(0x4ad4ec,'iq4_delay_tool_label_wrapper_107'),
                  (0x56e3d4,'iq4_delay_tool_event_wrapper_107')]:
   delta=self.symbols[name]-va;assert delta%4==0 and -(1<<27)<=delta<1<<27
   self.put(va,'<I',(0x94000000 if va in [0x533c60,0x536fac] else 0x14000000)|((delta>>2)&0x3ffffff))
 def intercept(self,uc,pc,size,context):
  if self.stop_at and pc in self.stop_at:self.u.emu_stop();return
  a=[self.u.reg_read(r) for r in original.GPRS]
  if self.bridge_override and pc==self.symbols[self.bridge_override]:
   for i in range(1,19):self.u.reg_write(getattr(original,'UC_ARM64_REG_X%d'%i),0xdead00000000+i)
   for i in range(32):self.u.reg_write(getattr(original,'UC_ARM64_REG_Q%d'%i),0xdead0000000000000000000000000000+i)
   self.u.reg_write(UC_ARM64_REG_NZCV,0xa0000000);self.ret(self.override_value);return
  if pc in self.service_names:
   n=self.service_names[pc]
   if n=='memcmp':self.ret(int(bytes(self.u.mem_read(a[0],a[2]))!=bytes(self.u.mem_read(a[1],a[2]))))
   elif n=='iq4_native_self_read_01':
    try:self.u.mem_write(a[2],bytes(self.u.mem_read(a[1],a[3])));self.ret(1)
    except UcError:self.ret(0)
   else:
    assert a[0]==self.remote
    if self.remaining:self.put(a[1],'<I',self.remaining);self.ret(1)
    else:self.ret(0)
  elif pc==0x710b0c:self.ret(self.ui_thread)
  elif pc==0x4e1a2c:assert a[0]==self.manager;self.ret(self.root)
  elif pc==0x4e159c:assert a[0]==self.dialog;self.ret(int(self.current))
  elif pc in [0x70fe3c,0x70fed8,0x4173b0,0x4ac06c]:
   if pc==0x4ac06c:self.native_dirty_calls.append(a[0])
   # Original client construction/subscription/property-event getter and
   # dirty-flag/parent propagation instructions execute, rather than stubs.
  elif pc==0x710060:self.subscriptions.append({'thread':a[0],'event':a[1],'client':a[2]});self.ret()
  elif pc==0x4e4820:assert a[0]==self.manager;self.wakes.append('manager-region-invalidate');self.ret()
  elif pc==0x4e1a14:assert a[0]==self.manager;self.ret(self.manager+0xe8)
  elif pc==0x70f2f8:self.notifications.append(a[0]);self.ret()
  elif pc in [0x40c310,0x40c340]:self.ret()
  elif pc==0x409f30:
   f=bytes(self.u.mem_read(a[2],8)).split(b'\0')[0]
   assert f in [b'%us',b'%ds'];text=str(a[3]&0xffffffff).encode()+b's';self.u.mem_write(a[0],text+b'\0');self.ret(len(text))
  elif pc==0x47afc0:
   text=self.word(self.u.reg_read(UC_ARM64_REG_SP));self.texts.append(bytes(self.u.mem_read(text,32)).split(b'\0')[0].decode());self.ret()
  elif pc==0x47b1cc:
   self.render_colors.append([hex(self.integer(a[3])),hex(self.integer(a[4]))]);super().intercept(uc,pc,size,context)
  else:super().intercept(uc,pc,size,context)
 def construct_tool(self):
  self.put(self.stack,'<QQQQB',0x10010000,0x10011000,0x10012000,0x10013000,0)
  self.put(self.stack+(0x88 if self.kind==1 else 0x98),'<Q',self.manager)
  self.put(self.stack+(0x98 if self.kind==1 else 0xa8),'<Q',self.dialog)
  args=[self.parent,170,170,self.ui_thread,self.texture,self.fonts,self.start,self.numeric]
  for reg,value in zip(original.GPRS,args):self.u.reg_write(reg,value)
  self.u.reg_write(UC_ARM64_REG_X19,self.parent);self.u.reg_write(UC_ARM64_REG_SP,self.stack);self.u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
  site=0x533c60 if self.kind==1 else 0x536fac
  self.u.emu_start(site,site+12,count=100000)
  assert self.u.reg_read(UC_ARM64_REG_SP)==self.stack
  assert self.word(self.dialog+(0x400 if self.kind==1 else 0x3c0))==self.parent
  assert self.word(self.child+8)==self.parent and self.word(self.child+0x90)==self.start
  assert self.word(self.parent+0x280)==self.numeric
  assert {'thread':self.ui_thread,'event':self.ttc+8,'client':self.parent+0x80} in self.subscriptions
 def button_draw(self):
  self.gate=False;self.numeric_value=17000;self.lookup=[];self.images=[];self.texts=[]
  self.put(self.box,'<6I',0,0,50,50,170,170);self.put(self.clip,'<6I',0,0,0,0,800,480)
  before=bytes(self.u.mem_read(self.parent,0x2e0))+bytes(self.u.mem_read(self.child,0xe8))
  self.run(0x549f24,[self.child,self.canvas,self.box,self.clip],self.outbox)
  assert before==bytes(self.u.mem_read(self.parent,0x2e0))+bytes(self.u.mem_read(self.child,0xe8))
  assert self.texts==([str(self.remaining//1000)+'s'] if self.remaining and self.current else ['17s']),self.texts
  assert len(self.images)==2 # Original base and shutter foreground retained.
  return self.texts
 def label_draw(self):
  self.put(self.label+0x88,'<i',-1);self.put(self.label+0x80,'<Q',0xba1b88);self.put(self.label+0xa0,'<Q',self.fonts)
  self.put(self.label+0x9c,'<I',4);self.put(self.box,'<6I',0,0,20,20,100,45);self.texts=[]
  self.put(self.label+0x8c,'<II',0xffeeeeee,0x00001122);self.render_colors=[]
  before=bytes(self.u.mem_read(self.label,0xa8))
  self.run(0x4ad450,[self.label,self.canvas,self.box,self.clip],self.outbox)
  assert before==bytes(self.u.mem_read(self.label,0xa8))
  if self.remaining and self.current:
   assert self.texts==[str(self.remaining//1000)+'s'];assert self.render_colors==[['0xffeeeeee','0x1122']]
  else:assert self.texts!=[str(self.remaining//1000)+'s']
  return self.texts
 def notification(self,ms):
  self.remaining=ms;self.notifications=[];self.native_dirty_calls=[];self.wakes=[]
  self.put(self.dialog+0xa8,'<B',0)
  self.put(self.child+0x6d,'<B',0);self.put(self.label+0x6d,'<B',0);self.put(self.dialog+0x6d,'<B',0)
  self.run(0x4175a8,[self.ttc,ms])
  assert self.notifications==[self.ttc+8]
  # Explicit OS queue delivery double routes the subscribed event to the
  # original control's native secondary callback, as recorded by 710060.
  self.run(0x56e3e4,[self.parent+0x80,self.ttc+8])
  widget=self.label if self.kind==1 else self.child
  assert self.u.mem_read(widget+0x6d,1)==b'\1'
  assert self.u.mem_read(self.dialog+0x6d,1)==b'\1'
  assert self.wakes==['manager-region-invalidate']*(2 if self.kind==1 else 1)
  return {'remaining':ms,'property_notify':hex(self.ttc+8),'native_dirty_widgets':[hex(p) for p in self.native_dirty_calls],
          'manager_refresh_wake':self.wakes,'acquisition_started':False}
 def bridge(self,name,helper,continues,yes):
  self.bridge_override=helper;self.override_value=int(yes);self.stop_at=continues
  vals={};qvals={}
  for i in range(31):
   r=getattr(original,'UC_ARM64_REG_X%d'%i);vals[r]=0x102030405000+i;self.u.reg_write(r,vals[r])
  for i in range(32):
   r=getattr(original,'UC_ARM64_REG_Q%d'%i);qvals[r]=0x123456789abcdef01122334455000000+i;self.u.reg_write(r,qvals[r])
  self.u.reg_write(UC_ARM64_REG_SP,self.stack);self.u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20);self.u.reg_write(UC_ARM64_REG_NZCV,0x50000000)
  for offset,value in [(0x48,self.child),(0x40,self.canvas),(0x38,self.box),(0x248,self.fonts),(0x200,self.fonts),(0x218,0x1234)]:self.put(self.stack+offset,'<Q',value)
  self.u.emu_start(self.symbols[name],self.end,count=100000)
  for r,v in vals.items():
   expected=0x1234 if not yes and name=='iq4_delay_tool_label_wrapper_107' and r==UC_ARM64_REG_X0 else v
   assert self.u.reg_read(r)==expected
  for r,v in qvals.items():assert self.u.reg_read(r)==v
  assert self.u.reg_read(UC_ARM64_REG_SP)==self.stack and self.u.reg_read(UC_ARM64_REG_NZCV)==0x50000000
  assert self.u.reg_read(UC_ARM64_REG_PC)==continues[int(yes)]
  return {'wrapper':name,'overlay':yes,'all_gprs_simd_nzcv_sp_preserved':True}

def build(out):
 zig=ROOT/'build/dependencies/zig-local/zig';ui=out/'tool.o';wrapper=out/'wrappers.o'
 subprocess.run([str(zig),'c++','-target','aarch64-linux-gnu.2.28','-std=c++17','-O2','-g0','-ffreestanding','-fno-stack-protector','-mno-outline-atomics','-fexceptions','-fno-rtti','-fPIC','-ffunction-sections','-fdata-sections','-fno-omit-frame-pointer','-fno-optimize-sibling-calls','-Wall','-Wextra','-Werror','-c',str(ROOT/'tools/firmware/delay_capture_98/tool_ui_107.cpp'),'-o',str(ui)],check=True)
 subprocess.run([str(zig),'cc','-target','aarch64-linux-gnu.2.28','-c',str(ROOT/'tools/firmware/delay_capture_98/tool_ui_wrappers_107.S'),'-o',str(wrapper)],check=True)
 contract=json.loads((Path(__file__).with_name('NATIVE_UI_CONTRACT.json')).read_text())
 asm='.text\n'+''.join('.global '+n+'\n'+n+':\n ret\n' for n in ['iq4_native_self_read_01','iq4_delay_countdown_107','memcmp','__gxx_personality_v0','__cxa_begin_catch','__cxa_end_catch'])
 asm+=''.join('.global '+a['symbol']+'\n.set '+a['symbol']+','+a['va']+'\n' for a in contract['aliases'])
 (out/'services.S').write_text(asm);elf=out/'adapter.elf'
 subprocess.run([str(zig),'cc','-target','aarch64-linux-gnu.2.28','-nostdlib','-static',str(ui),str(wrapper),str(out/'services.S'),'-Wl,-e,iq4_delay_tool_draw_wrapper_107','-o',str(elf)],check=True)
 return elf,{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in [ui,wrapper]}
def main():
 cases=[];bridges=[]
 with tempfile.TemporaryDirectory(prefix='iq4-delay-tools107-') as temp:
  binary,hashes=build(Path(temp))
  for kind in [1,2]:
   t=Test(binary,kind);t.construct_tool();observed=[]
   for ms in [3000,2000,1000,0]:
    notice=t.notification(ms);text=t.label_draw() if kind==1 else t.button_draw();observed.append({'notification':notice,'text':text})
   t.current=False;original_text=t.label_draw() if kind==1 else t.button_draw()
   cases.append({'kind':'native Frame Averaging' if kind==1 else 'native Dual EXP','constructor_native_site':hex(0x533c60 if kind==1 else 0x536fac),'subscriptions':t.subscriptions,'observed':observed,'not_current_original_text':original_text})
  for yes in [False,True]:
   for name,helper,continues in [('iq4_delay_tool_draw_wrapper_107','iq4_delay_tool_draw_107',[0x54a63c,0x54a7a0]),('iq4_delay_tool_label_wrapper_107','iq4_delay_tool_label_107',[0x4ad4f0,0x4ad8e0])]:
    t=Test(binary,2);bridges.append(t.bridge(name,helper,continues,yes))
 report={'level':'fresh production ARM in original UI constructors/draw/property-notify/client-event/invalidation control flow','stock_sha256':hashlib.sha256(original.STOCK.data).hexdigest(),'fresh_objects_sha256':hashes,'cases':cases,'bridges':bridges,
         'conclusion':'Both original tool controls keep their exposure properties. Actual-delay snapshots replace only drawn text; the native UInt setter notifies the subscribed UI client, whose original callback plus extension event-tail invalidate the current tool and wake native manager repaint. Cancellation/commit returns original display. No timer or capture write is introduced.',
         'limitations':'Backend ticket/current/thread and graphics services are doubles. OS queue delivery is explicitly simulated between the native notification and subscribed callback. No camera, actual pixels, sensor timing or physical-button acceptance.'}
 Path(__file__).with_name('PRODUCTION_UI_EVIDENCE.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'native_tools':len(cases),'countdown_steps_per_tool':4,'bridge_cases':len(bridges),'objects':hashes},indent=2))
if __name__=='__main__':main()
