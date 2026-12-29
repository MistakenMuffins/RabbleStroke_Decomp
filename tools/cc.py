#!/usr/bin/env python3
"""Compile a C or C++ file with ProDG's GCC, or CodeWarrior, to an object file.

  python tools/cc.py <source> <out.o> [flags]      The flags of each source are in build/objects.txt, which tools/split.py writes: "<source> <out.o> <flags>"

The build doesn't call this for each source: tools/cc_all.py does all of them in one program. RS_CC picks another folder of tools/vendor in place of prodg_393.

With mwcc=<version> among the flags, Metrowerks CodeWarrior compiles it instead (libraries
that are C). With constants=<name>,<name>,... too, the numbers that the compiler puts into .sdata2 are taken from the game's
own data under these names, in the compiler's order: the library's functions share them. tools/split.py adds it for units with sdata2=.

With -frtti (dynamic_cast needs it) the type information GCC adds to every file is taken out again: the
game has its own copy, which tools/split.py gives the linker.

The same goes for a class table that GCC writes into the file as a local copy: see drop_local_tables() below.

With constants=<n> among the flags, each of the file's n constants gets a section of its own, .rodata.0, .rodata.1, ...
in the compiler's order. tools/split.py adds it for units with an address for each constant.

With defines=<name> among the flags, the destructor in the file gets that name: GCC calls it _._<class>, and takes
no other name for it in the source. tools/split.py adds it for every source with a destructor.

With static_init=<name> among the flags, the function that fills in the file's global data gets that name (GCC calls it
__static_initialization_and_destruction_0), and the short _GLOBAL_.I. function that calls it is left out, with its entry in .ctors: the game's
own stays assembly. A source asks for it with the line "// Built with static_init=<name>".

With only=<symbol> among the flags, the object holds just this one function of the source, under the compiler's own name for it (or that of
defines=): for a source whose functions the program has in other places than next to each other (src/divx/divx_inline.cpp). Among them can be what the compiler
writes by itself for a class: __tf<class> is a type information function, _._<class> a destructor. The compiler puts these into the file that implements
the class; #pragma implementation "<class>" says that the source does. GCC knows this pragma only for whole header files, so each class is made a header
of its own first: see interfaces() below. The compiler runs once for all functions of a source, and its assembly is kept too.

With joined or joined=placed among the flags, the source is a whole file of the original with all its functions, which has one line in units.txt (joined=part: one of
several lines, each for a part of it). See joined_file() below:
the class tables and the names of classes that no code uses are left out (the game's own stay assembly), what the compiler writes for the classes named with #pragma implementation
(type information, destructors) comes out with the rest, and names=<name>,... gives the functions in the order of the program. tools/split.py adds it.

An object is kept in build/cc_cache under a hash of everything it is made from: the preprocessed source, the flags, the compiler
and this file. The same input gives the kept object, so a check of all units only compiles what changed. RS_NOCACHE=1 turns that off.
A source with a compiler warning is never kept, so its warning always shows.

build(direct=True), for the checks of all units, finds a kept object without the preprocessor too: from the source and every file that it
includes, directly or not (build/cc_cache/direct). What cannot be followed for certain, such as #include with a macro, goes the usual way.

As few programs as possible are started, and they are joined by pipes, without files between them. The object of an assembly text is kept too: after a change in a
header, nearly all sources that include it give the same assembly as before, so the assembler doesn't have to run. A program that compiles many sources calls
together() first: then one run of the preprocessor does several of them. Objects of CodeWarrior are kept too, but only for build(direct=True). With RS_NOCACHE=1 every source goes through all three programs, and the
preprocessed source and the assembly are left beside the object. files=True, as from the command line, leaves the preprocessed source there.
"""
import ctypes
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import threading
import time
from ctypes import wintypes
from pathlib import Path

import need

V = Path(__file__).resolve().parent / "vendor"
MYSELF = Path(__file__).read_bytes()  # as this program runs it: the file can be replaced by another version meanwhile
# Where headers are looked for, after the folder of the file that includes them: include/ has what everybody shares, and the game's own headers stand beside their
# sources and are included with their folder, as in #include "ai/path.h". Every tool takes the folders from here.
INCLUDE = ("include", "src/game")
INCLUDE_FLAGS = [f"-I{folder}" for folder in INCLUDE]
MW_FLAGS = ("-nodefaults -proc gekko -fp hard -Cpp_exceptions off -enum int -O4,p -inline auto "
            "-D__GEKKO__ -DRELEASE -I-").split() + [x for folder in INCLUDE for x in ("-i", folder)]


def drop_type_info(text):
    """Assembly without the type information of -frtti: __tf functions, __ti objects, class names and lists of base classes.

    Data is only dropped if it has exactly the form of type information and nothing that stays uses it. What
    the code uses of the rest becomes an outside symbol, so a class the game doesn't have fails to link.
    """
    section, names, blocks = "", set(), [["", []]]  # [section, lines]; a new one for each piece of .rodata
    for line in text.split("\n"):
        if m := re.match(r"\t\.comm\t__ti([\w.$]+),", line):
            names.add(m[1])
            continue
        if m := re.match(r'\t\.section\t"([^"]+)"|\t\.(text|data|bss|sdata|sbss|previous)\b', line):
            section = m[1] or m[2]
            blocks += [[section, [line]], [section, []]]
            continue
        if line.startswith("\t.ident"):  # the last line; the name of a class can be right before it
            section = ""
            blocks.append([section, []])
        if section == ".rodata" and blocks[-1][1] and (line.startswith("\t.align") or line.startswith(".LC") and
                                                       not all(x.startswith("\t.align") for x in blocks[-1][1])):
            blocks.append([section, []])
        blocks[-1][1].append(line)
    blocks = [b for b in blocks if not b[0].startswith(".gnu.linkonce.t.__tf")]

    def is_type_info(section, lines):
        body = [x for x in lines if x and not x.startswith(("\t.align", ".LC"))]
        if section != ".rodata" or not body or not any(x.startswith(".LC") for x in lines):
            return False
        if all(x.startswith(("\t.string", "\t.ascii")) for x in body):
            return "".join(re.findall(r'"(.*)"', "\n".join(body))).removesuffix("\\0") in names
        return body[0].startswith("\t.long __ti") and all(re.match(r"\t\.long __ti|\t\.byte ", x) for x in body)

    kept = [b for b in blocks if not is_type_info(*b)]
    used = set(re.findall(r"\.LC\d+\b(?!:)", "\n".join(x for _, lines in kept for x in lines)))
    return "\n".join(x for b in blocks for x in b[1]
                     if not is_type_info(*b) or any(y[:-1] in used for y in b[1])) + "\n"


