# Matching guide: from what you see to what you change

For a function that no longer matches after a change, or that is only a few lines off. Look up what `tools/diff.py` shows, and try the changes in the order given.

Behind a rule stand functions that show it, and in brackets how many lines are different when they are written the other way: `RS_lightningInit` (6). `symbols/functions.txt` has the address
of each, and `python tools/diff.py <source> <function>` finds it. In the examples the left side is the game, the right side is the other form.

## 1. The order of work

1. **Look at the headers first.** The wrong return type, a parameter at another place or a member of another type changes a function that is right by itself.
2. **Fix the first real difference first.** Registers, frame size and branch targets below it often follow from it.
3. If instructions are missing or extra, solve that before you look at registers.
4. If only registers differ, look at the types and calls first (chapters 3 and 4), then at the variables.
5. The compiler carries something over from one function of a file to the next: look at the whole file with `python tools/diff.py <source>`.

## 2. What a small change does

How often a small change of code that matched altered the result: 11,897 changes in 1,433 functions. Try those that do what you need, not the others.

| Change (how many were tried) | No effect | Only the order | Only registers (and order) | Other instructions, frame |
|---|---|---|---|---|
| return type of a called function, void against int (1,224) | 84% | 16% | 0 | 0 |
| two stores of the same constant exchanged (256) | 1% | 82% | 7% | 10% |
| `a = 0; b = 0;` as `a = b = 0;` (199) | 1% | 84% | 2% | 13% |
| two statements exchanged (1,212) | 23% | 24% | 45% | 9% |
| two declarations with values exchanged (1,312) | 55% | 9% | 15% | 21% |
| `a * b` as `b * a` (653) | 57% | 1% | 39% | 3% |
| `a + b` as `b + a` (281) | 77% | 0 | 22% | 0 |
| `a < b` as `b > a` (708) | 38% | 0 | 36% | 26% |
| `x += y` as `x = y + x` (114) | 68% | 0 | 32% | 0 |
| one counter for all loops as one for each (32) | 25% | 0 | 44% | 31% |
| one variable set twice as two variables (59) | 34% | 2% | 20% | 44% |
| `list[i].x` as `(list + i)->x` (362) | 79% | 0 | 5% | 16% |
| a loop counter `int` or `unsigned` (175) | 29% | 0 | 1% | 71% |
| if/else as `?:` (123) | 48% | 1% | 12% | 39% |
| if/else as "set, then if" (124) | 0 | 3% | 2% | 95% |
| the two arms of an if/else exchanged (28) | 0 | 0 | 57% | 43% |
| a local that is used once written into its use (302) | 17% | 3% | 21% | 59% |
| a member that is read three times kept in a local (300) | 7% | 1% | 0 | 92% |

## 3. One line: the two operands of an instruction are exchanged

    cmpw  r31,r27                 cmpw  r27,r31
    fmuls f31,f13,f1              fmuls f31,f1,f13
    lwzx  r11,r31,r29             lwzx  r11,r29,r31

Cause: the operands stand in the instruction as in the source. Read the order off retail.

1. Comparison: `waypoint == to`, not `to == waypoint`: `RS_roamAdvanceRoute` (1).
2. Factors and terms: `RS_commandCrossDrawCommands` (1), `RS_placedPlantsCountRandom` (1), `RS_waypointHeapAdd` (1).
3. `add r0,r0,r30` against `add r30,r30,r0`: `x += y` against `x = y + x`: `RS_arcadeMakeLineCommands` (2).
4. Index loads: `players->entries[player].x` against `(players->entries + player)->x`: `RS_playerManagerMustTurnBack` (3). `list[i]` against `*(list + i)` in the condition of
   a loop also decides which registers the whole loop gets: `RS_radarMarksInit` (19).
5. `lwzx r5,r6,r9` against `lwzx r5,r9,r6`, with a `mr r9,r5` or `addi` that you don't have: the entry is read through a getter that returns a **reference**:
   `const PARABase *const &RS_getLevelSettings(int level) const { return level_settings[level]; }`: `RS_playerLaserSetLevelSettings` (1; 15 if the getter
   for `speed` behind it returns a value too).

## 4. Scratch registers exchanged (r0, r3 to r12, f0 to f13)

    lwz   r9,4(r10)               lwz   r11,4(r10)
    lwz   r11,8(r3)               lwz   r9,8(r3)

Cause: two values are worked out in the other order, or a value lives a little longer. Changes, best first:

