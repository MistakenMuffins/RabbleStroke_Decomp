#!/usr/bin/env python3
"""Split main.dol and vm.dol into assembly and write build.ninja.

  python tools/split.py          then tools\\vendor\\ninja\\ninja builds both programs and compares them with the game

Run it again after a change in symbols/ or config/GLRE64/units.txt, and for a source that is new or gone.

Code goes to asm/<program>/text_<address>.s, cut at function boundaries; data sections are
copied as they are. Ranges listed in config/GLRE64/units.txt are left out and built from
source instead; a source in src/game/asm or src/asm is assembly already in the original, and only goes through
the assembler. Every instruction the assembler would encode differently stays a raw .4byte.

Some sources are left out of the public repository: config/GLRE64/left_out.txt. Where one of them is missing, its functions come from
the retail file, like everything else that has no source. Any other source that is missing is an error.

What stays the same is not made again: the assembly of a piece is kept in build/cc_cache/split, and tools/cc_all.py compiles all sources in one step.
"""
import bisect
import hashlib
import json
import re
import struct
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import time
from pathlib import Path

import asm_unit
import left_out
import joined
import need
import rtti
from cc import cache_folder, keep
from diff import has_destructor
from dol import PACKED_ADDR, Dol

ROOT = Path(__file__).resolve().parent.parent
CFG = ROOT / "config/GLRE64"
OBJDUMP, AS = ROOT / need.OBJDUMP, ROOT / need.AS
ASFLAGS = "-mgekko -mregnames"
CHUNK = 0x10000
BLR, RFI = 0x4E800020, 0x4C000064
SDA_BASE = 0x800A88A0  # r13 in both programs


def branch_target(addr, word):
    op = word >> 26
    if op == 18:
        t = word & 0x03FFFFFC
        t -= (t & 0x02000000) << 1
    elif op == 16:
        t = word & 0xFFFC
        t -= (t & 0x8000) << 1
    else:
        return None
    return (t if word & 2 else addr + t) & 0xFFFFFFFF


def load_names(file="functions.txt"):
    names, used = {}, Counter()
    for line in (ROOT / "symbols" / file).read_text(encoding="utf-8").splitlines():
        if line and line[0] != "#":
            addr, name = line.split()[:2]
            name = re.sub(r"\W", "_", name.rstrip("?").replace("::", "__"))
            names[int(addr, 16)] = name
            used[name] += 1
    # a name used twice gets its address added
    return {a: n if used[n] == 1 else f"{n}_{a:08X}" for a, n in names.items()}


def load_units():
    units = []
    for line in (CFG / "units.txt").read_text().splitlines():
        if line.strip() and line[0] != "#":
            start, end, src, *flags = line.split()
            if joined.is_joined(flags):  # a whole file of the original: see joined.py
                place, flags = joined.places(flags)
                units.append((int(start, 16), int(end, 16), src, " ".join(flags), place))
                continue
            place = {k: [int(a, 16) for a in v.split(",")] for k, v in (f.split("=") for f in flags if re.match(r"(rodata|data|bss|sbss|sdata2?)=", f))}
            flags = " ".join(f for f in flags if not re.match(r"(rodata|data|bss|sbss|sdata2?)=", f))
            library = "mwcc=" in flags  # each constant of a function has its own address there, as the functions of a file share them
            if any(len(v) > 1 for k, v in place.items() if k != "rodata" and not (library and k == "sdata2")):
                sys.exit(f"units.txt: only rodata can have several addresses, and sdata2 with mwcc=: {line}")
            if len(place.get("rodata", ())) > 1:
                flags += f" constants={len(place['rodata'])}"
            if src.endswith(".s") and (flags or place or not asm_unit.is_asm(src)):
                sys.exit(f"units.txt: assembly stands in src/game/asm (the game) or src/asm (libraries) and has neither flags nor data of its own: {line}")
            units.append((int(start, 16), int(end, 16), src, flags, place))
    return sorted(units)


