#!/usr/bin/env python3
"""Verify exact finite H264 dynamic additions, without loading or executing ELF."""
from pathlib import Path
import hashlib, json, struct

ROOT = Path(__file__).resolve().parents[3]

def verify(m, e, report):
    need = m.need
    stock = m.original_contract((ROOT/'analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes())
    rows = report['new_dynamic_imports']
    need(report['linker_extension']=='iq4_finite_h264_link_67' and 0 < len(rows) <= 19, 'finite native import report')
    need(len({x['name'] for x in rows})==len(rows), 'duplicate native import')
    need([x['name'] for x in rows]==[n for n in m.NATIVE_IMPORTS if n in {x['name'] for x in rows}], 'native import order')
    dyn = {tag:(val,e.sh[e.index('.dynamic')][3]+at) for at in range(0,e.sh[e.index('.dynamic')][5],16)
           for tag,val in [struct.unpack_from('<qQ',e.section_bytes(e.index('.dynamic')),at)]}
    olddyn = [struct.unpack_from('<qQ',stock.section_bytes(stock.index('.dynamic')),at)
              for at in range(0,stock.sh[stock.index('.dynamic')][5],16)]
    needed = [v for t,v in olddyn if t==1]
    active_needed = [struct.unpack_from('<qQ',e.section_bytes(e.index('.dynamic')),at)[1]
                     for at in range(0,e.sh[e.index('.dynamic')][5],16)
                     if struct.unpack_from('<q',e.section_bytes(e.index('.dynamic')),at)[0]==1]
    need(needed==active_needed, 'DT_NEEDED must remain byte-identical')
    for name in ('.gnu.version_r','.rela.plt','.plt'):
        need(e.section_bytes(e.index(name))==stock.section_bytes(stock.index(name)), 'original table changed '+name)
    selectors={5:'.dynstr',6:'.dynsym',0x6ffffef5:'.gnu.hash',0x6ffffff0:'.gnu.version',7:'.rela.dyn'}
    spans=[]
    for tag,name in selectors.items():
        h=e.sh[e.index(name)];need(dyn[tag][0]==h[3] and h[2]==2, 'active immutable selector '+name)
    for tag,length in ((10,e.sh[e.index('.dynstr')][5]),(8,e.sh[e.index('.rela.dyn')][5]),(9,24),(11,24)):
        need(dyn[tag][0]==length, 'active dynamic size/stride')
    old={name:stock.section_bytes(stock.index(name)) for name in selectors.values()}
    cloned={name:e.section_bytes(e.index(name)) for name in selectors.values()}
    for name in ('.dynstr','.dynsym','.gnu.version','.rela.dyn'):
        need(cloned[name].startswith(old[name]), 'original active prefix changed '+name)
    need(len(cloned['.dynsym'])==24*(545+len(rows)) and len(cloned['.gnu.version'])==2*(545+len(rows))
         and len(cloned['.rela.dyn'])==960+24*len(rows), 'dynamic clone exact length')
    symbols=e.symbols(e.index('.dynsym')); names=[x[6] for x in symbols]
    need(cloned['.gnu.hash']==m.one_bucket_gnu_hash(names), 'GNU hash exact rebuilt table')
    strings=bytearray(old['.dynstr'])
    for i,row in enumerate(rows):
        name=row['name'];need(name in m.NATIVE_IMPORTS,'unadmitted native import')
        lib,ver,vi=m.NATIVE_IMPORTS[name]
        need((row['library'],row['version'],row['version_index'])==(lib,ver,vi),'native version binding')
        need(m.native_version(stock,lib,ver)==vi,'native version missing from stock')
        idx=545+i;need(row['dynsym_index']==idx,'native dynsym order')
        need(symbols[idx]==[len(strings),0x12,0,0,0,0,name], 'native dynamic function identity')
        strings.extend(name.encode()+b'\0')
        need(struct.unpack_from('<H',cloned['.gnu.version'],2*idx)[0]==vi,'native active versym')
        got=row['GLOB_DAT_va'];stub=row['tail_stub_va']
        need(struct.unpack_from('<QQq',cloned['.rela.dyn'],960+24*i)==(got,(idx<<32)|1025,0), 'native GLOB_DAT exact record')
        need(any(h[0]==1 and h[1]==6 and h[3]<=got and got+8<=h[3]+h[5] for h in e.ph),'GLOB_DAT writable mapped destination')
        need(e.data[e.va_offset(got,8):e.va_offset(got,8)+8]==bytes(8),'unrelocated native GOT must start zero')
        need(any(h[0]==1 and h[1]==5 and h[3]<=stub and stub+16<=h[3]+h[5] for h in e.ph),'tail stub executable mapping')
        imm=m.integer((got>>12)-(stub>>12),21,True)
        exact=struct.pack('<4I',0x90000010|((imm&3)<<29)|((imm>>2)<<5),0xf9400211|(((got&4095)//8)<<10),0xd61f0220,0xd503201f)
        need(e.data[e.va_offset(stub,16):e.va_offset(stub,16)+16]==exact,'ABI leaf tail stub words')
        need(row['added_DT_NEEDED'] is False and row['original_dynsym_indices_preserved']==545 and
             row['original_general_RELA_bytes_preserved']==960 and row['new_general_RELA_count']==len(rows),'native import preservation report')
    need(cloned['.dynstr']==strings,'exact dynstr content')
    need(report['new_dynamic_import']==next((r for r in rows if r['name']==m.NEW_IMPORT),None),'legacy terminate report')
    # stderr remains an existing COPY relocation variable. Its memory-only
    # storage is intentionally excluded from immutable runtime hashes.
    stderr=None
    if 'stderr' in report['original_import_bindings']:
        proof=report['original_import_bindings']['stderr'];expected=m.original_imports(stock)['stderr']
        need(proof==expected,'stderr original COPY BSS proof changed')
        need(symbols[433][1:]==[17,0,28,0xf63000,8,'stderr'],'stderr active dynsym')
        original_rela=stock.sh[stock.index('.rela.dyn')]
        rel_off=31112-original_rela[4]
        need(cloned['.rela.dyn'][rel_off:rel_off+24]==m.RELA.pack(0xf63000,(433<<32)|1024,0),'stderr active COPY')
        need(any(h[0]==1 and h[1]==6 and h[3]+h[5]<=0xf63000 and 0xf63008<=h[3]+h[6] for h in e.ph),'stderr BSS load bounds')
        stderr={'symbol':'stderr','va':0xf63000,'bytes':8,'dynsym_index':433,
                'active_COPY_record_va':e.sh[e.index('.rela.dyn')][3]+rel_off,
                'mutable_loader_output':True,'BSS_bytes_hashed':False}
    # Include exact active pointer/size and version selectors in runtime seal.
    # DT_DEBUG and arbitrary mutable .dynamic fields are deliberately excluded.
    for tag in (5,6,10,7,8,9,11,0x6ffffef5,0x6ffffff0,0x6ffffffe,0x6fffffff):
        value,va=dyn[tag];raw=e.data[e.va_offset(va,16):e.va_offset(va,16)+16]
        spans.append({'va':va,'bytes':16,'sha256':hashlib.sha256(raw).hexdigest(),'tag':tag,'value':value})
    return {'schema':'iq4_finite_H264_native_dynamic_static_67','new_imports':rows,
            'native_IFUNC_resolved_by_loader':any(r['name']=='gettimeofday' for r in rows),
            'added_DT_NEEDED':False,'original_dynamic_symbols_preserved':545,
            'original_general_RELA_bytes_preserved':960,'stderr':stderr,
            'immutable_selector_spans':spans,'target_executed':False}
