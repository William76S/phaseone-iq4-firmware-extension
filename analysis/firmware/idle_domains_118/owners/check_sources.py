#!/usr/bin/env python3
"""Bind the read-only idle-owner review to actual current production sources.

This checks identities and control-flow anchors; it does not execute firmware,
simulate the scheduler or claim hardware quiescence.
"""
import hashlib
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
OUT = Path(__file__).with_name("SOURCE_CHECK.json")
PATHS = [
    "tools/firmware/low_latency_preparation_96/runtime.cpp",
    "tools/firmware/capture_capacity_70/storage_runtime.cpp",
    "tools/firmware/double_exposure_gallery_78/gallery.cpp",
    "tools/firmware/stock_jpeg_gallery_55/cold_scan.inc",
    "tools/firmware/double_exposure_core_75/core.cpp",
    "tools/firmware/jpeg_8k_80/render.cpp",
    "tools/firmware/tether_jpeg_97/router.cpp",
    "tools/firmware/f4_video_clean_77/control.c",
    "tools/firmware/f4_video_clean_77/session.c",
    "tools/firmware/f4_video_clean_77/source.c",
    "tools/firmware/f4_native_source_02/thread_calls.cpp",
    "tools/firmware/melody_99/runtime.cpp",
    "tools/firmware/melody_99/native_backend.cpp",
    "tools/firmware/melody_99/ui.cpp",
    "tools/firmware/power_diagnostics_116/activity.cpp",
    "tools/firmware/power_diagnostics_116/runtime.cpp",
    "tools/firmware/power_diagnostics_116/telemetry.cpp",
    "tools/firmware/power_policy_117/runtime.cpp",
    "tools/firmware/power_policy_117/native.cpp",
    "tools/firmware/power_policy_117/backend.cpp",
]


def digest(p):
    b = p.read_bytes()
    return {"bytes": len(b), "sha256": hashlib.sha256(b).hexdigest()}


def main():
    recipes = json.loads((ROOT / "tools/repro/recipes.json").read_text())
    earlier = json.loads((ROOT / "analysis/firmware/idle_power_111/extension_idle.json").read_text())
    old = {s["path"]: s for s in earlier["sources"]}
    result = []
    for path in PATHS:
        actual = digest(ROOT / path)
        matching = []
        for i, obj in enumerate(recipes["objects"]):
            for kind in ("sources", "dependencies"):
                for source in obj.get(kind, []):
                    if source["path"].removeprefix("${ROOT}/") == path:
                        assert source["sha256"] == actual["sha256"], path
                        matching.append({"object_index": i, "role": kind})
        if not matching and path.endswith("/cold_scan.inc"):
            parent = "tools/firmware/double_exposure_gallery_78/gallery.cpp"
            assert '#include "../stock_jpeg_gallery_55/cold_scan.inc"' in (ROOT / parent).read_text()
            frozen = next(s for s in recipes["project_source_header_closure"]
                          if s["path"].removeprefix("${ROOT}/") == path)
            assert frozen["sha256"] == actual["sha256"], path
            matching.append({"role": "literal_include", "consumer": parent,
                             "hash_record": "project_source_header_closure"})
        assert matching, f"not in production recipes: {path}"
        result.append({"path": path, **actual, "recipe_memberships": matching,
                       "same_as_reviewed_7_1_17": actual["sha256"] == old[path]["sha256"] if path in old else None})
    anchors = [
        (PATHS[0], "may_request?1:500", "Original interface retains 500ms timeout"),
        (PATHS[1], "timeout&&timeout<600?timeout:600", "JPEG empty worker retains 600ms timeout"),
        ("tools/firmware/f4_native_source_02/thread_calls.cpp", "timeout[2]={0,100000000}", "video worker wait is 100ms"),
        ("tools/firmware/f4_video_clean_77/control.c", "if(failed||!initialise())return 0;", "video mode toggle can create worker before recording"),
        ("tools/firmware/melody_99/runtime.cpp", "else if(!backend.rest(backend.context,chunk_ms))", "melody no-command waits remain timed"),
        ("tools/firmware/power_policy_117/runtime.cpp", "iq4_power_telemetry_sample_116(&baseline,&s);tick(now,s);", "DVFS uses full diagnostic sampler"),
        ("tools/firmware/power_diagnostics_116/telemetry.cpp", "read_temperatures(r);", "full sampler also reads thermal nodes"),
    ]
    checks = []
    for path, token, description in anchors:
        text = (ROOT / path).read_text()
        assert token in text, description
        checks.append({"path": path, "line": text[:text.index(token)].count("\n") + 1,
                       "anchor": token, "description": description, "present": True})
    report = {
        "schema": "iq4_idle_owners_static_review_118_v1",
        "date": "2026-10-17",
        "source_commit": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
        "release": json.loads((ROOT / "tools/repro/release.json").read_text()),
        "scope": "Source identities and static wait/ownership review only",
        "camera_accessed": False, "production_modified": False,
        "built": False, "hardware_tested": False,
        "sources": result, "anchor_checks": checks,
        "all_recipe_listed_reviewed_sources_match": True,
        "include_fragment": "cold_scan.inc matches project_source_header_closure and is reached by a verified literal include from the current gallery.cpp",
        "limits": ["No runtime power/temperature/clock measurement",
                   "Timeout cadence is not measured scheduler wakeup rate",
                   "Retained safety owner is not proof of active pixel processing",
                   "Native all-zero owner state is not physical rail/clock-off proof"],
    }
    OUT.write_text(json.dumps(report, indent=2) + "\n")
    print(f"PASS {len(result)} current production source identities; {len(checks)} static anchors")


if __name__ == "__main__":
    main()
