#!/usr/bin/env python3
"""Execute exact stock delay expiry and Timer.Stop; hardware/OS are doubles."""
from pathlib import Path
import importlib.util,json,struct
ROOT=Path(__file__).resolve().parents[3]
spec=importlib.util.spec_from_file_location('native96',ROOT/'analysis/firmware/low_latency_preparation_96/inspect_native.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
image=m.Image(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin')
manifest=json.loads((Path(__file__).with_name('native_ranges.json')).read_text())
for w in manifest['windows']:
 assert image.span(int(w['va'],16),w['bytes']).hex()==w['prebytes']
assert image.span(0x8f7e10,4).hex()=='ce76f897'
assert image.span(0x8f8460,4).hex()=='e04740f9'
assert image.span(0x8f7de4,4).hex()==next(h['oldhex'] for h in manifest['hooks'] if h['va']=='0x8f7de4')
# Native timer starts in1, moves2 when expired, resets0 before notification.
assert image.span(0x715e80,4)==struct.pack('<I',0xb900e801)
assert image.span(0x715f24,4)==struct.pack('<I',0xb900e81f)
em=m.Emulator(image);owner=m.OBJECTS;settings=owner+0x10000;db=owner+0x20000;vtable=owner+0x22000;set_service=m.OBJECTS+0x23000
em.allowed=[(0x8f8460,0x8f8560)]
em.put(m.STACK+0x88,'<Q',owner);em.put(owner+0x608,'<Q',settings);em.put(owner+0x3a8,'<Q',db);em.put(db,'<Q',vtable);em.put(vtable+0x48,'<Q',set_service)
calls=[]
def capture():calls.append('DbDoCapture=true');em.ret()
def uint_set():calls.append('TimeToCapture='+str(em.u.reg_read(m.UC_ARM64_REG_X1)));em.ret()
def timer_start():calls.append('native Timer.Start');em.ret()
em.stubs={set_service:capture,0x4175a8:uint_set,0x715948:timer_start,0x414b28:lambda:em.ret(30000)}
# A RemoteCapture release is not read by this native tick. Thus merely setting
# the human shutter Bool false cannot cancel either full delay or last expiry.
rows=[]
for remaining in (30000,1000,10):
 calls.clear();em.put(owner+0x5e0,'<I',remaining);em.run(0x8f8460,end=0x8f6658)
 assert ('DbDoCapture=true' in calls)==(remaining==1000)
 rows.append({'remaining_ms':remaining,'original_calls':calls[:]})
# The <=1000 initial route is separate: it requests one capture directly,
# leaves remaining equal to configured and never arms the display sentinel.
# Therefore a canceled ticket cannot simply becomeIdle and admit old ticks.
em.allowed=[(0x8f7dd4,0x8f7e5c)]
direct=[]
for configured in (0,1000):
 calls.clear();em.stubs[0x414b28]=lambda:em.ret(configured)
 em.stubs[0x6b4448]=lambda:em.ret()
 em.run(0x8f7dd4,end=0x8f80ec)
 assert calls==['DbDoCapture=true'] and em.get(owner+0x5e0,'<I')==configured
 direct.append({'configured_ms':configured,'remaining_ms':configured,'capture_requests':1,'timer_starts':0,'display_sentinel_created':False})
# Execute original Stop public wrapper and queue-removal worker. Only OS timer
# service acquisition, mutexes and list operation are substituted.
stop=m.Emulator(image);timer=m.OBJECTS;service=m.OBJECTS+0x10000;removed=[]
stop.allowed=[(0x715974,0x715998),(0x716268,0x7162dc)]
stop.put(timer+0xe8,'<I',1)
stop.stubs={0x6bea20:lambda:stop.ret(service),0x6becb8:lambda:stop.ret(),0x6bed04:lambda:stop.ret()}
def remove():
 assert stop.u.reg_read(m.UC_ARM64_REG_X0)==service+0x1d0
 assert stop.u.reg_read(m.UC_ARM64_REG_X1)==timer+0xb8
 removed.append('native timer queue removal');stop.ret()
stop.stubs[0x716404]=remove
stop.run(0x715974,timer);assert stop.get(timer+0xe8,'<I')==0 and len(removed)==1
out={'level':'static original AArch64 execution with OS doubles','original_sha256':m.IQ4_SHA,'camera_accessed':False,'hardware_acceptance':False,'verified_windows':len(manifest['windows']),'original_timer_cases':rows,'direct_initial_cases':direct,'original_stop':{'timer_state':0,'queue_removals':len(removed)},'limitation':'No device timing, sensor exposure, genuine OS thread or physical button tested.'}
print(json.dumps(out,indent=2))
