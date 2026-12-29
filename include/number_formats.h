#ifndef NUMBER_FORMATS_H
#define NUMBER_FORMATS_H

// The processor turns small whole numbers into floats and back by itself: its quantization registers 2 to 5 stand for the four types that the compiler counts on.
// Each thread has its own registers, so each one begins with this.

#include "math_asm.h"

inline void RS_setUpNumberFormats()
{
    RS_SET_QUANTIZATION(2, PACKED_U8);
    RS_SET_QUANTIZATION(3, PACKED_U16);
    RS_SET_QUANTIZATION(4, PACKED_S8);
    RS_SET_QUANTIZATION(5, PACKED_S16);
}

// The same as the functions in main.dol have it: each has a static variable of its own that says it has been done, but nobody asks.
struct FastCastSetup {
    unsigned char is_done; // UNUSED: never read

    FastCastSetup() { is_done = 0; }

    void RS_setUp()
    {
        RS_USE_FLOAT_REGISTER_0();
        RS_setUpNumberFormats();
        is_done = 1;
    }
};

#endif
