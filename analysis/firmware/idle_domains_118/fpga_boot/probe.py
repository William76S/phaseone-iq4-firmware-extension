#!/usr/bin/env python3
"""Offline, hash-bound stock FCLK/genpd audit. No target I/O or extracted images."""
from pathlib import Path
import bisect, hashlib, importlib.util, io, json, stat, struct, zipfile, zlib
from capstone import Cs, CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN
ROOT = Path(__file__).resolve().parents[4]
OUT = Path(__file__).resolve().parent

def sha(b): return hashlib.sha256(b).hexdigest()
def load(name, rel):
    s = importlib.util.spec_from_file_location(name, ROOT / rel)
    mod = importlib.util.module_from_spec(s); s.loader.exec_module(mod)
    return mod

prev = load('previous_cpufreq', 'analysis/firmware/cpu_frequency_115/probe.py')
bootparser = load('previous_boot', 'tools/firmware/inspect_boot.py')
raw = (ROOT/'inputs/stock/IQ4_6.03.18.fwr').read_bytes()
assert sha(raw) == prev.FWR_SHA
with zipfile.ZipFile(io.BytesIO(raw)) as z: boot = z.read('Boot_4.00.13.bin')
assert sha(boot) == prev.BOOT_SHA
p = struct.unpack_from('<16I', boot, 0x11c0)
assert p[0] == p[1] == p[2] and sum(p)&0xffffffff == 0xffffffff
koff, ksize = p[8]*4, p[0]*4
k = boot[koff:koff+ksize]
assert sha(k) == prev.KERNEL_SHA
syms = prev.symbols(k)
offs = [s['offset'] for s in syms]
by = {s['name']: s['offset'] for s in syms}
names = {s['offset']: s['name'] for s in syms}
md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

def fn(n):
    a=by[n]; end=offs[bisect.bisect_right(offs,a)]
    return {'name':n,'offset':hex(a),'bytes':end-a,'sha256':sha(k[a:end]),
            'instructions':[{'offset':hex(i.address),'mnemonic':i.mnemonic,'args':i.op_str,
                **({'target':names.get(int(i.op_str[1:],16),i.op_str)} if i.mnemonic in ('b','bl') else {})}
                for i in md.disasm(k[a:end],a)]}

def check(a, mnemonic, args):
    i=next(md.disasm(k[a:a+4],a)); assert (i.mnemonic,i.op_str)==(mnemonic,args),(hex(a),i.mnemonic,i.op_str)
    return {'offset':hex(a),'mnemonic':mnemonic,'args':args,'word':k[a:a+4].hex()}

checks=[check(*v) for v in [
    (0x5d9494,'bl','#0x3710c8'), (0x5d94c8,'bl','#0x370720'),
    (0x5d9328,'bl','#0x36f488'), (0x5d9330,'bl','#0x371088'),
    (0x5d93a4,'bl','#0x371d28'), (0xc249ec,'bl','#0x435328'),
    (0x3711cc,'ldr','w0, [x20, #0x7c]'),(0x3711d0,'cbnz','w0, #0x3711dc'),
    (0x3711d8,'tbz','w0, #3, #0x371208'),
    (0x386848,'blr','x4'),(0x386978,'blr','x4'),
    (0x386764,'mov','w1, #0'),(0x386768,'blr','x4'),(0x3866a0,'blr','x2'),
    (0x5ba094,'mov','x0, #0xe'),(0x5bb1dc,'mov','w0, #8'),
    (0x5bb344,'mov','w0, #0xf'),(0x5ba200,'mov','x0, #3'),
    (0x5b9cbc,'mov','x0, #0x25'),(0x5ba458,'bl','#0x130e8'),
    (0x379458,'mov','x1, #2'),(0x3794bc,'ubfx','x9, x0, #8, #0xe'),
    (0x378494,'ldp','w6, w2, [x21, #4]'),(0x3784cc,'str','x6, [sp, #0x60]'),
    (0x37301c,'tbnz','w1, #0xb, #0x373160'),(0x373174,'bl','#0x36f2a8')]]
