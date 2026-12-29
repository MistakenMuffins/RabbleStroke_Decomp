#ifndef SHA1_H
#define SHA1_H

// SHA-1 in C, by Steve Reid (public domain, 1996).

#include "common.h"

struct SHA1_CTX {
    u32 state[5];
    u32 count[2]; // bits so far, the low word first
    unsigned char buffer[64];
};

enum { SHA1_DIGEST_SIZE = 20 };

extern "C" {

void SHA1Transform(u32 state[5], const unsigned char buffer[64]); // hashes one block of 64 bytes
void SHA1Final(unsigned char digest[SHA1_DIGEST_SIZE], SHA1_CTX *context); // adds the padding and gives the result back
// What the game compares a password with. Returns SHA1_DIGEST_SIZE bytes that the next call overwrites.
unsigned char *RS_hashPassword(const char *password, int length);

}

// Sets the starting values.
inline void SHA1Init(SHA1_CTX *context)
{
    context->state[0] = 0x67452301;
    context->state[1] = 0xEFCDAB89;
    context->state[2] = 0x98BADCFE;
    context->state[3] = 0x10325476;
    context->state[4] = 0xC3D2E1F0;
    context->count[0] = context->count[1] = 0;
}

// Adds data to the hash.
inline void SHA1Update(SHA1_CTX *context, const unsigned char *data, u32 len)
{
    unsigned int i, j;

    j = context->count[0];
    if ((context->count[0] += len << 3) < j)
        context->count[1]++;
    j = (j >> 3) & 63;
    if (j + len > 63) {
        __builtin_memcpy(&context->buffer[j], data, i = 64 - j);
        SHA1Transform(context->state, context->buffer);
        for (; i + 63 < len; i += 64)
            SHA1Transform(context->state, &data[i]);
        j = 0;
    } else {
        i = 0;
    }
    __builtin_memcpy(&context->buffer[j], &data[i], len - i);
}

#endif
