# Rebel Strike decomp

See [README.md](README.md) for setup and building. These are the rules for the source.

## Names

- **Functions: camelCase.** `openGame()`
- **Variables: snake_case.** `is_true`. This includes globals, parameters and struct fields.
- **Rebel Strike's own functions also start with `RS_`.** `RS_openGame()`

```c
void RS_openGame(void)
{
    is_true = false;
}
```

- `RS_` is only for the game's code. Functions of libraries keep their real names: `inflateInit2_`.
- C++ methods follow the same rule: `Array8::RS_add`, which is `Array8__RS_add` in `symbols/`. What the compiler makes is
  called `OBJaWing__dtor` and `OBJaWing__RS_typeInfo`.
- **Classes keep the game's own names**, exactly as spelled: `PLAYERcraftAWing`, `OBJaWing`. `python -I tools/rtti.py` lists
  them all with their base classes and offsets.
- Not worked out yet: `fn_<address>` and `lbl_<address>`. A name ending in `?` in `symbols/` is a guess.

## Source

- **The result is the retail program, byte for byte.** A change that alters one byte is wrong.
- **Use typed members, never fixed offsets**, and declare each type only once.
- **No fixed addresses**, except `0xE0000000`, the processor's locked cache, and `0x800000F8`, the console's clock speed, through `OS_BUS_CLOCK`.
  The game's loader in `main.dol` needs a few more: each has a name, a type and a comment.
- **No inline assembly**, except the small helpers in `include/math_asm.h` for instructions that the compiler never makes by itself (`RS_lerp`, `RS_clamp`, `RS_min` ...).
  Never write a function, or its logic, in assembly. The 37 functions in `src/game/asm/` were assembly in the original, too.
- **Comments say how the code and the engine work**, and nothing else.

## How to check

```
python tools/diff.py src/game/ai/aiMain.cpp RS_aiPlayerInfoUpdate   # compares one function with retail
python tools/check_types.py                                         # typed members, each type declared once
tools\vendor\ninja\ninja                                            # the proof: both programs, byte for byte
```

[docs/compiler.md](docs/compiler.md) explains the compiler and its flags, [docs/matching_guide.md](docs/matching_guide.md) what to try when a function is a few lines off.
