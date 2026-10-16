#!/usr/bin/env python3
"""Reproduce exact IQ4 Boot CPUFreq read/write semantics without device access.

Requires Capstone. Original Boot/kernel bytes stay in memory; output contains
hashes, selected instruction evidence and callback identities only.
"""
import argparse
import bisect
import importlib.util
import io
import json
from pathlib import Path
import struct
import zipfile

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN

ROOT = Path(__file__).resolve().parents[3]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=Path(__file__).with_name('SETSPEED_BOOT_AUDIT.json'))
    args = parser.parse_args()
    spec = importlib.util.spec_from_file_location('cpufreq_probe115', ROOT / 'analysis/firmware/cpu_frequency_115/probe.py')
    probe = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(probe)
    raw = probe.checked('inputs/stock/IQ4_6.03.18.fwr', probe.FWR_SHA)
    with zipfile.ZipFile(io.BytesIO(raw)) as archive:
        boot = archive.read('Boot_4.00.13.bin')
    assert probe.sha(boot) == probe.BOOT_SHA
    part = struct.unpack_from('<16I', boot, 0x11c0)
    assert part[0] == part[1] == part[2] and sum(part) & 0xffffffff == 0xffffffff
    kernel = boot[part[8] * 4:part[8] * 4 + part[0] * 4]
    assert probe.sha(kernel) == probe.KERNEL_SHA
    symbols = probe.symbols(kernel)
    offsets = [s['offset'] for s in symbols]
    by_name = {s['name']: s['offset'] for s in symbols}
    by_offset = {s['offset']: s['name'] for s in symbols}
    decoder = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
    picked = ['show_speed', 'show_scaling_setspeed', 'store_scaling_setspeed',
              'cpufreq_set', 'cpufreq_userspace_policy_start', 'cpufreq_userspace_policy_limits',
              'show_scaling_cur_freq', 'show_cpuinfo_cur_freq', '__cpufreq_get',
              '__cpufreq_driver_target', 'cpufreq_notify_transition', 'arch_freq_get_on_cpu']
    functions = {}
    for name in picked:
        start = by_name[name]
        end = offsets[bisect.bisect_right(offsets, start)]
        instructions = []
        for instruction in decoder.disasm(kernel[start:end], start):
            row = {'offset': hex(instruction.address), 'instruction': instruction.mnemonic, 'args': instruction.op_str}
            if instruction.mnemonic in ('bl', 'b') and instruction.op_str.startswith('#'):
                row['target_symbol'] = by_offset.get(int(instruction.op_str[1:], 16))
            instructions.append(row)
        functions[name] = {'offset': hex(start), 'bytes': end - start,
                           'sha256': probe.sha(kernel[start:end]), 'instructions': instructions}
    exact = {(int(row['offset'], 16), row['instruction'], row['args'])
             for function in functions.values() for row in function['instructions']}
    required = [
        (0x595068, 'ldr', 'w2, [x0, #0x3c]'),
        (0x592800, 'ldr', 'x2, [x0, #0x50]'),
        (0x59280c, 'ldr', 'x2, [x2, #0x38]'),
        (0x59281c, 'blr', 'x2'),
        (0x594e74, 'ldr', 'x22, [x20, #0x58]'),
        (0x594eac, 'str', 'w21, [x22]'),
        (0x594eb8, 'mov', 'w2, #0'),
        (0x594ebc, 'bl', '#0x591ef8'),
        (0x5919a0, 'str', 'w0, [x20, #0x3c]'),
        (0x591db0, 'bl', '#0x591c70'),
        (0x591dc4, 'bl', '#0x3b250'),
    ]
    assert all(item in exact for item in required)
    callbacks = []
    for offset, name in [(0xcfbf20, 'show_speed'), (0xcfbf28, 'cpufreq_set')]:
        value, = struct.unpack_from('<Q', kernel, offset)
        assert value == probe.BASE + by_name[name]
        callbacks.append({'table_offset': hex(offset), 'symbol': name, 'kernel_offset': hex(by_name[name])})
    assert not any('#0x58' in row['args'] for row in functions['show_speed']['instructions'])
    report = {
        'schema': 'iq4_stock419_setspeed_binary_audit_v1',
        'evidence_level': 'offline_static_analysis', 'camera_accessed': False,
        'probe_sha256': probe.sha(Path(__file__).read_bytes()),
        'inputs': {'FWR_sha256': probe.FWR_SHA, 'Boot_sha256': probe.BOOT_SHA, 'Image_sha256': probe.KERNEL_SHA},
        'callbacks': callbacks, 'functions': functions,
        'conclusion': {
            'scaling_setspeed_read_source': 'policy->cur at policy+0x3c, not the saved userspace request',
            'hidden_userspace_request_storage': 'first u32 at *(policy+0x58), written by cpufreq_set',
            'original_hidden_request_recoverable_via_scaling_setspeed': False,
            'set_request_relation': 'w2=0 at __cpufreq_driver_target; relation-L selects an available table entry at or above a bounded requested frequency',
            'policy_current_after_transition': 'cpufreq_notify_transition writes the selected transition frequency to policy+0x3c',
            'cpuinfo_read_can_resynchronize': '__cpufreq_get may call cpufreq_out_of_sync and queue policy work when hardware differs from policy current',
            'backend_contract': 'Restore the initial visible write value and verify initial hardware performance; never claim exact restoration of the hidden userspace request.'
        }
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n')
    print(json.dumps({'out': str(args.out), 'sha256': probe.sha(args.out.read_bytes()),
                      'setspeed_read_source': report['conclusion']['scaling_setspeed_read_source']}, indent=2))


if __name__ == '__main__':
    main()
