# SPDX-License-Identifier: GPL-2.0
"""Deterministic SD module test kit. No firmware, loaders or startup scripts."""
import hashlib
from pathlib import Path
import subprocess
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

work = Path(sys.argv[1])
name = 'HERO4-Windows-Webcam-Experimental-v0.2'
base = 'e6d150e89ec5a069451604de5a699010dccc0b67'
module = (work/'HEAD/build/modules/h4cam.ko').read_bytes()
files = {'h4/h4cam.ko': module, 'LICENSE.txt': Path('LICENSE').read_bytes(),
         'SHA256SUMS.txt': (hashlib.sha256(module).hexdigest()+'  h4/h4cam.ko\n').encode()}
for p in Path('docs/windows').glob('*.txt'):
    files[p.name] = p.read_bytes()
for p in (work/'check').iterdir():
    files['Pruefung/'+p.name] = p.read_bytes()
for p in (work/'HEAD/src/h4cam').iterdir():
    if p.is_file():
        files['Quellcode/src/h4cam/'+p.name] = p.read_bytes()
files['Quellcode/uvc.patch'] = subprocess.check_output(['git', 'diff', base, 'HEAD', '--', 'src/h4cam'])
files['Quellcode/Commit.txt'] = subprocess.check_output(['git', 'rev-parse', 'HEAD'])
for path in ('README.txt', 'CHANGELOG.txt', 'Technik.txt', 'Pruefung/Ergebnisse.txt'):
    if not files[path]:
        raise ValueError(path)
dest = Path('dist')/(name+'.zip')
with ZipFile(dest, 'w') as archive:
    for key, data in sorted(files.items()):
        info = ZipInfo(name+'/'+key, (2026, 12, 14, 0, 0, 0))
        info.external_attr = 0o100644 << 16
        archive.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)
with ZipFile(dest) as archive:
    assert archive.testzip() is None
    assert archive.read(name+'/h4/h4cam.ko') == module
    assert [p for p in archive.namelist() if p.endswith('.ko')] == [name+'/h4/h4cam.ko']
digest = hashlib.sha256(dest.read_bytes()).hexdigest()+'  '+dest.name+'\n'
dest.with_suffix('.zip.sha256').write_text(digest)
print(digest)
