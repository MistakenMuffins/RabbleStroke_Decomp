# int RS_rayHitsBatch(float *length, Vec3 *normal, const Vec3 *start, const Vec3 *direction, const RayPositionFormat *formats, const RayBatch *batch):
# finds the nearest triangle of a batch that a line hits from its front (batch_ray.h).
#
# If a triangle is hit nearer than *length, *length and normal (not scaled) are set, and it returns 1; else 0. It reads the same drawing commands as
# the graphics chip: a byte with the kind and the number of the vertex format, two with the number of vertices, then the vertices. A 0 in between is
# skipped, and every kind but the three below is taken as quads.

    .section .text, "ax"

    # The kinds of drawing commands; quads have 0x80
    .set TRIANGLES, 0x90
    .set TRIANGLE_STRIP, 0x98
    .set TRIANGLE_FAN, 0xa0

    .global RS_rayHitsBatch
    .type RS_rayHitsBatch, @function
RS_rayHitsBatch:
    stwu        r1, -192(r1)
    stfd        f14, 8(r1)
    stfd        f15, 16(r1)
    stfd        f16, 24(r1)
    stfd        f17, 32(r1)
    stfd        f18, 40(r1)
    stfd        f19, 48(r1)
    stfd        f20, 56(r1)
    stfd        f21, 64(r1)
    stfd        f22, 72(r1)
    stfd        f23, 80(r1)
    stfd        f24, 88(r1)
    stfd        f25, 96(r1)
    stfd        f26, 104(r1)
    stfd        f27, 112(r1)
    stfd        f28, 120(r1)
    stfd        f29, 128(r1)
    stfd        f30, 136(r1)
    stfd        f31, 144(r1)
    stw         r14, 152(r1)
    stw         r15, 156(r1)
    stw         r16, 160(r1)
    stw         r17, 164(r1)
    stw         r18, 168(r1)
    stw         r19, 172(r1)
    stw         r20, 176(r1)
    stw         r21, 180(r1)
    stw         r22, 184(r1)
    mflr        r21
    mfcr        r22
    lhz         r14, 12(r8)                 # vertex_size
    lwz         r16, 0(r8)                  # positions
    lwz         r9, 4(r8)                   # commands
    lwz         r12, 8(r8)                  # commands_end
    # The direction in f14 and f15, the start in f21 and f22: x with y, and y with z
    psq_l       f14, 0(r6), 0, 0
    psq_l       f15, 4(r6), 0, 0
    psq_l       f21, 0(r5), 0, 0
    psq_l       f22, 4(r5), 0, 0
    lis         r17, lbl_8005F54C@ha
    # f27 is for the functions below, f29 and f30 for RS_rayHitsTriangle, which they call
    lfs         f28, lbl_8005F54C@l(r17)    # 1. UNUSED: never read
    lfs         f29, lbl_8005F550@l(r17)    # 0
    lfs         f30, lbl_8005F554@l(r17)    # 0.000001
    lfs         f27, 0(r3)                  # *length
    lhz         r17, 14(r8)                 # has_index16
    li          r8, 0
    cmpwi       cr2, r17, 0                 # eq of cr2: 8-bit indices
next_command:
    lbz         r17, 0(r9)
    addi        r9, r9, 1
    andi.       r18, r17, 0xf8              # the kind
    beq         command_done
    andi.       r20, r17, 7                 # the number of the vertex format
    lhz         r10, 0(r9)                  # the number of vertices
    # r20: the entry of formats for the vertices of this command
    slwi        r20, r20, 3
    addi        r9, r9, 2
    add         r20, r20, r7
    lhz         r19, 2(r20)                 # the type of the numbers
    lhz         r15, 4(r20)                 # the size of a position
    slwi        r19, r19, 16
    lhz         r11, 0(r20)                 # the size of one number
    mtgqr       6, r19                      # so psq_l with 6 reads this type
    cmpwi       r18, TRIANGLES
    bne         not_triangles
    # Each kind has a function for 8-bit and one for 16-bit indices; cr2 tells which, and they leave it alone
    beql        cr2, RS_rayHitsTriangles8
    bcl         5, 10, RS_rayHitsTriangles16          # bnel- cr2
    b           command_done
not_triangles:
    cmpwi       r18, TRIANGLE_STRIP
    bne         not_strip
    beql        cr2, RS_rayHitsStrip8
    bcl         5, 10, RS_rayHitsStrip16
    b           command_done
not_strip:
    cmpwi       r18, TRIANGLE_FAN
    bne         not_fan
    beql        cr2, RS_rayHitsFan8
    bcl         5, 10, RS_rayHitsFan16
    b           command_done
not_fan:
    beql        cr2, RS_rayHitsQuads8
    bcl         5, 10, RS_rayHitsQuads16
command_done:
    cmpw        r9, r12
    blt-        next_command
    mr          r3, r8
    mtlr        r21
    mtcr        r22
    lfd         f14, 8(r1)
    lfd         f15, 16(r1)
    lfd         f16, 24(r1)
    lfd         f17, 32(r1)
    lfd         f18, 40(r1)
    lfd         f19, 48(r1)
    lfd         f20, 56(r1)
    lfd         f21, 64(r1)
    lfd         f22, 72(r1)
    lfd         f23, 80(r1)
    lfd         f24, 88(r1)
    lfd         f25, 96(r1)
    lfd         f26, 104(r1)
    lfd         f27, 112(r1)
    lfd         f28, 120(r1)
    lfd         f29, 128(r1)
    lfd         f30, 136(r1)
    lfd         f31, 144(r1)
    lwz         r14, 152(r1)
    lwz         r15, 156(r1)
    lwz         r16, 160(r1)
    lwz         r17, 164(r1)
    lwz         r18, 168(r1)
    lwz         r19, 172(r1)
    lwz         r20, 176(r1)
    lwz         r21, 180(r1)
    lwz         r22, 184(r1)
    addi        r1, r1, 192
    blr
    .size RS_rayHitsBatch, . - RS_rayHitsBatch
