# void RS_meshMixMatrices(const ModelNodeMix *items, unsigned int count, Matrix34 *node_matrices, Matrix34 *binds, Matrix34 *bind, Matrix34 *result): makes
# count matrices, each from several nodes, for vertices that the processor moves. The same as RS_drawMatricesAddMixed, with the same float registers, but the
# matrix that is applied last is the parameter bind, the results are only the matrices themselves and go to result, and without pairs a result is the
# matrix that changes nothing.

    .section .text, "ax"

    .global RS_meshMixMatrices
    .type RS_meshMixMatrices, @function
RS_meshMixMatrices:
    stwu        r1, -296(r1)
    stmw        r21, 8(r1)
    stfd        f14, 56(r1)
    stfd        f15, 64(r1)
    stfd        f16, 72(r1)
    stfd        f17, 80(r1)
    stfd        f18, 88(r1)
    stfd        f19, 96(r1)
    stfd        f20, 104(r1)
    stfd        f21, 112(r1)
    stfd        f22, 120(r1)
    stfd        f23, 128(r1)
    stfd        f24, 136(r1)
    stfd        f25, 144(r1)
    stfd        f26, 152(r1)
    stfd        f27, 160(r1)
    stfd        f28, 168(r1)
    psq_st      f14, 176(r1), 0, 0
    psq_st      f15, 184(r1), 0, 0
    psq_st      f16, 192(r1), 0, 0
    psq_st      f17, 200(r1), 0, 0
    psq_st      f18, 208(r1), 0, 0
    psq_st      f19, 216(r1), 0, 0
    psq_st      f20, 224(r1), 0, 0
    psq_st      f21, 232(r1), 0, 0
    psq_st      f22, 240(r1), 0, 0
    psq_st      f23, 248(r1), 0, 0
    psq_st      f24, 256(r1), 0, 0
    psq_st      f25, 264(r1), 0, 0
    psq_st      f26, 272(r1), 0, 0
    psq_st      f27, 280(r1), 0, 0
    psq_st      f28, 288(r1), 0, 0
    lis         r27, lbl_8003A934@ha
    addi        r27, r27, lbl_8003A934@l
    psq_l       f26, 0(r27), 0, 0
    lis         r27, lbl_8003A93C@ha
    lfs         f27, lbl_8003A93C@l(r27)    # 0. UNUSED: never read here
next_matrix:
    lhz         r11, 2(r3)                  # node_count
    lwz         r28, 4(r3)                  # nodes
    cmpwi       r11, 2
    cmpwi       cr1, r11, 1
    beq         two_pairs
    blt         cr1, no_pairs
    beq         cr1, one_pair
    lhz         r23, 0(r28)
    lhz         r24, 2(r28)
    slwi        r27, r23, 4
    slwi        r23, r23, 5
    slwi        r30, r24, 4
    slwi        r24, r24, 5
    add         r23, r23, r27
    add         r24, r24, r30
    add         r23, r23, r5
    psq_l       f2, -48(r23), 0, 0
    add         r24, r24, r6
    psq_l       f3, -40(r23), 0, 0
    addi        r11, r11, -1
    psq_l       f4, -32(r23), 0, 0
    lfs         f0, 4(r28)
    psq_l       f5, -24(r23), 0, 0
    addi        r28, r28, 8
    psq_l       f6, -16(r23), 0, 0
    mtctr       r11
    psq_l       f7, -8(r23), 0, 0
    psq_l       f8, 0(r24), 0, 0
    psq_l       f9, 8(r24), 0, 0
    ps_muls0    f14, f8, f2
    ps_muls0    f15, f9, f2
    psq_l       f10, 16(r24), 0, 0
    ps_muls0    f16, f8, f4
    psq_l       f11, 24(r24), 0, 0
    ps_muls0    f17, f9, f4
    psq_l       f12, 32(r24), 0, 0
    ps_muls0    f18, f8, f6
    psq_l       f13, 40(r24), 0, 0
    ps_muls0    f19, f9, f6
    lhz         r24, 2(r28)
    ps_madds1   f14, f10, f2, f14
    lhz         r23, 0(r28)
    ps_madds1   f15, f11, f2, f15
    slwi        r27, r23, 4
    ps_madds1   f16, f10, f4, f16
    slwi        r23, r23, 5
    slwi        r30, r24, 4
    ps_madds1   f17, f11, f4, f17
    slwi        r24, r24, 5
    ps_madds1   f18, f10, f6, f18
    add         r23, r23, r27
    ps_madds1   f19, f11, f6, f19
    add         r24, r24, r30
    ps_madds0   f14, f12, f3, f14
    add         r23, r23, r5
    ps_madds0   f15, f13, f3, f15
    add         r24, r24, r6
    ps_madds0   f16, f12, f5, f16
    ps_madds0   f17, f13, f5, f17
    ps_madds0   f18, f12, f7, f18
    ps_madds0   f19, f13, f7, f19
    ps_madds1   f15, f26, f3, f15
    ps_madds1   f17, f26, f5, f17
    ps_madds1   f19, f26, f7, f19
    ps_muls0    f14, f14, f0
    psq_l       f8, 0(r24), 0, 0
    ps_muls0    f15, f15, f0
    psq_l       f9, 8(r24), 0, 0
    ps_muls0    f16, f16, f0
    psq_l       f10, 16(r24), 0, 0
    ps_muls0    f17, f17, f0
    psq_l       f11, 24(r24), 0, 0
    ps_muls0    f18, f18, f0
    psq_l       f12, 32(r24), 0, 0
    ps_muls0    f19, f19, f0
    psq_l       f13, 40(r24), 0, 0