def drop_local_tables(text):
    """Assembly without a class table that is local to the file, though the code here uses it.

    GCC writes the table of a class with no virtual function outside the class into every file that uses the class, and the linker keeps one. The game's own is that one
    here (tools/split.py gives the linker its address), but GCC forgets to say of the file's first table that it is such a copy: without it, the name is an outside symbol.
    """
    pieces = re.split(r'(?m)^(?=\t\.section\t|\t\.(?:text|data|bss|sdata|sbss|previous)\b)', text)
    tables = {m[1]: k for k, p in enumerate(pieces) if (m := re.match(r'\t\.section\t"\.gnu\.linkonce\.d\.(_vt\.[\w.$]+)"', p))}
    code = "".join(p for p in pieces if not p.startswith('\t.section\t".gnu.linkonce.'))
    for name in set(tables) & set(re.findall(r"_vt\.[\w.$]+", code)) - set(re.findall(r"\t\.(?:weak|globl)[\t ](_vt\.[\w.$]+)", text)):
        # only such lines at the end of a piece can be about something else than the table
        pieces[tables[name]] = "".join(re.findall(r"(?m)^\t\.(?:weak|globl|comm|lcomm|ident)\b[^\n]*\n", pieces[tables[name]]))
    return "".join(pieces)


DECLARES = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|(?:struct|class)\s+(\w+)\s*(?::(?!:)[^;{}()]*)?\{|'
                      r'(?:namespace\s*\w*|extern\s*"C")\s*\{|[{}]')


def interfaces(text):
    """A preprocessed source in which every class counts as an interface with its own name, as if each stood in a header of that name.

    #pragma interface makes the compiler leave out what belongs to the class (class table, type information), unless the source has
    #pragma implementation with this name. A class inside another goes with the outer one: the pragma can't stand in a class.
    """
    out, last, outside = [], 0, []  # outside: for each open brace, whether classes in it can have the pragma, and whether it belongs to one that has it
    for m in DECLARES.finditer(text):
        if m[0][0] in "\"'":
            continue
        if m[0] == "}":
            if outside and outside.pop()[1]:  # the "header" ends with the line; what follows belongs to the source itself again
                at = text.find("\n", m.end()) + 1 or len(text)
                out.append(f'{text[last:at]}# 1 "source"\n')
                last = at
            continue
        marked = False
        if m[1] and all(free for free, _ in outside):
            at = text.rfind("\n", 0, m.start()) + 1
            template = re.search(r"(?:^|\n)(template\s*<[^{};]*>\s*)$", text[last:at])  # on a line of its own above the class
            if template:
                at = last + template.start(1)
            if at >= last:
                out.append(f'{text[last:at]}# 1 "{m[1]}"\n#pragma interface\n')
                last, marked = at, True
        outside.append((m[0].startswith(("namespace", "extern")), marked))
    return "".join(out) + text[last:]


UNNAMED = re.compile(r"^// The unnamed namespace is that of (\S+) (\w{6})\s*$", re.M)


def original_file(text, source):
    """(the text for the compiler, a function that takes its assembly) for a source with the line "// The unnamed namespace is that of <file> <six letters>".

    GCC calls a namespace without a name after the file, and adds six letters that it makes anew each time it runs (from the number of its process). Such a
    name is in the type information of the namespace's classes. The compiler gets the original's file name with #line, and the letters are changed into the original's.
    """
    found = UNNAMED.search(source)
    if not found:
        return text, lambda asm: asm
    name = "_GLOBAL_.N." + re.sub(r"[^\w.$]", "_", found[1])
    return f'# 1 "{found[1]}"\n' + text, lambda asm: re.sub(re.escape(name) + r"\w{6}", lambda _: name + found[2], asm)


def pieces_of(text):
    """({name: the assembly of a function}, {label: the lines of a text or table in .rodata}) of a compiler's whole output"""
    functions, constants, section, label = {}, {}, "", None
    for m in re.finditer(r"(?ms)^\t\.type\t ([\w.$]+),@function\n(\1:\n.*?^\t\.size\t \1,[^\n]*\n)", text):
        functions[m[1]] = m[2]
    for piece in re.split(r'(?m)^(?=\t\.section\t|\t\.(?:text|data|bss|sdata|sbss|previous)\b)', text):
        if not piece.startswith('\t.section\t".rodata"'):
            continue
        for line in piece.split("\n")[1:]:
            if line.endswith(":"):
                label = line[:-1]
                constants[label] = []
            elif label and line.startswith(("\t.string", "\t.ascii", "\t.long", "\t.byte")):
                constants[label].append(line)
            else:
                label = None
    return functions, constants


def one_function(pieces, name):
    """Assembly with only one function and the texts and tables that it uses, in the order in which it uses them."""
    functions, constants = pieces
    if name not in functions:
        sys.exit(f"only=: the compiler makes no {name} here (see #pragma implementation in the source)")
    used = dict.fromkeys(re.findall(r"\.LC\d+\b", functions[name]))
    data = "".join(f"\t.align 2\n{label}:\n" + "".join(line + "\n" for line in constants[label]) for label in used)
    return (f'\t.section\t".rodata"\n{data}\t.section\t".text"\n\t.align 2\n\t.globl\t{name}\n\t.type\t {name},@function\n{functions[name]}')


def separate_constants(text, count):
    """Assembly with every labelled piece of .rodata in a section of its own; see constants= above."""
    section, held, n, out = "", [], 0, []
    for line in text.split("\n"):
        if m := re.match(r'\t\.section\t"([^"]+)"|\t\.(text|data|bss|sdata|sbss|previous)\b', line):
            section = m[1] or m[2]
        if section == ".rodata" and line.startswith("\t.align"):
            held.append(line)  # belongs to the label that follows
            continue
        if section == ".rodata" and re.match(r"[\w.$]+:", line):
            out.append(f'\t.section\t".rodata.{n}","a"')
            n += 1
        out += [*held, line]
        held = []
    if count and n != count:
        sys.exit(f"the file has {n} constants, but units.txt has {count} addresses for them")
    return "\n".join(out + held)


