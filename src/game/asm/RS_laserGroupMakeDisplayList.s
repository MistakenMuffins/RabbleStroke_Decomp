# unsigned int RS_laserGroupMakeDisplayList(unsigned int used, const Laser *lasers, void *list, float far_distance, const Matrix34 *view_matrix, const
# ViewCamera *camera): makes the part of a display list that draws the lasers of a group in one view, and returns its length in bytes, a multiple of 32.
# used: one bit for each laser.
#
# For each laser it brings the position and the direction into the camera's space, asks RS_cameraSeesSphere whether a sphere around its middle is in view (the
# center goes through the locked cache), and writes: which texture it takes (one for each color of a laser), its alpha, and a flat rectangle that turns
# to the camera around its length. A laser far away is drawn wider: from a tenth of far_distance on, up to 10 times at the end. It writes
# LASER_CORNERS_SIZE bytes for each laser.
#
# - r26: used; r27: the laser; r28: list; r30: the bit; r31: where it wrote last; r24: camera; r25: where it returns to; r29: the table laser_draw_numbers
# - f26 to f31: the matrix; f17: far_distance; f25 and f24: the position; f21 and f20: the direction; f23 and f22: the other end
#
# The table in front of it, laser_draw_numbers, is data.

    .section .text, "ax"

    .global RS_laserGroupMakeDisplayList
    .type RS_laserGroupMakeDisplayList, @function
RS_laserGroupMakeDisplayList:
    cmpwi       r3, 0
    beqlr
    stwu        r1, -328(r1)
    stmw        r24, 8(r1)
    mflr        r25
    stfd        f14, 40(r1)
    stfd        f15, 48(r1)
    stfd        f16, 56(r1)
    stfd        f17, 64(r1)
    stfd        f18, 72(r1)
    stfd        f19, 80(r1)
    stfd        f20, 88(r1)
    stfd        f21, 96(r1)
    stfd        f22, 104(r1)
    stfd        f23, 112(r1)
    stfd        f24, 120(r1)
    stfd        f25, 128(r1)
    stfd        f26, 136(r1)
    stfd        f27, 144(r1)
    stfd        f28, 152(r1)
    stfd        f29, 160(r1)
    stfd        f30, 168(r1)
    stfd        f31, 176(r1)
    psq_st      f14, 184(r1), 0, 0
    psq_st      f15, 192(r1), 0, 0
    psq_st      f16, 200(r1), 0, 0
    psq_st      f17, 208(r1), 0, 0
    psq_st      f18, 216(r1), 0, 0
    psq_st      f19, 224(r1), 0, 0
    psq_st      f20, 232(r1), 0, 0
    psq_st      f21, 240(r1), 0, 0
    psq_st      f22, 248(r1), 0, 0
    psq_st      f23, 256(r1), 0, 0
    psq_st      f24, 264(r1), 0, 0
    psq_st      f25, 272(r1), 0, 0
    psq_st      f26, 280(r1), 0, 0
    psq_st      f27, 288(r1), 0, 0
    psq_st      f28, 296(r1), 0, 0
    psq_st      f29, 304(r1), 0, 0
    psq_st      f30, 312(r1), 0, 0
    psq_st      f31, 320(r1), 0, 0
    li          r30, 1
    mr          r26, r3
    fmr         f17, f1
    addi        r31, r5, -4
    mr          r28, r5
    mr          r27, r4
    mr          r24, r7
    lis         r29, laser_draw_numbers@h
    ori         r29, r29, laser_draw_numbers@l
    psq_l       f31, 0(r6), 0, 0
    psq_l       f30, 8(r6), 0, 0
    psq_l       f29, 16(r6), 0, 0
    psq_l       f28, 24(r6), 0, 0
    psq_l       f27, 32(r6), 0, 0
    psq_l       f26, 40(r6), 0, 0
next_laser:
    and.        r0, r26, r30
    beq         after_laser
    psq_l       f19, 32(r27), 0, 0          # position
    psq_l       f18, 40(r27), 1, 0
    ps_mul      f7, f19, f31
    ps_mul      f6, f19, f29
    ps_mul      f5, f19, f27
    ps_madd     f7, f18, f30, f7
    lfs         f16, 4(r29)
    ps_madd     f6, f18, f28, f6
    psq_l       f19, 44(r27), 0, 0          # direction
    ps_madd     f5, f18, f26, f5
    lfs         f18, 52(r27)
    ps_sum0     f25, f7, f6, f7
    ps_sum0     f24, f5, f5, f5
    ps_merge00  f18, f18, f16
    ps_sum1     f25, f6, f25, f25
    ps_mul      f7, f19, f31
    ps_mul      f6, f19, f29
    ps_mul      f5, f19, f27
    ps_madd     f7, f18, f30, f7
    ps_madd     f6, f18, f28, f6
    ps_madd     f5, f18, f26, f5
    lfs         f14, 72(r27)                # shown_length
    ps_sum0     f21, f7, f6, f7
    lfs         f15, 0(r29)
    ps_sum0     f20, f5, f5, f5
    ps_neg      f16, f14
    ps_sum1     f21, f6, f21, f21
# The middle, and half of the length as the radius. position is the front end
    fmuls       f1, f14, f15
    fmuls       f15, f15, f16
    lis         r4, 0xE000
    ps_madds0   f19, f21, f15, f25
    fmadds      f18, f20, f15, f24
    psq_st      f19, 0(r4), 0, 0
    mr          r3, r24
    stfs        f18, 8(r4)
    bl          RS_cameraSeesSphere
    cmpwi       r3, 0
    beq         after_laser
