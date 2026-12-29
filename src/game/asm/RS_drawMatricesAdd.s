# void RS_drawMatricesAdd(int size, int has_normal_source): makes the next entry of the list of node matrices that is made in the locked cache.
#
# It takes ModelDrawCache::matrix (mesh_draw.h) and writes a NodeDrawMatrices: the matrix, the 3 * 3 matrix for the normals without its scale, and the
# same with its scale for textures. The one for the normals comes from ModelDrawCache::normal_source if has_normal_source isn't 0. Its scale is taken
# from the first column alone.
# size is that of an entry. The entries are collected in one half of a buffer while the processor copies the other half to main memory. RS_drawMatricesStart
# starts such a list and RS_drawMatricesFinish ends it.

    .section .text, "ax"

    .set LOCKED_CACHE, 0xE000                   # the high half of its address
    .set FIRST_HALF, 160
    .set SECOND_HALF, 2176
    .set DESTINATION, 12400                     # where the next half goes in main memory
    .set NEXT_ENTRY, 12404
    .set ENTRIES_LEFT, 12408                    # in this half
    .set ENTRIES_OF_HALF, 12412                 # less one
    .set HALF, 12416                            # 0 or 1
    .set NORMAL_SOURCE, 96

    .global RS_drawMatricesAdd
    .type RS_drawMatricesAdd, @function
RS_drawMatricesAdd:
    stwu        r1, -16(r1)
    stmw        r30, 8(r1)
    cmplwi      cr1, r4, 0
    lis         r5, LOCKED_CACHE
    lwz         r12, ENTRIES_LEFT(r5)
    lwz         r6, NEXT_ENTRY(r5)
    addic.      r12, r12, -1
    bge+        write_entry
    # This half is full: go on in the other one, and copy this one to main memory
    lwz         r30, HALF(r5)
    lwz         r31, DESTINATION(r5)
    cmpwi       r30, 0
    lwz         r12, ENTRIES_OF_HALF(r5)
    xori        r30, r30, 1
    bne         second_half_is_full
    addi        r7, r5, FIRST_HALF
    subf        r10, r7, r6
    addi        r6, r5, SECOND_HALF
    b           copy_full_half
second_half_is_full:
    addi        r7, r5, SECOND_HALF
    subf        r10, r7, r6
    addi        r6, r5, FIRST_HALF
copy_full_half:
    # The DMA registers take the length in blocks of 32 bytes, split into 5 high and 2 low bits; 2 starts the copy
    srwi        r11, r10, 5
    ori         r7, r7, 2
    rlwinm      r8, r11, 30, 27, 31
    rlwimi      r7, r11, 2, 28, 29
    or          r9, r31, r8
wait_for_copies:
    mfhid2      r8
    andis.      r8, r8, 0xf00               # the length of the DMA queue
    bne         wait_for_copies
    mtdmau      r9
    mtdmal      r7
    add         r31, r31, r10
    stw         r30, HALF(r5)
    stw         r31, DESTINATION(r5)
write_entry:
    # The matrix itself
    psq_l       f0, 0(r5), 0, 0
    psq_l       f1, 8(r5), 0, 0
    psq_l       f2, 16(r5), 0, 0
    psq_l       f3, 24(r5), 0, 0
    psq_l       f4, 32(r5), 0, 0
    add         r7, r6, r3
    psq_l       f5, 40(r5), 0, 0
    stw         r7, NEXT_ENTRY(r5)
    psq_st      f0, 0(r6), 0, 0
    psq_st      f1, 8(r6), 0, 0
    psq_st      f2, 16(r6), 0, 0
    psq_st      f3, 24(r6), 0, 0
    psq_st      f4, 32(r6), 0, 0
    lis         r7, lbl_8003A93C@ha
    psq_st      f5, 40(r6), 0, 0
    lfs         f7, lbl_8003A93C@l(r7)      # 0
    beq+        cr1, write_texture_matrix
    psq_l       f0, NORMAL_SOURCE(r5), 0, 0
    psq_l       f1, NORMAL_SOURCE + 8(r5), 0, 0
    psq_l       f2, NORMAL_SOURCE + 16(r5), 0, 0
    psq_l       f3, NORMAL_SOURCE + 24(r5), 0, 0
    psq_l       f4, NORMAL_SOURCE + 32(r5), 0, 0
    psq_l       f5, NORMAL_SOURCE + 40(r5), 0, 0
write_texture_matrix:
    # The matrix for textures is the one for the normals with a fourth column of zeros
    psq_st      f0, 84(r6), 0, 0
    fmuls       f6, f0, f0
    stfs        f1, 92(r6)
    stfs        f7, 96(r6)
    fmadds      f6, f2, f2, f6
    psq_st      f2, 100(r6), 0, 0
    stfs        f3, 108(r6)
    fmadds      f6, f4, f4, f6
    stfs        f7, 112(r6)
    psq_st      f4, 116(r6), 0, 0
    fcmpo       cr0, f6, f7
    ps_rsqrte   f6, f6                      # 1 / the root
    stfs        f5, 124(r6)
    stfs        f7, 128(r6)
    beq         write_normal_matrix
    # All rows divided by the length of the first column, except if that is 0
    ps_muls0    f0, f0, f6
    ps_muls0    f1, f1, f6
    ps_muls0    f2, f2, f6
    ps_muls0    f3, f3, f6
    ps_muls0    f4, f4, f6
    ps_muls0    f5, f5, f6
write_normal_matrix:
    stw         r12, ENTRIES_LEFT(r5)
    psq_st      f0, 48(r6), 0, 0
    stfs        f1, 56(r6)
    psq_st      f2, 60(r6), 0, 0
    stfs        f3, 68(r6)
    psq_st      f4, 72(r6), 0, 0
    stfs        f5, 80(r6)
    lmw         r30, 8(r1)
    addi        r1, r1, 16
    blr
    .size RS_drawMatricesAdd, . - RS_drawMatricesAdd
