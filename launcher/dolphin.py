"""Start Rebel Strike in Dolphin, from the disc alone or with the main.dol built here. Used by launcher.pyw.

Dolphin's own settings are never changed: options are passed on its command line. The built main.dol is swapped in
while the game loads, through a Dolphin "game mod descriptor", so the disc image is never written to either.
"""
import json
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from dol import PACKED_ADDR, Dol, pack_vm

GAME = "GLRE64"
WORK = ROOT / "build/launcher"               # ignored by git: settings and the files Dolphin is given
SETTINGS = WORK / "settings.json"
DEFAULTS = {"disc": "", "dolphin": "", "fullscreen": False, "resolution": 0}
BUILT = ROOT / "build" / GAME / "main.dol"
VM_BAD = ROOT / "build" / GAME / "vm.dol.bad"
RESOLUTIONS = ["Dolphin's setting", "1x (native)", "2x (720p)", "3x (1080p)", "4x (1440p)", "5x", "6x (4K)"]


def load_settings():
    settings = dict(DEFAULTS)
    try:
        saved = json.loads(SETTINGS.read_text(encoding="utf-8"))
        settings.update({k: v for k, v in saved.items() if k in DEFAULTS and type(v) is type(DEFAULTS[k])})
    except (OSError, ValueError, AttributeError):
        pass
    if not 0 <= settings["resolution"] < len(RESOLUTIONS):
        settings["resolution"] = 0
    if not Path(settings["dolphin"]).is_file():
        settings["dolphin"] = find_dolphin()
    return settings


def save_settings(settings):
    WORK.mkdir(parents=True, exist_ok=True)
    SETTINGS.write_text(json.dumps(settings, indent=2) + "\n", encoding="utf-8")


def find_dolphin():
    home, programs = Path.home(), Path(os.environ.get("ProgramFiles", "C:/Program Files"))
    places = [home / "Documents/Dolphin-x64", home / "Downloads/Dolphin-x64", home / "Desktop/Dolphin-x64",
              programs / "Dolphin", programs / "Dolphin-x64", programs / "Dolphin Emulator"]
    for place in places:
        if (place / "Dolphin.exe").is_file():
            return str(place / "Dolphin.exe")
    return shutil.which("Dolphin.exe") or ""


def check_disc(path):
    """What is wrong with this disc image, or None."""
    if not path:
        return "Choose your disc image"
    try:
        with open(path, "rb") as f:
            header = f.read(0x20)
    except OSError:
        return "The disc image can't be opened"
    if len(header) < 0x20 or header[0x1C:] != b"\xC2\x33\x9F\x3D":
        return "Not a GameCube .iso or .gcm"
    if header[:6] != GAME.encode() or header[7] != 0:
        return f"Not the USA release of Rebel Strike ({GAME} revision 0)"
    return None


def built_dol():
    """(path, matches retail) of the newest build, or (None, False).

    mkdol.py calls a build that differs from retail main.dol.bad. When it is the game code that differs, the build
    stops one step earlier, at vm.dol.bad, and make_dol() has to do the packing.
    """
    found = [p for p in (BUILT, Path(f"{BUILT}.bad"), VM_BAD) if p.is_file()]
    if not found:
        return None, False
    newest = max(found, key=lambda p: p.stat().st_mtime)
    return newest, newest == BUILT


def make_dol(path):
    """The bytes of a bootable main.dol for a file from built_dol()."""
    if path != VM_BAD:
        return path.read_bytes()
    main = ROOT / "orig" / GAME / "main.dol"
    elf = ROOT / "build/main.elf"
    if elf.is_file():                            # the loader may have been changed too
        out = WORK / "loader.dol"
        for old in (out, Path(f"{out}.bad")):
            old.unlink(missing_ok=True)
        subprocess.run([sys.executable, str(ROOT / "tools/mkdol.py"), str(main), str(elf), str(out)], cwd=ROOT,
                       capture_output=True, creationflags=subprocess.CREATE_NO_WINDOW)
        main = next((p for p in (out, Path(f"{out}.bad")) if p.is_file()), main)
    return replace_packed(main.read_bytes(), pack_vm(path.read_bytes()))


def replace_packed(main, blob):
    """Put a packed game image of any size in main.dol: at the end of the file, where it can grow."""
    dol = Dol(main)
    index, _, start, _ = dol.section(PACKED_ADDR)
    above = min(addr for _, _, addr, _ in dol.sections if addr > start)
    if start + len(blob) > above:
        raise ValueError("The changed game code is too big to fit in memory")
    out = bytearray(main) + bytes(-len(main) % 32)
    struct.pack_into(">I", out, index * 4, len(out))
    struct.pack_into(">I", out, 0x90 + index * 4, len(blob))
    return bytes(out + blob)


def descriptor(disc, dol):
    """Write the files that tell Dolphin to run `disc` with `dol` as its main.dol."""
    WORK.mkdir(parents=True, exist_ok=True)
    (WORK / "main.dol").write_bytes(make_dol(dol))  # a copy, so a rebuild can't change it while the game loads
    (WORK / "patch.xml").write_text(
        '<wiidisc version="1">\n'
        f'  <id game="{GAME[:4]}"/>\n'
        '  <options><section name="Decomp"><option name="Built main.dol" default="1">\n'
        '    <choice name="On"><patch id="dol"/></choice>\n'
        '  </option></section></options>\n'
        '  <patch id="dol"><file disc="main.dol" external="main.dol" resize="true"/></patch>\n'
        '</wiidisc>\n', encoding="utf-8")
    out = WORK / "decomp.json"
    out.write_text(json.dumps({
        "type": "dolphin-game-mod-descriptor", "version": 1,
        "base-file": Path(disc).resolve().as_posix(), "display-name": "Rebel Strike (decomp build)",
        "riivolution": {"patches": [{"xml": (WORK / "patch.xml").as_posix(), "root": WORK.as_posix(), "options": [
            {"section-name": "Decomp", "option-name": "Built main.dol", "choice": 1}]}]},
    }, indent=2) + "\n", encoding="utf-8")
    return out


def command(settings, dol=None, extra=()):
    game = descriptor(settings["disc"], dol) if dol else Path(settings["disc"])
    args = [settings["dolphin"], *extra, "--batch",
            "--config", f"Dolphin.Display.Fullscreen={settings['fullscreen']}"]
    if settings["resolution"]:
        args += ["--config", f"Graphics.Settings.InternalResolution={settings['resolution']}"]
    return [*args, "--exec", str(game)]


def play(settings, dol=None):
    return subprocess.Popen(command(settings, dol), cwd=Path(settings["dolphin"]).parent)
