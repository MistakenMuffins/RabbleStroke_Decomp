"""Checks the sources in src/game/asm (the game's own) and src/asm (libraries): functions that were hand-written assembly in the original.

  python tools/asm_unit.py [<source or address> ...]     default: every line of config/GLRE64/units.txt with a source in one of them

Each one is assembled, linked at its address and compared with the game, every byte of it: the names that it uses get their addresses from symbols/, as in
the build. diff.py calls check() for these sources, because its own way only fits what a compiler makes.
"""
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

import left_out
import need
from dol import Dol

ROOT = Path(__file__).resolve().parent.parent
FOLDERS = ("src/game/asm/", "src/asm/")
TOOL = "tools/vendor/binutils/powerpc-eabi-{}.exe"
ASFLAGS = ["-mgekko", "-mregnames"]  # as in split.py
SDA_BASE = 0x800A88A0
dols, tables = [], {}


def is_asm(source):
    return source.startswith(FOLDERS) and source.endswith(".s")


def names_of(tree):
    """{name: address} of symbols/, by the same rules as split.py"""
    if tree not in tables:
        table = {}  # stored when it is complete: several threads can ask
        for file in ("functions.txt", "data.txt"):
            for line in (tree / "symbols" / file).read_text(encoding="utf-8").splitlines():
                if m := re.match(r"([0-9A-F]{8})\s+(\S+)", line):
                    table.setdefault(re.sub(r"\W", "_", m[2].rstrip("?").replace("::", "__")), int(m[1], 16))
        tables[tree] = table
    return tables[tree]


def address_of(name, tree):
    m = re.fullmatch(r"(?:fn|lbl)_([0-9A-F]{8})", name)
    known = names_of(tree)
    if m and int(m[1], 16) in known.values() and name not in known:
        return None  # it has a real name by now, and the build only knows that one
    return int(m[1], 16) if m else known.get(name)


def sections(path):
    """({name of a section: its bytes}, [(name, value, section number, is global)]) of an object or a linked file"""
    d = path.read_bytes()
    sh, = struct.unpack(">I", d[32:36])
    n, x = struct.unpack(">2H", d[48:52])
    secs = [struct.unpack(">10I", d[sh + 40 * i:sh + 40 * i + 40]) for i in range(n)]
    text = lambda at: d[at:d.index(0, at)].decode()
    found = {text(secs[x][4] + s[0]): d[s[4]:s[4] + s[5]] for s in secs if s[1] == 1}
    symbols = []
    for s in secs:
        if s[1] == 2:
            for p in range(s[4], s[4] + s[5], 16):
                name, value, _, info, _, k = struct.unpack(">3I2BH", d[p:p + 16])
                if name:
                    symbols.append((text(secs[s[6]][4] + name), value, k, info >> 4 == 1))
    return found, symbols


def retail(start, size):
    if not dols:
        dols[:] = [Dol((ROOT / f"orig/GLRE64/{name}.dol").read_bytes()) for name in ("vm", "main")]
    dol = dols[start >= 0x80000000]
    _, offset, base, _ = dol.section(start)
    return dol.data[offset + start - base:offset + start - base + size]


def check(start, end, source, tree=ROOT):
    """What is wrong with this unit, a line for each: none if all its bytes are those of the game."""
    if not (tree / source).exists():
        return [f"no {source}"]
    with tempfile.TemporaryDirectory() as folder:
        o, elf, script = (Path(folder) / name for name in ("unit.o", "unit.elf", "unit.ld"))
        r = subprocess.run([ROOT / TOOL.format("as"), *ASFLAGS, tree / source, "-o", o], capture_output=True, text=True)
        if r.returncode or r.stderr:
            return ["does not assemble: " + r.stderr.strip()[:600]]
        found, symbols = sections(o)
        others = [name for name, data in found.items() if data and name != ".text"]
        if others:
            return [f"only .text can be placed, but it has {', '.join(others)} too"]
        if len(found.get(".text", b"")) != end - start:
            return [f"size {len(found.get('.text', b'')):x}, retail {end - start:x}"]
        used = {name: address_of(name, tree) for name, _, k, _ in symbols if k == 0}
        if None in used.values():
            return [f"no address is known for {name}" for name, a in used.items() if a is None]
        # a small data relocation needs a name inside of a section
        sda = SDA_BASE - 0x8000
        small = "".join(f"{name} = . + {a - sda:#x}; " for name, a in used.items() if sda <= a < sda + 0x10000)
        far = "".join(f"{name} = {a:#x};\n" for name, a in used.items() if not sda <= a < sda + 0x10000)
        script.write_text(f"SECTIONS {{ .text {start:#x} : SUBALIGN(4) {{ {o.as_posix()}(.text) }}\n.sbss {sda:#x} (NOLOAD) : {{ {small}. = 0x10000; }}\n"
                          f"/DISCARD/ : {{ *(*) }} }}\n_SDA_BASE_ = {SDA_BASE:#x};\n{far}", newline="\n")
        r = subprocess.run([ROOT / TOOL.format("ld"), "--no-check-sections", "-T", script, "-o", elf, o], capture_output=True, text=True)
        if r.returncode:
            return ["does not link: " + r.stderr.strip()[:600]]
        linked, symbols = sections(elf)
    ours, theirs = linked[".text"], retail(start, end - start)
    bad = [f"{start + i:08X} is {ours[i:i + 4].hex()}, retail {theirs[i:i + 4].hex()}" for i in range(0, end - start, 4) if ours[i:i + 4] != theirs[i:i + 4]]
    for name, value, _, is_global in symbols:
        if is_global and start <= value < end and address_of(name, tree) != value:
            bad.append(f"{name} stands at {value:08X}, but that is not its address in symbols/")
    return bad


def units(tree=ROOT):
    """(start, end, source) of every line of units.txt with a source in src/game/asm or src/asm, without those that are left out of the public repository, where they are missing"""
    lines = [line.split() for line in (tree / "config/GLRE64/units.txt").read_text(encoding="utf-8").splitlines() if line.strip() and line[0] != "#"]
    return [(int(x[0], 16), int(x[1], 16), x[2]) for x in lines
            if is_asm(x[2]) and ((tree / x[2]).is_file() or not left_out.is_out(x[2]))]


def check_source(source):
    """(number of mistakes, what diff.py says about it)"""
    mine = [u for u in units() if u[2] == source]
    if not mine:
        return 1, f"{source} has no line in units.txt: write one by hand, <start> <end> {source}"
    bad = [x for u in mine for x in check(*u)]
    size = sum(end - start for start, end, _ in mine)
    return len(bad), "\n".join([*bad[:20], f"{len(bad)} mistakes"]) if bad else f"MATCH (assembled and linked at its address: all {size} bytes are the same)"


def main():
    asked, n, size = [x.replace("\\", "/") for x in sys.argv[1:]], 0, 0
    need.files(*need.GAME, need.AS, need.LD)
    todo = [u for u in units() if not asked or any(x in (u[2], f"{u[0]:08X}") for x in asked)]
    for start, end, source in todo:
        bad = check(start, end, source)
        n, size = n + (not bad), size + (end - start) * (not bad)
        print(f"{start:08X} {end - start:6} bytes  {source}: " + ("same bytes as retail" if not bad else "DIFFERENT\n   " + "\n   ".join(bad[:10])))
    print(f"{n} of {len(todo)} match, {size} bytes")
    sys.exit(n != len(todo) or not todo)


if __name__ == "__main__":
    main()
