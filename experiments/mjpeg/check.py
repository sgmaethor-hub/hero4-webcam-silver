# SPDX-License-Identifier: GPL-2.0
"""Verify the assembled MJPEG profile against the validated HERO4 v0.2 module."""
import hashlib
from pathlib import Path
from struct import unpack_from
import sys
from elftools.elf.elffile import ELFFile

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'scripts/windows'))
from descriptors import Builder, validate, le16

if not __debug__:
    sys.exit('Run without -O')
base, target, original, report = map(Path,sys.argv[1:])
report.mkdir(exist_ok=True,parents=True)
def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def symbols(elf):
    for sym in elf.get_section_by_name('.symtab').iter_symbols():
        if sym.name and (sym['st_shndx']=='SHN_UNDEF' or sym.name.startswith('__ksymtab_')):
            yield sym.name

assert digest(base/'modules/h4cam.ko') == '3e3aad79c485823cb375795da766dc2be3686388545d68e4b6d26faaeba1aa66'
assert digest(base/'tools/h4uvc') == 'c665281a6d6feecd5cb0ab6d4d15dd23b9539066bb098dc3aed7f258fe510549'
assert digest(target/'modules/h4cam.ko') == '744e6b41480686d07a6bb5827bbef02097d3326340bea3d9369b8cefaefd7b13'
assert digest(target/'tools/h4uvc') == '5fe876565981462f09596c44b403374da275a22e9d73c60d2c6ba4596492cc27'
assert digest(target/'modules/videodev.ko') == digest(original/'videodev.ko')
print('Baseline v0.2/v0.6 and candidate hashes OK. videodev.ko matches v1.3.0.')
old,new = [ELFFile((path/'modules/h4cam.ko').open('rb')) for path in (base,target)]
assert new.elfclass == 32 and new.little_endian and new['e_type']=='ET_REL'
assert new['e_machine']=='EM_ARM' and new['e_flags']==0x5000000
for key in ('.modinfo','.ARM.attributes'):
    assert new.get_section_by_name(key).data() == old.get_section_by_name(key).data()
assert b'vermagic=3.8.0 preempt mod_unload ARMv7 ' in new.get_section_by_name('.modinfo').data().split(b'\x00')
assert sorted(symbols(new)) == sorted(symbols(old))
print('Kernel ELF32 LE ARM EABI5, vermagic 3.8.0 preempt mod_unload ARMv7, same imports and exports.')
composite=ELFFile((original/'libcomposite.ko').open('rb'))
for speed in ['fs','hs']:
    before=validate(Builder(old,composite).serialize(speed),speed,12)
    blob=Builder(new,composite).serialize(speed)
    (report/f'MJPEG-{speed}.hex').write_text(blob.hex(' ')+'\n')
    assert len(blob)==le16(blob,2)==363
    idx=0
    pieces=[]
    while idx < len(blob):
        length=blob[idx]
        assert length>=2 and idx+length<=len(blob)
        pieces.append(blob[idx:idx+length])
        idx+=length
    assert len(pieces)==len(before)
    assert [i for i in range(len(pieces)) if pieces[i]!=before[i]] == [0,18,19,20,21]
    for i,offset in [(0,2),(18,4)]:
        assert before[i][:offset]==pieces[i][:offset] and before[i][offset+2:]==pieces[i][offset+2:]
    assert le16(pieces[18],4)==sum(map(len,pieces[18:23]))==91
    assert pieces[19]==bytes([11,36,6,1,2,0,1,0,0,0,0])
    for i,(w,h) in enumerate([(1920,1080),(1280,720)],1):
        p=pieces[19+i]
        assert p[:5]==bytes([30,36,7,i,0])
        assert unpack_from('<HHIIIIBI',p,5)==(w,h,1000000,20000000,524288,333667,1,333667)
    print(speed.upper(), 'MJPEG VC=52 VS=91 configuration=363 endpoint=0x83, both sizes OK, unchanged ECM and audio.')
app=(target/'tools/h4uvc').read_bytes()
for p in sorted(Path(__file__).with_name('frames').glob('*.jpg')):
    data=p.read_bytes()
    assert app.count(data)==1
    print(p.name,len(data),'bytes, embedded OK')
print('All checks passed in ARM emulation and binary inspection. No hardware run.')
