#!/usr/bin/env python3
"""Compile a source file and compare its functions with the game, instruction by instruction.

  python tools/diff.py <source> <function>       one function, by its name in symbols/functions.txt or its address: ours on the left, the game's on the right
  python tools/diff.py <source>                  all functions of the source: only says which ones differ
  python tools/diff.py --each <source> <function> [<source> <function> ...]     many at once: one line for each that matches, the whole listing for the others.
                                                 @<file> instead: the sources and functions are in that file

A source of the game can be given without its folder: src/game/<name>.cpp finds src/game/<folder>/<name>.cpp.

The compiler flags are those of the source's line in config/GLRE64/units.txt; flags after <function> are added to them. A source without a line gets the game's own flags.
What the linker fills in (addresses) is not compared, and neither are constants and variables: the full build does that.
"""
import difflib
import json
import os
import re
import struct
import subprocess
import sys
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import asm_unit
import cc as compiler
import joined
import need
import rtti
from dol import Dol
from funcs import find
from need import ROOT, located

OBJDUMP = ROOT / need.OBJDUMP
FLAGS = ["-O3", "-mps-float", "-ffast-math", "-mfast-cast"]  # what the game itself was built with
# relocation type -> bits of the instruction that belong to the code, not the address
MASK = {10: 0xFC000003, 11: 0xFFFF0003, 109: 0xFFE00000}


def code_of(src):
    return re.sub(r"//.*|/\*[\s\S]*?\*/", "", (ROOT / src).read_text(encoding="utf-8", errors="replace"))


def has_destructor(src):
    """Whether a source defines a destructor, outside its class: X::~X()"""
    return bool(re.search(r"(?m)^[\w:<>, ]+::\s*~\w+\s*\(", code_of(src)))


def flags_for(src, address=None):
    """The flags of the source's line in units.txt. Without a line, or without an address: the game's flags, with -frtti for a source that needs it (it uses dynamic_cast, or
    defines a constructor or destructor: without -frtti, a base class at another offset has no vtable of its own), and those that a comment line asks for: // Built with <flag>"""
    if address and (flags := joined.flags_of_unit(ROOT, Path(src).as_posix(), address)):
        return flags
    code = code_of(src)
    needs = (has_destructor(src) or re.search(r"\bdynamic_cast\s*<|(?m:^)(?:\w+::)*(\w+)(?:<[^>\n]*>)?::\1\s*\(", code)
             or re.search(r"(?m)^// Built with -frtti\b", (ROOT / src).read_text(encoding="utf-8", errors="replace")))
    asked = re.findall(r"(?m)^// Built with (-[\w-]+|static_init=\w+)", (ROOT / src).read_text(encoding="utf-8", errors="replace"))
    return FLAGS + ["-frtti"] * bool(needs) + [f for f in asked if f != "-frtti"]


def functions(path):
    """{name: [(word, masked bits, relocation symbol, offset from it)]} for the functions in an object file."""
    d = path.read_bytes()
    sh, = struct.unpack(">I", d[32:36])
    n, x = struct.unpack(">2H", d[48:52])
    secs = [struct.unpack(">10I", d[sh + 40 * i:sh + 40 * i + 40]) for i in range(n)]
    cstr = lambda o: d[o:d.index(0, o)].decode()
    names = [cstr(secs[x][4] + s[0]) for s in secs]
    text = names.index(".text")
    symtab = next(s for s in secs if s[1] == 2)
    syms = [struct.unpack(">3I2BH", d[o:o + 16]) for o in range(symtab[4], symtab[4] + symtab[5], 16)]
    strs = secs[symtab[6]][4]
    rel = {}
    for s in secs:
        if s[1] == 4 and s[7] == text:
            for o in range(s[4], s[4] + s[5], 12):
                off, info, add = struct.unpack(">2Ii", d[o:o + 12])
                named = cstr(strs + syms[info >> 8][0])
                rel[off & ~3] = (MASK.get(info & 255, 0xFFFF0000), named or f"{names[syms[info >> 8][5]]}+{add}",
                                 add if named else 0)
    res = {}
    for name, val, size, info, _, sec in syms:
        if sec == text and info & 15 == 2 and size:
            body = d[secs[text][4] + val:secs[text][4] + val + size]
            res[cstr(strs + name)] = [(w, *rel.get(val + 4 * i, (0xFFFFFFFF, "", 0)))
                                      for i, (w,) in enumerate(struct.iter_unpack(">I", body))]
    return res