1. The comparison the other way round, with the sign turned: `count > found`, not `found < count`: `RS_modelInstanceGetParentNodes` (2). It exchanged only registers
   in 253 of 708 tries.
2. Factors and terms: `packed_size + checksum_size`: `RS_zipStreamOpenFile` (3).
3. `a * b * c` against `a * (b * c)`: `RS_roamUpdateTurn` (8).
4. Two independent statements or loads exchanged: x, y, z in this order: `RS_csSequenceUpdate` (4).
5. `? 1 : 0` against if/else: `RS_cacheStreamBeginWrite` (3).
6. An inline function gets the finished index, `RS_getState(states, RS_getStateType(type))`, or works it out itself. The first one works the index out before the
   address of the table: `RS_playerManagerSwapCraft` (2).
7. A local before a store: `i = count - number; *up_count = number;`, not the other way round: `RS_mapPlanesAdd` (13).

## 5. Saved registers exchanged (r14 to r31, f14 to f31)

    addi  r29,r10,-1              addi  r28,r10,-1
    mr    r28,r9                  mr    r29,r9

Cause: the compiler gives out saved registers by how often a value is used (in loops more) and how long it lives, not by the order of the declarations.
Moving declarations did it in 1 of 477 tries. So count the uses of the two values in retail, and change those:

1. The counter: one `int i` for all loops, or its own in each `for`: `RS_tileInfoFree` (4). It changed only registers in 14 of 32 tries.
2. One variable used for two values in turn. Retail then has both in the same register: `reach` in `RS_stunShotHurt` (2), `size` in `RS_layeredFogMakeMatrix` (7),
   `part = max - low; part = (x - low) / part;` in `FXPDLSpaceStuff__RS_followCamera` (5).
   The other way round: a parameter that gets a new value (`min_height = ... + min_height;`) should be a local of its own, `float height = ...;`:
   `HARVEYS__RS_getRandomPlaceBeyondCameras` (9).
3. Code that retail reaches from two places may stand twice in the source, once in each branch; the compiler joins it: `RS_roamGetTarget` (14).
   The sign for it is a branch that jumps over a test whose result is known, or `mr.` where you get `mr; cmpwi`.
4. An index or a pointer worked out by an inline function of a header instead of by hand (or the other way round).
5. The place of the first store of a value: `RS_missileBaseInit` (26 when one store of -1 moves to the front).

If one saved register is too many or too few, see chapter 11.

## 6. The arguments of a call are set in another order

    li    r5,0                    mr    r3,r31
    li    r6,0                    li    r5,0
    mr    r3,r31                  li    r6,0
    bl    ...                     bl    ...

1. **The return type of the called function is wrong.** This is the most frequent cause: `RS_republicGunshipMissilesInit` (3), `FLAPsimple__RS_set` (4). `mr r3` last: it
   returns something, even if nobody looks at it. `mr r3` first: it returns nothing. Look at the end of the called function: does it set r3 before `blr`?
2. **Floats and integers stand in another order in its parameters.** The register numbers don't show that. With `fmr f1` before `addi r4` the float comes before the
   pointer: `RS_skyRotatingStarsTurnTowards` (2). `RS_sphereInView` takes center, radius, planes: `RS_modelReflectionFindOnWater` and `OBJenergyBar__RS_isPartVisible`, which call it, show it.
   **The function's own parameters show it too**: they are copied to saved registers in their order, `mr r30,r5; fmr f27,f2; fmr f30,f3; mr r27,r6`:
   `HARVEYS__RS_getRandomPlaceBeyondCameras` (5).
3. The call goes through a small inline function that takes a struct. Then a float member is loaded at the call; without it, before the loop or the other arguments:
   `RS_aiSharedIsSphereInAnyView` (12).
4. An argument has its own local before the call, or not: `RS_lightningInit` (6).

Both 1 and 2 change a header: every other caller has to match with it too. The full build shows it.

## 7. Two stores, or two loads, are exchanged

    stfs  f0,908(r31)             stfs  f0,912(r31)
    li    r5,-1                   li    r5,-1
    stfs  f0,912(r31)             stfs  f0,908(r31)

1. The same constant in several places: `a = b = 0;` stores b first, two statements store a first: `PLAYERcamManYWing__RS_initFollowCloseCamera` (2), `RS_missileBaseInit` (2).
   In a loop the difference is larger: `RS_skyHothUpdate` (18).
2. Exchange the two statements: `RS_shineMakeTextureMatrix` (2), `RS_raysOfGodUpdate` (3).
3. Loads of two members at the start: exchange the two declarations: `RS_renderPreView` (4).
4. `list[count++] = x;` against `list[count] = x; count++;`: `RS_levelGetCraftTypes` (4).

