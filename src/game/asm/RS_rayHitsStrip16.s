# Follows a line through the triangles of one drawing command with 16-bit indices: each vertex after the second makes a triangle with the two before
# it; r5 counts them, because every other triangle is the other way round. A part of RS_rayHitsBatch (batch_ray.h). RS_rayHitsStrip8 is the same for 8-bit
# indices.
#
# Called with the registers of RS_rayHitsBatch: r9 the first vertex of the command, r14 the size of a vertex there, r10 the number of vertices, r16 the
# positions, r15 the size of one, r11 the size of one number in it, f27 the nearest hit so far, r3 length and r4 normal. RS_rayHitsTriangle tests each
# triangle.
# r9 stands behind the last vertex afterwards, and r8 is 1 if there was a nearer hit; else it stays as it was.
# Kept for the next triangle: the last two vertices, one in f23 and f24, the other in f25 and f26.

    .section .text, "ax"

    .global RS_rayHitsStrip16
    .type RS_rayHitsStrip16, @function
RS_rayHitsStrip16:
    mflr        r20
    li          r5, 0
    # The positions of three corners: x with y, and y with z
    lhz         r17, 0(r9)
    add         r9, r9, r14
    mullw       r17, r17, r15
    lhz         r18, 0(r9)
    add         r9, r9, r14
    add         r17, r17, r16
    mullw       r18, r18, r15
    lhz         r19, 0(r9)
    add         r9, r9, r14
    psq_l       f1, 0(r17), 0, 6
    add         r18, r18, r16
    add         r17, r17, r11
    mullw       r19, r19, r15
    psq_l       f2, 0(r17), 0, 6
    add         r19, r19, r16
    psq_l       f3, 0(r18), 0, 6
    add         r18, r18, r11
    psq_l       f4, 0(r18), 0, 6
    ps_mr       f23, f3
    psq_l       f5, 0(r19), 0, 6
    add         r19, r19, r11
    ps_mr       f24, f4
    psq_l       f6, 0(r19), 0, 6
    ps_mr       f25, f5
    ps_mr       f26, f6
    bl          RS_rayHitsTriangle
    # A hit counts if it is nearer than the nearest so far: then that is the new length, with its normal
    beq+        first_done
    fcmpu       cr0, f1, f27
    bgt         first_done
    fmr         f27, f1
    psq_st      f12, 4(r4), 0, 0
    psq_st      f11, 0(r4), 1, 0
    li          r8, 1
    stfs        f1, 0(r3)                   # *length
first_done:
    addic.      r10, r10, -3
    ble         done
next_triangle:
    lhz         r19, 0(r9)
    add         r9, r9, r14
    mullw       r19, r19, r15
    addi        r5, r5, 1
    andi.       r17, r5, 1
    add         r19, r19, r16
    beq         even_triangle
    # An odd one: the last but one, the new one, the last
    psq_l       f3, 0(r19), 0, 6
    ps_mr       f1, f23
    add         r19, r19, r11
    ps_mr       f2, f24
    psq_l       f4, 0(r19), 0, 6
    ps_mr       f5, f25
    ps_mr       f6, f26
    ps_mr       f23, f3
    ps_mr       f24, f4
    b           test_triangle
even_triangle:
    # An even one: the last but one, the last, the new one
    psq_l       f5, 0(r19), 0, 6
    ps_mr       f1, f25
    add         r19, r19, r11
    ps_mr       f2, f26
    psq_l       f6, 0(r19), 0, 6
    ps_mr       f3, f23
    ps_mr       f4, f24
    ps_mr       f25, f5
    ps_mr       f26, f6
test_triangle:
    bl          RS_rayHitsTriangle
    # A hit counts if it is nearer than the nearest so far: then that is the new length, with its normal
    beq+        no_hit
    fcmpu       cr0, f1, f27
    bgt         no_hit
    fmr         f27, f1
    psq_st      f12, 4(r4), 0, 0
    psq_st      f11, 0(r4), 1, 0
    li          r8, 1
    stfs        f1, 0(r3)                   # *length
no_hit:
    addic.      r10, r10, -1
    bgt-        next_triangle
done:
    mtlr        r20
    blr
    .size RS_rayHitsStrip16, . - RS_rayHitsStrip16
