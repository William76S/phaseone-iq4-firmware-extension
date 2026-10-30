#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Build and run the GPL reference/ported algorithm and local comparison.

--fetch-fixtures downloads only the explicitly recorded public photographs.
No camera access, firmware flashing or firmware input download is performed.
"""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import subprocess
import urllib.request

ROOT=Path(__file__).resolve().parents[3]
HERE=Path(__file__).resolve().parent
OUT=ROOT/'build/halation142'


def run(*args):
    subprocess.run([str(a) for a in args],cwd=ROOT,check=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--fetch-fixtures',action='store_true')
    args=parser.parse_args();OUT.mkdir(parents=True,exist_ok=True)
    refs=ROOT/'third_party/ricoh-grmod-halation-12c58a5d'
    for row in json.loads((refs/'SOURCE.json').read_text())['files']:
        raw=(refs/row['path']).read_bytes()
        assert len(raw)==row['bytes'] and hashlib.sha256(raw).hexdigest()==row['sha256'],row['path']
    fixtures=json.loads((ROOT/'analysis/firmware/halation_142/PHOTO_SOURCES.json').read_text())
    (OUT/'fixtures').mkdir(exist_ok=True)
    for row in fixtures:
        path=OUT/'fixtures'/row['file']
        if not path.exists() and args.fetch_fixtures:
            req=urllib.request.Request(row['download_url'],headers={'User-Agent':'IQ4-halation-research/1.0'})
            with urllib.request.urlopen(req,timeout=60) as response:raw=response.read(16*1024*1024+1)
            assert len(raw)<=16*1024*1024 and hashlib.sha256(raw).hexdigest()==row['sha256'],row['file']
            path.write_bytes(raw)
        if not path.exists():raise SystemExit('Missing photograph '+row['file']+'; use --fetch-fixtures or copy the hash-matching file.')
        assert hashlib.sha256(path.read_bytes()).hexdigest()==row['sha256'],row['file']
    run('python3',HERE/'reference_ts.py',OUT/'reference.ts')
    run('node',OUT/'reference.ts','tables',OUT/'light.bin',OUT/'lift.bin')
    run('clang','-std=c11','-O2','-fPIC','-c',ROOT/'tools/firmware/film_grain_143/test_store_stub.c','-o',OUT/'store-stub.o')
    run('clang','-std=c11','-O2','-fPIC','-Wno-pointer-to-int-cast','-Wno-int-to-pointer-cast','-c',HERE/'reference_host.c','-o',OUT/'reference.o')
    run('clang++','-std=c++17','-O2','-shared','-fPIC',HERE/'core.cpp',OUT/'reference.o',OUT/'store-stub.o','-o',OUT/'libglow.dylib')
    sdk=[]
    if platform.system()=='Darwin':
        path=subprocess.check_output(['xcrun','--show-sdk-path'],text=True).strip()
        sdk=['-isysroot',path,'-isystem',path+'/usr/include/c++/v1']
    run('clang++',*sdk,'-std=c++17','-O2','-pthread','-Wall','-Wextra','-Werror','-DIQ4_GLOW_HOST142',HERE/'core.cpp',HERE/'test_core.cpp',OUT/'store-stub.o','-o',OUT/'test-core')
    run(OUT/'test-core')
    run('python3',HERE/'quality_checks.py')
    run('python3',HERE/'validate.py')


if __name__=='__main__':main()
