#!/usr/bin/env python3
"""Offline IQ4 buzzer path audit; emulates only the tone helper with stubbed I/O.

Run with build/native-audit-env/bin/python. No device, file output, register I/O,
security data, or audio playback. JSON is written only to stdout.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import capstone
import unicorn
from unicorn import arm64_const as a64

ROOT = Path(__file__).resolve().parents[3]
STOCK_SHA = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"


class Image:
    def __init__(self, path):
        self.data = path.read_bytes()
        assert len(self.data) == 11874544
        assert hashlib.sha256(self.data).hexdigest() == STOCK_SHA
        phoff = struct.unpack_from("<Q", self.data, 32)[0]
        size, count = struct.unpack_from("<HH", self.data, 54)
        self.loads = [struct.unpack_from("<IIQQQQQQ", self.data, phoff + i * size)
                      for i in range(count)]

    def read(self, va, size):
        for p in self.loads:
            if p[0] == 1 and p[3] <= va and va + size <= p[3] + p[5]:
                start = p[2] + va - p[3]
                return self.data[start:start + size]
        raise ValueError(hex(va))

    def string(self, va):
        return self.read(va, 160).split(b"\0", 1)[0].decode("ascii")

    def disasm(self, start, end):
        return capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM).disasm(
            self.read(start, end - start), start)


def registers(image):
    # Exact native static constructor emits 110 IQ4 register descriptors.
    # Capture only literal argument construction, not a general disassembler VM.
    values, result = {}, []
    for ins in image.disasm(0x7a9424, 0x7aa3d0):
        args = ins.op_str.split(", ")
        if ins.mnemonic in ("mov", "adrp") and len(args) == 2 and args[1].startswith("#"):
            values[args[0]] = int(args[1][1:], 0)
        elif ins.mnemonic == "add" and len(args) == 3 and args[2].startswith("#") and args[1] in values:
            values[args[0]] = values[args[1]] + int(args[2][1:], 0)
        elif ins.mnemonic == "bl" and ins.op_str == "#0x7a6c00":
            result.append({"logical_id": values["w1"], "spi_address": values["w2"],
                           "name": image.string(values["x3"]), "access_class": values["w4"],
                           "initial_cache": values["w5"], "constructor_call": hex(ins.address)})
            for key in list(values):
                if key in {f"{width}{index}" for width in "xw" for index in range(6)}:
                    del values[key]
    assert len(result) == 110 and result[-1]["name"] == "Error"
    return result


def fields(image):
    # IQ4Igloo descriptor selected by factory(2), not the adjacent IxmIgloo map.
    header = image.read(0xf5a838, 56)
    name, register_table = struct.unpack_from("<QQ", header)
    count = struct.unpack_from("<I", header, 0x10)[0]
    table = struct.unpack_from("<Q", header, 0x20)[0]
    field_count = struct.unpack_from("<I", header, 0x28)[0]
    assert image.string(name) == "IQ4Igloo"
    assert (register_table, count, table, field_count) == (0x3fc1d78, 110, 0xf589d8, 243)
    result = []
    for index in range(field_count):
        va = table + index * 32
        ident, reg, unused0, unused1, mask, shift, label = struct.unpack("<6IQ", image.read(va, 32))
        result.append({"descriptor": hex(va), "id": ident, "register_id": reg,
                       "mask": hex(mask), "shift": shift, "name": image.string(label)})
    audio = [item for item in result if item["name"].startswith("AUDIO_")]
    assert [(x["id"], x["register_id"], x["mask"], x["shift"]) for x in audio] == [
        (7, 56, "0x1", 0), (5, 57, "0xff", 0), (6, 58, "0x3f", 0)]
    return audio


def emulate_tone(image, pitch, duration):
    """Execute native 0x8e54c8; intercept field writer and sleep before any I/O."""
    emu = unicorn.Uc(unicorn.UC_ARCH_ARM64, unicorn.UC_MODE_ARM)
    for address in (0x8e5000, 0x77c000, 0x710000, 0x1000000, 0x2000000):
        emu.mem_map(address, 0x1000)
    emu.mem_map(0x3000000, 0x10000)
    emu.mem_write(0x8e54c8, image.read(0x8e54c8, 0x559c - 0x54c8 + 4))
    # The helper only reads its own +0x20 pointer; the replacement is never dereferenced.
    emu.mem_write(0x2000020, struct.pack("<Q", 0x2000100))
    emu.reg_write(a64.UC_ARM64_REG_CPACR_EL1, 3 << 20)
    emu.reg_write(a64.UC_ARM64_REG_SP, 0x300f000)
    emu.reg_write(a64.UC_ARM64_REG_X0, 0x2000000)
    emu.reg_write(a64.UC_ARM64_REG_W1, pitch)
    emu.reg_write(a64.UC_ARM64_REG_W2, duration)
    emu.reg_write(a64.UC_ARM64_REG_LR, 0x1000000)
    calls = []

    def intercept(uc, pc, size, unused):
        if pc == 0x77cee0:
            assert uc.reg_read(a64.UC_ARM64_REG_X0) == 0x2000100
            calls.append({"field": uc.reg_read(a64.UC_ARM64_REG_W1),
                          "value": uc.reg_read(a64.UC_ARM64_REG_W2)})
        elif pc == 0x710a38:
            calls.append({"native_sleep_argument": uc.reg_read(a64.UC_ARM64_REG_W0)})
        else:
            assert 0x8e54c8 <= pc <= 0x8e559c, hex(pc)
            return
        uc.reg_write(a64.UC_ARM64_REG_PC, uc.reg_read(a64.UC_ARM64_REG_LR))

    emu.hook_add(unicorn.UC_HOOK_CODE, intercept)
    emu.emu_start(0x8e54c8, 0x1000000, count=1000)
    assert emu.reg_read(a64.UC_ARM64_REG_PC) == 0x1000000
    encoded = int(struct.unpack("<f", struct.pack("<f", pitch * struct.unpack("<f", bytes.fromhex("6666663e"))[0]))[0])
    expected = [] if pitch == 0 else [{"field": 5, "value": encoded & 255},
                                     {"field": 6, "value": (encoded >> 8) & 255},
                                     {"field": 7, "value": 1}]
    if duration:
        expected.append({"native_sleep_argument": duration})
    expected.append({"field": 7, "value": 0})
    assert calls == expected
    return {"pitch_argument": pitch, "duration_argument": duration, "calls": calls}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", type=Path, default=ROOT / "analysis/firmware/extracted/P1Linux_6.03.21.bin")
    args = parser.parse_args()
    image = Image(args.image)
    regs = registers(image)
    audio_fields = fields(image)
    audio_regs = [row for row in regs if row["name"].startswith("AUDIO_")]
    assert [(r["logical_id"], r["spi_address"]) for r in audio_regs] == [(56, 61), (57, 62), (58, 63)]
    assert image.string(0x9f40a0) == "/dev/spidev1.0"
    assert struct.unpack("<Q", image.read(0xdbdb70, 8))[0] == 0x8e54c8
    assert struct.unpack("<Q", image.read(0x9f1a80, 8))[0] == 0x4121c4
    assert struct.unpack("<Q", image.read(0xc40338, 8))[0] == 0x76d418
    ranges = [("application_spi_and_iq4_table_binding", 0x419368, 0x419474),
              ("application_buzzer_binding", 0x41dff8, 0x41e014),
              ("register_table_factory", 0x44af90, 0x44b084),
              ("buzzer_event_dispatch_and_three_tone_sequence", 0x8e51b0, 0x8e5430),
              ("iq4_tone_helper", 0x8e54c8, 0x8e55a0),
              ("field_writer", 0x77cee0, 0x77d018),
              ("masked_register_writer", 0x77c5e8, 0x77c874),
              ("iq4_register_constructor", 0x7a9424, 0x7aa3d0),
              ("two_byte_igloo_write", 0x4121c4, 0x412280),
              ("linux_spi_init", 0x76d1ec, 0x76d418),
              ("linux_spi_transfer", 0x76d418, 0x76d54c),
              ("native_sleep", 0x710a38, 0x710a64),
              ("sleep_nanosleep_call", 0x71111c, 0x7111d8)]
    result = {
        "stock_sha256": STOCK_SHA,
        "level": "offline exact-original analysis and isolated AArch64 helper emulation with stubbed I/O",
        "register_device": {"name": "IQ4Igloo", "path": "/dev/spidev1.0", "spi_bus_clock_configured_hz": 25000000,
                            "spi_mode": 3, "bits_per_word": 8,
                            "warning": "SPI bus clock is not an audio sample rate. Addresses are within the SPI peripheral, not CPU MMIO addresses."},
        "audio_fields": audio_fields,
        "audio_registers": audio_regs,
        "native_tone_protocol": {
            "entry": "0x8e54c8", "arguments": "this, unsigned pitch_parameter, unsigned duration",
            "parameter_conversion": "uint32(float32(pitch_parameter) * float32(0x3e666666)); split low 8 and high 6 valid bits",
            "sequence": "nonzero pitch: write fields 5,6; enable field7; optional native sleep; disable field7",
            "transport": "masked register update; physical write sends [7-bit SPI register address, 8-bit value] in one 2-byte ioctl transfer",
            "audio_data_buffer": False,
            "note": "The 14 bits encode a tone parameter; they do not establish 14-bit PCM audio. Actual electrical frequency and waveform require hardware/FPGA evidence."
        },
        "builtin_patterns": [{"va": hex(va), "parameter_duration_pairs": list(zip(*[iter(struct.unpack("<6I", image.read(va, 24)))] * 2))}
                             for va in range(0xdbda40, 0xdbdab8, 24)],
        "emulated_cases": [emulate_tone(image, pitch, duration) for pitch, duration in [(0, 50), (440, 50), (880, 50), (1000, 50), (1244, 50), (1760, 50), (4000, 15), (1000, 0)]],
        "map_scope": {"register_count_including_error": len(regs), "field_count_including_error": 243,
                      "audio_named_registers": len(audio_regs), "audio_named_fields": len(audio_fields),
                      "fifo_names_in_same_map": [r["name"] for r in regs if "FIFO" in r["name"]],
                      "audio_fifo_dma_sample_rate_or_duty_cycle_descriptor_found": False},
        "conclusion": "The exposed native path supports timed parameterized tones and tone sequences. It does not expose a PCM stream, sample FIFO/DMA, amplitude/duty-cycle control, or audio sample-rate setting. This path alone is insufficient for a WAV/MP3 player.",
        "unknowns": ["Exact physical transducer and analog circuit", "FPGA internal waveform generator implementation (PWM/DDS/other)",
                     "Undocumented hardware waveform/DMA capabilities outside this native register map", "Achievable tone-change timing and audible quality on real hardware"],
        "implementation_boundary": "A note-sequence/synthesized-tone feature is a distinct possible project, requiring lifecycle and device validation. Arbitrary waveform playback or reinterpreting the tone register as PCM is not established by these results.",
        "source_ranges": [{"name": name, "start": hex(start), "end_exclusive": hex(end), "sha256": hashlib.sha256(image.read(start, end-start)).hexdigest()}
                          for name, start, end in ranges],
        "tools": {"capstone": capstone.__version__, "unicorn": unicorn.__version__},
        "device_access": False,
    }
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
