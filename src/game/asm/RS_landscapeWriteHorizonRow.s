# void RS_landscapeWriteHorizonRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
# int *sizes, int *columns_left, int is_odd): writes the vertices for a row of corners of the ground that sink to the horizon. morph / MAX_LANDSCAPE_MORPH,
# squared, is how much of the way to a height of -256 (landscape_row_horizon_height) each of them has gone. edge and is_odd are not used.
#
# BUG (probably): from MAX_LANDSCAPE_MORPH on, the 16 bits for that part begin at 0 again, so a corner would come back up. RS_landscapeWriteHorizonVertex,
# which does the same for a single corner, leaves it at the horizon then.
#
# corners has four pointers, columns_left four counts and sizes four widths; the last one of each is for this level of detail, the others for the next
# one. At the end of a row in memory a pointer goes back to its start, as these squares of corners are used in a circle. The pointers and counts are
# written back. morph goes up by morph_step after each corner, and that by morph_step_2.

    .section .text, "ax"

    .global RS_landscapeWriteHorizonRow
    .type RS_landscapeWriteHorizonRow, @function
RS_landscapeWriteHorizonRow:
    stwu        r1, -56(r1)
    stmw        r22, 12(r1)
    lwz         r11, 64(r1)
    lwz         r12, 68(r1)
    lwz         r31, 72(r1)
    lwz         r28, 12(r11)
    lwz         r26, 12(r31)
    lwz         r25, 12(r12)
    mulli       r25, r25, 6
    lis         r23, landscape_row_horizon_height@ha
    addi        r23, r23, landscape_row_horizon_height@l
    psq_l       f5, 0(r23), 1, 0
    lis         r22, GXWGFifo@ha
    addi        r22, r22, GXWGFifo@l
    li          r23, -1
    mtctr       r5
next_corner:
    srawi       r29, r8, 11
    sth         r29, 8(r1)
    psq_l       f2, 0(r28), 0, 1
    psq_l       f3, 3(r28), 0, 7
    lbz         r24, 5(r28)
    ps_merge10  f4, f2, f2
    cmpwi       r8, 0
    ble         write_corner
    psq_l       f6, 8(r1), 1, 6
    ps_mul      f6, f6, f6
    ps_sub      f0, f5, f2
    ps_madd     f2, f0, f6, f2
write_corner:
    sth         r3, 0(r22)
    psq_st      f2, 0(r22), 1, 6
    sth         r4, 0(r22)
    rlwimi      r23, r24, 8, 16, 23
    sth         r23, 0(r22)
    psq_st      f4, 0(r22), 1, 7
    psq_st      f3, 0(r22), 0, 7
    add         r3, r3, r6
    add         r8, r8, r9
    add         r9, r9, r10
    addi        r28, r28, 6
    addic.      r26, r26, -1
    bne         same_row
    subf        r28, r25, r28
same_row:
    bdnz        next_corner
    stw         r28, 12(r11)
    stw         r26, 12(r31)
    lmw         r22, 12(r1)
    addi        r1, r1, 56
    blr
    .size RS_landscapeWriteHorizonRow, . - RS_landscapeWriteHorizonRow
