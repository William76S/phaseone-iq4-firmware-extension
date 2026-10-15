#!/usr/bin/env python3
"""Execute the production bridge inside the hash-bound original power routine.

Native DTO I/O, logger, hardware shutdown, thread joins and the C++ callback
fence are explicit services. The original count/override branches, stack frame,
production assembly bridge, pending setter callsite and epilogue execute.
No camera, real shutdown or filesystem image queue is exercised.
"""
from pathlib import Path
import hashlib
import importlib.util
import json
import struct
import subprocess
import tempfile
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent

def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    result = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(result)
    return result

native = module('native96', ROOT / 'analysis/firmware/low_latency_preparation_96/inspect_native.py')
bridge = module('bridge96', ROOT / 'tools/firmware/low_latency_preparation_96/test_shutdown_wrappers.py')
stock = native.Image(ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin')


def identity(path):
    data = path.read_bytes()
    return {'path': str(path.relative_to(ROOT)), 'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()}


class Machine:
    def __init__(self, code, entries, services, counts=(0, 0), override=0, quiet=0):
        self.u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
        self.services, self.entries = services, entries
        self.manager, self.dto_base, self.table, self.end = 0x10000000, 0x10040000, 0x10050000, 0x300f00
        self.stack = 0x208000
        pages = sorted({p for s in stock.loads for p in range(s[3] & ~4095, (s[3]+s[6]+4095) & ~4095, 4096)})
        first = last = pages[0]
        for p in pages[1:] + [pages[-1]+8192]:
            if p != last+4096:
                self.u.mem_map(first, last+4096-first)
                first = p
            last = p
        for s in stock.loads:
            self.u.mem_write(s[3], stock.data[s[2]:s[2]+s[5]])
        for addr, size in [(bridge.CODE, 0x10000), (bridge.SERVICES, 0x10000), (self.stack-0x8000, 0x10000), (self.manager, 0x60000)]:
            self.u.mem_map(addr, size)
        self.u.mem_write(bridge.CODE, code)
        self.targets = {'iq4_standby_native_power_resume_96': 0x6b502c,
                        'iq4_standby_native_power_defer_96': 0x6b5194,
                        'iq4_standby_native_power_return_109': 0x6b5370,
                        'iq4_standby_native_pl_write_96': 0x77cee0}
        for va, name, opcode in [(0x6b5028, 'iq4_standby_power_entry_96', 0x14000000),
                                 (0x6b51dc, 'iq4_standby_power_write_wrapper_96', 0x94000000)]:
            delta = entries[name] - va
            assert delta % 4 == 0 and -(1 << 27) <= delta < (1 << 27)
            self.put(va, '<I', opcode | ((delta >> 2) & 0x3ffffff))
        self.getter, self.setter = 0x300800, 0x300810
        self.put(self.table+0x40, '<Q', self.getter)
        self.put(self.table+0x48, '<Q', self.setter)
        self.dtos = [self.dto_base+i*0x100 for i in range(5)]
        self.values = dict(zip(self.dtos, (*counts, override, 0, 1)))
        for dto in self.dtos:
            self.put(dto, '<Q', self.table)
        for offset, dto in zip([0x220, 0x3ac88, 0x3ac40, 0x3ac38, 0x3ac70], self.dtos):
            self.put(self.manager+offset, '<Q', dto)
        self.pl, self.cm = 0x10051000, 0x10052000
        self.put(self.manager+0x3acd8, '<Q', self.pl)
        self.put(self.manager+0x3ac30, '<Q', self.cm)
        for offset in [0x3acb8, 0x3acb0, 0x3acc8, 0x3acc0, 0x3acd0, 0x3ace8, 0x3ac20]:
            self.put(self.manager+offset, '<Q', 0x10053000)
        self.quiet, self.mutate_on_gate = quiet, None
        self.seen, self.pending, self.hardware, self.gates, self.requests = [], [], [], [], []
        self.visited = set()
        self.u.hook_add(UC_HOOK_CODE, self.intercept)

    def put(self, address, fmt, *values):
        self.u.mem_write(address, struct.pack(fmt, *values))

    def ret(self, value=0):
        self.u.reg_write(UC_ARM64_REG_X0, value)
        self.u.reg_write(UC_ARM64_REG_PC, self.u.reg_read(UC_ARM64_REG_LR))

    def intercept(self, _, pc, size, user):
        self.visited.add(pc)
        if pc == self.end:
            self.u.emu_stop()
            return
        a = [self.u.reg_read(r) for r in [UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2]]
        assert self.u.reg_read(UC_ARM64_REG_SP) % 16 == 0
        name = self.services.get(pc)
        if name in self.targets:
            self.seen.append(name)
            self.u.reg_write(UC_ARM64_REG_PC, self.targets[name])
        elif name == 'iq4_standby_power_request_96':
            self.requests.append(a[0])
            self.ret(a[0])
        elif name == 'iq4_standby_power_gate_96':
            self.gates.append(self.quiet)
            if self.mutate_on_gate:
                self.values[self.dtos[0]], self.values[self.dtos[1]] = self.mutate_on_gate
                self.mutate_on_gate = None
            # As permitted by the ABI, the C helper destroys caller-saved GPRs.
            for n in range(19):
                self.u.reg_write(globals()['UC_ARM64_REG_X%d' % n], 0xbad000+n)
            self.ret(self.quiet)
        elif pc == self.getter:
            assert a[0] in self.values
            self.ret(self.values[a[0]])
        elif pc == self.setter:
            assert a[0] in self.values
            self.values[a[0]] = a[1]
            if a[0] == self.dtos[3]:
                self.pending.append(a[1])
            self.ret()
        elif pc == 0x77cee0:
            assert a == [self.pl, 0x479, 1]
            self.hardware.append(a)
            self.ret()
        elif pc in [0x74649c, 0x74654c, 0x792e18, 0x8ca9f8, 0x73667c, 0x710a38, 0x70f2f8]:
            self.ret()
        elif name:
            raise AssertionError('unexpected production helper: '+name)

    def run(self, request=2):
        old = len(self.hardware), len(self.pending), len(self.gates), len(self.requests)
        preserved = {globals()['UC_ARM64_REG_X%d' % n]: 0x12340000+n for n in range(19, 30)}
        for reg, value in preserved.items():
            self.u.reg_write(reg, value)
        self.u.reg_write(UC_ARM64_REG_X0, self.manager)
        self.u.reg_write(UC_ARM64_REG_X1, request)
        self.u.reg_write(UC_ARM64_REG_LR, self.end)
        self.u.reg_write(UC_ARM64_REG_SP, self.stack)
        self.u.emu_start(0x6b5028, self.end, count=10000)
        assert self.u.reg_read(UC_ARM64_REG_PC) == self.end
        assert self.u.reg_read(UC_ARM64_REG_SP) == self.stack
        for reg, value in preserved.items():
            assert self.u.reg_read(reg) == value
        assert self.requests[-1] == request
        assert 0x6b5370 in self.visited and 0x6b5374 in self.visited
        return tuple(len(v)-n for v, n in zip([self.hardware, self.pending, self.gates, self.requests], old))


def main():
    source = ROOT / 'tools/firmware/low_latency_preparation_96/wrappers.S'
    with tempfile.TemporaryDirectory(prefix='iq4-shutdown-native109-') as temp:
        obj = Path(temp) / 'wrappers.o'
        subprocess.run(['clang', '-target', 'aarch64-linux-gnu', '-c', str(source), '-o', str(obj)], check=True)
        object_identity = {'bytes': obj.stat().st_size, 'sha256': hashlib.sha256(obj.read_bytes()).hexdigest()}
        code, entries, services = bridge.object_code(obj)
    rows = []
    for request in [1, 2, 3]:
        machine = Machine(code, entries, services)
        assert machine.run(request) == (0, 0, 1, 1)
        assert 'iq4_standby_native_power_return_109' in machine.seen
        rows.append({'case': 'zero counts; callback not quiet; request '+str(request), 'saving_dialog_set': False, 'hardware_shutdown': False, 'native_epilogue_executed': True})
    for counts in [(1, 0), (0, 1), (3, 4), (0xffffffff, 1)]:
        machine = Machine(code, entries, services, counts)
        assert machine.run() == (0, 1, 0, 1)  # Native unsaved check intercepts before bridge.
        machine = Machine(code, entries, services, counts, override=1)
        assert machine.run() == (0, 1, 1, 1)  # Override reaches bridge; nonzero keeps Pending.
        rows.append({'case': 'nonzero counts '+str(counts), 'native_unsaved_rejection_preserved': True, 'override_then_extension_defer_preserves_saving_dialog': True})
    for request in [1, 2, 3]:
        machine = Machine(code, entries, services, quiet=1)
        assert machine.run(request) == (1, 0, 1, 1)
        rows.append({'case': 'zero counts and quiescent; request '+str(request), 'hardware_shutdown_arguments_preserved': True, 'native_cleanup_and_return_executed': True})
    machine = Machine(code, entries, services)
    machine.mutate_on_gate = (1, 0)
    assert machine.run() == (0, 0, 1, 1)
    machine.quiet = 1
    assert machine.run() == (0, 1, 0, 1)  # Fresh original counts catch late image.
    machine.values[machine.dtos[0]] = 0
    assert machine.run() == (1, 0, 1, 1)
    rows.append({'case': 'late image published during callback drain', 'first_defer_does_not_shut_down': True, 'fresh_retry_shows_real_saving': True, 'only_zero_count_retry_shuts_down': True})
    spans = []
    for name, va, length in [('powerdown_reboot', 0x6b5028, 848), ('pending_count_format', 0x53e328, 0xac), ('native_return', 0x6b5370, 8)]:
        raw = stock.span(va, length)
        spans.append({'name': name, 'va': hex(va), 'bytes': length, 'sha256': hashlib.sha256(raw).hexdigest()})
    report = {'level': 'offline original ARM control-flow plus freshly compiled production assembly', 'camera_accessed': False, 'hardware_acceptance': False,
              'stock': identity(ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin'), 'source': identity(source),
              'checker': identity(Path(__file__).resolve()), 'wrapper_abi_checker': identity(ROOT / 'tools/firmware/low_latency_preparation_96/test_shutdown_wrappers.py'),
              'temporary_object': object_identity, 'original_windows': spans, 'cases': rows, 'case_count': len(rows),
              'scope': 'Avoid the misleading Saving 1 of 0 dialog only for callback deferral after original zero-count admission. Required native draining and retry are unchanged.',
              'service_doubles': ['native DTO getters/setters', 'C++ shutdown request and callback fence', 'logger', 'PL hardware write', 'native shutdown joins and terminal events'],
              'limits': 'No actual RAW/JPEG/Black Ref pipeline or timing measurement. Existing C++ shutdown thread tests cover the unchanged lifecycle gate. Callee-saved registers, original stack and full native count/override/return branches execute.'}
    (HERE / 'NATIVE_EVIDENCE.json').write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n')
    print('native shutdown plus production bridge: '+str(len(rows))+' cases passed; no zero-count Saving, native nonzero protection, late publication retry and full return retained')

if __name__ == '__main__':
    main()
