#!/usr/bin/env python3
"""Get main.dol and vm.dol out of your own disc image (.iso/.gcm).

  python tools/extract.py <disc image>

Writes both to orig/GLRE64/. It takes only the USA release, revision 0, and checks main.dol with config/GLRE64/build.sha1.
"""
import hashlib
import struct
import sys
from pathlib import Path

from dol import Dol, unpack_vm

ROOT = Path(__file__).resolve().parent.parent
GAME = "GLRE64"


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    want = (ROOT / "config" / GAME / "build.sha1").read_text().split()[0]
    if not Path(sys.argv[1]).is_file():
        sys.exit(f"there is no file {sys.argv[1]}")
    with open(sys.argv[1], "rb") as f:
        header = f.read(0x440)
        if len(header) < 0x440 or header[0x1C:0x20] != b"\xC2\x33\x9F\x3D":
            sys.exit(f"{sys.argv[1]} is not a GameCube .iso or .gcm. Other formats, such as .rvz, have to be converted first: Dolphin can do that")
        if header[:6] != GAME.encode() or header[7] != 0:
            sys.exit(f"this is {header[:6].decode('latin1')} revision {header[7]}, not the USA release of Rebel Strike ({GAME} revision 0)")
        off = struct.unpack(">I", header[0x420:0x424])[0]
        f.seek(off)
        size = Dol(f.read(0x100)).size
        f.seek(off)
        dol = f.read(size)
    got = hashlib.sha1(dol).hexdigest()
    if got != want:
        sys.exit(f"main.dol SHA-1 is {got}, expected {want}")
    out = ROOT / "orig" / GAME
    out.mkdir(parents=True, exist_ok=True)
    (out / "main.dol").write_bytes(dol)
    (out / "vm.dol").write_bytes(unpack_vm(dol))
    print(f"wrote main.dol and vm.dol to {out}")


if __name__ == "__main__":
    main()