5. A longer block of stores: constants are loaded in the order in which the statements need them first, but the stores are mixed afterwards. Try the orders one at a time:
   `PLAYERgunHandler__RS_init` (16: `turn_speed = unk_2c = 90.0f;` and one store further down), `RS_pausePoolsInit` (2: the store before the inline call).
6. **Retail loads a member (`lwz r11,4(r31)`) before stores that stand in front of it in your source**: these stores are in a small inline function, `RS_clearQueue(rocket)`:
   `WPNplayerLockingRocket__RS_onEvent` (5).

## 8. An extra or a missing mr, clrlwi or extsh

    lhz    r0,0(r3)               lhz    r10,0(r3)
    clrlwi r10,r0,16              sth    r10,0(r4)
    sth    r0,0(r4)

1. **`clrlwi` right after `lhz` or `lbz`** (the value is already clean): the member is read through an inline method that returns `u16` or `u8`:
   `inline u16 RS_getPrevious(...) { return cells[cell].previous; }`: `RS_plantCellTake` (3 with the member itself).
2. The same picture when a short is stored and kept: read the member twice, `oldest = p->x; *out = p->x;`, not `*out = oldest;`: `RS_plantCellTake` (3).
   A chain `oldest = *out = p->x;` gives `mr` instead of `clrlwi`: `RS_plantCellTake` (1).
3. `mr r28,r27` against `clrlwi r28,r27,16`: a local is `int` or `unsigned short`: `RS_vegetationInitFernManagers` (12), `RS_treeMeasure` (6).
   Then `cmpw` and `cmplw` differ too.
4. The parameter of an inline function has another width: `RS_nextNode(u16)` against `(int)`: `RS_objectIterFirst` (14).
5. `extsh`: signed short. `clrlwi ..,16`: unsigned short. `psq_st f,x,1,5; lhz; extsh`: `(short)f`. `psq_st f,x,1,3; lhz`: `(unsigned short)f`. `fctiwz; stfd; lwz`:
   `(int)f`: `RS_landscapeSampleColor` (19 and 13).
6. `mr` after a call (`mr r30,r3`) that you don't have: the result has a local. One that you have too many: write the call into its use: `RS_lightningInit` (6).
7. An extra register that holds a member over a call: you made a local for it, but retail reads it again: `RS_renderPreView` (8), `OBJShieldCore__RS_delete` (7).

## 9. Constants: loaded twice, too early, too late, or in another order

    lis   r29,32629               bl    RS_skyUpdate
    bl    RS_skyUpdate            lis   r9,...
    lfs   f13,20544(r29)          lfs   f0,...(r9)

1. The address is loaded before a call and kept: the constant has a name in the function, `const float cloud_speed = 0.41f;` (with or without `static`):
   `SKYkothlisSurface__RS_update` (12 with the bare number).
2. A constant is loaded again although it is still in a register: the two uses are in different branches, for example an `else` of its own for an inner `if`:
   `RS_curveStart` (8 with `&&`). If you load it twice and retail doesn't, try it the other way round.
3. An inline function with two `return` against one with `?:` moves constants over the whole function: `RS_explosionAdd` (38). Effects need `RS_randSide` or
   `RS_randSign`: try both.
4. Two `lis` exchanged (address of a global, constant): the comparison with zero goes through another inline function: `RS_isNearZero(v)` against
   `RS_isNear(v, zero_vector)`: `PLAYERrider__RS_turnTowards` (2). Or two declarations with values are exchanged: `RS_shineMakeTextureMatrix` (2).
5. `ps_merge00 f0,f12,f12; psq_st; stw` is `vector.RS_set(0.0f, 0.0f, 0.0f)`; three `stfs` are `RS_clear()`: `RS_explosionAdd` (10).
6. diff.py does not compare the values. The full build does.

## 10. Branches

**The target is one test too far or too near, or there is an extra `li r3,0; b`:**

    beq   (to li r3,0; b)         beq   (behind the test)

1. Early `return 0` for each condition, against one nested `if` with a result variable: `RS_modelInstanceGetPartValue` (9).
2. Two ifs with the same `return` against one with `||`: `RS_scriptCondCounterCompare` (6).
3. The same call in both branches against once after them: `RS_roamGetTarget` (14).
4. An unneeded `b` around `li r0,0`: if/else. Without it, `li` before the test: "set, then if": `RS_zipStreamOpenFile` (4), `RS_fxSpawnFireSmoke` (2).
5. The result is stored once after the branch: `x = c ? a : b;`. Stored in each branch: if/else: `RS_radarUpdate` (7).
6. The arms of an if/else stand in the source as in retail: `if (x) A else B` gives `beq B`. Exchanging them with `!` always changed something (28 of 28).