def name_destructor(text, name):
    """Assembly in which the file's one function, a destructor, has another name."""
    code = "".join(re.findall(r'(?s)\t\.section\t"\.text"\n(.*?)(?=\t\.section\t|\Z)', text))
    found = re.findall(r"\t\.globl (\S+)\n\t\.type\t \S+,@function", code)
    if len(found) != 1 or not found[0].startswith("_._"):
        sys.exit(f"a source with a destructor must have nothing else; this has {', '.join(found) or 'no function'}")
    return re.sub(rf"(?<![\w.$]){re.escape(found[0])}(?![\w.$])", name, text)


def name_static_init(text, name):
    """Assembly in which the function that fills in the file's global data is global and has a name, without the one that calls it."""
    found = "__static_initialization_and_destruction_0"
    if f"\n{found}:" not in text:
        sys.exit("static_init=: this file has no global data that has to be filled in")
    # both functions stand in one section if no constants come between them: only the calling one goes
    text = re.sub(r'(?s)(?:\t\.section\t"\.text"\n)?(?:\t\.align \d+\n)?\t\.type\t (_GLOBAL_\.I\.[\w.$]+),@function\n\1:\n.*?\t\.size\t \1,[^\n]*\n', "", text)
    text = re.sub(r"\.section\t\.ctors[^\n]*\n\t\.long\t _GLOBAL_\.I\.[^\n]*\n", "", text)
    if "_GLOBAL_.I." in text:
        sys.exit("static_init=: cannot take out the _GLOBAL_.I. function")
    return re.sub(rf"(?<![\w.$]){found}(?![\w.$])", name, text).replace(f"\n{name}:", f"\n\t.globl {name}\n{name}:", 1)


def data_pieces(text):
    """The functions and the data of a compiler's whole output, in its order: ({name: (its lines, whether other files see it, whether it is a copy that the
    linker may drop)}, {label: (section, alignment, lines, whether other files see it)})"""
    shown, weak = set(re.findall(r"\t\.globl[\t ]([\w.$]+)", text)), set(re.findall(r"\t\.weak[\t ]([\w.$]+)", text))
    functions, data = {}, {}
    for m in re.finditer(r"(?ms)^\t\.type\t ([\w.$]+),@function\n(\1:\n.*?^\t\.size\t \1,[^\n]*\n)", text):
        functions[m[1]] = (m[2], m[1] in shown, m[1] in weak)
    rest = re.sub(r"(?ms)^\t\.type\t ([\w.$]+),@function\n\1:\n.*?^\t\.size\t \1,[^\n]*\n", "", text)
    section, align, label = "", 4, None
    for line in rest.split("\n"):
        if m := re.match(r'\t?\.section\t"?([^",\n]+)"?|\t\.(text|data|bss|sdata|sbss|previous)\b', line):
            section, label, align = m[1] or m[2], None, 4
        elif m := re.match(r"\t\.l?comm\t([\w.$]+),(\d+)(?:,(\d+))?", line):
            if not m[1].startswith("__ti"):
                data[m[1]] = ("bss", int(m[3] or 4), [f"\t.space {m[2]}"], m[1] in shown)
        elif m := re.match(r"\t\.align (\d+)", line):
            align = 1 << int(m[1])
        elif (m := re.match(r"([\w.$]+):", line)) and section.lstrip(".") in ("rodata", "data", "sdata", "sdata2", "bss", "sbss"):
            label = m[1]
            data[label] = (section.lstrip("."), align, [], label in shown)
            align = 1
        elif label and re.match(r"\t\.(string|ascii|long|short|byte|space|skip|zero|float|double|quad|2byte|4byte|uahalf|uaword)\b", line):
            data[label][2].append(line)
    return functions, data


def compiler_names(functions, names, static_init=None):
    """{the compiler's name: name in the program} for the functions of a file. names: "<name>" or "<name>=<the compiler's name>", in the order of the program"""
    plain = lambda name: re.sub(r"\W", "_", name)
    known = {}
    for name in names:
        ours, _, made = name.partition("=")
        known[made or ours] = ours
    ours = set(known.values())
    out = {name: known.get(name, name) for name in functions if name in known or name in ours}
    by_plain = {plain(made): ours for made, ours in known.items()}
    for name in functions:
        if name not in out and by_plain.get(plain(name)) not in (None, *out.values()):
            out[name] = by_plain[plain(name)]
    unnamed = [name for name in functions if name not in out and "_GLOBAL_.N." in name]
    if unnamed:  # classes in a namespace without a name: symbols/ has the headers' name for it, or the one that the compiler makes from the file's
        from rtti import without_namespace
        plainer = {without_namespace(made): ours for made, ours in known.items() if "Q" in made}
        for name in unnamed:
            if plainer.get(without_namespace(name)) not in (None, *out.values()):
                out[name] = plainer[without_namespace(name)]
    if static_init and "__static_initialization_and_destruction_0" in functions:
        out["__static_initialization_and_destruction_0"] = static_init
    first = next((name for name in functions if name.startswith("_GLOBAL_.I.")), None)
    if first and first not in out:  # named after the first thing that the file defines
        left = [ours for ours in known.values() if ours.startswith("_GLOBAL__I_") and ours not in out.values()]
        if left:
            out[first] = left[-1]
    # a method whose name in the header isn't the one in symbols/ (RS_shake__13PLAYERmanagerf and RS_playerManagerShake): the words of both tell which belong together.
    # If as many are left on both sides, the rest is taken in the order in which they come. A wrong pair shows, because their code is compared
    left = [ours for ours in known.values() if ours not in out.values()]
    extra = [name for name, (_, shown, weak) in functions.items() if shown and not weak and name not in out and not name.startswith("_GLOBAL_.")]
    if left and extra:
        words = lambda name: [word.lower() for word in re.findall(r"[A-Z]+(?![a-z])|[A-Z]?[a-z]+|\d+", name.replace("RS_", ""))]
        pairs = []
        for m, name in enumerate(extra):
            base, _, kind = name.partition("__")
            action, owner = words(base), set(words(re.sub(r"F.*", "", kind)))
            for n, ours in enumerate(left):
                mine = words(ours)
                ends = bool(action) and mine[-len(action):] == action
                score = 100 * ends + 10 * len(set(action) & set(mine)) + 3 * len(owner & set(mine)) - abs(m / len(extra) - n / len(left))
                pairs.append((-score, m, n, ends, score))
        same = len(left) == len(extra)
        done = set(), set()
        for _, m, n, ends, score in sorted(pairs):
            if m not in done[0] and n not in done[1] and (same or ends and score > 102):
                done[0].add(m)
                done[1].add(n)
                out[extra[m]] = left[n]
    return out


