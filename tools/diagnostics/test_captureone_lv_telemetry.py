import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

p=Path(__file__).with_name('captureone_lv_telemetry.py')
spec=importlib.util.spec_from_file_location('lv_telemetry',p);lv=importlib.util.module_from_spec(spec);spec.loader.exec_module(lv)

class TelemetryTests(unittest.TestCase):
    def parse(self,text,since='2026-10-17 03:00:00.000',until=None):
        with tempfile.TemporaryDirectory() as folder:
            p=Path(folder)/'CaptureOneCC.log';p.write_text(text)
            return lv.extract(p,since,until)
    def test_current_window_and_counter_reset(self):
        rows=[]
        for stamp,n in [('2026-10-16 03:00:00.000',7),('2026-10-17 03:00:00.000',99),('2026-10-17 03:00:00.020',0),('2026-10-17 03:00:00.040',1)]:
            for message in [f'LVIM frameNumber      {n}','LVIM width            1024','LVIM height           764']:
                rows.append(f'{stamp} (thread) | {message}\n')
        r=self.parse(''.join(rows));self.assertEqual(r['cadence']['frames'],3)
        self.assertEqual(r['cadence']['delivered_fps'],50)
        self.assertEqual(r['cadence']['counter_resets_or_reversals'],1)
        self.assertEqual(r['dimensions'],[{'width':1024,'height':764,'frames':3}])
    def test_private_and_unverified_properties_excluded(self):
        r=self.parse('2026-10-17 03:00:00.000 (thread) | PROP: 0x051603EE  Current Temperature  37  [read-only]\n'
                     '2026-10-17 03:00:00.001 (thread) | PROP: 0x0516000C  Sensor orientation  44.2  [read-only]\n'
                     '2026-10-17 03:00:00.002 (thread) | PROP: 0x012E0004  Firmware  7.01.19  [read-only]\n'
                     '2026-10-17 03:00:00.003 (thread) | PROP: 0x00000001  Password  never_export_me  [read-only]\n'
                     '2026-10-17 03:00:00.004 (thread) | filename="/Users/private/image.jpg"\n')
        text=json.dumps(r);self.assertNotIn('never_export_me',text);self.assertNotIn('/Users/',text)
        self.assertNotIn('44.2',text)
        self.assertEqual(r['cfexpress_temperatures'][0]['cfexpress_temperature_c'],37)
        self.assertEqual(r['firmware'][0]['version'],'7.01.19')
    def test_no_frames_and_upper_bound(self):
        r=self.parse('2026-10-17 03:00:01.000 (thread) | LVIM frameNumber 0\n',until='2026-10-17 03:00:00.999')
        self.assertIsNone(r['cadence']['delivered_fps']);self.assertEqual(r['cadence']['frames'],0)
        self.assertIsNone(r['host_reported_latency_ms']['median'])

if __name__=='__main__':unittest.main()
