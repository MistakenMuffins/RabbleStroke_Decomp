# void RS_landscapeWriteMorphRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner **corners,
# int *sizes, int *columns_left, int is_odd): writes the vertices for a row of corners of the ground that go over to the next level of detail. This one is
# for rows that the next level has too: every second corner is one of its corners, and the others lie between two of them. is_odd: it begins with one of
# the others.
#
# morph / MAX_LANDSCAPE_MORPH is how much of the way to the next level of detail each corner has gone: 0 or less for not at all, and from
# MAX_LANDSCAPE_MORPH on it is there. edge: when it is not 0, a corner at the seam to the next level that has gone all the way is moved by that much and
# takes just one of the two corners beside it, so that it lies exactly on it.
#
# corners has four pointers, columns_left four counts and sizes four widths; the last one of each is for this level of detail, the others for the next
# one. At the end of a row in memory a pointer goes back to its start, as these squares of corners are used in a circle. The pointers and counts are
# written back. morph goes up by morph_step after each corner, and that by morph_step_2.
#
# - r28, r27, r26: the corners of the next level on both sides, and this one's own; r22 and r21: how many are left in the rows of r27 and r26 before they go
#   back to the start; r20 and r19: how long these rows are, in bytes
# - r8, r9, r10: morph and its steps; f29: 1 and 0.5; f28: 0
# - f1 to f3: this corner; f4 to f6 and f7 to f9: the two of the next level; f10 to f12: the middle between them. f30: how much of it is still this level's own

    .section .text, "ax"

    .global RS_landscapeWriteMorphRow
    .type RS_landscapeWriteMorphRow, @function
RS_landscapeWriteMorphRow:
    stwu        r1, -104(r1)
    stmw        r17, 12(r1)
    stfd        f31, 72(r1)
    stfd        f30, 80(r1)
    stfd        f29, 88(r1)
    stfd        f28, 96(r1)
    lwz         r11, 112(r1)
    lwz         r12, 116(r1)
    lwz         r31, 120(r1)
    lwz         r30, 124(r1)
    lwz         r28, 0(r11)
    lwz         r27, 4(r11)
    lwz         r26, 12(r11)
    lwz         r22, 4(r31)
    lwz         r21, 12(r31)
    lwz         r20, 4(r12)
    lwz         r19, 12(r12)
    mulli       r20, r20, 6
    mulli       r19, r19, 6
    lis         r18, landscape_morph_row_numbers@ha
    addi        r18, r18, landscape_morph_row_numbers@l
    psq_l       f29, 0(r18), 0, 0
    fsubs       f28, f29, f29
    lis         r17, 2048
    lis         r18, GXWGFifo@ha
    addi        r18, r18, GXWGFifo@l
    mtctr       r5
    cmpwi       r30, 1
    beq         odd_corner
next_even:
# A corner that the next level has too
    srawi       r0, r8, 11
    sth         r0, 8(r1)
    sth         r0, 10(r1)
    cmpw        r8, r17
    blt         even_blend
    psq_l       f1, 0(r28), 0, 1
    psq_l       f2, 3(r28), 0, 7
    psq_l       f3, 5(r28), 1, 5
    fmr         f30, f28
    b           write_even
even_blend:
    psq_l       f1, 0(r26), 0, 1
    psq_l       f2, 3(r26), 0, 7
    psq_l       f3, 5(r26), 1, 5
    fmr         f30, f29
    cmpwi       r8, 0
    ble         write_even
    psq_l       f10, 0(r28), 0, 1
    psq_l       f11, 3(r28), 0, 7
    psq_l       f12, 5(r28), 1, 5
    psq_l       f13, 8(r1), 0, 6
    ps_sub      f10, f10, f1
    ps_sub      f11, f11, f2
    ps_sub      f12, f12, f3
    ps_madd     f1, f10, f13, f1
    ps_madd     f2, f11, f13, f2
    ps_madd     f3, f12, f13, f3
    ps_sub      f30, f29, f13
write_even:
    ps_merge11  f31, f1, f1
    sth         r3, 0(r18)
    psq_st      f1, 0(r18), 1, 6
    sth         r4, 0(r18)
    psq_st      f3, 0(r18), 1, 5
    psq_st      f30, 0(r18), 1, 1
    psq_st      f31, 0(r18), 1, 7
    psq_st      f2, 0(r18), 0, 7
    add         r3, r3, r6
    add         r8, r8, r9
    add         r9, r9, r10
    addi        r26, r26, 6
    addic       r21, r21, -1
    bdz         done
