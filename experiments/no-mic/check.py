# SPDX-License-Identifier: GPL-2.0
"""Compare the actual ARM builders with the released v0.7 profile."""
from pathlib import Path
from hashlib import sha256
from struct import pack
import sys
from elftools.elf.elffile import ELFFile
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'scripts/windows'))
from descriptors import Builder, le16

if not __debug__:
    sys.exit('Run without -O')
base, target, original, report = map(Path,sys.argv[1:])
report.mkdir(exist_ok=True,parents=True)

def digest(path):
    return sha256(path.read_bytes()).hexdigest()

def symbols(elf):
    for sym in elf.get_section_by_name('.symtab').iter_symbols():
        if sym.name and (sym['st_shndx']=='SHN_UNDEF' or sym.name.startswith('__ksymtab_')):
            yield sym.name

def parts(data):
    pos=0
    assert len(data)==le16(data,2)
    while pos<len(data):
        size=data[pos]
        assert size>=2 and pos+size<=len(data)
        yield data[pos:pos+size]
        pos+=size

assert digest(base/'h4cam.ko') == '744e6b41480686d07a6bb5827bbef02097d3326340bea3d9369b8cefaefd7b13'
assert digest(target/'h4cam.ko') == 'f64ed64a042657cfa03501d1e7c97170a98c8080af09145cb6f531ad60b2e3e7'
assert digest(target/'videodev.ko') == digest(original/'videodev.ko')
print('Control v0.7 and candidate hashes OK. videodev.ko matches v1.3.0.')
old,new=[ELFFile((path/'h4cam.ko').open('rb')) for path in (base,target)]
assert new.elfclass == 32 and new.little_endian and new['e_type']=='ET_REL'
assert new['e_machine']=='EM_ARM' and new['e_flags']==0x5000000
for key in ('.modinfo','.ARM.attributes'):
    assert new.get_section_by_name(key).data() == old.get_section_by_name(key).data()
assert b'vermagic=3.8.0 preempt mod_unload ARMv7 ' in new.get_section_by_name('.modinfo').data().split(b'\x00')
assert sorted(symbols(new)) == sorted(symbols(old))
print('ELF32 LE ARM EABI5, vermagic 3.8.0 preempt mod_unload ARMv7, same imports and exports.')
for elf,expected in [(old,1),(new,0)]:
    mic,=elf.get_section_by_name('.symtab').get_symbol_by_name('mic')
    assert mic['st_size']==1
    assert elf.get_section(mic['st_shndx']).data()[mic['st_value']]==expected
print('Module mic default in ELF: 1 -> 0.')
composite=ELFFile((original/'libcomposite.ko').open('rb'))
for speed in ['fs','hs']:
    before=Builder(old,composite).serialize(speed)
    after=Builder(new,composite).serialize(speed,with_mic=False)
    (report/f'v08-{speed}.hex').write_text(after.hex(' ')+'\n')
    (report/f'v07-{speed}.hex').write_text(before.hex(' ')+'\n')
    a,b=list(parts(before)),list(parts(after))
    assert len(a)==35 and len(b)==24 and len(before)==363
    assert b[0]==a[0][:2]+pack('<HB',len(after),4)+a[0][5:] and b[1:]==a[1:24]
    assert [p[2] for p in b if p[1]==4]==[0,1,1,2,3]
    assert le16(b[13],5)==52 and len(b[15])==12 and le16(b[18],4)==91
    assert b[19]==bytes([11,36,6,1,2,0,1,0,0,0,0])
    assert b[23]==pack('<BBBBHB',7,5,0x83,2,64 if speed=='fs' else 512,0)
    print(speed.upper(), 'VC=52 VS=91 config=',len(after),'endpoint=0x83, same ECM and MJPEG bytes, UAC removed.')
print('ARM emulation with simulated binding, no hardware test.')
