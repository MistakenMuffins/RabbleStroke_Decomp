"""Writes docs/site_data.js, the numbers and the map of the website (docs/index.html).

    python -I tools/progress.py
    python -I tools/site.py

Reads docs/progress.html (functions, sizes, kinds), config/GLRE64/units.txt (the source of each function) and docs/folders.md (what a folder
holds). Functions that are left out on purpose are not in it, only their number.
"""
import bisect
import json
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KINDS = ["matched", "generated", "assembly", "asm"]


def read_progress():
    text = (ROOT / "docs/progress.html").read_text(encoding="utf-8")
    marker = "const D = "
    return json.JSONDecoder().raw_decode(text, text.index(marker) + len(marker))[0]


def read_units():
    """The address ranges of the sources, sorted: (start, end, path)."""
    units = []
    for line in (ROOT / "config/GLRE64/units.txt").read_text(encoding="utf-8").splitlines():
        match = re.match(r"([0-9A-F]{8}) ([0-9A-F]{8}) (src/\S+)", line)
        if match:
            units.append((int(match[1], 16), int(match[2], 16), match[3]))
    return sorted(units)


def read_folders():
    folders = {}
    for line in (ROOT / "docs/folders.md").read_text(encoding="utf-8").splitlines():
        cells = [cell.strip() for cell in line.strip("|").split("|")]
        if len(cells) == 6 and cells[3].isdigit():
            folders[cells[0]] = cells[1]
    folders["asm"] = "Functions that were hand-written assembly in the original, and are assembly here too"
    return folders


def main():
    progress = read_progress()
    units = read_units()
    starts = [unit[0] for unit in units]
    folders = read_folders()
    tracked = set(subprocess.run(["git", "ls-files", "src"], cwd=ROOT, capture_output=True, text=True, check=True).stdout.split())

    files, file_index, functions, lost = [], {}, [], []
    for group in progress["groups"]:
        if group.get("lib"):
            continue
        for function in group["f"]:
            address = int(function["a"], 16)
            place = bisect.bisect_right(starts, address) - 1
            path = units[place][2] if place >= 0 and address < units[place][1] else ""
            if not path.startswith("src/game/"):
                lost.append(function["n"])
                continue
            if path not in file_index:
                file_index[path] = len(files)
                files.append([path[len("src/game/"):], int(path in tracked)])
            functions.append([function["n"], address, function["s"], file_index[path], KINDS.index(function["t"])])
    if lost:
        raise SystemExit(f"{len(lost)} functions have no source in units.txt: {', '.join(lost[:10])}")

    functions.sort(key=lambda function: function[1])
    data = {key: progress[key] for key in ("date", "pct", "share", "count", "bytes", "left")}
    data.update(folders=folders, files=files, functions=functions)
    out = ROOT / "docs/site_data.js"
    out.write_text("window.site_data = " + json.dumps(data, separators=(",", ":")) + ";\n", encoding="utf-8", newline="\n")
    print(f"{out.relative_to(ROOT)}: {len(functions):,} functions, {len(files)} sources, {out.stat().st_size:,} bytes")


if __name__ == "__main__":
    main()
