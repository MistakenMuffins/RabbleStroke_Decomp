#!/usr/bin/env python3
"""Make a DOL: code and any built data from a linked ELF, other data from the retail DOL.

The result is checked against retail. If it differs, it is written to <out.dol>.bad. The build calls this (build.ninja).

  python tools/mkdol.py <retail.dol> <linked.elf> [<vm.dol to pack in>] <out.dol>
"""
import struct
import sys
from pathlib import Path

import need
from dol import PACKED_ADDR, Dol, pack_vm


def elf_sections(d):
    """(address, bytes) of every section with contents. Load segments also cover the gaps."""
    off, = struct.unpack(">I", d[32:36])
    size, count = struct.unpack(">2H", d[46:50])
    for i in range(count):
        _, kind, flags, addr, o, n = struct.unpack(">6I", d[off + size * i:off + size * i + 24])
        if kind == 1 and flags & 2:
            yield addr, d[o:o + n]


def main():
    if len(sys.argv) not in (4, 5):
        sys.exit(__doc__)
    retail_path, elf_path, *vm_path, out_path = map(Path, sys.argv[1:])
    need.files(retail_path, elf_path, *vm_path)
    retail = retail_path.read_bytes()
    dol, out = Dol(retail), bytearray(retail)
    for i, off, _, size in dol.sections:
        if i < 7:
            out[off:off + size] = bytes(size)  # code must come from the ELF
    for addr, data in elf_sections(elf_path.read_bytes()):
        for i, off, start, size in dol.sections:
            lo, hi = max(addr, start), min(addr + len(data), start + size)
            if lo < hi:
                out[off + lo - start:off + hi - start] = data[lo - addr:hi - addr]
    if vm_path:
        _, off, _, size = dol.section(PACKED_ADDR)
        blob = pack_vm(vm_path[0].read_bytes())
        if len(blob) != size:
            sys.exit(f"packed image is {len(blob):#x} bytes, retail is {size:#x}")
        out[off:off + size] = blob
    out_path.parent.mkdir(parents=True, exist_ok=True)
    if out != retail:
        bad = [i for i in range(0, len(out), 4) if out[i:i + 4] != retail[i:i + 4]]
        Path(f"{out_path}.bad").write_bytes(out)
        at = [f"{a + b - o:08X}" for b in bad[:10] for _, o, a, s in dol.sections if o <= b < o + s]
        sys.exit(f"{out_path}: DIFFERS from retail in {len(bad)} words, first at {' '.join(at)}")
    out_path.write_bytes(out)
    print(f"{out_path}: OK, matches retail")


if __name__ == "__main__":
    main()