next_pair:
    # Makes the matrix of one pair, and reads the numbers of the next one at the same time
    psq_l       f2, -48(r23), 0, 0
    lfs         f0, 4(r28)
    psq_l       f3, -40(r23), 0, 0
    addi        r28, r28, 8
    psq_l       f4, -32(r23), 0, 0
    psq_l       f5, -24(r23), 0, 0
    psq_l       f6, -16(r23), 0, 0
    psq_l       f7, -8(r23), 0, 0
    ps_muls0    f20, f8, f2
    lhz         r23, 0(r28)
    ps_muls0    f21, f9, f2
    lhz         r24, 2(r28)
    ps_muls0    f22, f8, f4
    slwi        r27, r23, 4
    ps_muls0    f23, f9, f4
    slwi        r23, r23, 5
    ps_muls0    f24, f8, f6
    slwi        r30, r24, 4
    ps_muls0    f25, f9, f6
    slwi        r24, r24, 5
    ps_madds1   f20, f10, f2, f20
    add         r23, r23, r27
    ps_madds1   f21, f11, f2, f21
    add         r24, r24, r30
    ps_madds1   f22, f10, f4, f22
    add         r23, r23, r5
    ps_madds1   f23, f11, f4, f23
    add         r24, r24, r6
    ps_madds1   f24, f10, f6, f24
    ps_madds1   f25, f11, f6, f25
    ps_madds0   f20, f12, f3, f20
    ps_madds0   f21, f13, f3, f21
    ps_madds0   f22, f12, f5, f22
    ps_madds0   f23, f13, f5, f23
    ps_madds0   f24, f12, f7, f24
    ps_madds0   f25, f13, f7, f25
    ps_madds1   f21, f26, f3, f21
    ps_madds1   f23, f26, f5, f23
    ps_madds1   f25, f26, f7, f25
    bdz         last_pair
    ps_madds0   f14, f20, f0, f14
    psq_l       f8, 0(r24), 0, 0
    ps_madds0   f15, f21, f0, f15
    psq_l       f9, 8(r24), 0, 0
    ps_madds0   f16, f22, f0, f16
    psq_l       f10, 16(r24), 0, 0
    ps_madds0   f17, f23, f0, f17
    psq_l       f11, 24(r24), 0, 0
    ps_madds0   f18, f24, f0, f18
    psq_l       f12, 32(r24), 0, 0
    ps_madds0   f19, f25, f0, f19
    psq_l       f13, 40(r24), 0, 0
    b           next_pair
