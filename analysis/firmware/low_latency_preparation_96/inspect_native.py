#!/usr/bin/env python3
"""Hash-bound, offline investigation of external-shutter preparation.

Runs selected *original* IQ4 instructions in Unicorn. Register I/O, OS mutexes,
event queue insertion and condition-variable notification are recorded stubs.
No FPGA/sensor, real OS threads, camera connection or firmware writes occur.
The IQ3 input is inspected only; it is never executed or transplanted to IQ4.
"""
from __future__ import annotations

import argparse
import hashlib
from io import BytesIO
import json
from pathlib import Path
import struct
from zipfile import ZipFile

import capstone
import unicorn
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import (
    UC_ARM64_REG_CPACR_EL1, UC_ARM64_REG_LR, UC_ARM64_REG_PC,
    UC_ARM64_REG_SP, UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2,
    UC_ARM64_REG_X3, UC_ARM64_REG_X4, UC_ARM64_REG_X19,
    UC_ARM64_REG_X21, UC_ARM64_REG_X24,
)

ROOT = Path(__file__).resolve().parents[3]
IQ4_SHA = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
IQ3_SHA = "a9cf3f87858e5a3754c4da39d4e2c623114d4163981ae054124ae09336d3a327"
FWP_SHA = "97e76e1c42877e9a8cff51d3a53f4b5293ec40ff9d0d5d3c7fa165e441a12c44"
STACK, OBJECTS, END = 0x200FF000, 0x10000000, 0x20000000
REGS = [UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2,
        UC_ARM64_REG_X3, UC_ARM64_REG_X4]
WINDOWS = {
    "sensor_power_prepare_release": (0x79C748, 0x79CB08),
    "capture_stage_plan": (0x7941F8, 0x7942B0),
    "stage8_prepare_for_black_then_sync": (0x79C5F4, 0x79C6FC),
    "black_prepare_observer_constructor": (0x8F5AB8, 0x8F5AEC),
    "black_prepare_handler": (0x8F95E0, 0x8F9854),
    "technical_camera_classification": (0x8F9A0C, 0x8F9A30),
    "mechanical_external_classification": (0x8F9B58, 0x8F9BC4),
    "ready_and_virtual_gate": (0x788E1C, 0x788ECC),
    "original_trigger_program": (0x7856B8, 0x785840),
    "flush_timeout_and_failed_capture": (0x788F00, 0x788FDC),
    "external_exposure_readback": (0x79A26C, 0x79A298),
    "exposure_register_read": (0x785888, 0x7858A4),
    "snapshot_wait": (0x713A18, 0x713BB0),
    "snapshot_delivery": (0x713C6C, 0x713D40),
    "snapshot_wait_predicate": (0x7139AC, 0x7139D0),
    "snapshot_wrapper_getter": (0x6BEBC8, 0x6BEBE0),
    "camera_menu_selector_binding": (0x4F023C, 0x4F02FC),
    "camera_interface_wait_dispatch": (0x8F6658, 0x8F6684),
    "remote_capture_tech_camera_route": (0x8F7D68, 0x8F7E5C),
    "abort_consumer": (0x8F9F70, 0x8FA1AC),
}


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def identity(path: Path, size: int, digest: str) -> bytes:
    data = path.read_bytes()
    validate_identity(data, size, digest)
    return data


def validate_identity(data, size, digest):
    require(len(data) == size and sha(data) == digest, "Exact original identity mismatch")


class Image:
    def __init__(self, path: Path):
        self.data = identity(path, 11874544, IQ4_SHA)
        phoff = struct.unpack_from("<Q", self.data, 32)[0]
        size, count = struct.unpack_from("<HH", self.data, 54)
        self.loads = [s for i in range(count) if (s := struct.unpack_from(
            "<IIQQQQQQ", self.data, phoff + i * size))[0] == 1]

    def span(self, va, size):
        for s in self.loads:
            if s[3] <= va and va + size <= s[3] + s[5]:
                off = s[2] + va - s[3]
                return self.data[off:off + size]
        raise ValueError(f"Unmapped file-backed VA {va:#x}")

    def file_va(self, off):
        for s in self.loads:
            if s[2] <= off < s[2] + s[5]:
                return s[3] + off - s[2]
        raise ValueError("Unmapped file offset")


