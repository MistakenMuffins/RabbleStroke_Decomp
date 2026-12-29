#!/usr/bin/env python3
"""Read the game's own class names out of vm.dol.

Slot 0 of a vtable is GCC's type-info function for the class. It passes the class's name, and its base classes with
their offsets, to __rtti_class, __rtti_si or __rtti_user.

    python -I tools/rtti.py               list every class with its vtable and base classes
    python -I tools/rtti.py OBJaWing      show one class with everything it inherits, and where

The names of templates and nested classes are as the compiler writes them. tools/split.py takes the addresses of class tables and destructors from here.
"""
import re
import struct
import sys
from functools import lru_cache
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves this folder out
import need

ROOT = Path(__file__).resolve().parent.parent
RTTI = {0x8001F61C: "class", 0x8001F640: "si", 0x8001F660: "user"}
PURE_VIRTUAL = 0x8001EC00  # what a vtable has for a pure virtual function
SDA_BASE = 0x800A88A0  # the same as in split.py
MANGLED = re.compile(rb"(Q\d)?t?\d+[A-Za-z_][\w.$]*")


def plain(name):
    """A name as the source writes it: the length in front goes, templates and nested names stay mangled."""
    return re.sub(r"^\d+", "", name)


@lru_cache(None)
def read():
    """classes(), {mangled name: {addresses of its type-info functions}} and {address of such a function: what describe() says about it}."""
    need.files("orig/GLRE64/vm.dol")
    data = (ROOT / "orig/GLRE64/vm.dol").read_bytes()
    word = lambda o: struct.unpack_from(">I", data, o)[0]
    sections = [(word(0x48 + 4 * i), word(4 * i), word(0x90 + 4 * i), i < 7) for i in range(18) if word(0x90 + 4 * i)]

    def offset(a):
        return next((o + a - s for s, o, n, _ in sections if s <= a < s + n), None)

    def is_code(a):
        return any(code and s <= a < s + n for s, _, n, code in sections)

    def text(a):
        o = offset(a) if isinstance(a, int) else None
        end = data.find(b"\0", o, o + 1000) if o is not None else -1
        return data[o:end].decode() if end > 0 and MANGLED.fullmatch(data[o:end]) else None

    @lru_cache(None)
    def describe(function):
        """[(type info object, name, [(base's type info object, offset)], [address of the name, and of the list of bases if there is one])] for each
        class the function sets up: first those of the bases that the compiler wrote into it, itself last."""
        o, reg, out = offset(function), {13: SDA_BASE}, []
        for k in range(120):
            i = word(o + 4 * k)
            op, d, a, low = i >> 26, i >> 21 & 31, i >> 16 & 31, i & 0xFFFF
            signed = low - 0x10000 if low & 0x8000 else low
            if op == 15:
                reg[d] = low << 16 if a == 0 else None
            elif op == 14:
                reg[d] = signed if a == 0 else None if reg.get(a) is None else reg[a] + signed & 0xFFFFFFFF
            elif op == 31 and (i >> 1 & 1023) == 444:
                reg[a] = reg.get(d)
            elif op == 32:
                reg[d] = None
            elif op == 18 and i & 1:
                jump = i & 0x3FFFFFC
                kind = RTTI.get(function + 4 * k + (jump - 0x4000000 if jump & 0x2000000 else jump) & 0xFFFFFFFF)
                name = text(reg.get(4)) if kind else None
                if name:
                    bases = []
                    if kind == "si":
                        bases = [(reg.get(5), 0)]
                    elif kind == "class" and reg.get(5) and reg.get(6):
                        at = offset(reg[5])
                        bases = [(word(at + 8 * j), word(at + 8 * j + 4) >> 3) for j in range(reg[6])]
                    out.append((reg.get(3), name, bases, [reg[4], *([reg[5]] if kind == "class" and bases else [])]))
            if i == 0x4E800020:
                break
        return out

    found, names = [], {}
    for start, at, size, code in sections:
        for k in range(0, 0 if code else size - 16, 4):
            if word(at + k) == 0 and is_code(word(at + k + 4)):
                for info, name, bases, _ in describe(word(at + k + 4)):
                    names[info] = name
                    last = (start + k, name, word(at + k + 12), bases)
                if describe(word(at + k + 4)):
                    found.append(last)
    infos = {}  # some classes have type information but no vtable of their own, so look for the calls
    for start, at, size, code in sections:
        entry = None
        for k in range(0, size if code else 0, 4):
            i = word(at + k)
            if i >> 16 == 0x9421:  # stwu r1: the function starts here
                entry = start + k
            elif i >> 26 == 18 and i & 1 and entry:
                jump = i & 0x3FFFFFC
                if start + k + (jump - 0x4000000 if jump & 0x2000000 else jump) & 0xFFFFFFFF in RTTI and describe(entry):
                    infos.setdefault(describe(entry)[-1][1], set()).add(entry)
    return [(v, n, d, [(names.get(b, "?"), o) for b, o in bases]) for v, n, d, bases in found], infos, {a: describe(a) for f in infos.values() for a in f}


