#!/usr/bin/env python3
"""Check each runtime pin predicate's own narrow mutation set in the sealed User.

This is deliberately independent of the global registered-hook exception list:
unchanged groups accept no byte mutations, cancellation permits exactly three
specific B/BL words, its FA extension permits exactly five specific BL words,
and the shortcut / Manual WB consumers declare only their precise shared hooks.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,re,struct,sys
ROOT=Path(__file__).resolve().parents[3]

STRICT=[
 ('standby_timer96','tools/firmware/low_latency_preparation_96/timer_pins.h','tools/firmware/low_latency_preparation_96/timer_ui.cpp'),
 ('standby_value105','tools/firmware/low_latency_preparation_96/timer_value_pins_105.h','tools/firmware/low_latency_preparation_96/timer_ui.cpp'),
 ('standby_draw106','tools/firmware/low_latency_preparation_96/draw_pins_106.h','tools/firmware/low_latency_preparation_96/timer_ui.cpp'),
 ('standby_source108','tools/firmware/low_latency_preparation_96/draw_source_pins_108.h','tools/firmware/low_latency_preparation_96/timer_ui.cpp'),
 ('delay_tool_ui107','tools/firmware/delay_capture_98/tool_ui_pins_107.h','tools/firmware/delay_capture_98/tool_ui_107.cpp'),
]
SHORTCUT=[(0x4b81f4,'BL','iq4_manual_wb_icon_init_84','93000094')]
WB=[(0x4ad4ec,'B','iq4_delay_tool_label_wrapper_107','e00f41f9'),
    (0x4addf0,'B','iq4_standby_image_draw_wrapper_108','e02740f9')]
CANCEL=[
 (0x8f7e10,'BL','iq4_delay_timer_arm_105','ce76f897'),
 (0x8f8460,'B','iq4_delay_tick_wrapper_105','e04740f9'),
 (0x8f7de4,'BL','iq4_delay_start_wrapper_105','5173ec97'),
]
FA=[
 (0x534d3c,'BL','iq4_delay_fa_control_107','1d7ffb97'),
 (0x534d6c,'BL','iq4_delay_fa_control_107','117ffb97'),
 (0x5351f8,'BL','iq4_delay_fa_control_107','ee7dfb97'),
 (0x8f7de4,'BL','iq4_delay_start_wrapper_105','5173ec97'),
 (0x8f7e10,'BL','iq4_delay_timer_arm_105','ce76f897'),
]

def identity(path):
 path=Path(path);data=path.read_bytes();return {'path':str(path.relative_to(ROOT)),'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}

def module(name,relative):
 spec=importlib.util.spec_from_file_location(name,ROOT/relative);value=importlib.util.module_from_spec(spec);sys.modules[name]=value;spec.loader.exec_module(value);return value

def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--build',default='build/repro7.1.15/linked')
 ap.add_argument('--output',default='analysis/firmware/delay_ui_108/LINKED_RUNTIME_PINS.json')
 a=ap.parse_args();directory=ROOT/a.build;output=ROOT/a.output
 build=json.loads((directory/'BUILD.json').read_text());report=json.loads((directory/'LINK_REPORT.json').read_text())
 user_row=identity(ROOT/build['User']['path']);stock_row=identity(ROOT/build['stock']['path'])
 assert user_row==build['User'] and stock_row==build['stock']
 assert stock_row['sha256']=='9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
 assert user_row['sha256']==report['candidate_sha256'] and report['baseline_sha256']==stock_row['sha256']
 parser=module('delay108_runtime_pin_parser','tools/firmware/f1_f3_f4_user_integration_05/verify_runtime_pins.py')
 elf_module=module('delay108_runtime_pin_elf','tools/firmware/f1_user_elf_append_03/elf_append.py')
 user=elf_module.Elf((ROOT/user_row['path']).read_bytes(),2);stock=elf_module.Elf((ROOT/stock_row['path']).read_bytes(),2)
 def span(image,va,n):
  offset=image.va_offset(va,n);return bytes(image.data[offset:offset+n])
 sources=sorted({s for _,_,s in STRICT}|{'tools/firmware/delay_capture_98/shortcut_icon_108.cpp','tools/firmware/manual_white_balance_84/ui.cpp','tools/firmware/delay_capture_98/tool_pin_compat_107.h','tools/firmware/delay_capture_98/cancel.cpp','tools/firmware/melody_99/shared_pins.h'})
 input_ids=[identity(ROOT/p) for p in sources]
 # Bind the manually reviewed implementation contracts, not a global hook set.
 cancel_text=(ROOT/'tools/firmware/delay_capture_98/cancel.cpp').read_text()
 fa_text=cancel_text.split('static bool fa_pins(){',1)[1].split('static void notify_fa_abort',1)[0]
 declared=[(int(va,16),name,int(before,16)) for va,name,before in re.findall(r'\{(0x[0-9a-f]+),\(uintptr_t\)&(\w+),(0x[0-9a-f]+)\}',fa_text)]
 assert declared==[(va,name,int.from_bytes(bytes.fromhex(before),'little')) for va,_,name,before in FA]
 assert 'hooks,5)' in fa_text
 cancel_pin_body=cancel_text.split('static bool pins(){',1)[1].split('struct Identity',1)[0]
 assert 'for(unsigned i=0;i<3;++i)' in cancel_pin_body
 for va,_,name,_ in CANCEL:assert hex(va) in cancel_pin_body and '&'+name in cancel_pin_body
 assert 'i==1?0x14000000u:0x94000000u' in cancel_pin_body
 shortcut_text=(ROOT/'tools/firmware/delay_capture_98/shortcut_icon_108.cpp').read_text()
 assert 'const Iq4UiPinHook99 permitted={0x4b81f4,wb_hook(),0x94000093};' in shortcut_text
 assert '(uintptr_t)&iq4_manual_wb_icon_init_84' in shortcut_text
 wb_text=(ROOT/'tools/firmware/manual_white_balance_84/ui.cpp').read_text()
 for site in ['0x4ad4ec','0x4addf0']:assert site in wb_text,'Manual WB runtime permits no '+site+' hook'
 assert '0x4e12f8' in wb_text and 'capture_show_target()' in wb_text
 assert '(uintptr_t)&iq4_delay_tool_label_wrapper_107' in wb_text
 assert '(uintptr_t)&iq4_standby_image_draw_wrapper_108' in wb_text
 assert '(uintptr_t)&iq4_capture_mode_show_79' in wb_text
 assert 'image?0xf94027e0:0xf9410fe0' in wb_text
 assert 'image?standby_image_target_108():delay_label_target_107(),0x14000000u' in wb_text
 linked_hooks={h['va']:h for h in report['hooks']+report['auxiliary_hooks']}
 def exact_hook(contract):
  va,kind,name,before=contract;h=linked_hooks[va]
  original=span(stock,va,4);actual=span(user,va,4);target=report['own_symbols'][name]
  assert original.hex()==before and h['old_bytes']==before and h['new_bytes']==actual.hex()
  assert h['symbol']==name and h['new_target']==target
  word=int.from_bytes(actual,'little');opcode=0x14000000 if kind=='B' else 0x94000000
  assert word&0xfc000000==opcode
  displacement=word&0x3ffffff;displacement=displacement-(1<<26) if displacement&(1<<25) else displacement
  assert va+displacement*4==target
  delta=target-va;assert delta%4==0 and -(1<<27)<=delta<(1<<27)
  assert word==opcode|((delta//4)&0x3ffffff)
  return {'va':hex(va),'branch_kind':kind,'symbol':name,'target':hex(target),'original_hex':before,'actual_hex':actual.hex(),'exact_opcode_and_destination_match':True}
 def group(label,header,source,allowed,permits_stock=False):
  windows=parser.parse(ROOT/header);mutations={va:exact_hook((va,kind,name,before)) for va,kind,name,before in allowed}
  result=[];seen=set()
  for va,original in windows:
   before=bytes(original);actual=span(user,va,len(before));assert span(stock,va,len(before))==before,(label,hex(va),'header is not original')
   wanted=bytearray(before);local=[]
   for at,h in mutations.items():
    if va<=at<va+len(before):
     assert at+4<=va+len(before)
     assert before[at-va:at-va+4].hex()==h['original_hex'];wanted[at-va:at-va+4]=bytes.fromhex(h['actual_hex']);local.append(hex(at));seen.add(at)
   matches=actual==wanted
   unexpected=[]
   for offset in range(0,len(before),4):
    if actual[offset:offset+4]!=wanted[offset:offset+4]:
     address=va+offset;linked=linked_hooks.get(address)
     unexpected.append({'va':hex(address),'expected_hex':bytes(wanted[offset:offset+4]).hex(),'actual_hex':actual[offset:offset+4].hex(),'linked_symbol_for_diagnosis_only':linked['symbol'] if linked else None,'not_in_module_permitted_set':True})
   # Both implementations read in <=64-byte chunks. Each FA shared matcher
   # must receive complete B/BL words, and every chunk retains all other bytes.
   if permits_stock:
    for at in mutations:
     if va<=at<va+len(before):assert (at-va)//64==(at-va+3)//64
   changed=[hex(va+n) for n,(x,y) in enumerate(zip(before,actual)) if x!=y]
   result.append({'va':hex(va),'bytes':len(before),'original_sha256':hashlib.sha256(before).hexdigest(),'actual_sha256':hashlib.sha256(actual).hexdigest(),'only_permitted_mutations':local,'changed_byte_addresses':changed,'all_other_bytes_original':matches,'runtime_comparison_accepts_actual_user':matches,'unpermitted_instruction_changes':unexpected})
  assert seen==set(mutations),(label,'declared allowed hook not covered by any window',set(mutations)-seen)
  return {'module':label,'header':identity(ROOT/header),'implementation_source':source,'allowed_instruction_mutations':list(mutations.values()),'matcher_can_also_accept_original_at_declared_sites':permits_stock,'whole_windows':result,'window_count':len(result),'unchanged_except_module_specific_hooks':all(w['runtime_comparison_accepts_actual_user'] for w in result),'runtime_predicate_byte_checks_accept_actual_user':all(w['runtime_comparison_accepts_actual_user'] for w in result)}
 groups=[group(label,header,source,[]) for label,header,source in STRICT]
 groups += [group('delay_shortcut_icon108','tools/firmware/delay_capture_98/shortcut_icon_pins_108.h','tools/firmware/delay_capture_98/shortcut_icon_108.cpp',SHORTCUT,True)]
 groups += [group('delay_cancel105','tools/firmware/delay_capture_98/cancel_pins.h','tools/firmware/delay_capture_98/cancel.cpp',CANCEL),group('delay_fa_cancel107','tools/firmware/delay_capture_98/fa_cancel_pins_107.h','tools/firmware/delay_capture_98/cancel.cpp',FA,True)]
 groups += [group('manual_white_balance_ui84','tools/firmware/manual_white_balance_84/ui_pins.h','tools/firmware/manual_white_balance_84/ui.cpp',WB,True)]
 capture_bridge=exact_hook((0x4e12f8,'BL','iq4_capture_mode_show_79','40003fd6'))
 groups += [{'module':'manual_white_balance_show_bridge84','header':None,'implementation_source':'tools/firmware/manual_white_balance_84/ui.cpp','allowed_instruction_mutations':[capture_bridge],'matcher_can_also_accept_original_at_declared_sites':False,
  'whole_windows':[{'va':'0x4e12f8','bytes':4,'only_permitted_mutations':['0x4e12f8'],'all_other_bytes_original':True,'runtime_comparison_accepts_actual_user':True,'unpermitted_instruction_changes':[]}],
  'window_count':1,'unchanged_except_module_specific_hooks':True,'runtime_predicate_byte_checks_accept_actual_user':True,'method':'Separate show_bridge double-read requires BL to the exact linked capture_show_target; no whole-window global exception is used.'}]
 standalone=exact_hook((0x56414c,'BL','iq4_delay_shortcut_icon_ctor_108','e04ffd97'))
 for item in input_ids:assert identity(ROOT/item['path'])==item,'implementation changed during validation'
 assert identity(ROOT/user_row['path'])==user_row and identity(ROOT/stock_row['path'])==stock_row
 result={'level':'static final-linked-User validation against each reviewed runtime predicate\'s exact byte contract','camera_accessed':False,'hardware_acceptance':False,'target_executed':False,'User':user_row,'stock':stock_row,'build':identity(directory/'BUILD.json'),'link_report':identity(directory/'LINK_REPORT.json'),'checker':identity(Path(__file__).resolve()),'reviewed_implementation_sources':input_ids,'policy':'No global hook exceptions. Five unchanged groups accept zero mutations; shortcut accepts only its precise Manual WB BL; cancel accepts exactly its three specific B/BL targets; FA accepts exactly its five BL targets; Manual WB accepts only its declared label/image B and separate capture_show BL bridge. Header chunks and every remaining original byte are checked.','groups':groups,'additional_shortcut_ctor_bridge':standalone,'group_count':len(groups),'total_windows':sum(g['window_count'] for g in groups),'all_groups_accept_final_user':all(g['runtime_predicate_byte_checks_accept_actual_user'] for g in groups),'all_original_pin_bytes_preserved_outside_module_specific_instructions':all(g['runtime_predicate_byte_checks_accept_actual_user'] for g in groups),'limitation':'This validates runtime byte predicates and hook destinations in the sealed file, not actual in-memory load state, owner identities, display pixels or cancellation on a camera.'}
 if output.exists():assert json.loads(output.read_text())['User']==user_row,'Do not overwrite evidence for a different frozen User; choose --output'
 output.parent.mkdir(parents=True,exist_ok=True);output.write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps({'groups':result['group_count'],'windows':result['total_windows'],'User_sha256':user_row['sha256'],'all_groups_accept_final_user':result['all_groups_accept_final_user'],'output':str(output.relative_to(ROOT))}))
 if not result['all_groups_accept_final_user']:raise SystemExit(1)
if __name__=='__main__':main()