class Emulator:
    def __init__(self, image):
        self.u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
        for s in image.loads:
            lo, hi = s[3] & ~4095, (s[3] + s[6] + 4095) & ~4095
            self.u.mem_map(lo, hi - lo)
            self.u.mem_write(s[3], image.data[s[2]:s[2] + s[5]])
        self.u.mem_map(OBJECTS, 0x200000)
        self.u.mem_map(END, 0x100000)
        self.u.reg_write(UC_ARM64_REG_CPACR_EL1, 3 << 20)
        self.allowed = []
        self.stubs = {}
        self.instructions = 0
        self.u.hook_add(UC_HOOK_CODE, self.check)

    def check(self, _u, pc, _size, _data):
        self.instructions += 1
        if pc in self.stubs:
            self.stubs[pc]()
        else:
            require(any(a <= pc < b for a, b in self.allowed),
                    f"Execution outside admitted native windows: {pc:#x}")

    def ret(self, value=0):
        self.u.reg_write(UC_ARM64_REG_X0, value)
        self.u.reg_write(UC_ARM64_REG_PC, self.u.reg_read(UC_ARM64_REG_LR))

    def put(self, p, fmt, *values):
        self.u.mem_write(p, struct.pack(fmt, *values))

    def get(self, p, fmt):
        return struct.unpack(fmt, self.u.mem_read(p, struct.calcsize(fmt)))[0]

    def run(self, start, *args, end=END):
        for r, value in zip(REGS, args):
            self.u.reg_write(r, value)
        self.u.reg_write(UC_ARM64_REG_SP, STACK)
        self.u.reg_write(UC_ARM64_REG_LR, END)
        self.u.emu_start(start, end, count=20000)
        require(self.u.reg_read(UC_ARM64_REG_PC) == end, "Instruction budget exhausted")
        return self.u.reg_read(UC_ARM64_REG_X0)


def trigger_program(image):
    em = Emulator(image)
    em.allowed = [(0x7856B8, 0x785840)]
    writes = []

    def write():
        require(em.u.reg_read(UC_ARM64_REG_X0) == OBJECTS, "Wrong register receiver")
        writes.append([em.u.reg_read(UC_ARM64_REG_X1), em.u.reg_read(UC_ARM64_REG_X2)])
        em.ret()

    em.stubs = {0x77CEE0: write}
    external_expected = [[0x1E, 0], [0x23, 0], [0x22, 0], [0x21, 0],
                         [0x20, 0], [0x1C, 0], [0x1F, 1]]
    cases = []
    for mode in [0, 1]:
        for delay in [0, 1000, 0xFFFFF]:
            for integration in [0, 100000, 32000000]:
                writes.clear()
                em.run(0x7856B8, OBJECTS, mode, delay, integration, 1)
                require(writes == external_expected, "External native command program changed")
                cases.append({"mode": mode, "delay": delay, "integration": integration})
    normal = []
    for mode in [0, 1]:
        for integration in [0, 100000]:
            writes.clear()
            em.run(0x7856B8, OBJECTS, mode, 1000, integration, 0)
            require([0x1F, 1] not in writes and writes[-1] == [0x1C, 1],
                    "Native non-external negative control entered external one-shot path")
            normal.append({"mode": mode, "integration": integration, "writes": writes[:]})
    return {"external_cases": cases, "external_writes": external_expected,
            "non_external_negative_controls": normal, "instructions": em.instructions,
            "limitation": "Register writes are intercepted; no electrical timing or sensor behavior modeled"}


