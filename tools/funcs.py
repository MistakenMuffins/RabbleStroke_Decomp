"""Looks up functions by name or address, for the other tools: import funcs; funcs.find("RS_openGame")"""
import json
import re
import sys

import need
from need import ROOT


def find(key):
    """The entry in build/functions.json: program, address, size, name, source"""
    need.files(need.FUNCTIONS)
    table = json.loads((ROOT / need.FUNCTIONS).read_text())
    f = next((f for f in table if f["name"] == key), None)
    if not f and re.fullmatch(r"(0x|fn_|lbl_)?[0-9A-Fa-f]{8}", key):
        address = int(key[-8:], 16)
        f = next((f for f in table if f["address"] <= address < f["address"] + f["size"]), None)
    if not f:
        sys.exit(f"no function called {key}: symbols/functions.txt has the names (after a change there, run tools/split.py)")
    return f
