# void RS_landscapeWalkRow(LandscapeWalk *walk, LandscapeView *view, LandscapeViewGrid *view_grid, unsigned char grid_index, unsigned char level, int column,
# int row, int has_water, unsigned int water_bits, LandscapeViewGrid **grids, LandscapeTileList *tile_list, LandscapeCellDraw *cell, const LandscapeCell
# *map_cell, const LandscapeCellHeights *heights, float floor_height, float ceiling_height, float distance, float distance_step, float level_end, float
# distance_step_2, float border_end, float negated_lowest_water, float highest_water): goes through a row of cells, from column to walk->end_column, and
# puts those that can be seen into the list of their tile. In each cell it writes its flags, and in the last cell of a list which one comes next.
#
# A cell can be seen if its ground, from its lowest to its highest place, reaches between the highest of the lower planes of the view and the lowest of
# the upper ones (LandscapeWalk::plane_heights). All upper limits are kept with their signs turned around, so that the larger number is always the one
# that counts.
#
# What it keeps in registers:
# - r15: walk; r16: view; r17: view_grid; r18: grid_index; r19: level; r20, r21: column and row; r14: water_bits; r22: grids; r23: tile_list
# - r24: cell; r25: map_cell; r26: heights; r27: the cell's number, see LANDSCAPE_NUMBER_GRID; r28: column_step; r29: end_column; r30: cell_end
# - r31: where it returns to
# - f14: the highest lower plane and the lowest upper one at this cell; f15: the square of the distance, f16 and f18: its steps; f17: level_end; f19:
#   border_end; f20: 1 and -1; f30: nearly 0; f29: highest_water and negated_lowest_water
# - f21 to f24: the heights of the planes in pairs, a lower one and an upper one; f25 to f28: their steps
# - cr2: whether border_end is 0 or not; cr3: whether the row can have water; cr6: whether this cell shows some; cr7: whether it can be seen

    .section .text, "ax"

    .global RS_landscapeWalkRow
    .type RS_landscapeWalkRow, @function
RS_landscapeWalkRow:
    stwu        r1, -244(r1)
    mfcr        r0
    stw         r0, 8(r1)
    stmw        r14, 36(r1)
    stfd        f14, 108(r1)
    stfd        f15, 116(r1)
    stfd        f16, 124(r1)
    stfd        f17, 132(r1)
    stfd        f18, 140(r1)
    stfd        f19, 148(r1)
    stfd        f20, 156(r1)
    stfd        f21, 164(r1)
    stfd        f22, 172(r1)
    stfd        f23, 180(r1)
    stfd        f24, 188(r1)
    stfd        f25, 196(r1)
    stfd        f26, 204(r1)
    stfd        f27, 212(r1)
    stfd        f28, 220(r1)
    stfd        f29, 228(r1)
    stfd        f30, 236(r1)
    mflr        r31
    mr          r15, r3
    ps_merge00  f14, f1, f2
    mr          r16, r4
    fmr         f15, f3
    mr          r17, r5
    fmr         f16, f4
    mr          r18, r6
    fmr         f17, f5
    mr          r19, r7
    fmr         f18, f6
    mr          r20, r8
    fmr         f19, f7
    mr          r21, r9
    lis         r3, landscape_walk_numbers@ha
    addi        r3, r3, landscape_walk_numbers@l
    psq_l       f20, 0(r3), 0, 0
    psq_l       f30, 8(r3), 1, 0
    lwz         r3, 8(r17)                  # left
    lwz         r4, 12(r17)                 # top
    lwz         r14, 252(r1)
    lwz         r22, 256(r1)
    lwz         r23, 260(r1)
    lwz         r24, 264(r1)
    lwz         r25, 268(r1)
    lwz         r26, 272(r1)
    lfs         f9, 276(r1)
    ps_sub      f6, f20, f20
    subf        r0, r3, r20
    subf        r27, r4, r21
    rlwimi      r27, r0, 7, 18, 24
    rlwimi      r27, r6, 14, 16, 17
    ps_merge00  f29, f9, f8
    slwi        r10, r10, 17
    mtcrf       16, r10
    fcmpo       cr2, f19, f6
    lha         r28, 108(r15)               # column_step
    lha         r29, 110(r15)               # end_column
    lha         r30, 112(r15)               # cell_end
    lwz         r3, 4(r15)                  # floor_count
    lwz         r4, 8(r15)                  # ceiling_count
    psq_l       f21, 36(r15), 0, 0          # plane_heights
    psq_l       f22, 40(r15), 0, 0
    psq_l       f23, 44(r15), 0, 0
    psq_l       f24, 48(r15), 0, 0
    psq_l       f25, 60(r15), 0, 0          # plane_column_steps
    psq_l       f26, 64(r15), 0, 0
    psq_l       f27, 68(r15), 0, 0
    psq_l       f28, 72(r15), 0, 0
