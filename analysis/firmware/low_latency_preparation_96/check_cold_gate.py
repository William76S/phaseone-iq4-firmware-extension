#!/usr/bin/env python3
"""Compare current standby admission with its former uninitialized-cache gate.

Run current host fixture services against two generated temporary source trees.
No checked-in production source is changed, no firmware binary is executed,
and no camera is accessed. Exit42 is the expected negative-control result.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
PRODUCTION = ROOT / "tools/firmware/low_latency_preparation_96"
CURRENT = "capture_request_off(word(i+0x618)+0x7a8,IQ4_STANDBY_FIELD_SEQUENCE_SECOND96)"
FORMER = "require_zero_byte(i+0x6ac,IQ4_STANDBY_REJECT_SEQUENCE96,IQ4_STANDBY_FIELD_SEQUENCE_SECOND96)"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, help="Save the compact source-bound JSON report")
    args = parser.parse_args()
    sources = {name: (PRODUCTION / name).read_bytes()
               for name in ("runtime.cpp", "runtime.h", "test_runtime.cpp")}
    probe = (HERE / "cold_gate_probe.cpp").read_bytes()
    current = sources["runtime.cpp"].decode()
    if current.count(CURRENT) != 1:
        raise SystemExit("Current admission gate changed; review the negative-control mutation.")
    flags = shlex.split(os.environ.get("CXX", "clang++"))
    if platform.system() == "Darwin":
        sdk = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
        flags += ["-isysroot", sdk, "-isystem", sdk + "/usr/include/c++/v1"]
    flags += ["-I", str(PRODUCTION), "-O2", "-Wall", "-Wextra", "-Werror",
              "-Wno-return-type", "-UNDEBUG", "-std=c++17", "-pthread"]
    records = []
    with tempfile.TemporaryDirectory(prefix="iq4-cold-gate-") as temporary:
        temp = Path(temporary)
        for name, runtime, expected_exit in (
            ("current", current, 0),
            ("former_cache_gate", current.replace(CURRENT, FORMER), 42),
        ):
            variant = temp / name
            variant.mkdir()
            for filename, data in sources.items():
                (variant / filename).write_bytes(runtime.encode() if filename == "runtime.cpp" else data)
            (variant / "probe.cpp").write_bytes(probe)
            compiled = subprocess.run(flags + [str(variant / "probe.cpp"), "-o", str(variant / "probe")],
                                      text=True, capture_output=True)
            if compiled.returncode:
                error = compiled.stderr.replace(str(ROOT), "${ROOT}").replace(str(temp), "${TEMP}")
                raise SystemExit("Compile failed for " + name + ":\n" + error)
            result = subprocess.run([str(variant / "probe")], text=True, capture_output=True)
            expected_stdout = ("mode=1 phase=1 requests=1" if expected_exit == 0 else
                               "mode=1 phase=0 requests=0") + " cache=165 extended=0 xt=0\n"
            if result.returncode != expected_exit or result.stdout != expected_stdout or result.stderr:
                raise SystemExit("Unexpected control result: " + repr((name, result.returncode,
                                                                       result.stdout, result.stderr)))
            records.append(dict(variant=name, exit=result.returncode, stdout=result.stdout,
                                stderr=result.stderr, runtime_sha256=digest(runtime.encode())))
    for name, data in sources.items():
        if (PRODUCTION / name).read_bytes() != data:
            raise SystemExit("Production input changed during verification: " + name)
    report = dict(
        level="host_service_fixture", camera_accessed=False, hardware_acceptance=False,
        negative_control="Exact former I+0x6ac gate restored in otherwise current runtime; not a frozen 7.0.33 binary.",
        positive_control="Current runtime, identical poison 0xa5 and periodic-event service cadence.",
        compile_note="-Wno-return-type permits the unused renamed fixture main; the probe main returns explicitly.",
        source_sha256={name: digest(data) for name, data in sources.items()},
        driver_sha256=digest(Path(__file__).read_bytes()), probe_sha256=digest(probe),
        results=records, all_passed=True,
    )
    output = json.dumps(report, indent=2) + "\n"
    if args.out:
        args.out.write_text(output)
    print(output, end="")


if __name__ == "__main__":
    main()
