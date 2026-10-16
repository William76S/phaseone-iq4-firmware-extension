"""Read-only exact-stock audit; no device access or target execution."""
import hashlib, importlib.util, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
s=importlib.util.spec_from_file_location('native_generate',ROOT/'tools/firmware/power_policy_117/native_generate.py')
n=importlib.util.module_from_spec(s);s.loader.exec_module(n);span=n.image()
original=ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin'
b=original.read_bytes();ph=struct.unpack_from('<Q',b,32)[0];size,count=struct.unpack_from('<HH',b,54)
targets={0x8ca3ec:'register_client',0x8ca4c4:'lookup_client',0x8ca598:'request',0x8ca708:'release',0x8ca888:'request_wait'}
def bls(a,z):
 out=[]
 for p in range(a,z,4):
  w=struct.unpack('<I',span(p,4))[0]
  if w&0xfc000000!=0x94000000:continue
  d=w&0x3ffffff;d=d-(1<<26) if d&(1<<25) else d;t=p+(d<<2)
  if t in targets:out.append({'site':hex(p),'target':hex(t),'function':targets[t]})
 return out
allcalls=[]
for i in range(count):
 h=struct.unpack_from('<IIQQQQQQ',b,ph+i*size)
 if h[0]==1 and h[1]&1:allcalls.extend(bls(h[3],h[3]+h[5]-(h[5]%4)))
windows=[('usb_property_creation',0x41a9d4,0x41aa4c),('usb_block_property_creation',0x423354,0x42337c),('usb_ctor_arguments',0x425078,0x4250c8),('usb_connection_ctor',0x872cc8,0x872fc0),('usb_connection_loop',0x872fc0,0x87334c),('iqp_ping_request',0x8526b0,0x852774),('iqp_ping_reply',0x852774,0x852884),('iqp_queue_send',0x851b64,0x851c3c),('iqp_get_property_state_dispatch',0x88298c,0x882dc0)]
report={'schema':'iq4_dvfs75_passive_tether_static_review_v1','stock_sha256':n.SHA,'validation':'offline exact original executable and extension source; no device or current Capture One packet trace','camera_accessed':False,
'generic_resource_api_direct_calls_in_iqp':bls(0x84b000,0x89a000),'global_registration_call_sites':[x for x in allcalls if x['function']=='register_client'],
'windows':[{'name':name,'start':hex(a),'end_exclusive':hex(z),'sha256':hashlib.sha256(span(a,z-a)).hexdigest()} for name,a,z in windows],
'usb_ctor_property_arguments':[{'offset':'0x280','name':'UsbEnabledAndBoundToClient','literal':'0x9f4658','main_stack':'0x1aa8'}, {'offset':'0x288','name':'UsbEnabledInManager','literal':'0x9f4630','main_stack':'0x1ab8'}, {'offset':'0x290','name':'UsbEnabledInFfs','literal':'0x9f4648','main_stack':'0x1ab0'}, {'offset':'0x298','name':'BlockUsbManager','literal':'0x9f57d8','main_stack':'0x1290'}],
'findings':[
'USB connection virtual accesses in the reviewed loop use the four traced boolean properties, rather than a Working/PL/GTH resource client.',
'Ping request/reply constructs protocol messages and dispatches through 0x851b64 to the task message receiver. The reviewed functions contain no direct DeviceRequest API or Working timer operation.',
'No persistent Working/PL/GTH owner or unconditional Working reacquisition was identified in the reviewed connection and heartbeat paths.',
'Extension tether activity tracks actual worker/pending/send state, not a passive connected boolean. No production guard was weakened for passive tether.',
'The existing all-owner/native-requested/native-actual, work leases, known-owner, CPU and I/O checks still apply when tethered. Host-initiated LV, image processing/transfer, device control or other real resource work may keep the camera at its original frequency.'
],
'limits':[
'No trace of this particular Capture One version/session was collected. A host can poll or command more than protocol ping, and property dispatch is virtual. This audit is not an exhaustive proof that every possible property read is free of hardware access.',
'The full call graph and kernel USB-driver rail activity were not reconstructed. No claim of measured tethered idle frequency, actual watts, or temperature is made.',
'If real host commands retain Working or repeatedly restart its grace, policy intentionally retains performance. Bypassing that owner is not justified by passive-link intent.'
]}
report['audit_script_sha256']=hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
report['extension_inputs']=[{'path':str(p.relative_to(ROOT)), 'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in [ROOT/'tools/firmware/power_diagnostics_116/activity.cpp', ROOT/'tools/firmware/tether_jpeg_97/router.cpp', ROOT/'tools/firmware/power_policy_117/runtime.cpp', ROOT/'tools/firmware/power_policy_117/native.cpp']]
assert report['global_registration_call_sites']
out=Path(__file__).with_name('EVIDENCE.json');out.write_text(json.dumps(report,indent=2)+'\n')
print('global registration sites:',len(report['global_registration_call_sites']))
print('IQP direct resource calls:',report['generic_resource_api_direct_calls_in_iqp'])
print('saved',out.relative_to(ROOT))
