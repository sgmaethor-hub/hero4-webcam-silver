# SPDX-License-Identifier: GPL-2.0
from hashlib import sha256
from pathlib import Path
import subprocess
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

work = Path(sys.argv[1])
name = 'HERO4-Windows-Webcam-Experimental-v0.3'
binary = (work/'HEAD/build/tools/h4uvc').read_bytes()
digest = sha256(binary).hexdigest()
if digest != '50c452d2c0edf320462c2444ab9bd54c6ca17013bfa7330007c62e0bf2d57c72':
    sys.exit('Unexpected h4uvc')
files = {'h4/h4uvc': binary, 'LICENSE.txt': Path('LICENSE').read_bytes(),
         'SHA256SUMS.txt': (digest+'  h4/h4uvc\n').encode(),
         'Quellcode/faad2-2.11.4.tar.gz': (work/'faad2-2.11.4.tar.gz').read_bytes(),
         'Quellcode/Commit.txt': subprocess.check_output(['git', 'rev-parse', 'HEAD'])}
for filename in ('README.txt', 'Technik.txt'):
    files[filename] = (Path('docs/windows-v03')/filename).read_bytes()
for path in ('src/h4uvc', 'scripts', 'docker'):
    for p in (work/'HEAD'/path).glob('*'):
        if p.is_file():
            files['Quellcode/'+path+'/'+p.name] = p.read_bytes()
files['Quellcode/docker/Dockerfile'] = (work/'docker/Dockerfile').read_bytes()
dest = Path('dist')/(name+'.zip')
with ZipFile(dest, 'w') as archive:
    for key, data in sorted(files.items()):
        info = ZipInfo(name+'/'+key, (2026, 12, 14, 0, 0, 0))
        info.external_attr = (0o100755 if key == 'h4/h4uvc' or key.endswith('.sh') else 0o100644) << 16
        archive.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)
with ZipFile(dest) as archive:
    if archive.testzip() or archive.read(name+'/h4/h4uvc') != binary:
        sys.exit('Archive check failed')
checksum = sha256(dest.read_bytes()).hexdigest()+'  '+dest.name+'\n'
dest.with_suffix('.zip.sha256').write_text(checksum)
print(checksum)