selected=['fclk_driver_init','fclk_probe','fclk_remove','set_rate_store','set_rate_show',
 'clk_disable_unused','clk_disable_unused_subtree','clk_ignore_unused_setup',
 'zynqmp_clk_gate_enable','zynqmp_clk_gate_disable','zynqmp_clk_gate_is_enabled',
 'zynqmp_clock_probe','zynqmp_clk_register_gate',
 'zynqmp_gpd_probe','zynqmp_gpd_attach_dev','zynqmp_gpd_detach_dev',
 'zynqmp_gpd_power_on','zynqmp_gpd_power_off',
 'zynqmp_pm_release_node','zynqmp_pm_request_node','zynqmp_pm_set_requirement',
 'zynqmp_pm_force_powerdown','zynqmp_pm_get_node_status','zynqmp_pm_clock_disable',
 'do_fw_call_smc']
functions=[fn(n) for n in selected]
# The exact registered platform descriptor has probe/remove only. Its legacy
# suspend/resume fields and embedded device_driver callback/PM fields are zero.
start,end=0xd00510,0xd005c8
nonzero={}
for at in range(start,end,8):
    v=struct.unpack_from('<Q',k,at)[0]
    if v: nonzero[hex(at)]=hex(v-prev.BASE)
assert nonzero == {'0xd00510':'0x5d9428','0xd00518':'0x5d9310',
 '0xd00538':'0x9fa448','0xd00560':'0x8b2770'}
assert k[0x9fa448:0x9fa454] == b'xilinx_fclk\0'
assert k[0x8b27b0:0x8b27ba] == b'xlnx,fclk\0'
# sysfs attributes array contains only set_rate, with its exact show/store.
assert struct.unpack_from('<QQ',k,0xd005c8) == (prev.BASE+0xd005d8,0)
assert struct.unpack_from('<QQ',k,0xd005e8) == (prev.BASE+by['set_rate_show'],prev.BASE+by['set_rate_store'])
assert k[0x9fa458:0x9fa461] == b'set_rate\0'
table=[]
for delta,n in [(0x10,'zynqmp_pm_query_data'),(0x18,'zynqmp_pm_clock_enable'),(0x20,'zynqmp_pm_clock_disable'),
 (0x28,'zynqmp_pm_clock_getstate'),(0x88,'zynqmp_pm_request_node'),
 (0x90,'zynqmp_pm_release_node'),(0x98,'zynqmp_pm_set_requirement')]:
    at=0x8abc20+delta
    assert struct.unpack_from('<Q',k,at)[0] == prev.BASE+by[n]
    table.append({'slot':hex(delta),'offset':hex(at),'target':n})
