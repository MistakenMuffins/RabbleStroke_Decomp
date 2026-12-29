#ifndef MATH_ASM_H
#define MATH_ASM_H

#ifndef MATH_ASM_MACROS_ONLY // defined where the game's vectors are not known
#include "math/vector.h"
#endif

// Small helpers for what the processor can do and C++ has no words for.

#ifndef MATH_ASM_MACROS_ONLY

// From a (t = 0) to b (t = 1).
inline float RS_lerp(float a, float b, float t)
{
    float result;

    asm("fmuls 0,%2,%3\n\tfnmsubs %0,%1,%3,%1\n\tfadds %0,%0,0" : "=f"(result) : "f"(a), "f"(b), "f"(t) : "fr0");
    return result;
}

inline void Vec3::RS_setLerp(const Vec3 &from, const Vec3 &to, float t)
{
    u.values[0] = RS_lerp(from.u.values[0], to.u.values[0], t);
    u.values[1] = RS_lerp(from.u.values[1], to.u.values[1], t);
    u.values[2] = RS_lerp(from.u.values[2], to.u.values[2], t);
}

inline float RS_clamp(float value, float low, float high)
{
    float result;

    asm("fsubs 0,%1,%2\n\tfsubs 4,%3,%1\n\tfsel %0,0,%1,%2\n\tfsel %0,4,%0,%3"
        : "=&f"(result) : "f"(value), "f"(low), "f"(high) : "fr0", "fr4");
    return result;
}

inline float RS_abs(float value)
{
    float result;

    asm("ps_abs %0,%1" : "=f"(result) : "f"(value));
    return result;
}

inline float RS_min(float a, float b)
{
    float result;

    asm("fsubs 0,%2,%1\n\tfsel %0,0,%1,%2" : "=f"(result) : "f"(a), "f"(b) : "fr0");
    return result;
}

inline float RS_max(float a, float b)
{
    float result;

    asm("fsubs 0,%1,%2\n\tfsel %0,0,%1,%2" : "=f"(result) : "f"(a), "f"(b) : "fr0");
    return result;
}

// The lower and the higher of two numbers again, with a comparison and a branch.
inline float RS_minPlain(const float a, const float b)
{
    return a <= b ? a : b;
}

inline float RS_maxPlain(const float a, const float b)
{
    return a >= b ? a : b;
}

// Stores a number in 16 bits, which particles do to save memory. The game sets up two formats: 6 and 7, a graphics
// quantization register each.
inline void RS_storeShort(short &result, float value, int format)
{
    if (format == 6)
        asm volatile("psq_st %1,%0,1,6" : "=m"(result) : "f"(value));
    else
        asm volatile("psq_st %1,%0,1,7" : "=m"(result) : "f"(value));
}

// The same for effects where format 7 has no sign.
inline void RS_storeShort(u16 &result, float value)
{
    asm volatile("psq_st %1,%0,1,7" : "=m"(result) : "f"(value));
}

// The same for a vector, always in format 6: x and y at once, then z.
inline void RS_storeShortVector(PackedVec3 &result, Pair xy, float z)
{
    asm volatile("psq_st %2,%0,0,6\n\tpsq_st %3,%1,1,6" : "=m"(result), "=m"(result.z) : "f"(xy), "f"(z));
}

// An estimate of 1 / sqrt(value).
inline float RS_estimateInverseSqrt(float value)
{
    float result;

    asm("frsqrte %0,%1" : "=f"(result) : "f"(value));
    return result;
}

// The opposite of RS_storeShort: a number out of 16 bits.
inline float RS_loadShort(const short &value, int format) return result;
{
    if (format == 6)
        asm volatile("psq_l %0,%1,1,6" : "=f"(result) : "m"(value));
    else
        asm volatile("psq_l %0,%1,1,7" : "=f"(result) : "m"(value));
}

// The same for effects where format 7 has no sign.
inline float RS_loadShort(const u16 &value) return result;
{
    asm volatile("psq_l %0,%1,1,7" : "=f"(result) : "m"(value));
}

// Reads a whole PackedVec3 or PackedDirection, in format 6: x and y as a pair, z as a number.
#define RS_LOAD_PACKED_PARTS(result_xy, result_z, packed) \
    asm volatile("psq_l %0,%2,0,6\n\tpsq_l %1,%3,1,6" : "=&f"(result_xy), "=f"(result_z) : "m"(packed), "m"((packed).z))

// The same into a Vec3.
#define RS_LOAD_PACKED_VECTOR(result, packed) \
    { \
        Pair packed_xy; \
        float packed_z; \
        RS_LOAD_PACKED_PARTS(packed_xy, packed_z, packed); \
        (result).u.parts.xy.pair = packed_xy; \
        (result).u.parts.z = packed_z; \
    }

