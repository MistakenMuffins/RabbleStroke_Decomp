"""DOL reading and the packed game image inside Rebel Strike's main.dol.

main.dol's data section at PACKED_ADDR holds: packed size, unpacked size (big-endian u32),
then a zlib stream (level 9), zero-padded to 32 bytes. Unpacked, it is itself a DOL (vm.dol),
linked at 0x7F200000 and paged in by the game's virtual memory system.
"""
import struct
import zlib

PACKED_ADDR = 0x80200000


class Dol:
    def __init__(self, data):
        self.data = data
        h = struct.unpack(">57I", data[:0xE4])
        self.bss, self.bss_size, self.entry = h[54:57]
        # (section index, file offset, address, size)
        self.sections = [(i, h[i], h[18 + i], h[36 + i]) for i in range(18) if h[36 + i]]

    @property
    def size(self):
        return max(off + size for _, off, _, size in self.sections)

    def section(self, addr):
        for s in self.sections:
            if s[2] <= addr < s[2] + s[3]:
                return s
        return None

    def is_text(self, addr):
        s = self.section(addr)
        return s is not None and s[0] < 7


def unpack_vm(main):
    _, off, _, size = Dol(main).section(PACKED_ADDR)
    packed, unpacked = struct.unpack(">2I", main[off:off + 8])
    if packed + 8 > size:
        raise ValueError("bad packed size")
    vm = zlib.decompress(main[off + 8:off + 8 + packed])
    if len(vm) != unpacked:
        raise ValueError("bad unpacked size")
    return vm


def pack_vm(vm):
    z = zlib.compress(vm, 9)
    blob = struct.pack(">2I", len(z), len(vm)) + z
    return blob + bytes(-len(blob) % 32)
