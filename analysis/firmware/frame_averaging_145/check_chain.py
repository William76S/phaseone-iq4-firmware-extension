#!/usr/bin/env python3
"""Run the existing production ARM delay/UI chain with current boundary aliases.

Only adapts the offline test harness. It never modifies firmware or a camera.
The complete cancellation/ticket code executes. External capture routing is
represented by its original bool getter; that routing has separate host tests.
"""
from pathlib import Path
import hashlib
import json

ROOT=Path(__file__).resolve().parents[3]
BASE=ROOT/'analysis/firmware/delay_tools_108/check_production_chain.py'
assert hashlib.sha256(BASE.read_bytes()).hexdigest()=='d4bbf9f3b5e0633352b2e2004b800f058fdafef9214fd3eec7fea1835b8e6d55'
source=BASE.read_text()
old="(0x8f7de4, 'iq4_delay_start_wrapper_105', 0x94000000),"
new=old+"\n                (0x8f7dfc, 'iq4_delay_threshold_wrapper_121', 0x14000000),"
assert source.count(old)==1
source=source.replace(old,new)
needle="    (out / 'services.S').write_text(asm)"
extra="    asm += '.global iq4_delay_native_threshold_continue_121\\n.set iq4_delay_native_threshold_continue_121,0x8f7e00\\n'\n    asm += '.global iq4_capture_remote_value_123\\n.set iq4_capture_remote_value_123,0x41497c\\n'\n"
assert source.count(needle)==1
source=source.replace(needle,extra+needle)
source=source.replace("Path(__file__).with_name('PRODUCTION_CHAIN_EVIDENCE.json')", "(ROOT / 'analysis/firmware/frame_averaging_145/PRODUCTION_CHAIN_EVIDENCE.json')")
source=source.replace("'limitations': 'OS event", "'limitations': 'RemoteCapture routing is represented by the original boolean getter for this delay/UI-specific harness; current production remote routing is tested separately. OS event")
if __name__=='__main__':
    exec(compile(source,str(BASE),'exec'),{'__name__':'__main__','__file__':str(BASE)})
    p=Path(__file__).with_name('PRODUCTION_CHAIN_EVIDENCE.json')
    result=json.loads(p.read_text())
    result['adapter']={'path':str(Path(__file__).relative_to(ROOT)),'sha256':hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),'transformed_harness_sha256':hashlib.sha256(source.encode()).hexdigest()}
    p.write_text(json.dumps(result,indent=2)+'\n')
