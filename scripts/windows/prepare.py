# SPDX-License-Identifier: GPL-2.0
"""Read only the embedded config and the kernel for comparison. No flashing."""
import hashlib
import pathlib
import sys
import zipfile
import zlib

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from fwunpack import sections
from prepare_firmware import UPDATE_SHA256

if not __debug__:
    sys.exit('Run without -O')
archive, dest = map(pathlib.Path, sys.argv[1:])
assert hashlib.sha256(archive.read_bytes()).hexdigest() == UPDATE_SHA256
with zipfile.ZipFile(archive) as z:
    fw = z.read('camera_firmware.bin')
assert zlib.crc32(fw[224:]) == int.from_bytes(fw[:4], 'little')
s = list(sections(fw))[3]
kernel = fw[s['start']:s['start'] + s['length']]
assert zlib.crc32(kernel) == s['crc']
config = zlib.decompressobj(31).decompress(kernel[kernel.index(b'IKCFG_ST') + 8:])
assert hashlib.sha256(config).hexdigest() == '42e17557a10935f6af4e27d956ddcd9e49eb81d185005111585d50fd7bd6260a'
(dest/'kernel.config').write_bytes(config)
(dest/'section_3').write_bytes(kernel)
