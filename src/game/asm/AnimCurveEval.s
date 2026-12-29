# void AnimCurveEval(const AnimCurve *curve, AnimCurveState *state, float time): works out the value of a curve at a time, in frames.
#
# curve:  0 flags (byte): 2: the value never changes, so nothing is done; 1 or 8: the keys have floats for their times, else 16 bits (1 / 128); 8: a key
#           is a time and four floats a, b, c and the value; else after the time come the value (16 bits, 1 / 16384, times the scale), a and b (24 bits each, the
#           upper part of a float) and, with flag 4, c (like the value)
#         4 the scale, 8 the time of the end, 12 the keys
# state:  0 the value, 4 the key of the last call, 8 the end of the keys, 12 the time of the last call. If the time is the same again, nothing is done
#
# The time is kept between that of the first key and the end. From the key of the last call it looks forwards or backwards, and with the time since that key as u the
# value is ((a * u + b) * u + c) * u + value. Without flag 4, c is what makes the curve end at the value of the next key. A state that stands at or after the address
# in last_curve_states_end is left alone: the clip has no curve for it. The two words at curve_factors are the way of a and b from 24 bits to floats.

    .section .text, "ax"

    .global AnimCurveEval
    .type AnimCurveEval, @function
AnimCurveEval:
    lis         r6, last_curve_states_end@ha
    lis         r7, fn_8003A69C@ha
    lwz         r6, last_curve_states_end@l(r6)
    cmplw       cr1, r4, r6
    addi        r7, r7, fn_8003A69C@l
    bgelr       cr1
    lbz         r8, 0(r3)
    andi.       r5, r8, 2
    bnelr
    lfs         f8, 8(r3)
    lis         r5, 1797
    lis         r6, 3591
    lbzx        r9, r7, r8
    mtgqr       6, r5
    mtgqr       7, r6
    andi.       r5, r8, 9
    lis         r11, curve_factors@ha
    lfs         f4, 12(r4)
    addi        r11, r11, curve_factors@l
    lwz         r10, 4(r4)
    beq+        short_times
    lfs         f3, 12(r3)
    fsubs       f2, f8, f1
    fsubs       f0, f1, f3
    fcmpo       cr0, f1, f4
    fsel        f1, f2, f1, f8
    lwz         r5, 8(r4)
    fsel        f1, f0, f1, f3
    ble         not_later
    subf        r6, r9, r5
next_key:
    cmplw       r10, r6
    bge         key_found
    lfsux       f0, r10, r9
    fcmpo       cr0, f1, f0
    bge         next_key
    subf        r10, r9, r10
key_found:
    stfs        f1, 12(r4)
    stw         r10, 4(r4)
    andi.       r5, r8, 8
    lfs         f0, 0(r10)
    lfsx        f6, r10, r9
    addi        r10, r10, 4
    beq+        packed_key
    fsubs       f0, f1, f0
    lfs         f2, 0(r10)
    lfs         f3, 4(r10)
    lfs         f4, 8(r10)
    fmadds      f2, f0, f2, f3
    lfs         f5, 12(r10)
    fmadds      f2, f0, f2, f4
    fmadds      f2, f0, f2, f5
    stfs        f2, 0(r4)
    blr
not_later:
    beqlr
previous_key:
    lfs         f0, 0(r10)
    subf        r10, r9, r10
    fcmpo       cr0, f1, f0
    blt         previous_key
    add         r10, r10, r9
    b           key_found
short_times:
    psq_l       f3, 12(r3), 1, 6
    fsubs       f2, f8, f1
    fsubs       f0, f1, f3
    ps_cmpo0    cr0, f1, f4
    ps_sel      f1, f2, f1, f8
    lwz         r5, 8(r4)
    ps_sel      f1, f0, f1, f3
    ble         not_later_short
    subf        r6, r9, r5
next_short_key:
    cmplw       r10, r6
    bge         short_key_found
    psq_lux     f0, r10, r9, 1, 6
    ps_cmpo0    cr0, f1, f0
    bge         next_short_key
    subf        r10, r9, r10
short_key_found:
    stfs        f1, 12(r4)
    stw         r10, 4(r4)
    psq_l       f0, 0(r10), 1, 6
    psq_lx      f6, r10, r9, 1, 6
    addi        r10, r10, 2
packed_key:
    fsubs       f6, f6, f0
    fsubs       f0, f1, f0
    lwz         r5, 2(r10)
    lwz         r6, 5(r10)
    clrrwi      r5, r5, 8
    clrrwi      r6, r6, 8
    stw         r5, 0(r11)
    stw         r6, 4(r11)
    andi.       r5, r8, 4
    lfs         f2, 0(r11)
    lfs         f3, 4(r11)
    lfs         f7, 4(r3)
    bne         has_c
    psq_lx      f4, r10, r9, 1, 7
    psq_l       f5, 0(r10), 1, 7
    fmuls       f4, f4, f7
    fmuls       f5, f5, f7
    fmadds      f7, f6, f2, f3
    fsubs       f4, f4, f5
    fdivs       f4, f4, f6
    fnmsubs     f4, f6, f7, f4
    fmadds      f2, f0, f2, f3
    fmadds      f2, f0, f2, f4
    fmadds      f2, f0, f2, f5
    stfs        f2, 0(r4)
    blr
has_c:
    psq_l       f4, 8(r10), 1, 7
    psq_l       f5, 0(r10), 1, 7
    fmuls       f4, f4, f7
    fmuls       f5, f5, f7
    fmadds      f2, f0, f2, f3
    fmadds      f2, f0, f2, f4
    fmadds      f2, f0, f2, f5
    stfs        f2, 0(r4)
    blr
not_later_short:
    beqlr
previous_short_key:
    psq_l       f0, 0(r10), 1, 6
    subf        r10, r9, r10
    ps_cmpo0    cr0, f1, f0
    blt         previous_short_key
    add         r10, r10, r9
    b           short_key_found
    .size AnimCurveEval, . - AnimCurveEval

    # 0, 1 and 0: for RS_drawMatricesAdd, RS_drawMatricesAddMixed, RS_meshMixMatrices and others that work with matrices
    .global lbl_8003A934
lbl_8003A934:
    .float      0.0, 1.0
    .global lbl_8003A93C
lbl_8003A93C:
    .float      0.0
