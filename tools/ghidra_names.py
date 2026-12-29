#!/usr/bin/env python3
"""Copy new function names from symbols/ into the Ghidra project. Close Ghidra first.

  python tools/split.py && python tools/ghidra_names.py

Functions you renamed in Ghidra yourself are left alone and listed.
"""
import json
import os
import subprocess
import sys

import need
from ghidra_setup import GHIDRA, JDK, PROGRAMS
from need import ROOT


def main():
    project, listed = ROOT / "ghidra", ROOT / "ghidra/names.txt"
    need.files("ghidra/names.txt", need.FUNCTIONS, *PROGRAMS)
    if (project / "RebelStrike.lock").exists():
        sys.exit("The project is open in Ghidra; close it first")
    lines = listed.read_text().splitlines()
    new = {f"{f['address']:08X}": f["name"] for f in json.loads((ROOT / "build/functions.json").read_text())}
    changes = []
    for i, line in enumerate(lines):
        p = line.split(" ")
        if p[0] in ("bss", "text", "data") or p[1] not in new:
            continue
        name = new[p[1]]
        if not name.startswith("fn_"):
            changes.append(f"{p[1]} {p[2]} {name}")
            lines[i] = f"{p[0]} {p[1]} {name}"
    todo = ROOT / "build/ghidra_rename.txt"
    todo.write_text("\n".join(changes) + "\n")
    env = dict(os.environ, JAVA_HOME=str(JDK), GHIDRA_HEADLESS_MAXMEM="8G",
               PATH=f"{JDK / 'bin'}{os.pathsep}{os.environ['PATH']}")
    out = subprocess.run([str(GHIDRA / "support/analyzeHeadless.bat"), str(project), "RebelStrike", "-process", "RebelStrike.dol",
                          "-noanalysis", "-scriptPath", str(ROOT / "tools/ghidra_scripts"),
                          "-postScript", "RebelStrikeRename.java", str(todo)],
                         env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace").stdout
    said = [x.split("> ", 1)[1].replace(" (GhidraScript)", "").strip() for x in out.splitlines() if "RebelStrikeRename.java> " in x]
    print("\n".join(said))
    if "REPORT: Save succeeded" not in out or not said:
        sys.exit(out[-3000:] + "\nGhidra FAILED; the names were not saved")
    listed.write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