def pieces_from(text):
    """{section: [n, ...]} from "rodata:3.1.2,bss:1", as tools/split.py writes it"""
    return {part.split(":")[0]: [int(n) for n in part.split(":")[1].split(".")] for part in (text or "").split(",") if part}


def joined_file(text, names, static_init=None, pieces=None, placed=True, part=False):
    """Assembly of a file of the original with all its functions: (assembly, what is wrong, [the functions in the compiler's order], {section: [(label, size, alignment)]}).

    Left out are the class tables, the names of classes that no code uses, and functions that the program doesn't have here: the compiler writes some inline functions of
    classes and templates for every file, and the original's linker kept one of each, or none if nothing calls it. What is
    global in .bss gets its address from symbols/. Every other piece of data that the functions use gets a section of its own, .rodata.0, .rodata.1, ... in the compiler's
    order; pieces={section: [n, ...]} puts so many neighbours into one. The functions get the names that they have in the program, and its order: only the linker
    decided about the place of the inline ones. If any other comes out elsewhere than in the program, placed has to say that this is known. part: names has only some of the
    file's functions, because functions of another source stand between them in the program; the others are in the object of the file's other line.
    """
    functions, data = data_pieces(text)
    called = compiler_names(functions, names, static_init)

    order = {name.partition("=")[0]: n for n, name in enumerate(names)}
    wrong = [f"it doesn't make {name}" for name in order if name not in called.values()]
    if not part:
        wrong += [f"it also makes {name}" for name in functions if name not in called and name.startswith(("_GLOBAL_.I.", "__static_init"))]
    changed = {name: ours for name, ours in called.items() if name != ours}
    if part:
        called = {name: ours for name, ours in called.items() if ours in order}
    made = [called[name] for name, (_, _, weak) in functions.items() if name in called and not weak]
    if not placed and made != sorted(made, key=order.get):
        wrong.append("the compiler puts the functions into another order")
    kept = {name: functions[name][0] for name in sorted(called, key=lambda name: order.get(called[name], 0))}
    words = lambda lines: set(re.findall(r"[\w.$]+", lines))
    used = set().union(*map(words, kept.values())) if kept else set()
    todo = [label for label in data if label in used or (data[label][3] and data[label][0] in ("data", "sdata") and not label.startswith("_vt."))]
    keep = {}
    while todo:
        label = todo.pop()
        if label not in keep and label in data and not label.startswith(("_vt.", "__ti")):
            keep[label] = True
            todo += words("\n".join(data[label][2]))
    out, sizes, groups = [], {}, {}
    for label, (section, align, lines, shown) in data.items():
        if label in keep and not (shown and section in ("bss", "sbss")):
            groups.setdefault(section, []).append((label, align, lines, shown))
    for section, those in groups.items():
        counts, at, k = list(pieces.get(section, [])) if pieces else [], 0, 0
        if pieces is not None and sum(counts) != len(those):
            wrong.append(f"it has {len(those)} pieces in {section}, but units.txt has places for {sum(counts)}")
            counts = []
        for n, (label, align, lines, shown) in enumerate(those):
            if n == at:
                nobits = ",@nobits" if section in ("bss", "sbss") else ""
                out.append(f'\t.section\t".{section}.{k}","{"a" if section == "rodata" else "aw"}"{nobits}')
                at += counts[k] if k < len(counts) else 1
                k += 1
            out.append(f"\t.align {max(align.bit_length() - 1, 0)}")
            out += [f"\t.globl {label}"] * shown + [f"{label}:", *lines]
        sizes[section] = [(label, align) for label, align, _, _ in those]
    out.append('\t.section\t".text"')
    for name, body in kept.items():
        out += ["\t.align 2", f"\t.globl\t{name}", f"\t.type\t {name},@function", body.rstrip("\n")]
    text = "\n".join(out).replace(".L_f*", ".L_f") + "\n"  # see build()
    if changed:
        text = re.sub(r"(?<![\w.$])(" + "|".join(map(re.escape, sorted(changed, key=len, reverse=True))) + r")(?![\w.$])", lambda m: changed[m[1]], text)
    return text, wrong, made, sizes


def outside_constants(path, names):
    """Makes the code of a CodeWarrior object use the game's own constants in place of those in its .sdata2: names[i] for the i-th one.
    Returns what went wrong, or an empty text."""
    d = bytearray(path.read_bytes())
    sh, = struct.unpack(">I", d[32:36])
    n, x = struct.unpack(">2H", d[48:52])
    secs = [list(struct.unpack(">10I", d[sh + 40 * i:sh + 40 * i + 40])) for i in range(n)]
    text_at = lambda o: d[o:d.index(0, o)].decode()
    index = next(i for i, s in enumerate(secs) if s[1] == 2)
    tab, strs = secs[index], secs[secs[index][6]]
    syms = [struct.unpack(">3I2BH", d[o:o + 16]) for o in range(tab[4], tab[4] + tab[5], 16)]
    found = sorted((s[1], i) for i, s in enumerate(syms) if 0 < s[5] < n and text_at(secs[x][4] + secs[s[5]][0]) == ".sdata2"
                   and text_at(strs[4] + s[0]).startswith("@"))
    if len(found) != len(names):
        return f"the file has {len(found)} constants in .sdata2, but units.txt has {len(names)} addresses for them\n"
    new = {old: len(syms) + k for k, (_, old) in enumerate(found)}
    text, table = bytes(d[strs[4]:strs[4] + strs[5]]), bytes(d[tab[4]:tab[4] + tab[5]])
    for name in names:  # global and not defined here
        table += struct.pack(">3I2BH", len(text), 0, 0, 1 << 4, 0, 0)
        text += name.encode() + b"\0"
    for s in secs:
        for o in range(s[4], s[4] + s[5], 12) if s[1] == 4 and s[6] == index else ():
            info, = struct.unpack(">I", d[o + 4:o + 8])
            if info >> 8 in new:
                d[o + 4:o + 8] = struct.pack(">I", new[info >> 8] << 8 | info & 255)
    for s, data in (strs, text), (tab, table):
        d += bytes(-len(d) % 4)
        s[4], s[5] = len(d), len(data)
        d += data
    for i, s in enumerate(secs):
        d[sh + 40 * i:sh + 40 * i + 40] = struct.pack(">10I", *s)
    path.write_bytes(d)
    return ""