def find_functions(text, calls):
    """Function starts: call targets, plus code that follows the end of the previous function."""
    starts = set()
    for base, words in text:
        end = base + 4 * len(words)
        starts.add(base)
        furthest, fresh = 0, False
        for i, w in enumerate(words):
            a = base + 4 * i
            if a in calls or (fresh and w):
                starts.add(a)
                furthest, fresh = a, False
            t = branch_target(a, w)
            if t is not None and not w & 1 and a < t < end:
                furthest = max(furthest, t)
            if w in (BLR, RFI) and a >= furthest:
                fresh = True
    return starts


def s16(w):
    return (w & 0x7FFF) - (w & 0x8000)


def find_data_refs(text, funcs, label, is_data):
    """Addresses built with lis + addi/load/store, and r13 small data.

    Returns {instruction address: (target, "ha" | "l" | "sda")}. Only pairs inside one run of
    code without labels count, so some are missed; a wrong pair cannot change the bytes.
    """
    refs = {}
    for base, words in text:
        hi = {}
        for i, w in enumerate(words):
            a = base + 4 * i
            if a in label:
                hi = {}
            op, rd, ra = w >> 26, w >> 21 & 31, w >> 16 & 31
            if (op == 14 or 32 <= op <= 55) and ra:
                if ra == 13:
                    t = SDA_BASE + s16(w)
                    if is_data(t):
                        refs[a] = (t, "sda")
                elif ra in hi:
                    val, at = hi[ra]
                    t = (val + s16(w)) & 0xFFFFFFFF
                    if is_data(t) or t in funcs:
                        refs[a] = (t, "l")
                        refs.setdefault(at, (t, "ha"))
            if op == 15 and ra == 0:
                hi[rd] = ((w & 0xFFFF) << 16, a)
                continue
            if op == 18 and w & 1 or op in (16, 19) and w & 1:
                for r in [r for r in hi if r < 13]:
                    del hi[r]
            elif op in (7, 8, 12, 13, 14, 15, 32, 34, 40, 42):
                hi.pop(rd, None)
            elif op in (20, 21, 23) or 24 <= op <= 29:
                hi.pop(ra, None)
            elif op == 46:
                hi = {r: v for r, v in hi.items() if r < rd}
            elif op == 31 or op in (33, 35, 41, 43):
                hi.pop(rd, None)
                hi.pop(ra, None)
            elif op in (37, 39, 45, 49, 51, 53, 55):
                hi.pop(ra, None)
    return refs


def disassemble(name, addr, raw, tmp):
    path = tmp / f"{name}_{addr:08X}.bin"
    path.write_bytes(raw)
    out = subprocess.run([OBJDUMP, "-D", "-b", "binary", "-m", "powerpc:750", "-M", "gekko", "-EB",
                          "-z", f"--adjust-vma={addr:#x}", path], capture_output=True, text=True, check=True).stdout
    res = {}
    for line in out.splitlines():
        p = line.split("\t")
        if len(p) >= 3 and p[0].endswith(":"):
            res[int(p[0][:-1], 16)] = " ".join(p[2:]).split("#")[0].strip()
    return res


def object_text(path):
    d = path.read_bytes()
    sh, = struct.unpack(">I", d[32:36])
    n, x = struct.unpack(">2H", d[48:52])
    secs = [struct.unpack(">10I", d[sh + 40 * i:sh + 40 * i + 40]) for i in range(n)]
    for s in secs:
        o = secs[x][4] + s[0]
        if d[o:d.index(0, o)] == b".text":
            return d[s[4]:s[4] + s[5]]
    return b""