last_pair:
    # Adds the last one, and applies bind to the sum
    ps_madds0   f14, f20, f0, f14
    psq_l       f2, 0(r7), 0, 0
    ps_madds0   f15, f21, f0, f15
    psq_l       f3, 8(r7), 0, 0
    ps_madds0   f16, f22, f0, f16
    psq_l       f4, 16(r7), 0, 0
    ps_madds0   f17, f23, f0, f17
    psq_l       f5, 24(r7), 0, 0
    ps_madds0   f18, f24, f0, f18
    psq_l       f6, 32(r7), 0, 0
    ps_madds0   f19, f25, f0, f19
    psq_l       f7, 40(r7), 0, 0
    ps_muls0    f20, f14, f2
    ps_muls0    f21, f15, f2
    ps_muls0    f22, f14, f4
    ps_muls0    f23, f15, f4
    ps_muls0    f24, f14, f6
    ps_muls0    f25, f15, f6
    ps_madds1   f20, f16, f2, f20
    ps_madds1   f21, f17, f2, f21
    ps_madds1   f22, f16, f4, f22
    ps_madds1   f23, f17, f4, f23
    ps_madds1   f24, f16, f6, f24
    ps_madds1   f25, f17, f6, f25
    ps_madds0   f20, f18, f3, f20
    ps_madds0   f21, f19, f3, f21
    ps_madds0   f22, f18, f5, f22
    ps_madds0   f23, f19, f5, f23
    ps_madds0   f24, f18, f7, f24
    ps_madds0   f25, f19, f7, f25
    ps_madds1   f21, f26, f3, f21
    ps_madds1   f23, f26, f5, f23
    ps_madds1   f25, f26, f7, f25
    b           store
no_pairs:
    # The matrix that changes nothing, from the 0 and the 1 in f26
    ps_merge10  f20, f26, f26
    ps_merge00  f21, f26, f26
    ps_merge01  f22, f26, f26
    ps_merge00  f23, f26, f26
    ps_merge00  f24, f26, f26
    ps_merge10  f25, f26, f26
    b           store
one_pair:
    lhz         r23, 0(r28)
    lhz         r24, 2(r28)
    slwi        r27, r23, 4
    slwi        r23, r23, 5
    slwi        r30, r24, 4
    slwi        r24, r24, 5
    add         r23, r23, r27
    add         r24, r24, r30
    add         r23, r23, r5
    add         r24, r24, r6
    psq_l       f2, -48(r23), 0, 0
    psq_l       f4, -32(r23), 0, 0
    psq_l       f6, -16(r23), 0, 0
    psq_l       f8, 0(r24), 0, 0
    psq_l       f9, 8(r24), 0, 0
    ps_muls0    f14, f8, f2
    psq_l       f10, 16(r24), 0, 0
    ps_muls0    f15, f9, f2
    psq_l       f11, 24(r24), 0, 0
    ps_muls0    f16, f8, f4
    psq_l       f12, 32(r24), 0, 0
    ps_muls0    f17, f9, f4
    psq_l       f13, 40(r24), 0, 0
    ps_muls0    f18, f8, f6
    psq_l       f3, -40(r23), 0, 0
    ps_muls0    f19, f9, f6
    psq_l       f5, -24(r23), 0, 0
    ps_madds1   f14, f10, f2, f14
    psq_l       f7, -8(r23), 0, 0
    ps_madds1   f15, f11, f2, f15
    ps_madds1   f16, f10, f4, f16
    ps_madds1   f17, f11, f4, f17
    ps_madds1   f18, f10, f6, f18
    ps_madds1   f19, f11, f6, f19
    ps_madds0   f14, f12, f3, f14
    ps_madds0   f15, f13, f3, f15
    ps_madds0   f16, f12, f5, f16
    ps_madds0   f17, f13, f5, f17
    psq_l       f8, 0(r7), 0, 0
    ps_madds0   f18, f12, f7, f18
    psq_l       f9, 8(r7), 0, 0
    ps_madds0   f19, f13, f7, f19
    psq_l       f10, 16(r7), 0, 0
    ps_madds1   f15, f26, f3, f15
    psq_l       f11, 24(r7), 0, 0
    ps_madds1   f17, f26, f5, f17
    psq_l       f12, 32(r7), 0, 0
    ps_madds1   f19, f26, f7, f19
    psq_l       f13, 40(r7), 0, 0
    ps_muls0    f20, f14, f8
    ps_muls0    f21, f15, f8
    ps_muls0    f22, f14, f10
    ps_muls0    f23, f15, f10
    ps_muls0    f24, f14, f12
    ps_muls0    f25, f15, f12
    ps_madds1   f20, f16, f8, f20
    ps_madds1   f21, f17, f8, f21
    ps_madds1   f22, f16, f10, f22
    ps_madds1   f23, f17, f10, f23
    ps_madds1   f24, f16, f12, f24
    ps_madds1   f25, f17, f12, f25
    ps_madds0   f20, f18, f9, f20
    ps_madds0   f21, f19, f9, f21
    ps_madds0   f22, f18, f11, f22
    ps_madds0   f23, f19, f11, f23
    ps_madds0   f24, f18, f13, f24
    ps_madds0   f25, f19, f13, f25
    ps_madds1   f21, f26, f9, f21
    ps_madds1   f23, f26, f11, f23
    ps_madds1   f25, f26, f13, f25
    b           store
