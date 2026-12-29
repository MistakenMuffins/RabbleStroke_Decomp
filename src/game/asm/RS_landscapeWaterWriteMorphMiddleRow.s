# void RS_landscapeWaterWriteMorphMiddleRow(int x, int z, short count, int step, short edge, int morph, int morph_step, int morph_step_2, LandscapeCorner
# **corners, int *sizes, int *columns_left, int is_odd): RS_landscapeWriteMorphMiddleRow for the water: a row between two of the next level's.
#
# BUG (probably): it never looks at is_odd, so a row that begins with one of the others would come out wrong. The same functions for the ground do.
#
# morph / MAX_LANDSCAPE_MORPH is how much of the way to the next level of detail each corner has gone: 0 or less for not at all, and from
# MAX_LANDSCAPE_MORPH on it is there. edge: when it is not 0, a corner at the seam to the next level that has gone all the way is moved by that much and
# takes just one of the two corners beside it, so that it lies exactly on it. Here that can only be the first and the last corner (r25 and r24: their
# x), and z is what moves.
#
# How high the water is at a corner comes from the waves (LandscapeWaves, landscape_waves): the bits of x and z choose a number in places and one in
# blocks, and both exclusive-or'ed are the distance into heights, in bytes. How deep the water is there, times scale, is the opacity of the vertex. The
# normal is always that of flat water: its first number is -step, or twice that for a corner between two others that has gone all the way; the other two
# numbers are 0.
#
# corners has four pointers, columns_left four counts and sizes four widths; the last one of each is for this level of detail, the others for the next
# one. At the end of a row in memory a pointer goes back to its start, as these squares of corners are used in a circle. The pointers and counts are
# written back. morph goes up by morph_step after each corner, and that by morph_step_2.
#
# - r28, r27, r26: the corners of the next level above and below, and this one's own; r22, r21 and r20: how many are left in the rows of these before they go
#   back to the start; r19 and r18: how long the rows of the next level and of this one are, in bytes; r30: 2 * step
# - r5, r12, r31: LandscapeWaves::heights, places and blocks, the last two with the place's bits put into them. r11: slopes. UNUSED: never read
# - f1 to f3: this corner; f7 to f9 and f10 to f12: half of each of the two of the next level; f4 to f6: their sum, which is the middle
# - Of each three registers the first one is the height, the second one the last two numbers of the normal, the third one the shade and the opacity.
#   f26: the normal's first number, f25: twice that; f28: the part of the way; f29: 1 and 0.5; f30: LandscapeWaves::scale

    .section .text, "ax"

    .global RS_landscapeWaterWriteMorphMiddleRow
    .type RS_landscapeWaterWriteMorphMiddleRow, @function
RS_landscapeWaterWriteMorphMiddleRow:
    stwu        r1, -168(r1)
    stmw        r15, 12(r1)
    stfd        f31, 80(r1)
    stfd        f30, 88(r1)
    stfd        f29, 96(r1)
    stfd        f28, 104(r1)
    stfd        f27, 112(r1)
    stfd        f26, 120(r1)
    stfd        f25, 128(r1)
    stfd        f24, 136(r1)
    stfd        f23, 144(r1)
    stfd        f22, 152(r1)
    stfd        f21, 160(r1)
    neg         r0, r6
    stb         r0, 8(r1)
    lwz         r11, 176(r1)
    lwz         r12, 180(r1)
    lwz         r31, 184(r1)
    lwz         r28, 0(r11)
    lwz         r27, 8(r11)
    lwz         r26, 12(r11)
    lwz         r22, 0(r31)
    lwz         r21, 8(r31)
    lwz         r20, 12(r31)
    lwz         r19, 0(r12)
    lwz         r18, 12(r12)
    mulli       r19, r19, 6
    mulli       r18, r18, 6
    psq_l       f26, 8(r1), 1, 7
    add         r30, r6, r6
    lis         r16, 2048
    lis         r17, landscape_morph_row_numbers@ha
    addi        r17, r17, landscape_morph_row_numbers@l
    psq_l       f29, 0(r17), 0, 0
    ps_add      f25, f26, f26
    mr          r25, r3
    mullw       r24, r5, r6
    subf        r24, r6, r24
    add         r24, r24, r25
    mtctr       r5
    lis         r17, landscape_waves@ha
    addi        r17, r17, landscape_waves@l
    psq_l       f30, 0(r17), 1, 0
    lwz         r5, 4(r17)
    lwz         r11, 8(r17)
    lwz         r12, 12(r17)
    lwz         r31, 16(r17)
    lis         r17, GXWGFifo@ha
    addi        r17, r17, GXWGFifo@l