class Unsure(Exception):
    """The files that a source includes cannot be found out by reading it."""


read = {}  # path: (time of the last change, size, hash, what it includes)
defined = {}  # path: the macros that the file defines or undefines, or None if it can't be preprocessed in one run with others
ODD = re.compile(rb"#\s*(?:assert|unassert|ident|sccs|line|pragma\s+(?:once|poison|implementation|GCC))\b|#\s*(?:define|undef)\s*[^\s\w]")


def includes(path):
    """(hash of a file, [(whether in quotes, name)] of its #include lines, also of those that an #if leaves out)"""
    at = os.stat(path)
    known = read.get(path)
    if not known or known[:2] != (at.st_mtime_ns, at.st_size):
        text = Path(path).read_bytes()
        if re.search(rb"__(FILE|BASE_FILE|DATE|TIME|INCLUDE_LEVEL)__|%:|\?\?=|#\s*/\*|#[ \t]*\w*\\\r?\n", text):
            raise Unsure
        found = []
        for m in re.finditer(rb"#\s*(include\w*|import)\b([^\n]*)", text):
            name = re.match(rb'\s*(?:"([^"\n]+)"|<([^>\n]+)>)', m[2])
            if m[1] != b"include" or not name:
                raise Unsure
            found.append((bool(name[1]), (name[1] or name[2]).decode()))
        names = {m[1].decode() for m in re.finditer(rb"#\s*(?:define|undef)\s+(\w+)", text)}
        defined[path] = None if ODD.search(text) or any(n.startswith("__") for n in names) else names
        known = read[path] = (at.st_mtime_ns, at.st_size, hashlib.sha256(text).digest(), found)
    return known[2:]


# os.scandir lets the other threads run after each file, which takes long with 12 of them at work. This asks Windows for the headers only, and keeps the turn: 3 ms for all folders.
WINDOWS = ctypes.PyDLL("kernel32")
WINDOWS.FindFirstFileExW.restype = ctypes.c_void_p
WINDOWS.FindFirstFileExW.argtypes = [wintypes.LPCWSTR, ctypes.c_int, ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD]
WINDOWS.FindNextFileW.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
WINDOWS.FindClose.argtypes = [ctypes.c_void_p]


def headers_in(folder):
    """[(name, time of the last change, size)] of the headers in one folder"""
    found, data = [], wintypes.WIN32_FIND_DATAW()
    handle = WINDOWS.FindFirstFileExW(os.path.join(folder, "*.h"), 1, ctypes.byref(data), 0, None, 2)  # 1: without the short names, 2: many at once
    more = handle != ctypes.c_void_p(-1).value
    if not more:
        return found
    while more:
        if data.cFileName.endswith(".h"):
            at = data.ftLastWriteTime
            found.append((data.cFileName, at.dwHighDateTime << 32 | at.dwLowDateTime, data.nFileSizeHigh << 32 | data.nFileSizeLow))
        more = WINDOWS.FindNextFileW(handle, ctypes.byref(data))
    WINDOWS.FindClose(handle)
    return found


inner = {}  # include folder: (time of its last change, the folders in it)


def folders_in(top):
    """An include folder itself, "", and the folders in it, "ai/". A header in a folder deeper than that is found by the compiler, but its sources take the slow way."""
    try:
        at = os.stat(top).st_mtime_ns  # changes with every file and folder that is made in it or taken away
    except FileNotFoundError:
        return []
    if inner.get(top, (None,))[0] != at:
        inner[top] = at, ["", *(e.name + "/" for e in os.scandir(top) if "." not in e.name and e.is_dir())]
    return inner[top][1]


looked = {}  # project: (when the look at its headers began, what header_files() found)
look_lock = threading.Lock()


def header_files(cwd, since=None):
    """({name as #include has it: path} of every header in the include folders, {path: time of the last change and size}).

    All threads share a look that is at most a second old. That is enough to find a kept object. Before an object is kept, since= asks for a look that began after the
    compiler was done: a header that changed meanwhile shows up there.
    """
    with look_lock:
        began, found = looked.get(cwd, (float("-inf"), None))
        if began < (time.perf_counter() - 1 if since is None else since):
            began, names, files = time.perf_counter(), {}, {}
            for folder in INCLUDE:
                for part in folders_in(os.path.join(cwd, folder)):
                    for name, *at in headers_in(os.path.join(cwd, folder, part)):
                        path = f"{folder}/{part}{name}"
                        names.setdefault(part + name, path)
                        files[path] = at
            found = names, files
            looked[cwd] = began, found
        return found


def header_names(root):
    """{name as #include has it: path} of all headers in the include folders of a project, sorted by name: for the other tools."""
    names = header_files(str(root), time.perf_counter())[0]
    return {name: Path(root) / names[name] for name in sorted(names)}


headers = {}  # project: (what header_files() found, {name: hash of the header and all that it includes}, {name: the macros of all these})


