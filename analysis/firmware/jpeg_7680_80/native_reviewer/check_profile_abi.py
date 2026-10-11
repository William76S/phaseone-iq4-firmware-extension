#!/usr/bin/env python3
"""Read-only AArch64 forwarding audit; no target execution or device access."""
import argparse, hashlib, json, struct
from pathlib import Path
import capstone
from capstone.arm64_const import ARM64_OP_REG, ARM64_OP_IMM, ARM64_OP_MEM

NAMES = {
 "iq4_jpeg8k_decode_profile_80": (0x9227b0, 18, True),
 "iq4_jpeg8k_process_profile_80": (0x919d58, 9, False),
 "iq4_jpeg8k_cache_profile_80": (0x966350, 6, False),
}
def sha(data): return hashlib.sha256(data).hexdigest()
def symbols(data):
 shoff=struct.unpack_from("<Q",data,40)[0]
 shsize,shnum=struct.unpack_from("<HH",data,58)
 sections=[struct.unpack_from("<IIQQQQIIQQ",data,shoff+i*shsize) for i in range(shnum)]
 result={}
 for section in sections:
  if section[1]!=2:continue
  strings=sections[section[6]]
  names=data[strings[4]:strings[4]+strings[5]]
  for pos in range(section[4],section[4]+section[5],section[9]):
   name,info,other,idx,value,size=struct.unpack_from("<IBBHQQ",data,pos)
   end=names.find(b"\0",name);label=names[name:end].decode()
   if label in NAMES:
    sec=sections[idx];offset=sec[4]+value-sec[3]
    result[label]=(value,data[offset:offset+size])
 return result

def va_bytes(data,va,size):
 phoff=struct.unpack_from("<Q",data,32)[0]
 phsize,phnum=struct.unpack_from("<HH",data,54)
 for i in range(phnum):
  kind,flags,off,base,phys,filesz,memsz,align=struct.unpack_from("<IIQQQQQQ",data,phoff+i*phsize)
  if kind==1 and base<=va and va+size<=base+filesz:return data[off+va-base:off+va-base+size]
 raise AssertionError("unmapped linked function")

def z32(value):
 if isinstance(value,int):return value&0xffffffff
 if isinstance(value,tuple) and value[0]=="low32":return value
 return ("low32",value)

def audit(name,address,code):
 target,count,sret=NAMES[name]
 registers={"x"+str(i):("arg",i) for i in range(8)}
 if sret:registers["x8"]=("sret",96)
 registers["sp"]=("stack",0)
 memory={8*(i-8):("arg",i) for i in range(8,count)}
 cs=capstone.Cs(capstone.CS_ARCH_ARM64,capstone.CS_MODE_LITTLE_ENDIAN);cs.detail=True
 def key(reg):
  label=cs.reg_name(reg)
  return "x"+label[1:] if label.startswith("w") else label
 def get(reg):
  value=registers.get(key(reg),("unknown",key(reg)))
  return z32(value) if cs.reg_name(reg).startswith("w") else value
 def put(reg,value):registers[key(reg)]=z32(value) if cs.reg_name(reg).startswith("w") else value
 def operand(op):
  if op.type==ARM64_OP_REG:return get(op.reg)
  if op.type==ARM64_OP_IMM:return op.imm
  return ("unknown","operand")
 def at(op):
  base=get(op.mem.base)
  if not isinstance(base,tuple) or base[0]!="stack" or op.mem.index:return None
  return base[1]+op.mem.disp
 def clobber():
  for i in range(19):registers["x"+str(i)]=("unknown","caller-saved")
 for insn in cs.disasm(code,address):
  ops=insn.operands;m=insn.mnemonic
  if m=="blr":
   destination=operand(ops[0])
   if destination==target:
    checks=[]
    for i in range(min(count,8)):
     actual=registers["x"+str(i)];expected=("arg",i)
     if name.endswith("cache_profile_80") and i==1:expected=z32(expected)
     assert actual==expected,(name,"register",i,actual,expected)
     checks.append({"register":("w1" if name.endswith("cache_profile_80") and i==1 else "x"+str(i)),"input_argument":i})
    sp=registers["sp"];assert sp[0]=="stack" and sp[1]%16==0
    for i in range(8,count):
     slot=sp[1]+8*(i-8);assert memory.get(slot)==("arg",i),(name,"stack",i,memory.get(slot))
     checks.append({"outgoing_stack_offset":8*(i-8),"input_argument":i})
    if sret:assert registers["x8"]==("sret",96),(name,"sret",registers["x8"])
    return {"result":"PASS","function_va":hex(address),"function_bytes":len(code),"function_sha256":sha(code),
      "native_call_va":hex(insn.address),"native_target":hex(target),"argument_count":count,
      "register_arguments":min(count,8),"stack_bytes":max(0,count-8)*8,
      "entry_x8_forwarded":sret,"indirect_result_bytes":96 if sret else 0,"checks":checks}
   clobber();continue
  if m=="bl":clobber();continue
  if m in ("mov","movz") and len(ops)==2:
   put(ops[0].reg,operand(ops[1]));continue
  if m=="movk":
   value=get(ops[0].reg);shift=ops[1].shift.value
   assert isinstance(value,int)
   put(ops[0].reg,(value&~(0xffff<<shift))|(ops[1].imm<<shift));continue
  if m in ("add","sub") and len(ops)==3:
   a=operand(ops[1]);b=operand(ops[2]);sign=1 if m=="add" else -1
   if isinstance(a,tuple) and a[0]=="stack" and isinstance(b,int):put(ops[0].reg,("stack",a[1]+sign*b))
   else:put(ops[0].reg,("unknown",m))
   continue
  if m in ("stp","ldp") and ops[-1].type==ARM64_OP_MEM:
   offset=at(ops[-1]);width=4 if cs.reg_name(ops[0].reg).startswith("w") else 8
   if offset is not None:
    if m=="stp":memory[offset]=get(ops[0].reg);memory[offset+width]=get(ops[1].reg)
    else:put(ops[0].reg,memory.get(offset,("unknown","memory")));put(ops[1].reg,memory.get(offset+width,("unknown","memory")))
   elif m=="ldp":put(ops[0].reg,("unknown","memory"));put(ops[1].reg,("unknown","memory"))
   continue
  if m in ("str","ldr") and ops[-1].type==ARM64_OP_MEM:
   offset=at(ops[-1])
   if m=="str" and offset is not None:memory[offset]=get(ops[0].reg)
   elif m=="ldr":put(ops[0].reg,memory.get(offset,("unknown","memory")))
   continue
  # Timing guards do not carry input arguments. Conservatively invalidate every
  # other explicit write; BL calls invalidate all caller-saved registers above.
  for reg in insn.regs_access()[1]:
   label=key(reg)
   if label in registers:put(reg,("unknown",m))
 raise AssertionError("no exact native call found: "+name)

