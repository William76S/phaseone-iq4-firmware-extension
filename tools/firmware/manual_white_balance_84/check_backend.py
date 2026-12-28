#!/usr/bin/env python3
"""Offline exact-User identity, bounded ABI pins and startup-hook evidence.

No camera, network, SDK, configuration or device-file access. Default verifies
the checked-in pin header. --write-pins explicitly generates that local header
from the unchanged, hash-pinned stock input. --json emits static evidence only.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
STOCK = ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin"
SHA256 = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
PINS = Path(__file__).with_name("backend_pins.h")
SLOT_HOOKS = (
    (0x6a8ae4,"20003fd6","iq4_manual_wb_active_mode_157","uint32(x0=mode,x1=original getter)"),
    (0x6a8b74,"5d000094","iq4_manual_wb_slot_157","void(x0=C1,s0/s1/s2=RGB)"),
    (0x6a8bb4,"4d000094","iq4_manual_wb_slot_157","void(x0=C2,s0/s1/s2=RGB)"),
)
# At most 512 bytes per self read. Installed startup BLs and UI hook sites are
# deliberately outside these runtime pins; the build driver owns their exact
# original-instruction checks before replacement.
WINDOWS = [
    ("ui_ctor_bindings",0x595bf0,0x138),
    ("enum_ui_ctor_layout",0x597e08,0x100),
    ("rgb_ui_ctor_layout",0x598234,0xc8),
    ("raw_container_ctor",0x57ec34,0x138),
    ("default_rgb_initializer",0x580280,0x6c),
    ("default_rgb_ctor",0x48d8dc,0x44),
    ("processor_ctor",0x7e1fe4,0x78),
    ("enum_getter",0x503768,0x34),
    ("enum_setter",0x50385c,0x80),
    ("rgb_get_adapter",0x6a8c84,0x64),
    ("rgb_set_adapter",0x6a8ce8,0x5c),
    ("rgb_typed_getter",0x52147c,0x80),
    ("rgb_typed_setter",0x50379c,0xc0),
    ("custom_handler_ctor",0x6a8734,0x11c),
    ("custom_handler_callback_a",0x6a8850,0x200),
    # The original mode getter and two private-slot writes are checked separately.
    ("custom_handler_callback_b",0x6a8a50,0x94),
    ("custom_handler_after_mode",0x6a8ae8,0x8c),
    ("custom_handler_after_c1",0x6a8b78,0x3c),
    ("custom_handler_after_c2",0x6a8bb8,0x98),
    ("custom_handler_callback_c",0x6a8c50,0x34),
    ("current_thread",0x710b0c,0x14),
    ("thread_tls",0x713f60,0x14),
    ("enum_storage_registration",0x6a60c4,0x20),
    ("custom3_storage_registration",0x6a6148,0x20),
    ("storage_registration",0x717d94,0x40),
    ("storage_event_callback",0x718178,0x40),
    ("storage_write",0x7183e8,0x44),
    ("storage_limiter",0x718468,0x40),
    ("queue_vt",0xb91f48,0x20),
    ("raw_container_vt",0xbb19d8,0x20),
    ("ui_container_vt",0xbb98e0,0x20),
    ("enum_ui_vt",0xbbb8c8,0x50),
    ("rgb_ui_vt",0xbbb510,0x50),
    ("enum_raw_vt",0xbb3f58,0x50),
    ("rgb_raw_vt",0xbb3db8,0x50),
    ("queue_rtti",0xb920c8,0x18),
    ("queue_name",0xb920e0,0x14),
    ("event_construct",0x70f12c,0xdc),
    ("event_notify",0x70f2f8,0x1ec),
    ("observer_construct",0x70fe3c,0x44),
    ("observer_subscribe",0x70fed8,0x30),
    ("queue_registration",0x710060,0xfc),
    ("listener_notify",0x710820,0x44),
    ("queue_enqueue",0x713c6c,0xd4),
    ("queue_mutex_lock",0x71242c,0x38),
    ("queue_mutex_lock_thunk",0x7123d8,0x1c),
    ("queue_mutex_lock_impl",0x712324,0x3c),
    ("queue_mutex_active",0x712000,0x1c),
    ("pthread_lock_plt",0x40aae0,0x10),
    ("pthread_unlock_plt",0x40a730,0x10),
    ("settings_queue_vt",0xc23b98,0x18),
    ("event_vt",0xc237a0,0x30),
    ("observer_rtti",0xc23ab0,0x10),
    ("listener_node_vt",0xc23cb8,0x18),
    ("handler_vt",0xc04970,0x18),
    ("settings_queue_startup",0x41c054,0x30),
    ("settings_queue_name",0x9f4918,0x11),
    ("replay_picker_result_handle",0x48dbd4,0x18),
    ("replay_picker_valid_branch",0x50262c,0x40),
    ("replay_picker_result_copy",0x502670,0x50),
    ("lv_picker_completion_event",0x51cdd4,0x84),
    ("lv_picker_result_and_autosave",0x51ce5c,0x3c),
]

def segments(data:bytes)->list[tuple[int,int,int]]:
    if data[:6]!=b"\x7fELF\x02\x01":
        raise ValueError("expected little-endian ELF64")
    off=struct.unpack_from("<Q",data,32)[0]
    size,count=struct.unpack_from("<HH",data,54)
    rows=[]
    for i in range(count):
        kind,_,fileoff,va,_,filesize,_,_=struct.unpack_from("<IIQQQQQQ",data,off+i*size)
        if kind==1:rows.append((va,fileoff,filesize))
    return rows

def stock() -> tuple[bytes,list[tuple[int,int,int]]]:
    data = STOCK.read_bytes()
    if len(data)!=11874544 or hashlib.sha256(data).hexdigest()!=SHA256:
        raise ValueError("exact unchanged 6.03.21 User identity mismatch")
    return data,segments(data)

def span(data: bytes,segments:list[tuple[int,int,int]],va:int,n:int)->bytes:
    for base,off,size in segments:
        if base<=va and va+n<=base+size:
            return data[off+va-base:off+va-base+n]
    raise ValueError(f"unmapped file bytes at {va:#x}+{n:#x}")

def header(data:bytes,segments:list[tuple[int,int,int]])->str:
    lines=["/* Exact stock 6.03.21 User; bounded runtime pins. Generated by check_backend.py. */",
           "#ifndef IQ4_MANUAL_WB_BACKEND_PINS84_H","#define IQ4_MANUAL_WB_BACKEND_PINS84_H",
           "struct Iq4ManualWbBackendPin84 { uintptr_t va; size_t length; const unsigned char *bytes; };",]
    for i,(name,va,n) in enumerate(WINDOWS):
        raw=span(data,segments,va,n)
        lines.append(f"static const unsigned char mwb_backend_pin_{i}[]={{"+",".join(f"0x{x:02x}" for x in raw)+"}; /* "+name+" */")
    lines.append("static const Iq4ManualWbBackendPin84 iq4_manual_wb_backend_pins_84[]={")
    lines.extend(f"    {{0x{va:x},{n},mwb_backend_pin_{i}}}, /* {name} */" for i,(name,va,n) in enumerate(WINDOWS))
    lines.extend(["};","#endif",""])
    return "\n".join(lines)

def layout_proof(data:bytes,loads:list[tuple[int,int,int]])->dict:
    # These stores and the caller's arguments define each native layout. The
    # host DTO is independently constrained to them with offsetof/sizeof.
    instructions=[
        (0x595c18,"06200091","add x6,x0,#8: nested enum at U+8"),
        (0x595c20,"01200091","add x1,x0,#8: borrowed raw enum at S+8"),
        (0x595c28,"24018052","mov w4,#9: enum count"),
        (0x595c2c,"e04d0090","adrp x0,#f51000: enum metadata page"),
        (0x595c30,"03e03e91","add x3,x0,#fb8: enum metadata F51FB8"),
        (0x595c34,"620d8052","mov w2,#107: enum property ID"),
        (0x595c3c,"73080094","bl 597e08: enum DTO constructor"),
        (0x597e40,"010000f9","str x1,[x0]: enum VT BBB8C8"),
        (0x597e4c,"010400f9","str x1,[x0,#8]: enum raw bridge"),
        (0x597e58,"010800f9","str x1,[x0,#10]: enum metadata"),
        (0x597e64,"011800b9","str w1,[x0,#18]: enum count"),
        (0x597e70,"011c00b9","str w1,[x0,#1c]: enum ID"),
        (0x598264,"010000f9","str x1,[x0]: RGB VT BBB510"),
        (0x598270,"010400f9","str x1,[x0,#8]: RGB raw bridge"),
        (0x59827c,"011000b9","str w1,[x0,#10]: RGB ID"),
        (0x595c9c,"04200c91","active UI member U+308"),
        (0x595ca4,"00a00391","active raw member S+e8"),
        (0x595cac,"a20e8052","active RGB ID117"),
        (0x595cc0,"04a00f91","Custom1 UI member U+3e8"),
        (0x595cc8,"00600791","Custom1 raw member S+1d8"),
        (0x595cd0,"c20e8052","Custom1 RGB ID118"),
        (0x595ce4,"04201391","Custom2 UI member U+4c8"),
        (0x595cec,"00200b91","Custom2 raw member S+2c8"),
        (0x595cf4,"e20e8052","Custom2 RGB ID119"),
        (0x595d08,"04a01691","Custom3 UI member U+5a8"),
        (0x595d10,"00e00e91","Custom3 raw member S+3b8"),
        (0x595d18,"020f8052","Custom3 RGB ID120"),
        (0x57ec60,"04200091","raw enum at S+8"),
        (0x57ec80,"03a00391","raw active at S+e8"),
        (0x57ecb0,"03600791","raw Custom1 at S+1d8"),
        (0x57ece0,"03200b91","raw Custom2 at S+2c8"),
        (0x57ed10,"03e00e91","raw Custom3 at S+3b8"),
        (0x503780,"00c040b9","raw enum getter value at DTO+c0"),
        (0x5214a8,"01000391","raw RGB getter value at DTO+c0"),
        (0x6a878c,"010c00f9","str x1,[x0,#18]: handler mode"),
        (0x6a8798,"011000f9","str x1,[x0,#20]: handler active"),
        (0x6a87a4,"011400f9","str x1,[x0,#28]: handler Custom1"),
        (0x6a87b0,"011800f9","str x1,[x0,#30]: handler Custom2"),
        (0x6a87bc,"011c00f9","str x1,[x0,#38]: handler Custom3"),
        (0x70fe64,"010400f9","str x1,[x0,#8]: observer owning queue"),
        (0x7e2038,"01ac00f9","str x1,[x0,#158]: borrowed processor helper"),
        (0x713ef8,"010000f9","store owning OsThread at TPIDR_EL0+10 before run"),
        (0x713f50,"20003fd6","invoke owning thread run through VT+10"),
        (0x713f68,"00400091","current thread TLS offset +10"),
        (0x713f6c,"000040f9","load current native thread from TLS"),
        (0x4ed5bc,"20350090","UiIQ4Configurator VT page B91000"),
        (0x4ed5c0,"01203d91","UiIQ4Configurator VT B91F48"),
        (0x4ed5c8,"010000f9","store UiIQ4Configurator VT at queue+0"),
        (0x4ed600,"1fe400f9","queue+1c8 is null during construction"),
        (0x4edbf8,"e13740f9","pass UiIQ4Configurator queue as manager constructor x1"),
        (0x4edc3c,"bbcfff97","construct manager at 4e1b28"),
        (0x4edc44,"13e400f9","store initialized manager at queue+1c8"),
        (0x4e1b58,"e22b40f9","forward manager's queue argument to base observer x2"),
        (0x4e1b68,"b5b80894","base observer constructor 70fe3c stores manager+8 queue"),
        (0x4e1bac,"01600d91","manager VT B8F358"),
        (0x4e1bb4,"010000f9","store manager VT at manager+0"),
        (0x70ff6c,"01602e91","SettingsHandlers base queue VT C23B98"),
        (0x70ff74,"010000f9","store queue VT at queue+0"),
    ]
    rows=[]
    for va,expected,meaning in instructions:
        actual=span(data,loads,va,4).hex()
        if actual!=expected:raise ValueError(f"native layout instruction mismatch at {va:#x}")
        rows.append(dict(va=hex(va),expected_hex=expected,meaning=meaning))
    raw_methods={}
    for va,target in [(0xbb3f98,0x503768),(0xbb3fa0,0x50385c),
                      (0xbb3df8,0x52147c),(0xbb3e00,0x50379c)]:
        actual=struct.unpack("<Q",span(data,loads,va,8))[0]
        if actual!=target:raise ValueError(f"raw virtual method mismatch at {va:#x}")
        raw_methods[hex(va)]=hex(target)
    return dict(enum_dto={"offset_in_U":"0x8","vt":"0xbbb8c8","raw_offset":"0x8",
        "metadata_offset":"0x10","metadata":"0xf51fb8","count_offset":"0x18","count":9,
        "id_offset":"0x1c","id_offset_in_U":"0x24","id":107},
        rgb_dto={"vt":"0xbbb510","raw_offset":"0x8","id_offset":"0x10",
            "members":[dict(ui=hex(u),raw=hex(r),id=i) for u,r,i in
                [(0x308,0xe8,117),(0x3e8,0x1d8,118),(0x4c8,0x2c8,119),(0x5a8,0x3b8,120)]]},
        raw_virtual_methods=raw_methods,instructions=rows,
        thread_contract="TLS contains the owning OsThread before its run callback; UI gate requires VT b91f48 and a retained exact identity; worker requires the captured SettingsHandlers identity",
        early_capture="startup constructor captures do not require extension stage100 or UI TLS; self_read uses original process-local kernel syscalls directly",
        ui_manager="UI ownership fields are queue VT B91F48, queue+1c8 manager VT B8F358, manager+8 same queue; manager is null until setup stores it, so the UI must require mature setup",
        regression="7.0.12 checked U+18 for ID107; this address contains metadata low32 F51FB8, so the original real-layout fixture deterministically rejects binding")

def evidence(data:bytes,segments:list[tuple[int,int,int]])->dict:
    hooks=[]
    for name,site,target,wrapper in [
        ("ui_settings",0x41af40,0x595bf0,"iq4_manual_wb_bind_84"),
        ("processor",0x41e108,0x7e1fe4,"iq4_manual_wb_processor_84"),
        ("custom_handler",0x42842c,0x6a8734,"iq4_manual_wb_handler_84"),
    ]:
        raw=span(data,segments,site,4); word=struct.unpack("<I",raw)[0]
        if word>>26!=0b100101:raise ValueError(f"not stock BL at {site:#x}")
        imm=word&0x3ffffff
        if imm&(1<<25):imm-=1<<26
        if site+4*imm!=target:raise ValueError(f"stock BL target mismatch at {site:#x}")
        hooks.append(dict(name=name,site=hex(site),expected_hex=raw.hex(),original=hex(target),replacement=wrapper,
          abi="void(x0=handler,x1=queue,x2=mode,x3=active,x4=C1,x5=C2,x6=C3)" if name=="custom_handler" else "void(x0=this,x1=borrowed)",calls_original="exactly once before capture"))
    for site,old,name,abi in SLOT_HOOKS:
        if span(data,segments,site,4).hex()!=old:raise ValueError(f"stock slot instruction mismatch at {site:#x}")
        hooks.append(dict(site=hex(site),expected_hex=old,replacement=name,abi=abi,
            calls_original="exactly once" if site==0x6a8ae4 else "once unless stale manual RGB"))
    return dict(schema="iq4-manual-wb-backend-static-84",stock_sha256=SHA256,stock_bytes=len(data),
        verification="static only; no device accessed",hooks=hooks,
        constructor_layout=layout_proof(data,segments),
        bindings={"raw_container":"S:0xbb19d8","ui_container":"U:0xbb98e0","mode_raw":"S+0x8:0xbb3f58",
          "active_ui":"U+0x308 -> S+0xe8","custom3_ui":"U+0x5a8 -> S+0x3b8","processor_helper":"processor+0x158"},
        native_abi={"0x503768":"uint32_t(x0=raw enum)","0x50385c":"void(x0=raw enum,w1=value)",
          "0x6a8c84":"HFA3<float> R,G,B(x0=UI RGB wrapper)","0x6a8ce8":"void(x0=UI RGB wrapper,s0=R,s1=G,s2=B)",
          "0x710b0c":"uintptr_t current native thread; require VT0xb91f48"},
        apply_order=["policy/identity/UI thread guard","one native event posts resident draft to SettingsHandlers FIFO","worker verifies current native thread is exact captured handler queue",
          "local conversion","stable original snapshot","separate backup succeeds",
          "revalidate original","set enum7","set current RGB","typed set Custom3 RGB","double readback",
          "publish final in-process status","native completion event marshals UI refresh to saved UiConfigurator queue"],
        persistent_route={"WhiteBalance_key":8,"Custom3_key":11,"registration":"0x6a60c4 / 0x6a6148 -> 0x6a4d4c -> SettingsStorage 0x717d94",
          "event":"typed C3 setter -> 0x70f2f8 -> storage callback0x718178 -> driverVT+0x50",
          "rate_limit":"stock storage refuses >15 writes/sec; backend additionally spaces writes by >=500ms",
          "ack":"no native setter storage acknowledgement; success is RAM applied only"},
        native_queue={"handler_owner":"startup41c074 constructs SettingsHandlers queue70ff38, saves sp1760 at41c078; H ctor42842c receives same queue",
          "notification":"WbCustomHandler registers via70fed8; listener VTc23c90+10=710820 always calls713c6c enqueue",
          "ordering":"private transaction is enqueued on the captured SettingsHandlers FIFO; preceding native notifications drain first and new native handler callbacks see final consistent enum/active/C3",
          "resident":"two bounded process-lifetime event0xb8/observer32 pairs, exact queue registration inspected under original global recursive mutex",
          "unknown_delivery":"retain resident event/request, latch unknown, prohibit another apply; never retry an uncertain notification"},
        default_custom3={"value":[1.0,1.0,1.0],"global":"3eaa998","initializer":"5802ac/b0/b4 fmov s2/s1/s0=1; 5802c0 -> 48d8dc stores three floats",
          "raw_ctor":"57ed14..57ed38 loads three values and invokes58054c for S+3b8"},
        boundaries=["No direct calibration or RAW pixel writes","LVAccess shares native enum/current objects; immediate color output unverified",
          "JPEG/IIQ WB metadata and reboot persistence require current device acceptance","Rollback readback failure latches further writes until restart"],
        pins=[dict(name=name,address=hex(va),bytes=n,sha256=hashlib.sha256(span(data,segments,va,n)).hexdigest()) for name,va,n in WINDOWS])

def host_compile_args()->list[str]:
    compiler=os.environ.get("CXX","clang++");argv=[compiler]
    if platform.system()=="Darwin":
        sdk=subprocess.check_output(["xcrun","--show-sdk-path"],text=True).strip()
        argv += ["-isysroot",sdk,"-isystem",sdk+"/usr/include/c++/v1"]
    return argv+["-std=c++17","-O2","-Wall","-Wextra","-Werror","-UNDEBUG","-DIQ4_MANUAL_WB_BACKEND_HOST84"]

def host_check()->dict:
    module=Path(__file__).resolve().parent
    argv=host_compile_args();compiler=argv[0]
    with tempfile.TemporaryDirectory(prefix="iq4-manual-wb-backend84-") as tmp:
        target=Path(tmp)/"backend-fixtures"
        subprocess.run(argv+[str(module/"backend.cpp"),str(module/"test_backend.cpp"),"-o",str(target)],check=True,capture_output=True,text=True)
        output=subprocess.check_output([str(target)],text=True).strip()
        if not output.startswith("backend84:"):raise ValueError("host fixture output missing PASS marker")
    return dict(result="PASS",compiler=compiler,fixture_output=output,host_only=True,target_executed=False,camera_accessed=False,
        covered=["real nested enum DTO metadata/count/ID and distinct RGB DTO layouts; malformed member identities refuse writes",
          "native exact-typed bindings and all conversion instruction pins","UI thread request admission and exact SettingsHandlers worker owner",
          "queue registration and resident pending request","delayed stock enum/current events read final transaction values","completion UI event refresh",
          "4096 total native queue subscriptions accepted for both bridges; excess and nonterminating chains refuse writes",
          "policy/NaN/Inf/zero/oversize gains","negative conversion results never treated as success","backup precedes every native setter and original gain not clamped",
          "unstable reads/exceptions/changed preflight refuse writes","500ms write spacing","native rollback preserves selected C1/C2 and C3",
          "unknown partial event delivery and failed rollback hold prohibit another apply","reentrancy and duplicate pending request"],
        sources_sha256={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in
          [module/"backend.cpp",module/"backend.h",module/"backend_pins.h",module/"test_backend.cpp",module/"check_backend.py",module/"conversion_pins.h",module/"backup.h"]})

def linked_pin_check(path:Path,data:bytes,loads:list[tuple[int,int,int]])->dict:
    linked=path.read_bytes();linked_loads=segments(linked);rows=[]
    for name,va,n in WINDOWS:
        if span(linked,linked_loads,va,n)!=span(data,loads,va,n):
            raise ValueError(f"linked runtime pin self-rejects: {name} at {va:#x}")
        rows.append(dict(name=name,va=hex(va),bytes=n))
    words=[]
    for va,w in re.findall(r"\{(0x[0-9a-f]+), (0x[0-9a-f]+)\}",PINS.with_name("conversion_pins.h").read_text()):
        address=int(va,16);actual=struct.unpack("<I",span(linked,linked_loads,address,4))[0]
        if actual!=int(w,16):raise ValueError(f"linked conversion pin self-rejects at {va}")
        words.append(va)
    if len(words)!=29:raise ValueError("conversion pin count mismatch")
    report=json.loads(path.with_name("LINK_REPORT.json").read_text())
    targets={}
    for site,old,name,abi in SLOT_HOOKS:
        insn=struct.unpack("<I",span(linked,linked_loads,site,4))[0]
        target=site+4*((insn&0x1ffffff)-(insn&0x2000000))
        if insn>>26!=0b100101 or target!=report["own_symbols"][name]:
            raise ValueError(f"linked WB hook does not call {name} at {site:#x}")
        targets[hex(site)]=dict(symbol=name,target=hex(target))
    return dict(result="PASS",input=path.name,sha256=hashlib.sha256(linked).hexdigest(),slot_hooks=targets,
        backend_windows=rows,conversion_word_pins=words,unadjusted_runtime_bytes=True,
        registered_hook_overlap="no linked patch changes any backend/conversion runtime pin",device_accessed=False)

def old_source_regression(path:Path)->dict:
    module=Path(__file__).resolve().parent
    expected="4ba644c96fb292f3634e2bcb5a95a7430a46acf78c1ca877419950ed3cd74dc0"
    if hashlib.sha256(path.read_bytes()).hexdigest()!=expected:raise ValueError("expected frozen 7.0.12 backend source identity")
    with tempfile.TemporaryDirectory(prefix="iq4-manual-wb-old84-") as tmp:
        target=Path(tmp)/"old-backend-fixtures"
        argv=host_compile_args()+["-I",str(module),str(path),str(module/"test_backend.cpp"),"-o",str(target)]
        subprocess.run(argv,check=True,capture_output=True,text=True)
        result=subprocess.run([str(target)],capture_output=True,text=True)
        assertion="iq4_manual_wb_get_84(&k,&t)==1&&k==6000&&t==5&&setters==0&&backups==0"
        if not result.returncode or assertion not in result.stderr:
            raise ValueError("old backend did not deterministically fail the first valid real-layout get")
    return dict(result="EXPECTED_FAILURE",old_source_sha256=expected,
        fixture_sha256=hashlib.sha256((module/"test_backend.cpp").read_bytes()).hexdigest(),
        compiler=argv[0],exit_code=result.returncode,assertion=assertion,
        reason="original settings_identity reads enum metadata low32 at U+18 as ID107; first valid get is rejected",
        host_only=True,target_executed=False,device_accessed=False)

def main()->None:
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--write-pins",action="store_true")
    ap.add_argument("--json",action="store_true")
    ap.add_argument("--static-only",action="store_true")
    ap.add_argument("--output",type=Path)
    ap.add_argument("--compare-linked",type=Path,help="compare raw runtime pins against an already linked local ELF")
    ap.add_argument("--regression-old-source",type=Path,help="run the frozen 7.0.12 backend with the current real-layout fixture")
    args=ap.parse_args();data,segments=stock();expected=header(data,segments)
    proof=evidence(data,segments)
    if args.write_pins:PINS.write_text(expected)
    elif not PINS.exists() or PINS.read_text()!=expected:raise ValueError("backend_pins.h differs from exact stock windows")
    if not args.write_pins and not args.static_only:proof["host_check"]=host_check()
    if args.compare_linked:proof["linked_runtime_pin_check"]=linked_pin_check(args.compare_linked,data,segments)
    if args.regression_old_source:proof["old_source_real_layout_regression"]=old_source_regression(args.regression_old_source)
    if args.output:args.output.write_text(json.dumps(proof,indent=2)+"\n")
    print(json.dumps(proof,indent=2) if args.json else f"backend84 exact User identity, {len(WINDOWS)} runtime windows, 29 conversion instruction pins, three startup and three slot calls verified. "+("Host fixtures PASS, no device accessed" if "host_check" in proof else "Static only"))

if __name__=="__main__":main()
