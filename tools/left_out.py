#!/usr/bin/env python3
"""Stops a commit that has a file in it which is left out of the public repository (config/GLRE64/left_out.txt), or its text.

  python tools/left_out.py             looks at everything that git would publish now: what is in the index
  python tools/left_out.py --new       the same, and the new files that .gitignore does not hide (what "git add -A" would take)
  python tools/left_out.py <file> ...  looks at these files

It finds: a file with one of the names, in any folder and also in capitals; a source that has one of their functions in it; a line of units.txt that builds one of
their functions from another source; and, where the files themselves are there, any file with a run of words that stands in one of them, comments included.
It does not find text that was taken over with other names for its variables.
Exit code 1 if there is anything. As a hook of git, .git/hooks/pre-commit:

  #!/bin/sh
  exec python tools/left_out.py
"""
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIST = ROOT / "config/GLRE64/left_out.txt"
UNITS = "config/GLRE64/units.txt"
CODE = 18  # so many words and signs of code in a row, the same: more than what two sources have in common by chance
TEXT = 40  # the same with the comments, which have phrases that stand in many sources of this project
WORD = re.compile(rb"[A-Za-z_]\w*|\d[\w.]*|[^\s\w]")


def lines():
    return [line.split() for line in LIST.read_text(encoding="utf-8").splitlines() if line.strip() and line[0] != "#"]


def entries():
    return {line[0] for line in lines()}


def successors():
    """{public header: the left-out ones whose declarations it has as far as the game needs them}: the second name on a line."""
    result = {}
    for name, *public in lines():
        for path in public:
            result.setdefault(path, set()).add(name)
    return result


def names():
    """The names of the files that are left out one by one, whatever folder they are in."""
    return {entry for entry in entries() if "/" not in entry}


FOLDERS = tuple(sorted(entry for entry in entries() if entry.endswith("/")))
PATHS = {entry for entry in entries() if "/" in entry and not entry.endswith("/")}  # their names stand in other folders, too
NAMES = names()


def is_out(path):
    """Whether a file, given by its path from the project's folder, is left out: by its name, by its path, or with its whole folder (src/os/)."""
    path = Path(path).as_posix()
    return path.startswith(FOLDERS) or path in PATHS or path.rsplit("/", 1)[-1] in NAMES


def runs(data):
    """Every run of CODE words of a file without its comments, and every run of TEXT words with them. How the lines are wrapped does not count."""
    code = WORD.findall(re.sub(rb"/\*.*?\*/|//[^\n]*", b" ", data, flags=re.S))
    text = WORD.findall(re.sub(rb"(?m)//+|^\s*[*#]+(?=\s)|/\*+|\*+/", b" ", data))
    return {run for words, count in ((code, CODE), (text, TEXT)) for run in zip(*(words[i:] for i in range(count)))}


def published(new):
    """{path: content} of the files in git's index, and with new also of those that git would add."""
    git = lambda *args, **more: subprocess.run(["git", *args], cwd=ROOT, capture_output=True, check=True, **more).stdout
    entries = [entry.split(b"\t", 1) for entry in git("ls-files", "-s", "-z").split(b"\0") if entry]
    out, files = git("cat-file", "--batch", input=b"".join(about.split()[1] + b"\n" for about, _ in entries)), {}
    at = 0
    for _, path in entries:
        end = out.index(b"\n", at)
        size = int(out[at:end].split()[2])
        files[os.fsdecode(path)] = out[end + 1:end + 1 + size]
        at = end + size + 2
    if new:  # the files as they stand in the folder, as "git add -A" takes them
        files = {path: (ROOT / path).read_bytes() for path in files if (ROOT / path).is_file()}
        files |= {path: (ROOT / path).read_bytes() for path in map(os.fsdecode, git("ls-files", "-o", "-z", "--exclude-standard").split(b"\0")) if path}
    return files


def problems(files):
    private = names()
    lower = {name.lower() for name in private}
    here = [p for folder in ("src", "include") for p in (ROOT / folder).rglob("*") if p.name in private or p.relative_to(ROOT).as_posix() in PATHS]
    text = {}
    for path in here:
        for run in runs(path.read_bytes()):
            text.setdefault(run, set()).add(path.name)
    # these, and the assembly files that are left out by their path, are named like the function in them, or like the first part of all its entries (_savegpr.s: _savegpr_14, _savegpr_15 ...); the names of the others come out with their text
    addresses = dict(line.split()[1::-1] for line in (ROOT / "symbols/functions.txt").read_text(encoding="utf-8").splitlines() if line and line[0] != "#")
    functions = {Path(name).stem for name in private | {path for path in PATHS if path.endswith(".s")} if Path(name).stem in addresses}
    classes = {name.rsplit("__", 1)[0] for name in functions} - {""}  # type_info__dtor is a method of type_info
    functions |= {name for name in addresses for file in private if file.endswith(".s") and re.fullmatch(re.escape(Path(file).stem) + r"_\d+", name)}
    either = lambda words: "|".join(sorted(map(re.escape, words))) or "(?!)"  # (?!) never fits
    body = re.compile(rf"\b({either(functions)})\s*\([^;{{}}()]*\)[^;{{}}()]*\{{|\b({either(classes)})::\s*[~\w]".encode())
    allowed = successors()
    for path, data in sorted(files.items()):
        if Path(path).name.lower() in lower or path.lower() in PATHS or path.lower().startswith(FOLDERS):
            yield f"{path}: is left out"
            continue
        if path.endswith((".c", ".cpp", ".h", ".s", ".inc")):
            if found := body.search(re.sub(rb"/\*.*?\*/|//[^\n]*", b" ", data, flags=re.S)):
                yield f"{path}: has {(found[1] or found[2]).decode()} in it"
            if path.endswith((".s", ".inc")) and (labels := functions & {label.decode() for label in re.findall(rb"(?m)^\s*(\w+):", data)}):
                yield f"{path}: has {', '.join(sorted(labels))} in it"
        if b"\0" not in data[:8000] and (same := {run for run in runs(data) & text.keys() if text[run] - allowed.get(path, set())}):
            first = min(same)
            yield f"{path}: the same words as in {min(text[first])} ({len(same)} runs), such as: {b' '.join(first).decode('utf-8', 'replace')}"
    for name in sorted((private | {f"/{path}" for path in PATHS | set(FOLDERS)}) - set(files.get(".gitignore", b"").decode().split())) if ".gitignore" in files else ():
        yield f".gitignore: {name} is missing"
    for line in files.get(UNITS, b"").decode().splitlines():
        if line and line[0] != "#":
            start, end, source = line.split()[:3]
            inside = [name for name in functions if int(start, 16) <= int(addresses[name], 16) < int(end, 16)]
            if inside and not is_out(source):
                yield f"{UNITS}: {source} has {', '.join(inside)}: its name has to stand in {LIST.relative_to(ROOT).as_posix()}, and in .gitignore"


def main():
    asked = [a for a in sys.argv[1:] if a != "--new"]
    files = {Path(a).as_posix(): Path(a).read_bytes() for a in asked} if asked else published("--new" in sys.argv)
    found = list(problems(files))
    print("\n".join(found[:40]))
    print(f"{len(files)} files, {len(found)} problems" + ("" if not found else ": see config/GLRE64/left_out.txt"))
    sys.exit(bool(found))


if __name__ == "__main__":
    main()
