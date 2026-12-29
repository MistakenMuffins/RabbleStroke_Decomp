# What the program of an animation calls to get back into the game: the same parameters go on to RS_animReachHandle, with the game's own r2 (see AnimProgramCall).
# Three of the parameters stand on the stack, so they are copied.

    .section .text, "ax"

    .global AnimLibCallback
    .type AnimLibCallback, @function
AnimLibCallback:
    mflr        r12
    stwu        r1, -24(r1)
    stw         r12, 28(r1)
    stw         r2, 20(r1)
    lwz         r12, 32(r1)
    stw         r12, 8(r1)
    lwz         r12, 36(r1)
    stw         r12, 12(r1)
    lwz         r12, 40(r1)
    stw         r12, 16(r1)
    lis         r11, RS_animReachHandle@ha
    addi        r11, r11, RS_animReachHandle@l
    mtlr        r11
    lis         r12, game_r2@ha
    lwz         r2, game_r2@l(r12)
    blrl
    lwz         r12, 28(r1)
    lwz         r2, 20(r1)
    mtlr        r12
    addi        r1, r1, 24
    blr
    .size AnimLibCallback, . - AnimLibCallback
