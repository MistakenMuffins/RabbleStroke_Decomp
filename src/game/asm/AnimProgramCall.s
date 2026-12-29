# void AnimProgramCall(unsigned char *code, int code_size, AnimProgramData *data, float seconds, float time, float rate): calls the program that comes with
# a model for its animations, with data and the three numbers. The program reads its constants through r2, so that is set to the end of its code. The
# game's own r2 is kept in game_r2, for afterwards and for AnimLibCallback.

    .section .text, "ax"

    .global AnimProgramCall
    .type AnimProgramCall, @function
AnimProgramCall:
    mflr        r6
    stwu        r1, -16(r1)
    stw         r6, 20(r1)
    stw         r31, 12(r1)
    lis         r31, game_r2@ha
    stw         r2, game_r2@l(r31)
    add         r2, r3, r4
    mtlr        r3
    mr          r3, r5
    fmr         f1, f1
    fmr         f2, f2
    fmr         f3, f3
    blrl
    lwz         r6, 20(r1)
    lwz         r2, game_r2@l(r31)
    lwz         r31, 12(r1)
    mtlr        r6
    addi        r1, r1, 16
    blr
    .size AnimProgramCall, . - AnimProgramCall
