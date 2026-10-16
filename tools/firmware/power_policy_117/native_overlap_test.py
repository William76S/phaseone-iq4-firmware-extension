#!/usr/bin/env python3
"""Execute the production exact-byte comparator against all shared pin overlaps.

Compiles native.cpp for the host with controller/read ports stubbed. The tested
windows are parsed from the real unchanged consumer tables and checked against
the SHA-bound original ELF. No camera is opened.
"""
import ctypes
import hashlib
import json
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from native_generate import ROOT, HERE, HOOKS, SHA, image

CONSUMERS = [
    ("tools/firmware/jpeg_binding_fix_57/stock_pins_57.h", 64,
     "tools/firmware/capture_capacity_70/storage_runtime.cpp", "IQ4_STOCK_JPEG_TEST"),
    ("tools/firmware/jpeg_pair_delete_61/pins.h", 64,
     "tools/firmware/jpeg_pair_delete_61/pair.cpp", "IQ4_JPEG_PAIR_TEST"),
    ("tools/firmware/f3_native_card_bridge_06/signatures.inc", 128,
     "tools/firmware/f4_card_acquire_64/card.c", "IQ4_CARD_HOST_TEST117"),
]

STUB = r'''
#include <stdint.h>
#include <stddef.h>
extern "C" void iq4_dvfs_enter_117(){}
extern "C" void iq4_dvfs_leave_117(){}
extern "C" int iq4_dvfs_native_host_pins_117(){return 1;}
extern "C" uintptr_t iq4_dvfs_native_host_target_117(unsigned i){return 0x4000000+i*0x100;}
extern "C" int iq4_native_self_read_01(void*,uintptr_t,void*,size_t){return 0;}
'''

def windows():
    span = image()
    result = []
    for path, chunk, consumer, macro in CONSUMERS:
        text = (ROOT/path).read_text()
        arrays = {name: bytes(int(x,16) for x in re.findall(r"0x([0-9a-fA-F]{2})\b", body))
                  for name,body in re.findall(r"(\w+)\s*\[\s*\]\s*=\s*\{([^{}]*)\}", text)}
        for va,size,symbol in re.findall(r"\{\s*(0x[0-9a-fA-F]+)\s*,\s*(sizeof\(\w+\)|[0-9]+)\s*,\s*(\w+)\s*\}", text):
            va = int(va,16)
            raw = arrays[symbol]
            assert size.startswith("sizeof(") or len(raw)==int(size)
            overlaps = [h for h in HOOKS if va<h["va"]+4 and va+len(raw)>h["va"]]
            if not overlaps:
                continue
            assert raw==span(va,len(raw)), (path,symbol)
            result.append((path,chunk,consumer,macro,va,symbol,raw,overlaps))
    assert len(result)==5
    return result

def main():
    evidence = []
    with tempfile.TemporaryDirectory(prefix="iq4-native-overlap117-") as directory:
        directory=Path(directory)
        stub=directory/"ports.cpp";stub.write_text(STUB)
        library=directory/("pins.dylib" if sys.platform=="darwin" else "pins.so")
        compiler=["clang++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-fPIC", "-shared"]
        if sys.platform=="darwin":
            sdk=subprocess.check_output(["xcrun","--show-sdk-path"],text=True).strip()
            compiler += ["-isysroot",sdk,"-isystem",sdk+"/usr/include/c++/v1"]
        subprocess.run(compiler+["-DIQ4_DVFS_NATIVE_HOST117",str(HERE/"native.cpp"),str(stub),"-o",str(library)],check=True)
        module=ctypes.CDLL(str(library))
        compare=module.iq4_dvfs_native_pin_117
        compare.argtypes=[ctypes.c_size_t,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t]
        compare.restype=ctypes.c_int
        for path,chunk,consumer,macro,va,symbol,raw,overlaps in windows():
            def accepted(data):
                for off in range(0,len(raw),chunk):
                    got=ctypes.create_string_buffer(bytes(data[off:off+chunk]))
                    old=ctypes.create_string_buffer(raw[off:off+chunk])
                    if not compare(va+off,got,old,min(chunk,len(raw)-off)):
                        return False
                return True
            assert accepted(raw), symbol
            patched=bytearray(raw)
            for h in overlaps:
                i=HOOKS.index(h);target=0x4000000+i*0x100
                word=0x94000000|(((target-h["va"])//4)&0x3ffffff)
                patched[h["va"]-va:h["va"]-va+4]=struct.pack("<I",word)
            assert accepted(patched), symbol
            for k in range(len(raw)):
                damaged=bytearray(patched);damaged[k]^=1
                assert not accepted(damaged),(symbol,k)
            evidence.append({"consumer":consumer,"table":path,"symbol":symbol,"va":hex(va),
                "bytes":len(raw),"chunk_bytes":chunk,"stock_sha256":hashlib.sha256(raw).hexdigest(),
                "sites":[hex(h["va"]) for h in overlaps],"host_stock_macro":macro,
                "stock_accepted":True,"exact_linked_bl_accepted":True,
                "individual_changed_bytes_rejected":len(raw)})
    report={"schema":"iq4_dvfs_native_overlap117_v1","level":"host execution of production comparator",
            "stock_input_sha256":SHA,"camera_accessed":False,"overlaps":evidence,
            "comparator_source_sha256":hashlib.sha256((HERE/"native.cpp").read_bytes()).hexdigest(),
            "test_source_sha256":hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
            "limitations":["Host targets are deterministic nearby addresses; full build must also prove the actual BL encodings.",
                           "Consumer host macros intentionally retain original-byte tables, not target hook validation."]}
    (ROOT/"analysis/firmware/power_policy_117/NATIVE_OVERLAP_TEST.json").write_text(json.dumps(report,indent=2)+"\n")
    print("native117: 5 actual shared pin windows accept stock/exact BL; every other one-byte mutation rejected PASS")

if __name__=="__main__":main()