two_pairs:
    lhz         r23, 0(r28)
    lhz         r24, 2(r28)
    slwi        r27, r23, 4
    slwi        r23, r23, 5
    add         r23, r23, r27
    add         r23, r23, r5
    psq_l       f2, -48(r23), 0, 0
    slwi        r30, r24, 4
    psq_l       f3, -40(r23), 0, 0
    slwi        r24, r24, 5
    psq_l       f4, -32(r23), 0, 0
    add         r24, r24, r30
    psq_l       f5, -24(r23), 0, 0
    add         r24, r24, r6
    psq_l       f8, 0(r24), 0, 0
    psq_l       f9, 8(r24), 0, 0
    psq_l       f6, -16(r23), 0, 0
    ps_muls0    f14, f8, f2
    psq_l       f7, -8(r23), 0, 0
    ps_muls0    f15, f9, f2
    psq_l       f10, 16(r24), 0, 0
    ps_muls0    f16, f8, f4
    psq_l       f11, 24(r24), 0, 0
    ps_muls0    f17, f9, f4
    psq_l       f12, 32(r24), 0, 0
    ps_muls0    f18, f8, f6
    psq_l       f13, 40(r24), 0, 0
    ps_muls0    f19, f9, f6
    lfs         f0, 4(r28)
    ps_madds1   f14, f10, f2, f14
    lhz         r25, 8(r28)
    ps_madds1   f15, f11, f2, f15
    ps_madds1   f16, f10, f4, f16
    lhz         r26, 10(r28)
    ps_madds1   f17, f11, f4, f17
    slwi        r27, r25, 4
    ps_madds1   f18, f10, f6, f18
    slwi        r25, r25, 5
    ps_madds1   f19, f11, f6, f19
    ps_madds0   f14, f12, f3, f14
    add         r25, r25, r27
    ps_madds0   f15, f13, f3, f15
    ps_madds0   f16, f12, f5, f16
    add         r25, r25, r5
    ps_madds0   f17, f13, f5, f17
    slwi        r27, r26, 4
    ps_madds0   f18, f12, f7, f18
    slwi        r26, r26, 5
    ps_madds0   f19, f13, f7, f19
    psq_l       f2, -48(r25), 0, 0
    ps_madds1   f15, f26, f3, f15
    add         r26, r26, r27
    ps_madds1   f17, f26, f5, f17
    psq_l       f4, -32(r25), 0, 0
    ps_madds1   f19, f26, f7, f19
    add         r26, r26, r6
    psq_l       f8, 0(r26), 0, 0
    psq_l       f9, 8(r26), 0, 0
    psq_l       f6, -16(r25), 0, 0
    ps_muls0    f20, f8, f2
    psq_l       f5, -24(r25), 0, 0
    ps_muls0    f21, f9, f2
    psq_l       f7, -8(r25), 0, 0
    ps_muls0    f22, f8, f4
    psq_l       f10, 16(r26), 0, 0
    ps_muls0    f23, f9, f4
    psq_l       f11, 24(r26), 0, 0
    ps_muls0    f24, f8, f6
    psq_l       f12, 32(r26), 0, 0
    ps_muls0    f25, f9, f6
    psq_l       f13, 40(r26), 0, 0
    ps_madds1   f20, f10, f2, f20
    psq_l       f3, -40(r25), 0, 0
    ps_madds1   f21, f11, f2, f21
    lfs         f1, 12(r28)
    ps_madds1   f22, f10, f4, f22
    ps_madds1   f23, f11, f4, f23
    ps_madds1   f24, f10, f6, f24
    ps_madds1   f25, f11, f6, f25
    ps_madds0   f20, f12, f3, f20
    ps_madds0   f21, f13, f3, f21
    ps_madds0   f22, f12, f5, f22
    ps_madds0   f23, f13, f5, f23
    ps_madds0   f24, f12, f7, f24
    ps_madds0   f25, f13, f7, f25
    ps_madds1   f21, f26, f3, f21
    ps_madds1   f23, f26, f5, f23
    ps_madds1   f25, f26, f7, f25
    ps_muls0    f14, f14, f0
    psq_l       f2, 0(r7), 0, 0
    ps_muls0    f15, f15, f0
    psq_l       f3, 8(r7), 0, 0
    ps_muls0    f16, f16, f0
    psq_l       f4, 16(r7), 0, 0
    ps_muls0    f17, f17, f0
    psq_l       f5, 24(r7), 0, 0
    ps_muls0    f18, f18, f0
    psq_l       f6, 32(r7), 0, 0
    ps_muls0    f19, f19, f0
    psq_l       f7, 40(r7), 0, 0
    ps_madds0   f14, f20, f1, f14
    ps_madds0   f15, f21, f1, f15
    ps_madds0   f16, f22, f1, f16
    ps_madds0   f17, f23, f1, f17
    ps_madds0   f18, f24, f1, f18
    ps_madds0   f19, f25, f1, f19
    ps_muls0    f20, f14, f2
    ps_muls0    f21, f15, f2
    ps_muls0    f22, f14, f4
    ps_muls0    f23, f15, f4
    ps_muls0    f24, f14, f6
    ps_muls0    f25, f15, f6
    ps_madds1   f20, f16, f2, f20
    ps_madds1   f21, f17, f2, f21
    ps_madds1   f22, f16, f4, f22
    ps_madds1   f23, f17, f4, f23
    ps_madds1   f24, f16, f6, f24
    ps_madds1   f25, f17, f6, f25
    ps_madds0   f20, f18, f3, f20
    ps_madds0   f21, f19, f3, f21
    ps_madds0   f22, f18, f5, f22
    ps_madds0   f23, f19, f5, f23
    ps_madds0   f24, f18, f7, f24
    ps_madds0   f25, f19, f7, f25
    ps_madds1   f21, f26, f3, f21
    ps_madds1   f23, f26, f5, f23
    ps_madds1   f25, f26, f7, f25