def header_hashes(cwd, since=None):
    """Function that gives the hash of a header with everything that it includes, or None if there is no such header."""
    now = header_files(cwd, since)
    known = headers.get(cwd)
    if not known or known[0] is not now and known[0] != now:
        known = headers[cwd] = (now, {}, {})
    (paths, files), done, macros = known

    def of(name):
        if name in done or name not in paths:
            return done.get(name)
        reached, todo = {}, [paths[name]]
        while todo:
            path = todo.pop()
            if path not in reached:
                reached[path], names = includes(os.path.join(cwd, path))
                for quoted, x in names:
                    beside = f"{path.rpartition('/')[0]}/{x}"
                    if not (quoted and beside in files) and x not in paths:
                        raise Unsure
                    todo.append(beside if quoted and beside in files else paths[x])
        found = [defined[os.path.join(cwd, path)] for path in reached]
        macros[name] = None if None in found else set().union(*found)
        # a header counts with its name in #include, not with the include folder that it is in
        called = {path: next(n for n in (path.removeprefix(f"{folder}/") for folder in INCLUDE) if n != path) for path in reached}
        done[name] = hashlib.sha256(repr(sorted((n if paths[n] == path else path, reached[path]) for path, n in called.items())).encode()).digest()
        return done[name]

    return of


def direct_key(src, cwd, made_with, since=None):
    """A hash of a source, all files that it includes and what it is compiled with, or None if that is not certain.
    since: the moment after which the headers must have been looked at, see header_files()."""
    key = hashlib.sha256(repr((src, made_with)).encode() + MYSELF)
    seen, todo = set(), [os.path.join(cwd, src)]
    try:
        header = header_hashes(cwd, since)
        while todo:
            path = todo.pop()
            if path in seen:
                continue
            seen.add(path)
            digest, names = includes(path)
            key.update(os.path.basename(path).encode() + digest)
            for quoted, name in names:
                # both places count if the file is in both, whichever the preprocessor takes
                beside = os.path.join(os.path.dirname(path), name)
                there = quoted and os.path.isfile(beside)
                if there:
                    todo.append(beside)
                if digest := header(name):
                    key.update(name.encode() + digest)
                elif not there:  # a source that includes another source
                    other = next((x for x in (os.path.join(cwd, folder, name) for folder in INCLUDE) if os.path.isfile(x)), None)
                    if not other:
                        raise Unsure
                    todo.append(other)
    except (Unsure, OSError, UnicodeDecodeError):
        return None
    return key.hexdigest()


def keep(folder, name, write):
    """Puts a file into a cache folder in one step: write(path) fills it."""
    folder.mkdir(parents=True, exist_ok=True)
    part = folder / f"{name}.{os.getpid()}.{threading.get_ident()}"
    write(part)
    try:
        os.replace(part, folder / name)
    except OSError:  # another process keeps the same one at this moment
        part.unlink(missing_ok=True)


def cache_folder():
    """build/cc_cache of the project; a copy of it inside the project shares it. RS_CACHE names another folder, for tests of the tools."""
    if os.environ.get("RS_CACHE"):
        return Path(os.environ["RS_CACHE"])
    root = Path(__file__).resolve().parent.parent
    if root.name == "b" and root.parent.parent.name == "work":
        root = root.parent.parent.parent
    return root / "build/cc_cache"


whole_files = {}  # what everything() found in this run, and a lock for each
whole_lock = threading.Lock()


def everything(src, cwd, folder, names, flags, run, pre, asm):
    """(exit code, pieces_of() all that the compiler writes for a source, or what is wrong). It runs once for all units of the source:
    the assembly is kept in build/cc_cache/whole under a hash of the source and of every file that it includes."""
    key = direct_key(src, cwd, ("whole", folder, names, flags))
    if not key:
        return 1, "only=: cannot follow what this source includes\n"
    with whole_lock:
        lock, found = whole_files.setdefault((cwd, key), (threading.Lock(), []))
    with lock:
        if found:
            return found[0]
        kept = None if os.environ.get("RS_NOCACHE") else cache_folder() / "whole" / key[:2] / (key + ".s")
        if kept and kept.exists():
            text = kept.read_text(encoding="latin1")
        else:
            code = run([V / folder / "cpp.exe", "-lang-c++", *names, "-P", *INCLUDE_FLAGS, src, pre])
            if not code:
                path = Path(cwd) / pre
                text, restore = original_file(interfaces(path.read_text(encoding="latin1")), (Path(cwd) / src).read_text(encoding="utf-8"))
                path.write_text(text, encoding="latin1", newline="\n")
                code = run([V / folder / "cc1plus.exe", "-quiet", *flags, pre, "-o", asm])
            if code:
                found.append((code, f"{src} does not compile, so nothing of what it makes for all classes is there\n"))
                return found[0]
            text = restore((Path(cwd) / asm).read_text(encoding="latin1"))
            if kept and direct_key(src, cwd, ("whole", folder, names, flags), since=time.perf_counter()) == key:
                keep(kept.parent, kept.name, lambda part: part.write_text(text, encoding="latin1", newline="\n"))
        found.append((0, pieces_of(text)))
        return found[0]


def noted(kind, key):
    """The name of the kept object that is noted for a key, or None. kind: direct (direct_key) or text (hash of the preprocessed source)"""
    try:
        name = (cache_folder() / kind / key[:2] / key).read_text()
    except OSError:
        return None
    return name if kept_object(name).exists() else None


def note(kind, key, name):
    keep(cache_folder() / kind / key[:2], key, lambda part: part.write_text(name))


def kept_object(name):
    return cache_folder() / name[:2] / (name + ".o")


def find_direct(src, cwd, made_with):
    """(direct_key of a source, name of the kept object for it), with None for what there isn't."""
    quick = direct_key(src, cwd, made_with)
    return quick, quick and noted("direct", quick)


