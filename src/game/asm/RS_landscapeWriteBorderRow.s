# void RS_landscapeWriteBorderRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
# int *sizes, int *columns_left, int is_odd): writes the vertices for a row of corners of the ground where cells of the map border on smaller ones. The
# upper bits of morph are how far each one is blended, 0 to 255. Corners from before that begins, below the threshold of RS_landscapeSetTransTweak, are
# also moved up or down by the height that this one got. That counts like the corner's own height, and both are halved for the vertex;
# RS_landscapeWriteBorderVertex, which does the same for a single corner, adds it to the halved height. edge and is_odd are not used.
#
# corners has four pointers, columns_left four counts and sizes four widths; the last one of each is for this level of detail, the others for the next
# one. At the end of a row in memory a pointer goes back to its start, as these squares of corners are used in a circle. The pointers and counts are
# written back. morph goes up by morph_step after each corner, and that by morph_step_2.

    .section .text, "ax"

    .global RS_landscapeWriteBorderRow
    .type RS_landscapeWriteBorderRow, @function
RS_landscapeWriteBorderRow:
    stwu        r1, -56(r1)
    stmw        r22, 12(r1)
    lis         r29, landscape_row_tweak_threshold@ha
    addi        r29, r29, landscape_row_tweak_threshold@l
    lha         r23, 0(r29)
    psq_l       f1, 2(r29), 0, 1
    lwz         r11, 64(r1)
    lwz         r12, 68(r1)
    lwz         r31, 72(r1)
    lwz         r28, 12(r11)
    lwz         r26, 12(r31)
    lwz         r25, 12(r12)
    mulli       r25, r25, 6
    lis         r22, GXWGFifo@ha
    addi        r22, r22, GXWGFifo@l
    mtctr       r5
next_corner:
    srawi       r29, r8, 19
    psq_l       f2, 0(r28), 0, 1
    psq_l       f3, 3(r28), 0, 7
    lbz         r24, 5(r28)
    ps_merge10  f4, f2, f2
    cmpwi       r29, 0
    blt         before_blending
    cmpwi       r29, 255
    bgt         all_blended
write_corner:
    sth         r3, 0(r22)
    psq_st      f2, 0(r22), 1, 6
    sth         r4, 0(r22)
    rlwimi      r29, r24, 8, 16, 23
    sth         r29, 0(r22)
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
before_blending:
    cmpw        r29, r23
    li          r29, 0
    bge         write_corner
    ps_add      f2, f2, f1
    b           write_corner
all_blended:
    li          r29, 255
    b           write_corner
    .size RS_landscapeWriteBorderRow, . - RS_landscapeWriteBorderRow
