# void RS_landscapeSetTransTweak(short threshold, short height): keeps LandscapeSettings::trans_tweak_threshold and trans_tweak_height for
# RS_landscapeWriteBorderRow, in landscape_row_tweak_threshold and landscape_row_tweak_height.
#
# BUG (probably): it also stores r0, which has nothing to do with it, in lbl_8005F66C. RS_landscapeWriteBorderRow loads that together with the height, but
# never uses it.

    .section .text, "ax"

    .global RS_landscapeSetTransTweak
    .type RS_landscapeSetTransTweak, @function
RS_landscapeSetTransTweak:
    lis         r5, landscape_row_tweak_threshold@ha
    sth         r3, landscape_row_tweak_threshold@l(r5)
    sth         r4, landscape_row_tweak_height@l(r5)
    nop
    sth         r0, lbl_8005F66C@l(r5)
    blr
    .size RS_landscapeSetTransTweak, . - RS_landscapeSetTransTweak
