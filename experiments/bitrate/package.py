# SPDX-License-Identifier: GPL-2.0
from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile, ZipInfo

root = Path(__file__).parent
name = 'HERO4-Windows-MJPEG-Bitrate-v0.9a'
output = Path('dist') / (name + '.zip')
output.parent.mkdir(exist_ok=True)
files = {p: (root / p).read_bytes() for p in ['README.txt', 'Technik.txt']}
for folder, source, value in [('Test', 'bitrate', b'2400000\n'), ('Rueckbau', 'standard', b'8000000\n')]:
    data = (root / source).read_bytes()
    if data != value:
        raise ValueError(source)
    files[folder + '/h4/bitrate'] = data
files['SHA256SUMS.txt'] = ''.join(f'{sha256(data).hexdigest()}  {path}\n'
    for path, data in sorted(files.items())).encode('ascii')
with ZipFile(output, 'w') as archive:
    for path, data in sorted(files.items()):
        member = ZipInfo(name + '/' + path)
        member.external_attr = 0o100644 << 16
        archive.writestr(member, data)
checksum = f'{sha256(output.read_bytes()).hexdigest()}  {output.name}\n'
Path(str(output) + '.sha256').write_text(checksum)
print(checksum)
