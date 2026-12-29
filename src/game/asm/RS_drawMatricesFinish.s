# void RS_drawMatricesFinish(void): ends the list of RS_drawMatricesStart: copies the matrices of the half that is being filled to main
# memory. It doesn't wait for the end of the copy.
#
# It only waits while fifteen copies are still to be made: more don't fit into the queue.

    .section .text, "ax"

    .set LOCKED_CACHE, 0xE000                   # the high half of its address
    .set FIRST_HALF, 160
    .set SECOND_HALF, 2176
    .set DESTINATION, 12400                     # where the next half goes in main memory
    .set NEXT_ENTRY, 12404
    .set ENTRIES_LEFT, 12408                    # in this half
    .set ENTRIES_OF_HALF, 12412                 # less one
    .set HALF, 12416                            # 0 or 1

    .global RS_drawMatricesFinish
    .type RS_drawMatricesFinish, @function
RS_drawMatricesFinish:
    lis         r4, LOCKED_CACHE
    lwz         r5, HALF(r4)
    lwz         r6, NEXT_ENTRY(r4)
    cmpwi       r5, 0
    bne         second_half
    addi        r5, r4, FIRST_HALF
    b           half_known
second_half:
    addi        r5, r4, SECOND_HALF
half_known:
    subf.       r6, r5, r6
    beqlr
    lis         r8, 0xf00                   # the length of the DMA queue
wait_for_room:
    mfhid2      r7
    and         r7, r7, r8
    cmpw        r7, r8
    beq         wait_for_room
    lwz         r7, DESTINATION(r4)
    # The length in blocks of 32 bytes, split into 5 high and 2 low bits; 2 starts the copy
    srwi        r6, r6, 5
    ori         r5, r5, 2
    rlwimi      r7, r6, 30, 27, 31
    rlwimi      r5, r6, 2, 28, 29
    mtdmau      r7
    mtdmal      r5
    blr
    .size RS_drawMatricesFinish, . - RS_drawMatricesFinish
