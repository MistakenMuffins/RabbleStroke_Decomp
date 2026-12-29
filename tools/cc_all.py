"""Compiles all units of the build in one program: python tools/cc_all.py build/objects.txt      (ninja calls it)

Each line of the list: source, object, flags. tools/split.py writes it. To start cc.py for each of thousands of units takes minutes, so this calls
its build() for each, which finds the objects that it has made from the same files before. An object that comes out the same is not
written again. The build needs RS_NOCACHE=1 and an empty build/obj to compile everything anew. RS_JOBS says how many compilers run at once (default 12).
"""
import os
import struct
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import cc
import need


def small_data_at_start(data):
    """An object of CodeWarrior with its small variables noted as our linker expects it. The compilers up to 1.2.5n note them (R_PPC_EMB_SDA21) two bytes
    behind the start of the instruction, later ones and the linker at its start: the linker would write over the next instruction."""
    data = bytearray(data)
    sections, = struct.unpack(">I", data[32:36])
    count, = struct.unpack(">H", data[48:50])
    for i in range(count):
        kind, _, _, start, size = struct.unpack(">5I", data[sections + 40 * i + 4:sections + 40 * i + 24])
        for note in range(start, start + size, 12) if kind == 4 else ():  # 4: SHT_RELA
            offset, info = struct.unpack(">2I", data[note:note + 8])
            if info & 0xFF == 109 and offset % 4 == 2:
                data[note:note + 4] = struct.pack(">I", offset - 2)
    return bytes(data)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    need.files("build/objects.txt")
    jobs = int(os.environ.get("RS_JOBS", 12))
    units = [line.split() for line in Path(sys.argv[1]).read_text().splitlines()]
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor(jobs) as threads:
        def one(job):
            i, (src, out, *flags) = job
            made = os.path.join(folder, f"{i}.o")
            code, said = cc.build(src, made, flags, ".", direct=True)
            if code:
                return f"FAILED: {src}\n{said}"
            made, out = Path(made), Path(out)
            new = made.read_bytes()
            if any(flag.startswith("mwcc=") for flag in flags):
                new = small_data_at_start(new)
            for rest in (".o", ".i", ".ii", ".s"):
                made.with_suffix(rest).unlink(missing_ok=True)
            if not out.exists() or out.read_bytes() != new:
                out.parent.mkdir(parents=True, exist_ok=True)
                out.write_bytes(new)
            return said
        cc.together([(src, flags) for src, _, *flags in units], ".", jobs)
        said = [text for text in threads.map(one, enumerate(units)) if text]
    print("".join(said), end="")
    sys.exit(any(text.startswith("FAILED") for text in said))


if __name__ == "__main__":
    main()
