# SPDX-License-Identifier: GPL-2.0
"""Package both modules and corresponding source, without vendor firmware."""
from hashlib import sha256
from pathlib import Path
import subprocess
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

work = Path(sys.argv[1])
base = sys.argv[2]
name = 'HERO4-Windows-MJPEG-NoMic-v0.8'
files = {}
for part,rev in [('Test','HEAD'), ('Rueckbau',base)]:
    folder=work/rev/'build'
    files[f'{part}/h4/h4cam.ko']=(folder/'modules/h4cam.ko').read_bytes()
    for source in ('src/h4cam','scripts'):
        for p in (work/rev/source).iterdir():
            if p.is_file():
                files[f'Quellcode/{part}/{source}/{p.name}']=p.read_bytes()
for path in ['scripts/windows/descriptors.py', 'scripts/windows/prepare.py','scripts/prepare_firmware.py','scripts/fwunpack.py']:
    files['Quellcode/'+path]=Path(path).read_bytes()
for p in Path('experiments/mjpeg/frames').glob('*.jpg'):
    files['Quellcode/'+str(p)]=p.read_bytes()
files['Quellcode/Commit.txt']=subprocess.check_output(['git','rev-parse','HEAD'])+(base+'\n').encode()
files['Quellcode/Dockerfile']=(work/'docker/Dockerfile').read_bytes()
files['LICENSE.txt']=Path('LICENSE').read_bytes()
for p in (work/'check').iterdir():
    files['Pruefung/'+p.name]=p.read_bytes()
for f in ['README.txt','Technik.txt']:
    files[f]=(Path('experiments/no-mic')/f).read_bytes()
for path in subprocess.check_output(['git','ls-files','experiments/no-mic'],text=True).splitlines():
    files['Quellcode/'+path]=Path(path).read_bytes()
files['SHA256SUMS.txt']=''.join(sha256(data).hexdigest()+'  '+key+'\n' for key,data in sorted(files.items())
                                  if '/h4/' in key).encode()
dest = Path('dist')/(name+'.zip')
with ZipFile(dest,'w') as archive:
    for key, data in sorted(files.items()):
        info=ZipInfo(name+'/'+key,(2026,12,15,0,0,0))
        info.external_attr=(0o100755 if key.endswith(('/h4uvc','.sh')) else 0o100644)<<16
        archive.writestr(info,data,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(dest) as z:
    assert z.testzip() is None
    assert all(z.read(name+'/'+key)==data for key,data in files.items())
checksum=sha256(dest.read_bytes()).hexdigest()+'  '+dest.name+'\n'
dest.with_suffix('.zip.sha256').write_text(checksum)
print(checksum)
