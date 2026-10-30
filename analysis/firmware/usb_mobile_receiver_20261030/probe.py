#!/usr/bin/env python3
"""Inspect IQ4 USB descriptors offline; never opens or modifies a device.

Run with build/native-audit-env/bin/python. A bounded static interpreter
follows only the initial, call-free descriptor assignments. No JIT or native
execution is used. This is not USB enumeration or a transfer test.
"""
import hashlib
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM
from capstone.arm64_const import ARM64_OP_REG, ARM64_OP_IMM


ROOT = Path(__file__).resolve().parents[3]
SOURCE = ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin"
EXPECTED_SHA = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
START, STOP = 0x8EFB08, 0x8EFDEC
OBJECT, STACK = 0x2000000, 0x2100000


def main():
    raw = SOURCE.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == EXPECTED_SHA
    phoff = struct.unpack_from("<Q", raw, 32)[0]
    phsize, phcount = struct.unpack_from("<HH", raw, 54)
    segments = [struct.unpack_from("<IIQQQQQQ", raw, phoff + i * phsize)
                for i in range(phcount)]

    def span(address, length):
        for seg in segments:
            if seg[0] == 1 and seg[3] <= address and address + length <= seg[3] + seg[5]:
                offset = seg[2] + address - seg[3]
                return raw[offset:offset + length]
        raise ValueError(f"Not in an original file-backed segment: {address:#x}")

    regs, memory = {"x0": OBJECT, "sp": STACK + 0xF000}, {}
    decoder = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
    decoder.detail = True
    visits = []

    def reg_name(reg):
        name = decoder.reg_name(reg)
        return "x" + name[1:] if name.startswith("w") else name

    def get_reg(reg):
        name = reg_name(reg)
        return 0 if name == "xzr" else regs.get(name, 0)

    def set_reg(reg, value):
        name = reg_name(reg)
        if name != "xzr":
            mask = (1 << (32 if decoder.reg_name(reg).startswith("w") else 64)) - 1
            regs[name] = value & mask

    def value(operand):
        if operand.type == ARM64_OP_REG:
            return get_reg(operand.reg)
        assert operand.type == ARM64_OP_IMM
        return operand.imm

    def read(address, size):
        if OBJECT <= address and address + size <= OBJECT + 0x1000 or STACK <= address and address + size <= STACK + 0x10000:
            return bytes(memory.get(address + i, 0) for i in range(size))
        return span(address, size)

    def write(address, size, number):
        assert OBJECT <= address and address + size <= OBJECT + 0x1000 or STACK <= address and address + size <= STACK + 0x10000
        for i, byte in enumerate((number & ((1 << (size * 8)) - 1)).to_bytes(size, "little")):
            memory[address + i] = byte

    for insn in decoder.disasm(span(START, STOP - START), START):
        assert insn.address == START + 4 * len(visits)
        visits.append(insn.address)
        op, args = insn.mnemonic, insn.operands
        if op in ("mov", "adrp"):
            set_reg(args[0].reg, value(args[1]))
        elif op in ("add", "sub"):
            set_reg(args[0].reg, value(args[1]) + (1 if op == "add" else -1) * value(args[2]))
        elif op in ("str", "strb", "strh", "stur", "sturh", "ldr", "ldur", "stp", "ldp"):
            pair = op in ("stp", "ldp")
            mem = args[2 if pair else 1].mem
            assert mem.index == 0
            address = get_reg(mem.base) + mem.disp
            size = 1 if op == "strb" else 2 if op in ("strh", "sturh") else 4 if decoder.reg_name(args[0].reg).startswith("w") else 8
            for i in range(2 if pair else 1):
                if op.startswith("st"):
                    write(address + i * size, size, get_reg(args[i].reg))
                else:
                    set_reg(args[i].reg, int.from_bytes(read(address + i * size, size), "little"))
            if insn.writeback:
                assert pair and len(args) == 3  # only pre-indexed STP in this prefix
                set_reg(mem.base, address)
        else:
            raise AssertionError(f"Unsupported instruction {insn.address:#x}: {op}")
    assert START + 4 * len(visits) == STOP

    def descriptors(offset, length, speed):
        data = read(OBJECT + offset, length)
        items, pos = [], 0
        while pos < length:
            size, kind = data[pos:pos + 2]
            assert size >= 2 and pos + size <= length
            part = data[pos:pos + size]
            if kind == 4:
                assert size == 9
                items.append({"kind": "interface", "number": part[2],
                              "alternate": part[3], "endpoints": part[4],
                              "class": part[5], "subclass": part[6],
                              "protocol": part[7]})
            elif kind == 5:
                assert size == 7
                items.append({"kind": "endpoint", "address": hex(part[2]),
                              "transfer_type": part[3] & 3,
                              "max_packet_size": int.from_bytes(part[4:6], "little")})
            elif kind == 48:
                assert size == 6
                items.append({"kind": "superspeed_companion", "max_burst": part[2]})
            else:
                raise AssertionError(f"Unexpected descriptor type: {kind}")
            pos += size
        assert items[0]["class"] == 255 and items[0]["endpoints"] == 4
        assert data[:9] == bytes((9, 4, 0, 0, 4, 255, 1, 1, 1))
        if speed == "super":
            assert data == span(0xDC0918, 61)
        endpoints = [item for item in items if item["kind"] == "endpoint"]
        assert [item["address"] for item in endpoints] == ["0x81", "0x1", "0x82", "0x2"]
        assert all(item["transfer_type"] == 2 for item in endpoints)
        return {"speed": speed, "constructor_object_offset": hex(offset),
                "descriptor_sha256": hashlib.sha256(data).hexdigest(), "items": items}

    report = {
        "schema": "iq4_usb_mobile_receiver_feasibility_v1",
        "date": "2026-10-30",
        "scope": "Self-developed phone app, direct USB, automatically receive extension-generated JPEGs; Wi-Fi excluded.",
        "evidence_level": "original_binary_static_inspection_and_bounded_descriptor_assignment_interpretation",
        "source": {"file": str(SOURCE.relative_to(ROOT)), "sha256": EXPECTED_SHA},
        "constructor": {"start": hex(START), "stop_before_first_call": hex(STOP),
                        "sha256": hashlib.sha256(span(START, STOP - START)).hexdigest(),
                        "statically_interpreted_instructions": len(visits)},
        "descriptors": [descriptors(8, 37, "full"), descriptors(0x2D, 37, "high"),
                        descriptors(0x52, 61, "super")],
        "assessment": {
            "android": "Preferred first prototype: public USB Host API exposes interface claiming and bulk I/O after user permission. IQP session/channel/host-storage and transfer acknowledgments still need implementation and real-device validation.",
            "iphone": "Existing IQP interface is vendor-specific, not standard PTP. ImageCaptureCore PTP pass-through does not establish access to it. A new functioning PTP gadget/transfer service is a possible separate firmware project, not a descriptor-only change or a proven implementation.",
            "existing_jpeg_path": "tether_jpeg_97 routes fresh JPEGs through native IQP. Existing 7.0.28 observation covers one 4K IIQ+JPEG capture with Capture One; it does not validate Android or current production firmware.",
            "sdk": "Public Phase One SDK lists Windows and Linux, not native Android/iOS support; Linux ARM64 alone does not prove Android binary compatibility.",
            "latency": "End-to-end latency includes in-camera JPEG generation, USB transfer and phone persistence/display. No phone throughput or latency was measured.",
        },
        "local_references": [
            "tools/firmware/tether_jpeg_97/README.md",
            "analysis/firmware/jpeg_host_transfer/IQ4_FRESH_TRANSFER.md",
            "analysis/firmware/jpeg_host_transfer/IQP_FORMAT_SIGNAL_7_0_28.md",
            "analysis/firmware/iphone_usb_141/README.md",
        ],
        "external_references": [
            "https://developer.android.com/develop/connectivity/usb/host",
            "https://developer.android.com/reference/android/hardware/usb/UsbDeviceConnection",
            "https://developer.apple.com/documentation/imagecapturecore",
            "https://developer.apple.com/documentation/imagecapturecore/iccameradevice/requestsendptpcommand(_:outdata:completion:)",
            "https://developer.apple.com/documentation/driverkit",
            "https://developer.apple.com/documentation/externalaccessory",
            "https://www.usb.org/defined-class-codes",
            "https://developer.phaseone.com/sdk/",
        ],
        "limitations": [
            "No camera or phone was opened, connected, configured, or modified.",
            "The static interpreter uses synthetic object/stack memory and stops before any function call. Unicorn JIT was unavailable in the restricted execution environment; no Unicorn result is claimed.",
            "Endpoint addresses are pre-bind descriptors; an app must inspect actual enumerated interfaces and endpoints.",
            "No USB enumeration, IQP handshake, firmware deployment, app build, JPEG transfer, disconnect recovery, or speed test occurred.",
        ],
    }
    print(json.dumps(report, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
