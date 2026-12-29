# void RS_landscapeWriteMorphMiddleRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner
# **corners, int *sizes, int *columns_left, int is_odd): writes the vertices for a row of corners of the ground that go over to the next level of detail.
# This one is for rows that lie between two of the next level's: a corner lies between the one above and the one below, or, every second time, in the
# middle of a square and between two opposite corners of that. is_odd: it begins with one of the latter.
#
# morph / MAX_LANDSCAPE_MORPH is how much of the way to the next level of detail each corner has gone: 0 or less for not at all, and from
# MAX_LANDSCAPE_MORPH on it is there. edge: when it is not 0, a corner at the seam to the next level that has gone all the way is moved by that much and
# takes just one of the two corners beside it, so that it lies exactly on it. Here that can only be the first and the last corner (r25 and r24: their
# x), and z is what moves.
#
# corners has four pointers, columns_left four counts and sizes four widths; the last one of each is for this level of detail, the others for the next
# one. At the end of a row in memory a pointer goes back to its start, as these squares of corners are used in a circle. The pointers and counts are
# written back. morph goes up by morph_step after each corner, and that by morph_step_2.
#
# - r28, r27, r26: the corners of the next level above and below, and this one's own; r22, r21 and r20: how many are left in the rows of these before they go
#   back to the start; r19 and r18: how long the rows of the next level and of this one are, in bytes
# - r8, r9, r10: morph and its steps; f29: 1 and 0.5; f28: 0
# - f1 to f3: this corner; f4 to f6 and f7 to f9: the two of the next level; f10 to f12: the middle between them. f30: how much of it is still this level's own

    .section .text, "ax"

    .global RS_landscapeWriteMorphMiddleRow
    .type RS_landscapeWriteMorphMiddleRow, @function
RS_landscapeWriteMorphMiddleRow:
    stwu        r1, -112(r1)
    stmw        r16, 12(r1)
    stfd        f31, 80(r1)
    stfd        f30, 88(r1)
    stfd        f29, 96(r1)
    stfd        f28, 104(r1)
    lwz         r11, 120(r1)
    lwz         r12, 124(r1)
    lwz         r30, 128(r1)
    lwz         r29, 132(r1)
    lwz         r28, 0(r11)
    lwz         r27, 8(r11)
    lwz         r26, 12(r11)
    lwz         r22, 0(r30)
    lwz         r21, 8(r30)
    lwz         r20, 12(r30)
    lwz         r19, 0(r12)
    lwz         r18, 12(r12)
    mulli       r19, r19, 6
    mulli       r18, r18, 6
    lis         r17, landscape_morph_row_numbers@ha
    addi        r17, r17, landscape_morph_row_numbers@l
    psq_l       f29, 0(r17), 0, 0
    fsubs       f28, f29, f29
    lis         r16, 2048
    mr          r25, r3
    mullw       r24, r5, r6
    subf        r24, r6, r24
    add         r24, r24, r25
    lis         r17, GXWGFifo@ha
    addi        r17, r17, GXWGFifo@l
    mtctr       r5
    cmpwi       r29, 1
    beq         odd_corner
next_even:
# A corner between one above and one below
    srawi       r0, r8, 11
    sth         r0, 8(r1)
    sth         r0, 10(r1)
    cmpw        r8, r16
    bge         load_both
    psq_l       f1, 0(r26), 0, 1
    psq_l       f2, 3(r26), 0, 7
    psq_l       f3, 5(r26), 1, 5
    fmr         f30, f29
    cmpwi       r8, 0
    ble         write_even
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
    cmpw        r8, r16
    blt         even_blend
    cmpwi       r7, 0
    beq         write_middle
    cmpw        r3, r25
    beq         first_corner
    cmpw        r3, r24
    beq         last_corner
write_middle:
    ps_merge11  f31, f10, f10
    sth         r3, 0(r17)
    psq_st      f10, 0(r17), 1, 6
    sth         r4, 0(r17)
    psq_st      f12, 0(r17), 1, 5
    psq_st      f28, 0(r17), 1, 1
    psq_st      f31, 0(r17), 1, 7
    psq_st      f11, 0(r17), 0, 7
    b           after_even