# Local DT descriptions and associations. No address is used for target access.
trees=[]
for at in (0x86430,0xdd4440):
    d,meta=bootparser.device_tree(boot,at); props={}
    for item in meta['properties']:props.setdefault(item['path'],{})[item['name']]=item
    rows=[]
    for path,pp in props.items():
        if path.startswith('/fclk') or path.startswith('/amba_pl@0/'):
            rows.append({'path':path,'properties':{n:{'hex':x['hex'],'offset':hex(x['offset_in_dtb']),
                       **({'text':x['printable']} if x['printable'] else {})}
                       for n,x in pp.items() if n in ('compatible','status','clocks','clock-names',
                           'power-domains','clock-frequency','phandle','#clock-cells')}})
    for i in range(4):
        f=props['/fclk'+str(i)]
        assert bytes.fromhex(f['status']['hex']) == b'okay\0'
        assert struct.unpack('>II',bytes.fromhex(f['clocks']['hex'])) == (3,71+i)
        assert 'power-domains' not in f
    node69=[]
    for path,pp in props.items():
        if 'power-domains' in pp:
            cells=list(struct.unpack('>'+'I'*(len(pp['power-domains']['hex'])//8),bytes.fromhex(pp['power-domains']['hex'])))
            if 69 in cells[1:]:node69.append({'path':path,'cells':cells})
    trees.append({'boot_offset':hex(at),'sha256':sha(d),'nodes':rows,
                  'power_domain_69_consumers_in_this_dt':node69})
# Scan all regular rootfs files for FCLK-specific software controls. A missing
# literal cannot rule out dynamic path construction, persistent autostart or MMIO.
a=bootparser.UIMAGE_OFFSET
h=bytearray(boot[a:a+64]);magic,hcrc,ts,n,loadaddr,entry,dcrc,*_=struct.unpack('>7I4B32s',h)
h[4:8]=bytes(4);gz=boot[a+64:a+64+n]
assert magic==0x27051956 and zlib.crc32(h)==hcrc and zlib.crc32(gz)==dcrc
rootfs=zlib.decompress(gz,31);hits=[];count=0
search=(b'xilinx_fclk',b'/fclk',b'clk_ignore_unused',b'pm_clock_disable',b'pm_clock_enable')
for node,data in bootparser.Ext2(rootfs).walk():
    if not stat.S_ISREG(node['mode']):continue
    count+=1
    tokens=[x.decode() for x in search if x in data]
    if tokens:hits.append({'path':node['path'],'sha256':node['sha256'],'tokens':tokens})
user=(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
assert sha(user)==prev.USER_SHA
report={'schema':'iq4_idle_domains_118_fpga_boot_v1','date':'2026-10-17',
 'evidence_level':'static_analysis','target_access':False,'target_execution':False,'production_modified':False,
 'inputs':{'fwr_sha256':prev.FWR_SHA,'boot_sha256':prev.BOOT_SHA,'kernel_sha256':prev.KERNEL_SHA,
           'kernel_boot_offset':hex(koff),'user_sha256':prev.USER_SHA,'rootfs_sha256':sha(rootfs)},
 'tool_dependencies':{rel:sha((ROOT/rel).read_bytes()) for rel in
     ['analysis/firmware/cpu_frequency_115/probe.py','tools/firmware/inspect_boot.py']},
 'checked_instructions':checks,'functions':functions,
 'fclk_driver':{'table_offset':hex(start),'bytes':end-start,'sha256':sha(k[start:end]),
   'nonzero_entries':nonzero,'name':'xilinx_fclk','compatible':'xlnx,fclk',
   'sole_sysfs_attribute':'set_rate','runtime_pm_hooks_present':False,
   'scope':'This pinned driver and descriptor; probe/binding on the user device not observed.'},
 'eemi_table':table,'device_trees':trees,
 'rootfs_control_survey':{'regular_files':count,'literal_hits':hits,
   'user_literal_hits':[x.decode() for x in search if x in user]},
 'results':[
  'FCLK successful probe retains a prepare/enable reference; only driver removal releases it. No runtime PM callback is registered by this driver.',
  'Clock topology and generic flags are queried from firmware at probe (query 2). Gate registration copies these flags; common clock bit 11 (critical) installs its own prepare/enable. Which live clocks receive critical/ignore flags is not fixed by these DT node names.',
  'The unused-clock pass skips a nonzero enable count or flags bit 3 (CLK_IGNORE_UNUSED). A retained fclk consumer is not unused to Linux.',
  'Both DTs enable four fclk consumers of clock IDs 71..74. PL top-level/PHY and fclk nodes have no generic power-domain attachment; no node 69 domain consumer was found in these DTs.',
  'Generic PM domain power-off calls set_requirement; attach/detach use request/release_node. Release is a distinct API from force_powerdown.',
  'ZynqMP gate operations and node-status reads have actual firmware-call implementations, but no device readback was made.',
  'FCLK references alone do not establish physical PL clocks remain toggling, PL power is on, or a safely disposable clock. Shared AXI/control consumers must be resolved first.'
 ],
 'limits':['No live clock enable count, gate state, PMU node status, rail, watts or temperature readings.',
 'Physical rail/power-good and internal FPGA gating can differ from Linux references and native application software state.',
 'The exact PMU firmware implementation and any private MMIO clock policy have not been fully decoded.',
 'Live device tree overlays, persistent autostart and runtime clock flags can differ from these static inputs.',
 'No clock write, driver unbind, PMU command, bitstream patch, or sleep operation was executed.']}
(OUT/'EVIDENCE.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
print(json.dumps({'functions':len(functions),'checks':len(checks),'fclk_consumers_per_dt':4,
 'rootfs_regular_files':count,'hits':hits,'sha256':sha((OUT/'EVIDENCE.json').read_bytes())}))
