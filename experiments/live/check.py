# SPDX-License-Identifier: GPL-2.0
import re
import subprocess
import sys
from pathlib import Path
from PIL import Image, ImageChops, ImageStat, JpegImagePlugin

def read(*args):
    return subprocess.check_output(args, text=True)

elf = read('readelf', '-hAlWd', 'h4uvc')
for field in ('ELF32', 'little endian', 'ARM', 'Version5 EABI', 'soft-float ABI',
              'Tag_CPU_arch: v7', 'NEONv1', '/lib/ld-linux.so.3'):
    assert field in elf, field
assert 'RWE' not in elf and 'TEXTREL' not in elf
libs = set(re.findall(r'NEEDED.*?\[(.*?)\]', elf))
assert libs == {'libm.so.6','libpthread.so.0','libgcc_s.so.1','libc.so.6','ld-linux.so.3'}, libs
assert b'v0.9 MJPEG LIVE' in Path('h4uvc').read_bytes()
print("PASS ARM EABI5, NEON, softfp, interpreter, stack and library list")
imports = {line.split()[-1] for line in read('nm','-D','--undefined-only','h4uvc').splitlines()
           if line.split()[0]=='U'}
exports = set()
for lib in sorted(libs):
    path = Path(sys.argv[1]) / 'lib' / lib
    exports.update(line.split()[-1].replace('@@','@') for line in
                   read('nm','-D','--defined-only',path).splitlines() if line.strip())
assert imports and imports <= exports, imports-exports
print('PASS',len(imports),'required dynamic symbols resolved including version suffixes')
images=[]
for i in range(6):
    p=Path(f'result-{i}.jpg')
    assert 0 < p.stat().st_size < 524288
    with Image.open(p) as im:
        assert im.format=='JPEG' and 'progressive' not in im.info
        assert JpegImagePlugin.get_sampling(im) == 1
        assert im.size == [(1280,720),(1920,1080)][i%2]
        im.load()
        small=im.convert('RGB').resize((160,90))
        stats=ImageStat.Stat(small)
        if i < 2:
            assert min(stats.stddev)>65
        else:
            c=2 if i < 4 else 0
            assert stats.mean[c]>215 and sum(stats.mean)-stats.mean[c]<45
        if i%2:
            diff=ImageStat.Stat(ImageChops.difference(small,images[-1])).mean
            assert max(diff)<12, diff
        images.append(small)
        print('PASS', p, im.size, 'baseline JPEG 4:2:2, content,', p.stat().st_size, 'bytes')
