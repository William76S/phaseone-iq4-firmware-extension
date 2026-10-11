"""Execute pinned IconButton construction and a linked LV shortcut wrapper.

Requires optional Unicorn. Uses the actual stock constructor prefix and linked
production adapter, with explicit UI/OS boundaries. No camera or LCD renderer.
"""
import struct,json,hashlib,argparse
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE,UC_HOOK_MEM_INVALID
from unicorn.arm64_const import *
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--user',type=Path,required=True)
ap.add_argument('--link-report',type=Path,required=True)
ap.add_argument('--out',type=Path,required=True)
ap.add_argument('--expect-rejected',action='store_true')
args=ap.parse_args()
b=args.user.read_bytes();report=json.loads(args.link_report.read_text())
assert hashlib.sha256(b).hexdigest()==report['candidate_sha256']
phoff=struct.unpack_from('<Q',b,32)[0];phsize,phcount=struct.unpack_from('<HH',b,54)
segs=[struct.unpack_from('<IIQQQQQQ',b,phoff+i*phsize)for i in range(phcount)]
segs=[s for s in segs if s[0]==1]
u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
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
 except Exception:
  print('trace',[hex(x) for x in trace]);fp=u.reg_read(UC_ARM64_REG_X29)
  for i in range(10):
   if not 0x20000000<=fp<0x20100000:break
   print('frame',hex(fp),'return',hex(rq(fp+8)));fp=rq(fp)
  raise
 assert u.reg_read(UC_ARM64_REG_PC)==0x20000000,hex(u.reg_read(UC_ARM64_REG_PC))
 return u.reg_read(UC_ARM64_REG_X0)


# Execute original IconButton creation, stopping before model subscription.
control=alloc(0xd0);resource=alloc(0x100);manager=alloc(0x100);prop=alloc(0x100)
# Intrusive attach/invalidations are separate from type/resource construction.
hooks[0x4ab898]=lambda:ret(0)
hooks[0x4ac144]=lambda:ret(0)
hooks[0x4b78dc]=lambda:u.emu_stop()
for r,v in zip(regs,(control,150,100,resource,manager,0x4e5,0x4e5,prop)):u.reg_write(r,v)
u.reg_write(UC_ARM64_REG_SP,0x200ff000);u.reg_write(UC_ARM64_REG_LR,0x20000000)
u.mem_write(0x200ff000,b"\x01"+b"\x00"*15)
try:u.emu_start(0x4b7548,0x20000000,count=300000)
except Exception:
 print('trace',[hex(x)for x in trace]);raise
assert u.reg_read(UC_ARM64_REG_PC)==0x4b78dc
assert rq(control)==0xb86a10 and rq(rq(control+0xa0))==0xb848f0
assert rq(rq(control+0xa0)+0x80)==resource
# Execute the compiled production adapter against the objects built above.
# LV/manager owner identity is a fixture; icon type and resource are not.
syms=report['own_symbols']
attached=[];icons=[]
def capture_append():
 attached.append([u.reg_read(regs[0]),u.reg_read(regs[1])]);ret(0)
def capture_icon():
 icons.append([u.reg_read(regs[3]),u.reg_read(regs[4])])
 # Continue original ctor, with this one-shot observer disabled for the call.
 # PC is unchanged; Unicorn will execute the current instruction normally.
hooks[0x4adc18]=capture_icon
hooks[0x4d0288]=capture_append
hooks[0x70f12c]=lambda:ret(0) # global event registry absent in isolated process
hooks[0x4e58b8]=lambda:ret(0) # host boundary: native menu tree ownership
hooks[0x4ac6a0]=lambda:ret(0) # host boundary: OS/UI event binding
lv=alloc(0x1400);stack=alloc(0x228)
wq(lv,0xb9a9d8);wq(lv+0xb0,manager);wq(lv+0x380,control);wq(manager,0xb8f358)
wq(stack,0xb8b3f8);wd(stack+0x224,20)
def memcompare():
 a,c,n=[u.reg_read(r)for r in regs[:3]]
 x,y=bytes(u.mem_read(a,n)),bytes(u.mem_read(c,n));ret(0 if x==y else 1)
def memcopy():
 a,c,n=[u.reg_read(r)for r in regs[:3]];u.mem_write(a,bytes(u.mem_read(c,n)));ret(a)
def memset():
 a,c,n=[u.reg_read(r)for r in regs[:3]];u.mem_write(a,bytes([c&255])*n);ret(a)
hooks[4239712]=memcompare;hooks[4236592]=memcopy;hooks[4235680]=memset
wq(0x200ff000+0xb8,lv) # exact LV ctor caller frame slot
run(syms['iq4_pc_quick_append_wrapper_90'],stack,control)
assert attached[0]==[stack,control] # stock append executes first
assert len(attached)==(1 if args.expect_rejected else 2),attached
inserted=[child for parent,child in attached if child!=control]
assert len(inserted)==(0 if args.expect_rejected else 1)
if not args.expect_rejected:
 assert icons==[[resource,1209],[resource,38]],icons
 # Repeat callback must not insert a duplicate control.
 assert [rd(inserted[0]+0x38),rd(inserted[0]+0x3c)]==[150,80]
 run(syms['iq4_pc_quick_append_wrapper_90'],stack,control)
 assert len(attached)==3 and attached[-1]==[stack,control]
result={
 'schema':'iq4_left_shortcut_native_emulation_v1','status':'PASS',
 'user_sha256':hashlib.sha256(b).hexdigest(),
 'script_sha256':hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
 'constructor':'0x4b7548..0x4b78dc, before property subscription',
 'observed_button_vtable':hex(rq(control)),
 'observed_icon_vtable':hex(rq(rq(control+0xa0))),
 'resource_matches_original_argument':rq(rq(control+0xa0)+0x80)==resource,
 'production_append_reached':len(inserted)==1,
 'caller_frame_LV_slot_and_stock_append_first':True,
 'actual_new_control_size':None if not inserted else [rd(inserted[0]+0x38),rd(inserted[0]+0x3c)],
 'old_adapter_rejection_expected':args.expect_rejected,
 'icon_ids_and_original_resource':[[id,r==resource]for r,id in icons],
 'duplicate_insertion_prevented':not args.expect_rejected,
 'camera_accessed':False,'hardware_acceptance':False,
 'boundaries':['heap allocator','memory libc helpers','parent attach',
 'visibility notification','native menu tree ownership','menu notification registry','UI event binding','LV/manager/stack owner fixture'],
 'limitations':'No physical input, LCD raster, native property subscription or device lifecycle validation'
}
args.out.parent.mkdir(parents=True,exist_ok=True)
args.out.write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