class Batch:
    """Sources that one run of the preprocessor does, as soon as the text of the first of them is asked for.

    It includes them one after the other, and takes away every macro after each that the source, its headers or its -D flags define: so each of them starts with
    nothing, as in a run of its own. Sources for which that is not certain (see defined) are left out. If the preprocessor says anything, or if a file
    changes meanwhile, all of them are preprocessed one by one.
    """

    def __init__(self):
        self.lock, self.jobs, self.texts = threading.Lock(), {}, None  # {key in batches: (source, folder, made_with)}, {key: (direct_key, text)}

    def text(self, job, quick):
        """The preprocessed text of one of the sources, or None. quick is its direct_key now: the text must come from exactly these files."""
        with self.lock:
            if self.texts is None:
                try:
                    self.texts = self.run()
                except (Unsure, OSError):
                    self.texts = {}
            before, text = self.texts.pop(job, (None, None))
        return text if before == quick else None

    def run(self):
        wanted, lines = {}, []
        for job, (src, cwd, made_with) in self.jobs.items():
            quick, name = find_direct(src, cwd, made_with)
            if not quick or name:
                continue
            path = os.path.join(cwd, src)
            header, macros = header_hashes(cwd), []
            for quoted, name in includes(path)[1]:
                beside = quoted and os.path.isfile(os.path.join(os.path.dirname(path), name))
                macros.append(headers[cwd][2].get(name) if not beside and header(name) else None)
            macros.append(defined[path])
            given = [re.fullmatch(r"-D(?!__)([A-Za-z_]\w*)(?:=([ -.0-\[\]-~]*))?", flag, re.A) for flag in made_with[1]]
            if None in macros or None in given:
                continue
            lines += [*(f"#define {m[1]} {'1' if m[2] is None else m[2]}" for m in given), f"RS_source_{len(wanted)}", f'#include "{src}"',
                      f"RS_end_{len(wanted)}", *(f"#undef {name}" for name in sorted(set().union(*macros, (m[1] for m in given))))]
            wanted[job] = quick
        if len(wanted) < 2:
            return {}
        r = subprocess.run([str(V / made_with[0] / "cpp.exe"), "-lang-c++", "-P", *INCLUDE_FLAGS], cwd=cwd, input="\n".join([*lines, ""]).encode(), capture_output=True)
        texts = re.findall(rb"(?ms)^RS_source_(\d+)\r?\n(.*?)\r?\nRS_end_\1\r?\n", r.stdout)
        if r.returncode or r.stderr or [int(n) for n, _ in texts] != list(range(len(wanted))):
            return {}
        done = time.perf_counter()
        if any(direct_key(src, cwd, made_with, since=done) != wanted[job] for job, (src, cwd, made_with) in self.jobs.items() if job in wanted):
            return {}
        return {job: (quick, text) for (job, quick), (_, text) in zip(wanted.items(), texts)}


batches = {}  # {job_of() a source: its Batch}


def job_of(src, cwd, made_with):
    """The key of a source in batches."""
    return cwd, src, repr(made_with)


def together(jobs, cwd, threads=12, size=16):
    """Says that this program will call build(..., direct=True) for these [(source, flags)], in this order and in so many threads."""
    cwd, jobs = str(Path(cwd or ".")), [(src, made_with_of(flags)) for src, flags in jobs if re.fullmatch(r"[\w./]+\.cpp", src) and not any(f.startswith(("mwcc=", "only=", "joined")) for f in flags)]
    if os.environ.get("RS_NOCACHE"):
        return
    for start in range(0, len(jobs), threads * size):  # neighbours are in different batches, so that no thread waits for another one's
        some = [Batch() for _ in range(threads)]
        for i, (src, made_with) in enumerate(jobs[start:start + threads * size]):
            job = job_of(src, cwd, made_with)
            some[i % threads].jobs[job] = (src, cwd, made_with)
            batches[job] = some[i % threads]


def made_with_of(flags):
    """What decides about the object besides the files: (compiler, -D flags, other flags, constants=, defines=, static_init=, and only= if there is one)"""
    value = lambda name: next((f[len(name):] for f in flags if f.startswith(name)), None)
    constants, defines, static_init = value("constants="), value("defines="), value("static_init=")
    return (os.environ.get("RS_CC", "prodg_393"), [f for f in flags if f.startswith("-D")],
            [f for f in flags if not f.startswith(("-D", "constants=", "defines=", "static_init=", "only=", "joined", "names=", "pieces="))], constants and int(constants), defines, static_init,
            *([value("only=")] if value("only=") else []), *([("joined", value("joined") or "", value("names=") or "", value("pieces="))] if "joined" in flags or value("joined=") else []))


