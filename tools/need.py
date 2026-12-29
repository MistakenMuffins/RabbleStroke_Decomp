"""Says in plain words what is missing, for the other tools: a program, a file of the game, or a file that an earlier step makes.

  import need; need.files("orig/GLRE64/vm.dol", need.OBJDUMP)     ends the program with one line for each that is not there
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BINUTILS = "tools/vendor/binutils/powerpc-eabi-{}.exe"
AS, LD, OBJDUMP = (BINUTILS.format(name) for name in ("as", "ld", "objdump"))
GAME = ("orig/GLRE64/main.dol", "orig/GLRE64/vm.dol")
FUNCTIONS = "build/functions.json"
HOW = (("tools/vendor/ghidra/", "Ghidra is optional: README.md, Setup, says where to get it"),
       ("tools/vendor/jdk25/", "Java for Ghidra: README.md, Setup, says where to get it"),
       ("tools/vendor/", "README.md, Setup, says where to get it"),
       ("orig/", "it comes from your own disc image: python tools/extract.py <disc image>"),
       ("ghidra/", "run python tools/ghidra_setup.py first"),
       ("build/", "run python tools/split.py first"))


def missing(*paths):
    """One line for each of these files that is not there. The paths start at the project's folder."""
    how = lambda path: next((": " + text for start, text in HOW if path.startswith(start)), "")
    return [f"{path} is missing{how(path)}" for path in dict.fromkeys(map(str, paths)) if not (ROOT / path).exists()]


def files(*paths):
    if lines := missing(*paths):
        sys.exit("\n".join(lines))


def located(source):
    """The path of a source from the project's folder. A source of the game can be given without its folder: src/game/<name>.cpp."""
    path = Path(source.replace("\\", "/"))
    if (ROOT / path).is_file():
        return path.as_posix()
    found = [p.relative_to(ROOT).as_posix() for p in (ROOT / "src").rglob(path.name)] if path.as_posix() == f"src/game/{path.name}" else []
    if len(found) != 1:
        sys.exit(f"{path.as_posix()}: {'in several folders: ' + ', '.join(found) if found else 'there is no such file'}")
    return found[0]
