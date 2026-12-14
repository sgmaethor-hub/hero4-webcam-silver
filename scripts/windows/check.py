# SPDX-License-Identifier: GPL-2.0
"""Check HERO4 v1.3.0 against the v0.2 build, including the actual ARM routines."""
import hashlib
from collections import Counter
from pathlib import Path
from struct import iter_unpack
import sys
from elftools.elf.elffile import ELFFile
from descriptors import Builder, validate

if not __debug__:
    sys.exit('Run without -O')
original, baseline, build, kernel, out = map(Path, sys.argv[1:])
out.mkdir(exist_ok=True, parents=True)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def elf(path):
    return ELFFile(path.open('rb'))


def names(obj):
    return {s.name for s in obj.get_section_by_name('.symtab').iter_symbols()
            if s['st_shndx'] == 'SHN_UNDEF' and s.name}


def exports(obj):
    return {s.name[len('__ksymtab_'):] for s in obj.get_section_by_name('.symtab').iter_symbols()
            if s.name.startswith('__ksymtab_')}


def section(obj, name):
    return obj.get_section_by_name(name).data()


for name in ['h4cam.ko', 'videodev.ko']:
    assert sha(original/name) == sha(baseline/name)
    print('v1.3.0 == Kontrollbuild', name, sha(original/name))
assert sha(original/'videodev.ko') == sha(build/'videodev.ko')
assert sha(original/'h4cam.ko') == '9d9e3cb93997d06c047fdd20449726b3159d31cbdbe498c37f30ffe848db763c'
old, new = (elf(d/'h4cam.ko') for d in (original, build))
assert sha(build/'h4cam.ko') == '3e3aad79c485823cb375795da766dc2be3686388545d68e4b6d26faaeba1aa66'
print('v0.2 h4cam.ko', sha(build/'h4cam.ko'))
assert new.elfclass == 32 and new.little_endian and new['e_type'] == 'ET_REL'
assert new['e_machine'] == 'EM_ARM' and new['e_flags'] == 0x5000000
magic = b'vermagic=3.8.0 preempt mod_unload ARMv7 '
assert magic in section(new, '.modinfo').split(b'\0')
assert b'depends=' in section(new, '.modinfo').split(b'\0')
assert section(old, '.modinfo') == section(new, '.modinfo')
assert section(old, '.ARM.attributes') == section(new, '.ARM.attributes')
assert names(old) == names(new) and exports(old) == exports(new)
print('ELF32 LE ARM EABI5, ET_REL,', magic.decode(), 'depends= (leer)')
print('Modulparameter, ARM-Attribute, Importe und Exporte identisch')
for obj, size in [(old, 11), (new, 12)]:
    pu, = obj.get_section_by_name('.symtab').get_symbol_by_name('uvc_processing')
    assert obj.get_section(pu['st_shndx']).name == '.rodata' and pu['st_size'] == size
    assert section(obj, '.rodata')[pu['st_value']] == size
    print('uvc_processing ELF st_size = bLength =', size)


def runtime(obj):
    return {s.name: s.data() for s in obj.iter_sections() if s['sh_flags'] & 2 or
            (s['sh_type'] == 'SHT_REL' and obj.get_section(s['sh_info'])['sh_flags'] & 2)}


before, after = runtime(old), runtime(new)
assert before.keys() == after.keys()
assert {s for s in before if before[s] != after[s]} == {'.rodata', '.note.gnu.build-id'}
expected = bytearray(before['.rodata'])
expected[pu['st_value']] = 12
assert expected == after['.rodata']
print('Ladbare Sektionen und zugehörige Relokationen gleich bis auf Build-ID und .rodata +',
      hex(pu['st_value']), '(0b -> 0c)')

# Linux 3.8 struct kernel_symbol = {unsigned long value, const char *name}.
# Only for this exact v05.00.00 section_3. Virtual base PAGE_OFFSET + TEXT_OFFSET.
assert sha(kernel) == 'b71f521481579e8cff84ea4efbe6ec665cd65c430d6457dfe1e3548cc6b0c8f6'
image = kernel.read_bytes()
assert b'Linux version 3.8.0 ' in image
kexports = set()
for value, pointer in iter_unpack('<II', image[0x43c768:0x4448f8]):
    offset = pointer - 0x40008000
    assert 0x4448f8 <= offset < len(image)
    kexports.add(image[offset:image.index(b'\0', offset)].decode('ascii'))
assert len(kexports) == 4146
providers = {name: 'Kernel 5.00' for name in kexports}
for mod in ['usb-common', 'udc-core', 'ambarella_udc_h4', 'libcomposite', 'h4_udc_dev', 'videodev']:
    obj = elf(original/(mod+'.ko'))
    assert magic in section(obj, '.modinfo').split(b'\0')
    providers.update(dict.fromkeys(exports(obj), mod))
assert providers['h4_udc_preset_iso'] == 'ambarella_udc_h4'
missing = names(new) - providers.keys()
assert not missing, missing
print(len(names(new)), 'direkte Importe zugeordnet', dict(Counter(providers[n] for n in sorted(names(new)))))
print('Dynamisch angefragtes h4_udc_preset_iso in ambarella_udc_h4 gefunden')
(out/'Symbole.txt').write_text(''.join(f'{name}\t{providers[name]}\n' for name in sorted(names(new))))
composite = elf(original/'libcomposite.ko')
for speed in ['fs', 'hs']:
    serialized = []
    for obj, version, size in [(old, 'v1.3.0', 11), (new, 'v0.2', 12)]:
        blob = Builder(obj, composite).serialize(speed)
        (out/f'{version}-{speed}.hex').write_text(blob.hex(' ')+'\n')
        serialized.append(validate(blob, speed, size))
    a, b = serialized
    assert [i for i in range(len(a)) if a[i] != b[i]] == [0, 13, 15]
    for i, pos in [(0, 2), (13, 5)]:
        assert a[i][:pos] == b[i][:pos] and a[i][pos+1:] == b[i][pos+1:]
    assert a[15][1:] + b'\x00' == b[15][1:]
print('OK. FS/HS in ARM-Emulation, Gerätebindung simuliert. Kein USB- oder Windows-Test.')
