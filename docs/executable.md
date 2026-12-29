# Executable layout (GLRE64 revision 0)

The game is two programs. `main.dol` holds the loader, the libraries, some of the game's drawing, animation and sound, and its fast maths in assembly.
The game itself is a second DOL, zlib-compressed in main.dol's data. The loader ("GSYS VM init")
unpacks it, and the game's virtual memory system pages it in from ARAM.

## main.dol (0x2D6DC0 bytes)

| Section | Address | Size | What |
|---|---|---|---|
| text0 | `0x80003100` | `0x340` | entry point (`0x80003100`) |
| text1 | `0x80004000` | `0x3DE60` | loader, libraries, a part of the game, maths |
| data7 | `0x80200000` | `0x20D980` | **packed vm.dol** |
| data8-9 | `0x80003440` | `0x140` | small tables |
| data10 | `0x80042000` | `0x2040` | constants |
| data11 | `0x80045000` | `0x1A700` | data |
| data12-13 | `0x800A08A0`, `0x800A2FC0` | `0x1340`, `0x1900` | small data and small constants of both programs |
| data14 | `0x80680000` | `0x6BCE0` | ten zlib streams; what they hold is not known |
| bss | `0x8005F700` | `0x438BC` | |

The packed section is `u32 packed size (0x20D96A)`, `u32 unpacked size (0x603860)`, a zlib stream,
then zeros to a 32-byte boundary. Python's `zlib.compress(data, 9)` reproduces the retail stream
exactly, so matching `vm.dol` is enough to match that section.

## vm.dol (0x603860 bytes, SHA-1 `6702f74b899ff4e3ea5a3f73db141602e00c8c02`)

| Section | Address | Size | What |
|---|---|---|---|
| text0 | `0x7F200000` | `0x4670A8` | the game and the libraries that it uses, 18,579 functions |
| data7 | `0x7F668000` | `0x1E6AC` | tables, texts and constants |
| data8 | `0x7F687000` | `0x17DFC8` | data |
| bss | `0x7F805000` | `0x68AB0` | |

Both programs share small data: `r13 = 0x800A88A0`. They call each other directly, so names and
symbols have to be shared between the two.

More code sits outside the DOL: per-model animation code in `Rogue3/bData.pool` and
`Rogue3/data.dat`. It is not part of this project.
