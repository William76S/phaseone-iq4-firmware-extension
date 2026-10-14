#!/usr/bin/env python3
"""Run the actual shared C pin predicate on this linked User; no target/device execution."""
from pathlib import Path
import argparse,ctypes,hashlib,importlib.util,json,subprocess,tempfile,sys
ROOT=Path(__file__).resolve().parents[3]
def module(name,path):
    s=importlib.util.spec_from_file_location(name,ROOT/path);m=importlib.util.module_from_spec(s);sys.modules[name]=m;s.loader.exec_module(m);return m
def identity(p):
    b=p.read_bytes();return {'path':str(p.relative_to(ROOT)),'bytes':len(b),'sha256':hashlib.sha256(b).hexdigest()}
def main():
    a=argparse.ArgumentParser();a.add_argument('--build',required=True);a.add_argument('--out',required=True);args=a.parse_args()
    folder=ROOT/args.build;j=json.loads((folder/'BUILD.json').read_text());report=json.loads((folder/'LINK_REPORT.json').read_text())
    user=ROOT/j['User']['path'];assert identity(user)==j['User']
    e=module('melody_link_elf','tools/firmware/f1_user_elf_append_03/elf_append.py').Elf(user.read_bytes(),2)
    parser=module('melody_link_pins','tools/firmware/f1_f3_f4_user_integration_05/verify_runtime_pins.py')
    syms=report['own_symbols'];targets=[syms[n] for n in ['iq4_capture_mode_show_79','iq4_melody_dialog_close_99','iq4_melody_menu_transition_99','iq4_ratio_grid_dispatch_wrapper_77']]
    source='''#include "shared_pins.h"
int probe(uintptr_t va,const void*a,const unsigned char*s,size_t n,uintptr_t c,uintptr_t x,uintptr_t t,uintptr_t g){
 const Iq4UiPinHook99 h[]={{0x4e12f8,c,0xd63f0040},{0x4e1350,x,0xd63f0040},
 {0x4e7550,t,0x940002b0},{0x4e7600,t,0x94000284},{0x4abf7c,g,0xd63f0260}};
 return iq4_ui_pin_targets_99(va,a,s,n,h,5);}
'''
    headers={'src/display/ratio_mask_quick_button_pins.h':[0],
      'tools/firmware/f4_native_menu_03/code_pins.h':[0],
      'tools/firmware/capture_mode_coupling_79/pins.h':[32],
      'tools/firmware/delay_capture_98/ui_pins.h':[64]}
    rows=[];mutations=0
    with tempfile.TemporaryDirectory(prefix='iq4-melody-pins-') as temp:
        p=Path(temp);(p/'probe.c').write_text(source)
        subprocess.run(['clang','-O2','-shared','-fPIC','-I',str(Path(__file__).parent),str(p/'probe.c'),'-o',str(p/'probe.so')],check=True)
        lib=ctypes.CDLL(str(p/'probe.so'));f=lib.probe;f.restype=ctypes.c_int
        f.argtypes=[ctypes.c_size_t,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t]+[ctypes.c_size_t]*4
        for h,chunks in headers.items():
            for va,expected in parser.parse(ROOT/h):
                if not any(va<=x<va+len(expected) for x in [0x4e1350,0x4e7550,0x4e7600]):continue
                for chunk in chunks:
                    size=chunk or len(expected)
                    for at in range(0,len(expected),size):
                        old=bytes(expected[at:at+size]);off=e.va_offset(va+at,len(old));actual=bytes(e.data[off:off+len(old)])
                        assert f(va+at,actual,old,len(old),*targets), (h,hex(va+at))
                        for i in range(len(actual)):
                            bad=bytearray(actual);bad[i]^=1
                            assert not f(va+at,bytes(bad),old,len(old),*targets), (h,hex(va+at),i)
                            mutations+=1
                        rows.append({'header':h,'va':hex(va+at),'bytes':len(old),'runtime_chunk_bytes':chunk,'matches':True})
    result={'level':'host execution of actual shared C predicate against linked User bytes','User':j['User'],
      'source':[identity(Path(__file__).resolve()),identity(Path(__file__).parent/'shared_pins.h')],
      'windows':rows,'foreign_single_byte_mutations_rejected':mutations,'camera_accessed':False,'hardware_acceptance':False}
    out=ROOT/args.out;out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(result,indent=2)+'\n')
    print('PASS',len(rows),'linked shared UI windows and',mutations,'foreign-byte mutations')
if __name__=='__main__':main()