7. A branch goes one block too far, past a call: the call stands behind the whole if/else, not at the end of one arm: `RS_targetDisplayDraw` (4).
8. An extra `clrlwi`, and the member is loaded too late: `height -= c ? a : b;` straight on the member, not a local with if/else: `RS_screenSetupVideo` (4).

**`addi r0,r30,-26; cmplwi r0,2`** is `x >= 26 && x <= 28` in one condition: `UICTX__RS_getImage` (5 with two ifs).

**switch: another tree of comparisons:**

1. An empty `case NONE: break;` counts: it moves the middle of the tree: `PLAYERcameraManager__RS_createCamera` (35 without it).
2. `cmplwi` against `cmpwi`, and a missing test for 0: `unsigned` or a signed value: `RS_bwingPlayWeaponSound` (6). An enum counts as signed.
3. The order of the blocks is the order of the cases: `RS_roamAvoidObstacles` (7).

## 11. Loops

    li    r29,0                   li    r29,12
    addi  r29,r29,1               addic. r29,r29,-1
    cmplwi r29,11                 bne   ...
    ble   ...

1. Counts down with `addic.` or `mtctr; bdnz`: the counter is `int` and nothing else needs it. Counts up to a constant with `cmplwi`: `unsigned`:
   `RS_raysOfGodUpdate` (5). The other way round: `RS_frontendGetUnlockedCrafts` (7).
2. `mtctr; bdnz` is lost with `unsigned` and with `!=`: `RS_modelInstanceGetParentNodes` (12 each). `i != 2` gives `cmpwi; bne`: `GAMElevel__RS_loadFiles` (3).
3. `cmpw` against `cmplw` with the count: the counter or the count is unsigned: `OBJShieldCore__RS_delete`.
4. A pointer goes on by `addi r31,r31,60`: `list[i].` in the source does that as well. You don't need a pointer that you count up yourself.
5. **You get a pointer that goes on (`add r3,r30,r3`), retail multiplies each time (`mulli r9,r29,136; add r9,r9,r3`)**, or it goes on in the middle of the loop instead of
   at its end: the element goes through an inline function that takes or returns a reference: `RS_isForceOn(forces[i])`: `PLAYERactor__RS_destroy` (7).
   The same: `OBJaTSTPlayer__RS_destroy`, `OBJaTATGunPlayer__RS_destroy`, `RS_eventManagerTrigger` (2 each).
6. **Instructions stand in front of a branch in yours, and behind it in retail** (or in the next block), with the same number of instructions:

       addi  r4,r1,8                 (nothing)
       lwz   r9,4(r27)               lwz   r9,4(r27)
       addi  r31,r31,888             addi  r4,r1,8

   The compiler moves instructions from block to block only in inner loops of at most 10 blocks and 100 instructions, counted before it optimizes. Each inline call
   adds to the count, even if nothing remains of it. So retail's loop had more small inline functions than yours: `FrontendCoreImpl__OrthoStateManager__RS_showGames` (11 if only one of
   its five getters is written out). **Test**: `inline void RS_test(int) { }` and ten times `RS_test(1);` in the loop. If it matches or gets much nearer, look for the
   getters that a person would have used there. The empty calls themselves may not stay.
7. `addi r31,r4,1` against `addi r31,r31,1` at the end: `i++` stands in the `for`, not in the last expression with `i`: `PHYSICSparticleSystem__RS_constrain` (1).

## 12. The address of a local or a member

    addi  r26,r1,112              (nothing)
    ...
    mr    r7,r26                  addi  r7,r1,112

1. Retail keeps the address in a register: a reference or a pointer to the part stands before the calls: `const Vec3 &place = hit.position;`:
   `PLAYERactor__RS_updateFall` (14 without it).
2. `addi r0,r1,8; mr r30,r0`: there are two pointers to the same local, for example `const GroundHit *found = &hit;` besides `&hit`: `RS_roamAvoidObstaclesWithBall` (8).
3. Retail works it out again before each call, you keep it: the call goes through a one-line inline function that takes a reference: `RS_roamCheckCrash` (12).
4. `add r9,r31,r30; lwz r0,8(r9)` against `addi r9,r31,8; lwzx r0,r9,r30`: a pointer to the element against `list[i].member` each time: `RS_playerManagerMustTurnBack` (4).
   `(cells + i)->x` against `cells[i].x`: `RS_landscapeAreaSetFromCorners` (3), `RS_landscapeDrawArea` (2).
