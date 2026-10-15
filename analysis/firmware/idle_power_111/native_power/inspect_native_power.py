#!/usr/bin/env python3
"""Read-only, exact-stock evidence for IQ4 Idle PL/GTH/sensor actions.

This never opens hardware and does not infer measured power from software state.
Only selected code windows and named register descriptors are retained.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
EXPECTED = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
WINDOWS = [
    ("Working_Idle_dispatch", 0x8CE634, 0x8CE778),
    ("HDMI_Ethernet_setting_flags", 0x8CE9E8, 0x8CEA5C),
    ("ordered_power_requests_and_releases", 0x8CEA5C, 0x8CEDA8),
    ("last_client_release_mask", 0x8CA7E8, 0x8CA850),
    ("PL_requested_state_worker", 0x78C020, 0x78C0EC),
    ("PL_power_up", 0x78C238, 0x78C33C),
    ("PL_power_down", 0x78C33C, 0x78C4A0),
    ("PMU_request_release_wrappers", 0x8CF5C4, 0x8CF644),
    ("PL_register_access_disable_and_drain", 0x8D0BE8, 0x8D0CCC),
    ("PL_register_access_enable", 0x8D0BA0, 0x8D0BE8),
    ("PL_resume_minimum_off_time_and_load", 0x78CE40, 0x78CFB8),
    ("GTH_power_control_binding", 0x41D464, 0x41D4F0),
    ("GTH_control_off", 0x8CD27C, 0x8CD2D0),
    ("ioexp_bit_set_clear", 0x7B1468, 0x7B14D4),
    ("hardware_MIO_66_binding", 0x441EC0, 0x441ED8),
    ("hardware_ioexp_bit3_binding", 0x4422A8, 0x4422BC),
    ("sensor_power_control", 0x79C748, 0x79C950),
    ("sensor_power_prepare_deferred_timer", 0x79CA50, 0x79CB08),
    ("sensor_deferred_off_handler", 0x79CF1C, 0x79CF4C),
    ("sensor_input_reset_wrapper", 0x782228, 0x782234),
    ("PL_skip_flag_read", 0x41D3EC, 0x41D408),
    ("PL_thread_ctor_parameters", 0x41DAF4, 0x41DB48),
    ("PL_skip_flag_member", 0x78BEBC, 0x78BEC8),
]
STRINGS = {
    "request_node_command": 0xDB73A0,
    "release_node_command": 0xDB73B8,
    "PMU_interface": 0xDB7238,
    "PL_poweroff_timeout": 0xC473B0,
    "NODE_PL_release_trace": 0xC473D8,
    "fpga_manager_option": 0xC474E0,
    "request_node_before_fpga_manager_option": 0xC47758,
    "PL_MGT_EN_ioexp": 0x9F4DE8,
    "PL_MGT_EN": 0x9F4DF8,
    "debug_skip_file": 0xC35C50,
    "debug_skip_description": 0xC35C68,
    "deferred_sensor_power_down": 0xD73CF8,
}
REGISTERS = {
    "GTH_power_good": 0xF595D8,
    "GTH_front_end_power_mode": 0xF5F098,
    "sensor_input_reset": 0xF5F4D8,
    "sensor_reference_clock_reset": 0xF5F518,
}
CALLS = {
    0x8CEB10: 0x8CA888, 0x8CEB6C: 0x8CA888,
    0x8CEBA4: 0x8CA708, 0x8CED98: 0x8CA708,
    0x78C390: 0x8D0BE8, 0x78C410: 0x8CF5C4,
    0x78C474: 0x8CF604, 0x78C494: 0x8CB66C,
    0x78C258: 0x78CD6C, 0x78C31C: 0x8D0BA0,
    0x78C32C: 0x8CB66C, 0x79CF40: 0x79C748,
    0x79C8E8: 0x77CEE0,
}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--input", type=Path, default=ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin")
    ap.add_argument("--output", type=Path, default=Path(__file__).with_name("NATIVE_POWER.json"))
    args = ap.parse_args()
    data = args.input.read_bytes()
    if len(data) != 11874544 or sha(data) != EXPECTED:
        raise SystemExit("Exact original User identity mismatch")
    phoff = struct.unpack_from("<Q", data, 32)[0]
    phsize, phcount = struct.unpack_from("<HH", data, 54)
    loads = [p for i in range(phcount) if (p := struct.unpack_from("<IIQQQQQQ", data, phoff + phsize * i))[0] == 1]

    def span(a, n):
        for p in loads:
            if p[3] <= a and a + n <= p[3] + p[5]:
                offset = p[2] + a - p[3]
                return data[offset:offset + n]
        raise ValueError(f"Non-file-backed address {a:#x}")

    def string(a):
        return span(a, 256).split(b"\0", 1)[0].decode("ascii")

    windows = []
    for name, a, end in WINDOWS:
        blob = span(a, end - a)
        windows.append({"name": name, "start": hex(a), "end_exclusive": hex(end),
                        "sha256": sha(blob), "hex": blob.hex()})
    calls = []
    for a, target in CALLS.items():
        raw = span(a, 4)
        word = int.from_bytes(raw, "little")
        if target is not None:
            assert word >> 26 == 0b100101, hex(a)
            imm = word & 0x3FFFFFF
            imm -= (1 << 26) if imm & (1 << 25) else 0
            assert a + imm * 4 == target, hex(a)
        calls.append({"va": hex(a), "hex": raw.hex(),
                      "bl_target": hex(target) if target is not None else None})
    registers = {}
    for name, a in REGISTERS.items():
        raw = span(a, 32)
        reg_id, index, reserved0, reserved1, mask, shift, label = struct.unpack("<6IQ", raw)
        registers[name] = {"descriptor_va": hex(a), "hex": raw.hex(), "reg_id": hex(reg_id),
                           "register_index": hex(index), "mask": hex(mask), "shift": shift,
                           "label_va": hex(label), "label": string(label)}
    debug_descriptor = span(0xF56648, 40)
    assert struct.unpack_from("<I", debug_descriptor)[0] == 0x21
    assert struct.unpack_from("<Q", debug_descriptor, 8)[0] == STRINGS["debug_skip_file"]
    result = {
        "schema": "iq4.native-idle-power.static.v1",
        "validation_level": "exact-stock static disassembly and direct branch verification only",
        "input": {"name": args.input.name, "size": len(data), "sha256": sha(data)},
        "scope": "User Working/Idle to PL/GTH and sensor actions; no device, no writes, no bitstream changes",
        "windows": windows, "verified_call_sites": calls,
        "strings": {n: {"va": hex(a), "text": string(a)} for n, a in STRINGS.items()},
        "register_descriptors": registers,
        "debug_skip_descriptor": {"va": "0xf56648", "hex": debug_descriptor.hex()},
        "limits": [
            "PMU release and power-control writes are software actions, not a measurement of physical rail state or watts.",
            "Working/Idle resource ownership is not whole-system suspend; Linux/PS/DDR/display may remain active.",
            "PowerManager releases only its own client; other owners, drain timeout, HDMI, and debug skip can retain resources.",
            "No evidence here establishes which individual ISP/PLL clocks are gated inside the opaque FPGA bitstream.",
            "The sensor deferred-off path is separate from PowerManager Idle and must not be equated with every idle transition.",
        ],
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n")
    print(json.dumps({"result": "PASS", "output": str(args.output), "sha256": sha(args.output.read_bytes()),
                      "windows": len(windows), "calls": len(calls)}))


if __name__ == "__main__":
    main()
