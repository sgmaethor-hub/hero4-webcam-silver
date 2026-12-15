# SPDX-License-Identifier: GPL-2.0
"""Run the ARM descriptor builders from the module pair. No device I/O."""
from struct import pack, unpack_from

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
                               UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC)

# ARM EABI, little endian. Offsets in struct uvc_device from v1.3.0 DWARF.
DEVICE, HEAP, LIST, CONFIG, OUT = range(0x600000, 0x650000, 0x10000)
ALLOC, COPY, EXIT = 0x700000, 0x700004, 0x700008


def le16(data, offset):
    return unpack_from('<H', data, offset)[0]


class Builder:
    def __init__(self, module, composite):
        self.cpu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        self.cpu.mem_map(0x100000, 0x700000)
        self.write = self.cpu.mem_write
        self.read = self.cpu.mem_read
        self.cpu.hook_add(UC_HOOK_CODE, self.stub, begin=ALLOC, end=COPY)
        self.alloc = 0
        self.symbol = {}
        self.load(module, 0x100000, 'uvc_copy_descriptors')
        self.load(composite, 0x300000, 'usb_gadget_config_buf', 'usb_descriptor_fillbuf')

    def word(self, addr):
        return unpack_from('<I', self.read(addr, 4))[0]

    def put(self, addr, value):
        self.write(addr, pack('<I', value))

    def load(self, elf, start, *functions):
        # Resolve data pointers and the calls used by these routines only.
        sections = {}
        for i, sec in enumerate(elf.iter_sections()):
            if sec['sh_flags'] & 2 and sec.data_size:
                sections[i] = start
                self.write(start, sec.data())
                start += (sec.data_size + 4095) & ~4095
        symbols = elf.get_section_by_name('.symtab')
        spans = []
        for s in symbols.iter_symbols():
            if s['st_shndx'] in sections and s.name:
                p = sections[s['st_shndx']] + s['st_value']
                self.symbol[s.name] = p
                if s.name in functions:
                    spans.append(range(p, p + s['st_size']))
        assert len(spans) == len(functions)
        for sec in elf.iter_sections():
            if sec['sh_type'] != 'SHT_REL' or sec['sh_info'] not in sections:
                continue
            for rel in sec.iter_relocations():
                p = sections[sec['sh_info']] + rel['r_offset']
                target = symbols.get_symbol(rel['r_info_sym'])
                if rel['r_info_type'] == 2 and target['st_shndx'] in sections:
                    self.put(p, self.word(p) + sections[target['st_shndx']] + target['st_value'])
                elif any(p in span for span in spans):
                    assert rel['r_info_type'] == 28, (p, target.name)
                    dest = {'__kmalloc': ALLOC, 'memcpy': COPY,
                            'usb_descriptor_fillbuf': self.symbol.get('usb_descriptor_fillbuf')}[target.name]
                    self.put(p, 0xeb000000 | (((dest - p - 8) >> 2) & 0xffffff))

    def stub(self, cpu, pc, size, data):
        if pc == ALLOC:
            self.alloc = cpu.reg_read(UC_ARM_REG_R0)
            assert 0 < self.alloc < 1024
            self.write(HEAP, b'\xa5' * 1024)
            cpu.reg_write(UC_ARM_REG_R0, HEAP)
        else:
            dst, src, count = [cpu.reg_read(r) for r in (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2)]
            assert 0 < count <= 255
            assert (HEAP <= dst <= HEAP + self.alloc - count or OUT <= dst <= OUT + 1024 - count)
            self.write(dst, bytes(self.read(src, count)))
        cpu.reg_write(UC_ARM_REG_PC, cpu.reg_read(UC_ARM_REG_LR))

    def call(self, name, *args):
        for i, value in enumerate(args):
            self.cpu.reg_write(UC_ARM_REG_R0 + i, value)
        self.cpu.reg_write(UC_ARM_REG_SP, 0x7ff000)
        self.cpu.reg_write(UC_ARM_REG_LR, EXIT)
        self.cpu.emu_start(self.symbol[name], EXIT, count=20000)
        assert self.cpu.reg_read(UC_ARM_REG_PC) == EXIT
        return self.cpu.reg_read(UC_ARM_REG_R0)

    def pointers(self, addr):
        for i in range(32):
            p = self.word(addr + i * 4)
            if not p:
                return
            yield p
        raise ValueError('descriptor list not terminated')

    def serialize(self, speed, with_mic=True):
        # Simulate the UDC assignments with the optional status endpoint disabled.
        def set_byte(name, offset, value):
            self.write(self.symbol[name] + offset, bytes([value]))

        for name, pos, value in [
            ('uvc_status_ep', 0, 0), ('uvc_iad', 2, 2), ('uvc_iad', 7, 9),
            ('uvc_control_intf', 2, 2), ('uvc_control_intf', 4, 0), ('uvc_control_intf', 8, 10),
            ('uvc_streaming_intf_alt0', 2, 3), ('uvc_streaming_intf_alt0', 8, 11),
            ('uvc_fs_streaming_ep', 2, 0x83), ('uvc_hs_streaming_ep', 2, 0x83),
            ('ecm_iad_descriptor', 7, 8), ('ecm_control_intf', 8, 5), ('ecm_desc', 3, 6),
            ('ecm_union_desc', 4, 1), ('ecm_data_nop_intf', 2, 1), ('ecm_data_intf', 2, 1),
            ('ecm_data_intf', 8, 7), (speed+'_ecm_in_desc', 2, 0x81),
            (speed+'_ecm_out_desc', 2, 1), (speed+'_ecm_notify_desc', 2, 0x82),
            ('fs_ecm_in_desc', 4, 64), ('fs_ecm_out_desc', 4, 64),
            ('mic_iad', 2, 4), ('mic_iad', 7, 12), ('mic_ac_intf', 2, 4),
            ('mic_ac_intf', 8, 12), ('mic_as_alt0', 2, 5), ('mic_as_alt1', 2, 5),
            ('mic_ac_header', 8, 5), ('mic_'+speed+'_ep', 2, 0x85)
        ]:
            if with_mic or not name.startswith("mic_"):
                set_byte(name, pos, value)
        for i, kind in enumerate(['control'] * 2 + ['streaming'] * 3):
            self.put(DEVICE + 3428 + 4*i, self.symbol['uvc_'+kind+'_cls'])
        self.put(DEVICE + 3464, 3)
        table = self.call('uvc_copy_descriptors', DEVICE, {'fs': 2, 'hs': 3}[speed])
        assert table == HEAP
        video = list(self.pointers(table))
        assert len(video) == 13
        cursor = HEAP + 4 * (len(video) + 1)
        for p in video:
            assert p == cursor
            cursor += self.read(p, 1)[0]
        assert cursor == HEAP + self.alloc and self.read(cursor, 16) == b'\xa5' * 16
        ecm = list(self.pointers(self.symbol['ecm_'+speed+'_function']))
        mic = list(self.pointers(self.symbol['mic_'+speed+'_descs'])) if with_mic else []
        assert (len(ecm), len(mic)) == (10, 11 if with_mic else 0)
        for i, p in enumerate(ecm + video + mic + [0]):
            self.put(LIST + i*4, p)
        # Equivalent to composite.c config_buf for a single configuration.
        self.write(CONFIG, bytes([9, 2, 0, 0, 6 if with_mic else 4, 1, 4, 0x40, 1]))
        total = self.call('usb_gadget_config_buf', CONFIG, OUT, 1024, LIST)
        assert 0 < total < 1024
        return bytes(self.read(OUT, total))


