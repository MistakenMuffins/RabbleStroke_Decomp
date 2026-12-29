# int RS_viewContainsSphere(const Vec3 *center, const ViewPlanes *planes, float radius): whether a sphere is in view, when its center is given in the
# camera's own axes.
#
# What it reads are the five numbers from ViewCamera::seen_far_distance on, 80 bytes behind planes. The camera looks along -z. As its view is the same
# to the left and to the right, one plane for each pair of sides is enough: for a center on the other side the plane's sign is turned around.

    .section .text, "ax"

    .global RS_viewContainsSphere
    .type RS_viewContainsSphere, @function
RS_viewContainsSphere:
    psq_l       f3, 8(r3), 1, 0
    psq_l       f2, 0(r3), 0, 0
    lfs         f4, 80(r4)
    fcmpo       cr0, f3, f1
    fsub        f4, f4, f1
    li          r3, 0
    bgelr
    fcmpo       cr0, f3, f4
    psq_l       f5, 84(r4), 0, 0
    psq_l       f7, 92(r4), 0, 0
    blelr
    ps_neg      f6, f5
    ps_muls0    f9, f3, f1
    ps_sel      f5, f2, f5, f6
    ps_mul      f8, f5, f2
    ps_madds0   f8, f7, f3, f8
    ps_cmpo0    cr0, f8, f1
    ps_cmpo1    cr1, f8, f9
    bgelr
    bgelr       cr1
    li          r3, 1
    blr
    .size RS_viewContainsSphere, . - RS_viewContainsSphere
