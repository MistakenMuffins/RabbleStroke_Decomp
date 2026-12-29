#ifndef BLAST_WAVES_H
#define BLAST_WAVES_H

// Flat waves of light that spread out for less than a second where a bomb goes off, and from where rockets start. Each is a square with a texture, drawn
// as a SimpleShape.

#include "shading/simple_shape.h"
#include "math/vector.h"

enum {
    BLAST_WAVE_FLASH = 0, // upright, turns around its middle: rockets
    BLAST_WAVE_RISING = 1, // lies flat, rises and grows faster and faster: bombs
    BLAST_WAVE_FLAT = 2, // lies flat and grows evenly
    BLAST_WAVE_KINDS = 3
};

struct BlastWave {
    BlastWave *next; // in its list, newer
    float time_left; // in seconds
    float age; // the same
    Transform transform;
    SimpleShape *shape;
};

struct BlastWaves {
    BlastWave *waves; // all of them
    unsigned int count;
    BlastWave *first_free;
    BlastWave *first[BLAST_WAVE_KINDS]; // a list for each kind, the oldest first
    BlastWave *last[BLAST_WAVE_KINDS];
};

extern "C" {

extern BlastWaves *blast_waves;
extern const Vec3 flat_blast_wave_corners[4]; // the corners of those that lie flat: 1 to each side
extern const Vec3 upright_blast_wave_corners[4]; // of those that stand

void RS_blastWavesClear(); // removes all of them
void RS_blastWaveAdd(int kind, const Transform *place); // adds one
void RS_blastWavesUpdate(float seconds); // lets them age, and removes those that are over
void RS_blastWavesDraw(); // draws them
void RS_fxBlastWavesInit(int count); // makes room for so many
void RS_fxBlastWavesFree(); // frees that
BlastWave *RS_blastWaveTake(BlastWaves *waves); // takes one that is free, or else the oldest
void RS_blastWaveFreeShape(BlastWave *wave); // frees its shape

}

#endif
