#!/usr/bin/env python3
"""Check reviewed immutable windows and regenerate observer-only pins."""
from pathlib import Path
import hashlib
import importlib.util
import json
import sys

ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
review = json.loads((HERE / "native_ranges.json").read_text())
spec = json.loads((ROOT / "tools/repro/production_spec.json").read_text())
data = (ROOT / spec["stock"]["path"]).read_bytes()
assert hashlib.sha256(data).hexdigest() == review["stock_sha256"] == spec["stock"]["sha256"]
module_spec = importlib.util.spec_from_file_location("trace99_elf", ROOT / "tools/firmware/f1_user_elf_append_03/elf_append.py")
module = importlib.util.module_from_spec(module_spec)
sys.modules[module_spec.name] = module
module_spec.loader.exec_module(module)
elf = module.Elf(data, 2)
covered = set()
for s in review["ranges"]:
    va, n = s["va"], s["bytes"]
    off = elf.va_offset(va, n)
    assert hashlib.sha256(data[off:off+n]).hexdigest() == s["sha256"], s["name"]
    covered.update(range(va, va+n))
# RegisterTable initializes two fields in the otherwise fixed XTrig descriptor.
# Pin its identity, register index, mask and name pointer, never its pre-init zeros.
for field in review.get("runtime_initialized_fields", []):
    owner = next(s for s in review["ranges"] if s["name"] == field["descriptor"])
    va, n = field["va"], field["bytes"]
    assert owner["va"] <= va and va + n <= owner["va"] + owner["bytes"]
    assert set(range(va, va+n)) <= covered
    off = elf.va_offset(field["writer_va"], 4)
    assert data[off:off+4].hex() == field["writer_instruction_hex"], field["name"]
    covered.difference_update(range(va, va+n))
for hook in spec["BL_hooks"] + spec["auxiliary_hooks"] + review["proposed_BL_hooks"]:
    covered.difference_update(range(hook["va"], hook["va"]+4))
spans = []
for va in sorted(covered):
    if spans and spans[-1][1] == va: spans[-1][1] += 1
    else: spans.append([va, va+1])
out = ["#ifndef IQ4_STANDBY_TRACE99_PINS_H", "#define IQ4_STANDBY_TRACE99_PINS_H",
       "struct TracePin99 {uintptr_t va;size_t size;const unsigned char *bytes;};"]
for i, (a, z) in enumerate(spans):
    off = elf.va_offset(a, z-a)
    out.append("static const unsigned char trace_bytes99_%d[]={%s};" % (i, ",".join("0x%02x" % b for b in data[off:off+z-a])))
out.append("static const TracePin99 trace_pins99[]={")
out += ["{0x%x,%d,trace_bytes99_%d}," % (a,z-a,i) for i,(a,z) in enumerate(spans)]
out += ["};", "#endif", ""]
(HERE / "pins.h").write_text("\n".join(out))
print(len(spans), "standby trace original-byte windows")