def object_path(src):
    return ROOT / "build/diff" / str(os.getpid()) / (Path(src).name + ".o")  # several runs can share the folder


def compile_source(src, flags, files=True):
    """The functions of a source. files: also leave the preprocessed source (.ii) beside the object, which starts the preprocessor each time."""
    out = object_path(src)
    code, said = compiler.build(str(src), str(out), list(flags), str(ROOT), direct=not files, files=files)
    sys.stderr.write(said)
    if code:
        sys.exit(code)
    return functions(out)


def retail(key):
    f = find(key)
    dol = Dol((ROOT / f"orig/GLRE64/{f['program']}.dol").read_bytes())
    _, off, start, _ = dol.section(f["address"])
    off += f["address"] - start
    words = [w for w, in struct.iter_unpack(">I", dol.data[off:off + f["size"]])]
    while len(words) > 1 and words[-1] == 0:
        words.pop()
    return f, words


def in_source(src, f):
    """Ends with the right source if units.txt has this one without the function."""
    lines = [(start, end) for start, end, name, _ in joined.lines(ROOT) if name == src]
    if lines and not any(start <= f["address"] < end for start, end in lines):
        sys.exit(f"{f['name']} is not in {src}, but in {f['source'] or 'no source'}")


def pick(funcs, f):
    """The function among those of an object. In the C++ of a library the compiler adds the parameters to the name: huft_build__FPUiUi..."""
    found = [name for name in funcs if name == f["name"] or name.startswith(f"{f['name']}__F")] or (list(funcs) if len(funcs) == 1 else [])
    if len(found) != 1:
        sys.exit(f"{f['name']} is not in the source; it has: {', '.join(funcs)}")
    return funcs[found[0]]


def same(ours, theirs):
    return ours[0] & ours[1] == theirs & ours[1]


def text_of(words, addr):
    return texts_of([words], addr)[0]


def texts_of(several, addr):
    """The instructions as text, for each of several lists of words at the same address."""
    folder = ROOT / "build/diff" / str(os.getpid()) / f"{threading.get_ident()}"
    folder.mkdir(parents=True, exist_ok=True)
    paths = [folder / f"tmp{i}.bin" for i in range(len(several))]
    for path, words in zip(paths, several):
        path.write_bytes(struct.pack(f">{len(words)}I", *words))
    out = subprocess.run([OBJDUMP, "-D", "-z", "-b", "binary", "-m", "powerpc:750", "-M", "gekko", "-EB",
                          f"--adjust-vma={addr:#x}", *paths], capture_output=True, text=True, check=True).stdout
    parts = re.split(r"(?m)^.*tmp\d+\.bin: +file format binary$", out)[1:]
    return [[" ".join(" ".join(p[2:]).split()) for p in (l.split("\t") for l in part.splitlines()) if len(p) > 2] for part in parts]


def align(ours, theirs):
    """Pairs of indexes (or None). Same length: line by line, unless that hides an inserted line."""
    if len(ours) == len(theirs) and sum(not same(a, b) for a, b in zip(ours, theirs)) <= 8:
        return [(i, i) for i in range(len(ours))]
    # branches and address halves would never line up by value, so compare them by opcode
    key = lambda w: w >> 26 if w >> 26 in (15, 16, 18) else w
    a, b = [key(w[0] & w[1]) for w in ours], [key(w) for w in theirs]
    out = []
    for _, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, False).get_opcodes():
        for k in range(max(i2 - i1, j2 - j1)):
            out.append((i1 + k if i1 + k < i2 else None, j1 + k if j1 + k < j2 else None))
    return out


