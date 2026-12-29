# Follows a line through the triangles of one drawing command with 16-bit indices: each three vertices are a triangle. A part of RS_rayHitsBatch
# (batch_ray.h). RS_rayHitsTriangles8 is the same for 8-bit indices.
#
# Called with the registers of RS_rayHitsBatch: r9 the first vertex of the command, r14 the size of a vertex there, r10 the number of vertices, r16 the
# positions, r15 the size of one, r11 the size of one number in it, f27 the nearest hit so far, r3 length and r4 normal. RS_rayHitsTriangle tests each
# triangle.
# r9 stands behind the last vertex afterwards, and r8 is 1 if there was a nearer hit; else it stays as it was.

    .section .text, "ax"

    .global RS_rayHitsTriangles16
    .type RS_rayHitsTriangles16, @function
RS_rayHitsTriangles16:
    mflr        r20
next_triangle:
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
    psq_l       f5, 0(r19), 0, 6
    add         r19, r19, r11
    psq_l       f6, 0(r19), 0, 6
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
    addic.      r10, r10, -3
    bgt-        next_triangle
    mtlr        r20
    blr
    .size RS_rayHitsTriangles16, . - RS_rayHitsTriangles16
