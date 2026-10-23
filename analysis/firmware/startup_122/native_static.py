#!/usr/bin/env python3
"""Hash-bound boot/card evidence; no mounting, executable loading or camera access."""
from pathlib import Path
import hashlib
import importlib.util
import json
import struct
import zipfile
import zlib

ROOT = Path(__file__).resolve().parents[3]


def need(value, message):
    if not value:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    user = (ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
    need(sha(user) == '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb', 'User identity')
    ph = struct.unpack_from('<Q', user, 32)[0]
    count = struct.unpack_from('<H', user, 56)[0]
    loads = [struct.unpack_from('<IIQQQQQQ', user, ph + i * 56) for i in range(count)]

    def read(va, n):
        for h in loads:
            if h[0] == 1 and h[3] <= va and va + n <= h[3] + h[5]:
                off = h[2] + va - h[3]
                return user[off:off+n]
        raise ValueError(hex(va))

    sites = [
        (0x9022d4, 0x8d066c, 'power_on', 'uint64(self)'),
        (0x9023c4, 0x8d066c, 'power_on', 'uint64(self)'),
        (0x9024b4, 0x77ab50, 'PCIe_rescan', 'uint64(path,data,uint32_count,uint32_flags)'),
        (0x900908, None, 'block_device_probe', 'uint64(self,kind_out,uint32_timeout); original target in X3'),
        (0x900ad4, 0x778434, 'filesystem_check', 'uint64(uint32_log,format,partition)'),
        (0x902368, 0x9008b4, 'already_mounted_transition', 'uint64(media,uint32_mode,block)'),
        (0x902384, 0x9008b4, 'already_mounted_transition', 'uint64(media,uint32_mode,block)'),
        (0x9024c8, 0x9008b4, 'initial_mount', 'uint64(media,uint32_mode,block)'),
    ]
    hooks = []
    for site, target, role, abi in sites:
        data = read(site, 4)
        word = struct.unpack('<I', data)[0]
        if target is None:
            need(word == 0xd63f0060, 'Expected BLR X3')
        else:
            need(word & 0xfc000000 == 0x94000000, 'Expected BL')
            displacement = word & 0x3ffffff
            if displacement & 0x2000000:
                displacement -= 0x4000000
            need(site + displacement * 4 == target, 'Original callee identity')
        hooks.append(dict(site=hex(site), before=data.hex(), original_target=hex(target) if target else 'X3', role=role, ABI=abi))
    need(read(0xdc34e8, 15) == b'fsck.fat -a %s\0', 'Check command')
    need(struct.unpack('<Q', read(0xdc4188 + 0x40, 8))[0] == 0x9029c8, 'XQD media probe slot')
    need(read(0x9029c8, 4) == bytes.fromhex('002001d1'), 'XQD probe this adjustment')
    # Mount requests the existing nine-second device wait, with no new timeout.
    need(struct.unpack('<I', read(0x9008fc, 4))[0] == 0x52846502, 'Original 9000ms probe timeout')
    fwr = (ROOT / 'inputs/stock/IQ4_6.03.18.fwr').read_bytes()
    need(sha(fwr) == 'a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300', 'FWR identity')
    with zipfile.ZipFile(ROOT / 'inputs/stock/IQ4_6.03.18.fwr') as z:
        boot = z.read('Boot_4.00.13.bin')
    need(sha(boot) == '7a3a3d6f62c61e7d627a9f55d844d74be9111b26eb7a7fa42f5bdd7be7dabe9e', 'Boot identity')
    spec = importlib.util.spec_from_file_location('boot122', ROOT / 'tools/firmware/inspect_boot.py')
    parser = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(parser)
    at = parser.UIMAGE_OFFSET
    header = bytearray(boot[at:at+64])
    magic, hcrc, _, size, _, _, dcrc, *_ = struct.unpack('>7I4B32s', header)
    header[4:8] = bytes(4)
    compressed = boot[at+64:at+64+size]
    need(magic == 0x27051956 and zlib.crc32(header) == hcrc and zlib.crc32(compressed) == dcrc, 'Rootfs CRC')
    rootfs = zlib.decompress(compressed, 31)
    checker = None
    alias = None
    for node, data in parser.Ext2(rootfs).walk():
        if node['path'] == '/sbin/dosfsck':
            need(b'dosfsck 2.11, 12 Mar 2005' in data, 'Checker version')
            checker = dict(path=node['path'], bytes=len(data), sha256=sha(data), embedded_version='dosfsck 2.11, 12 Mar 2005')
        if node['path'] == '/sbin/fsck.fat':
            alias = node.get('symlink_target')
    need(checker and alias == 'dosfsck', 'fsck.fat resolution')
    report = dict(level='static_only', camera_accessed=False, target_executed=False,
                  stock_User_sha256=sha(user), Boot_sha256=sha(boot),
                  hooks=hooks, native_fsck_command='fsck.fat -a %s',
                  checker=checker, fsck_fat_symlink=alias,
                  conclusion='Synchronous checker is a concrete timing candidate; no runtime duration, causal diagnosis or speedup is established.',
                  policy='Measurement preserves every original call, argument, return, exception, timeout, filesystem check and readiness publication.')
    out = Path(__file__).with_name('NATIVE_STATIC.json')
    out.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
