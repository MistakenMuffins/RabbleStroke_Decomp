# int RS_sphereInView(const Vec3 *center, float radius, const ViewPlanes *planes): whether a sphere is in view. It is if its center is less than radius
# behind each of the five planes: four sides, two in each PlanePair, and the one far away.

    .section .text, "ax"

    .global RS_sphereInView
    .type RS_sphereInView, @function
RS_sphereInView:
    psq_l       f3, 8(r3), 1, 0
    psq_l       f8, 0(r4), 0, 0
    psq_l       f7, 8(r4), 0, 0
    psq_l       f6, 16(r4), 0, 0
    psq_l       f2, 0(r3), 0, 0
    ps_madds0   f4, f7, f3, f8
    psq_l       f5, 24(r4), 0, 0
    ps_merge00  f1, f1, f1
    ps_madds1   f4, f6, f2, f4
    psq_l       f8, 32(r4), 0, 0
    psq_l       f7, 40(r4), 0, 0
    ps_madds0   f4, f5, f2, f4
    psq_l       f6, 48(r4), 0, 0
    psq_l       f5, 56(r4), 0, 0
    ps_cmpo0    cr0, f4, f1
    ps_cmpo1    cr1, f4, f1
    li          r3, 0
    bgelr
    bgelr       cr1
    ps_madds0   f4, f7, f3, f8
    psq_l       f9, 64(r4), 0, 0
    psq_l       f10, 72(r4), 0, 0
    ps_madds1   f4, f6, f2, f4
    ps_mul      f9, f9, f2
    ps_mul      f10, f10, f3
    ps_madds0   f4, f5, f2, f4
    ps_sum0     f9, f9, f9, f9
    ps_sum0     f10, f10, f10, f10
    ps_cmpo0    cr0, f4, f1
    ps_cmpo1    cr1, f4, f1
    fadd        f9, f9, f10
    bgelr
    bgelr       cr1
    fcmpo       cr0, f9, f1
    bgelr
    li          r3, 1
    blr
    .size RS_sphereInView, . - RS_sphereInView
