"""Read-only original AArch64 verification: pending is not a JPEG wake event."""
from pathlib import Path
import hashlib,json,struct
from capstone import Cs,CS_ARCH_ARM64,CS_MODE_ARM
root=Path(__file__).resolve().parents[3]
b=(root/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
sha=hashlib.sha256(b).hexdigest()
assert sha=='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
phoff=struct.unpack_from('<Q',b,32)[0];sz,num=struct.unpack_from('<HH',b,54)
ph=[struct.unpack_from('<IIQQQQQQ',b,phoff+i*sz) for i in range(num)]
def get(va,n):
 p=next(p for p in ph if p[0]==1 and p[3]<=va and va+n<=p[3]+p[5])
 return b[p[2]+va-p[3]:p[2]+va-p[3]+n]
c=Cs(CS_ARCH_ARM64,CS_MODE_ARM)
checks={
 0x496888:('bl','#0x498994'),0x496890:('add','x0, x0, #0x778'),
 0x496898:('bl','#0x40c8b4'),0x40c920:('add','x0, x0, #8'),
 0x40c924:('bl','#0x70f2f8'),0x8e0b3c:('add','x0, x0, #0x780'),
 0x8e0b50:('bl','#0x710524'),0x8e0c68:('b.ne','#0x8e0d14'),
 0x8e0ce0:('mov','w1, #0x258'),0x8e0ce4:('bl','#0x715948'),
 0x8e0eac:('bl','#0x8e2600'),0x8e2614:('mov','w1, #0x100'),
 0x4878ec:('and','w0, w0, #0x10'),0x487910:('and','w0, w1, w0')}
rows=[]
for va,expected in checks.items():
 code=get(va,4);i=next(c.disasm(code,va));assert(i.mnemonic,i.op_str)==expected
 rows.append(dict(va=hex(va),bytes=code.hex(),instruction=(i.mnemonic+' '+i.op_str).strip()))
print(json.dumps(dict(level='static',camera_accessed=False,stock_sha256=sha,checks=rows,
 conclusion='Original XQD completion sets pending256, then notifies IFM+778. Its event at IFM+780 wakes JPEG task, which arms 600ms timer. Pending256 alone does not send that wake notification.',
 limitation='No device execution or complete firmware emulation; the existing SD identity admission still requires device confirmation.'),indent=2))
