#!/usr/bin/env python3
"""Offline CPUFreq implementation audit of exact IQ4 originals; no target I/O.

Requires Capstone. Reconstructs kallsyms from the pinned Image, verifies callback
tables and real call instructions, and surveys every regular ext2 file. Saves
only selected analysis, hashes and call sites; never saves extracted originals.
"""
import argparse
import bisect
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import re
import stat
import struct
import subprocess
import tempfile
import zipfile
import zlib

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN

ROOT = Path(__file__).resolve().parents[3]
BASE = 0xffffff8008080000
FWR_SHA = 'a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300'
BOOT_SHA = '7a3a3d6f62c61e7d627a9f55d844d74be9111b26eb7a7fa42f5bdd7be7dabe9e'
KERNEL_SHA = 'b3e801100db33beeae16213f909e51c0be83b3955b56519497a36899b7feb042'
USER_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
TOKENS = ('cpufreq', 'scaling_governor', 'scaling_setspeed', 'scaling_min_freq',
          'scaling_max_freq', 'cpupower', 'cpufreqd', 'pm_clock_setrate',
          'pm_clock_setdivider', '/sys/devices/system/cpu', 'a53_freq', 'acpu_freq')


def sha(data):
    return hashlib.sha256(data).hexdigest()


def checked(path, digest):
    b = (ROOT / path).read_bytes()
    assert sha(b) == digest, path
    return b


def cstr(b, at):
    return b[at:b.index(0, at)].decode('ascii')