// The other way round: a whole Vec3 into a PackedVec3 or PackedDirection (about 500 places).
#define RS_STORE_PACKED_VECTOR(packed, vector) \
    asm volatile("psq_st %2,%0,0,6\n\tpsq_st %3,%1,1,6" : "=m"(packed), "=m"((packed).z) \
                 : "f"((vector).u.parts.xy.pair), "f"((vector).u.parts.z))

// The same where x, y and z are three variables of the caller. y has to follow x: both are written together, through x. Only in 1 place, PDLDomainDirVector__RS_getPackedRandomDirection.
#define RS_STORE_PACKED_PARTS(x, z_out, vector) \
    asm volatile("psq_st %2,%0,0,6\n\tpsq_st %3,%1,1,6" : "=m"(x), "=m"(z_out) \
                 : "f"((vector).u.parts.xy.pair), "f"((vector).u.parts.z))

// The same in format 7, for a PackedVec3.
#define RS_STORE_PACKED_SIZE(packed, vector) \
    asm volatile("psq_st %2,%0,0,7\n\tpsq_st %3,%1,1,7" : "=m"(packed), "=m"((packed).z) \
                 : "f"((vector).u.parts.xy.pair), "f"((vector).u.parts.z))

// One number in 8 bits, for effects where format 6 is that wide.
inline float RS_loadByte(const signed char &value) return result;
{
    asm volatile("psq_l %0,%1,1,6" : "=f"(result) : "m"(value));
}

// The same as RS_loadShort and RS_storeShort (format 7) and as RS_loadByte and RS_storeByte, but with the address of the number.
inline float RS_loadShortAt(const short *value) return result;
{
    asm volatile("psq_l %0,0(%1),1,7" : "=f"(result) : "b"(value));
}

inline float RS_loadByteAt(const signed char *value) return result;
{
    asm volatile("psq_l %0,0(%1),1,6" : "=f"(result) : "b"(value));
}

inline void RS_storeShortAt(short *result, float value)
{
    asm volatile("psq_st %1,0(%0),1,7" : : "b"(result), "f"(value) : "memory");
}

inline void RS_storeByteAt(signed char *result, float value)
{
    asm volatile("psq_st %1,0(%0),1,6" : : "b"(result), "f"(value) : "memory");
}

// Stores a part of a color from 0 to 1 as a byte without a sign, in format 7 and rounded to the nearest value.
#define RS_STORE_COLOR_BYTE_AT(result, value) \
    asm volatile("psq_st %1,0(%0),1,7" : : "b"(result), "f"((value) + 0.5f / 256.0f) : "memory")

inline void RS_storeByte(signed char &result, float value)
{
    asm volatile("psq_st %1,%0,1,6" : "=m"(result) : "f"(value));
}

// Two numbers at once in 16 bits and format 7, for example one and how fast it changes.
#define RS_LOAD_SHORT_PAIR(first, second, packed) \
    asm volatile("psq_l %0,%2,0,7\n\tps_merge10 %1,%0,%0" : "=&f"(first), "=f"(second) : "m"(packed))

// The same in format 6: two numbers in 8 bits, or in 16 bits in the effects whose format 6 is that wide (6 places).
#define RS_LOAD_BYTE_PAIR(first, second, packed) \
    asm volatile("psq_l %0,%2,0,6\n\tps_merge10 %1,%0,%0" : "=&f"(first), "=f"(second) : "m"(packed))

// Writes two numbers at once, in 16 bits (50 places with RS_storeTurn). The asm changes only the second half of x's register, which a float does not use.
inline void RS_storeShortPair(PackedVec2 &result, float x, float y, int format)
{
    if (format == 6)
        asm volatile("ps_merge01 %1,%1,%2\n\tpsq_st %1,%0,0,6" : "=m"(result) : "f"(x), "f"(y));
    else
        asm volatile("ps_merge01 %1,%1,%2\n\tpsq_st %1,%0,0,7" : "=m"(result) : "f"(x), "f"(y));
}

inline void RS_storeShortPair(PackedRate &result, float value, float speed, int format)
{
    if (format == 6)
        asm volatile("ps_merge01 %1,%1,%2\n\tpsq_st %1,%0,0,6" : "=m"(result) : "f"(value), "f"(speed));
    else
        asm volatile("ps_merge01 %1,%1,%2\n\tpsq_st %1,%0,0,7" : "=m"(result) : "f"(value), "f"(speed));
}