even_blend:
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
    sth         r3, 0(r17)
    psq_st      f1, 0(r17), 1, 6
    sth         r4, 0(r17)
    psq_st      f3, 0(r17), 1, 5
    psq_st      f30, 0(r17), 1, 1
    psq_st      f31, 0(r17), 1, 7
    psq_st      f2, 0(r17), 0, 7
after_even:
    add         r3, r3, r6
    add         r8, r8, r9
    add         r9, r9, r10
    addi        r26, r26, 6
    addic       r20, r20, -1
    bdz         done
odd_corner:
# One in the middle of a square: between the upper right corner of that, for which r28 goes on first, and the lower left one
    addi        r28, r28, 6
    addic.      r22, r22, -1
    bne         same_upper_row
    subf        r28, r19, r28
same_upper_row:
    srawi       r0, r8, 11
    sth         r0, 8(r1)
    sth         r0, 10(r1)
    cmpw        r8, r16
    bge         load_both_odd
    psq_l       f1, 0(r26), 0, 1
    psq_l       f2, 3(r26), 0, 7
    psq_l       f3, 5(r26), 1, 5
    fmr         f30, f29
    cmpwi       r8, 0
    ble         write_odd
load_both_odd:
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
    cmpw        r8, r16
    blt         odd_blend
    ps_merge11  f31, f10, f10
    sth         r3, 0(r17)
    psq_st      f10, 0(r17), 1, 6
    sth         r4, 0(r17)
    psq_st      f12, 0(r17), 1, 5
    psq_st      f28, 0(r17), 1, 1
    psq_st      f31, 0(r17), 1, 7
    psq_st      f11, 0(r17), 0, 7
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
    sth         r3, 0(r17)
    psq_st      f1, 0(r17), 1, 6
    sth         r4, 0(r17)
    psq_st      f3, 0(r17), 1, 5
    psq_st      f30, 0(r17), 1, 1
    psq_st      f31, 0(r17), 1, 7
    psq_st      f2, 0(r17), 0, 7
after_odd:
    add         r3, r3, r6
    add         r8, r8, r9
    add         r9, r9, r10
    addi        r27, r27, 6
    addi        r26, r26, 6
    addic.      r21, r21, -1
    bne         same_lower_row
    subf        r27, r19, r27
same_lower_row:
    addic.      r20, r20, -1
    bne         same_row
    subf        r26, r18, r26
same_row:
    bdnz        next_even
done:
    stw         r28, 0(r11)
    stw         r27, 8(r11)
    stw         r26, 12(r11)
    stw         r22, 0(r30)
    stw         r21, 8(r30)
    stw         r20, 12(r30)
    lmw         r16, 12(r1)
    lfd         f31, 80(r1)
    lfd         f30, 88(r1)
    lfd         f29, 96(r1)
    lfd         f28, 104(r1)
    addi        r1, r1, 112
    blr
first_corner:
# At the seam on the left: takes the corner above
    ps_muls1    f4, f4, f29
    subf        r0, r7, r4
    ps_merge11  f31, f4, f4
    sth         r3, 0(r17)
    psq_st      f4, 0(r17), 1, 2
    sth         r0, 0(r17)
    psq_st      f6, 0(r17), 1, 3
    psq_st      f28, 0(r17), 1, 1
    psq_st      f31, 0(r17), 1, 4
    psq_st      f5, 0(r17), 0, 4
    b           after_even
last_corner:
# At the seam on the right: takes the corner below
    ps_muls1    f7, f7, f29
    add         r0, r4, r7
    ps_merge11  f31, f7, f7
    sth         r3, 0(r17)
    psq_st      f7, 0(r17), 1, 2
    sth         r0, 0(r17)
    psq_st      f9, 0(r17), 1, 3
    psq_st      f28, 0(r17), 1, 1
    psq_st      f31, 0(r17), 1, 4
    psq_st      f8, 0(r17), 0, 4
    b           after_even
    .size RS_landscapeWriteMorphMiddleRow, . - RS_landscapeWriteMorphMiddleRow
