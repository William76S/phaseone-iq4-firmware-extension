#!/usr/bin/env python3
"""Run unchanged production gallery.cpp with bounded/changing C-string storage.

Requires tests/run_current.py first for its recorded host compiler and geometry
object. Changes below affect only the native-memory fixture, not gallery.cpp.
"""
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "build/review129"
OUT.mkdir(parents=True, exist_ok=True)
source = (ROOT / "tools/firmware/double_exposure_gallery_78/test_gallery.cpp").read_text()
source = source.replace('#include "gallery.cpp"',
                        '#include "tools/firmware/double_exposure_gallery_78/gallery.cpp"', 1)
source = source.replace('directory=alloc(260);',
                        'directory=alloc(scenario=="short_directory"?14:260);', 1)
source = source.replace('if(covered(p,n)){memcpy(out,(void*)p,n);return 1;}',
    '''if(covered(p,n)){
      if(scenario=="changing_directory_tail"&&p==directory&&n==220)
        ((unsigned char*)directory)[100]^=1;
      memcpy(out,(void*)p,n);return 1;}''', 1)
source = source.replace('if(scenario!="badfile")assert(added==2);',
    '''if(scenario=="short_directory"||scenario=="changing_directory_tail"){
      assert(added==0&&count==1&&!iq4_de_gallery_pending_77());
      printf("REPRODUCED %s: valid path, registration=%d, pending=%u, gallery entries=%u\\n",
             scenario.c_str(),added,iq4_de_gallery_pending_77(),count);
      goto done;
    }
    if(scenario!="badfile")assert(added==2);''', 1)
generated = OUT / "gallery_directory.cpp"
generated.write_text(source)
results = json.loads((ROOT / "build/current-host-tests/RESULTS.json").read_text())
case = next(x for x in results["tests"] if x["name"] == "jpeg_gallery_identity")
sdk = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
argv = [x.replace("${ROOT}", str(ROOT)).replace("${HOST_SDK}", sdk)
        for x in case["compile_argv"]]
argv[argv.index("tools/firmware/double_exposure_gallery_78/test_delete.cpp")] = str(generated)
argv[argv.index("-o") + 1] = str(OUT / "gallery_directory")
# Existing fixture intentionally accepts either of two resolver paths.
argv += ["-Wno-logical-op-parentheses"]
subprocess.run(argv, cwd=ROOT, check=True)
text = ""
for scenario in ("preview", "short_directory", "changing_directory_tail"):
    result = subprocess.run([str(OUT / "gallery_directory"), scenario], cwd=ROOT,
                            capture_output=True, text=True, check=True)
    text += result.stdout
(OUT / "gallery_directory.log").write_text(text)
print(text, end="")
