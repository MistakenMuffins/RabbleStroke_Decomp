# Star Wars Rogue Squadron III: Rebel Strike decompilation

A matching decompilation of Rebel Strike (GameCube, USA, `GLRE64` revision 0). 100% of the game's own C and C++ code is built from source.
The result is a `main.dol` identical, byte for byte, to the retail game.
Some of the libraries in the game are not included: Nintendo's Dolphin SDK, the debugger library of SN Systems, the DivX decoder and the sound library MusyX.
The build takes them from your own copy of the game, like all data sections.

## Disclaimer

This is a fan project. It is not affiliated with Lucasfilm, Disney, Nintendo or Factor 5, and none of them has approved it. All names and trademarks belong to their owners.
This is not a port: it only builds the same program for the GameCube again, from your own copy of the game.

**The game itself is not included:** no disc image, no program file, no models, textures, sounds or music. You need your own copy of it. What is here is source code
that was written to compile to the same program, with the tables of numbers that belong to it.

[![Progress map: every function, sized by bytes, colored by kind](docs/progress.svg)](docs/progress.html)

Open `docs/progress.html` in a browser for the interactive version (hover a square for the function).
Rebuild both with `python tools/split.py`, then `python -I tools/progress.py`. That also writes a text file named after the whole percentage (`100.txt`) into the project folder: don't commit it.
The map counts the game's own code. What is left out on purpose is shown apart and is not counted.

## Mission

My mission is to decompile Rebel Strike and give Star Wars fans a clean, usable project to work from.

I do not want money, and I won't be posting donation links or any socials. I am doing this simply for the love of the game
itself, and out of my own desire to delve deep into its code and understand how it works.

## Status

- Both programs (`main.dol` and the game code packed inside it) split into assembly and rebuild
  to a `main.dol` identical to retail.
- **100% of the game's own C and C++ code** compiles to exactly the retail bytes: 17,252 functions. 37 more were hand-written assembly in the original and
  are assembly here, too.
- Left out on purpose, about 12% of all code in the two programs: the libraries of other companies (Nintendo's Dolphin SDK, SN Systems' debugger library and their part of
  the C library, the DivX decoder, the sound library MusyX, CodeWarrior's runtime library), GCC's runtime library (GNU GPL), eight functions of the game that work like
  Nintendo's, the part of the game's own assembly that has calculations of Nintendo's in it (11 files), the emulator that runs the three old arcade games (we don't
  know who wrote it), and the assembly of the original that isn't certainly the game's own.
  The build copies all of them from your own copy of the game, so nothing is missing in the result. The list: [config/GLRE64/left_out.txt](config/GLRE64/left_out.txt).
- The game's source is 714 files in 35 folders ([docs/folders.md](docs/folders.md)), and 37 functions in assembly. As far as we can tell, they are
  the files that Factor 5 had: [docs/source_files.md](docs/source_files.md) lists them and says how sure each one is.
- In some places the game doesn't show how something was written, and a part had to be made up to match.
- Class names are the game's own wherever it has them. Most other names are ours, but not all. What we don't understand yet is still called `fn_` or `lbl_` plus its address.
- The data sections (tables, texts, constants) are copied from your own copy of the game. The tables and constants that are in the source are compared with them.

## Setup

Needs Windows, Python 3 (tested with 3.12) and a `.iso` or `.gcm` of the USA release. Put these in `tools/vendor/`:

| Folder | From |
|---|---|
| `binutils/` | `encounter/gc-wii-binutils` 2.42-2, `windows-x86_64.zip` |
| `ninja/` | `ninja-build/ninja` 1.13.2, `ninja-win.zip` |
| `prodg_393/` | `decompme/compilers`, `prodg_393.tar.gz` |
| `ghidra/`, `jdk25/` | Optional: Ghidra 12.2 with GameCubeLoader 1.3.2 in its `Ghidra/Extensions`, and Temurin Java 25.0.5.1+2 |

Unpack each one so that these files exist: `binutils/powerpc-eabi-as.exe`, `ninja/ninja.exe` and `prodg_393/cc1plus.exe`.
For Ghidra: `ghidra/ghidra_12.2_PUBLIC/ghidraRun.bat` and `jdk25/jdk-25.0.5.1+2/bin/java.exe`. A tool that misses something says what it is.

Then, in the project folder:

```
python tools/extract.py "path/to/your/disc.iso"
python tools/split.py
tools\vendor\ninja\ninja
```

`split.py` writes `asm/` and `build.ninja`. Run it again after changing `symbols/` or `config/GLRE64/units.txt`, and when a source is new or gone. The build ends with "OK, matches retail", or lists the first addresses
that differ. The first build compiles everything: about 1 minute with 14 processors, longer with fewer. It runs 12 compilers at once; set `RS_JOBS` to another number if that is too many. Some compiler warnings are
normal. Later builds only compile what changed.