// The sine and cosine of an angle, in 8 bits and format 6.
inline void RS_storeTurn(PackedTurn &result, float sine, float cosine)
{
    asm volatile("ps_merge01 %1,%1,%2\n\tpsq_st %1,%0,0,6" : "=m"(result) : "f"(sine), "f"(cosine));
}

#endif

// Says how numbers with 8 or 16 bits lie in memory, for loading and for storing them, in the two formats that games may choose (6 and 7, as the argument
// format of the helpers above). fraction_bits: how many bits are behind the point.
enum PackedType { PACKED_U8 = 4, PACKED_U16 = 5, PACKED_S8 = 6, PACKED_S16 = 7 };

#define PACKED_FORMAT(type, fraction_bits) ((fraction_bits) << 8 | (type))

#define RS_SET_PACKED_FORMATS(format_6, format_7) \
    asm volatile("lis 3,%0\n\tlis 4,%1\n\tori 3,3,%0\n\tori 4,4,%1\n\tmtspr 918,3\n\tmtspr 919,4" \
                 : : "i"(format_6), "i"(format_7) : "r3", "r4")

// The same for one format. PACKED_BOTH: for loading and for storing, which RS_SET_PACKED_FORMATS does by itself.
#define PACKED_BOTH(format) ((format) << 16 | (format))
#define RS_SET_PACKED_REGISTER_6(format) asm volatile("mtspr 918,%0" : : "b"(format))
#define RS_SET_PACKED_REGISTER_7(format) asm volatile("mtspr 919,%0" : : "b"(format))

// The same for format 7 alone, with a number that fits into 16 bits.
#define RS_SET_PACKED_FORMAT_7(format_7) asm volatile("li 3,%0\n\tmtspr 919,3" : : "i"(format_7) : "r3")

// The same where only storing is needed.
#define RS_SET_PACKED_STORES(format_6, format_7) \
    asm volatile("li 3,%0\n\tli 4,%1\n\tmtspr 918,3\n\tmtspr 919,4" : : "i"(format_6), "i"(format_7) : "r3", "r4")

// The same for a function that lends the formats: it keeps the ones in use in two variables of the caller, and the second one sets them again.
#define RS_REPLACE_PACKED_FORMATS(old_format_6, old_format_7, format_6, format_7) \
    asm("mfspr 3,918\n\tstw 3,%0\n\tmfspr 3,919\n\tstw 3,%1\n\t" \
        "lis 3,%2\n\tori 3,3,%2\n\tmtspr 918,3\n\tlis 3,%3\n\tori 3,3,%3\n\tmtspr 919,3" \
        : "=m"(old_format_6), "=m"(old_format_7) : "i"(format_6), "i"(format_7) : "r3")

#define RS_RESTORE_PACKED_FORMATS(old_format_6, old_format_7) \
    asm volatile("lwz 3,%0\n\tmtspr 918,3\n\tlwz 3,%1\n\tmtspr 919,3" : : "m"(old_format_6), "m"(old_format_7) : "r3")

// Send a texture coordinate (format 7) or a normal (format 6) to the graphics chip, each number in 8 bits.
#define RS_WRITE_PACKED_COORD(port, s, t) \
    asm("psq_st %1,%0,1,7\n\tpsq_st %2,%0,1,7" : "=m"(port) : "f"(s), "f"(t))

#define RS_WRITE_PACKED_NORMAL(port, x, y, z) \
    asm("psq_st %1,%0,1,6\n\tpsq_st %2,%0,1,6\n\tpsq_st %3,%0,1,6" : "=m"(port) : "f"(x), "f"(y), "f"(z))

// Sets the type (PackedType) that a graphics quantization register stands for, the same for loads and stores.
#define RS_SET_QUANTIZATION(number, type) asm volatile("li 3,%0\n\toris 3,3,%0\n\tmtspr %1,3" : : "i"(type), "i"(912 + (number)) : "r3")

// Multiplies a float register by itself; nobody uses the result.
#define RS_USE_FLOAT_REGISTER_0() asm volatile("fmuls 0,0,0")

// Reads or writes a whole graphics quantization register, for code that sets them up for other functions and puts the old ones back.
#define PACKED_FORMATS(load_format, store_format) ((load_format) << 16 | (store_format))
#define RS_GET_QUANTIZATION(number, value) asm volatile("mfspr %0,%1" : "=r"(value) : "i"(912 + (number)))
#define RS_PUT_QUANTIZATION(number, value) asm volatile("mtspr %1,%0" : : "r"(value), "i"(912 + (number)))

