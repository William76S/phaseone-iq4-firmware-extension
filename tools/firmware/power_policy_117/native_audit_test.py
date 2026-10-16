#!/usr/bin/env python3
"""Run unchanged IQ4 request instruction streams with the two proposed BLs.

Resource mutex/log methods and the replacement callback are explicit stubs.
No Linux device or proprietary image processing is executed.
"""
from pathlib import Path
import json
import struct
import hashlib
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import (UC_ARM64_REG_X0, UC_ARM64_REG_X1,
    UC_ARM64_REG_X2, UC_ARM64_REG_X3, UC_ARM64_REG_X4, UC_ARM64_REG_X19,
    UC_ARM64_REG_X29, UC_ARM64_REG_X30, UC_ARM64_REG_PC, UC_ARM64_REG_SP)
from native_generate import image, HOOKS, ROOT, SHA

API, TABLE, STACK, WRAP, CALLBACK, END = 0x20000000, 0x21000000, 0x30008000, 0x4000000, 0x4100000, 0x4200000
span=image()
cases=[]
for blocking in (False,True):
    entry,end=(0x8ca888,0x8ca9f8) if blocking else (0x8ca598,0x8ca708)
    site=HOOKS[int(blocking)]["va"]
    for prior_mask,shutdown in ((0,0),(1,0),(4,0),(0,1)):
        em=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
        for address,size in ((0x400000,0x500000),(API,0x1000),(TABLE,0x1000),
                             (STACK-0x8000,0x10000),(WRAP,0x1000),(CALLBACK,0x1000),(END,0x1000)):
            em.mem_map(address,size)
        em.mem_write(entry,span(entry,end-entry))
        delta=WRAP-site
        em.mem_write(site,struct.pack("<I",0x94000000|((delta//4)&0x3ffffff)))
        em.mem_write(API,struct.pack("<Q",TABLE))
        em.mem_write(API+0x68,struct.pack("<Q",0x9f3fd8))
        em.mem_write(API+0x70+8*2,struct.pack("<Q",0x12340000))
        em.mem_write(API+0x178,bytes([shutdown]))
        em.mem_write(API+0x17c,struct.pack("<I",prior_mask))
        em.mem_write(TABLE+(0x28 if blocking else 0x10),struct.pack("<Q",CALLBACK))
        em.reg_write(UC_ARM64_REG_X0,API);em.reg_write(UC_ARM64_REG_X1,2)
        em.reg_write(UC_ARM64_REG_X2,0x12345678);em.reg_write(UC_ARM64_REG_SP,STACK)
        em.reg_write(UC_ARM64_REG_X19,0x987654321);em.reg_write(UC_ARM64_REG_X29,0xabcdef000)
        em.reg_write(UC_ARM64_REG_X30,END)
        seen=[]
        def boundary(uc,address,size,user):
            if address==END:uc.emu_stop();return
            if address in (0x411bc0,0x411bf4,0x74654c):
                uc.reg_write(UC_ARM64_REG_X0,0);uc.reg_write(UC_ARM64_REG_PC,uc.reg_read(UC_ARM64_REG_X30));return
            if address==WRAP:
                args=[uc.reg_read(r) for r in (UC_ARM64_REG_X0,UC_ARM64_REG_X1,UC_ARM64_REG_X2,UC_ARM64_REG_X3,UC_ARM64_REG_X4)]
                assert args[:3]==[API,int(prior_mask==0),2]
                assert args[4 if blocking else 3]==CALLBACK
                if blocking:assert args[3]==0x12345678
                assert struct.unpack("<I",bytes(uc.mem_read(API+0x17c,4)))[0]==prior_mask|4
                seen.append(args[:5 if blocking else 4])
                uc.reg_write(UC_ARM64_REG_X0,0x3456789a)
                uc.reg_write(UC_ARM64_REG_PC,uc.reg_read(UC_ARM64_REG_X30));return
            assert entry<=address<end,hex(address)
        em.hook_add(UC_HOOK_CODE,boundary)
        em.emu_start(entry,END,count=2000)
        assert em.reg_read(UC_ARM64_REG_PC)==END
        assert em.reg_read(UC_ARM64_REG_SP)==STACK
        assert em.reg_read(UC_ARM64_REG_X19)==0x987654321
        assert em.reg_read(UC_ARM64_REG_X29)==0xabcdef000
        assert len(seen)==(0 if shutdown else 1)
        assert em.reg_read(UC_ARM64_REG_X0)==((2 if blocking else 0) if shutdown else 0x3456789a)
        cases.append({"blocking":blocking,"initial_mask":prior_mask,"shutdown":shutdown,
                      "wrapper_calls":len(seen),"owner_bit_visible_before_wrapper":not shutdown,
                      "original_arguments_frame_return_preserved":True})
out=ROOT/"analysis/firmware/power_policy_117/NATIVE_ABI_TEST.json"
out.parent.mkdir(parents=True,exist_ok=True)
out.write_text(json.dumps({"level":"host execution of original AArch64 instruction windows with exact proposed BLs",
    "camera_accessed":False,"stock_input_sha256":SHA,
    "test_source_sha256":hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
    "generator_sha256":hashlib.sha256((Path(__file__).parent/"native_generate.py").read_bytes()).hexdigest(),
    "cases":cases,"limitations":["Mutex, log, controller and hardware callbacks stubbed.",
        "C++ exception unwinding tested separately by native_test.cpp."]},indent=2)+"\n")
print("native117 original AArch64 execution: published mask before boost, x0..x4, return, frame and shutdown bypass PASS (8 cases)")