def main():
    names, units = load_names(), load_units()
    versions = {flag[5:] for u in units if (ROOT / u[2]).is_file() for flag in u[3].split() if flag.startswith("mwcc=")}
    need.files(*need.GAME, need.AS, need.LD, need.OBJDUMP, "tools/vendor/ninja/ninja.exe", "tools/vendor/prodg_393/cpp.exe", "tools/vendor/prodg_393/cc1plus.exe",
               *(f"tools/vendor/codewarrior/GC/{version}/mwcceppc.exe" for version in sorted(versions)))
    missing = [u for u in units if not (ROOT / u[2]).is_file()]
    if wrong := sorted({u[2] for u in missing if not left_out.is_out(u[2])}):
        sys.exit(f"config/GLRE64/units.txt names source files that are not there, {len(wrong)} in all: {', '.join(wrong[:10])}")
    private = [u[:2] for u in units if left_out.is_out(u[2])]  # also where the sources are there: tools/progress.py shows them apart
    borders = {x for u in units for x in u[:2]}
    units = [u for u in units if u not in missing]
    dols = {n: Dol((ROOT / f"orig/GLRE64/{n}.dol").read_bytes()) for n in ("main", "vm")}
    text = {n: [(a, struct.unpack(f">{s // 4}I", d.data[o:o + s])) for i, o, a, s in d.sections if i < 7]
            for n, d in dols.items()}
    ranges = [(b, b + 4 * len(w)) for t in text.values() for b, w in t]
    calls, jumps = set(), set()
    for t in text.values():
        for base, words in t:
            for i, w in enumerate(words):
                tgt = branch_target(base + 4 * i, w)
                if tgt is not None and any(b <= tgt < e for b, e in ranges):
                    (calls if w & 1 and w >> 26 == 18 else jumps).add(tgt)
    calls |= set(names) | borders
    funcs = find_functions([s for t in text.values() for s in t], calls)
    # the branches of a jump table that end with a return look like functions: a unit of the library is one function
    funcs -= {a for u in units if "mwcc=" in u[3] for a in range(u[0] + 4, u[1], 4) if a in funcs and a not in calls}
    label = {a: names.get(a, f"fn_{a:08X}") for a in funcs}
    for a in jumps - funcs:
        label[a] = f"lbl_{a:08X}"

    data = [(a, a + n) for d in dols.values() for i, _, a, n in d.sections if i >= 7 and a != PACKED_ADDR]
    data += [(d.bss, d.bss + d.bss_size) for d in dols.values()]
    refs = {}
    for t in text.values():
        refs |= find_data_refs(t, funcs, label, lambda x: any(b <= x < e for b, e in data))
    data_names = load_names("data.txt")
    data_label = {t: data_names.get(t, f"lbl_{t:08X}") for t in {t for t, _ in refs.values()} | set(data_names) if t not in label}
    label |= data_label

    tmp = ROOT / "build/split"
    tmp.mkdir(parents=True, exist_ok=True)
    jobs, pieces = [], []
    for prog, t in text.items():
        (ROOT / "asm" / prog).mkdir(parents=True, exist_ok=True)
        for base, words in t:
            end, a = base + 4 * len(words), base
            fs = sorted(f for f in funcs if base <= f < end)
            here = {u[0]: u for u in reversed(units) if base <= u[0] < end}
            starts = sorted(here)
            while a < end:
                u = here.get(a)
                if u:
                    pieces.append((prog, a, u[1], "src", u))
                    a = u[1]
                    continue
                k = bisect.bisect_right(starts, a)
                stop = starts[k] if k < len(starts) else end
                k = bisect.bisect_left(fs, a + CHUNK)
                stop = min(stop, fs[k] if k < len(fs) else end)
                raw = struct.pack(f">{(stop - a) // 4}I", *words[(a - base) // 4:(stop - base) // 4])
                jobs.append((prog, a, raw))
                pieces.append((prog, a, stop, "asm", f"asm/{prog}/text_{a:08X}.s"))
                a = stop
        wanted = {f"text_{a:08X}.s" for p, a, _ in jobs if p == prog}
        for old in (ROOT / "asm" / prog).glob("*"):
            if old.name not in wanted:
                delete(old)
    this_file = Path(__file__).read_bytes()

    def emit(job):
        """Writes the assembly of a piece. It is kept in build/cc_cache/split under a hash of all that it is made from: its words, the names in
        it and those that it refers to, and this file. A file that stays the same is not written again, so ninja does not assemble it again."""
        prog, addr, raw = job
        out = ROOT / f"asm/{prog}/text_{addr:08X}.s"
        names = []
        for a, (w,) in zip(range(addr, addr + len(raw), 4), struct.iter_unpack(">I", raw)):
            tgt = branch_target(a, w)
            if a in label or tgt is not None or a in refs:
                names.append((a, a in funcs, label.get(a), label.get(tgt), refs[a][1] if a in refs else None, label[refs[a][0]] if a in refs else None))
        key = hashlib.sha256(this_file + raw + repr((prog, addr, names)).encode()).hexdigest()
        kept = cache_folder() / "split" / key[:2] / key
        try:
            count, text = kept.read_bytes().split(b"\n", 1)
        except OSError:  # not made yet, or another copy of the project is putting it there right now
            count, text = b"%d" % emit_new(job), out.read_bytes()
            keep(kept.parent, kept.name, lambda part: part.write_bytes(count + b"\n" + text))
        if not out.exists() or out.read_bytes() != text:
            out.write_bytes(text)
        return int(count)

    def emit_new(job):
        prog, addr, raw = job
        dis = disassemble(prog, addr, raw, tmp)
        words = struct.unpack(f">{len(raw) // 4}I", raw)
        # binutils drops the prediction hint on backward conditional branches
        lines, bad = [], {i for i, w in enumerate(words) if w >> 26 == 16 and w & 0x00200000 and w & 0x8000}
        out = ROOT / f"asm/{prog}/text_{addr:08X}.s"
        for attempt in range(6):
            lines = ['.section .text, "ax"', ""]
            where = {}
            for i, w in enumerate(words):
                a = addr + 4 * i
                if a in funcs:
                    lines += ["", f".global {label[a]}", f".type {label[a]}, @function", f"{label[a]}:"]
                elif a in label:
                    lines += [f".global {label[a]}", f"{label[a]}:"]
                ins = dis.get(a, "")
                tgt = branch_target(a, w)
                if i in bad or not ins or ins.startswith("."):
                    ins = f".4byte 0x{w:08X}"
                elif tgt is not None:
                    ins = re.sub(r"0x[0-9a-f]+$", label.get(tgt, f"0x{tgt:08X}"), ins)
                    if tgt not in label:
                        ins = f".4byte 0x{w:08X}"
                elif a in refs:
                    t, kind = refs[a]
                    if kind == "sda":
                        ins += f"  # {label[t]}"
                    elif kind == "ha":
                        ins = re.sub(r"-?\d+$", f"{label[t]}@ha", ins)
                    else:
                        ins = re.sub(r"-?\d+(\(r\d+\))?$", lambda m: f"{label[t]}@l{m[1] or ''}", ins)
                lines.append(f"/* {a:08X} {w:08X} */ {ins}")
                where[len(lines)] = i
            out.write_text("\n".join(lines) + "\n", newline="\n")
            obj = tmp / f"{prog}_{addr:08X}.o"
            r = subprocess.run([AS, *ASFLAGS.split(), out, "-o", obj], capture_output=True, text=True)
            if r.returncode:
                new = {where[int(m)] for m in re.findall(r"\.s:(\d+): Error", r.stderr) if int(m) in where}
            else:
                got = object_text(obj)
                got = struct.unpack(f">{len(got) // 4}I", got)
                if len(got) != len(words):
                    raise RuntimeError(f"{out}: size differs")
                # branches and named addresses are filled in by the linker; the final build checks them
                new = {i for i, (x, y) in enumerate(zip(got, words))
                       if x != y and branch_target(addr + 4 * i, y) is None and (addr + 4 * i not in refs or x >> 16 != y >> 16)}
            if not new:
                return len(bad)
            bad |= new
        raise RuntimeError(f"{out}: cannot be reassembled\n{r.stderr[:500]}")

    with ThreadPoolExecutor(6) as ex:
        raws = sum(ex.map(emit, jobs))

    write_ninja(pieces, label, text, units, {a: label[a] for a in funcs})
    table, begins = [], sorted(units, key=lambda u: u[0])
    at = [u[0] for u in begins]

    def source(x):
        k = bisect.bisect_right(at, x) - 1
        return begins[k][2] if k >= 0 and x < begins[k][1] else None

    for prog, t in text.items():
        for b, w in t:
            fs = sorted(f for f in funcs if b <= f < b + 4 * len(w)) + [b + 4 * len(w)]
            table += [{"program": prog, "address": x, "size": y - x, "name": label[x],
                       "source": source(x), **({"left_out": True} if any(a <= x < e for a, e in private) else {})} for x, y in zip(fs, fs[1:])]
    (ROOT / "build/functions.json").write_text(json.dumps(table), newline="\n")
    kinds = Counter(k for _, k in refs.values())
    print(f"named addresses: {kinds['l']} full, {kinds['sda']} small data, {len(data_label)} data labels")
    for prog, t in text.items():
        n = sum(b <= f < b + 4 * len(w) for f in funcs for b, w in t)
        print(f"{prog}: {n} functions, {sum(4 * len(w) for _, w in t):#x} bytes of code")
    done = sum(e - a for a, e, *_ in units)
    begin = sorted(funcs)
    inside = [bisect.bisect_left(begin, u[1]) - bisect.bisect_left(begin, u[0]) if joined.is_joined(u[3]) else 1 for u in units]
    print(f"built from source: {sum(inside)} functions, {done} bytes")
    print(f"{len(funcs)} functions, {len(jobs)} assembly files, {len({u[2] for u in units})} source files, {raws} instructions kept raw")
    if missing:
        gone = [f for f in table if any(a <= f["address"] < e for a, e, *_ in missing)]
        print(f"left out: {len(gone)} functions, {sum(f['size'] for f in gone)} bytes come from your retail file; {left_out.LIST.relative_to(ROOT).as_posix()} says why")


def delete(path):
    """Deletes a file. Another program may be reading it: then try again, for 10 seconds."""
    for i in range(100):
        try:
            return path.unlink()
        except PermissionError:
            if i == 99:
                raise
            time.sleep(0.1)


def write_ninja(pieces, label, text, units, functions):
    made = rtti.symbols()
    destructors = {src for src in {u[2] for u in units} if src.endswith(".cpp") and has_destructor(src)}
    named = lambda u: u[2] in destructors or " only=" in f" {u[3]}"  # the compiler's name for the function is not the one in symbols/
    v = "tools\\vendor"
    headers = "".join(f" {h.relative_to(ROOT).as_posix()}" for h in sorted(h for folder in ("include", "src") for h in (ROOT / folder).rglob("*.h")))
    n = [f"as = {v}\\binutils\\powerpc-eabi-as.exe", f"ld = {v}\\binutils\\powerpc-eabi-ld.exe",
         f"python = {Path(sys.executable).as_posix()}",
         "rule as", f"  command = $as {ASFLAGS} $in -o $out", "  description = AS $in",
         "rule cc", "  command = $python tools/cc_all.py $in", "  description = CC all sources that changed", "  restat = 1",
         "rule ld", "  command = $ld --no-check-sections -T $script -o $out @$out.rsp", "  rspfile = $out.rsp", "  rspfile_content = $in",
         "  description = LD $out",
         "rule dol", "  command = $python tools/mkdol.py $in $out", "  description = DOL $out", ""]
    compiled = []  # object, source, flags: one step for all, see tools/cc_all.py
    for prog in text:
        objs, body = [], []
        for p, a, _, kind, info in pieces:
            if p != prog:
                continue
            if kind == "asm":
                o = f"build/obj/{prog}/text_{a:08X}.o"
                n.append(f"build {o}: as {info}")
            elif info[2].endswith(".s"):  # hand-written assembly: tools/asm_unit.py checks these
                o = f"build/obj/{info[2]}_{info[0]:08X}.o"
                n.append(f"build {o}: as {info[2]}")
            else:
                o = f"build/obj/{info[2]}_{info[0]:08X}.o"
                shared = info[4].get("sdata2", ()) if "mwcc=" in info[3] else ()  # see constants= in tools/cc.py
                if joined.is_joined(info[3]):
                    compiled.append((o, info[2], f"{info[3]} {joined.names(a, info[1], functions, made)}"))
                    objs.append(o)
                    body.append((a, o))
                    continue
                compiled.append((o, info[2], info[3] + f" defines={label[a]}" * named(info)
                                 + (" constants=" + ",".join(label[x] for x in shared) if shared else "")))
            objs.append(o)
            body.append((a, o))
        script = ["SECTIONS", "{"]
        for k, (base, words) in enumerate(text[prog]):
            end = base + 4 * len(words)
            script.append(f"  .text{k} {base:#x} : SUBALIGN(4)\n  {{")
            for a, o in body:
                if base <= a < end:
                    script += [f"    ASSERT(ABSOLUTE(.) == {a:#x}, \"{o} is misplaced\");", f"    {o}(.text)"]
            script.append(f"    ASSERT(ABSOLUTE(.) == {end:#x}, \"text ends in the wrong place\");\n  }}")
        for k, (_, _, _, kind, info) in enumerate(p for p in pieces if p[0] == prog):
            for sec, at in (info[4].items() if kind == "src" else ()):
                if sec in ("sbss", "sdata", "sdata2"):
                    continue  # below, with the small data names
                for i, a in enumerate(at):  # several: each constant is in a section of its own, see tools/cc.py
                    out_name, name = (f"{sec}_{k}_{i}", f"{sec}.{i}") if len(at) > 1 or joined.is_joined(info[3]) else (f"{sec}_{k}", sec)
                    # GCC doesn't align a table of bytes: it can start at any address, such as right after a text
                    script.append(f"  .{out_name} {a:#x} {'(NOLOAD) ' if sec == 'bss' else ''}: SUBALIGN({1 if a % 4 else 4}) {{ build/obj/{info[2]}_{info[0]:08X}.o(.{name}) }}")
        # names r13 reaches sit in a section: small-data relocations refuse absolute symbols
        sda = SDA_BASE - 0x8000
        small = {a: n for a, n in label.items() if sda <= a < sda + 0x10000}
        script.append(f"  .sbss {sda:#x} (NOLOAD) :\n  {{")
        script += [f"    {n} = . + {a - sda:#x};" for a, n in sorted(small.items())]
        script += [f'    "{s}" = . + {a - sda:#x};' for s, a in sorted(rtti.symbols().items()) if s.startswith("__ti") and sda <= a < sda + 0x10000]
        # sdata and sdata2 only get their address here: nothing in the build compares its bytes with retail
        script += [f"    . = {at - sda:#x}; build/obj/{src}_{start:08X}.o(.{sec})"
                   for at, sec, start, src in sorted((at, f"{x}.{i}" if joined.is_joined(u[3]) else x, u[0], u[2]) for u in units for x in ("sbss", "sdata", "sdata2") if x in u[4]
                                                    and not (x == "sdata2" and "mwcc=" in u[3]) for i, at in enumerate(u[4][x]))
                   if any(b <= start < b + 4 * len(w) for b, w in text[prog])]
        script.append("    . = 0x10000;\n  }\n  /DISCARD/ : { *(*) }\n}")
        script.append(f"_SDA_BASE_ = {SDA_BASE:#x};")
        for a, name in sorted(label.items()):
            if a not in small and not any(b <= a < b + 4 * len(w) for b, w in text[prog]):
                script.append(f"{name} = {a:#x};")
        # the game has the names of its own classes, with their type information for dynamic_cast: see rtti.py
        inside = lambda a: any(b <= a < b + 4 * len(w) for b, w in text[prog])
        script += [f'"{s}" = {label[a] if inside(a) else hex(a)};' for s, a in sorted(rtti.symbols().items())
                   if s.startswith("_vt.") or s.startswith("__ti") and not sda <= a < sda + 0x10000 or a in label and not s.startswith("__ti")]  # a in label:
        # also one in main.dol that vm.dol calls (the DivX library)
        path = ROOT / f"build/{prog}.ld"
        path.write_text("\n".join(script) + "\n", newline="\n")
        n += [f"build build/{prog}.elf: ld {' '.join(objs)} | build/{prog}.ld", f"  script = build/{prog}.ld"]
    todo = "".join(f"{src} {o} {flags}\n" for o, src, flags in compiled).encode()
    path = ROOT / "build/objects.txt"
    if not path.exists() or path.read_bytes() != todo:
        path.write_bytes(todo)
    if compiled:
        n.append(f"build {' '.join(o for o, _, _ in compiled)}: cc build/objects.txt | tools/cc.py tools/cc_all.py{headers} {' '.join(sorted({src for _, src, _ in compiled}))}")
    n += ["build build/GLRE64/vm.dol: dol orig/GLRE64/vm.dol build/vm.elf | tools/mkdol.py tools/dol.py",
          "build build/GLRE64/main.dol: dol orig/GLRE64/main.dol build/main.elf build/GLRE64/vm.dol | tools/mkdol.py tools/dol.py", ""]
    (ROOT / "build.ninja").write_text("\n".join(n), newline="\n")


if __name__ == "__main__":
    main()