// Keep one of the float registers that a function has to leave as it was, and put it back: once as a double and once as a pair, as neither alone gives back
// all of it. 11 places each, in the same two functions.
#define RS_SAVE_FLOAT_REGISTER(number, value) asm volatile("stfd %1,%0" : "=m"(value) : "i"(number))
#define RS_SAVE_PAIR_REGISTER(number, value) asm volatile("psq_st %1,%0,0,0" : "=m"(value) : "i"(number))
#define RS_RESTORE_FLOAT_REGISTER(number, value) asm volatile("lfd %1,%0" : : "m"(value), "i"(number))
#define RS_RESTORE_PAIR_REGISTER(number, value) asm volatile("psq_l %1,%0,0,0" : : "m"(value), "i"(number))

// The register with the upper half of the address and size of a copy between the locked cache and main memory. A thread that uses the cache has its own
// value there: the movies' thread saves and restores it when it comes and goes. 3 places read it and 2 write it
// (RS_movieThreadExchangeCache, RS_movieThreadStart).
#define RS_GET_CACHE_COPY_ADDRESS(value) asm volatile("mfspr %0,922" : "=r"(value))
#define RS_SET_CACHE_COPY_ADDRESS(value) asm volatile("mtspr 922,%0" : : "r"(value))

// Waits until everything before it is done (4 places there, after the two above).
#define RS_SYNC() asm volatile("sync")

// Makes the processor forget how it translates a virtual address, after the page table has changed.
#define RS_FORGET_TRANSLATION(address) asm volatile("tlbie %0" : : "r"(address))

// Five helpers for the virtual memory, each a single instruction that reaches a register of the processor.
//
// For a data exception: why it happened (the register DSISR; the bits are named at RS_vmOnDataException), and the address that was used (DAR).
#define RS_GET_EXCEPTION_CAUSE(cause) asm volatile("mfdsisr %0" : "=r"(cause))
#define RS_GET_EXCEPTION_ADDRESS(address) asm volatile("mfdar %0" : "=r"(address))

// Only for RS_vmInit, which sets the virtual memory up. The processor divides all addresses into 16 segments of 256 MB; this says which pages one of them has. segment: a
// constant from 0 to 15.
#define RS_SET_SEGMENT(segment, value) asm volatile("mtsr %0,%1" : : "n"(segment), "r"(value))
// Where the page table is (a physical address, with its size in the lowest bits): the processor looks up every virtual address there.
#define RS_SET_PAGE_TABLE(address) asm volatile("mtsdr1 %0" : : "r"(address))
// Where the stack ends at the moment (register 1).
#define RS_GET_STACK(stack) asm volatile("mr %0,1" : "=r"(stack))

#ifndef MATH_ASM_MACROS_ONLY
// An estimate of 1 / value (3 places, and 14 as a part of the next one).
inline float RS_estimateInverse(float value)
{
    float result;

    asm("fres %0,%1" : "=f"(result) : "f"(value));
    return result;
}

// An estimate of the square root, from the estimates of 1 / sqrt(x) and of 1 / x (17 places).
inline float RS_estimateSqrt(float value)
{
    float result;

    asm("frsqrte %0,%1\n\tfres %0,%0" : "=&f"(result) : "f"(value));
    return result;
}

// How many times 64 has to be halved to become size, a power of 2 from 1 to 64. Two places: RS_impostorUpdatePicture, and as the end of the hand-written
// RS_impostorChooseLevel.
inline int RS_countHalvings(unsigned int size)
{
    int count;

    asm("cntlzw %0,%1\n\taddi %0,%0,-25" : "=r"(count) : "r"(size));
    return count;
}

// Sets the third pair of the processor's registers that say which blocks of memory data can be reached in (DBAT2). 2 places in main.dol: RS_depthBufferMap,
// RS_depthBufferUnmap. upper: the address, the size and who may use it; lower: the physical address and how.
inline void RS_setDataBlock2(const unsigned int upper, const unsigned int lower)
{
    unsigned int off = 0; // no block while the other half changes
    unsigned int new_lower = lower;
    unsigned int new_upper = upper;

    asm volatile("mtdbatu 2,%0\n\tsync" : : "r"(off));
    asm volatile("mtdbatl 2,%0" : : "r"(new_lower));
    asm volatile("mtdbatu 2,%0\n\tsync" : : "r"(new_upper));
}

// The number of the first bit that is not set, counted from the highest one, or 32. Only in 1 place, RS_bitsTakeFirstFree.
inline int RS_findFirstClearBit(unsigned int bits)
{
    int result;

    asm("li %0,-1\n\txor %0,%1,%0\n\tcntlzw %0,%0" : "=&b"(result) : "r"(bits));
    return result;
}

#endif

#endif
