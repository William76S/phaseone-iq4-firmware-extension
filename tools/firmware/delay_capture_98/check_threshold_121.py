#!/usr/bin/env python3
"""Verify the 1-second boundary and shared native pins in an actual linked User."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import struct

ROOT = Path(__file__).resolve().parents[3]
STOCK_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'


def need(ok, message):
    if not ok:
        raise ValueError(message)


class Image:
    def __init__(self, path):
        self.data = path.read_bytes()
        need(self.data[:7] == b'\x7fELF\x02\x01\x01', 'Expected ELF64 LE')
        off = struct.unpack_from('<Q', self.data, 32)[0]
        width, count = struct.unpack_from('<HH', self.data, 54)
        need(width == 56, 'Unexpected program-header width')
        self.loads = [struct.unpack_from('<IIQQQQQQ', self.data, off + i * width)
                      for i in range(count)]

    def read(self, va, size):
        spans = [h for h in self.loads if h[0] == 1 and
                 h[3] <= va and va + size <= h[3] + h[5]]
        need(len(spans) == 1, 'Non-unique load at ' + hex(va))
        h = spans[0]
        at = h[2] + va - h[3]
        data = self.data[at:at + size]
        need(len(data) == size, 'Truncated load')
        return data

    def word(self, va):
        return struct.unpack('<I', self.read(va, 4))[0]


def branch(site, target, kind):
    delta = target - site
    need(delta % 4 == 0 and -(1 << 27) <= delta < (1 << 27), 'Branch range')
    return (0x94000000 if kind == 'BL' else 0x14000000) | ((delta // 4) & 0x3ffffff)


def windows(path):
    text = path.read_text()
    arrays = {name: bytes(int(v, 16) for v in re.findall(r'0x[0-9a-fA-F]+', body))
              for name, body in re.findall(r'unsigned char\s+(\w+)\[\]\s*=\s*\{([^}]+)\}', text)}
    rows = re.findall(r'\{(0x[0-9a-fA-F]+),(\d+),(\w+)\}', text)
    need(rows, 'No pin windows in ' + path.name)
    for va, size, name in rows:
        data = arrays[name]
        need(len(data) == int(size), 'Pin length')
        yield int(va, 16), data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--user', type=Path, required=True)
    parser.add_argument('--link-report', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    stock = Image(ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    user = Image(args.user)
    need(hashlib.sha256(stock.data).hexdigest() == STOCK_SHA, 'Stock identity')
    report = json.loads(args.link_report.read_text())
    need(report['candidate_sha256'] == hashlib.sha256(user.data).hexdigest(), 'Linked identity')
    own = report['own_symbols']
    hooks = report['hooks'] + report['auxiliary_hooks']
    hook = next(h for h in hooks if h['va'] == 0x8f7dfc)
    target = own['iq4_delay_threshold_wrapper_121']
    need(stock.word(0x8f7dfc) == 0x710fa01f, 'Original CMP 1000')
    need(hook['symbol'] == 'iq4_delay_threshold_wrapper_121' and
         hook['branch_kind'] == 'B' and hook['new_target'] == target, 'Threshold hook identity')
    need(user.word(0x8f7dfc) == branch(0x8f7dfc, target, 'B'), 'Threshold branch')
    need(user.word(target) == 0x710f9c1f, 'Wrapper must compare W0 with 999')
    need(user.word(target + 4) == branch(target + 4, 0x8f7e00, 'B'), 'Original continuation')
    need(user.word(0x8f7e00) == stock.word(0x8f7e00) == 0x540000c9, 'Original B.LS preserved')
    # The original later countdown/commit/sentinel must not change.
    for va, size in [(0x8f8464, 0x114 - 0x18), (0x715948, 0x2c)]:
        need(user.read(va, size) == stock.read(va, size), 'Native timer changed at ' + hex(va))
    sets = [
        ('delay_capture_98/cancel_pins.h', {0x8f7de4, 0x8f7dfc, 0x8f7e10, 0x8f8460}),
        ('delay_capture_98/fa_cancel_pins_107.h', {0x534d3c, 0x534d6c, 0x5351f8, 0x8f7de4, 0x8f7dfc, 0x8f7e10}),
        ('low_latency_preparation_96/pins.h', {0x8f7de4, 0x8f7dfc, 0x8f7e10}),
    ]
    checks = []
    for relative, allowed in sets:
        count = 0
        for va, frozen in windows(ROOT / 'tools/firmware' / relative):
            need(stock.read(va, len(frozen)) == frozen, 'Pin preimage ' + relative)
            expected = bytearray(frozen)
            for h in hooks:
                site = h['va']
                if site >= va + len(frozen) or site + 4 <= va:
                    continue
                need(site in allowed and va <= site and site + 4 <= va + len(frozen),
                     'Undeclared pin overlap ' + relative + ' ' + hex(site))
                need(stock.read(site, 4).hex() == h['old_bytes'], 'Hook preimage')
                code = branch(site, h['new_target'], h.get('branch_kind', 'BL'))
                expected[site-va:site-va+4] = struct.pack('<I', code)
            need(user.read(va, len(frozen)) == bytes(expected), 'Linked pin ' + relative)
            count += 1
        checks.append({'header': relative, 'verified_windows': count})
    result = dict(level='linked_binary_static', camera_accessed=False, hardware_acceptance=False,
                  stock_sha256=STOCK_SHA, User_sha256=hashlib.sha256(user.data).hexdigest(),
                  threshold_site='0x8f7dfc', threshold_wrapper=hex(target),
                  direct_below_ms=1000, native_arm_ms=1000,
                  native_timer_expiry_unchanged=True, shared_pin_sets=checks)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
