"""Verify the original card-publication branches; static only, no camera."""
import hashlib,json,struct
from pathlib import Path
from capstone import Cs,CS_ARCH_ARM64,CS_MODE_ARM
ROOT=Path(__file__).resolve().parents[3]
b=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
assert hashlib.sha256(b).hexdigest()=='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
phoff=struct.unpack_from('<Q',b,32)[0];size,count=struct.unpack_from('<HH',b,54)
ph=[struct.unpack_from('<IIQQQQQQ',b,phoff+i*size) for i in range(count)]
c=Cs(CS_ARCH_ARM64,CS_MODE_ARM)
def get(va,n):
 p=next(p for p in ph if p[0]==1 and p[3]<=va and va+n<=p[3]+p[5])
 return b[p[2]+va-p[3]:p[2]+va-p[3]+n]
checks={0x49681c:('cmp','w0, #2'),0x496820:('b.eq','#0x496854'),
 0x496848:('cmp','w0, #4'),0x49684c:('b.eq','#0x4968e8'),
 0x496888:('bl','#0x498994'),0x4968e8:('nop',''),
 0x4989a4:('mov','w2, #0x100'),0x4989b0:('bl','#0x49752c')}
rows=[]
for va,expected in checks.items():
 code=get(va,4);ins=next(c.disasm(code,va));assert (ins.mnemonic,ins.op_str)==expected
 rows.append(dict(va=hex(va),bytes=code.hex(),instruction=(ins.mnemonic+' '+ins.op_str).strip()))
print(json.dumps(dict(stock_sha256=hashlib.sha256(b).hexdigest(),level='static original AArch64 branch verification',camera_accessed=False,
 conclusion='XQD presence2 reaches JPEG pending256; SD presence4 skips it.',checks=rows,
 emulator_attempt='Unicorn unavailable on this host: process exit132; no emulation result claimed.'),indent=2))
