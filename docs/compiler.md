# Compiler

The game was built with **SN Systems' ProDG for GameCube, a GCC 2.95, version 3.9.3** (`prodg_393`), with `-O3 -mps-float -ffast-math -mfast-cast`. All of its code matches with this version. ProDG 3.8.1,
3.7 and 3.5 don't compile most of the sources: they have no `__builtin_ps_merge00`, which the vectors use. The libraries in it have flags, and some of them a compiler, of their own:

| Code | Compiler | Flags |
|---|---|---|
| The game (`src/game`), `src/dlmalloc` | ProDG 3.9.3 | `-O3 -mps-float -ffast-math -mfast-cast`; many files also `-frtti`, `-fno-implement-inlines` |
| zlib 1.1.3 (`src/zlib`) | ProDG 3.9.3, as C++ | `-O3` |
| The C and C++ runtime (`src/runtime`) | ProDG 3.9.3 | mostly `-O2` |
| fdlibm (`src/libm`) | ProDG 3.9.3 | `-O2 -msafe-sda -G1024 -mstrict-align` |

The flags of each source are in `config/GLRE64/units.txt`. It also has the lines of the libraries that are left out here (`config/GLRE64/left_out.txt`); some of these are C, compiled with Metrowerks CodeWarrior.

## The game's flags

- **`-mps-float`** (a ProDG option): registers f14-f31 are saved in 16-byte slots, and `float __attribute__((mode(PS)))` is a pair of floats, which the game's vectors use (`psq_l`, `psq_st`, `ps_merge00`). Functions that
  save f31 and whose stack frame is 8 or 16 bytes too small are missing this flag.
- **`-ffast-math`**: float comparisons become `fcmpu; cror; bso`. It also changes the order of instructions in functions without floats.
- **`-mfast-cast`**: a float is turned into a small integer with `psq_st fN,16(r1),1,2; lbz`, where the compiler otherwise makes `fctiwz; stfd; lwz`.
- **`-frtti`**: for files that use `dynamic_cast` or `typeid`, and those that hold type information.
- **`-fno-builtin`**: the compiler calls the library for `cosf` and the like, and does not take them for its own functions.
- **`-fno-implement-inlines`**: the compiler doesn't write a copy of the inline methods into the file that implements their class (`#pragma implementation`).

## Lines of units.txt

    7F200000 7F200D9C src/game/main/main.cpp rodata=7F68700C:34 -O3 -mps-float -ffast-math -mfast-cast -frtti joined

The first address and the one behind the last, the source, the places of its constants (`rodata=`), tables (`data=`) and variables (`bss=`, `sbss=`, `sdata=`), and the flags. `:34` means 34 pieces that follow
each other at that address, in the compiler's order.

- `joined`: a file with several functions. The compiler puts them into the program's own order.
- `joined=placed`: the compiler holds some functions back, mostly small inline ones, and `tools/cc.py` puts them where the program has them. The bytes are right, but something about the original file is
  still unknown: a class that stood elsewhere, a border, a header.
- `joined=part`: a file with a gap in the middle: the functions of another source stand there. It has a line for each part, and each line takes only the functions in its own range.
- `only=<function>`: takes one function of a source whose functions don't stand next to each other in the program. `-D` sets a macro for one line.
- `static_init=<name>`: the name of the function that sets up the file's global objects.
- `mwcc=<version>`: CodeWarrior instead of GCC.

The compiler carries something over from one function to the next: a few functions only match together with the one in front of them.

## Things to know

- Vtable entries are 8 bytes; slot 0 is type info. A virtual call on a second base class needs real multiple inheritance.
- `__rtti_class`, `__rtti_si` and `__rtti_user` get each class's name and its base classes with their offsets, so the layout of a class can be read in the program: `tools/rtti.py`. An object that is converted to a
  base class at another offset has to be passed as a reference: a pointer adds a check for 0.
- Static locals with a "done" flag must be real `static` locals (`PLAYERcameraManager__RS_initFollowCamera`).
- Some short sequences are always the same, in a form that the compiler doesn't make from plain C++. `include/math_asm.h` has them as inline functions:

  | Instructions | Helper |
  |---|---|
  | `fmuls f0; fnmsubs; fadds f0` | `RS_lerp` |
  | `fsubs f0; fsubs f4; fsel; fsel` | `RS_clamp` |
  | `ps_abs` | `RS_abs` |
  | `fsubs f0,b,a; fsel r,f0,a,b` | `RS_min` |
  | `fsubs f0,a,b; fsel r,f0,a,b` | `RS_max` |
  | `psq_st f,x,1,6` or `1,7`: one number in 16 bits | `RS_storeShort(x, value, 6)` or `7` |
  | `psq_st xy,x,0,6; psq_st z,z,1,6`: a vector in 16 bits | `RS_storeShortVector` |

- `asm volatile` doesn't compile inside a template. The compiler's `__builtin_psq_st` makes a detour for a single number, but is right for a pair (`psq_st f,x,0,6`).
- An asm name on a destructor's declaration makes GCC drop the call.
- The compiler does not define `__cplusplus`, so `#ifdef __cplusplus` around `extern "C"` does nothing.
- zlib has to be compiled as C++: that compares enums as signed numbers and keeps small structs in memory. The linker dropped functions that nothing calls, so `inflateReset` and `inflateEnd` aren't in the program.

To try another compiler, set `RS_CC` to its folder in `tools/vendor`.