## Playing

Double-click `play.bat`. It starts the game in [Dolphin](https://dolphin-emu.org), either straight from your disc or with the
`main.dol` built here, which can also be one that differs from retail. The first time, choose your disc image, and Dolphin if it
was not found. Your disc image and Dolphin's settings are never changed.

## Working on the source

After a change, check that everything still matches:

```
python tools/diff.py src/game/ai/aiMain.cpp                         # compares every function of a source with retail
python tools/diff.py src/game/ai/aiMain.cpp RS_aiPlayerInfoUpdate   # one function, side by side
python tools/check_types.py                                         # typed members only, no fixed offsets
tools\vendor\ninja\ninja                                            # the proof: both programs, byte for byte
python -I tools/progress.py                                         # rebuilds the progress map
```

To browse the game in Ghidra, run `python tools/ghidra_setup.py` once, then `tools/ghidra.bat`.
After changing names in `symbols/`, close Ghidra and run `python tools/split.py`, then `python tools/ghidra_names.py` to copy them over.

The game still holds the names of about 1,200 of its classes, with their base classes. `python -I tools/rtti.py` lists them,
and the source uses them.

Types live in the header beside the sources they belong to (`src/game/ai/path.h`, included as `"ai/path.h"`), or in `include/` if everything
shares them. Each is declared once.

`config/GLRE64/units.txt` has a line for each source: its addresses, where its constants and variables are, and its compiler flags
([docs/compiler.md](docs/compiler.md) explains them). `symbols/functions.txt` has the name of each function as the compiler writes it.

The rules for names and types are in [CLAUDE.md](CLAUDE.md). [docs/matching_guide.md](docs/matching_guide.md) says what to try when a function is a few lines off.

## Layout

| Path | What's in it |
|---|---|
| `config/GLRE64/` | Retail checksum, and the list of code built from source |
| `src/game/` | The game's source and headers, in folders by subject: `ai`, `menus`, `weapons` ... |
| `src/` | Besides the game: the libraries that are included, a folder for each |
| `include/` | Headers that everything shares, and what the game calls in the libraries |
| `symbols/` | The names of functions and data |
| `tools/` | Extract, split, compile, diff, progress map and DOL-building scripts. Each says at its top what it does and how to call it |
| `launcher/` | The launcher that `play.bat` opens |
| `docs/` | Notes: [folders](docs/folders.md), [Factor 5's files](docs/source_files.md), [executable layout](docs/executable.md), [compiler](docs/compiler.md), [matching](docs/matching_guide.md) |
| `licenses/` | Licenses of the libraries |

## Credits

The packed-image format and some function names come from
[Red Three](https://github.com/TypingTurtle/red_three) (MIT), a static recompilation of this game.

For the libraries that the game calls, these decompilations helped with names and types: [dolsdk2001](https://github.com/doldecomp/dolsdk2001) and
[dolsdk2004](https://github.com/doldecomp/dolsdk2004) for the Dolphin SDK, and [musyx](https://github.com/AxioDL/musyx) (CC0) for MusyX.

The logo of the launcher was made by the owner of this repository.

## License

The MIT license in [LICENSE](LICENSE) is only for what was written for this project itself: the tools, the launcher with its logo, the documentation and the build files
(`tools/`, `launcher/`, `docs/`, `config/` and the files in the main folder).

The source that is reconstructed from the game (`src/`, `include/` and the names in `symbols/`) is not under that license, and you get no license for it from us: the rights in the game belong to its owners.

Some parts of `src/` and `include/` follow published libraries, which keep their own terms:

- `src/zlib/` is adapted from zlib and stays under the zlib license (in `src/zlib/zlib.h`).
- `src/libm/` is fdlibm by Sun Microsystems, with the notice in `src/libm/fdlibm.h`.
- The C library in `src/runtime/` follows newlib, software developed by the University of California, Berkeley, at Cygnus Solutions and by others: see
  [licenses/newlib.txt](licenses/newlib.txt).
- GCC's runtime library is under the GNU GPL, with an exception for programs that are linked with it. Our source that follows it is not in this repository: see
  [config/GLRE64/left_out.txt](config/GLRE64/left_out.txt). `python tools/left_out.py` checks before a commit that none of it got in.
- `src/game/math/f5math.cpp` has a function that follows one of the Mesa library: MIT license, see [licenses/mesa.txt](licenses/mesa.txt).
- `src/dlmalloc/` (Doug Lea's allocator) and the SHA-1 functions (`src/game/data/sha1.h`, by Steve Reid) follow code in the public domain.

The game itself, and the libraries that it calls and that are not included here (Nintendo's, SN Systems', DivX, MusyX), belong to their owners. This project has no rights in them to give.
