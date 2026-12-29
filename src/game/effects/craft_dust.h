#ifndef CRAFT_DUST_H
#define CRAFT_DUST_H

// The dust, or the water, that a craft stirs up when it flies low. Some nodes of the model are the corners of an outline. Where an edge of it is near the
// ground, particles come up between the line that it was over in the last frame and the one that it is over now.

#include "effects/effect.h"
#include "objects/object.h"

enum { CRAFT_DUST_MAX_LINES = 32, CRAFT_DUST_COLOR_COUNT = 16 };

// The line on the ground below an edge.
struct CraftDustLine {
    Vec3 old_start; // where it was in the last frame
    Vec3 old_way;
    Vec3 start;
    Vec3 way; // to its other end
    float height; // of the edge's first corner, but the other way round: 1 is on the ground, 0 at maxHeightAbove
    int is_water; // it is on water
};

struct CraftDust {
    const FXPARAM_CraftSurfaceDust *params;
    FXPDLCraftDustSurface *system;
    int effect; // the handle of system, or -1
    Transform place; // of the craft
    CraftDustLine lines[CRAFT_DUST_MAX_LINES];
    unsigned int old_lines; // which ones there were in the last frame, a bit for each
    unsigned int used_lines; // and in this one
    int line_count;
    int moved_count; // how many there are in both
    Color colors[CRAFT_DUST_COLOR_COUNT]; // for water

    CraftDust() : system(0), effect(-1) {}
    ~CraftDust() { PDLManager::RS_remove(effect); }
};

extern "C" {

// adds a particle
void RS_craftDustCreateSystem(CraftDust *dust); // makes its particle system again if it is gone
void RS_craftDustEmit(CraftDust *dust, float seconds); // makes the particles of a frame

}

#endif