next_even:
# A corner between one above and one below
    srawi       r0, r8, 11
    sth         r0, 8(r1)
    sth         r0, 10(r1)
    cmpw        r8, r16
    bge         work_out_both
    rlwimi      r12, r3, 29, 27, 30
    psq_l       f31, 0(r26), 1, 1
    rlwimi      r12, r4, 1, 23, 26
    psq_l       f3, 5(r26), 1, 5
    rlwimi      r31, r3, 25, 27, 30
    rlwimi      r31, r4, 29, 23, 26
    lhz         r29, 0(r12)
    lhz         r15, 0(r31)
    xor         r29, r29, r15
    psq_lx      f1, r5, r29, 1, 2
    ps_sub      f31, f1, f31
    ps_mul      f31, f31, f30
    ps_merge00  f3, f3, f31
    ps_sub      f2, f31, f31
    cmpwi       r8, 0
    ble         write_even
work_out_both:
    subf        r4, r6, r4
    rlwimi      r12, r3, 29, 27, 30
    psq_l       f31, 0(r28), 1, 1
    rlwimi      r12, r4, 1, 23, 26
    psq_l       f9, 5(r28), 1, 3
    rlwimi      r31, r3, 25, 27, 30
    rlwimi      r31, r4, 29, 23, 26
    lhz         r29, 0(r12)
    lhz         r15, 0(r31)
    ps_muls1    f31, f31, f29
    xor         r29, r29, r15
    psq_lx      f7, r5, r29, 1, 1
    ps_sub      f31, f7, f31
    ps_mul      f31, f31, f30
    ps_merge00  f9, f9, f31
    ps_sub      f8, f31, f31
    add         r4, r4, r30
    rlwimi      r12, r3, 29, 27, 30
    psq_l       f31, 0(r27), 1, 1
    rlwimi      r12, r4, 1, 23, 26
    psq_l       f12, 5(r27), 1, 3
    rlwimi      r31, r3, 25, 27, 30
    rlwimi      r31, r4, 29, 23, 26
    lhz         r29, 0(r12)
    lhz         r15, 0(r31)
    ps_muls1    f31, f31, f29
    xor         r29, r29, r15
    psq_lx      f10, r5, r29, 1, 1
    ps_sub      f31, f10, f31
    ps_mul      f31, f31, f30
    ps_merge00  f12, f12, f31
    ps_sub      f11, f31, f31
    subf        r4, r6, r4
    ps_add      f4, f7, f10
    ps_add      f5, f8, f11
    ps_add      f6, f9, f12
    cmpw        r8, r16
    blt         even_blend
    cmpwi       r7, 0
    beq         write_middle
    cmpw        r3, r25
    beq         first_corner
    cmpw        r3, r24
    beq         last_corner
write_middle:
    sth         r3, 0(r17)
    psq_st      f4, 0(r17), 1, 6
    sth         r4, 0(r17)
    psq_st      f6, 0(r17), 0, 5
    psq_st      f25, 0(r17), 1, 7
    psq_st      f5, 0(r17), 0, 7
    b           after_even
even_blend:
    psq_l       f28, 8(r1), 0, 6
    ps_sub      f4, f4, f1
    ps_sub      f6, f6, f3
    ps_madd     f1, f4, f28, f1
    ps_madd     f3, f6, f28, f3
write_even:
    sth         r3, 0(r17)
    psq_st      f1, 0(r17), 1, 6
    sth         r4, 0(r17)
    psq_st      f3, 0(r17), 0, 5
    psq_st      f26, 0(r17), 1, 7
    psq_st      f2, 0(r17), 0, 7
after_even:
    add         r3, r3, r6
    add         r8, r8, r9
    add         r9, r9, r10
    addi        r26, r26, 6
    addic       r20, r20, -1
    bdz         done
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
    bge         work_out_both_odd
    rlwimi      r12, r3, 29, 27, 30
    psq_l       f31, 0(r26), 1, 1
    rlwimi      r12, r4, 1, 23, 26
    psq_l       f3, 5(r26), 1, 5
    rlwimi      r31, r3, 25, 27, 30
    rlwimi      r31, r4, 29, 23, 26
    lhz         r29, 0(r12)
    lhz         r15, 0(r31)
    xor         r29, r29, r15
    psq_lx      f1, r5, r29, 1, 2
    ps_sub      f31, f1, f31
    ps_mul      f31, f31, f30
    ps_merge00  f3, f3, f31
    ps_sub      f2, f31, f31
    cmpwi       r8, 0
    ble         write_odd
