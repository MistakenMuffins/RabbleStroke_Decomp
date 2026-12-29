# The constants of RS_laserGroupMakeDisplayList, which draws the lasers, right in front of it.

    .section .text, "ax"

    .global laser_draw_numbers
    .type laser_draw_numbers, @object
laser_draw_numbers:
    .float      0.5    # half of the length
    .float      0.0    # the texture's first edge, and the fourth number of a direction
    .float      1.0    # the texture's last edge, the largest part of far_distance that counts, and the smallest factor for the width
    .float      0.1    # so far away, as a part of far_distance, a laser starts to get wider
    .float      10.0   # from there on the factor grows by 10 times what that part is above 0.1
    .size laser_draw_numbers, . - laser_draw_numbers
