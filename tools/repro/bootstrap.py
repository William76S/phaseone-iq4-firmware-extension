#!/usr/bin/env python3
"""Prepare exact, local build inputs. Never connects to a camera."""
from pathlib import Path
import argparse, hashlib, importlib.util, io, json, platform, shutil, stat
import struct, tarfile, urllib.request, zipfile, zlib

ROOT = Path(__file__).resolve().parents[2]
FWP_SHA = '3dfb12c9417d60a0838a5abbfe3adccba2f242a79bab5f9ffa312be097571252'
FWR_SHA = 'a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300'
USER_SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
BOOT_SHA = '7a3a3d6f62c61e7d627a9f55d844d74be9111b26eb7a7fa42f5bdd7be7dabe9e'
LIB_SHA = '5876c5861ffae1b3f6a5fc091be8f1d601edf602ebeed6a4aa3bf5c3cfbe11aa'
COMMIT = '652bdb7719f30b52b08e506645a7322ff1b2cc6f'
H264_SHA = '7a060916a9fcb63ba51d83a4f2388660c0b58797be547c4fa5c52e8d65660a85'

def digest(data):
    return hashlib.sha256(data).hexdigest()

def put(relative, data, expected=None):
    if expected and digest(data) != expected:
        raise ValueError('Input hash mismatch: ' + relative)
    p = ROOT / relative
    p.parent.mkdir(parents=True, exist_ok=True)
    if p.exists():
        if p.read_bytes() != data:
            raise ValueError('Refusing to replace a different input: ' + relative)
    else:
        p.write_bytes(data)
    return p

def download(url, path, expected):
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        temporary = path.with_suffix(path.suffix + '.part')
        urllib.request.urlretrieve(url, temporary)
        if digest(temporary.read_bytes()) != expected:
            temporary.unlink()
            raise ValueError('Download checksum mismatch: ' + path.name)
        temporary.rename(path)
    if digest(path.read_bytes()) != expected:
        raise ValueError('Cached download checksum mismatch: ' + path.name)

def unpack(path, parent):
    with tarfile.open(path) as archive:
        for item in archive.getmembers():
            if not (parent / item.name).resolve().is_relative_to(parent.resolve()):
                raise ValueError('Unsafe archive path')
            if item.issym() or item.islnk():
                target = (parent / item.name).parent / item.linkname if item.issym() else parent / item.linkname
                if not target.resolve().is_relative_to(parent.resolve()):
                    raise ValueError('Unsafe archive link')
            if not (item.isfile() or item.isdir() or item.issym() or item.islnk()):
                raise ValueError('Unexpected archive member type')
        archive.extractall(parent, filter='data')

def prepare_firmware(path):
    raw = path.read_bytes()
    put('analysis/firmware/vendor_downloads/stock_fwp_01/XFSystem8.02.0.fwp', raw, FWP_SHA)
    with zipfile.ZipFile(io.BytesIO(raw)) as outer:
        inner = outer.read('IQ4_6.03.18.FWR')
    fwr = put('inputs/stock/IQ4_6.03.18.fwr', inner, FWR_SHA)
    with zipfile.ZipFile(io.BytesIO(inner)) as archive:
        put('analysis/firmware/extracted/P1Linux_6.03.21.bin', archive.read('P1Linux_6.03.21.bin'), USER_SHA)
        boot = archive.read('Boot_4.00.13.bin')
    if digest(boot) != BOOT_SHA:
        raise ValueError('Unknown Boot input')
    # Read the hash-bound ext2 image in memory; no mount, library execution or device I/O.
    sp = importlib.util.spec_from_file_location('iq4_build_ext2', ROOT / 'tools/firmware/inspect_boot.py')
    module = importlib.util.module_from_spec(sp)
    sp.loader.exec_module(module)
    at = module.UIMAGE_OFFSET
    h = bytearray(boot[at:at+64])
    magic, crc, _, n, _, _, data_crc, *rest = struct.unpack('>7I4B32s', h)
    h[4:8] = bytes(4)
    compressed = boot[at+64:at+64+n]
    if magic != 0x27051956 or zlib.crc32(h) != crc or zlib.crc32(compressed) != data_crc:
        raise ValueError('Boot CRC mismatch')
    image = module.Ext2(zlib.decompress(compressed, 31))
    libraries = [data for info, data in image.walk() if stat.S_ISREG(info['mode']) and 'libstdc++' in info['path'] and digest(data) == LIB_SHA]
    if len(libraries) != 1:
        raise ValueError('Exact original C++ library not found')
    put('analysis/firmware/f1_user_ui_entry_01/libstdcxx_original_ANALYSIS_ONLY.elf', libraries[0], LIB_SHA)
    return fwr

