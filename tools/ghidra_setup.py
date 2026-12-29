#!/usr/bin/env python3
"""Make a Ghidra project with both programs in one image and our names.

  python tools/ghidra_setup.py            then open it with tools/ghidra.bat

If a "Load Symbols?" window appears, click No: the names come from symbols/. Nothing continues
until it is answered. The whole run takes about 3 minutes.

Creates ghidra/RebelStrike.gpr (ignored by git). It stops if the project already exists, so
work done in Ghidra is never overwritten.
"""
import json
import os
import struct
import subprocess
import sys

import need
from dol import PACKED_ADDR, Dol
from need import ROOT

GHIDRA = ROOT / "tools/vendor/ghidra/ghidra_12.2_PUBLIC"
JDK = ROOT / "tools/vendor/jdk25/jdk-25.0.5.1+2"
PROGRAMS = [path.relative_to(ROOT).as_posix() for path in (GHIDRA / "support/analyzeHeadless.bat", GHIDRA / "Ghidra/Extensions/GameCubeLoader", JDK / "bin/java.exe")]


def main():
    project = ROOT / "ghidra"
    if (project / "RebelStrike.gpr").exists():
        sys.exit("ghidra/RebelStrike.gpr exists already; move it away to start over")
    need.files(*need.GAME, need.FUNCTIONS, *PROGRAMS)
    main_dol, vm = (Dol((ROOT / f"orig/GLRE64/{n}.dol").read_bytes()) for n in ("main", "vm"))
    offs, addrs, sizes, body = [0] * 18, [0] * 18, [0] * 18, b""
    slot = {True: 0, False: 7}
    lines = [f"bss {vm.bss:08X} {vm.bss_size:X} vm_bss"]
    for d in (main_dol, vm):
        for i, off, addr, size in d.sections:
            if addr == PACKED_ADDR:
                continue  # the packed game, included unpacked instead
            k = slot[i < 7]
            slot[i < 7] += 1
            offs[k], addrs[k], sizes[k] = 0x100 + len(body), addr, size
            body += d.data[off:off + size] + bytes(-size % 32)
            if i < 7:
                lines.append(f"text {addr:08X} {size:X} 800A88A0")
    head = struct.pack(">57I", *offs, *addrs, *sizes, main_dol.bss, main_dol.bss_size, main_dol.entry)
    project.mkdir(exist_ok=True)
    image, names = project / "RebelStrike.dol", project / "names.txt"
    image.write_bytes(head.ljust(0x100, b"\0") + body)
    for f in json.loads((ROOT / "build/functions.json").read_text()):
        lines.append(f"func {f['address']:08X} {f['name']}")
    for line in (ROOT / "symbols/data.txt").read_text(encoding="utf-8").splitlines():
        if line and line[0] != "#":
            lines.append("data " + " ".join(line.split()[:2]))
    names.write_text("\n".join(lines) + "\n", newline="\n")
    # Settings next to Ghidra rather than in AppData, which some apps redirect
    props, home = GHIDRA / "support/launch.properties", GHIDRA.parent
    if "Rebel Strike" not in props.read_text():
        with open(props, "a", newline="\n") as f:
            f.write("\n# Rebel Strike project\n")
            for name in ("settings", "cache", "temp"):
                (home / name).mkdir(exist_ok=True)
                f.write(f"VMARGS=-Dapplication.{name}dir={(home / name).as_posix()}\n")
    env = dict(os.environ, JAVA_HOME=str(JDK), GHIDRA_HEADLESS_MAXMEM=os.environ.get("GHIDRA_HEADLESS_MAXMEM", "16G"),
               PATH=f"{JDK / 'bin'}{os.pathsep}{os.environ['PATH']}")
    run = subprocess.Popen([str(GHIDRA / "support/analyzeHeadless.bat"), str(project), "RebelStrike", "-import", str(image),
                             "-scriptPath", str(ROOT / "tools/ghidra_scripts"), "-preScript", "RebelStrikeNames.java", str(names),
                             *sys.argv[1:]], env=env, stdin=subprocess.DEVNULL,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    ok = bad = False
    for line in run.stdout:  # Ghidra exits with 0 even when it fails
        print(line, end="", flush=True)
        ok |= "REPORT: Import succeeded" in line
        bad |= "OutOfMemoryError" in line
    run.wait()
    if not ok or bad:
        sys.exit("Ghidra FAILED; delete ghidra/RebelStrike.gpr and .rep before trying again")
    print("Ghidra project ready: open it with tools/ghidra.bat")


if __name__ == "__main__":
    main()
