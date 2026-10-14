#!/usr/bin/env python3
"""Offline, exact-original timer/ABI evidence; no hardware timing claim."""
import hashlib
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[3]
RANGES = [
    ("control_vtables",0x56d5ec,0x30),
    ("small_button_disables_status_image",0x56d718,0x20),
    ("large_button_disables_status_image",0x56d768,0x18),
    ("state_binding",0x56d674,0xc),
    ("exposing_timer_initialization",0x56dea8,0x48),
    ("delay_timer_formatter",0x56e244,0x38),
    ("elapsed_timer_format_arguments",0x56e2e0,0x80),
    ("elapsed_text_image_and_rearm",0x56e364,0x64),
    ("child_text_binding",0x54ab50,0x24),
    ("state_locked_getter",0x58661c,0x5c),
    ("state_getter_vtable_slot",0xbb20b8,8),
    ("formats",0xbadaa0,0x18),
]

def image(path):
    data=path.read_bytes()
    assert len(data)==11874544
    assert hashlib.sha256(data).hexdigest()=="9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
    phoff=struct.unpack_from('<Q',data,32)[0]
    ents,count=struct.unpack_from('<HH',data,54)
    loads=[struct.unpack_from('<IIQQQQQQ',data,phoff+i*ents) for i in range(count)]
    def read(va,n):
        for p in loads:
            if p[0]==1 and p[3]<=va and va+n<=p[3]+p[5]:
                return data[p[2]+va-p[3]:p[2]+va-p[3]+n]
        raise ValueError(hex(va))
    return data,read

def main():
    path=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
    data,read=image(path)
    u=lambda a:struct.unpack('<I',read(a,4))[0]
    assert read(0x56e360,4).hex()=='f46efa97'
    assert u(0x56e350)==0xf00031e0 and u(0x56e354)==0x912ac002
    assert u(0x56e358)==0xd2800401 and u(0x56e35c)==0xaa0503e0
    assert u(0x56d730)==u(0x56d77c)==0x3902801f
    assert u(0x56e384)==0x39428000 and u(0x56e38c)==0x54000140
    assert u(0x56e370)==0x910a8400 and u(0x54ab64)==0xf9006001
    assert u(0x58666c)==0xa94307e0 # aggregate return x0/x1
    assert struct.unpack('<Q',read(0xbb20b8,8))[0]==0x58661c
    assert read(0xbadaa0,4)==b'%us\0' and read(0xbadaa8,1)==b'\0'
    assert read(0xbadab0,6)==b'%s%us\0'
    lines=['#ifndef IQ4_STANDBY96_TIMER_PINS_H','#define IQ4_STANDBY96_TIMER_PINS_H',
           '#include <stdint.h>','#include <stddef.h>']
    rows=[]
    for index,(name,va,n) in enumerate(RANGES):
        b=read(va,n)
        lines.append('static const unsigned char standby_timer_bytes96_%d[]={%s};'%(index,','.join('0x%02x'%v for v in b)))
        rows.append({'name':name,'va':hex(va),'bytes':n,'sha256':hashlib.sha256(b).hexdigest()})
    lines.append('static const struct {uintptr_t va;size_t size;const unsigned char *bytes;} standby_timer_pins96[]={')
    lines.extend('{0x%x,%d,standby_timer_bytes96_%d},'%(va,n,i) for i,(_,va,n) in enumerate(RANGES))
    lines.extend(['};','#endif',''])
    header='\n'.join(lines)
    header_path=ROOT/'tools/firmware/low_latency_preparation_96/timer_pins.h'
    if '--write' in sys.argv:header_path.write_text(header)
    else:assert header_path.read_text()==header,'timer pins differ from exact original'
    result={'stock_sha256':hashlib.sha256(data).hexdigest(),'level':'offline original instruction analysis',
            'hook':{'va':'0x56e360','before':'f46efa97','native_target':'0x409f30','abi':'x0=control+0x2a1; x1=32; x2=%s%us; x3=empty prefix; w4=seconds; w0=int return'},
            'state_getter':{'va':'0x58661c','vtable':'0xbb2078','return':'16-byte aggregate in x0/x1; low w0 is state'},
            'scope':'only owned ordinary pre-successful-wait-receipt phase and native CaptureExposing (1); no measured electrical edge claim',
            'presentation':'repeated seconds overlay removed; both size branches disable per-tick status-image path; static shutter drawing is preserved',
            'untouched':['native Delay formatter 0x56e278','native timer rearm 0x56e3c0','Original','LongExposing (2)','BlackRef (3)','capture DTOs and acquisition'],
            'ranges':rows,'limitation':'No device display, sensor readiness, electrical timing, or independent spinner acceptance.'}
    print(json.dumps(result,indent=2))

if __name__=='__main__':main()