# The pairs overlap: heights 0 and 1, 1 and 2, 2 and 3, 3 and 4. So the first numbers begin with the lower planes, and the last ones end with the upper ones.
# Those that are no such planes get the numbers of their neighbors
    cmpwi       r3, 1
    bgt         floor_1
    ps_merge01  f22, f21, f22
    ps_merge01  f26, f25, f26
floor_1:
    cmpwi       r3, 2
    bgt         floor_2
    ps_merge01  f23, f22, f23
    ps_merge01  f27, f26, f27
floor_2:
    cmpwi       r3, 3
    bgt         floor_3
    ps_merge01  f24, f23, f24
    ps_merge01  f28, f27, f28
floor_3:
    cmpwi       r4, 1
    bgt         ceiling_1
    ps_merge01  f23, f23, f24
    ps_merge01  f27, f27, f28
ceiling_1:
    cmpwi       r4, 2
    bgt         ceiling_2
    ps_merge01  f22, f22, f23
    ps_merge01  f26, f26, f27
ceiling_2:
    cmpwi       r4, 3
    bgt         next_cell
    ps_merge01  f21, f21, f22
    ps_merge01  f25, f25, f26
next_cell:
    crmove      4*cr6+gt, 4*cr3+eq
    beq         cr3, test_water
test_planes:
# The sum in f0 is how far the ground and the space between the planes are apart: not above 0 if they touch or overlap
    psq_l       f5, 0(r26), 0, 4            # low and high
    ps_add      f21, f21, f25
    ps_add      f22, f22, f26
    ps_mul      f5, f5, f20
    ps_add      f23, f23, f27
    ps_add      f24, f24, f28
    ps_sub      f0, f5, f14
    ps_sub      f2, f21, f22
    ps_sub      f3, f23, f24
    ps_sel      f0, f0, f5, f14
    ps_sel      f2, f2, f21, f22
    ps_sel      f3, f3, f23, f24
    ps_sum0     f0, f0, f0, f0
    fmr         f1, f15
    fadds       f15, f15, f16
    ps_sub      f4, f2, f3
    ps_cmpo0    cr7, f30, f0
    fadds       f16, f16, f18
    ps_sel      f14, f4, f2, f3
    mr          r10, r23
    bne         cr2, test_border
add_cell:
# The flags: cr6's and cr7's bits are LANDSCAPE_CELL_SHOWS_WATER and LANDSCAPE_CELL_IN_VIEW
    mfcr        r0
    andi.       r0, r0, 68
    fcmpo       cr1, f15, f17
    beq         after_adding                # neither of the two
    lhz         r5, 0(r24)                  # LandscapeCellDraw::flags
    lwz         r6, 0(r25)
    or          r0, r0, r19
    or          r5, r5, r0
    sth         r5, 0(r24)
    rlwinm      r0, r6, 0, 21, 29           # the tile, times the size of a LandscapeTileList
    add         r7, r10, r0
    lhz         r9, 2(r7)                   # last
    cmplwi      r9, 65535                   # NO_LANDSCAPE_CELL
    beq         first_of_list
# The number of the list's last cell leads to that cell, in one of grids: 62 is where LandscapeCellDraw::next of the first one is
    rlwinm      r0, r9, 20, 28, 29          # LANDSCAPE_NUMBER_GRID
    lwzx        r8, r22, r0
    rlwinm      r0, r9, 28, 22, 28          # LANDSCAPE_NUMBER_COLUMN
    rlwinm      r3, r9, 3, 22, 28           # LANDSCAPE_NUMBER_ROW
    lhz         r4, 24(r8)                  # width
    sth         r27, 2(r7)
    mullw       r3, r3, r4
    addic       r0, r0, 62
    add         r3, r3, r0
    sthx        r27, r8, r3
    b           after_adding