def build(src, out, flags, cwd=None, direct=False, files=False):
    """Compiles src to out. Returns (exit code, what the compiler said). direct, files: see above."""
    said = []
    version = next((f[5:] for f in flags if f.startswith("mwcc=")), None)
    compiler = f"codewarrior/GC/{version}/mwcceppc.exe" if version else f"{os.environ.get('RS_CC', 'prodg_393')}/{'cc1plus' if src.endswith('.cpp') else 'cc1'}.exe"
    if gone := need.missing(f"tools/vendor/{compiler}", *([] if version else [need.AS])):
        return 1, "\n".join(gone) + "\n"

    def run(cmd):
        r = subprocess.run([str(c) for c in cmd], cwd=cwd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        said.append(r.stdout.decode("latin1"))
        return r.returncode

    def pipe(cmd, data=None, name=""):
        """(exit code, output) of a program that reads its input from a pipe. In what it says, that input gets the name of the file that is not written."""
        r = subprocess.run([str(c) for c in cmd], cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **({"stdin": subprocess.DEVNULL} if data is None else {"input": data}))
        said.append(re.sub(r"(?m)^(?:stdin|\{standard input\})(?=:)", lambda m: name, r.stderr.decode("latin1")))
        return r.returncode, r.stdout

    folder = os.environ.get("RS_CC", "prodg_393")
    cc = V / folder
    cxx = src.endswith(".cpp")
    at = Path(cwd or ".")
    (at / out).parent.mkdir(parents=True, exist_ok=True)
    mw = next((f[5:] for f in flags if f.startswith("mwcc=")), None)
    if mw:
        constants = next((f[10:].split(",") for f in flags if f.startswith("constants=")), None)
        flags = [f for f in flags if not f.startswith(("mwcc=", "constants="))]
        made_with = ("mwcc", mw, MW_FLAGS, flags, constants)
        quick = direct_key(src, str(at), made_with) if direct and not os.environ.get("RS_NOCACHE") else None
        if name := quick and noted("direct", quick):
            shutil.copyfile(kept_object(name), at / out)
            return 0, ""
        code = run([V / f"codewarrior/GC/{mw}/mwcceppc.exe", *MW_FLAGS, *flags, "-c", src, "-o", out])
        if constants and not code:
            said.append(outside_constants(at / out, constants))
            code = int(bool(said[-1]))
        if quick and not code and not "".join(said).strip() and direct_key(src, str(at), made_with, since=time.perf_counter()) == quick:
            name = hashlib.sha256((at / out).read_bytes()).hexdigest()
            keep(kept_object(name).parent, name + ".o", lambda part: shutil.copyfile(at / out, part))
            note("direct", quick, name)
        return code, "".join(said)
    made_with = made_with_of(flags)
    _, names, flags, constants, defines, static_init = made_with[:6]
    joined = made_with[-1] if isinstance(made_with[-1], tuple) else None
    only = made_with[6] if len(made_with) > 6 and not joined else None
    pre, asm = out[:-2] + (".ii" if cxx else ".i"), out[:-2] + ".s"
    fresh = bool(os.environ.get("RS_NOCACHE"))

    quick, name = find_direct(src, str(at), made_with) if direct and not fresh else (None, None)
    batch = quick and batches.pop(job_of(src, str(at), made_with), None)
    if name:
        shutil.copyfile(kept_object(name), at / out)
        return 0, ""  # a compiler that said anything has no note

    def remember(name):
        """Notes which object the source and its files give, if none of them was changed meanwhile."""
        if quick and not "".join(said).strip() and direct_key(src, str(at), made_with, since=time.perf_counter()) == quick:
            note("direct", quick, name)

    def assemble(text, kept):
        """Writes the object of an assembly text, and keeps it."""
        (at / asm).write_text(text, encoding="latin1", newline="\n")
        if code := run([V / "binutils/powerpc-eabi-as.exe", "-mgekko", asm, "-o", out]):
            return code
        if kept and not "".join(said).strip():
            keep(kept.parent, kept.name, lambda part: shutil.copyfile(at / out, part))
        return 0

    if only:
        code, whole = everything(src, str(at), folder, names, flags, run, pre, asm)
        if code:
            return code, "".join(said) + (whole if isinstance(whole, str) else "")
        try:
            text = one_function(whole, only).replace(".L_f*", ".L_f")  # see below
            if static_init:  # the short _GLOBAL_.I. function, which calls the one that has this name in the game
                text = re.sub(r"(?<![\w.$])__static_initialization_and_destruction_0(?![\w.$])", static_init, text)
            if defines:
                text = re.sub(rf"(?<![\w.$]){re.escape(only)}(?![\w.$])", defines, text)
            if constants is not None:
                text = separate_constants(text, constants)
        except SystemExit as problem:
            return 1, "".join(said) + f"{problem}\n"
        key = hashlib.sha256(MYSELF + text.encode("latin1")).hexdigest()
        kept = None if os.environ.get("RS_NOCACHE") else cache_folder() / key[:2] / (key + ".o")
        if kept and kept.exists():
            shutil.copyfile(kept, at / out)
        elif code := assemble(text, kept):
            return code, "".join(said)
        remember(key)
        return 0, "".join(said)

    text = batch and batch.text(job_of(src, str(at), made_with), quick)
    if text is None:
        code, text = pipe([cc / "cpp.exe", *(["-lang-c++"] if cxx else []), *names, "-P", *INCLUDE_FLAGS, src])
        if code:
            return code, "".join(said)
    if files or fresh:
        (at / pre).write_bytes(text)

    if not fresh:
        # without empty lines: a comment in a header leaves one, and with -P (and no -g) lines have no numbers that could reach the object
        lines = b"\n".join(l for l in map(bytes.rstrip, text.split(b"\n")) if l)
        key = hashlib.sha256(repr((folder, Path(src).name, flags, constants, defines, static_init, *([joined] if joined else []))).encode() + MYSELF + lines).hexdigest()
        name = noted("text", key)
        if name:
            shutil.copyfile(kept_object(name), at / out)
            remember(name)
            return 0, "".join(said)

    restore = lambda made: made
    if joined:
        text, restore = original_file(interfaces(text.decode("latin1")), (at / src).read_text(encoding="utf-8"))
        text = text.encode("latin1")
    code, text = pipe([cc / ("cc1plus.exe" if cxx else "cc1.exe"), "-quiet", *flags, "-", "-o", "-"], text, pre)
    if code:
        return code, "".join(said)
    text = restore(text.decode("latin1").replace("\r\n", "\n"))
    try:
        if joined:
            text, wrong, _, _ = joined_file(text, joined[2].split(","), static_init, pieces_from(joined[3]), joined[1] == "=placed", joined[1] == "=part")
            if wrong:
                return 1, "".join(said) + f"{src}: {'; '.join(wrong)}\n"
            cxx, static_init = False, None  # done
        if cxx and "-frtti" in flags:
            text = drop_type_info(text)
        if cxx:
            text = drop_local_tables(text)
        text = text.replace(".L_f*", ".L_f")  # NAMED() on a constructor: GCC writes the * that marks such a name into a label
        if defines:
            text = name_destructor(text, defines)
        if static_init:
            text = name_static_init(text, static_init)
        if constants is not None:
            text = separate_constants(text, constants)
    except SystemExit as problem:  # build() also runs inside other tools
        return 1, "".join(said) + f"{problem}\n"
    text = text.replace('\t.file\t"stdin"\n', f'\t.file\t"{Path(src).stem}{Path(pre).suffix}"\n', 1).encode("latin1")
    if fresh:
        (at / asm).write_bytes(text)
    name = hashlib.sha256(b"powerpc-eabi-as -mgekko\n" + text).hexdigest()
    if not fresh and kept_object(name).exists():
        shutil.copyfile(kept_object(name), at / out)
    else:
        code, _ = pipe([V / "binutils/powerpc-eabi-as.exe", "-mgekko", "-o", out], text, asm)
        if code:
            return code, "".join(said)
        if not fresh and not "".join(said).strip():
            keep(kept_object(name).parent, name + ".o", lambda part: shutil.copyfile(at / out, part))
    if not fresh and not "".join(said).strip():
        note("text", key, name)
        remember(name)
    return 0, "".join(said)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    need.files(sys.argv[1])
    src, out, *flags = sys.argv[1:]
    code, text = build(src, out, flags, files=True)
    if text:
        sys.stderr.write(text)
    sys.exit(code)


if __name__ == "__main__":
    main()
