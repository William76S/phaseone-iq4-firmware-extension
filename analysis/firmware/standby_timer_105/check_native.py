#!/usr/bin/env python3
"""Exact-original evidence for the separate native shutter value overlay.

The original input is local, immutable and hash bound. This script generates
only extension pin bytes and records original instruction/interface evidence.
"""
from pathlib import Path
import hashlib, importlib.util, json, struct, sys

ROOT=Path(__file__).resolve().parents[3]
spec=importlib.util.spec_from_file_location('timer96',ROOT/'analysis/firmware/low_latency_preparation_96/check_timer_ui_714.py')
native=importlib.util.module_from_spec(spec);spec.loader.exec_module(native)
RANGES=[
    ('child_ctor_stack_this',0x549d78,0x34),
    ('child_ctor_vtable',0x549db8,0x68),
    ('child_draw_stack_this',0x549f24,0x28),
    ('numeric_seconds_and_format_args',0x54a63c,0x80),
    ('numeric_overlay_draw',0x54a6c0,0x5c),
    ('parent_getter',0x70c4c0,0x18),
    ('parent_attachment',0x70c884,0x1c),
    ('native_numeric_format',0xba6ee0,8),
    ('numeric_then_elapsed_order',0x54a71c,0x88),
    ('numeric_child_binding',0x5659d0,0x24),
    ('running_sequence_clears_then_rebinds',0x56dcf8,0x58),
    ('state_exposing_value_binding',0x56dec4,0x1c),
]

def main():
    data,read=native.image(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    assert read(0x54a6bc,4).hex()=='1dfefa97'
    assert read(0xba6ee0,4)==b'%ds\0'
    assert struct.unpack('<I',read(0x549f3c,4))[0]==0xf90027e0 # child=this at sp+48
    assert struct.unpack('<I',read(0x54a6a4,4))[0]==0x910143e4 # buffer=sp+50
    assert struct.unpack('<I',read(0x54a6b4,4))[0]==0xd2800141 # size=10
    rows=[];lines=['#ifndef IQ4_STANDBY_TIMER_VALUE_PINS_105_H','#define IQ4_STANDBY_TIMER_VALUE_PINS_105_H','#include <stdint.h>','#include <stddef.h>']
    for i,(label,va,size) in enumerate(RANGES):
        b=read(va,size)
        lines.append('static const unsigned char standby_value_bytes105_%d[]={%s};'%(i,','.join('0x%02x'%v for v in b)))
        rows.append({'name':label,'va':hex(va),'bytes':size,'sha256':hashlib.sha256(b).hexdigest()})
    lines.append('static const struct {uintptr_t va;size_t size;const unsigned char *bytes;} standby_value_pins105[]={')
    lines.extend('{0x%x,%d,standby_value_bytes105_%d},'%(va,size,i) for i,(_,va,size) in enumerate(RANGES))
    lines.extend(['};','#endif',''])
    header='\n'.join(lines);path=ROOT/'tools/firmware/low_latency_preparation_96/timer_value_pins_105.h'
    if '--write' in sys.argv:path.write_text(header)
    else:assert path.read_text()==header
    report={'stock_sha256':hashlib.sha256(data).hexdigest(),'level':'offline original instruction evidence',
            'hook':{'va':'0x54a6bc','before':'1dfefa97','native_target':'0x409f30',
                    'symbol':'iq4_standby_timer_button_value_105',
                    'abi':'x0=caller SP+0x50 text; x1=10; x2=0xba6ee0 (%ds); w3=signed seconds; w0=int result',
                    'caller_identity':'child=this saved at caller SP+0x48, hence stable pointer at text-8; child+8 is attached native parent; parent+0x98 must point back to child'},
            'other_source':'Existing 0x56e360 formats %s%us at control+0x2a1; this separate native %ds draw overrides that buffer if child+0x98 is non-NULL.',
            'rebind':'0x56dd48, 0x56e0c4 and 0x56e174 can restore child+0x98 from control+0x280 after state changes; do not assume it stays NULL after CaptureExposing initialization.',
            'scope':'Retain all original timer/value DTOs and native drawing. Hide only stack text at these exact formatter sites after policy, native state, direction/no-delay and parent/child identity checks.',
            'ranges':rows,'limitation':'No device display or cause proof; semantic ownership is tested separately in production runtime.'}
    Path(__file__).with_name('NATIVE_EVIDENCE.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'hook':report['hook'],'ranges':len(rows)},indent=2))

if __name__=='__main__':main()
