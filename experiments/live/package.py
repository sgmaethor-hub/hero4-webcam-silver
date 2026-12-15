# SPDX-License-Identifier: GPL-2.0
from pathlib import Path
from hashlib import sha256
import subprocess
import sys
import zipfile

wd = Path(sys.argv[1])
name = 'HERO4-Windows-MJPEG-Live-v0.9'
out = Path('dist')/(name+'.zip')
commit = subprocess.check_output(['git','rev-parse','HEAD'])
files = {}
for path in ('README.txt','Technik.txt'):
    files[path] = (wd/'experiments/live'/path).read_bytes()
files['LICENSE.txt'] = (wd/'LICENSE').read_bytes()
files['Quellcode/Commit.txt'] = commit
files['Test/h4/h4uvc'] = (wd/'h4uvc').read_bytes()
for path in ('test.log','elf.txt','gcc.txt'):
    files['Pruefung/'+path] = (wd/path).read_bytes()
for path in ('ffmpeg-6.1.7.tar.xz','libjpeg-turbo-2.1.5.1.tar.gz'):
    files['Quellcode/'+path] = (wd/path).read_bytes()
for path in ('ffmpeg-6.1.7/COPYING.LGPLv2.1','libjpeg-turbo-2.1.5.1/LICENSE.md','libjpeg-turbo-2.1.5.1/README.ijg'):
    files['Lizenzen/'+path] = (wd/path).read_bytes()
for root in ('experiments/live','src/h4uvc'):
    for path in (wd/root).iterdir():
        if path.is_file():
            files['Quellcode/'+str(path.relative_to(wd))] = path.read_bytes()
with zipfile.ZipFile(wd/'bars.zip') as old:
    base = 'HERO4-Windows-MJPEG-Test-v0.7/'
    bars = old.read(base+'Test/h4/h4uvc')
    assert sha256(bars).hexdigest() == '5fe876565981462f09596c44b403374da275a22e9d73c60d2c6ba4596492cc27'
    files['Rueckbau/h4/h4uvc'] = bars
    for entry in old.namelist():
        if not entry.startswith(base+'Quellcode/'):
            continue
        path = entry[len(base+'Quellcode/'):]
        if path.startswith(('Test/src/h4uvc/', 'experiments/mjpeg/', 'Test/scripts/build_h4uvc.sh',
                            'faad2-', 'Dockerfile', 'Commit.txt')):
            files['Quellcode/Rueckbau/'+path] = old.read(entry)
files['SHA256SUMS.txt'] = ''.join(f'{sha256(data).hexdigest()}  {path}\n'
    for path,data in sorted(files.items())).encode()
with zipfile.ZipFile(out,'w') as archive:
    for path,data in sorted(files.items()):
        z = zipfile.ZipInfo(name+'/'+path)
        z.external_attr = (0o100755 if path.endswith(('.sh','/h4uvc')) else 0o100644)<<16
        archive.writestr(z,data,compress_type=zipfile.ZIP_DEFLATED)
checksum = f'{sha256(out.read_bytes()).hexdigest()}  {out.name}\n'
Path(str(out)+'.sha256').write_text(checksum)
print(checksum)