def classes():
    """[(vtable address, mangled name, destructor address, [(base's mangled name, offset)])]"""
    return read()[0]


def split_symbol(symbol):
    """("_vt.", "_._", "__tf" or "__ti", the class's mangled name) of a symbol in symbols(), or None."""
    return next(((p, symbol[len(p):]) for p in ("_vt.", "_._", "__tf", "__ti") if symbol.startswith(p)), None)


def without_namespace(name):
    """A mangled name without the outermost class or namespace of each name in it that has several (Q212csObjGeneric9CS_OBJaPC)"""
    out, at = "", 0
    for m in re.finditer(r"Q\d(?=\d)", name):
        length = re.match(r"\d+", name[m.end():])
        end = m.end() + length.end() + int(length[0])
        if m.start() >= at and end <= len(name):
            out, at = out + name[at:m.end()], end
    return out + name[at:]


@lru_cache(None)
def symbols(folder=ROOT / "symbols"):
    """{symbol the compiler uses: address} for the vtable, destructor, type info function and type info object of the classes; the destructor and the
    function only if there is just one. folder: where functions.txt and data.txt are."""
    count, out = {}, {}
    # a pure virtual destructor isn't in the vtable: its address comes from symbols/functions.txt, if it is known
    lines = (folder / "functions.txt").read_text(encoding="utf-8").splitlines()
    named = {x[1]: int(x[0], 16) for x in map(str.split, lines) if len(x) > 1 and x[1].endswith("__dtor")}
    destructors = {}
    for _, name, destructor, _ in classes():
        count[name] = count.get(name, 0) + 1
        destructors.setdefault(name, set()).add(destructor)
    for vtable, name, destructor, _ in classes():
        if count[name] == 1:
            out[f"_vt.{name}"] = vtable
            if f"{plain(name)}__dtor" in named:  # the first function of a vtable needn't be the destructor (OBJTurretLaser)
                out[f"_._{name}"] = named[f"{plain(name)}__dtor"]
            elif destructor != PURE_VIRTUAL:
                out[f"_._{name}"] = destructor
        else:  # a copy in several of the original files: the first one. If a function needs another, the build shows it
            out[f"_vt.{name}"] = min(vtable, out.get(f"_vt.{name}", vtable))
            if len(destructors[name]) == 1 and destructor != PURE_VIRTUAL:
                out[f"_._{name}"] = destructor
    for name, functions in read()[1].items():
        if len(functions) == 1:
            out[f"__tf{name}"] = min(functions)
    for made in read()[2].values():
        for info, name, _, _ in made:
            out[f"__ti{name}"] = info
    # the vtables of a class's other base classes: they start with minus the base's offset, then the same type info function
    data = (ROOT / "orig/GLRE64/vm.dol").read_bytes()
    word = lambda o: struct.unpack_from(">I", data, o)[0]
    sections = [(word(0x48 + 4 * i), word(4 * i), word(0x90 + 4 * i)) for i in range(7, 18) if word(0x90 + 4 * i)]
    table = {name: bases for _, name, _, bases in classes()}
    # a class table without type information: symbols/data.txt has the compiler's name for it, with the base at the end
    for line in (folder / "data.txt").read_text(encoding="utf-8").splitlines():
        if line[:2] in ("7F", "80") and line.split()[1].startswith("_vt."):  # 80: those of the compiler's own classes, in main.dol
            address, symbol = int(line.split()[0], 16), line.split()[1]
            out[symbol] = address
            name, _, base = symbol[len("_vt."):].partition(".")
            if base and name not in count:
                minus = next(word(o + address - s) >> 16 for s, o, n in sections if s <= address < s + n)
                table.setdefault(name, []).append((base, -minus & 0xFFFF))
    places = {}
    for start, at, size in sections:
        for k in range(0, size - 4, 4):
            if word(at + k) & 0xFFFF == 0 and word(at + k):
                places.setdefault((word(at + k) >> 16, word(at + k + 4)), []).append(start + k)

    def others(name, at=0):
        found = {}
        for base, o in table.get(name, []):
            if at + o:
                found.setdefault(at + o, base)
            for k, v in others(base, at + o).items():
                found.setdefault(k, v)
        return found

    for name in count:
        first = out[f"_vt.{name}"]
        function = next(word(o + first - s + 4) for s, o, n in sections if s <= first < s + n)
        for o, base in others(name).items():
            at = places.get((-o & 0xFFFF, function), [])
            if len(at) > 1:  # copies share the type info function; each has its other vtables right before the main one
                at = [a for a in at if a < first]
            if len(at) == 1 and base:
                out[f"_vt.{name}.{base}"] = at[0]
    for name, address in named.items():  # classes without virtual functions have no type information: only functions.txt knows them
        name = name[:-len("__dtor")]
        if name not in {plain(n) for n in count}:
            out[f"_._{len(name)}{name}"] = address
    # beside the source of a left-out library, for where that is here: what the compiler calls functions that have no name in symbols/
    for path in (folder.parent / "src").glob("*/compiler_names.txt"):
        for x in map(str.split, path.read_text(encoding="utf-8").splitlines()):
            if x and x[0] != "#" and int(x[0], 16) not in out.values():
                out[x[1]] = int(x[0], 16)
    for x in map(str.split, lines):  # the destructor of a template class has the compiler's own name there
        if len(x) > 1 and x[1].startswith("_._"):
            out[x[1]] = int(x[0], 16)
    # a namespace without a name in the game: data.txt has its tables with the name that the headers give it
    unnamed = {without_namespace(name): name for name in count if "_GLOBAL_.N." in name}
    for symbol, address in list(out.items()):
        name, _, base = symbol[len("_vt."):].partition(".")
        if symbol.startswith("_vt.Q") and base and "_GLOBAL_.N." not in symbol and without_namespace(name) in unnamed:
            out.setdefault(f"_vt.{unnamed[without_namespace(name)]}.{base}", address)
    return out


if __name__ == "__main__":
    table = {}
    for vtable, name, _, bases in classes():
        table.setdefault(plain(name), (vtable, bases))

    def show(name, at=0, depth=0):
        print(f"{'  ' * depth}{at:#x} {name}")
        for base, o in table.get(name, (0, []))[1]:
            show(plain(base), at + o, depth + 1)

    for want in sys.argv[1:]:
        show(want) if want in table else sys.exit(f"no class called {want}")
    if not sys.argv[1:]:
        for name, (vtable, bases) in sorted(table.items()):
            print(f"{vtable:08X} {name}" + "".join(f" : {plain(b)}@{o:#x}" for b, o in bases))
