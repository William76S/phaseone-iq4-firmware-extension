#!/usr/bin/env python3
"""Check stock Replay cancellation and JPEG retry ownership; static evidence."""
from pathlib import Path
import hashlib, json, struct
ROOT=Path(__file__).resolve().parents[3]
b=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
assert hashlib.sha256(b).hexdigest()=='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
o=struct.unpack_from('<Q',b,32)[0];sz,n=struct.unpack_from('<HH',b,54)
loads=[struct.unpack_from('<IIQQQQQQ',b,o+i*sz) for i in range(n)]
def read(va,n):
 p=next(p for p in loads if p[0]==1 and p[3]<=va and va+n<=p[3]+p[5])
 return b[p[2]+va-p[3]:p[2]+va-p[3]+n]
def bl(va,target):
 assert struct.unpack('<I',read(va,4))[0]==0x94000000|(((target-va)>>2)&0x3ffffff)
checks=[]
for va,target,meaning in [
 (0x4d4f70,0x4969d4,'Replay selection cancels JPEG before selecting another index'),
 (0x4de230,0x4969d4,'Replay zoom cancels JPEG before submitting scaled view'),
 (0x4969ec,0x48d080,'IFM JPEG cancellation delegates to catalog manager'),
 (0x48c948,0x48fff8,'4K producer submits request with cancellation pointer queue+789'),
 (0x8e1940,0x4979d0,'JPEG uses nonblocking shared IFM RGB lease')]:
 bl(va,target);checks.append(dict(va=hex(va),target=hex(target),bytes=read(va,4).hex(),meaning=meaning))
# Freeze relevant windows, including native result7 null-buffer early return,
# output/source client retention when pending remains and renderer cancel test.
windows=[]
for va,n in [(0x4d4f3c,80),(0x4de1fc,136),(0x4969d4,36),(0x48d080,236),
 (0x48c8e4,104),(0x7b80a4,24),(0x7b82c4,24),(0x8e1918,72),
 (0x8e1b78,400),(0x8e1000,124)]:
 d=read(va,n);windows.append(dict(va=hex(va),bytes=n,sha256=hashlib.sha256(d).hexdigest(),hex=d.hex()))
r=dict(level='static',camera_accessed=False,hardware_acceptance=False,stock_sha256=hashlib.sha256(b).hexdigest(),checks=checks,windows=windows,
 scope='Only two Replay UI cancellation calls replaced. Native command/shutdown cancellation and timeouts unchanged.',
 limits='24MP uses a private abort byte already; the shared protection and retained-client retry are exercised on host, not proof that every device failure has the same cause.')
(ROOT/'analysis/firmware/jpeg_replay_save_120/NATIVE_RESULT.json').write_text(json.dumps(r,indent=2)+'\n')
print('PASS exact stock Replay cancellation and retry windows')