store:
    psq_st      f20, 0(r8), 0, 0
    psq_st      f21, 8(r8), 0, 0
    psq_st      f22, 16(r8), 0, 0
    psq_st      f23, 24(r8), 0, 0
    psq_st      f24, 32(r8), 0, 0
    psq_st      f25, 40(r8), 0, 0
    addic.      r4, r4, -1
    addi        r8, r8, 48
    addi        r3, r3, 8
    bne-        next_matrix
    psq_l       f14, 176(r1), 0, 0
    psq_l       f15, 184(r1), 0, 0
    psq_l       f16, 192(r1), 0, 0
    psq_l       f17, 200(r1), 0, 0
    psq_l       f18, 208(r1), 0, 0
    psq_l       f19, 216(r1), 0, 0
    psq_l       f20, 224(r1), 0, 0
    psq_l       f21, 232(r1), 0, 0
    psq_l       f22, 240(r1), 0, 0
    psq_l       f23, 248(r1), 0, 0
    psq_l       f24, 256(r1), 0, 0
    psq_l       f25, 264(r1), 0, 0
    psq_l       f26, 272(r1), 0, 0
    psq_l       f27, 280(r1), 0, 0
    psq_l       f28, 288(r1), 0, 0
    lfd         f14, 56(r1)
    lfd         f15, 64(r1)
    lfd         f16, 72(r1)
    lfd         f17, 80(r1)
    lfd         f18, 88(r1)
    lfd         f19, 96(r1)
    lfd         f20, 104(r1)
    lfd         f21, 112(r1)
    lfd         f22, 120(r1)
    lfd         f23, 128(r1)
    lfd         f24, 136(r1)
    lfd         f25, 144(r1)
    lfd         f26, 152(r1)
    lfd         f27, 160(r1)
    lfd         f28, 168(r1)
    lmw         r21, 8(r1)
    addi        r1, r1, 296
    blr
    .size RS_meshMixMatrices, . - RS_meshMixMatrices
