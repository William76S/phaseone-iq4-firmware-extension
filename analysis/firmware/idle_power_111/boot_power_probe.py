#!/usr/bin/env python3
"""Hash-bound, offline IQ4 Boot power review. Never mount, execute or contact target."""
from pathlib import Path
import hashlib, importlib.util, json, re, stat, struct, zipfile, zlib

ROOT = Path(__file__).resolve().parents[3]
OUT = Path(__file__).resolve().parent
FWR = ROOT / 'inputs/stock/IQ4_6.03.18.fwr'
FWR_SHA = 'a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300'
BOOT_SHA = '7a3a3d6f62c61e7d627a9f55d844d74be9111b26eb7a7fa42f5bdd7be7dabe9e'
USER_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
KERNEL_SHA = 'b3e801100db33beeae16213f909e51c0be83b3955b56519497a36899b7feb042'
def sha(b): return hashlib.sha256(b).hexdigest()
def u32(b): return struct.unpack('>I', b)[0]
def strings(b): return [v.decode() for v in b.rstrip(b'\0').split(b'\0')]
raw = FWR.read_bytes()
assert sha(raw) == FWR_SHA
with zipfile.ZipFile(FWR) as z:
    boot = z.read('Boot_4.00.13.bin')
assert sha(boot) == BOOT_SHA
user = (ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
assert sha(user) == USER_SHA
spec = importlib.util.spec_from_file_location('stock_boot', ROOT / 'tools/firmware/inspect_boot.py')
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
p = struct.unpack_from('<16I', boot, 0x11c0)
assert p[0] == p[1] == p[2] and sum(p) & 0xffffffff == 0xffffffff
koff, ksize = p[8] * 4, p[0] * 4
kernel = boot[koff:koff + ksize]
assert sha(kernel) == KERNEL_SHA and kernel[56:60] == b'ARM\x64'
config = zlib.decompress(boot[0x891de0:], 31)
lines = config.decode().splitlines()
settings = {}
for line in lines:
    enabled = re.fullmatch(r'(CONFIG_\w+)=(.*)', line)
    disabled = re.fullmatch(r'# (CONFIG_\w+) is not set', line)
    if enabled: settings[enabled[1]] = enabled[2]
    elif disabled: settings[disabled[1]] = 'n'
assert settings['CONFIG_CPU_IDLE'] == 'n'
assert settings['CONFIG_CPU_FREQ_DEFAULT_GOV_USERSPACE'] == 'y'
assert settings['CONFIG_CPUFREQ_DT'] == 'y'
rx = re.compile(r'CONFIG_(?:NO_HZ.*|HZ_\d+|CPU_IDLE|CPU_FREQ.*|CPUFREQ_DT.*|ARM_PSCI_FW|SUSPEND.*|PM(?:_\w+)?|ZYNQMP_(?:FIRMWARE.*|POWER|PM_DOMAINS|IPI_MBOX)|COMMON_CLK(?:_ZYNQMP)?|XILINX_FCLK|FPGA(?:_MGR_ZYNQMP_FPGA|_BRIDGE)?|DEBUG_FS|THERMAL|REGULATOR_FIXED_VOLTAGE)(?:=|\s)')
config_selected = [{'line': i, 'text': line} for i, line in enumerate(lines, 1) if rx.search(line)]
text_props = {'compatible', 'status', 'method', 'enable-method', 'entry-method', 'clock-names', 'bootargs', 'device_type'}
keep_names = {'compatible', 'status', 'method', 'enable-method', 'entry-method', 'clock-names', 'clocks', 'power-domains', 'assigned-clocks', 'assigned-clock-rates', 'clock-frequency', 'cpu-idle-states', 'operating-points-v2', 'arm,psci-suspend-param', 'entry-latency-us', 'exit-latency-us', 'min-residency-us', 'opp-hz', 'opp-microvolt', 'clock-latency-ns', 'local-timer-stop', 'bootargs', 'reg', '#clock-cells', '#power-domain-cells', 'phandle', 'fpga-mgr'}
def record_prop(x):
    b = bytes.fromhex(x['hex'])
    r = {'dtb_offset': hex(x['offset_in_dtb'])}
    if x['name'] in text_props: r['value'] = strings(b)
    elif x['name'] == 'opp-hz': r['value'] = struct.unpack('>Q', b)[0]
    elif len(b) % 4 == 0: r['value'] = list(struct.unpack('>' + str(len(b)//4) + 'I', b))
    else: r['hex'] = x['hex']
    return r

trees = []
for at in (0x86430, 0xdd4440):
    d, meta = m.device_tree(boot, at)
    by = {}
    for x in meta['properties']: by.setdefault(x['path'], {})[x['name']] = x
    selected = []
    for path, props in by.items():
        take = path.startswith(('/cpus/idle-states', '/fclk', '/firmware/zynqmp-firmware')) or path == '/cpus/cpu@0' or path in ('/psci', '/pcap', '/fpga-full', '/chosen') or path.startswith('/amba_pl@0/')
        if take:
            selected.append({'path': path, 'status': props.get('status', {}).get('printable', 'absent; DT default availability only'), 'properties': {name: record_prop(x) for name, x in props.items() if name in keep_names}})
    opps = []
    for path, props in by.items():
        if path.startswith('/cpu_opp_table/opp'):
            opps.append({'path': path, 'hz': struct.unpack('>Q', bytes.fromhex(props['opp-hz']['hex']))[0], 'microvolt': u32(bytes.fromhex(props['opp-microvolt']['hex'])), 'clock_latency_ns': u32(bytes.fromhex(props['clock-latency-ns']['hex'])), 'opp_hz_dtb_offset': hex(props['opp-hz']['offset_in_dtb'])})
    domain_paths = [path for path, props in by.items() if 'power-domains' in props]
    pl_paths = [path for path in by if path.startswith('/amba_pl@0/') and 'compatible' in by[path]]
    trees.append({'boot_offset': hex(at), 'sha256': sha(d), 'bytes': len(d), 'cpu_opps': opps, 'selected_nodes': selected, 'power_domain_consumer_count': len(domain_paths), 'pl_nodes_without_power_domains': [path for path in pl_paths if 'power-domains' not in by[path]], 'caution': 'DT status and nominal fixed-clock frequencies do not measure actual clocks, gating, power, runtime-PM binding or live DT selection.'})
# Reuse in-memory parser, validate uImage CRCs, save no rootfs image.
at = m.UIMAGE_OFFSET
h = bytearray(boot[at:at+64])
magic, hcrc, ts, size, load, entry, dcrc, *rest = struct.unpack('>7I4B32s', h)
h[4:8] = bytes(4)
gz = boot[at+64:at+64+size]
assert magic == 0x27051956 and zlib.crc32(h) == hcrc and zlib.crc32(gz) == dcrc
rootfs = zlib.decompress(gz, 31)
script_lines = {'/p1/scripts/pl.functions': [(33, 36), (40, 62), (75, 83), (89, 89), (104, 117), (125, 131)], '/p1/scripts/bring-up-pl-and-sfp.sh': [(25, 37), (39, 59), (61, 70)], '/p1/scripts/10g-network-script.sh': [(9, 20)]}
script_records = []
policy_hits = []
policy_binary_hits = []
policy_tokens = (b'cpufreq', b'cpuidle', b'scaling_governor', b'scaling_setspeed', b'/sys/power/state', b'/sys/power/autosleep', b'clk_ignore_unused', b'/power/control')
count = 0
for n, b in m.Ext2(rootfs).walk():
    count += 1
    if stat.S_ISREG(n['mode']) and b.startswith(b'\x7fELF'):
        hits = [t.decode() for t in policy_tokens if t in b]
        if hits: policy_binary_hits.append({'path': n['path'], 'sha256': n['sha256'], 'tokens': hits})
    if n['path'] in script_lines:
        text = b.decode().splitlines()
        records = [{'line': i, 'text': line} for i, line in enumerate(text, 1) if any(a <= i <= z for a, z in script_lines[n['path']]) and line.strip()]
        script_records.append({'path': n['path'], 'sha256': n['sha256'], 'lines': records})
    if stat.S_ISREG(n['mode']) and n['path'].startswith(('/etc/', '/p1/')) and len(b) < 200000 and b'\0' not in b:
        hits = [s.decode() for s in policy_tokens if s in b]
        if hits: policy_hits.append({'path': n['path'], 'sha256': n['sha256'], 'tokens': hits})
# Only bootargs line, never private stock network defaults.
env = boot[0x44891c0:0x448986b].decode(errors='replace')
bootargs = [line for line in env.splitlines() if line.startswith('bootargs_common=')]
k_tokens = (b'pm_fpga_load_call', b'pm_mmio_read_call', b'pm_mmio_write_call', b'cpufreq_userspace_policy_start', b'cpufreq-dt', b'clk_summary', b'pm_genpd_summary', b'PM: suspend entry', b'PM: suspend exit')
u_tokens = policy_tokens + (b'/sys/kernel/debug/zynqmp-firmware/pm', b'PmuManager', b'TryLoadPl.pmu_direct', b'GthStandbyCodeEvent')
report = {'schema': 'iq4_stock_boot_power_111_v1', 'evidence_level': 'static_analysis', 'date': '2026-10-16', 'device_access': False, 'target_execution': False, 'firmware_modified': False,
 'inputs': {'fwr': {'path': str(FWR.relative_to(ROOT)), 'sha256': FWR_SHA}, 'boot': {'name': 'Boot_4.00.13.bin', 'sha256': BOOT_SHA}, 'user': {'path': 'analysis/firmware/extracted/P1Linux_6.03.21.bin', 'sha256': USER_SHA}, 'kernel': {'boot_offset': hex(koff), 'file_bytes': ksize, 'sha256': KERNEL_SHA}, 'parser': {'path': 'tools/firmware/inspect_boot.py', 'sha256': sha((ROOT/'tools/firmware/inspect_boot.py').read_bytes())}},
 'kernel_config': {'gzip_boot_offset': '0x891de0', 'sha256': sha(config), 'selected_lines': config_selected}, 'device_trees': trees,
 'rootfs': {'bytes': len(rootfs), 'sha256': sha(rootfs), 'entries_surveyed': count, 'crc_validated': True, 'power_script_evidence': script_records, 'policy_token_hits_in_small_etc_p1_text_files': policy_hits, 'policy_tokens_in_elf': policy_binary_hits},
 'static_bootargs_common': bootargs, 'kernel_token_offsets': {s.decode(): hex(kernel.find(s)) if s in kernel else None for s in k_tokens}, 'user_token_offsets': {s.decode(): hex(user.find(s)) if s in user else None for s in u_tokens},
 'limits': ['No live clock, CPU residency, PL state, power draw or temperature measurements.', 'CONFIG_CPU_IDLE=n is not proof CPUs busy-spin: architecture WFI and system suspend are separate.', 'Userspace governor and OPP tables do not prove current frequency or absence of private frequency control.', 'CONFIG_THERMAL=n does not imply absent vendor thermal protection; preserve native thermal logic.', 'PL PMU functions are stock load/debug interfaces, not a proven reversible per-capture idle policy. No power or clock command executed.', 'No RTL, synthesis timing constraints, board rail map or PL quiesce/resume contract established.', 'Static bootargs may be supplemented by bootloader/runtime settings; no live cmdline assumed.']}
(OUT/'boot_power_evidence.json').write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n')
print(json.dumps({'entries': count, 'config_lines': len(config_selected), 'cpu_opps': trees[-1]['cpu_opps'], 'rootfs_policy_hits': policy_hits, 'report_bytes': (OUT/'boot_power_evidence.json').stat().st_size, 'report_sha256': sha((OUT/'boot_power_evidence.json').read_bytes())}))
