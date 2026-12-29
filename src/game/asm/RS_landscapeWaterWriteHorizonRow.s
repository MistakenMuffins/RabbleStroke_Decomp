# void RS_landscapeWaterWriteHorizonRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner
# **corners, int *sizes, int *columns_left, int is_odd): RS_landscapeWriteHorizonRow for the water: a row of corners that sink to the horizon, and probably
# with the same bug. edge and is_odd are not used.
#
# How high the water is at a corner comes from the waves (LandscapeWaves, landscape_waves): the bits of x and z choose a number in places and one in
# blocks, and both exclusive-or'ed are the distance into heights, in bytes. How deep the water is there, times scale, is the opacity of the vertex. The
# normal is always that of flat water: its first number is -step, and the others are 0.
#
# corners has four pointers, columns_left four counts and sizes four widths; the last one of each is for this level of detail, the others for the next
# one. At the end of a row in memory a pointer goes back to its start, as these squares of corners are used in a circle. The pointers and counts are
# written back. morph goes up by morph_step after each corner, and that by morph_step_2.
#
# - r28: the corners; r26: how many are left in their row; r25: how long that is, in bytes
# - r5, r20, r21: LandscapeWaves::heights, places and blocks, the last two with the place's bits put into them; r29: the distance into heights
# - f1: the height; f2: the depth; f4: the corner's shade and the opacity; f5 and f3: the normal; f6: scale; f7: the height of the horizon

    .section .text, "ax"

    .global RS_landscapeWaterWriteHorizonRow
    .type RS_landscapeWaterWriteHorizonRow, @function
RS_landscapeWaterWriteHorizonRow:
    stwu        r1, -64(r1)
    stmw        r20, 12(r1)
    neg         r0, r6
    stb         r0, 8(r1)
    lwz         r11, 72(r1)
    lwz         r12, 76(r1)
    lwz         r31, 80(r1)
    lwz         r28, 12(r11)
    lwz         r26, 12(r31)
    lwz         r25, 12(r12)
    mulli       r25, r25, 6
    psq_l       f5, 8(r1), 1, 7
    lis         r23, landscape_row_horizon_height@ha
    addi        r23, r23, landscape_row_horizon_height@l
    psq_l       f7, 0(r23), 1, 0
    lis         r23, landscape_waves@ha
    addi        r23, r23, landscape_waves@l
    psq_l       f6, 0(r23), 1, 0
    mtctr       r5
    lwz         r5, 4(r23)
# UNUSED: LandscapeWaves::slopes, never read here
    lwz         r22, 8(r23)
    lwz         r20, 12(r23)
    lwz         r21, 16(r23)
    lis         r23, GXWGFifo@ha
    addi        r23, r23, GXWGFifo@l
next_corner:
    srawi       r0, r8, 11
    sth         r0, 8(r1)
    rlwimi      r20, r3, 29, 27, 30
    psq_l       f2, 0(r28), 1, 1
    rlwimi      r20, r4, 1, 23, 26
    psq_l       f4, 5(r28), 1, 5
    rlwimi      r21, r3, 25, 27, 30
    rlwimi      r21, r4, 29, 23, 26
    lhz         r29, 0(r20)
    lhz         r31, 0(r21)
    xor         r29, r29, r31
    psq_lx      f1, r5, r29, 1, 2
    ps_sub      f2, f1, f2
    ps_mul      f2, f2, f6
    ps_merge00  f4, f4, f2
    ps_sub      f3, f2, f2
    cmpwi       r8, 0
    ble         write_corner
    psq_l       f8, 8(r1), 1, 6
    ps_mul      f8, f8, f8
    ps_sub      f0, f7, f1
    ps_madd     f1, f0, f8, f1
write_corner:
    sth         r3, 0(r23)
    psq_st      f1, 0(r23), 1, 6
    sth         r4, 0(r23)
    psq_st      f4, 0(r23), 0, 5
    psq_st      f5, 0(r23), 1, 7
    psq_st      f3, 0(r23), 0, 7
    add         r3, r3, r6
    add         r8, r8, r9
    add         r9, r9, r10
    addi        r28, r28, 6
    addic.      r26, r26, -1
    bne         same_row
    subf        r28, r25, r28
same_row:
    bdnz        next_corner
    lwz         r11, 72(r1)
    lwz         r31, 80(r1)
    stw         r28, 12(r11)
    stw         r26, 12(r31)
    lmw         r20, 12(r1)
    addi        r1, r1, 64
    blr
    .size RS_landscapeWaterWriteHorizonRow, . - RS_landscapeWaterWriteHorizonRow