first_of_list:
# The list is empty: this is its first and its last cell
    sth         r27, 0(r7)
    sth         r27, 2(r7)
after_adding:
    bge         cr1, next_level
go_on:
    slwi        r3, r28, 1
    slwi        r4, r28, 2
    slwi        r5, r28, 3
    slwi        r6, r28, 7
    add         r20, r20, r28
    add         r24, r24, r5
    add         r25, r25, r4
    add         r26, r26, r3
    add         r27, r27, r6
    cmpw        r20, r30
    beq         next_map_cell
test_end:
    cmpw        r20, r29
    bne         next_cell
    mtlr        r31
    lfd         f14, 108(r1)
    lfd         f15, 116(r1)
    lfd         f16, 124(r1)
    lfd         f17, 132(r1)
    lfd         f18, 140(r1)
    lfd         f19, 148(r1)
    lfd         f20, 156(r1)
    lfd         f21, 164(r1)
    lfd         f22, 172(r1)
    lfd         f23, 180(r1)
    lfd         f24, 188(r1)
    lfd         f25, 196(r1)
    lfd         f26, 204(r1)
    lfd         f27, 212(r1)
    lfd         f28, 220(r1)
    lfd         f29, 228(r1)
    lfd         f30, 236(r1)
    lmw         r14, 36(r1)
    lwz         r0, 8(r1)
    mtcr        r0
    addi        r1, r1, 244
    blr
test_border:
# Beside smaller cells: RS_landscapeWalkIsMapCellDrawn decides, and may take another list
    fcmpo       cr0, f1, f19
    ble         cr7, add_cell
    bge         add_cell
    stw         r23, 12(r1)
    mr          r3, r15
    mr          r4, r16
    mr          r5, r24
    mr          r6, r20
    mr          r7, r21
    addi        r8, r1, 12
    bl          RS_landscapeWalkIsMapCellDrawn
    slwi        r3, r3, 2
    mtcrf       1, r3
    lwz         r10, 12(r1)
    b           add_cell
test_water:
# Whether the cell has water that can be seen between the planes. LandscapeView keeps how near the nearest one is
    crnot       4*cr6+gt, 4*cr3+eq
    subfic      r0, r20, 2
    rlwnm.      r0, r14, r0, 29, 29
    lha         r3, 114(r15)                # water_end
    beq         next_water_bits
    lfs         f1, 4(r16)                  # water_distance
    ps_cmpo0    cr0, f29, f14
    ps_cmpo1    cr1, f29, f14
    fsubs       f2, f1, f15
    crand       4*cr6+gt, gt, 4*cr1+gt
    ble         cr6, next_water_bits
    fsel        f1, f2, f15, f1
    stfs        f1, 4(r16)
next_water_bits:
# The next 32 bits, and where they end
    cmpw        r3, r20
    bne         test_planes
    lwz         r4, 116(r15)                # water_bits
    slwi        r0, r28, 5
    add         r3, r3, r0
    sth         r3, 114(r15)
    slwi        r0, r28, 2
    add         r4, r4, r0
    lwz         r14, 0(r4)
    stw         r4, 116(r15)
    b           test_planes
next_level:
# Behind the end of this level of detail
    mr          r3, r15
    mr          r4, r17
    mr          r5, r20
    mr          r6, r21
    addi        r7, r1, 16
    addi        r8, r1, 20
    addi        r9, r1, 24
    stb         r19, 0(r9)
    bl          RS_landscapeWalkNextLevel
    lfs         f17, 16(r1)
    lwz         r23, 20(r1)
    lbz         r19, 24(r1)
    b           go_on
next_map_cell:
# The next cells are in another part of the map
    mr          r3, r15
    mr          r4, r20
    mr          r5, r21
    addi        r6, r1, 28
    addi        r7, r1, 32
    mr          r8, r18
    bl          RS_landscapeWalkFindMapCell
    lwz         r25, 28(r1)
    lwz         r26, 32(r1)
    lha         r30, 112(r15)
    b           test_end
    .size RS_landscapeWalkRow, . - RS_landscapeWalkRow
