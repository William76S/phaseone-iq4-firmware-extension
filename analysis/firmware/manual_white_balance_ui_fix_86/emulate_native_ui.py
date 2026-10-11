"""Execute selected stock AArch64 UI paths in Unicorn; no device access.

Requires optional `unicorn` in a local research environment. This is a narrow
ABI/branch experiment, not a camera UI renderer. Font assets, allocation and
final raster output are controlled boundaries; the stock dispatch executes.
"""
import sys,struct,json,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/'tools/firmware/manual_white_balance_84'))
from check_ui import load
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE,UC_HOOK_MEM_INVALID
from unicorn.arm64_const import *
b,segs=load();u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
for s in segs:
 lo=s[3]&~4095;end=(s[3]+s[6]+4095)&~4095
 u.mem_map(lo,end-lo);u.mem_write(s[3],b[s[2]:s[2]+s[5]])
u.mem_map(0x10000000,0x200000);u.mem_map(0x20000000,0x100000)
u.reg_write(UC_ARM64_REG_CPACR_EL1,3<<20)
free=0x10000000
regs=[UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2,UC_ARM64_REG_X3,UC_ARM64_REG_X4,UC_ARM64_REG_X5,UC_ARM64_REG_X6,UC_ARM64_REG_X7,UC_ARM64_REG_X8]
def alloc(n):
 global free
 p=free;free+=(n+15)&~15;return p
def wq(p,n):u.mem_write(p,struct.pack('<Q',n))
def wd(p,n):u.mem_write(p,struct.pack('<I',n&0xffffffff))
def rq(p):return struct.unpack('<Q',u.mem_read(p,8))[0]
def rd(p):return struct.unpack('<I',u.mem_read(p,4))[0]
def ret(n=None):
 if n is not None:u.reg_write(UC_ARM64_REG_X0,n)
 u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_LR))
hooks={0x409e60:lambda:ret(alloc(u.reg_read(UC_ARM64_REG_X0)))}
trace=[]
def code(u,p,n,data):
 trace.append(p)
 if len(trace)>40:trace.pop(0)
 if p in hooks:hooks[p]()
 elif p<0x401000:raise RuntimeError('unmocked runtime '+hex(p))
u.hook_add(UC_HOOK_CODE,code)
def run(pc,*args,x8=0):
 for r,v in zip(regs,args):u.reg_write(r,v)
 u.reg_write(UC_ARM64_REG_X8,x8);u.reg_write(UC_ARM64_REG_SP,0x200ff000);u.reg_write(UC_ARM64_REG_LR,0x20000000)
 try:u.emu_start(pc,0x20000000,count=300000)
 except Exception as e: print('trace',[hex(x) for x in trace]);raise
 assert u.reg_read(UC_ARM64_REG_PC)==0x20000000,hex(u.reg_read(UC_ARM64_REG_PC))
 return u.reg_read(UC_ARM64_REG_X0)

# No actual font is loaded: verify native font selection and its draw gate.
font_source=alloc(0x3600);font_set=alloc(0x80);font_face=alloc(0x80)
wq(font_source+0x3540,font_set);wq(font_set+0x18,font_face)
hooks[0x74654c]=lambda:ret(0)  # native diagnostic sink only
assert run(0x6b99b4,font_source,0)==0
assert run(0x6b99b4,font_source,5)==font_face
label=alloc(0xa8);value=alloc(32);u.mem_write(value,b'5000 K\0')
run(0x4ad164,label,556,100,font_source,1,1)
assert rd(label+0x9c)==0
run(0x457b10,label,value)
reached=[]
def draw_gate():
    reached.append('font-and-text-accepted')
    # Stop before glyph metrics/rasterization, through the normal epilogue.
    u.reg_write(UC_ARM64_REG_PC,0x4ad8e0)
hooks[0x4ad504]=draw_gate
rect=alloc(32);result=alloc(32)
run(0x4ad450,label,0,rect,0,x8=result)
assert not reached
run(0x457b58,label,5)
run(0x4ad450,label,0,rect,0,x8=result)
assert reached==['font-and-text-accepted']

# Execute the stock touch observer, not a replica of its tag interpretation.
stepper=alloc(0xe8);table=alloc(0x200);event=alloc(16)
wq(stepper,table);wd(event,1)
up=0x100f0000;down=up+4;calls=[]
wq(table+0x158,up);wq(table+0x160,down)
def capture(direction):
    calls.append([direction,u.reg_read(UC_ARM64_REG_X0)==stepper,
                  u.reg_read(UC_ARM64_REG_X1)])
    ret(0)
hooks[up]=lambda:capture('up');hooks[down]=lambda:capture('down')
for tag in (1,2,0,3):run(0x4d2ce4,stepper,0,event,tag)
assert calls==[['down',True,1],['up',True,1]]

# Original CommonDialog short-key dispatch independently confirms key 0.
dialog=alloc(0x220);dt=alloc(0x240);wq(dialog,dt)
back=up+8;close_all=up+12;keys=[]
wq(dt+0x1c0,back);wq(dt+0x1c8,close_all)
def key_capture(name):keys.append(name);ret(0)
hooks[back]=lambda:key_capture('back');hooks[close_all]=lambda:key_capture('close-all')
for key in range(4):assert run(0x4fa70c,dialog,key,event)==1
assert keys==['back','close-all']
print(json.dumps({
    'level':'host emulation of original AArch64 instructions',
    'camera_accessed':False,'hardware_acceptance':False,
    'stock_sha256':hashlib.sha256(b).hexdigest(),
    'script_sha256':hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
    'font_lookup':{'default_0':'NULL','selected_5':'font set entry +0x18'},
    'text_draw_gate':{'default_font':'skipped','font_5':'reached glyph stage'},
    'native_touch_callbacks':calls,
    'native_short_key_dispatch':{'0':'back','1':'ignored','2':'close all','3':'ignored'},
    'boundaries':['allocator','logging sink','font asset pointers',
                  'glyph rasterizer not executed','extension callback capture'],
    'status':'PASS'
},indent=2))