def wait_delivery(image):
    em = Emulator(image)
    em.allowed = [(0x713C6C, 0x713D40), (0x6BEBC8, 0x6BEBE0), (0x7139AC, 0x7139D0)]
    thread, wrapper, target, other = [OBJECTS + n for n in [0, 0x400, 0x800, 0xC00]]
    calls = []
    em.stubs = {0x6BECB8: lambda: em.ret(), 0x6BED04: lambda: em.ret(),
                0x7144A8: lambda: em.ret(0)}

    def record(name):
        calls.append(name)
        em.ret()

    em.stubs[0x7104D8] = lambda: record("enqueue-other-event")
    em.stubs[0x40AD80] = lambda: record("notify-condition-variable")
    rows = []
    for event in [other, target]:
        calls.clear()
        em.put(thread + 0x90, "<QQ", target, 0)
        em.put(wrapper + 0x18, "<Q", event)
        em.run(0x713C6C, thread, wrapper)
        predicate = em.run(0x7139AC, thread)
        require(predicate == int(event == target), "Unexpected event wait predicate")
        require(("enqueue-other-event" in calls) == (event != target), "Wrong event queue route")
        rows.append({"event": "awaited" if event == target else "different",
                     "wait_predicate": bool(predicate), "calls": calls[:]})
    return {"cases": rows, "instructions": em.instructions,
            "limitation": "No actual threading, timeout, exception, forced-stop or thermal path executed"}


def snapshot_poll_contract(image):
    """Execute stock wait bookkeeping; the OS wait and event counters are stubs.

    A future cancel-aware poll must reuse a live snapshot. In particular, a
    timeout must clear the thread target without consuming a later completion.
    These cases check the actual original wait body, not an invented loop.
    """
    em = Emulator(image)
    em.allowed = [(0x713A18, 0x713BB0)]
    thread, snapshot = OBJECTS, OBJECTS + 0x800
    pending, consume, waits = [False], [], []
    completion_during_wait = [False]
    em.stubs = {pc: (lambda: em.ret()) for pc in
                [0x70FAFC, 0x7145D0, 0x6BECB8, 0x6BED04, 0x714624, 0x710E2C]}

    def check_pending():
        require(em.u.reg_read(UC_ARM64_REG_X0) == snapshot, "Wrong snapshot queried")
        em.ret(int(pending[0]))

    def consumed():
        require(em.u.reg_read(UC_ARM64_REG_X0) == snapshot, "Wrong snapshot consumed")
        consume.append(snapshot)
        pending[0] = False
        em.ret()

    def condition():
        require(em.get(thread + 0x90, "<Q") == snapshot, "Wait target not installed")
        require(em.get(thread + 0x98, "<Q") == 0, "Previous result was not cleared")
        waits.append(completion_during_wait[0])
        if completion_during_wait[0]:
            em.put(thread + 0x98, "<Q", snapshot)
            pending[0] = True
        em.ret(int(completion_during_wait[0]))

    em.stubs.update({0x714490: check_pending, 0x710864: consumed, 0x7141E4: condition})
    rows = []
    for label, already_pending, completes in [
        ("timeout", False, False),
        ("second_timeout_same_snapshot", False, False),
        ("completion_between_polls", True, False),
        ("completion_during_wait", False, True),
        ("no_duplicate_completion", False, False),
    ]:
        pending[0] = already_pending
        completion_during_wait[0] = completes
        before_c, before_w = len(consume), len(waits)
        result = em.run(0x713A18, thread, 100, snapshot)
        expected = snapshot if already_pending or completes else 0
        require(result == expected, "Stock wait result mismatch")
        require(em.get(thread + 0x90, "<Q") == 0, "Stock wait retained target")
        require(len(consume) - before_c == int(expected != 0), "Wrong completion consumption")
        require(len(waits) - before_w == int(not already_pending), "Wrong pending fast path")
        rows.append({"case": label, "completed": result == snapshot,
                     "target_cleared": True, "consumed": len(consume)-before_c})
    return {"cases": rows, "instructions": em.instructions,
            "limitation": "OS timing and snapshot counter service are explicit stubs; no real thread race or hardware simulated"}