def validate(blob, speed, pu_size):
    parts = []
    pos = 0
    while pos < len(blob):
        length = blob[pos]
        assert length >= 2 and pos + length <= len(blob)
        parts.append(blob[pos:pos+length])
        pos += length
    assert len(parts) == 35 and le16(blob, 2) == len(blob) == 368 + pu_size
    assert [p[2] for p in parts if p[1] == 4] == [0, 1, 1, 2, 3, 4, 5, 5]
    vc, vs = parts[13:17], parts[18:23]
    assert [len(x) for x in vc] == [13, 18, pu_size, 9]
    assert [x[2] for x in vc] == [1, 2, 5, 3]
    assert le16(vc[0], 3) == 0x110 and vc[0][11:] == b'\x01\x03'
    assert le16(vc[0], 5) == sum(map(len, vc)) == 40 + pu_size
    assert vc[2] == bytes([pu_size, 36, 5, 2, 1, 0, 0, 2]) + bytes(pu_size - 8)
    assert vc[1][3] == 1 and vc[3][3] == 3 and vc[3][7] == 2
    assert [len(x) for x in vs] == [14, 28, 30, 30, 6]
    assert le16(vs[0], 4) == sum(map(len, vs)) == 108
    assert vs[0][6] == 0x83 and vs[0][8] == 3
    assert vs[1][5:21] == bytes.fromhex('4832363400001000800000aa00389b71') and vs[1][-1] == 1
    for i, frame in enumerate(vs[2:4], 1):
        assert frame[3] == i and unpack_from('<HH', frame, 5) == [(1920,1080), (1280,720)][i-1]
        assert unpack_from('<IBII', frame, 17) == (333667, 1, 0, 333667)
    assert parts[23] == pack('<BBBBHB', 7, 5, 0x83, 2, 64 if speed == 'fs' else 512, 0)
    print(speed.upper(), 'PU', vc[2].hex(' '), 'VC', le16(vc[0], 5), 'VS 108 config', len(blob))
    return parts
