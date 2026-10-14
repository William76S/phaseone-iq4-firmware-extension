#!/usr/bin/env python3
"""Verify the class-4 / stage-6 ordinary external capture path on the host.

Hardware, OS/event, logging, and buffer services are explicit boundaries. This
checks native argument construction and observer identity, not camera behavior.
The original image must be supplied locally; it is never modified or uploaded.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.arm64_const import (
    UC_ARM64_REG_LR, UC_ARM64_REG_PC, UC_ARM64_REG_SP,
    UC_ARM64_REG_W1, UC_ARM64_REG_W4, UC_ARM64_REG_W25,
    UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2,
    UC_ARM64_REG_X24, UC_ARM64_REG_X19, UC_ARM64_REG_X20, UC_ARM64_REG_X25,
    UC_ARM64_REG_X27, UC_ARM64_REG_X3,
)

from inspect_native import (
    END, IQ4_SHA, OBJECTS, ROOT, STACK, Emulator, Image,
    require, snapshot_poll_contract,
)

WINDOWS = {
    "capture_plan": (0x79C3C8, 0x79C748),
    "capture_body": (0x799B78, 0x79AF00),
    "capture_wait_setup": (0x788D98, 0x789360),
    "snapshot_constructor": (0x710524, 0x710614),
    "observer_base_constructor": (0x4E5E5C, 0x4E5EB0),
    "snapshot_wait_contract": (0x713A18, 0x713BB0),
    "cm_constructor_thread_base": (0x7988E0, 0x798960),
    "os_thread_constructor": (0x7131D8, 0x713500),
    "thread_bootstrap": (0x713E40, 0x713F60),
    "thread_getter": (0x713F60, 0x713FA0),
    "cm_run_dispatch": (0x792D20, 0x792D58),
    "native_plan_selection": (0x7941F8, 0x7942B0),
    "black_decision": (0x793FD0, 0x7941F8),
    "black_settings_mapping": (0x6A951C, 0x6A95C0),
    "stage_program": (0x7858E8, 0x785BD8),
    "publication_first_gate": (0x79CD98, 0x79CDC0),
    "publication_first_branch": (0x79CF94, 0x79CF98),
    "publication_abort_class_gate": (0x79D13C, 0x79D154),
}
CHAIN_WINDOWS = ("capture_plan", "capture_body", "capture_wait_setup",
                 "snapshot_constructor", "observer_base_constructor")
EXECUTED_CALLS = {0x799B78, 0x788D98, 0x710524, 0x4E5E5C}
# These boundaries are not camera emulation. Unknown calls fail this audit.
STUBBED_CALLS = {
    0x44E0E0, 0x4E6168, 0x4E61F8, 0x70F2F8,
    0x71068C, 0x710864, 0x710954, 0x7109E4, 0x710A64, 0x710B0C,
    0x71724C, 0x717284, 0x74649C,
    0x77C324, 0x77CEE0, 0x77D350,
    0x780468, 0x7807D0, 0x7812C0, 0x7813A8, 0x781558, 0x781898,
    0x7821E0, 0x785378, 0x7856B8, 0x785BD8, 0x785E80, 0x785EF0,
    0x785FB0, 0x786230, 0x80D5F8,
}
STUBBED_VIRTUAL_SITES = {0x799D28, 0x799D3C, 0x799D58}


def capture_chain(image: Image, ready: int, black_class: int) -> dict:
    outer_stage = 6 if black_class == 4 else 1
    em = Emulator(image)
    uc = em.u
    cm = OBJECTS
    settings, production, pl, sensor, logger = [
        OBJECTS + offset for offset in (0x20000, 0x30000, 0x40000, 0x50000, 0x60000)
    ]
    em.allowed = [WINDOWS[name] for name in CHAIN_WINDOWS]
    em.put(cm, "<Q", 0xD73008)
    em.put(cm + 0x80F0, "<QQ", settings, production)
    em.put(cm + 0x10970, "<Q", logger)
    em.put(cm + 0x20A8, "<Q", pl)
    em.put(cm + 0x20C0, "<Q", sensor)
    em.put(cm + 0x20C8, "<Q", sensor)
    em.put(sensor, "<Q", OBJECTS + 0x72000)
    # Synthetic ordinary technical-camera input. Buffer services below return
    # sufficient capacities; this case does not exercise allocation or RAW IO.
    em.put(cm + 0x270C, "<B", 1)
    em.put(cm + 0x26FC, "<I", black_class)
    em.put(cm + 0x2718, "<4I", outer_stage, 9, 0, 0)
    # Native inline bool getter/setter slots, not injected wait arguments.
    em.put(cm + 0x1B08, "<Q", OBJECTS + 0x70000)
    em.put(OBJECTS + 0x70040, "<Q", 0x41497C)
    em.put(cm + 0x1B08 + 0xC0, "<B", ready)
    em.put(cm + 0x998, "<Q", OBJECTS + 0x71000)
    em.put(OBJECTS + 0x71048, "<Q", 0x4149B0)

    calls, observations, arm_calls, body_entries = [], [], [], []

    def code(_uc, pc, _size, _unused):
        if pc == 0x799B78:
            require(uc.reg_read(UC_ARM64_REG_X0) == cm, "Plan passed wrong body owner")
            require(uc.reg_read(UC_ARM64_REG_W1) == outer_stage, "Plan dispatched wrong ordinary stage")
            body_entries.append({"owner": "CM", "stage": outer_stage})
        if pc in (0x788EB0, 0x788F58):
            sp = uc.reg_read(UC_ARM64_REG_SP)
            observer = uc.reg_read(UC_ARM64_REG_X2)
            source_offset = 0x1B10 if pc == 0x788EB0 else 0x12C8
            require(uc.reg_read(UC_ARM64_REG_X0) == cm, "Wrong wait thread")
            require(uc.reg_read(UC_ARM64_REG_X24) == cm + 0x2278, "Copied/wrong properties")
            require(em.get(sp + 0x238, "<Q") == cm + 0xB48, "Wrong abort DTO stack slot")
            require(uc.reg_read(UC_ARM64_REG_W25) == 1, "External classification was lost")
            require(em.get(observer, "<Q") == 0xC23C90, "Wrong snapshot vtable")
            require(em.get(observer + 8, "<Q") == cm + source_offset, "Wrong snapshot source")
            require(em.get(observer + 0x30, "<Q") == cm, "Wrong snapshot receiver")
            observations.append({
                "site": hex(pc), "thread": "CM", "props": "CM+0x2278",
                "abort_dto": "CM+0xb48", "external": 1,
                "observer_vtable": "0xc23c90", "observer_receiver": "CM",
                "observer_source": f"CM+{source_offset:#x}",
                "original_timeout_ms": uc.reg_read(UC_ARM64_REG_X1),
            })
            if pc == 0x788F58:
                uc.emu_stop()
                return
            # Model one ready notification to advance to the native arm/flush
            # call. Actual wait result identity is checked separately below.
            uc.reg_write(UC_ARM64_REG_X0, observer)
            uc.reg_write(UC_ARM64_REG_PC, pc + 4)
            return
        instruction = em.get(pc, "<I")
        if instruction >> 26 == 0b100101:  # BL immediate
            immediate = instruction & 0x3FFFFFF
            if immediate & (1 << 25):
                immediate -= 1 << 26
            target = pc + immediate * 4
            if target in EXECUTED_CALLS:
                return
            require(target in STUBBED_CALLS, f"Unexpected service {target:#x} at {pc:#x}")
            calls.append(hex(target))
            if target == 0x7856B8:
                require(uc.reg_read(UC_ARM64_REG_X0) == pl, "Wrong arm receiver")
                require(uc.reg_read(UC_ARM64_REG_W4) == 1, "Arm is not external")
                arm_calls.append({"site": hex(pc), "receiver": "PL", "external": 1})
            value = cm if target == 0x710B0C else (0xFFFFFFFF if target == 0x7807D0 else 0)
            uc.reg_write(UC_ARM64_REG_X0, value)
            uc.reg_write(UC_ARM64_REG_PC, pc + 4)
        elif instruction & 0xFFFFFC1F == 0xD63F0000:  # BLR register
            require(pc in STUBBED_VIRTUAL_SITES, f"Unexpected virtual service at {pc:#x}")
            calls.append(f"virtual@{pc:#x}")
            uc.reg_write(UC_ARM64_REG_X0, 0)
            uc.reg_write(UC_ARM64_REG_PC, pc + 4)

    uc.hook_add(UC_HOOK_CODE, code)
    uc.reg_write(UC_ARM64_REG_SP, STACK)
    uc.reg_write(UC_ARM64_REG_X0, cm)
    uc.reg_write(UC_ARM64_REG_LR, END)
    uc.emu_start(0x79C3C8, END, count=20000)
    require(len(body_entries) == 1, "Expected one ordinary body dispatch")
    require(len(arm_calls) == 1, "Expected one original external-arm call")
    require(observations and observations[-1]["site"] == "0x788f58", "Flush wait was not reached")
    require(observations[-1]["original_timeout_ms"] == 10000, "Unexpected stock timeout")
    require(len(observations) == (2 if ready == 0 else 1), "Wrong VirtualReady branch")
    return {
        "black_control": black_class, "outer_stage": outer_stage,
        "virtual_ready_at_start": ready, "native_instructions": em.instructions,
        "body_entries": body_entries, "arm_calls": arm_calls, "waits": observations,
        "service_call_count": len(calls), "service_boundaries": sorted(set(calls)),
    }


def native_plans(image):
    em = Emulator(image)
    em.allowed = [WINDOWS["native_plan_selection"]]
    cm, production = OBJECTS, OBJECTS + 0x20000
    em.put(cm + 0x80F8, "<Q", production)
    rows = []
    for black_class in range(6):
        em.put(cm + 0x26FC, "<I", black_class)
        em.run(0x7941F8, cm)
        plan = list(struct.unpack("<4I", em.u.mem_read(cm + 0x2718, 16)))
        expected = [6, 9, 0, 0] if black_class == 4 else ([8, 3, 9, 0] if black_class == 5 else [1, 9, 0, 0])
        require(plan == expected, "Native plan mapping changed")
        rows.append({"black_control": black_class, "plan": plan})
    return rows


def class4_black_decision(image):
    em = Emulator(image)
    em.allowed = [WINDOWS["black_decision"]]
    cm = OBJECTS
    em.put(cm + 0x26FC, "<I", 4)
    em.put(cm + 0x22B4, "<I", 0xFFFFFFFF)
    result = em.run(0x793FD0, cm, 1000000)
    require(result == 0 and em.get(cm + 0x22B4, "<I") == 0, "Class4 unexpectedly requested black")
    return {"black_control": 4, "request_black": False, "native_reason_value": 0,
            "native_instructions": em.instructions}


def publication_gates(image):
    rows = []
    for black_class in range(6):
        for first in (0, 1):
            for abort in (0, 1):
                em = Emulator(image)
                em.allowed = [WINDOWS[n] for n in ("publication_first_gate", "publication_first_branch", "publication_abort_class_gate")]
                cm, production = OBJECTS, OBJECTS + 0x20000
                em.put(cm + 0x80F8, "<Q", production)
                em.put(cm + 0x2708, "<B", first)
                em.put(cm + 0xB48 + 0xC0, "<B", abort)
                em.put(cm + 0x26FC, "<I", black_class)
                hit = []
                def stop(label):
                    hit.append(label)
                    em.u.emu_stop()
                em.stubs = {0x79CDC0: lambda: stop("normal_image"), 0x79CF98: lambda: stop("cleanup")}
                for register, value in ((UC_ARM64_REG_X19, cm), (UC_ARM64_REG_X20, cm + 0x8000),
                                        (UC_ARM64_REG_X25, cm + 0xB48), (UC_ARM64_REG_X27, cm + 0x2000)):
                    em.u.reg_write(register, value)
                em.u.emu_start(0x79CD98, END, count=100)
                expected = "normal_image" if not first and not abort and black_class != 5 else "cleanup"
                require(hit == [expected], "Native publication classification changed")
                rows.append({"black_control": black_class, "first_calibration": first,
                             "abort": abort, "route": hit[0]})
    return rows


def stage_programs(image):
    rows = []
    for stage in (4, 5, 6):
        for variant in (0, 1):
            em = Emulator(image)
            em.allowed = [WINDOWS["stage_program"]]
            writes = []
            def write_register():
                require(em.u.reg_read(UC_ARM64_REG_X0) == OBJECTS, "Wrong PL receiver")
                writes.append([hex(em.u.reg_read(UC_ARM64_REG_X1)), em.u.reg_read(UC_ARM64_REG_X2)])
                em.ret()
            em.stubs = {0x77CEE0: write_register}
            em.run(0x7858E8, OBJECTS, stage, variant)
            require(len(writes) == 5, "Unexpected stage-program write count")
            rows.append({"stage": stage, "variant": variant, "register_writes": writes})
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    image = Image(ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin")
    report = {
        "verification_level": "host-native-instruction",
        "input_sha256": IQ4_SHA,
        "windows": {name: {"start": hex(lo), "end": hex(hi),
                    "sha256": hashlib.sha256(image.span(lo, hi - lo)).hexdigest()}
                    for name, (lo, hi) in WINDOWS.items()},
        "native_plans": native_plans(image),
        "class4_black_decision": class4_black_decision(image),
        "capture_chain": [capture_chain(image, ready, black_class)
                          for black_class in (0, 4) for ready in (0, 1)],
        "publication_gates": publication_gates(image),
        "stage_programs": stage_programs(image),
        "conclusion": "BlackControl4/stage6 is an ordinary photograph path, with the same external-arm/flush ABI and normal image publication eligibility. It must retain RAW and Done receipts.",
        "limitations": [
            "Synthetic settings; actual device electrical sync, readiness, RAW pixels and black correction are not measured.",
            "Hardware, OS/event, logger, buffer and current-thread services are explicit stubs in the capture-chain cases.",
            "Publication audit executes the native classification gates, not image readout or queue implementation.",
            "No firmware implementation or device fix is validated by this report alone.",
        ],
    }
    text = json.dumps(report, indent=2) + "\n"
    if args.out:
        args.out.write_text(text)
    else:
        print(text, end="")


if __name__ == "__main__":
    main()
