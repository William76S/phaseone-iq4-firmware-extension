#!/usr/bin/env python3
"""Retain bounded original instruction evidence for the 117 native lifetimes."""
import hashlib
import json
from pathlib import Path
from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM
from native_generate import ROOT, SHA, image

RANGES=[
    ("xf_working_main_binding",0x425aa0,0x425ae8),
    ("xf_working_ctor",0x46928c,0x469384),
    ("xf_request_ready_release",0x469384,0x4694a0),
    ("dbmanager_working_begin_end",0x6b2efc,0x6b3020),
    ("working_timer_owner_lifetime",0x8cc810,0x8cc968),
    ("working_timer_owner_release",0x8ccb40,0x8ccb7c),
    ("lv_main_resource_binding",0x41ef50,0x41efe4),
    ("lv_resource_ctor",0x6b56ec,0x6b5860),
    ("lv_start_resource_request",0x6b5bc8,0x6b5c30),
    ("lv_stop_wait_before_release",0x6b5f20,0x6b606c),
    ("lv_stop_running_getter",0x42fb08,0x42fb20),
    ("native_capture_plan_all_classes",0x79c3c8,0x79c624),
    ("native_black_plan_table",0x7941f8,0x7942ac),
    ("native_compression_event_ctor",0x798f60,0x798f78),
    ("native_compression_observer",0x79a038,0x79a064),
    ("native_compression_wait",0x79a114,0x79a178),
    ("native_capture_completion_and_cleanup",0x79ce40,0x79d164),
    ("native_sensor_release_timer",0x79ca50,0x79cb08),
    ("native_xf_completion_lv_resume",0x8f7944,0x8f7a88),
    ("native_power_pl_gth_transition",0x8cea5c,0x8ceda8),
]
STRINGS=[0xb78fa8,0xb78fc8,0xc079b8,0xc079e8,0xd73c80]

def main():
    span=image();disasm=Cs(CS_ARCH_ARM64,CS_MODE_ARM);windows=[]
    for name,start,end in RANGES:
        raw=span(start,end-start)
        windows.append({"name":name,"start":hex(start),"end_exclusive":hex(end),
            "sha256":hashlib.sha256(raw).hexdigest(),
            "instructions":[{"va":hex(i.address),"hex":i.bytes.hex(),"asm":i.mnemonic+" "+i.op_str}
                            for i in disasm.disasm(raw,start)]})
    result={"schema":"iq4_dvfs_native_lifecycle117_v1","level":"original binary static evidence",
        "stock_sha256":SHA,"camera_accessed":False,
        "generator_sha256":hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),"windows":windows,
        "extension_capture_scope":{"source":"tools/firmware/low_latency_preparation_96/runtime.cpp",
            "source_sha256":hashlib.sha256((ROOT/"tools/firmware/low_latency_preparation_96/runtime.cpp").read_bytes()).hexdigest(),
            "symbol":"iq4_standby_capture_plan_96","original_plan":"0x79c3c8","hook":"0x79cd94",
            "placement":"Before owned/unowned decision; held through the full real plan, including Original, FA and Black Ref.",
            "idle_cm_events":"Outer CM event dispatch has no unconditional boost; idle notifications do not enter this plan scope.",
            "early_preparation":"Protected separately by synchronous native Working/PL acquire hooks."},
        "strings":[{"va":hex(a),"value":span(a,160).split(b"\0")[0].decode()} for a in STRINGS],
        "limitations":["This is not exhaustive proof of every firmware worker or a physical-frequency acceptance test.",
                       "Full real capture-plan scope and extension worker scopes supplement native resource ownership; outer idle CM callbacks are not boosted.",
                       "Native stage 2 intentionally bypasses the cited DoneCompression wait; the original branch is preserved."]}
    (ROOT/"analysis/firmware/power_policy_117/NATIVE_LIFECYCLE.json").write_text(json.dumps(result,indent=2)+"\n")
    print("native117 lifecycle: 20 SHA-bound instruction windows and 5 original names retained")

if __name__=="__main__":main()
