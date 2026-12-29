# int RS_rayHitsGrownTurnedBox(const Vec3 *start, const Vec3 *direction, float length, float radius, const Vec3 *axes, const Vec3 *center, const Vec3
# *half_size, TurnedBoxHit *hit): RS_rayHitsGrownBox for a box that is turned. It brings start and direction into the space of the box first, and leaves
# them in hit.
#
# The place along the line where it enters each of the three pairs of sides is worked out for x and y at once, then for z. It enters the box where the
# last one of them is. A direction of nearly 0 counts as -1e-30 there. The table grown_box_numbers has 0.5, that number, 2, and the numbers of the sides: 1
# to 3, and -1 to -3 for the opposite ones.

    .section .text, "ax"

    .global RS_rayHitsGrownTurnedBox
    .type RS_rayHitsGrownTurnedBox, @function
RS_rayHitsGrownTurnedBox:
    ps_merge00  f0, f2, f2
    psq_l       f2, 0(r3), 0, 0
    psq_l       f6, 0(r4), 0, 0
    psq_l       f3, 8(r3), 1, 0
    psq_l       f7, 8(r4), 1, 0
    psq_l       f4, 0(r6), 0, 0
    psq_l       f10, 8(r6), 1, 0
    ps_sub      f2, f2, f4
    ps_sub      f3, f3, f10
    psq_l       f4, 0(r5), 0, 0
    psq_l       f5, 8(r5), 0, 0
    psq_l       f11, 16(r5), 0, 0
    psq_l       f12, 24(r5), 0, 0
    psq_l       f13, 28(r5), 0, 0
    ps_merge01  f8, f4, f5
    ps_merge10  f9, f4, f11
    ps_merge01  f5, f5, f11
    ps_muls0    f4, f8, f2
    ps_muls0    f10, f8, f6
    ps_muls0    f8, f12, f2
    ps_muls0    f11, f12, f6
    ps_madds1   f4, f9, f2, f4
    ps_madds1   f10, f9, f6, f10
    ps_madds1   f8, f13, f2, f8
    ps_madds1   f11, f13, f6, f11
    ps_madds0   f2, f5, f3, f4
    ps_madds0   f6, f5, f7, f10
    ps_madds1   f3, f3, f13, f8
    ps_madds1   f7, f7, f13, f11
    psq_st      f2, 4(r8), 0, 0
    psq_st      f3, 12(r8), 1, 0
    psq_st      f6, 16(r8), 0, 0
    psq_st      f7, 24(r8), 1, 0
# From here on the same as RS_rayHitsGrownBox
    ps_madds0   f4, f6, f1, f2
    li          r3, 0
    psq_l       f10, 0(r7), 0, 0
    ps_sel      f12, f6, f4, f2
    ps_neg      f8, f10
    ps_sub      f8, f8, f0
    ps_add      f10, f10, f0
    ps_sel      f13, f6, f2, f4
    ps_cmpo0    cr0, f12, f8
    ps_cmpo1    cr1, f12, f8
    psq_l       f11, 8(r7), 1, 0
    ps_neg      f9, f11
    ps_madds0   f5, f7, f1, f3
    blelr
    ps_sub      f9, f9, f0
    blelr       cr1
    ps_cmpo0    cr0, f13, f10
    ps_cmpo1    cr1, f13, f10
    ps_sub      f4, f12, f12
    bgelr
    ps_add      f11, f11, f0
    bgelr       cr1
    ps_sel      f12, f7, f5, f3
    ps_sel      f13, f7, f3, f5
    lis         r9, grown_box_numbers@ha
    ps_cmpo0    cr6, f6, f4
    ps_cmpo0    cr0, f12, f9
    ps_cmpo0    cr1, f13, f11
    addi        r9, r9, grown_box_numbers@l
    ps_cmpo1    cr7, f6, f4
    blelr
    bgelr       cr1
    ps_nabs     f6, f6
    psq_l       f12, 0(r9), 0, 0
    psq_l       f5, 8(r9), 0, 0
    ps_muls0    f6, f6, f1
    ps_mul      f10, f10, f12
    ps_sub      f0, f6, f5
    ps_muls0    f7, f7, f1
    ps_nmsub    f1, f8, f12, f10
    ps_sel      f6, f0, f5, f6
    ps_madd     f0, f8, f12, f10
    ps_sub      f2, f2, f0
    ps_res      f0, f6
    psq_l       f13, 16(r9), 0, 0
    ps_nmsub    f10, f6, f0, f13
    ps_mul      f6, f0, f10
    ps_sub      f8, f1, f2
    ps_add      f10, f1, f2
    ps_mul      f8, f8, f6
    ps_mul      f10, f10, f6
    bge         cr6, x_forward
    psq_l       f2, 24(r9), 0, 0
    ps_merge00  f1, f8, f10
    bge         cr7, y_forward
y_backward:
    ps_merge11  f10, f8, f10
    psq_l       f8, 32(r9), 0, 0
later_of_x_y:
# The later one of x and y; and the same for z
    ps_mul      f11, f11, f12
    ps_sub      f0, f1, f10
    ps_cmpo0    cr6, f7, f4
    ps_nabs     f7, f7
    ps_sel      f1, f0, f1, f10
    ps_sel      f2, f0, f2, f8
    ps_sub      f6, f7, f5
    ps_sum0     f0, f1, f1, f1
    ps_madd     f10, f9, f12, f11
    ps_sel      f7, f6, f5, f7
    ps_cmpo0    cr0, f0, f4
    ps_res      f0, f7
    bgelr
    ps_sub      f3, f3, f10
    ps_nmsub    f10, f7, f0, f13
    ps_nmsub    f11, f9, f12, f11
    ps_mul      f7, f0, f10
    ps_sub      f8, f11, f3
    ps_add      f10, f11, f3
    ps_mul      f8, f8, f7
    ps_mul      f10, f10, f7
    bge         cr6, z_forward
    ps_merge00  f10, f8, f10
    psq_l       f7, 40(r9), 0, 0
later_of_z:
# The later one of that and z. If it is below 0, the line starts inside: then the place and the side are 0
    ps_sub      f0, f1, f10
    ps_sel      f1, f0, f1, f10
    ps_sel      f2, f0, f2, f7
    ps_sum0     f0, f1, f1, f1
    ps_sel      f2, f1, f2, f4
    ps_sel      f1, f1, f1, f4
    ps_cmpo0    cr0, f0, f4
    psq_st      f2, 28(r8), 1, 5
    psq_st      f1, 0(r8), 1, 0
    bgelr
    li          r3, 1
    blr
x_forward:
    psq_l       f2, 28(r9), 0, 0
    ps_merge00  f1, f10, f8
    blt         cr7, y_backward
y_forward:
    ps_merge11  f10, f10, f8
    psq_l       f8, 36(r9), 0, 0
    b           later_of_x_y
z_forward:
    ps_merge00  f10, f10, f8
    psq_l       f7, 44(r9), 0, 0
    b           later_of_z
    .size RS_rayHitsGrownTurnedBox, . - RS_rayHitsGrownTurnedBox