# The direction across the laser as the camera sees it, with a length of 1
    ps_madds0   f23, f21, f16, f25
    fmadds      f22, f20, f16, f24
    ps_merge00  f15, f20, f21
    ps_merge10  f14, f25, f24
    ps_merge10  f16, f21, f20
    ps_merge00  f13, f24, f25
    ps_mul      f19, f15, f14
    ps_msub     f19, f16, f13, f19
    ps_mul      f16, f19, f19
    lfs         f12, 76(r27)                # nearest_distance
    lfs         f11, 8(r29)
    ps_sum0     f16, f16, f16, f16
    fdivs       f12, f12, f17
    lfs         f14, 12(r29)
    frsqrte     f8, f16
    lfs         f13, 16(r29)
# The commands for the graphics chip, and the four corners with their places in the texture. 0x61 sets a register: 0x28 says which texture the first color
# stage takes, that is Laser::color. 0x10 sets one of the numbers for the vertices: 0x100c is the material's color, where only alpha is not 0. 0x80 is
# PRIMITIVE_QUADS, with 4 corners. The words do not end where the commands do, so some of them are halves of two
    fsubs       f10, f11, f12
    lfs         f9, 68(r27)                 # width
    fsel        f12, f10, f12, f11
    ps_muls0    f19, f19, f8
    fsubs       f16, f12, f14
    lbz         r8, 3(r27)                  # color
    lis         r0, 0x6128
    fmadds      f16, f16, f13, f11
    stwu        r0, 4(r31)
    lis         r0, 0x4010                  # 0x40 turns the texture on
    rlwimi      r0, r8, 24, 5, 7
    fsubs       f14, f16, f11
    lbz         r8, 8(r27)                  # alpha
    lis         r9, 0x100c
    stwu        r0, 4(r31)
    fsel        f16, f14, f16, f11
    stwu        r9, 4(r31)
    li          r0, 0x80
    sthu        r8, 4(r31)
    fmuls       f16, f16, f9
    stwu        r0, 2(r31)
    li          r0, 4
    sthu        r0, 4(r31)
    lfs         f15, 4(r29)
    ps_madd     f11, f19, f16, f25
    lfs         f13, 60(r27)                # hidden_share
    ps_madd     f10, f19, f16, f23
    lfs         f14, 8(r29)
    ps_nmsub    f9, f19, f16, f23
    lfs         f12, 64(r27)                # shown_share
    ps_merge00  f18, f13, f15
    ps_nmsub    f8, f19, f16, f25
    ps_merge00  f19, f12, f15
    psq_stu     f11, 2(r31), 0, 0
    stfsu       f24, 8(r31)
    psq_stu     f18, 4(r31), 0, 7
    psq_stu     f10, 4(r31), 0, 0
    stfsu       f22, 8(r31)
    ps_merge00  f12, f12, f14
    psq_stu     f19, 4(r31), 0, 7
    psq_stu     f9, 4(r31), 0, 0
    stfsu       f22, 8(r31)
    ps_merge00  f13, f13, f14
    psq_stu     f12, 4(r31), 0, 7
    psq_stu     f8, 4(r31), 0, 0
    stfsu       f24, 8(r31)
    psq_stu     f13, 4(r31), 0, 7
after_laser:
    slwi.       r30, r30, 1
    addi        r27, r27, 120               # the size of a Laser
    bne-        next_laser
# Fills up with 0 to a multiple of 32
    addi        r31, r31, 4
    andi.       r0, r31, 31
    beq         is_aligned
    li          r8, 32
    subf        r0, r0, r8
    addi        r31, r31, -1
    mtctr       r0
    li          r0, 0
next_zero:
    stbu        r0, 1(r31)
    bdnz-       next_zero
    addi        r31, r31, 1
is_aligned:
    subf        r3, r28, r31
    psq_l       f14, 184(r1), 0, 0
    psq_l       f15, 192(r1), 0, 0
    psq_l       f16, 200(r1), 0, 0
    psq_l       f17, 208(r1), 0, 0
    psq_l       f18, 216(r1), 0, 0
    psq_l       f19, 224(r1), 0, 0
    psq_l       f20, 232(r1), 0, 0
    psq_l       f21, 240(r1), 0, 0
    psq_l       f22, 248(r1), 0, 0
    psq_l       f23, 256(r1), 0, 0
    psq_l       f24, 264(r1), 0, 0
    psq_l       f25, 272(r1), 0, 0
    psq_l       f26, 280(r1), 0, 0
    psq_l       f27, 288(r1), 0, 0
    psq_l       f28, 296(r1), 0, 0
    psq_l       f29, 304(r1), 0, 0
    psq_l       f30, 312(r1), 0, 0
    psq_l       f31, 320(r1), 0, 0
    lfd         f14, 40(r1)
    lfd         f15, 48(r1)
    lfd         f16, 56(r1)
    lfd         f17, 64(r1)
    lfd         f18, 72(r1)
    lfd         f19, 80(r1)
    lfd         f20, 88(r1)
    lfd         f21, 96(r1)
    lfd         f22, 104(r1)
    lfd         f23, 112(r1)
    lfd         f24, 120(r1)
    lfd         f25, 128(r1)
    lfd         f26, 136(r1)
    lfd         f27, 144(r1)
    lfd         f28, 152(r1)
    lfd         f29, 160(r1)
    lfd         f30, 168(r1)
    lfd         f31, 176(r1)
    mtlr        r25
    lmw         r24, 8(r1)
    addi        r1, r1, 328
    blr
    .size RS_laserGroupMakeDisplayList, . - RS_laserGroupMakeDisplayList