work_out_both_odd:
    add         r3, r3, r6
    subf        r4, r6, r4
    rlwimi      r12, r3, 29, 27, 30
    psq_l       f31, 0(r28), 1, 1
    rlwimi      r12, r4, 1, 23, 26
    psq_l       f9, 5(r28), 1, 3
    rlwimi      r31, r3, 25, 27, 30
    rlwimi      r31, r4, 29, 23, 26
    lhz         r29, 0(r12)
    lhz         r15, 0(r31)
    ps_muls1    f31, f31, f29
    xor         r29, r29, r15
    psq_lx      f7, r5, r29, 1, 1
    ps_sub      f31, f7, f31
    ps_mul      f31, f31, f30
    ps_merge00  f9, f9, f31
    ps_sub      f8, f31, f31
    subf        r3, r30, r3
    add         r4, r4, r30
    rlwimi      r12, r3, 29, 27, 30
    psq_l       f31, 0(r27), 1, 1
    rlwimi      r12, r4, 1, 23, 26
    psq_l       f12, 5(r27), 1, 3
    rlwimi      r31, r3, 25, 27, 30
    rlwimi      r31, r4, 29, 23, 26
    lhz         r29, 0(r12)
    lhz         r15, 0(r31)
    ps_muls1    f31, f31, f29
    xor         r29, r29, r15
    psq_lx      f10, r5, r29, 1, 1
    ps_sub      f31, f10, f31
    ps_mul      f31, f31, f30
    ps_merge00  f12, f12, f31
    ps_sub      f11, f31, f31
    add         r3, r3, r6
    subf        r4, r6, r4
    ps_add      f4, f7, f10
    ps_add      f5, f8, f11
    ps_add      f6, f9, f12
    cmpw        r8, r16
    blt         odd_blend
    sth         r3, 0(r17)
    psq_st      f4, 0(r17), 1, 6
    sth         r4, 0(r17)
    psq_st      f6, 0(r17), 0, 5
    psq_st      f25, 0(r17), 1, 7
    psq_st      f5, 0(r17), 0, 7
    b           after_odd
odd_blend:
    psq_l       f28, 8(r1), 0, 6
    ps_sub      f4, f4, f1
    ps_sub      f6, f6, f3
    ps_madd     f1, f4, f28, f1
    ps_madd     f3, f6, f28, f3
write_odd:
    sth         r3, 0(r17)
    psq_st      f1, 0(r17), 1, 6
    sth         r4, 0(r17)
    psq_st      f3, 0(r17), 0, 5
    psq_st      f26, 0(r17), 1, 7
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
    lwz         r11, 176(r1)
    lwz         r31, 184(r1)
    stw         r28, 0(r11)
    stw         r27, 8(r11)
    stw         r26, 12(r11)
    stw         r22, 0(r31)
    stw         r21, 8(r31)
    stw         r20, 12(r31)
    lmw         r15, 12(r1)
    lfd         f31, 80(r1)
    lfd         f30, 88(r1)
    lfd         f29, 96(r1)
    lfd         f28, 104(r1)
    lfd         f27, 112(r1)
    lfd         f26, 120(r1)
    lfd         f25, 128(r1)
    lfd         f24, 136(r1)
    lfd         f23, 144(r1)
    lfd         f22, 152(r1)
    lfd         f21, 160(r1)
    addi        r1, r1, 168
    blr
first_corner:
# At the seam on the left: takes the corner above
    subf        r0, r7, r4
    sth         r3, 0(r17)
    psq_st      f7, 0(r17), 1, 2
    sth         r0, 0(r17)
    psq_st      f9, 0(r17), 0, 3
    psq_st      f26, 0(r17), 1, 4
    psq_st      f8, 0(r17), 0, 4
    b           after_even
last_corner:
# At the seam on the right: takes the corner below
    add         r0, r4, r7
    sth         r3, 0(r17)
    psq_st      f10, 0(r17), 1, 2
    sth         r0, 0(r17)
    psq_st      f12, 0(r17), 0, 3
    psq_st      f26, 0(r17), 1, 4
    psq_st      f11, 0(r17), 0, 4
    b           after_even
    .size RS_landscapeWaterWriteMorphMiddleRow, . - RS_landscapeWaterWriteMorphMiddleRow