def native_plan_and_timeout(image):
    em = Emulator(image)
    em.allowed = [(0x7941F8, 0x7942B0), (0x788F00, 0x788F30)]
    cm, production, props = OBJECTS, OBJECTS + 0x10000, OBJECTS + 0x12000
    em.put(cm + 0x80F8, "<Q", production)
    em.put(production + 0x1A0, "<B", 0)  # Original production overrides disabled.
    plans = []
    for classification, expected in [(0, [1, 9, 0, 0]), (4, [6, 9, 0, 0]), (5, [8, 3, 9, 0])]:
        em.put(cm + 0x26FC, "<I", classification)
        em.run(0x7941F8, cm)
        actual = list(struct.unpack("<4I", em.u.mem_read(cm + 0x2718, 16)))
        require(actual == expected, "Unexpected native stage selection")
        plans.append({"classification": classification, "stages": actual})
    waits = []
    for extended in [0, 1]:
        for field434 in [0, 1, 2]:
            em.put(props + 0x434, "<I", field434)
            em.u.reg_write(UC_ARM64_REG_X24, props)
            em.u.reg_write(UC_ARM64_REG_X19, extended)
            em.run(0x788F00, end=0x788F30)
            timeout = em.u.reg_read(UC_ARM64_REG_X21)
            expected = (11000 if field434 == 1 else 10000) if extended else (2000 if field434 == 1 else 1000)
            require(timeout == expected, "Unexpected original flushing timeout")
            waits.append({"extended": bool(extended), "field_434": field434, "timeout_ms": timeout})
    return {"plans": plans, "waits": waits, "instructions": em.instructions}


def external_classification(image):
    em = Emulator(image)
    em.allowed = [(0x8F9B58, 0x8F9BC4), (0x41497C, 0x4149B0)]
    # Scoped mutex constructor/destructor only; execute the original bool read.
    em.stubs = {0x40C310: lambda: em.ret(), 0x40C340: lambda: em.ret()}
    interface, props, settings = OBJECTS, OBJECTS + 0x10000, OBJECTS + 0x12000
    em.put(STACK + 0x18, "<Q", interface)
    em.put(STACK + 0x38, "<Q", props)
    em.put(interface + 0x608, "<Q", settings)
    cases = []
    for field493 in [0, 1]:
        for electronic in [0, 1]:
            em.put(props + 0x493, "<B", field493)
            em.put(settings + 0x670 + 0xC0, "<B", electronic)
            em.run(0x8F9B58, end=0x8F9BC4)
            actual = em.get(props + 0x494, "<B")
            require(actual == int(not field493 and not electronic), "External classification mismatch")
            require(em.get(props + 0x429, "<B") == 1 - actual, "Companion classification mismatch")
            cases.append({"field_493": field493, "electronic_shutter": bool(electronic),
                          "field_494_external": bool(actual)})
    return {"cases": cases, "instructions": em.instructions}


def iq3_inspect(data):
    require(len(data) == 4729164 and sha(data) == IQ3_SHA, "Exact IQ3 MainCode identity mismatch")
    records = []
    for off, want in [(0x476658, (0x1A7, "OnCCD")), (0x4766B8, (0x1AE, "OneShotTrigger"))]:
        rec = struct.unpack_from("<6I", data, off)
        p = rec[-1] - 0x90000000
        name = data[p:data.index(0, p)].decode("ascii")
        require((rec[0], name) == want, "Unexpected IQ3 register descriptor")
        records.append({"file_offset": hex(off), "id": hex(rec[0]), "name": name})
    windows = {}
    for name, start, end in [("prepare", 0x901D86E0, 0x901D88C8),
                             ("unprepare", 0x901D88C8, 0x901D8948),
                             ("prepare_exposure", 0x901D8948, 0x901D8A70)]:
        windows[name] = {"start_va": hex(start), "end_va_exclusive": hex(end),
                         "sha256": sha(data[start - 0x90000000:end - 0x90000000])}
    return {"main_code_version": "9.10.45", "bytes": len(data), "sha256": sha(data),
            "architecture": "ARM32; not IQ4 AArch64", "registers": records, "windows": windows,
            "executed": False, "addresses_portable_to_IQ4": False}


