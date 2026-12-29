# Whether a line hits a triangle from its front, and where: the part of RS_rayHitsBatch (batch_ray.h) that does the work, by the method of Moeller and
# Trumbore.
#
# Called with the registers of RS_rayHitsBatch: the corners a, b and c in f1 and f2, f3 and f4, f5 and f6; the direction in f14 and f15; the start in f21
# and f22; f29 is 0 and f30 0.000001. Each vector takes two registers, x with y and y with z.
# Gives back: eq of cr0 set if the line misses. Else eq is clear, f1 is how far along the line the hit is, and the triangle's normal, not scaled, is
# in f11 (x first) and f12 (y with z).

    .section .text, "ax"

    .global RS_rayHitsTriangle
    .type RS_rayHitsTriangle, @function
RS_rayHitsTriangle:
    # e2 = c - a in f7 and f8, e1 = b - a in f9 and f10
    ps_sub      f7, f5, f1
    ps_sub      f8, f6, f2
    ps_sub      f9, f3, f1
    ps_sub      f10, f4, f2
    # The normal, e2 x e1, into f11 and f12
    ps_mul      f3, f8, f9
    ps_muls0    f13, f8, f9
    ps_muls0    f31, f10, f7
    ps_msub     f3, f7, f10, f3
    ps_sub      f4, f13, f31
    ps_merge11  f11, f3, f4
    ps_merge10  f12, f4, f3
    # p = direction x e1, into f16 and f17; at the same time direction * normal, which has to be below 0
    ps_mul      f5, f15, f9
    ps_mul      f31, f11, f14
    ps_muls0    f6, f15, f9
    ps_sum0     f31, f31, f31, f31
    ps_mul      f13, f12, f15
    ps_muls0    f3, f10, f14
    ps_msub     f5, f14, f10, f5
    ps_sum0     f13, f31, f31, f13
    ps_sub      f4, f6, f3
    fcmpu       cr0, f13, f29
    ps_merge10  f17, f4, f5
    cror        so, eq, gt
    ps_merge11  f16, f5, f4
    bso         misses
    # The determinant e2 * p, into f18; at the same time t = start - a, into f1 and f2, and u = t * p, into f16
    ps_mul      f31, f7, f16
    ps_sub      f1, f21, f1
    ps_sub      f2, f22, f2
    ps_sum0     f31, f31, f31, f31
    ps_mul      f13, f8, f17
    ps_mul      f5, f1, f16
    ps_sum0     f18, f31, f31, f13
    ps_sum0     f5, f5, f5, f5
    ps_mul      f6, f2, f17
    fabs        f13, f18
    ps_sum0     f16, f5, f5, f6
    fcmpu       cr0, f13, f30               # nearly 0: the line runs along the triangle
    fmuls       f6, f16, f18
    blt         misses
    # q = t x e2, into f19 and f20; u has to be between 0 and the determinant
    ps_mul      f3, f2, f7
    ps_muls0    f5, f2, f7
    fcmpu       cr0, f6, f29
    ps_muls0    f31, f8, f1
    ps_msub     f3, f1, f8, f3
    blt         misses
    fcmpu       cr0, f16, f18
    ps_sub      f4, f5, f31
    bgt         misses
    ps_merge10  f20, f4, f3
    ps_merge11  f19, f3, f4
    # v = direction * q, into f17: not below 0, and u + v not above the determinant
    ps_mul      f31, f14, f19
    ps_mul      f13, f15, f20
    ps_sum0     f31, f31, f31, f31
    ps_sum0     f17, f31, f31, f13
    fmuls       f13, f17, f18
    ps_mul      f5, f9, f19
    fcmpu       cr0, f13, f29
    ps_mul      f13, f10, f20
    blt         misses
    fadds       f31, f16, f17
    ps_sum0     f5, f5, f5, f5
    fcmpu       cr0, f31, f18
    ps_sum0     f1, f5, f5, f13
    bgt         misses
    # The distance, e1 * q divided by the determinant: not below 0
    fmuls       f31, f1, f18
    fcmpu       cr0, f31, f29
    blt+        misses
    fdivs       f1, f1, f18
    crclr       eq
    blr
misses:
    crset       eq
    blr
    .size RS_rayHitsTriangle, . - RS_rayHitsTriangle
