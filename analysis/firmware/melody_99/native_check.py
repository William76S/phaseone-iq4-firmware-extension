#!/usr/bin/env python3
"""Exact original buzzer ABI audit; only host-emulated I/O, no device access."""
import hashlib,json,struct,sys
from pathlib import Path
import unicorn
from unicorn import arm64_const as a64
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/'analysis/firmware/audio_probe'))
from buzzer_check import Image,STOCK_SHA
RANGES=[
 ('buzzer_ctor',0x8e5430,0x8e5470),('base_ctor',0x8e501c,0x8e5158),
 ('original_base_dtor',0x8e5158,0x8e5188),
 ('iq4_dtor_pre_hook',0x8e5470,0x8e5490),('iq4_dtor_post_hook',0x8e5494,0x8e54a0),
 ('iq4_delete_pre_hook',0x8e54a0,0x8e54b0),('iq4_delete_between_hooks',0x8e54b4,0x8e54bc),
 ('iq4_delete_post_hook',0x8e54c0,0x8e54c8),
 ('native_tone',0x8e54c8,0x8e55a0),('native_ms_sleep',0x710a38,0x710a64),
 ('native_ms_to_ns',0x711508,0x711548),('pthread_create_plt',0x40a220,0x40a230),
 ('pthread_join_plt',0x40a8c0,0x40a8d0),('iq4_tone_vtable_slot',0xdbdb70,0xdbdb78),
 ('table_wrapper_ctor',0x77d6b8,0x77d750),('iq4_table_ctor',0x4139a0,0x413a5c),
 ('iq4_table_descriptor_copy',0x413a5c,0x413b84),
 ('igloo_ctor',0x77c0c8,0x77c254),('transport_ctor',0x412104,0x412154),
 ('spi_ctor',0x76d1ec,0x76d260),('spi_open_configure',0x76d260,0x76d418),
 ('iq4_static_map',0xf5a838,0xf5a870),
 ('native_thread_current',0x710b0c,0x710b20),('native_thread_tls',0x713f60,0x713f74),
 ('observer_constructor',0x70fe3c,0x70fe80),('observer_subscribe',0x70fed8,0x70ff08),
 ('observer_unsubscribe',0x70ff08,0x70ff38),('event_constructor',0x70f12c,0x70f208),
 ('event_nondelete_destructor',0x70f208,0x70f26c),('event_notify',0x70f2f8,0x70f4e4),
 ('buzzer_event_loop',0x70ff84,0x710060),('native_subscription_factory',0x710060,0x71015c),
 ('native_unsubscribe_find_and_detach',0x71015c,0x710304),
 ('subscription_enqueue',0x710820,0x710864),('subscription_clear_pending',0x710864,0x710880),
 ('native_next_event',0x71384c,0x7139ac),('native_event_enqueue',0x713c6c,0x713d40),
 ('pending_read',0x714490,0x7144a8),('pending_test_set',0x7144a8,0x7144d4),
 ('generic_mutex_lock_wrapper',0x6be844,0x6be880),('generic_mutex_lock',0x6be92c,0x6be964),
 ('native_buzzer_thread_vtable',0xc23b98,0xc23bb0)]
HOOKS=[(0x41e010,'iq4_melody_buzzer_ctor_99','BL',0x8e5430),
       (0x8e53cc,'iq4_melody_warning_tone_99','BLR x3',0x8e54c8),
       (0x8e53f4,'iq4_melody_warning_tone_99','BLR x3',0x8e54c8),
       (0x8e541c,'iq4_melody_warning_tone_99','BLR x3',0x8e54c8),
       (0x8e5490,'iq4_melody_buzzer_base_dtor_99','BL',0x8e5158),
       (0x8e54b0,'iq4_melody_buzzer_nondelete_99','BL',0x8e5470),
       (0x8e54bc,'iq4_melody_buzzer_delete_99','BL',0x409de0)]
def refs(image,target):
    pointers=[];calls=[];needle=struct.pack('<Q',target)
    for p in image.loads:
        if p[0]!=1:continue
        data=image.read(p[3],p[5]);at=0
        while True:
            at=data.find(needle,at)
            if at<0:break
            pointers.append(hex(p[3]+at));at+=1
        if not p[1]&1:continue
        for at in range(0,len(data)-3,4):
            word=struct.unpack_from('<I',data,at)[0]
            if word>>26!=0x25:continue
            delta=(word&0x3ffffff)<<2
            if delta&0x8000000:delta-=0x10000000
            if p[3]+at+delta==target:calls.append(hex(p[3]+at))
    return {'direct_bl_calls':calls,'literal_function_pointers':pointers}
def vm(image):
    u=unicorn.Uc(unicorn.UC_ARCH_ARM64,unicorn.UC_MODE_ARM)
    for addr,sz in [(0x8e5000,4096),(0x710000,8192),(0xdbd000,4096),
                    (0x1000000,4096),(0x2000000,8192),(0x3000000,65536),
                    (0x409000,12288),(0x4f6000,4096),(0x411000,8192),
                    (0x70f000,4096)]:u.mem_map(addr,sz)
    for addr,sz in [(0x8e5000,4096),(0x710000,8192),(0xdbd000,4096)]:u.mem_write(addr,image.read(addr,sz))
    u.reg_write(a64.UC_ARM64_REG_SP,0x300f000);u.reg_write(a64.UC_ARM64_REG_LR,0x1000000)
    return u
def run(image,entry,args,intercept):
    u=vm(image)
    for i,v in enumerate(args):u.reg_write(getattr(a64,'UC_ARM64_REG_X'+str(i)),v)
    u.hook_add(unicorn.UC_HOOK_CODE,intercept)
    u.emu_start(entry,0x1000000,count=20000)
    assert u.reg_read(a64.UC_ARM64_REG_PC)==0x1000000
    return u