def symbols(k):
    """Pinned Linux 4.19 compressed-name/relative-offset tables, cross-checked."""
    count, = struct.unpack_from('<Q', k, 0x8ed700)
    assert count == 34114
    index = struct.unpack_from('<256H', k, 0x953d00)
    tokens = [cstr(k, 0x953900 + off) for off in index]
    assert index[0] == 0
    for i in range(255):
        assert index[i + 1] == index[i] + len(tokens[i]) + 1
    offsets = struct.unpack_from(f'<{count}I', k, 0x8cc000)
    assert list(offsets) == sorted(offsets)
    at = 0x8ed800
    result = []
    for i, off in enumerate(offsets):
        if i % 256 == 0:
            assert struct.unpack_from('<Q', k, 0x953400 + (i // 256) * 8)[0] == at - 0x8ed800
        n = k[at]
        name = ''.join(tokens[t] for t in k[at + 1:at + 1 + n])
        at += n + 1
        assert len(name) > 1 and name[0].isalpha()
        result.append({'offset': off, 'kind': name[0], 'name': name[1:]})
    assert at <= 0x953400
    by = {x['name']: x['offset'] for x in result}
    assert by['cpu_do_idle'] == 0x1d148
    assert by['set_target'] == 0x595260
    assert by['cpufreq_gov_userspace_init'] == 0xc20d84
    return result


def elf_segments(b):
    assert b[:6] == b'\x7fELF\x02\x01'
    ph = struct.unpack_from('<Q', b, 32)[0]
    ents, num = struct.unpack_from('<HH', b, 54)
    return [struct.unpack_from('<II6Q', b, ph + i * ents) for i in range(num)]


def elf_read(b, addr, size):
    for typ, flags, off, va, pa, sz, mem, align in elf_segments(b):
        if typ == 1 and va <= addr and addr + size <= va + sz:
            return b[off + addr - va:off + addr - va + size]
    raise ValueError(hex(addr))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--out', type=Path, default=Path(__file__).with_name('EVIDENCE.json'))
    args = ap.parse_args()
    raw = checked('inputs/stock/IQ4_6.03.18.fwr', FWR_SHA)
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        boot = z.read('Boot_4.00.13.bin')
    assert sha(boot) == BOOT_SHA
    part = struct.unpack_from('<16I', boot, 0x11c0)
    assert part[0] == part[1] == part[2] and sum(part) & 0xffffffff == 0xffffffff
    koff, size = part[8] * 4, part[0] * 4
    k = boot[koff:koff + size]
    assert sha(k) == KERNEL_SHA and k[56:60] == b'ARM\x64'
    config = zlib.decompress(boot[0x891de0:], 31)
    config_lines = [{'line': i, 'text': t} for i, t in enumerate(config.decode().splitlines(), 1)
                    if re.search(r'CONFIG_(CPU_FREQ|CPUFREQ|CPU_IDLE|ARM_CPUIDLE|THERMAL|KALLSYMS|SUSPEND|PM_AUTOSLEEP|NO_HZ_IDLE)', t)]
    assert b'CONFIG_CPU_FREQ_DEFAULT_GOV_USERSPACE=y\n' in config
    assert b'# CONFIG_CPU_FREQ_GOV_ONDEMAND is not set\n' in config
    assert b'# CONFIG_CPU_FREQ_GOV_SCHEDUTIL is not set\n' in config
    syms = symbols(k)
    offsets = [s['offset'] for s in syms]
    by = {s['name']: s['offset'] for s in syms}
    names = {v: key for key, v in by.items()}
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

    def function(name):
        a = by[name]
        end = offsets[bisect.bisect_right(offsets, a)]
        return a, k[a:end]

    def calls(name):
        a, b = function(name)
        return [{'site': hex(i.address), 'instruction': i.mnemonic,
                 'target': names.get(int(i.op_str[1:], 16), i.op_str)}
                for i in md.disasm(b, a) if i.mnemonic in ('bl', 'b')]

    picked = ['cpufreq_gov_userspace_init', 'cpufreq_default_governor', 'cpufreq_set',
              'cpufreq_userspace_policy_start', 'cpufreq_userspace_policy_limits',
              'set_target', 'dev_pm_opp_set_rate', 'dt_cpufreq_probe',
              'zynqmp_clk_divider_set_rate', 'zynqmp_pm_clock_setdivider',
              'zynqmp_pm_clock_setrate', 'zynqmp_pm_get_eemi_ops',
              'zynqmp_firmware_probe', 'cpu_do_idle', 'arch_cpu_idle',
              'default_idle_call', 'zynqmp_pm_init_suspend_work_fn',
              'zynqmp_pm_isr', 'pm_autosleep_state', 'pm_autosleep_init']
    funcs = [{'name': name, 'kernel_offset': hex(function(name)[0]),
              'bytes': len(function(name)[1]), 'sha256': sha(function(name)[1]),
              'direct_branches': calls(name)} for name in picked]
    expected = {'set_target': 'dev_pm_opp_set_rate', 'dev_pm_opp_set_rate': 'clk_set_rate',
                'cpufreq_gov_userspace_init': 'cpufreq_register_governor',
                'cpufreq_set': '__cpufreq_driver_target',
                'zynqmp_pm_clock_setdivider': 'zynqmp_pm_invoke_fn'}
    for n, target in expected.items():
        assert target in [x['target'] for x in calls(n)], (n, target)

    def pointer(at, name):
        v, = struct.unpack_from('<Q', k, at)
        assert v == BASE + by[name], (hex(at), name)
        return {'table_offset': hex(at), 'target': name, 'target_kernel_offset': hex(by[name])}

    assert cstr(k, 0xcfbee8) == 'userspace'
    assert cstr(k, 0xcfc028) == 'cpufreq-dt'
    tables = [pointer(a, n) for a, n in [
        (0xcfbef8, 'cpufreq_userspace_policy_init'), (0xcfbf00, 'cpufreq_userspace_policy_exit'),
        (0xcfbf08, 'cpufreq_userspace_policy_start'), (0xcfbf10, 'cpufreq_userspace_policy_stop'),
        (0xcfbf18, 'cpufreq_userspace_policy_limits'), (0xcfbf28, 'cpufreq_set'),
        (0xcfc048, 'cpufreq_init'), (0xcfc068, 'set_target'), (0xcfc090, 'cpufreq_generic_get')]]
    # Cross-check the eemi_ops slot used by the actual divider callback.
    ea, eb = function('zynqmp_pm_get_eemi_ops')
    ins = list(md.disasm(eb, ea))
    assert ins[0].mnemonic == 'adrp' and ins[0].op_str == 'x1, #0xd72000'
    assert ins[2].mnemonic == 'ldr' and ins[2].op_str == 'x0, [x1, #0x4c8]'
    # Probe stores (&static_ops) at d723c0+108 == d724c8 on success.
    bind = list(md.disasm(k[0x5ba974:0x5ba98c], 0x5ba974))
    assert [i.op_str for i in bind] == [
        'x1, #0xd6e000', 'x2, x23, #0x30', 'x0, #0x9f2000',
        'x0, x0, #0x4d0', 'x1, [x1, #0xc20]', 'x2, [x20, #0x108]']
    eemi = 0x8abc20  # x23=8abbf0 in this exact probe; +30 above.
    assert [(i.mnemonic, i.op_str) for i in md.disasm(k[0x5ba8e4:0x5ba8ec], 0x5ba8e4)] == [
        ('adrp', 'x23, #0x8ab000'), ('add', 'x23, x23, #0xbf0')]
    tables.append(pointer(eemi + 0x30, 'zynqmp_pm_clock_setdivider'))
    # Show the userspace start has no periodic work or scheduler-utilisation hook.
    assert {x['target'] for x in calls('cpufreq_userspace_policy_start') if x['instruction'] == 'bl'} <= {
        'mutex_lock', 'mutex_unlock', '__dynamic_pr_debug'}
    a, start_bytes = function('cpufreq_userspace_policy_start')
    assert not any(i.mnemonic in ('blr', 'br') for i in md.disasm(start_bytes, a))
    a, idle_bytes = function('cpu_do_idle')
    assert [(i.mnemonic, i.op_str) for i in md.disasm(idle_bytes, a)] == [
        ('dsb', 'sy'), ('wfi', ''), ('ret', '')]
    assert 'cpu_do_idle' in [x['target'] for x in calls('arch_cpu_idle')]
    assert 'arch_cpu_idle' in [x['target'] for x in calls('default_idle_call')]
    # PMU callback can request suspend; it is not a normal-standby timer.
    for name in ('zynqmp_pm_init_suspend_work_fn', 'zynqmp_pm_isr'):
        assert {'pm_suspend', 'orderly_poweroff'} <= {x['target'] for x in calls(name)}
    suspend_check = [(i.address, i.mnemonic, i.op_str)
                     for i in md.disasm(k[0x385ef0:0x385f2c], 0x385ef0)]
    assert (0x385f04, 'cmp', 'w2, #0xc9') in suspend_check
    assert (0x385f0c, 'mov', 'w0, #3') in suspend_check
    assert (0x385f00, 'b.eq', '#0x385f1c') in suspend_check
    assert (0x385f1c, 'mov', 'w0, #1') in suspend_check
    idle_windows = []
    for name in ('default_idle_call', 'arch_cpu_idle', 'cpu_do_idle',
                 'zynqmp_pm_init_suspend_work_fn', 'pm_autosleep_state', 'pm_autosleep_init'):
        a, b = function(name)
        idle_windows.append({'name': name, 'kernel_offset': hex(a), 'sha256': sha(b),
            'instructions': [{'offset': hex(i.address), 'instruction': i.mnemonic, 'args': i.op_str}
                             for i in md.disasm(b, a)]})

    targets = {by[n]: n for n in ('cpufreq_register_governor', 'cpufreq_register_driver',
                                  'cpufreq_add_update_util_hook', 'dev_pm_opp_set_rate')}
    xrefs = {n: [] for n in targets.values()}
    for j, (word,) in enumerate(struct.iter_unpack('<I', k[:len(k) // 4 * 4])):
        if word >> 26 not in (0b100101, 0b000101):
            continue
        a = j * 4
        imm = word & 0x3ffffff
        if imm & 0x2000000:
            imm -= 0x4000000
        target = a + imm * 4
        if target not in targets:
            continue
        s = syms[bisect.bisect_right(offsets, a) - 1]
        if s['kind'] in 'TtWw':
            xrefs[targets[target]].append({'site': hex(a), 'caller': s['name']})
    assert xrefs['cpufreq_register_governor'] == [{'site': '0xc20d94', 'caller': 'cpufreq_gov_userspace_init'}]

    spec = importlib.util.spec_from_file_location('iq4_boot', ROOT / 'tools/firmware/inspect_boot.py')
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    a = m.UIMAGE_OFFSET
    header = bytearray(boot[a:a + 64])
    magic, hcrc, ts, n, load, entry, dcrc, *rest = struct.unpack('>7I4B32s', header)
    header[4:8] = bytes(4)
    gz = boot[a + 64:a + 64 + n]
    assert magic == 0x27051956 and zlib.crc32(header) == hcrc and zlib.crc32(gz) == dcrc
    disk = zlib.decompress(gz, 31)
    hits, start, counts, modules = [], [], {'entries': 0, 'regular_files': 0, 'ELFs': 0}, []
    conditional_power_debug = None
    for item, content in m.Ext2(disk).walk():
        p = item['path']
        counts['entries'] += 1
        if stat.S_ISLNK(item['mode']) and p.startswith(('/etc/rcS.d/', '/etc/rc5.d/')):
            start.append({'path': p, 'target': content.decode()})
        if not stat.S_ISREG(item['mode']):
            continue
        counts['regular_files'] += 1
        elf = content.startswith(b'\x7fELF')
        counts['ELFs'] += elf
        if p.endswith('.ko'):
            modules.append(p)
        if p == '/p1/scripts/10g-network-script.sh':
            lines = content.decode().splitlines()
            conditional_power_debug = {'path': p, 'sha256': item['sha256'],
                'selected_lines': [{'line': i, 'text': line.strip()}
                                   for i, line in enumerate(lines, 1)
                                   if i in (6, 7, 9, 12, 17, 20)]}
        found = [t for t in TOKENS if t.encode() in content.lower()]
        if found:
            hits.append({'path': p, 'sha256': item['sha256'], 'tokens': found, 'ELF': elf})
        if p in ('/etc/inittab', '/etc/init.d/rcS', '/p1/scripts/boot_run_p1linux.sh',
                 '/etc/init.d/userhook.sh', '/etc/init.d/p1-late-userhook.sh',
                 '/etc/init.d/p1-mount-squashfs.sh'):
            # Only the relevant startup references; no machine/network configuration.
            lines = [{'line': i, 'text': line.strip()} for i, line in enumerate(content.decode().splitlines(), 1)
                     if any(t in line for t in ('sysinit:', '::respawn:', 'for i in /etc/rcS',
                                                'P1LINUX_PATH=', '${P1LINUX_PATH} ${P1LINUX_ARGS}',
                                                'USERHOOK=', 'sh $USERHOOK', 'DESTDIR='))]
            start.append({'path': p, 'sha256': item['sha256'], 'selected_lines': lines})
    assert not any('cpufreq' in p for p in modules)

    users = []
    for path, digest in [('analysis/firmware/extracted/P1Linux_6.03.21.bin', USER_SHA),
                         ('analysis/firmware/vendor_downloads/stock_fwp_803_95/P1Linux_6.04.4.bin',
                          'f0cfe4943e0f1dc2743a265a42ac34866390cf536b29ca34e432e9d4bd851bb1')]:
        u = checked(path, digest)
        users.append({'path': path, 'sha256': digest,
                      'frequency_control_tokens': [t for t in TOKENS if t.encode() in u.lower()],
                      'clock_change_unimplemented_message': b'ReInitializeAfterClockChange not implemented!' in u})
    user = checked(users[0]['path'], USER_SHA)
    stub = elf_read(user, 0x872730, 0x34)
    assert [i.mnemonic for i in md.disasm(stub, 0x872730)].count('bl') == 1
    assert [(i.mnemonic, i.op_str) for i in md.disasm(stub, 0x872730) if i.mnemonic == 'bl'] == [('bl', '#0x74654c')]
    assert struct.unpack('<Q', elf_read(user, 0xda7b50, 8))[0] == 0x872730
    assert elf_read(user, 0xda76f8, 72).startswith(b'IqpDevCmdAndShellHandler: ReInitializeAfterClockChange not implemented!')

    trees = []
    for a in (0x86430, 0xdd4440):
        tree, meta = m.device_tree(boot, a)
        props = meta['properties']
        opps = [{'path': p['path'], 'hz': struct.unpack('>Q', bytes.fromhex(p['hex']))[0]}
                for p in props if p['name'] == 'opp-hz' and p['path'].startswith('/cpu_opp_table/')]
        cpu = [p for p in props if p['path'] == '/cpus/cpu@0' and p['name'] in
               ('clocks', 'operating-points-v2', 'status', 'compatible')]
        trees.append({'boot_offset': hex(a), 'sha256': sha(tree), 'CPU0_properties': cpu, 'OPPs': opps})
    # New official 8.03.3 package: independently verify its Boot is identical.
    newpath = 'analysis/firmware/vendor_downloads/stock_fwp_803_95/XFSystem8.03.3.fwp.zip'
    new = checked(newpath, '289a0f4087b5f59505d06328d9ad0837bb30a3d6eb4d33f13adda63f82f710b8')
    with zipfile.ZipFile(io.BytesIO(new)) as z:
        pkg = z.read(next(n for n in z.namelist() if n.lower().endswith('.fwp')))
    assert sha(pkg) == 'd38eff28d7b10d76ef91e27022d8fdc644e229008909bcc92f58a79113a90638'
    with zipfile.ZipFile(io.BytesIO(pkg)) as z:
        iq = z.read(next(n for n in z.namelist() if n.lower().endswith('.fwr') and 'iq4' in n.lower()))
    with zipfile.ZipFile(io.BytesIO(iq)) as z:
        assert sha(z.read('Boot_4.00.13.bin')) == BOOT_SHA
    squashed_size, = struct.unpack_from('<Q', boot, m.SQUASH_OFFSET + 40)
    squash = boot[m.SQUASH_OFFSET:m.SQUASH_OFFSET + squashed_size]
    # List the other filesystem independently. Never mount/execute its contents;
    # the temporary private input is deleted before this function returns.
    with tempfile.TemporaryDirectory(prefix='iq4-squash-audit-') as tmp:
        sqpath = Path(tmp) / 'input.squashfs'
        sqpath.write_bytes(squash)
        listing = subprocess.run(['7z', 'l', '-slt', str(sqpath)], check=True,
                                 capture_output=True, text=True).stdout
    records = []
    for block in listing.split('----------\n', 1)[1].strip().split('\n\n'):
        values = dict(line.split(' = ', 1) for line in block.splitlines() if ' = ' in line)
        records.append({key: values[key] for key in ('Path', 'Size', 'Mode')})
    assert {r['Path'] for r in records} == {
        'Chinese_1.00.0.otf', 'Japanese_1.00.0.otf', 'Korean_1.00.0.otf',
        'chinese.otf', 'japanese.otf', 'korean.otf', 'md5sums.txt'}
    report = {
        'schema': 'iq4_cpufreq_binary_audit_v1', 'date': '2026-10-17',
        'evidence_level': 'offline_static_analysis', 'camera_accessed': False,
        'firmware_or_frequency_modified': False, 'probe_sha256': sha(Path(__file__).read_bytes()),
        'inputs': {'FWR_sha256': FWR_SHA, 'Boot_sha256': BOOT_SHA, 'kernel_sha256': KERNEL_SHA,
                   'kernel_offset_in_Boot': hex(koff), 'kernel_bytes': size,
                   'new_8_03_3_archive_sha256': sha(new), 'new_8_03_3_Boot_identical': True},
        'config': config_lines, 'kallsyms': {'count': len(syms), 'markers_and_token_index_verified': True,
                'offsets': '0x8cc000', 'names': '0x8ed800', 'tokens': '0x953900', 'index': '0x953d00'},
        'callback_table': tables, 'functions': funcs, 'direct_call_scan': xrefs,
        'architecture_idle_fallback': 'default_idle_call -> arch_cpu_idle -> cpu_do_idle -> DSB SY; WFI; RET',
        'idle_and_suspend_windows': idle_windows,
        'PMU_suspend_callback': {'reason_201': 'pm_suspend(3), suspend-to-memory',
            'reason_203': 'orderly_poweroff(1)', 'ordinary_idle_timer_established': False},
        'userspace_start_registers_periodic_worker_or_scheduler_hook': False,
        'device_trees': trees, 'rootfs': {'sha256': sha(disk), 'CRC_validated': True,
            'survey': counts, 'all_regular_files_scanned': True, 'tokens': list(TOKENS),
            'token_hits': hits, 'loadable_modules': modules, 'startup_chain': start,
            'persistent_autostart_hooks_can_override_stock': True,
            'conditional_PL_power_skip_debug': conditional_power_debug},
        'separate_squashfs': {'sha256': sha(squash), 'bytes': len(squash),
            'listing_tool': '7z l -slt', 'inventory': records,
            'contents': 'Three font files, three symlinks and a checksum text; no executable or policy script.'},
        'users': users, 'old_User_clock_change_stub': {'VA': '0x872730', 'bytes': len(stub),
            'sha256': sha(stub), 'only_direct_call': '0x74654c',
            'message_VA': '0xda76f8', 'vtable_entry_VA': '0xda7b50',
            'interpretation': 'IQP developer diagnostic reinitialization stub; clock meaning not established, not evidence that CPUFreq backend is unimplemented.'},
        'conclusion': {'real_frequency_switching_backend': True,
            'standard_load_based_governor_compiled': False,
            'standard_governor_registered_in_Image': ['userspace'],
            'stock_userspace_CPU_frequency_policy_found': False,
            'actual_device_frequency_measured': False,
            'all_private_firmware_paths_proven_absent': False,
            'heat_cause_determined': False},
        'limits': ['All-file token survey is not exhaustive proof against computed paths, direct MMIO or private firmware policy.',
                   'Persistent user autostart/late-autostart files and running DT/governor were not read from the camera.',
                   'PMU/R5 firmware internals are not exhaustively audited for autonomous control.',
                   'OPP availability and callback code do not prove driver binding or successful runtime transitions.',
                   'CONFIG_CPU_IDLE=n does not remove the verified arch_cpu_idle -> cpu_do_idle -> WFI fallback.',
                   'No power, thermal protection, calibration, RAW or Black Ref changes.']}
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n')
    print(json.dumps({'out': str(args.out.relative_to(ROOT)) if args.out.is_relative_to(ROOT) else str(args.out),
                      'symbols': len(syms), 'rootfs_survey': counts,
                      'governor_registration': xrefs['cpufreq_register_governor'],
                      'users': users, 'evidence_sha256': sha(args.out.read_bytes())}, indent=2))


if __name__ == '__main__':
    main()
