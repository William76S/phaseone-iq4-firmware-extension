#!/usr/bin/env python3
"""Verify the four additional, observational XQD timing call sites."""
from pathlib import Path
import hashlib
import json
import struct

ROOT = Path(__file__).resolve().parents[3]
SHA = '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'


def main():
    data = (ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
    assert hashlib.sha256(data).hexdigest()==SHA
    phoff, shoff = struct.unpack_from('<QQ',data,32)
    phsize, phnum, shsize, shnum = struct.unpack_from('<HHHH',data,54)
    loads = [p for i in range(phnum) if (p:=struct.unpack_from('<IIQQQQQQ',data,phoff+i*phsize))[0]==1]
    sections = [struct.unpack_from('<IIQQQQIIQQ',data,shoff+i*shsize) for i in range(shnum)]
    def read(va,n):
        for h in loads:
            if h[3]<=va and va+n<=h[3]+h[5]:
                off=h[2]+va-h[3];return data[off:off+n]
        raise ValueError(hex(va))
    def word(va):return struct.unpack('<I',read(va,4))[0]
    def cstring(va):return read(va,160).split(b'\0')[0].decode()
    def plt_name(va):
        a,l=struct.unpack('<II',read(va,8))
        assert a&0x9f00001f==0x90000010 and l&0xffc003ff==0xf9400211
        immediate=(((a>>5)&0x7ffff)<<2)|((a>>29)&3)
        if immediate&(1<<20):immediate-=1<<21
        got=(va&~4095)+(immediate<<12)+((l>>10)&0xfff)*8
        for s in sections:
            if s[1]!=4:continue
            symtab=sections[s[6]];strtab=sections[symtab[6]]
            for off in range(s[4],s[4]+s[5],s[9]):
                addr,info,_=struct.unpack_from('<QQq',data,off)
                if addr!=got:continue
                name=struct.unpack_from('<I',data,symtab[4]+(info>>32)*symtab[9])[0]
                start=strtab[4]+name
                return data[start:data.index(0,start)].decode()
        raise ValueError('Unresolved PLT')
    assert plt_name(0x40a590)=='mount'
    assert plt_name(0x409fc0)=='system'
    assert cstring(0xdc3648)=='df %s'
    assert cstring(0xdc34e8)=='fsck.fat -a %s'
    assert 'but is fixed' in cstring(0xdc34f8)
    assert word(0x900aec)==0x7104001f # compare raw status0x100
    assert word(0x900af0)==0x54000181 # accepted repair result branch
    assert word(0x900998)==0x5280bb80 # partition wait1500ms
    assert word(0x900d64)==0x52800021 # df return is ignored; next action publishes state1
    hooks=[]
    for va,target,role,abi in [
        (0x9009b4,0x90129c,'partition_node_wait','uint64(media,path,uint32_timeout)'),
        (0x900c78,0x40a590,'kernel_mount','int(source,target,type,uint64_flags,data)'),
        (0x900d60,0x778434,'capacity_report_mode0','uint64(uint32_log,format,partition)'),
        (0x900da8,0x778434,'capacity_report_mode3','uint64(uint32_log,format,partition)')]:
        w=word(va);assert w&0xfc000000==0x94000000
        imm=w&0x3ffffff
        if imm&(1<<25):imm-=1<<26
        assert va+4*imm==target
        hooks.append(dict(va=hex(va),old_hex=read(va,4).hex(),original_target=hex(target),role=role,ABI=abi))
    result=dict(level='static_original',original_User_sha256=SHA,camera_accessed=False,
        target_executed=False,hardware_acceptance=False,hooks=hooks,
        imports={'0x40a590':'mount','0x409fc0':'system'},
        commands={'0xdc34e8':'fsck.fat -a %s','0xdc3648':'df %s'},
        fsck_256='Native code accepts0x100 as fixed errors, logging possible improper removal; it is a raw system wait status, not256 errors.',
        user_readout='DEVICE_USER_READOUT_20261019.json',
        inference='Mount total36.4s includes probe0.1s and fsck3.7s; about32.6s remain. df is a concrete synchronous capacity-statistics candidate, not an established cause.',
        policy='Keep partition wait, mount arguments/return, fsck and df exactly; only add timing on the existing owning XQD mount thread.')
    path=Path(__file__).with_name('NATIVE_STATIC.json')
    path.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2))


if __name__=='__main__':main()