def inspect(stock, iq3=None):
    image = Image(stock)
    corrupted = bytearray(image.data)
    corrupted[0x388F58] ^= 1
    try:
        validate_identity(corrupted, len(image.data), IQ4_SHA)
    except ValueError:
        corrupted_input_rejected = True
    else:
        raise ValueError("Damaged-input negative control was accepted")
    windows = {name: {"start_va": hex(a), "end_va_exclusive": hex(b),
                      "sha256": sha(image.span(a, b - a))} for name, (a, b) in WINDOWS.items()}
    names = {}
    for name in ["CAPTURE_ONE_SHOT_TRIGGER", "CAPTURE_CMD_FLUSH_EN", "CAPTURE_HOST_READY"]:
        p = image.data.index(name.encode() + b"\0")
        pointer = struct.pack("<Q", image.file_va(p))
        hits, pos = [], 0
        while (pos := image.data.find(pointer, pos)) >= 0:
            hits.append(pos)
            pos += 1
        require(len(hits) == 1, "Ambiguous native register descriptor")
        off = hits[0] - 24
        record = struct.unpack_from("<6IQ", image.data, off)
        names[name] = {"id": hex(record[0]), "descriptor_va": hex(image.file_va(off)),
                       "string_va": hex(image.file_va(p))}
    return {
        "schema": "iq4_external_shutter_preparation_native_audit_v1",
        "level": "static plus limited host emulation of original instructions",
        "camera_accessed": False, "firmware_modified": False, "hardware_acceptance": False,
        "stock_sha256": sha(image.data), "script_sha256": sha(Path(__file__).read_bytes()),
        "corrupted_input_rejected": corrupted_input_rejected,
        "unicorn_version": unicorn.__version__, "capstone_version": capstone.__version__,
        "windows": windows, "native_register_descriptors": names,
        "trigger_program": trigger_program(image), "event_delivery": wait_delivery(image),
        "snapshot_poll_contract": snapshot_poll_contract(image),
        "stage_plan_and_timeouts": native_plan_and_timeout(image),
        "external_classification": external_classification(image),
        "IQ3_reference": iq3_inspect(iq3.read_bytes()) if iq3 else None,
        "result": "PASS; not continuous-armed or recovery proof",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock", type=Path, default=ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin")
    parser.add_argument("--iq3-main", type=Path)
    parser.add_argument("--iq3-package", type=Path, help="Optional original CameraSystem4.02.7.fwp identity check")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    report = inspect(args.stock, args.iq3_main)
    if args.iq3_package:
        data = identity(args.iq3_package, 63070979, FWP_SHA)
        components = []
        with ZipFile(BytesIO(data)) as outer:
            for member in ["IQB5.10.1.FWR", "IQC3.06.1.FWR"]:
                fwr = outer.read(member)
                with ZipFile(BytesIO(fwr)) as inner:
                    main_code = inner.read("MainCode.bin")
                inspected = iq3_inspect(main_code)
                components.append({"member": member, "bytes": len(fwr), "sha256": sha(fwr),
                                   "MainCode_sha256": inspected["sha256"]})
                if report["IQ3_reference"]:
                    require(report["IQ3_reference"] == inspected, "IQ3 extracted and package inputs differ")
                report["IQ3_reference"] = inspected
        report["IQ3_package"] = {"name": "CameraSystem4.02.7.fwp", "bytes": len(data),
                                 "sha256": sha(data), "components": components}
    text = json.dumps(report, indent=2, ensure_ascii=False) + "\n"
    if args.output:
        args.output.write_text(text)
    else:
        print(text, end="")


if __name__ == "__main__":
    main()
