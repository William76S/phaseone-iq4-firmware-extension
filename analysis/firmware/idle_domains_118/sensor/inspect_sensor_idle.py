#!/usr/bin/env python3
"""Exact-stock, offline sensor power/sleep lifetime evidence. No hardware I/O."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
SHA = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"
RANGES = [
    ("sensor_power_request_and_bookkeeping", 0x79c748, 0x79c950),
    ("sensor_wake_preparation", 0x79c950, 0x79ca50),
    ("sensor_prepare_and_release", 0x79ca50, 0x79cb08),
    ("capture_lv_resume_intent", 0x79cca8, 0x79cd2c),
    ("capture_plan_before_cleanup", 0x79cd88, 0x79cdb0),
    ("sensor_timer_dispatch", 0x79cf1c, 0x79cf4c),
    ("completion_power_retention_gate", 0x79cfa8, 0x79cfc4),
    ("completion_deferred_release", 0x79d128, 0x79d13c),
    ("capture_wake_if_needed", 0x79d24c, 0x79d258),
    ("completion_immediate_release", 0x79d278, 0x79d29c),
    ("lv_thread_release_tail", 0x79e744, 0x79e764),
    ("lv_stop_wait_and_release", 0x79e838, 0x79e8a4),
    ("hardware_class_gate", 0x44dc84, 0x44dce0),
    ("input_reset_wrapper", 0x782228, 0x782234),
    ("sleep_wake_with_resource_ordering", 0x786080, 0x7861b8),
    ("capture_sleep_caller", 0x79c128, 0x79c168),
    ("capture_wake_caller", 0x79ba34, 0x79ba80),
    ("capture_abort_wake_caller", 0x79bac4, 0x79baec),
    ("imx411_sleep_entry", 0x81f9dc, 0x81fa48),
    ("imx411_sensor_sleep_and_external_control", 0x81fc84, 0x81fdc0),
    ("sensor_register_transport", 0x80e9a4, 0x80ea98),
    ("black_reference_mapping", 0x6a94ac, 0x6a95bc),
]
CALLS = {
    0x79c980: 0x79c748, 0x79c974: 0x782228,
    0x79c85c: 0x77cee0, 0x79c8e8: 0x77cee0,
    0x79caf4: 0x79c748, 0x79cae8: 0x782228,
    0x79cf34: 0x782228, 0x79cf40: 0x79c748,
    0x79d294: 0x79c748, 0x79d288: 0x782228,
    0x79d134: 0x715948, 0x79cd94: 0x79c3c8,
    0x79e75c: 0x79c748, 0x79e894: 0x79c748,
    0x786118: 0x8ca888, 0x786120: 0x785ef0,
    0x79ba78: 0x786080, 0x79badc: 0x786080, 0x79c15c: 0x786080,
    0x81fcb4: 0x80e9a4, 0x81fdb4: 0x80e9a4,
}
STRINGS = {
    "sensor_timer": 0xd73cf8, "ready_timeout": 0xd74488,
    "ready_trace": 0xd744c8, "GTH_ready_error": 0xd74530,
    "imx411_source": 0xd8fb78, "imx411_enter": 0xd8fc00,
    "imx411_exit": 0xd8fc20, "resource_client_name": 0xc45980,
}


def digest(x):
    return hashlib.sha256(x).hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--input", type=Path, default=ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin")
    ap.add_argument("--output", type=Path, default=Path(__file__).with_name("SENSOR_IDLE.json"))
    args = ap.parse_args()
    data = args.input.read_bytes()
    if len(data) != 11874544 or digest(data) != SHA:
        raise SystemExit("Exact original User identity mismatch")
    ph = struct.unpack_from("<Q", data, 32)[0]
    size, count = struct.unpack_from("<HH", data, 54)
    loads = [p for i in range(count) if (p := struct.unpack_from("<IIQQQQQQ", data, ph + i * size))[0] == 1]

    def span(a, n):
        for p in loads:
            if p[3] <= a and a + n <= p[3] + p[5]:
                o = p[2] + a - p[3]
                return data[o:o+n]
        raise ValueError(hex(a))

    def string(a):
        return span(a, 200).split(b"\0")[0].decode("ascii")

    calls = []
    for a, target in CALLS.items():
        word = int.from_bytes(span(a, 4), "little")
        assert word >> 26 == 0b100101, hex(a)
        imm = word & 0x3ffffff
        if imm & (1 << 25):
            imm -= 1 << 26
        assert a + 4 * imm == target, hex(a)
        calls.append({"site": hex(a), "target": hex(target), "hex": span(a, 4).hex()})
    # Bind key conditions, no symbol-name-only conclusions.
    pins = {
        "completion_skips_off_for_LV_resume_intent": (0x79cfac, "c0000035"),
        "off_asserts_sensor_reference_reset": (0x79c8e0, "22008052"),
        "on_deasserts_sensor_reference_reset": (0x79c854, "02008052"),
        "deferred_ms": (0x79d130, "017d8052"),
        "off_request_41c_opposite_boolean": (0x79c7a8, "a5020052"),
    }
    pinned = []
    for name, (a, expected) in pins.items():
        actual = span(a, 4).hex()
        assert actual == expected, (name, hex(a), actual, expected)
        pinned.append({"name": name, "site": hex(a), "hex": actual})
    vtables = []
    for name, a, target in [("IMX211", 0xd8dda0, 0x813674), ("IMX461", 0xd8eee8, 0x818f10), ("IMX411", 0xd90030, 0x81f9dc)]:
        assert struct.unpack("<Q", span(a, 8))[0] == target
        vtables.append({"sensor": name, "slot_address": hex(a), "function": hex(target), "slot_offset": 8})
    registers = []
    for a in [0xf5f4d8, 0xf5f518, 0xf5f0d8]:
        reg, index, _, _, mask, shift, label = struct.unpack("<6IQ", span(a, 32))
        registers.append({"descriptor": hex(a), "id": hex(reg), "index": hex(index), "mask": hex(mask), "shift": shift, "name": string(label)})
    source = ROOT / "tools/firmware/power_policy_117/native.cpp"
    text = source.read_text()
    for token in ["s.mask==0 && s.requested==0 && s.actual==0", "State a[3],b[3]", "!same(a[i],b[i])"]:
        assert token in text
    result = {
        "schema": "iq4.sensor-idle118.static.v1",
        "validation_level": "offline exact-stock instruction and production-source inspection only",
        "input": {"name": args.input.name, "size": len(data), "sha256": SHA},
        "camera_accessed": False, "production_modified": False,
        "generator_sha256": digest(Path(__file__).read_bytes()),
        "windows": [{"name": name, "start": hex(a), "end_exclusive": hex(z), "sha256": digest(span(a, z-a)), "hex": span(a, z-a).hex()} for name, a, z in RANGES],
        "verified_calls": calls, "verified_conditions": pinned,
        "sensor_sleep_vtables": vtables, "register_descriptors": registers,
        "strings": {n: {"va": hex(a), "value": string(a)} for n, a in STRINGS.items()},
        "dvfs_source": {"path": str(source.relative_to(ROOT)), "sha256": digest(source.read_bytes()), "observes": ["Working", "PL", "PL_MGT_EN"], "does_not_observe": ["CM+0x8116 sensor-prepared byte", "CM+0x8111 power-request bookkeeping", "sensor-power rails", "sensor internal sleep state"]},
        "findings": [
            "Capture completion contains immediate or 1000-ms deferred sensor-power-off paths, except when native LV resume-intent retains preparation.",
            "Off first asserts IMAGER_INPUT_RESET and SENSOR_REF_CLK_RESET, submits platform power-control register requests, waits 7 ms, then clears software bookkeeping. No physical power-off verification is established by this window.",
            "On reverses the platform request, waits up to 200 ms for ready, deasserts reference reset; hardware classes 30..33 additionally wait for GTH power-good.",
            "The power-ready timeout branch logs and rejoins the normal bookkeeping path. Thus the Boolean is not independent power-rail measurement.",
            "CM sensor-prepared/power bookkeeping is separate from Working/PL/GTH API state; a DVFS idle acceptance does not alone prove sensor power-off.",
            "Existing IMX411 sleep/wake is a multi-register sequence with native resource release/acquire ordering; it is not a safe arbitrary idle clock switch.",
            "No specific missing sensor clock-off call, unsafe persistent sensor owner, or safe new sensor power mutation has been demonstrated by static inspection.",
        ],
        "next_observation": ["Read bounded validated CM flags +0x8111/+0x8112/+0x8113/+0x8116 alongside three native resource states, without performing register reads that wake PL.", "Count native sensor on/off and timeout transitions if a diagnostic firmware is separately built; never infer watts from the counters.", "Preserve RAW, Black Ref generation/reuse settings and native LV resume/order; do not force sleep during preparation/capture/Black Ref."]
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n")
    print(json.dumps({"result": "PASS", "windows": len(RANGES), "verified_calls": len(calls), "output_sha256": digest(args.output.read_bytes())}))


if __name__ == "__main__":
    main()
