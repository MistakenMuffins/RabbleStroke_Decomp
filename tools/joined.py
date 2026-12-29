"""Lines of units.txt for a whole file of the original: one source with many functions, marked joined (or joined=placed, if the compiler puts a function elsewhere than
the program has it, or joined=part, if another source stands in the middle of the file: then each part has a line). For split.py and diff.py; tools/cc.py makes the object, see joined_file() there.

  <start> <end> <source> rodata=<address>[:<n>],... [bss=...] [sbss=...] [data=...] <compiler flags> joined[=placed|=part] [static_init=<name>]

An address with :<n> is that of n neighbours: constants (or variables) that stand one behind the other. They are in the compiler's order. Data that is global gets its address from symbols/.
"""
import functools
import json
import re

PLACES = re.compile(r"(rodata|data|bss|sbss|sdata2?)=")


def is_joined(flags):
    return any(f == "joined" or f.startswith("joined=") for f in (flags.split() if isinstance(flags, str) else flags))


def places(flags):
    """({section: [address, ...]}, the flags for cc.py) for the flags of a line, without names="""
    at, counts, rest = {}, [], []
    for flag in flags:
        if not PLACES.match(flag):
            rest.append(flag)
            continue
        section, value = flag.split("=")
        parts = [part.partition(":") for part in value.split(",")]
        at[section] = [int(address, 16) for address, _, _ in parts]
        counts.append(f"{section}:{'.'.join(n or '1' for _, _, n in parts)}")
    return at, rest + [f"pieces={','.join(counts)}"]


def names(start, end, label, symbols):
    """The names= flag. label: {address: name} of the functions, symbols: rtti.symbols()"""
    made = {}
    for name, address in symbols.items():
        if name.startswith(("_._", "__tf")) and start <= address < end:
            made.setdefault(address, name)
    return "names=" + ",".join(label[a] + (f"={made[a]}" if a in made and made[a] != label[a] else "") for a in sorted(label) if start <= a < end)


@functools.lru_cache(None)
def lines(root):
    """[(start, end, source, flags)] of units.txt"""
    split = [line.split() for line in (root / "config/GLRE64/units.txt").read_text(encoding="utf-8").splitlines() if line.strip() and line[0] != "#"]
    return [(int(start, 16), int(end, 16), source, flags) for start, end, source, *flags in split]


@functools.lru_cache(None)
def labels(root):
    """{address: name} of all functions"""
    return {f["address"]: f["name"] for f in json.loads((root / "build/functions.json").read_text())}


def flags_of_unit(root, source, address):
    """The flags for cc.py of the line that this function stands in, or None: the source has no such line"""
    for start, end, name, flags in lines(root):
        if name == source and start <= address < end:
            if not is_joined(flags):
                return [flag for flag in flags if not PLACES.match(flag)]
            import rtti  # not above: it reads the game, and split.py has to say first what is missing
            return places(flags)[1] + [names(start, end, labels(root), rtti.symbols())]
    return None
