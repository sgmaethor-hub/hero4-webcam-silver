# SPDX-License-Identifier: GPL-2.0
"""Create or verify the 4:2:2 baseline JPEG test vectors used on the SD card."""
from pathlib import Path
import sys
from PIL import Image, ImageDraw, JpegImagePlugin

directory = Path(__file__).parent / 'frames'
colors = ['#cccccc', '#cccc00', '#00cccc', '#00cc00', '#cc00cc', '#cc0000', '#0000cc', '#111111']
def build(w, h, phase, path):
    image = Image.new('RGB', (w,h), '#101010')
    draw = ImageDraw.Draw(image)
    for i, c in enumerate(colors):
        draw.rectangle((w*i//8, 0, w*(i+1)//8-1, h*3//4-1), fill=c)
    for i in range(4):
        draw.rectangle((w*i//4+24, h*13//16, w*(i+1)//4-25, h*15//16),
                       fill='white' if phase == i else '#303030')
    image.save(path, format='JPEG', subsampling=1, quality=80, optimize=False, progressive=False)

def emit():
    table = []
    print('/* Generated diagnostic frames. Do not edit. */')
    for w,h in [(1920,1080),(1280,720)]:
        row = []
        for phase in range(4):
            path = directory / f'{w}-{phase}.jpg'
            if '--generate' in sys.argv:
                build(w,h,phase,path)
            data = path.read_bytes()
            assert data[:2] == b'\xff\xd8' and data[-2:] == b'\xff\xd9'
            assert 5000 < len(data) < 80000 and b'\xff\xc4' in data and b'\xff\xc0' in data
            with Image.open(path) as im:
                im.load()
                assert im.size == (w,h) and JpegImagePlugin.get_sampling(im) == 1
                assert [im.getpixel(((i*2+1)*w//8,h*7//8))[0] > 200 for i in range(4)] == [i == phase for i in range(4)]
            var = f'jpeg_{w}_{phase}'
            print('static const unsigned char '+var+'[] = {')
            for pos in range(0,len(data),32):
                print(','.join(map(str,data[pos:pos+32]))+',')
            print('};')
            row.append('{'+var+', sizeof('+var+')}')
        table.append('{'+','.join(row)+'}')
    print('static const struct pattern_frame { const unsigned char *data; size_t length; } patterns[2][4] = {')
    print(',\n'.join(table)+'};')
if __name__ == '__main__':
    if not __debug__:
        sys.exit('Run without -O')
    emit()
