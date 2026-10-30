#!/usr/bin/env python3
"""Read-only, exact-original FA sequence audit. No camera access or patching."""
import hashlib, importlib.util, json
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
spec = importlib.util.spec_from_file_location('capture123', ROOT/'analysis/firmware/capture_input_123/check_native.py')
m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
im = m.Image()
assert im.text(0xbb1318) == 'ShutterMode'
assert im.text(0xbb13c8) == 'BlackControl'
assert im.typ(0xbb3a78) == '11OsDataEventI11ShutterModeE'
assert im.ptr(0xbb3a78 + 0x40) == 0x453240
assert im.ptr(0xbb3a78 + 0x48) == 0x453274
assert im.word(0x57edd0) == 0x9120a004  # Settings + 0x828, not BlackControl.
assert im.word(0x57ede0) == 0x910c6001  # ShutterMode name bb1318.
assert im.word(0x57eed0) == 0x913ca004  # True BlackControl at Settings+f28.
assert im.word(0x57eee0) == 0x910f2001  # True BlackControl name bb13c8.
assert im.word(0x79ff08) == 0x52800041 # ShutterMode=2.
assert im.word(0x79ff84) == 0x52800021 # FrameAveragingMode=1.
assert im.text(0xbf8480) == 'FrameAveragingHasGap'
assert im.text(0xbf8498) == 'FrameAveragingFrameTimeMs'
assert im.text(0xbb1850) == 'FrameAveragingTotalTime'
assert im.text(0xbb17e8) == 'FrameAveragingUseNormalBlackCalibration'
states = [im.text(im.ptr(0xd74a48+8*i)) for i in range(4)]
assert states == ['Idle','Setup','Capture','Restore']
windows = [
 ('settings_shutter_mode_and_true_black_control',0x57edcc,0x57ef34),
 ('shutter_mode_typed_dto',0x580824,0x5808c0),
 ('fa_group_constructor_count_total_binding',0x41a7f4,0x41a828),
 ('fa_setting_names_and_defaults',0x57f600,0x57f6d8),
 ('fa_event_group_constructor',0x685a64,0x685c2c),
 ('fa_handler_states',0x79f600,0x79f6a8),
 ('fa_idle_ready_and_start',0x79f79c,0x79f8d4),
 ('fa_setup_ready',0x79f8d4,0x79faec),
 ('fa_completion_abort_stop',0x79faec,0x79fd98),
 ('fa_one_remote_and_restore_wait',0x79fde4,0x79fe98),
 ('fa_setup_restore_settings',0x79fe98,0x7a0054),
 ('fa_frame_time_and_count',0x7a0054,0x7a02a0),
 ('fa_phase_timer',0x7a02a0,0x7a03bc),
 ('fa_time_max_helper',0x7a06dc,0x7a0714),
 ('readout_time_helper',0x794d68,0x794ec8),
 ('black_decision',0x793fd0,0x7941f8),
 ('capture_plan',0x7941f8,0x7942b0),
 ('default_black_and_fa_dispatch',0x79c4d4,0x79c558),
 ('fa_body_black_decision',0x79b748,0x79b778),
 ('fa_capture_loop_count_stop_abort',0x79b9e8,0x79bb0c),
 ('fa_one_result_after_loop',0x79bb0c,0x79bd90),
 ('fa_ui_close_abort_active_clear',0x5351e8,0x535224),
]
report = {
 'level':'static original AArch64 instruction/data audit',
 'camera_accessed':False,'production_source_changed':False,
 'original': {'path':m.ORIGINAL,'sha256':m.SHA},
 'states':states,
 'critical_correction':{
   'wrong_prior_label':'capture_input_123 and delay_tools_cancel_107 emulation labels call Settings+0x828 BlackControl',
   'proven_actual':'Settings+0x828 is ShutterMode, getter453240/setter453274, typed DTO bb3a78',
   'true_black_control':'Settings+0xf28, name bb13c8, constructed57eecc..57eef0',
   'impact':'The original FA setup forces ShutterMode=2, not BlackControl=2; prior service-double tests prove saved-value handling but do not prove any BlackControl modification.'},
 'timing':{
   'single_frame_exposure':'sensor settings+e8 ->40c880 ->71b538 seconds ->multiply1000000; normal averaging mode1 does not divide exposure by frame count',
   'target_duration':'FA group+518 -> Settings+3a48 FrameAveragingTotalTime, converted through71b538 to seconds, then milliseconds',
   'target_frame_count':'FA group+520 -> Settings+35f8 FrameAveragingNoOfFrames',
   'readout_estimate':'794d68 uses sensor virtual+90 and adds500us; includes compression/sensor operation/ISO/crop-related inputs',
   'selection':'Try FrameAverageSensorCompression=5; if exposure_us<minimum_period_us select1 and recompute period',
   'frame_time_ms':'floor(max(exposure_us,minimum_period_us)/1000)',
   'has_gap':'exposure_us < minimum_period_us',
   'frame_count':'floor(target_duration_ms/frame_time_ms)',
   'capture_admission':'native Idle handler requires Ready and frame_count>1',
   'limitation':'Planning arithmetic is not a hardware timestamp measurement; actual cadence, initialization and finalization overhead require device traces.'},
 'sequence':{
   'start':'save ShutterMode, shutter exposure, TechCamES; set InProgress; ShutterMode2; TechCamEStrue; CurrentFrame0; FAMode1; clear Abort/Stop; enter Setup',
   'setup':'wait FrameAveragingLastFrameUpdate and (ShutterType2 or CameraType3); timer500ms emits diagnostics but does not mean fixed inter-frame pause',
   'capture':'publish one GlobalRemote and enter Capture; CM dispatch79c52c calls FA acquisition body79b2d8; body runs the frame loop',
   'stop':'one-shot latched request routed to CM Stop; current count read and divider/result follow native partial-sequence completion',
   'abort':'AbortMsgDisabled and DbAbortCapture set, mode/inprogress clear, Restore state; not equivalent to finish-and-save',
   'restore':'500ms timer then restore saved ShutterMode, shutter exposure and TechCamES; Idle',
   'close':'UI closes by FA Abort and Activefalse; remembered duration does not implicitly arm main-screen captures'},
 'black_reference':{
   'not_changed_by_setup':'No true BlackControl write in 79fe98..7a0054',
   'conditional':'FA stage1 calls original black decision793fd0 at79b758; positive result requests additional native plan stages8,5,9 through79c530..554',
   'normal_black_default':'FrameAveragingUseNormalBlackCalibration defaulttrue at57f648..668; dispatch79c4f8..514 routes stage5 to ordinary body799b78 when true',
   'limit':'Do not claim one dark exposure per light frame or a fixed number for all formats/settings. Sensor-internal sampling and abnormal/retry paths not measured.'},
 'result':{
   'observed':'FA body ends accumulation/readout, waits compression and fetches one compressed result/preview address after loop; parent CM then owns publication',
   'limit':'No host repeated JPEG average; no intermediate light-frame IIQ file publication found in FA loop. Full final-IIQ metadata and pixel accumulation are investigated separately.'},
 'windows':[{'name':n,'va':hex(a),'end_exclusive':hex(b),'sha256':hashlib.sha256(im.span(a,b-a)).hexdigest()} for n,a,b in windows]
}
(HERE/'EVIDENCE.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps({'result':'PASS','states':states,'windows':len(windows),'correction':'Settings+828 is ShutterMode, not BlackControl'}))
