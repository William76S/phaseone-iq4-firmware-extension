#!/usr/bin/env python3
"""Assemble and execute the cancellation bridge under full caller clobbers."""
from pathlib import Path
import importlib.util,subprocess,tempfile,json,struct
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE
import unicorn.arm64_const as r
HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('bridge',HERE/'../low_latency_preparation_96/test_shutdown_wrappers.py')
b=importlib.util.module_from_spec(spec);spec.loader.exec_module(b)
def check(code,entries,services,consume):
 u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
 for p in (b.CODE,b.SERVICES,b.STACK-0x8000):u.mem_map(p,0x10000)
 u.mem_write(b.CODE,code);u.reg_write(r.UC_ARM64_REG_CPACR_EL1,3<<20)
 initial={getattr(r,'UC_ARM64_REG_X%d'%i):0x12340000+i for i in range(31)}
 initial.update({getattr(r,'UC_ARM64_REG_Q%d'%i):(0x123456789abcdef0<<64)+i for i in range(8)})
 initial[r.UC_ARM64_REG_NZCV]=0xa0000000
 for reg,value in initial.items():u.reg_write(reg,value)
 u.reg_write(r.UC_ARM64_REG_SP,b.STACK);owner=0x76543000
 frame=bytearray(range(256));struct.pack_into('<Q',frame,0x88,owner);u.mem_write(b.STACK,bytes(frame));seen=[]
 def service(_u,pc,_size,_user):
  name=services.get(pc)
  if name is None:return
  seen.append(name);assert u.reg_read(r.UC_ARM64_REG_SP)%16==0
  if name=='iq4_delay_tick_gate_105':
   assert u.reg_read(r.UC_ARM64_REG_X0)==owner
   for i in range(19):u.reg_write(getattr(r,'UC_ARM64_REG_X%d'%i),0xbad000+i)
   for i in range(8):u.reg_write(getattr(r,'UC_ARM64_REG_Q%d'%i),0xbad000+i)
   u.reg_write(r.UC_ARM64_REG_NZCV,0x50000000);u.reg_write(r.UC_ARM64_REG_X0,consume)
   u.reg_write(r.UC_ARM64_REG_PC,u.reg_read(r.UC_ARM64_REG_X30));return
  assert name==('iq4_delay_native_event_continue_105' if consume else 'iq4_delay_native_tick_continue_105')
  for reg,value in initial.items():
   expected=owner if reg==r.UC_ARM64_REG_X0 and not consume else value
   assert u.reg_read(reg)==expected,(reg,u.reg_read(reg),expected)
  assert u.reg_read(r.UC_ARM64_REG_SP)==b.STACK and bytes(u.mem_read(b.STACK,256))==frame
  u.emu_stop()
 u.hook_add(UC_HOOK_CODE,service);u.emu_start(entries['iq4_delay_tick_wrapper_105'],b.CODE+len(code),count=150)
 assert len(seen)==2
def start_check(code,entries,services):
 u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
 for p in (b.CODE,b.SERVICES,b.STACK-0x8000):u.mem_map(p,0x10000)
 u.mem_write(b.CODE,code);u.reg_write(r.UC_ARM64_REG_SP,b.STACK)
 u.reg_write(r.UC_ARM64_REG_X0,0x12345000);u.reg_write(r.UC_ARM64_REG_X30,0x65432100)
 u.mem_write(b.STACK+0x88,struct.pack('<Q',0x76543000));seen=[]
 def service(_u,pc,_size,_user):
  name=services.get(pc)
  if name is None:return
  seen.append(name);assert name=='iq4_delay_capture_start_105'
  assert u.reg_read(r.UC_ARM64_REG_X0)==0x12345000 and u.reg_read(r.UC_ARM64_REG_X1)==0x76543000
  assert u.reg_read(r.UC_ARM64_REG_SP)==b.STACK and u.reg_read(r.UC_ARM64_REG_X30)==0x65432100
  u.emu_stop()
 u.hook_add(UC_HOOK_CODE,service);u.emu_start(entries['iq4_delay_start_wrapper_105'],b.CODE+len(code),count=30)
 assert len(seen)==1
def threshold_check(code,entries,services):
 for ms in (0,1,999,1000,2000,30000,0xffffffff):
  u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
  for p in (b.CODE,b.SERVICES,b.STACK-0x8000):u.mem_map(p,0x10000)
  u.mem_write(b.CODE,code);u.reg_write(r.UC_ARM64_REG_SP,b.STACK)
  initial={getattr(r,'UC_ARM64_REG_X%d'%i):0x12340000+i for i in range(31)}
  initial[r.UC_ARM64_REG_X0]=ms
  for reg,value in initial.items():u.reg_write(reg,value)
  seen=[]
  def service(_u,pc,_size,_user):
   name=services.get(pc)
   if name is None:return
   assert name=='iq4_delay_native_threshold_continue_121';seen.append(name)
   for reg,value in initial.items():assert u.reg_read(reg)==value
   assert u.reg_read(r.UC_ARM64_REG_SP)==b.STACK
   nzcv=u.reg_read(r.UC_ARM64_REG_NZCV)
   # The unchanged native B.LS goes direct exactly below 1000ms.
   goes_direct=not bool(nzcv&(1<<29)) or bool(nzcv&(1<<30))
   assert goes_direct==(ms<1000),(ms,hex(nzcv))
   u.emu_stop()
  u.hook_add(UC_HOOK_CODE,service)
  u.emu_start(entries['iq4_delay_threshold_wrapper_121'],b.CODE+len(code),count=10)
  assert len(seen)==1
with tempfile.TemporaryDirectory(prefix='iq4-delay-cancel-') as d:
 obj=Path(d)/'wrappers.o';subprocess.run(['clang','-target','aarch64-linux-gnu','-c',str(HERE/'cancel_wrappers.S'),'-o',str(obj)],check=True)
 code,entries,services=b.object_code(obj)
 for result in (0,1):check(code,entries,services,result)
 start_check(code,entries,services)
 threshold_check(code,entries,services)
print('delay_cancel105 ARM bridge: original frame, resume/skip, X0-X30, Q0-Q7 and NZCV preserved PASS')
