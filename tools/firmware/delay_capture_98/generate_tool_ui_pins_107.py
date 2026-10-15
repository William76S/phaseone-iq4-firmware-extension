#!/usr/bin/env python3
"""Generate exact unchanged native tool/UI call-site windows."""
from pathlib import Path
import hashlib, importlib.util, json, sys
ROOT=Path(__file__).resolve().parents[3]
spec=importlib.util.spec_from_file_location('native96',ROOT/'analysis/firmware/low_latency_preparation_96/inspect_native.py')
native=importlib.util.module_from_spec(spec);spec.loader.exec_module(native)
STOCK=native.Image(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin')
RANGES=[
 ('fa_constructor_sources',0x533bb0,0xb0),('fa_constructor_owner',0x533c64,8),
 ('dual_constructor_sources',0x536ee8,0xc4),('dual_constructor_owner',0x536fb0,8),
 ('bool_draw_font_and_stack',0x54a614,0x24),('bool_draw_original_text',0x54a63c,0x80),
 ('bool_draw_return',0x54a7a0,16),('label_draw_stack_font',0x4ad450,0x9c),
 ('label_draw_begin',0x4ad4f0,0x20),('label_draw_return',0x4ad8e0,16),
 ('control_timer_destructor_args',0x56e85c,8),('control_timer_destructor_after',0x56e868,0x20),
 ('root_getter',0x4e1a2c,0x18),('dialog_current',0x4e159c,0x4c),
 ('fa_frame_group_identity',0x685a7c,0x34),('fa_start_stop_abort_identity',0x685aec,0x60),
 ('large_bool_text_args',0x54a6e8,0x2c),('native_seconds_format',0xbadaa0,8),
 ('fa_progress_label_owner',0x533d38,0x48),('fa_progress_panel_switch',0x5356dc,0x68),
 ('uint_event_getter',0x4173b0,0x18),('client_subscribe',0x70fed8,0x30),
 ('native_ui_invalidation',0x4ac06c,0x98),('native_ui_event_saved_args',0x56da68,0x18),
 ('native_ui_event_epilogue',0x56e3d8,12),('uint_setter_notification',0x4175a8,0x94),
 ('fa_root_settings_published',0x532da8,0x60),('dialog_dirty_manager_wake',0x4e14bc,0x60),
 ('label_native_style_fields',0x4ad5e0,0x64),
]
def main():
 lines=['#ifndef IQ4_DELAY_TOOL_UI_PINS_107_H','#define IQ4_DELAY_TOOL_UI_PINS_107_H','#include <stdint.h>','#include <stddef.h>']
 rows=[]
 for i,(name,va,n) in enumerate(RANGES):
  b=STOCK.span(va,n);lines.append('static const unsigned char delay_tool_bytes107_%d[]={%s};'%(i,','.join('0x%02x'%c for c in b)))
  rows.append({'name':name,'va':hex(va),'bytes':n,'sha256':hashlib.sha256(b).hexdigest()})
 lines.append('static const struct {uintptr_t va;size_t size;const unsigned char *bytes;} delay_tool_pins107[]={')
 lines.extend('{0x%x,%d,delay_tool_bytes107_%d},'%(va,n,i) for i,(_,va,n) in enumerate(RANGES));lines.extend(['};','#endif',''])
 path=Path(__file__).with_name('tool_ui_pins_107.h');text='\n'.join(lines)
 if '--write' in sys.argv:path.write_text(text)
 else:assert path.read_text()==text
 out=ROOT/'analysis/firmware/delay_tools_107';out.mkdir(exist_ok=True)
 hooks=[(0x533c60,'BL','iq4_delay_tool_fa_ctor_wrapper_107'),(0x536fac,'BL','iq4_delay_tool_dual_ctor_wrapper_107'),
        (0x54a638,'B','iq4_delay_tool_draw_wrapper_107'),(0x4ad4ec,'B','iq4_delay_tool_label_wrapper_107'),
        (0x56e864,'BL','iq4_delay_tool_timer_destroy_107'),(0x56e3d4,'B','iq4_delay_tool_event_wrapper_107')]
 aliases={'iq4_delay_tool_native_ctor_107':0x56d590,'iq4_delay_tool_draw_continue_107':0x54a63c,
          'iq4_delay_tool_draw_return_107':0x54a7a0,'iq4_delay_tool_label_continue_107':0x4ad4f0,'iq4_delay_tool_label_return_107':0x4ad8e0,
          'iq4_delay_tool_event_continue_107':0x56e3d8}
 report={'level':'exact unchanged native instruction evidence','stock_sha256':hashlib.sha256(STOCK.data).hexdigest(),
         'hooks':[{'va':hex(va),'kind':kind,'before':STOCK.span(va,4).hex(),'symbol':sym} for va,kind,sym in hooks],
         'aliases':[{'symbol':sym,'va':hex(va),'before16':STOCK.span(va,16).hex()} for sym,va in aliases.items()],
         'ranges':rows,'meaning':'Tool delay presentation uses the actual shared TechCam backend ticket. Original Dual/FA capture controls keep their original exposure/Start DTOs. FA uses its visible progress-panel label while InProgress hides the Start panel.'}
 (out/'NATIVE_UI_CONTRACT.json').write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({'hooks':len(hooks),'ranges':len(rows),'output':'analysis/firmware/delay_tools_107/NATIVE_UI_CONTRACT.json'},indent=2))
if __name__=='__main__':main()
