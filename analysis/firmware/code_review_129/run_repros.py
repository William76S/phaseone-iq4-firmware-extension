#!/usr/bin/env python3
"""Reproduce the 7.5.10 review findings on the host; never contacts a camera.

Run tests/run_current.py first. The recorded compiler command and native test
fixtures are reused; production source files are not rewritten.
"""
import hashlib
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "build/review129"
HERE = Path(__file__).resolve().parent


def identity(path):
    data = path.read_bytes()
    return {"path": str(path.relative_to(ROOT)), "bytes": len(data),
            "sha256": hashlib.sha256(data).hexdigest()}


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    host_path = ROOT / "build/current-host-tests/RESULTS.json"
    host = json.loads(host_path.read_text())
    assert host["all_passed"]
    (OUT / "HOST_RESULTS.json").write_bytes(host_path.read_bytes())
    case = next(x for x in host["tests"] if x["name"] == "jpeg_receipt_retry")
    sdk = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
    argv = [x.replace("${ROOT}", str(ROOT)).replace("${HOST_SDK}", sdk)
            for x in case["compile_argv"]]
    argv[argv.index("tools/firmware/jpeg_only_retire_75/test_receipt.cpp")] = str(
        HERE / "repro_receipt_contention.cpp")
    argv[argv.index("-o") + 1] = str(OUT / "receipt_contention")
    # The included baseline main is renamed and never called by this repro.
    argv += ["-Wno-return-type"]
    subprocess.run(argv, cwd=ROOT, check=True)
    receipt = subprocess.run([str(OUT / "receipt_contention")], cwd=ROOT,
                             capture_output=True, text=True, check=True)
    (OUT / "receipt_contention.log").write_text(receipt.stdout)
    gallery = subprocess.run(["python3", str(HERE / "repro_gallery_directory.py")],
                             cwd=ROOT, capture_output=True, text=True, check=True)
    print(receipt.stdout + gallery.stdout, end="")
    source_lock = json.loads((ROOT / "build/repro7.5.10/SOURCE_LOCK.json").read_text())
    checked, unavailable, mismatched = [], [], []
    for member in source_lock["members"]:
        path = ROOT / member["path"]
        if not path.is_file():
            unavailable.append(member["path"])
        elif identity(path)["sha256"] != member["sha256"]:
            mismatched.append(member["path"])
        else:
            checked.append(member["path"])
    assert not mismatched
    inputs = [
        "tools/firmware/jpeg_only_retire_75/receipt.cpp",
        "tools/firmware/jpeg_only_retire_75/test_receipt.cpp",
        "tools/firmware/capture_capacity_70/storage_runtime.cpp",
        "tools/firmware/double_exposure_gallery_78/gallery.cpp",
        "tools/firmware/double_exposure_gallery_78/test_gallery.cpp",
        "tools/firmware/stock_jpeg_gallery_55/cold_scan.inc",
        "tools/firmware/stock_jpeg_gallery_55/geometry.c",
        "analysis/firmware/code_review_129/repro_receipt_contention.cpp",
        "analysis/firmware/code_review_129/repro_gallery_directory.py",
        "analysis/firmware/code_review_129/run_repros.py",
    ]
    evidence = {
        "date": "2026-10-22", "firmware_version": "7.5.10",
        "level": "static_and_host", "camera_accessed": False,
        "hardware_acceptance": False, "production_source_modified": False,
        "artifacts": [identity(ROOT / x) for x in (
            "build/repro7.5.10/linked/P1Linux_RatioMask_JPEG_7.05.10.bin",
            "deploy/iq4_7.5.10/IQ4_7.5.10.fwp")],
        "source_lock": {"matched": len(checked), "unavailable": unavailable,
                        "mismatched": mismatched},
        "baseline_host_suite": {"groups": len(host["tests"]),
            "invocations": sum(len(x["runs"]) for x in host["tests"]),
            "all_passed": True, "saved_result": identity(OUT / "HOST_RESULTS.json")},
        "inputs": [identity(ROOT / x) for x in inputs],
        "repros": {
            "receipt_one_shot_contention": {"exit": receipt.returncode,
                "stdout": receipt.stdout,
                "scope": "Unmodified production receipt.cpp; real competing host thread and temporary files; native camera ports simulated."},
            "composite_gallery_directory": {"exit": gallery.returncode,
                "stdout": gallery.stdout,
                "scope": "Unmodified production gallery.cpp; bounded native-memory, card and JPEG probe fixtures; no camera filesystem accessed."},
        },
    }
    (HERE / "EVIDENCE.json").write_text(json.dumps(evidence, indent=2) + "\n")


if __name__ == "__main__":
    main()