def all_functions(src):
    """Compares every function of a source with the game, with the flags that its lines in units.txt have."""
    bad = n = 0
    for start, end, name, _ in joined.lines(ROOT):
        if name != src:
            continue
        ours = compile_source(src, flags_for(src, start), files=False)
        for f in (f for f in json.loads((ROOT / need.FUNCTIONS).read_text()) if start <= f["address"] < end):
            f, theirs = retail(f"{f['address']:08X}")
            mine = pick(ours, f)
            wrong = len(mine) != len(theirs) or not all(map(same, mine, theirs))
            n += 1
            bad += wrong
            if wrong:
                print(f"* {f['address']:08X} {f['name']}: differs")
    if not n:
        sys.exit(f"{src} has no line in config/GLRE64/units.txt")
    print(f"{src}, {n} functions: MATCH (addresses not checked)" if not bad else f"{bad} of {n} functions differ")
    sys.exit(bool(bad))


def compare(f, ours, theirs):
    """(number of lines that differ, the listing)"""
    (a, b), bad = texts_of([[w[0] for w in ours], theirs], f["address"]), 0
    lines = [f"{f['name']}  {f['address']:08X}  ours {len(ours)}, retail {len(theirs)} instructions"]
    for i, j in align(ours, theirs):
        ok = i is not None and j is not None and same(ours[i], theirs[j])
        bad += not ok
        left = "" if i is None else a[i] + (f"  <{ours[i][2]}>" if ours[i][2] else "")
        right = "" if j is None else f"{f['address'] + 4 * j:08X}  {b[j]}"
        lines.append(f"{' ' if ok else '*'} {left:46.46} {right}")
    return bad, lines + ["MATCH (addresses not checked)" if not bad else f"{bad} lines differ"]


def each(pairs):
    """Compares many functions. Prints "== <name>" for each and what is to say about it."""
    def one(pair):
        src, key = pair
        try:
            src = located(src)
            if asm_unit.is_asm(src):
                return asm_unit.check_source(src)
            f, theirs = retail(key)
            in_source(src, f)
            out = object_path(src).with_suffix(f".{f['address']:08X}.o")
            code, said = compiler.build(src, str(out), flags_for(src, f["address"]), str(ROOT), direct=True)
            if code:
                return code, said
            ours = pick(functions(out), f)
            out.unlink()
            if len(ours) == len(theirs) and all(map(same, ours, theirs)):
                return 0, said + "MATCH (addresses not checked)"
            bad, lines = compare(f, ours, theirs)
            return bad, "\n".join(lines) + "\n" + said
        except (SystemExit, OSError) as problem:
            return 1, str(problem)

    rtti.symbols()  # once, before the threads ask for it
    with ThreadPoolExecutor(6) as pool:
        results = list(pool.map(one, pairs))
    for (_, key), (_, text) in zip(pairs, results):
        print(f"== {key}\n{text.strip()}")
    sys.exit(any(bad for bad, _ in results))


def main():
    args = sys.argv[1:]
    if not args or args[0].startswith("-") and args[0] != "--each":
        sys.exit(__doc__)
    need.files(*need.GAME, need.FUNCTIONS, need.OBJDUMP)
    if args[:1] == ["--each"] and args[-1].startswith("@"):
        args = ["--each", *Path(args[1][1:]).read_text(encoding="utf-8").split()]
    if args[:1] == ["--each"] and len(args) > 1 and len(args) % 2:
        each(list(zip(args[1::2], args[2::2])))
    if args[0] == "--each":
        sys.exit(__doc__)
    src, *rest = args
    src = located(src)
    if asm_unit.is_asm(src):
        bad, text = asm_unit.check_source(src)
        print(text)
        sys.exit(bool(bad))
    if not rest or rest == [Path(src).stem] and not any(rest[0] == f["name"] for f in json.loads((ROOT / need.FUNCTIONS).read_text())):
        all_functions(src)
    key, *flags = rest
    f, theirs = retail(key)
    in_source(src, f)
    ours = pick(compile_source(src, [*flags_for(src, f["address"]), *flags], files=False), f)
    bad, lines = compare(f, ours, theirs)
    print("\n".join(lines))
    sys.exit(bool(bad))


if __name__ == "__main__":
    main()
