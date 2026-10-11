from pathlib import Path
import struct,sys,hashlib
from capstone import Cs,CS_ARCH_ARM64,CS_MODE_ARM
p=Path(__file__).resolve().parents[4]/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
d=p.read_bytes()
if len(d)!=11874544 or hashlib.sha256(d).hexdigest()!='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb':
 raise ValueError('Exact unchanged 6.03.21 User identity mismatch')
phoff=struct.unpack_from('<Q',d,32)[0]; psz,pnum=struct.unpack_from('<HH',d,54)
ps=[struct.unpack_from('<IIQQQQQQ',d,phoff+i*psz) for i in range(pnum)]
def span(va,size):
 for p in ps:
  if p[0]==1 and p[3]<=va and va+size<=p[3]+p[5]: return d[p[2]+va-p[3]:p[2]+va-p[3]+size]
 raise ValueError(hex(va))
cs=Cs(CS_ARCH_ARM64,CS_MODE_ARM)
for a in sys.argv[1:]:
 v,n=[int(s,0) for s in a.split(':')]
 print('\nWINDOW',hex(v),hex(n))
 for i in cs.disasm(span(v,n),v): print(f'{i.address:08x}  {i.bytes.hex()}  {i.mnemonic} {i.op_str}')
