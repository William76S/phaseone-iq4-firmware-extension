#!/usr/bin/env python3
"""Read-only original ARM routing proof; no firmware or camera is modified."""
from pathlib import Path
import hashlib, importlib.util, json, struct
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *
ROOT=Path(__file__).resolve().parents[3]
HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('native96', ROOT/'analysis/firmware/low_latency_preparation_96/inspect_native.py')
native=importlib.util.module_from_spec(spec);spec.loader.exec_module(native)
stock=native.Image(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin')
class Machine:
 def __init__(self, modes, available, flags):
  self.u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
  pages=sorted({p for s in stock.loads for p in range(s[3]&~4095,(s[3]+s[6]+4095)&~4095,4096)})
  first=last=pages[0]
  for p in pages[1:]+[pages[-1]+8192]:
   if p!=last+4096:self.u.mem_map(first,last+4096-first);first=p
   last=p
  for s in stock.loads:self.u.mem_write(s[3],stock.data[s[2]:s[2]+s[5]])
  self.u.mem_map(0x10000000,0x20000);self.u.mem_map(0x200000,0x10000)
  self.manager=0x10000000;self.table=0x10000100;self.pool=0x10002000;self.node=0x10003000;self.entry=0x10004000
  self.groups=[0x10005000+i*0x2000 for i in range(len(modes))]
  self.ifm=0x1000b000;self.catalog=0x1000d000;self.record=0x1000e000;self.end=0x20ff00;self.stack=0x208000
  self.modes=modes;self.available=available;self.refs=[];self.dispatched=[];self.completed=[];self.popped=0;self.queued=True
  self.put(self.manager+8,'I',len(modes));self.put(self.manager+0x10,'Q',self.table);self.put(self.manager+0x38,'Q',self.pool)
  self.put(self.manager+0x18,'Q',0x1000f000);self.put(self.entry+8,'Q',self.node)
  self.put(self.pool+0x320,'Q',self.ifm);self.put(self.node+0xd8,'I',3)
  self.put(self.ifm+0xfa8,'Q',self.catalog);self.put(self.catalog+0x1b8,'I',64)
  self.put(self.catalog+0x1b0,'Q',self.record-0x100);self.put(self.record-0x100,'Q',self.record-3*40)
  for i,g in enumerate(self.groups):self.put(self.table+i*8,'Q',g);self.put(g+0x13f3,'B',flags[i]);self.put(g+0x13f2,'B',flags[i] in (2,4))
  self.u.hook_add(UC_HOOK_CODE,self.hook)
 def put(self,p,f,v):self.u.mem_write(p,struct.pack('<'+f,v))
 def get(self,p,f):return struct.unpack('<'+f,self.u.mem_read(p,struct.calcsize('<'+f)))[0]
 def ret(self,v=0):self.u.reg_write(UC_ARM64_REG_X0,v);self.u.reg_write(UC_ARM64_REG_PC,self.u.reg_read(UC_ARM64_REG_LR))
 def hook(self,u,pc,size,user):
  a=[u.reg_read(r) for r in [UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2]]
  if pc==self.end:u.emu_stop();return
  if pc==0x55b500:self.ret(self.modes[self.groups.index(a[0]-8)])
  elif pc==0x41497c:self.ret(self.available[self.groups.index(a[0]-0x468)])
  elif pc==0x8dba54:self.ret(100)
  elif pc==0x6f6ba4:self.ret()
  elif pc==0x8c82c0:self.ret(self.entry if self.queued else 0)
  elif pc==0x495324:self.popped+=1;self.queued=False;self.ret()
  elif pc==0x43ede4:self.dispatched.append([self.groups.index(a[0]-0x988),a[1]]);self.ret()
  elif pc==0x43edb0:self.ret(self.node)
  elif pc==0x8c5cdc:self.refs.append(a[2]) # Execute original call, including IFM byte write.
  elif pc==0x8c5990:self.completed.append(a[:2]);self.ret(1) # Owned queue-completion boundary only.
  elif pc==0x414b28:self.ret(1)
  elif pc in (0x411bc0,0x411bf4,0x487818,0x40c8b4,0x70d364,0x74649c,0x74654c):self.ret()
 def run(self,pc,*args):
  saved={globals()['UC_ARM64_REG_X%d'%n]:0x12340000+n for n in range(19,30)}
  for r,v in saved.items():self.u.reg_write(r,v)
  for i,v in enumerate(args):self.u.reg_write(globals()['UC_ARM64_REG_X%d'%i],v)
  self.u.reg_write(UC_ARM64_REG_SP,self.stack);self.u.reg_write(UC_ARM64_REG_LR,self.end)
  self.u.emu_start(pc,self.end,count=10000)
  assert self.u.reg_read(UC_ARM64_REG_PC)==self.end and self.u.reg_read(UC_ARM64_REG_SP)==self.stack
  for r,v in saved.items():assert self.u.reg_read(r)==v
  return self.u.reg_read(UC_ARM64_REG_X0)
 def pending(self):return [self.get(g+0x13f0,'B') for g in self.groups]

def main():
 rows=[]
 # Host available, required XQD not ready: initial refs lacks card bit, but XQD remains owed.
 m=Machine([1,1],[1,0],[8,2]);m.run(0x8dc478,m.manager)
 assert m.refs==[8] and m.pending()==[1,1] and len(m.dispatched)==1 and not m.completed
 assert m.run(0x496df4,m.ifm,3)==8
 m.available[1]=1;m.run(0x8db71c,m.manager,1)
 assert m.refs==[8] and m.dispatched[-1]==[1,m.node]
 m.run(0x8dbf58,m.manager,1,1)
 assert m.get(m.record+0xe,'B')==10 and m.pending()==[1,0] and not m.completed
 assert m.run(0x496df4,m.ifm,3)==10
 m.run(0x8dbf58,m.manager,0,1)
 assert m.completed==[[m.pool,m.node]] and m.popped==1
 rows.append({'case':'host plus required slow XQD','initial_refs':8,'card_flags_initially_zero':True,'late_card_dispatch_without_second_refs':True,'native_IFM_flags_after_card_success':10,'completion_waits_for_all_destinations':True})
 # Optional XQD absent, no host: first route returns no destination but retains queue; later route adds card.
 m=Machine([2],[0],[2]);m.run(0x8dc478,m.manager)
 assert m.refs==[0] and m.queued and not m.completed and not m.get(m.manager+0x48,'Q')
 m.available[0]=1;m.run(0x8dc478,m.manager)
 assert m.refs==[0,2] and m.dispatched==[[0,m.node]]
 m.run(0x8dbf58,m.manager,0,1);assert m.completed==[[m.pool,m.node]]
 rows.append({'case':'optional absent XQD then ready','refs_sequence':[0,2],'same_node_rerouted':True,'initial_zero_is_not_final':True})
 # Real cardless host route completes independently of optional absent cards.
 m=Machine([1,2,2],[1,0,0],[8,2,4]);m.run(0x8dc478,m.manager)
 assert m.refs==[8] and m.pending()==[1,0,0] and not m.completed
 assert m.run(0x496df4,m.ifm,3)==8
 assert m.run(0x496df4,m.ifm,64)==0 and m.run(0x496df4,m.ifm,0xffffffff)==0
 m.run(0x8dbf58,m.manager,0,1);assert m.completed==[[m.pool,m.node]]
 rows.append({'case':'cardless host-only successful route','initial_refs':8,'completion_site':'0x8dc1a4','completion_after_host_success':True,'native_final_flags_query':8,'invalid_index_also_returns_zero_requires_prevalidation':True})
 # All destination modes Off: special completion branch, not delayed-ready case.
 m=Machine([0,0],[0,0],[2,4]);m.run(0x8dc478,m.manager)
 assert m.refs==[0] and m.completed==[[m.pool,m.node]] and m.popped==1
 rows.append({'case':'all destination modes Off','initial_refs':0,'completion_site':'0x8dc6a4','queue_released':True})
 windows=[]
 for name,va,n in [('initial_route',0x8dc478,0x294),('late_ready_route',0x8db860,0x180),('native_initial_refs',0x496668,0x8c),('native_late_flags_or',0x4967c0,0x40),('normal_complete_guard',0x8dc13c,0x78),('normal_complete_call',0x8dc17c,48),('disabled_complete_call',0x8dc67c,48),('pool_complete',0x8c5990,136),('native_final_flags_query',0x496df4,0x9c),('catalog_flags_getter',0x4879d8,0x2c),('catalog_record_index',0x48f4f0,0x34)]:
  windows.append({'name':name,'va':hex(va),'bytes':n,'sha256':hashlib.sha256(stock.span(va,n)).hexdigest()})
 report={'level':'offline exact original ARM emulation with explicit external service doubles','camera_accessed':False,'production_modified':False,'stock_sha256':hashlib.sha256(stock.data).hexdigest(),'checker_sha256':hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),'cases':rows,'windows':windows,'hooks':[{'callsite':'0x8dc1a4','before':'fba5ff97'},{'callsite':'0x8dc6a4','before':'bba4ff97'}],'abi':'x0=ImagePool, x1=ImageNode; original target 0x8c5990; native w0 queue-push result is not consumed by either caller','service_doubles':['mode/availability/capacity DTO getters','queue peek/pop and event dispatch','IFM mutex only; record lookup/index/getter execute','logger and native counters','8c5990 completion boundary; original body statically inspected'],'limits':'Not device validation, not timing, no native storage file writes. Original initial route, readiness requeue, completion guard and IFM flag writes execute.'}
 (HERE/'NATIVE_ROUTE_FINALITY.json').write_text(json.dumps(report,indent=2)+'\n')
 print('PASS: 4 original ARM route cases; zero card refs are provisional; final completion boundaries verified')
if __name__=='__main__':main()
