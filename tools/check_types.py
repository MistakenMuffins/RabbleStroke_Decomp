"""Checks two rules of CLAUDE.md in the sources: typed members instead of fixed offsets, and every type declared once.

  python tools/check_types.py                lists what breaks them. Exit code 1 if anything does
  python tools/check_types.py <source> ...   only what these files break; @<file>: the sources are in that file. src/game/<name>.cpp finds a source in its folder

It needs neither the game nor the compilers.
"""
import collections
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves this folder out
import left_out
from need import located

ROOT = Path(__file__).resolve().parent.parent
# a cast to a pointer that is then moved or indexed, or a number used as an address. Only 0xE0000000 is allowed, the processor's locked
# cache: that is where the hardware puts it, not an offset. Moving or indexing from it is still found.
OFFSET = re.compile(r"\([\w\s]+\*+\s*\)\s*(\(?&?[\w.>-]+\s*\+|\([^()]*\+|0x(?![eE]0000000\b))|\(\([\w\s]+\*+\s*\)[^()]*\)\s*(\[|\+)|offsetof")

# a register of the console as a number (also as a physical address, from 0x0C000000), a variable that is declared at an address (CodeWarrior's notation), or a
# number that a macro of console_memory.h turns into an address. Only these lines are allowed. The files that are left out of the public repository are not looked at.
HARDWARE = re.compile(r"\b0x[cC0][cC]00[0-9A-Fa-f]{4}\b|\bextern\b[^;(]*[\w\]]\s*:\s*\w+\s*;|\bOSPhysicalTo(?:Unc|C)ached\(\s*\d")
ALLOWED = {
    # Distances that the game's data gives, and records of different lengths that stand one behind the other: no number in the source says where
    "src/game/audio/voice_stream.h": ("const VoiceText *RS_getText(unsigned int distance) const { return (const VoiceText *)(distance + (unsigned int)this); }",),
    "src/game/level_data/level_data.h": ("const void *RS_getAddress(int distance) { return (const void *)(distance + (int)this); }",),
    "src/game/models/model.h": (
        "const ModelVolume *RS_getAfterBox() const { return (const ModelVolume *)(&box + 1); }",
        "const ModelVolume *RS_getAfterSphere() const { return (const ModelVolume *)(&sphere + 1); }",
    ),
    "src/game/scripts/script.h": (
        "ScriptBlock *RS_getNext() { return &((ScriptBlock *)&((ScriptItem *)this)[size])[1]; }",
        "return (const char *)(number + (int)command) + end;",
    ),
    "include/console_memory.h": ("#define OS_BUS_CLOCK (((BootMemory *)OSPhysicalToCached(0))->bus_clock)",),
    # Factor 5's loader: these functions may do it, one by one
    "src/game/graphics/gx_FrameBufferVisibility.cpp": ("#define DEPTH_BUFFER ((const volatile unsigned int *)0xc8400000)",),
    "src/game/system/gsysMalloc.cpp": ("#define SAVE_REGION ((char *)OSPhysicalToCached(0x01100000))",),
    "src/game/system/aram_slots.h": (
        "#define VM_INTERRUPT_MASK (*(volatile unsigned int *)OSPhysicalToUncached(0x0C003004))",
        "#define VM_DSP_CONTROL (*(volatile unsigned short *)OSPhysicalToUncached(0x0C00500A))",
    ),
}


def code_of(path):
    text = path.read_text(encoding="utf-8")
    return re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: "\n" * m[0].count("\n"), text, flags=re.S)


SCOPE = re.compile(r"^[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif)\b|\b(?:struct|class|union|enum)\s+([\w:]+(?:<[^;{}()]*?>)?)\s*(?::(?!:)[^;={()]*)?\{|[{}]"
                   r"|^typedef\b(?!\s+struct\s+(\w+)\s+\3;)[^;{]*?(\w+)(?:\s*__attribute__.*?)?;", re.M)


def declarations(code):
    """[(name of a type with the classes around it, the arms of #if that it stands in)] of a source"""
    found, around, arms, count = [], [], [], 0
    for m in SCOPE.finditer(re.sub(r'"(?:\\.|[^"\\\n])*"', '""', code)):
        if m[1] and m[1].startswith("if"):
            count += 1
            arms.append((count, 0))
        elif m[1] == "endif":
            arms and arms.pop()
        elif m[1] and arms:
            arms[-1] = arms[-1][0], arms[-1][1] + 1
        elif m[0] == "}":
            around and around.pop()
        elif m[0] == "{":
            around.append("")  # a function or a namespace: the same type in two of them is declared twice
        elif not m[1]:
            found.append(("::".join([*filter(None, around), m[2] or m[4]]), dict(arms)))
            if m[2]:
                around.append(m[2])
    return found


def both(one, other):
    """Whether two declarations can count at the same time: not if they stand in different arms of the same #if"""
    return all(other.get(number, arm) == arm for number, arm in one.items())


def main():
    files = sorted(p for d in ("src", "include", "nonmatching") for p in (ROOT / d).rglob("*") if p.suffix in (".c", ".cpp", ".h"))
    declared, offsets = collections.defaultdict(list), collections.defaultdict(list)
    for path in files:
        name = path.relative_to(ROOT).as_posix()
        if left_out.is_out(name):
            continue
        code = code_of(path)
        for name_of_type, arms in declarations(code):
            declared[name_of_type].append((name, arms))
        for n, line in enumerate(code.split("\n"), 1):
            if (OFFSET.search(line) or HARDWARE.search(line)) and line.strip() not in ALLOWED.get(name, ()):
                offsets[name].append((n, line.strip()))
    repeated = {t: [name for name, _ in v] for t, v in declared.items()
                if any(a[0] != b[0] or both(a[1], b[1]) for i, a in enumerate(v) for b in v[:i])}
    if len(sys.argv) > 1:
        sources = Path(sys.argv[1][1:]).read_text(encoding="utf-8").split() if sys.argv[1].startswith("@") else sys.argv[1:]
        broken = False
        for me in dict.fromkeys(map(located, sources)):
            for t, v in sorted(repeated.items()):
                if me in v:
                    print(f"{me}: {t} is also declared in {', '.join(sorted(set(v) - {me})) or 'this file'}")
            for n, line in offsets[me]:
                print(f"{me}:{n}: fixed offset: {line}")
            broken |= bool(offsets[me] or any(me in v for v in repeated.values()))
        sys.exit(broken)
    for t, v in sorted(repeated.items(), key=lambda x: -len(x[1])):
        print(f"{t}: declared {len(v)} times, in {', '.join(sorted(set(v)))}")
    for name, lines in offsets.items():
        for n, line in lines:
            print(f"{name}:{n}: fixed offset: {line}")
    bad = {f for v in repeated.values() for f in v} | {f for f, v in offsets.items() if v}
    units = [x.split() for x in (ROOT / "config/GLRE64/units.txt").read_text().splitlines() if x and x[0] != "#"]
    units = [u for u in units if (ROOT / u[2]).is_file()]  # without those of left_out.txt, where they are missing
    for label, keep in (("keep to the rules", lambda s: s not in bad), ("break them", lambda s: s in bad)):
        group = [u for u in units if keep(u[2])]
        print(f"{label}: {len(group)} units, {sum(int(u[1], 16) - int(u[0], 16) for u in group)} bytes, {len({u[2] for u in group})} files")
    sys.exit(bool(repeated or any(offsets.values())))


if __name__ == "__main__":
    main()