def emulate_ctor(image):
    calls=[]
    def hook(u,pc,sz,unused):
        if pc==0x409e60:u.reg_write(a64.UC_ARM64_REG_X0,0x2001000)
        elif pc in [0x70ff38,0x70fe3c,0x70fed8,0x4f6824,0x411b78]:pass
        else:return
        calls.append(hex(pc));u.reg_write(a64.UC_ARM64_REG_PC,u.reg_read(a64.UC_ARM64_REG_LR))
    u=run(image,0x8e5430,[0x2000000,0x2000200,0x2000300],hook)
    values=struct.unpack('<5Q',u.mem_read(0x2000000,40))
    assert values[0]==0xdbdb50 and values[3:]==(0x2000200,0x2000300)
    return {'vtable':hex(values[0]),'database_offset':'0x18','igloo_offset':'0x20','stubbed_calls':calls}
def emulate_sequence(image):
    result=[]
    for va in range(0xdbda40,0xdbdab8,24):
        calls=[];u=vm(image);u.mem_write(0x2000000,struct.pack('<Q',0xdbdb50))
        u.mem_write(0x2000100,image.read(va,24))
        u.reg_write(a64.UC_ARM64_REG_X0,0x2000000);u.reg_write(a64.UC_ARM64_REG_X1,0x2000100)
        def hook(u,pc,sz,unused):
            if pc!=0x8e54c8:return
            assert u.reg_read(a64.UC_ARM64_REG_X0)==0x2000000
            calls.append([u.reg_read(a64.UC_ARM64_REG_W1),u.reg_read(a64.UC_ARM64_REG_W2)])
            u.reg_write(a64.UC_ARM64_REG_PC,u.reg_read(a64.UC_ARM64_REG_LR))
        u.hook_add(unicorn.UC_HOOK_CODE,hook);u.emu_start(0x8e5394,0x1000000,count=1000)
        assert calls==[list(x) for x in zip(*[iter(struct.unpack('<6I',image.read(va,24)))]*2)]
        result.append({'pattern':hex(va),'tone_arguments':calls})
    return result
def emulate_sleep(image):
    result=[]
    for ms in [1,20,50,600,1250]:
        calls=[]
        def hook(u,pc,sz,unused):
            if pc!=0x40ab80:return
            calls.append(list(struct.unpack('<2q',u.mem_read(u.reg_read(a64.UC_ARM64_REG_X0),16))))
            u.reg_write(a64.UC_ARM64_REG_X0,0);u.reg_write(a64.UC_ARM64_REG_PC,u.reg_read(a64.UC_ARM64_REG_LR))
        run(image,0x710a38,[ms],hook)
        assert calls==[[ms//1000,ms%1000*1000000]],calls
        result.append({'milliseconds':ms,'intercepted_nanosleep_timespec':calls[0]})
    return result
def main():
    image=Image(ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    tone_refs=refs(image,0x8e54c8);ctor_refs=refs(image,0x8e5430)
    assert tone_refs=={'direct_bl_calls':[],'literal_function_pointers':['0xdbdb70']}
    assert ctor_refs['direct_bl_calls']==['0x41e010']
    result={'stock_sha256':STOCK_SHA,'level':'static and isolated original AArch64 emulation; stubbed hardware I/O; no device',
        'tone_refs':tone_refs,'constructor_refs':ctor_refs,'constructor_abi':emulate_ctor(image),
        'sequence_abi':emulate_sequence(image),'sleep_units':emulate_sleep(image),
        'hooks':[{'callsite':hex(va),'symbol':sym,'original_kind':kind,'original_target':hex(fn),'oldhex':image.read(va,4).hex()} for va,sym,kind,fn in HOOKS],
        'identity':{'buzzer_vtable':'0xdbdb50','igloo_member':'buzzer+0x20','igloo_has_vtable':False,
          'table_wrapper_vtable':'0xc43948','table_vtable':'0x9f13d8','transport_vtable':'0x9f1a80','spi_vtable':'0xc40338'},
        'ranges':[{'name':name,'start':hex(a),'end_exclusive':hex(b),'sha256':hashlib.sha256(image.read(a,b-a)).hexdigest()} for name,a,b in RANGES],
        'limits':['Pitch argument is not independently hardware-calibrated Hz.','20 ms chunk is native requested sleep, not a measured hard real-time bound.','No continuous PCM or arbitrary audio demonstrated.','No hardware/FPGA/register change.']}
    header=['#ifndef IQ4_MELODY_NATIVE_PINS_99_H','#define IQ4_MELODY_NATIVE_PINS_99_H','#include <stddef.h>','#include <stdint.h>','struct MelodyNativePin99 {uintptr_t va;size_t bytes;const unsigned char *data;};']
    for i,(name,a,b) in enumerate(RANGES):header.append('static const unsigned char melody_pin_%d[]={%s};'%(i,','.join(hex(x) for x in image.read(a,b-a))))
    header.append('static const MelodyNativePin99 MelodyNativePins99[]={')
    for i,(name,a,b) in enumerate(RANGES):header.append('{%s,%d,melody_pin_%d},/* %s */'%(hex(a),b-a,i,name))
    header.extend(['};','#endif',''])
    (ROOT/'tools/firmware/melody_99/native_pins.h').write_text('\n'.join(header))
    (Path(__file__).parent/'native_evidence.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({'native_cases':11,'stock_sha256':STOCK_SHA,'device_access':False}))
if __name__=='__main__':main()