5. A hardware register is read again after each store: the member is `volatile`: `VIDAsyncDvdStreamTHP__RS_readHeader` (11).
6. `lwz r9,8(r24)` in yours, `lwz r9,156(r1)` in retail: the loop uses a pointer to the local, but the code behind it does not. The copy behind the loop is made by an
   inline function that takes a reference, `hit->RS_setPlace(place)`: `CLSNhandler__RS_getTimeToHit` (6).

## 13. The stack frame has another size, or locals stand elsewhere

1. Offsets differ, the size is right: locals lie in the order of their declarations: `RS_landscapeGetBumpScale` (19), `RS_shineMakeTextureMatrix` (15).
2. 8 or 16 bytes too large or too small with another `stmw` or `stfd`: one saved register differs, so this is not a stack problem. One variable for two values
   against two: `RS_roamAvoidSurface` (52). Or a constant is kept in a saved register: chapter 9.
3. Too large by the size of a table: `const float list[3]` without `static` is copied to the stack: `RS_skyHothUpdate` (57).
4. `RS_min`, `RS_max`, `RS_abs` and `RS_clamp` by hand change the frame: `RS_skyHothUpdate` (64 with `?:` for RS_min).

## 14. Floats

1. `lfd; fmul; frsp` for `lfs; fmuls`: a number without `f`: `RS_levelLightsInit` (8), `WPNCtrlGrenade__RS_getStart` (1). Retail had both forms, so look at each constant.
2. `ps_abs` is `RS_abs`, `fabs` is `fabs()`: `RS_curveStart` (14). `fsubs f0; fsel` with f0 is `RS_min` or `RS_max`.
3. `fmadds` in another place: the steps have their own floats, or stand in one expression: `RS_landscapeSampleColor` (45).
4. `lwz; stw` three times is a copied `Vec3`, `lfs; stfs` is member by member: `RS_explosionAdd` (9).
5. `xoris r0,r0,32768; lfd; fsub`: int to float. Without `xoris`: unsigned. `psq_l f,x,1,2`: u8 to float.

## 15. How conditions look

| Source | Instructions |
|---|---|
| `return x == 0;` | `subfic; adde` |
| `return x == 3;` | `xori; subfic; adde` |
| `return x != 0;` | `cmpwi; li r3,1; bnelr; li r3,0` |
| `return x > 3;` (int) | `cmpwi cr7; mfcr; rlwinm 30,31,31` |
| `return (x & 8) != 0;`, also as `bool` | `rlwinm 29,31,31` |
| `if (x & 8) return 1; return 0;` | `andi.; li; beqlr; li` |
| `return !(x & 1);` | `xori; clrlwi` |
| `x == 1 \|\| x == 2` | `addi -1; cmplwi 1` |
| `x / 2` int, unsigned | `srwi 31; add; srawi`, `srwi` |

## 16. What never helps

- `!(a < b)` for `a >= b` (0 of 412), `if (x != 0)` for `if (x)` (0 of 59), `x = x + y` for `x += y` (0 of 33), `while` for `for` (0 of 96).
- A local declared at the top instead of where it is set (8 of 1,099). A pointer to a member against a reference to it (0 of 45).
- `if (!x) return; rest` for `if (x) { rest }` at the end of a function (4 of 99), nested ifs without `else` for `&&` (8 of 89).
- Exchanging declarations to exchange two saved registers (1 of 477).
- Compiler flags, other compiler versions: the game has one set ([compiler.md](compiler.md)).
- Turning the same two lines round again and again: a type, a called function or an inline function is wrong then, not this line.

## 17. What to avoid

Look for the natural code first, even if diff.py says MATCH. Offsets instead of members and inline assembly are never right.

- Variables that nobody would write: a copy of a value only to shift registers, `int zero = 0;`, a second name for the same member, a dead assignment.
- Inline assembly outside `include/math_asm.h`, `register`, `asm("r31")`.
- `goto` to steer the compiler, tests that repeat for no reason, `do { } while (0)` around single lines.
- Offsets and casts instead of members; a type or prototype declared twice, or differently from the header.
- A wrong return type or parameter only for this function: the header has to hold for all callers.
- Allowed: a small inline method with a sensible name, a named constant, a reference to a part of a struct.