odd_corner:
# One between two corners of the next level
    srawi       r0, r8, 11
    sth         r0, 8(r1)
    sth         r0, 10(r1)
    cmpw        r8, r17
    bge         load_both
    psq_l       f1, 0(r26), 0, 1
    psq_l       f2, 3(r26), 0, 7
    psq_l       f3, 5(r26), 1, 5
    fmr         f30, f29
    cmpwi       r8, 0
    ble         write_odd
load_both:
    psq_l       f4, 0(r28), 0, 1
    psq_l       f5, 3(r28), 0, 4
    psq_l       f6, 5(r28), 1, 3
    psq_l       f7, 0(r27), 0, 1
    psq_l       f8, 3(r27), 0, 4
    psq_l       f9, 5(r27), 1, 3
    ps_add      f10, f4, f7
    ps_add      f11, f5, f8
    ps_add      f12, f6, f9
    ps_muls1    f10, f10, f29
    cmpw        r8, r17
    blt         odd_blend
    add         r0, r3, r7
    cmpwi       r7, 0
    beq         write_middle
    bgt         take_second
# At the seam: takes the first one or the second one, and moves there
    ps_muls1    f4, f4, f29
    ps_merge11  f31, f4, f4
    sth         r0, 0(r18)
    psq_st      f4, 0(r18), 1, 2
    sth         r4, 0(r18)
    psq_st      f6, 0(r18), 1, 3
    psq_st      f28, 0(r18), 1, 1
    psq_st      f31, 0(r18), 1, 4
    psq_st      f5, 0(r18), 0, 4
    b           after_odd
take_second:
    ps_muls1    f7, f7, f29
    ps_merge11  f31, f7, f7
    sth         r0, 0(r18)
    psq_st      f7, 0(r18), 1, 2
    sth         r4, 0(r18)
    psq_st      f9, 0(r18), 1, 3
    psq_st      f28, 0(r18), 1, 1
    psq_st      f31, 0(r18), 1, 4
    psq_st      f8, 0(r18), 0, 4
    b           after_odd
write_middle:
    ps_merge11  f31, f10, f10
    sth         r3, 0(r18)
    psq_st      f10, 0(r18), 1, 6
    sth         r4, 0(r18)
    psq_st      f12, 0(r18), 1, 5
    psq_st      f28, 0(r18), 1, 1
    psq_st      f31, 0(r18), 1, 7
    psq_st      f11, 0(r18), 0, 7
    b           after_odd
odd_blend:
    psq_l       f13, 8(r1), 0, 6
    ps_sub      f10, f10, f1
    ps_sub      f11, f11, f2
    ps_sub      f12, f12, f3
    ps_madd     f1, f10, f13, f1
    ps_madd     f2, f11, f13, f2
    ps_madd     f3, f12, f13, f3
    ps_sub      f30, f29, f13
write_odd:
    ps_merge11  f31, f1, f1
    sth         r3, 0(r18)
    psq_st      f1, 0(r18), 1, 6
    sth         r4, 0(r18)
    psq_st      f3, 0(r18), 1, 5
    psq_st      f30, 0(r18), 1, 1
    psq_st      f31, 0(r18), 1, 7
    psq_st      f2, 0(r18), 0, 7
after_odd:
    add         r3, r3, r6
    add         r8, r8, r9
    add         r9, r9, r10
    mr          r28, r27
    addi        r27, r27, 6
    addi        r26, r26, 6
    addic.      r22, r22, -1
    bne         same_next_row
    subf        r27, r20, r27
same_next_row:
    addic.      r21, r21, -1
    bne         same_row
    subf        r26, r19, r26
same_row:
    bdnz        next_even
done:
    stw         r28, 0(r11)
    stw         r27, 4(r11)
    stw         r26, 12(r11)
    stw         r22, 4(r31)
    stw         r21, 12(r31)
    lmw         r17, 12(r1)
    lfd         f31, 72(r1)
    lfd         f30, 80(r1)
    lfd         f29, 88(r1)
    lfd         f28, 96(r1)
    addi        r1, r1, 104
    blr
    .size RS_landscapeWriteMorphRow, . - RS_landscapeWriteMorphRow
