from pathlib import Path
import argparse,json,struct,hashlib
# Execute original setter/clamp and coordinate mappers. Unlike the earlier
# probe, offsets are read from their real object after native clamping.
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE
from unicorn.arm64_const import *
p=argparse.ArgumentParser();p.add_argument("--original",type=Path,required=True);p.add_argument("--output",type=Path,required=True);args=p.parse_args()
D=args.original.read_bytes();assert hashlib.sha256(D).hexdigest()=='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
def f32(x):return struct.unpack('<f',struct.pack('<f',x))[0]
def pack(x,y):return (x&0xffffffff)|((y&0xffffffff)<<32)
def pair(x):return struct.unpack('<ii',struct.pack('<Q',x))
def run(crop,fixed,width=14204,height=10652,vw=800,vh=480):
 u=Uc(UC_ARCH_ARM64,UC_MODE_ARM);ph=struct.unpack_from('<Q',D,32)[0];sz,num=struct.unpack_from('<HH',D,54)
 for i in range(num):
  p=struct.unpack_from('<II6Q',D,ph+i*sz)
  if p[0]==1:u.mem_map(p[3]&~4095,((p[3]+p[6]+4095)&~4095)-(p[3]&~4095));u.mem_write(p[3],D[p[2]:p[2]+p[5]])
 lv,access,config,vt,stop,stack=0x10000000,0x10010000,0x10020000,0x10030000,0x20000000,0x30000000
 u.mem_map(lv,0x100000);u.mem_map(stop,4096);u.mem_map(stack,0x10000)
 def put(at,fmt,*v):u.mem_write(at,struct.pack(fmt,*v))
 put(lv,'<Q',vt);put(vt+0xb8,'<Q',0x4ab9d8);put(lv+0x108,'<Q',access);put(config+4,'<II',width,height)
 x,y,w,h=crop;scale=max(f32(w/vw),f32(h/vh));full=[int(f32(width/scale)),int(f32(height/scale))];limit=[max(0,full[0]-vw),max(0,full[1]-vh)]
 center=[(vw-full[0])//2 if full[0]<vw else 0,(vh-full[1])//2 if full[1]<vh else 0]
 def rnd(v):return int(v+(-.5 if v<0 else .5))
 wanted=[rnd(f32(f32((vw-f32(w/scale))*.5)-f32(x/scale))-center[0]),rnd(f32(f32((vh-f32(h/scale))*.5)-f32(y/scale))-center[1])]
 put(lv+0x190,'<ff',scale,22.);put(lv+0x120,'<ii',0,0)
 def ret(v=None):
  if v is not None:u.reg_write(UC_ARM64_REG_X0,v)
  u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_X30))
 def hook(_u,pc,_n,_ctx):
  if pc==0x4ab9d8:put(u.reg_read(UC_ARM64_REG_X8),'<Qiiii',0xb73b98,0,0,vw,vh);ret()
  elif pc==0x6b614c:ret(config)
  elif pc==0x457ca4:ret()
 u.hook_add(UC_HOOK_CODE,hook)
 def call(pc,obj,arg=0,extra=0):
  for reg,v in [(UC_ARM64_REG_X0,obj),(UC_ARM64_REG_X1,arg),(UC_ARM64_REG_X2,extra),(UC_ARM64_REG_X3,1),(UC_ARM64_REG_X30,stop),(UC_ARM64_REG_SP,stack+0xff00)]:u.reg_write(reg,v)
  u.emu_start(pc,stop,count=20000);assert u.reg_read(UC_ARM64_REG_PC)==stop;return u.reg_read(UC_ARM64_REG_X0)
 if fixed:call(0x4c4b84,lv+0x110,pack(*limit))
 call(0x4c4a10,lv+0x110,pack(*wanted));actual=pair(call(0x4c4ab4,lv+0x110))
 top=pair(call(0x51f50c,lv,pack(x,y)));bottom=pair(call(0x51f50c,lv,pack(x+w,y+h)))
 if fixed:
  assert tuple(wanted)==actual
  assert abs(top[0]+bottom[0]-vw)<=3 and abs(top[1]+bottom[1]-vh)<=3,(top,bottom)
 else:assert actual==(0,0)
 return dict(crop=crop,scale=scale,limits=limit,desired=wanted,actual=actual,screen_top_left=top,screen_bottom_right=bottom,fixed=fixed)
results=[]
for wh in [(14204,10652),(7102,5326)]:
 for mw,mh in [(438,329),(360,240),(235,156)]:
  w,h=wh;cw=w*mw//534;ch=h*mh//400;x=((w-cw+3)//4)*2;y=((h-ch+3)//4)*2;crop=[x,y,w-2*x,h-2*y]
  for fixed in [False,True]:results.append(run(crop,fixed,*wh))
args.output.write_text(json.dumps(dict(level='host execution of original ARM64 limits/setter/clamp/getter/mappers',camera_accessed=False,results=results),indent=2)+'\n')
for r in results[:6]:print(r)