def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument("--root",type=Path,default=Path.cwd())
 parser.add_argument("--object",type=Path,required=True)
 parser.add_argument("--linked-user",type=Path)
 parser.add_argument("--link-report",type=Path)
 parser.add_argument("--compile-record",type=Path)
 parser.add_argument("--output",type=Path,required=True)
 args=parser.parse_args();root=args.root.resolve()
 def identity(p):
  return {"path":p.resolve().relative_to(root).as_posix(),"bytes":p.stat().st_size,"sha256":sha(p.read_bytes())}
 receipt=json.loads(args.object.with_name("BUILD_RECEIPT.json").read_text())
 assert receipt["object"]["sha256"]==sha(args.object.read_bytes())
 for item in receipt["inputs"]:assert identity(root/item["path"])==item,"source changed after isolated compile"
 funcs=symbols(args.object.read_bytes());assert set(funcs)==set(NAMES)
 result={"schema":"iq4_jpeg8k_profile_forwarding_abi_v1","result":"PASS","host_only":True,"target_executed":False,
  "camera_tested":False,"stage_performance_measured":False,"capstone_version":capstone.__version__,
  "method":"static argument provenance through common forwarding block; conservative caller-saved invalidation; native code is not executed",
  "scope":"exact three compiled profile wrappers; timing guards and device lifecycle require their separate tests",
  "inputs":receipt["inputs"],"compiler":receipt["compiler"],"object":identity(args.object),
  "object_functions":{name:audit(name,*funcs[name]) for name in NAMES}}
 if args.linked_user:
  assert args.link_report and args.compile_record
  link=json.loads(args.link_report.read_text());raw=args.linked_user.read_bytes()
  assert sha(raw)==link["candidate_sha256"]
  records=json.loads(args.compile_record.read_text())["objects"]
  obj=next(x["object"] for x in records if x["id"]==169)
  assert obj["sha256"]==result["object"]["sha256"],"production object differs from isolated recipe compile"
  assert identity(root/obj["path"])==obj
  result["linked_user"]=identity(args.linked_user);result["link_report"]=identity(args.link_report)
  result["production_compile_record"]=identity(args.compile_record)
  result["linked_functions"]={}
  for name in NAMES:
   va=link["own_symbols"][name];code=va_bytes(raw,va,len(funcs[name][1]))
   result["linked_functions"][name]=audit(name,va,code)
 result["audit_script"]=identity(Path(__file__))
 args.output.write_text(json.dumps(result,indent=2)+"\n")
 print(json.dumps({"result":result["result"],"object_wrappers":len(result["object_functions"]),"linked_wrappers":len(result.get("linked_functions",{})),"production_object_matches":bool(args.linked_user)}))

if __name__=="__main__":main()
