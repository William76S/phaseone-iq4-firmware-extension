#!/usr/bin/env python3
"""Read-only FA optimization candidate audit; no patching or device access."""
from pathlib import Path
import argparse
import hashlib
import json
import struct

ROOT = Path(__file__).resolve().parents[4]
HERE = Path(__file__).resolve().parent
SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'


def collect():
    p = ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
    data=p.read_bytes(); assert hashlib.sha256(data).hexdigest()==SHA
    phoff=struct.unpack_from('<Q',data,32)[0]
    size,count=struct.unpack_from('<HH',data,54)
    loads=[v for i in range(count) if (v:=struct.unpack_from('<IIQQQQQQ',data,phoff+i*size))[0]==1]
    def span(va,n):
        for v in loads:
            if v[3]<=va and va+n<=v[3]+v[5]:
                offset=v[2]+va-v[3]; return data[offset:offset+n]
        raise ValueError(hex(va))
    def word(va):return struct.unpack('<I',span(va,4))[0]
    def target(va):
        w=word(va); assert w>>26==0x25
        d=w&0x3ffffff
        if d&0x2000000:d-=0x4000000
        return va+4*d
    def text(va):return span(va,160).split(b'\0')[0].decode()
    def win(name,a,b):
        return dict(name=name,start=hex(a),end=hex(b),sha256=hashlib.sha256(span(a,b-a)).hexdigest())
    logs=[
        (0x79b360,0xd74178), (0x79b428,0xd741b8),
        (0x79b694,0xd741d8), (0x79b888,0xd74228),
        (0x79bb38,0xd74318), (0x79bc38,0xd74338),
        (0x79bc54,0xd74368), (0x79bc8c,0xd740e0),
        (0x79bcfc,0xd743a8), (0x79bd38,0xd743d0),
        (0x79bfc8,0xd74160), (0x79c0f0,0xd74298),
        (0x79c254,0xd740b8),
    ]
    for call,_ in logs:assert target(call)==0x74649c
    assert target(0x79b704)==0x74649c  # invalid mode: preserve
    assert 'Invalid or non supported' in text(0xd741f8)
    assert target(0x74653c)==0x746d08
    assert target(0x746fdc)==0x40af10 # vsnprintf PLT
    assert word(0x746e18)==0x885ffc01 # atomic ring sequence acquisition
    assert word(0x746fd4)==0xd2801e81 # mov x1,244
    assert target(0x713a6c)==0x714490 # already-signalled check
    assert target(0x713b10)==0x7141e4 # bounded wait
    assert target(0x79ba8c)==0x713a18
    assert word(0x79ba84)==0x52801901 # 200 ms maximum
    assert target(0x79bb04)==0x713a18
    assert word(0x79bafc)==0x5281f401 # 4000 ms maximum
    assert target(0x79b67c)==0x77d350 # log-only extra-samples readback
    assert target(0x79bc0c)==0x77d350 # duplicate final count read for log
    assert target(0x79bc1c)==0x77d350 # overflow read for log
    assert target(0x79c010)==0x782988 # conditional histogram collection
    return dict(status='static candidate audit; no production changes',original_sha256=SHA,
        success_log_sites=[dict(call=hex(a),format_va=hex(b),format=text(b).rstrip()) for a,b in logs],
        preserved_invalid_mode_log=dict(call='0x79b704',format=text(0xd741f8).rstrip()),
        candidate_saving='13 static success-log call sites; dynamic path count varies; time not measured',
        no_fixed_sleep_reduction=True,
        windows=[win('logger_varargs',0x74649c,0x74654c),
                 win('logger_ring_and_formatter',0x746d08,0x7470b4),
                 win('predicate_before_condition_wait',0x713a18,0x713bb0),
                 win('capture_loop',0x79b9f0,0x79bb1c),
                 win('result_and_diagnostic_reads',0x79bb9c,0x79bda0),
                 win('histogram_guard',0x79bcd0,0x79bce8),
                 win('histogram_integrity',0x782c38,0x782d74)])


if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--write',action='store_true');args=p.parse_args()
    result=json.dumps(collect(),ensure_ascii=False,indent=2)+'\n'
    if args.write:(HERE/'EVIDENCE.json').write_text(result)
    else:assert (HERE/'EVIDENCE.json').read_text()==result
    print('FA accumulation optimization audit: PASS (static only)')
