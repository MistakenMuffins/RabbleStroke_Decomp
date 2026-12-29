#ifndef RANDOM_H
#define RANDOM_H

#include "globals.h"

// Random numbers: the well-known "minimal standard" generator of Park and Miller, seed = seed * 16807 % (2^31 - 1), in the form that never
// becomes too large for 32 bits (Schrage's).

enum { RANDOM_FACTOR = 16807, RANDOM_PRIME = 0x7fffffff, RANDOM_QUOTIENT = 127773, RANDOM_REST = 2836 }; // PRIME = FACTOR * QUOTIENT + REST

#define RANDOM_SCALE 4.65661287e-10f // 1 / 2^31

extern int rand_seed; // the last random number, 1 to 2^31 - 2. From 0 only 0 would come

// The next one.
inline int RS_getNextRandom()
{
    int quotient = rand_seed / RANDOM_QUOTIENT;

    rand_seed = RANDOM_FACTOR * (rand_seed - quotient * RANDOM_QUOTIENT) - quotient * RANDOM_REST;
    if (rand_seed < 0)
        rand_seed += RANDOM_PRIME;
    return rand_seed;
}

// 0 to 1.
inline float RS_getRandomPart() { return RS_getNextRandom() * RANDOM_SCALE; }

extern "C" {

// Another generator, with seeds that the caller keeps.
void RS_randMixSeeds(unsigned int *seed_a, unsigned int *seed_b); // makes the next random numbers of both
// Fills a table of size bytes with numbers from 0 to count - 1, each as often as its share (0 to 1) says, and shuffles it.
void RS_randFillTable(unsigned char *table, unsigned int count, const float *shares, unsigned int size, unsigned int seed_a, unsigned int seed_b);

}

#endif
