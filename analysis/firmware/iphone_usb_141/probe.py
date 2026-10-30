#!/usr/bin/env python3
"""Offline USB feasibility audit of the pinned IQ4 Boot, with ARM64 emulation.

Never opens a camera, mounts firmware, executes extracted programs, loads a
kernel module, or changes a USB configuration. Native descriptor parsing is
executed only inside Unicorn with a synthetic callback and synthetic memory.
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
import zipfile
import zlib

from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import (UC_ARM64_REG_X0, UC_ARM64_REG_X1,
                                UC_ARM64_REG_X2, UC_ARM64_REG_X3,
                                UC_ARM64_REG_X4, UC_ARM64_REG_SP,
                                UC_ARM64_REG_LR, UC_ARM64_REG_PC)

ROOT = Path(__file__).resolve().parents[3]
FWR_SHA = 'a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300'
BOOT_SHA = '7a3a3d6f62c61e7d627a9f55d844d74be9111b26eb7a7fa42f5bdd7be7dabe9e'
KERNEL_SHA = 'b3e801100db33beeae16213f909e51c0be83b3955b56519497a36899b7feb042'
USER_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
FUNCTIONS = {
    'ffs_do_descs': (0x531fc8, 872,
                    '19d2fa3681c63ff5a6abaa537735388182b56fb22ae8b058132bd1d53e876d51'),
    '__dwc3_set_mode': (0x4fa548, 696, None),
    'dwc3_mode_write': (0x504840, 296,
                       '31b6436e78bbe98e6e6f311e6fac38514fb3568762d61ff93c0a2f0eb286fbca'),
    'ffs_func_set_alt': (0x5337b8, 688, None),
}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def load_module(name, path):
    spec = importlib.util.spec_from_file_location(name, ROOT / path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def emulator(kernel):
    u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    u.mem_map(0, (len(kernel) + 0xffff) & ~0xffff)
    u.mem_write(0, kernel)
    u.mem_map(0x2000000, 0x10000)  # synthetic inputs, never target memory
    u.mem_map(0x3000000, 0x10000)
    u.mem_map(0x4000000, 0x1000)
    u.mem_write(0x4000100, bytes.fromhex('00008052c0035fd6'))  # callback: return 0
    u.reg_write(UC_ARM64_REG_SP, 0x300f000)
    u.reg_write(UC_ARM64_REG_LR, 0x4000000)
    return u


def descriptor_case(kernel, name, descriptors, count, expected):
    u = emulator(kernel)
    # Disable only the emulated kernel's dynamic-debug print flag. The native
    # parser remains byte-identical; no logging or external function is stubbed.
    u.mem_write(0xd227b2, bytes(2))
    u.mem_write(0x2000000, descriptors)
    for reg, value in ((UC_ARM64_REG_X0, count), (UC_ARM64_REG_X1, 0x2000000),
                       (UC_ARM64_REG_X2, len(descriptors)),
                       (UC_ARM64_REG_X3, 0x4000100), (UC_ARM64_REG_X4, 0)):
        u.reg_write(reg, value)
    visits = []
    callbacks = []

    def step(uc, address, size, _):
        if address == 0x4000100:
            callbacks.append(uc.reg_read(UC_ARM64_REG_X0))
        elif not 0x531fc8 <= address < 0x532330 and address != 0x4000104:
            raise AssertionError(f'unexpected native call {address:#x}')
        visits.append(address)

    u.hook_add(UC_HOOK_CODE, step)
    u.emu_start(0x531fc8, 0x4000000, count=10000)
    assert u.reg_read(UC_ARM64_REG_PC) == 0x4000000, 'native parser did not return'
    value = u.reg_read(UC_ARM64_REG_X0) & 0xffffffff
    result = value - (1 << 32) if value & (1 << 31) else value
    assert result == expected, (name, result, expected)
    if expected == -22:
        assert 0x532068 in visits, 'error must come from native descriptor validator'
    return {'name': name, 'descriptor_hex': descriptors.hex(), 'count': count,
            'native_result': result, 'callback_entity_kinds': callbacks,
            'instructions': len(visits), 'reached_native_EINVAL': 0x532068 in visits}


def role_case(kernel):
    u = emulator(kernel)
    obj = bytearray(0x800)
    # usb_dr_mode PERIPHERAL=2, current role DEVICE=2, requested role HOST=1.
    struct.pack_into('<III', obj, 0x6d0, 2, 2, 1)
    u.mem_write(0x2000000, bytes(obj))
    u.reg_write(UC_ARM64_REG_X0, 0x2000000)
    visits = []

    def step(uc, address, size, _):
        visits.append(address)
        assert address in (0x4fa548, 0x4fa54c, 0x4fa550, 0x4fa61c), hex(address)

    u.hook_add(UC_HOOK_CODE, step)
    u.emu_start(0x4fa548, 0x4000000, count=100)
    assert u.reg_read(UC_ARM64_REG_PC) == 0x4000000
    assert u.mem_read(0x2000000, len(obj)) == obj
    assert visits == [0x4fa548, 0x4fa54c, 0x4fa550, 0x4fa61c]
    return {'configured_dr_mode': 'peripheral', 'requested_role': 'host',
            'native_trace': [hex(a) for a in visits], 'object_unchanged': True,
            'result': 'native worker returns before role change'}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--out', type=Path, default=Path(__file__).with_name('EVIDENCE.json'))
    args = ap.parse_args()
    raw = (ROOT / 'inputs/stock/IQ4_6.03.18.fwr').read_bytes()
    assert sha(raw) == FWR_SHA
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        boot = z.read('Boot_4.00.13.bin')
    assert sha(boot) == BOOT_SHA
    part = struct.unpack_from('<16I', boot, 0x11c0)
    assert part[0] == part[1] == part[2]
    assert sum(part) & 0xffffffff == 0xffffffff
    kernel = boot[part[8] * 4:part[8] * 4 + part[0] * 4]
    assert sha(kernel) == KERNEL_SHA
    native = load_module('iq4_cpu115', 'analysis/firmware/cpu_frequency_115/probe.py')
    syms = native.symbols(kernel)
    by = {v['name']: v['offset'] for v in syms}
    offsets = [v['offset'] for v in syms]
    functions = []
    for name, (address, length, digest) in FUNCTIONS.items():
        assert by[name] == address
        end = offsets[bisect.bisect_right(offsets, address)]
        assert end - address == length, (name, end - address, length)
        found = sha(kernel[address:end])
        if digest:
            assert found == digest
        functions.append({'name': name, 'kernel_offset': hex(address),
                          'bytes': length, 'sha256': found})
    cfg = zlib.decompress(boot[0x891de0:], 31).decode()
    wanted = ('CONFIG_USB_GADGET', 'CONFIG_USB_LIBCOMPOSITE', 'CONFIG_USB_F_FS',
              'CONFIG_USB_CONFIGFS', 'CONFIG_USB_CONFIGFS_F_FS',
              'CONFIG_USB_CONFIGFS_NCM', 'CONFIG_USB_CONFIGFS_ECM',
              'CONFIG_USB_CONFIGFS_ECM_SUBSET', 'CONFIG_USB_CONFIGFS_RNDIS',
              'CONFIG_USB_CONFIGFS_EEM', 'CONFIG_TUN', 'CONFIG_MODULES',
              'CONFIG_MODVERSIONS', 'CONFIG_MODULE_SIG', 'CONFIG_USB_USBNET',
              'CONFIG_USB_NET_CDCETHER', 'CONFIG_USB_NET_CDC_NCM',
              'CONFIG_USB_DWC3_DUAL_ROLE', 'CONFIG_TYPEC')
    config = {}
    for key in wanted:
        match = re.search(r'^' + key + r'=(.+)$', cfg, re.M)
        if match:
            config[key] = match.group(1)
        else:
            assert f'# {key} is not set' in cfg, key
            config[key] = 'n'
    assert config['CONFIG_USB_CONFIGFS_ECM'] == config['CONFIG_USB_CONFIGFS_NCM'] == 'n'
    inspect = load_module('iq4_boot141', 'tools/firmware/inspect_boot.py')
    header = bytearray(boot[inspect.UIMAGE_OFFSET:inspect.UIMAGE_OFFSET + 64])
    values = struct.unpack('>7I4B32s', header)
    assert values[0] == 0x27051956 and values[10] == 1
    header[4:8] = bytes(4)
    assert zlib.crc32(header) == values[1]
    start = inspect.UIMAGE_OFFSET + 64
    gz = boot[start:start + values[3]]
    assert zlib.crc32(gz) == values[6]
    modules = []
    scripts = []
    for meta, content in inspect.Ext2(zlib.decompress(gz, 31)).walk():
        if not stat.S_ISREG(meta['mode']):
            continue
        path = meta['path']
        if path.endswith('.ko'):
            modules.append({'path': path, 'sha256': sha(content),
                            'vermagic': [x.decode('ascii') for x in
                                         re.findall(rb'vermagic=[^\0]+', content)]})
        if path in ('/etc/init.d/p1-usb-gadget-device.sh', '/p1/scripts/setup-network.sh'):
            scripts.append({'path': path, 'sha256': sha(content), 'bytes': len(content)})
    assert len(scripts) == 2
    assert not any(re.search(r'/(?:usb_f_(?:ecm|ncm|rndis|eem)|u_ether|g_ether)\.ko$',
                             m['path']) for m in modules)
    _, dtb = inspect.device_tree(boot, 0xdd4440)
    usb_properties = [p for p in dtb['properties'] if
                      '/amba/usb0@ff9d0000/dwc3@fe200000' == p['path'] and
                      p['name'] in ('status', 'compatible', 'dr_mode', 'maximum-speed')]
    assert any(p['name'] == 'dr_mode' and p['hex'] == b'peripheral\0'.hex()
               for p in usb_properties)
    # Standard descriptors, generated as test inputs rather than copied from a
    # vendor device. The callback accepts entities to isolate the type validator.
    interface = lambda cls, sub, proto, eps: bytes((9, 4, 0, 0, eps, cls, sub, proto, 0))
    endpoints = bytes.fromhex('0705810200020007050202000200')
    header = bytes.fromhex('0524001001')
    cases = [
        descriptor_case(kernel, 'vendor interface and bulk endpoints',
                        interface(255, 0, 0, 2) + endpoints, 3, 23),
        descriptor_case(kernel, 'EEM interface and bulk endpoints; iOS support UNKNOWN',
                        interface(2, 12, 7, 2) + endpoints, 3, 23),
        descriptor_case(kernel, 'ECM control interface followed by CDC header',
                        interface(2, 6, 0, 0) + header, 2, -22),
        descriptor_case(kernel, 'NCM control interface followed by CDC header',
                        interface(2, 13, 0, 0) + header, 2, -22),
    ]
    user = (ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
    assert sha(user) == USER_SHA
    assert user[0x809ff0:0x80a001] == b'Network Settings\0'
    report = {
        'schema': 'iq4_iphone_usb_feasibility_v1',
        'date': '2026-10-23', 'status': 'not_implemented_in_firmware',
        'evidence_levels': ['static_original_binary_analysis',
                            'host_emulation_of_native_instructions'],
        'source_sha256': {'FWR': FWR_SHA, 'Boot': BOOT_SHA,
                          'kernel': KERNEL_SHA, 'User': USER_SHA},
        'config': config, 'functions': functions,
        'descriptor_emulation': cases, 'role_emulation': role_case(kernel),
        'descriptor_emulation_limit': 'Synthetic accepting entity callback; proves type rejection/acceptance only, not endpoint binding or host enumeration.',
        'rootfs_modules': modules, 'rootfs_scripts': scripts,
        'device_tree_sha256': dtb['sha256'], 'device_tree_usb': usb_properties,
        'menu_intent': {'parent': 'Network Settings', 'title': 'USB Mode / USB模式',
                        'choices': ['Original / 原版', 'iPhone'],
                        'stock_parent_string_file_offset': '0x809ff0',
                        'constructor_hook': 'not implemented or validated'},
        'blocked_routes': {
            'ECM_NCM_via_stock_FunctionFS': 'Native parser returns -EINVAL for required CDC class-specific descriptor type 0x24.',
            'stock_network_gadget_module': 'ECM/NCM/RNDIS/EEM disabled and no matching .ko bundled.',
            'host_role_switch_only': 'Host CDC drivers exist, but configured peripheral mode makes native role worker return without switching.',
        },
        'unproven_routes': {
            'loadable_network_gadget': 'Requires matching original kernel build/ABI and module source; no matching source tree located. vermagic alone is not ABI validation.',
            'EEM_FunctionFS_TAP': 'Descriptor grammar passes, but current iPhone host driver compatibility and camera IQP discovery are unverified. Apple macOS EEM source does not prove iOS support.',
        },
        'next_requirement': 'Establish a compatible USB network backend before enabling a product menu or claiming iPhone tethering.',
        'device_connected_or_modified': False,
        'kernel_module_loaded': False, 'firmware_generated': False,
        'production_release': '7.5.17',
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n')
    print('4 native descriptor cases and peripheral-role guard passed offline.')
    print('No usable iPhone firmware built; stock ECM/NCM FunctionFS route rejected.')


if __name__ == '__main__':
    main()
