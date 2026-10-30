#!/usr/bin/env python3
"""Count guarded reads before and after the reviewed UI fast-path change.

This does not modify production sources. Counts describe fixture calls, not
device elapsed time or the frequency of actual UI paints.
"""
from pathlib import Path
import hashlib
import json
import platform
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[4]
HERE = Path(__file__).resolve().parent
MODULE = ROOT / "tools/firmware/delay_capture_98"
BASE_COMMIT = "1062313207994e69294e3a41b8401c08c8101143"
BASE_HASHES = {
    "tool_ui_107.cpp": "b67fc01663275538f234f29505b51f21bdc2c280475aa66de203c637a0166117",
    "test_tool_ui_107.cpp": "a7f2ac78d6d79fbaf9bbdd4b86d9c50bab48452f268f08e0aa97794a5434da6e",
}


def before(name):
    value = subprocess.check_output(["git", "show", f"{BASE_COMMIT}:tools/firmware/delay_capture_98/{name}"], cwd=ROOT)
    assert hashlib.sha256(value).hexdigest() == BASE_HASHES[name]
    return value.decode()


def main():
    runtime = before("tool_ui_107.cpp")
    fast = (MODULE / "tool_ui_107.cpp").read_text()
    test = before("test_tool_ui_107.cpp")
    test = "static unsigned long measured_reads;\n" + test
    test = test.replace('extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n){',
                        'extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n){ ++measured_reads;')
    test = test.replace("int main(){", "void regression_suite(){")
    test += r'''
int main(){
 fixture(); milliseconds=0; measured_reads=0; snapshots=0;
 require(overlay(0)==0); printf("METRIC no_ticket_button %lu %u\n",measured_reads,snapshots);
 measured_reads=0; snapshots=0;
 require(progress()==0); printf("METRIC no_ticket_progress %lu %u\n",measured_reads,snapshots);
 measured_reads=0; snapshots=0;
 uintptr_t remote=0,abort=0;
 require(iq4_delay_tool_input_107(0x12345678,0x87654320,&remote,&abort)==0);
 printf("METRIC unrelated_input %lu %u\n",measured_reads,snapshots);
 measured_reads=0; snapshots=0; milliseconds=3000;
 require(overlay(0)==1); printf("METRIC active_ticket_button %lu %u\n",measured_reads,snapshots);
 regression_suite();
 return 0;
}
'''
    assert fast != runtime
    output = {"kind": "isolated host fixture guarded-read counts", "device_timing": False,
              "before_commit": BASE_COMMIT, "before_source_sha256": BASE_HASHES,
              "sources": {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest()
                          for p in (MODULE / "tool_ui_107.cpp", MODULE / "test_tool_ui_107.cpp")},
              "variants": {}}
    with tempfile.TemporaryDirectory(prefix="iq4-fa-ui-") as temporary:
        directory = Path(temporary)
        test_path = directory / "test.cpp"
        test_path.write_text(test)
        for name, source in (("before", runtime), ("after", fast)):
            runtime_path = directory / "runtime.cpp"
            runtime_path.write_text(source)
            exe = directory / name
            sysroot = []
            if platform.system() == "Darwin":
                sdk = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
                sysroot = ["-isysroot", sdk, "-isystem", sdk + "/usr/include/c++/v1"]
            subprocess.run(["clang++", "-std=c++17", "-O2", *sysroot, "-DIQ4_DELAY_TOOLS_HOST107",
                            "-I", str(MODULE), str(runtime_path), str(test_path), "-o", str(exe)], check=True)
            result = subprocess.run([str(exe)], check=True, text=True, capture_output=True)
            cases = {}
            for line in result.stdout.splitlines():
                if line.startswith("METRIC "):
                    _, case, reads, snapshots = line.split()
                    cases[case] = {"self_read_calls": int(reads), "snapshot_calls": int(snapshots)}
            output["variants"][name] = {"cases": cases, "regression_exit": result.returncode}
        production = directory / "production-regression"
        subprocess.run(["clang++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror", "-UNDEBUG",
                        *sysroot, "-DIQ4_DELAY_TOOLS_HOST107", "-I", str(MODULE),
                        str(MODULE / "tool_ui_107.cpp"), str(MODULE / "test_tool_ui_107.cpp"),
                        "-o", str(production)], check=True)
        regression = subprocess.run([str(production)], check=True, text=True, capture_output=True)
        output["production_regression"] = {"exit": regression.returncode, "stdout": regression.stdout}
    (HERE / "COUNTS.json").write_text(json.dumps(output, indent=2) + "\n")
    print(json.dumps(output, indent=2))


if __name__ == "__main__":
    main()
