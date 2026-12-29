# The three limits of RS_laserShotPassesPlace, right in front of it.

    .section .text, "ax"

    .global laser_pass_limits
    .type laser_pass_limits, @object
laser_pass_limits:
    .float      20.0   # how far from a camera it may be
    .float      0.0    # the place lies ahead
    .float      400.0  # 20 * 20: how far away it may pass, squared
    .size laser_pass_limits, . - laser_pass_limits
