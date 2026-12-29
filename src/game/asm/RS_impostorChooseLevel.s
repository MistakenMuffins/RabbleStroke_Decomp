# int RS_impostorChooseLevel(int width, int height): the level that the picture of a model has to have, so that it is at least as large as the larger one
# of the two numbers: 0 for up to 64 pixels, 1 for up to 32 and so on, 4 for 4 pixels or less. Below 0 if one of them is above 64, or not above 0. The
# caller is RS_impostorAdd.
#
# size * 2 - 1 has as its highest bit the power of 2 that size needs. The 7 keeps the result at 4 or less, and 25 is how many bits are 0 before the one
# that stands for 64.

    .section .text, "ax"

    .global RS_impostorChooseLevel
    .type RS_impostorChooseLevel, @function
RS_impostorChooseLevel:
    add         r11, r3, r3
    add         r9, r4, r4
    addi        r11, r11, -1
    addi        r9, r9, -1
    or          r11, r11, r9
    ori         r11, r11, 7
    cntlzw      r11, r11
    addi        r11, r11, -25
    mr          r3, r11
    blr
    .size RS_impostorChooseLevel, . - RS_impostorChooseLevel
