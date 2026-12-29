# int RS_laserShotPassesPlace(const Laser *laser, const Vec3 *place, float seconds): whether a laser flies past a place in this time, near enough to be
# heard. It does if Laser::nearest_distance is at most 20, if the place lies ahead of it, but not further than it flies in this time, and if it passes at
# most 20 away. The place is that of a camera, and RS_laserShotUpdate has just set nearest_distance to how far away that one is.
#
# The table in front of it, laser_pass_limits, is data.

    .section .text, "ax"

    .global RS_laserShotPassesPlace
    .type RS_laserShotPassesPlace, @function
RS_laserShotPassesPlace:
    lfs         f6, 76(r3)                  # nearest_distance
    lis         r6, laser_pass_limits@ha
    mr          r5, r3
    lfsu        f7, laser_pass_limits@l(r6)
    li          r3, 0
    fcmpo       cr0, f6, f7
    psq_l       f2, 32(r5), 0, 0            # position
    lfs         f3, 40(r5)
    bgtlr
    psq_l       f4, 0(r4), 0, 0
    lfs         f5, 8(r4)
    psq_l       f6, 44(r5), 0, 0            # direction
    lfs         f7, 52(r5)
    ps_sub      f4, f4, f2
    lfs         f8, 4(r6)
    fsubs       f5, f5, f3
    lfs         f9, 56(r5)                  # speed
    ps_mul      f6, f4, f6
    fmuls       f7, f5, f7
    fmuls       f9, f9, f1
    lfs         f10, 8(r6)
    ps_sum0     f7, f7, f7, f6
    fadds       f6, f7, f6
# f6 is how far ahead the place is. The square of that, taken from the square of the whole distance, leaves the square of how far to the side it is
    fcmpo       cr0, f6, f8
    fcmpo       cr1, f6, f9
    fmuls       f6, f6, f6
    ps_mul      f4, f4, f4
    fmuls       f5, f5, f5
    bltlr
    bgtlr       cr1
    ps_sum0     f5, f5, f5, f4
    fadds       f4, f5, f4
    fsubs       f4, f4, f6
    fcmpo       cr0, f4, f10
    bgtlr
    li          r3, 1
    blr
    .size RS_laserShotPassesPlace, . - RS_laserShotPassesPlace