def prepare_h264():
    cache = ROOT / 'build/dependencies'
    archive = cache / 'openh264.tar.gz'
    download(f'https://codeload.github.com/cisco/openh264/tar.gz/{COMMIT}', archive, H264_SHA)
    target = cache / f'openh264-{COMMIT}'
    if not target.exists():
        unpack(archive, cache)
    return target

def prepare_zig(given):
    canonical = ROOT / 'build/dependencies/zig-local'
    if not given and canonical.exists():
        given = str(canonical / 'zig')
    if given:
        zig = Path(given).expanduser().resolve()
        if not zig.is_file() or not (zig.parent / 'lib/std/std.zig').is_file() or not (zig.parent / 'lib/zig.h').is_file():
            raise ValueError('--zig must point to the executable in a complete Zig installation, including lib/std and lib/zig.h')
        destination = ROOT / 'build/dependencies/zig-local'
        if zig.parent != destination.resolve():
            if not destination.exists():
                shutil.copytree(zig.parent, destination, symlinks=True)
            if digest((destination / 'zig').read_bytes()) != digest(zig.read_bytes()):
                raise ValueError('Cached Zig installation differs')
            zig = destination / 'zig'
    else:
        if platform.system() not in ('Darwin', 'Linux') or platform.machine() not in ('arm64','aarch64','x86_64','AMD64'):
            raise ValueError('Build bootstrap supports macOS/Linux on ARM64 or x86-64')
        machine = {'arm64':'aarch64', 'aarch64':'aarch64', 'x86_64':'x86_64', 'AMD64':'x86_64'}[platform.machine()]
        os_name = {'Darwin':'macos', 'Linux':'linux'}[platform.system()]
        host = machine + '-' + os_name
        with urllib.request.urlopen('https://ziglang.org/download/index.json') as response:
            info = json.load(response)['0.15.2'][host]
        cache = ROOT / 'build/dependencies'
        archive = cache / Path(info['tarball']).name
        download(info['tarball'], archive, info['shasum'])
        zig = cache / f'zig-{host}-0.15.2/zig'
        if not zig.exists():
            unpack(archive, cache)
        destination = ROOT / 'build/dependencies/zig-local'
        if not destination.exists():
            zig.parent.rename(destination)
        zig = destination / 'zig'
    if not zig.is_file():
        raise ValueError('Zig executable missing')
    return zig

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--firmware', type=Path, required=True, help='Legally obtained original XFSystem8.02.0.fwp')
    parser.add_argument('--zig', help='Existing complete Zig 0.15.2 installation; otherwise download official toolchain')
    args = parser.parse_args()
    fwr = prepare_firmware(args.firmware.resolve())
    zig = prepare_zig(args.zig)
    h264 = prepare_h264()
    config = {'zig': str(zig.relative_to(ROOT)), 'openh264': str(h264.relative_to(ROOT)), 'fwr': str(fwr.relative_to(ROOT)), 'camera_accessed': False}
    output = ROOT / 'build/dependencies/local.json'
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(config, indent=2) + '\n')
    print('Exact factory inputs extracted; Zig and OpenH264 prepared. No camera access.')

if __name__ == '__main__':
    main()
