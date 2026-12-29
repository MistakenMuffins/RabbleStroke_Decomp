# void RS_drawMatricesStart(void *result, unsigned char count): begins a list of matrices for the graphics chip, a NodeDrawMatrices (mesh_draw.h) for each.
# They are made in the locked cache, in the two halves of a buffer in turn, with room for count of them each: while one is filled, the other is copied to
# result. First waits for the copies of the last time.
#
# ENTRIES_OF_HALF is one less than count, because RS_drawMatricesAdd and RS_drawMatricesAddMixed take it when they are already making the first one of a half.

    .section .text, "ax"

    .set LOCKED_CACHE, 0xE000                   # the high half of its address
    .set FIRST_HALF, 160
    .set SECOND_HALF, 2176
    .set DESTINATION, 12400                     # where the next half goes in main memory
    .set NEXT_ENTRY, 12404
    .set ENTRIES_LEFT, 12408                    # in this half
    .set ENTRIES_OF_HALF, 12412                 # less one
    .set HALF, 12416                            # 0 or 1

    .global RS_drawMatricesStart
    .type RS_drawMatricesStart, @function
RS_drawMatricesStart:
    mfhid2      r6
    andis.      r6, r6, 0xf00               # the length of the DMA queue
    bne         RS_drawMatricesStart
    lis         r5, LOCKED_CACHE
    addi        r6, r4, -1
    li          r7, 0
    addi        r8, r5, FIRST_HALF
    clrlwi      r3, r3, 4                   # the physical address
    stw         r3, DESTINATION(r5)
    stw         r8, NEXT_ENTRY(r5)
    stw         r4, ENTRIES_LEFT(r5)
    stw         r6, ENTRIES_OF_HALF(r5)
    stw         r7, HALF(r5)
    blr
    .size RS_drawMatricesStart, . - RS_drawMatricesStart
