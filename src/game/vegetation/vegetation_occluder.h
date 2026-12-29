#ifndef VEGETATION_OCCLUDER_H
#define VEGETATION_OCCLUDER_H

// What the trees that are near a view hide. The picture is divided into columns; a bit says that a near tree fills a column, and what is further away and only
// in such columns is not drawn.

#include "math/hull.h"
#include "math/vector.h"

struct ViewCamera;

enum {
    OCCLUDER_MAX_HALF_WIDTH = 768,
    OCCLUDER_WORD_BITS = 32,
    OCCLUDER_WORD_COUNT = 2 * OCCLUDER_MAX_HALF_WIDTH / OCCLUDER_WORD_BITS
};

struct VegetationOccluder {
    int half_width; // the columns go from -half_width to half_width - 1
    float scale; // how many columns something 1 wide has at a distance of 1
    Matrix34 world_to_view; // seen from above: only the way the view looks along the ground counts
    TwoPlanes top; // the two sides of what the view sees that are at its upper edge
    unsigned int *middle; // the word of column 0
    unsigned int words[OCCLUDER_WORD_COUNT]; // a bit for each column, the highest one first
};

extern "C" {

void RS_vegetationOccluderSetCamera(VegetationOccluder *occluder, const ViewCamera *camera, float width); // where the view is now
void RS_vegetationOccluderBegin(VegetationOccluder *occluder, const ViewCamera *camera, float width); // the same, and nothing is hidden yet

// These three work on the columns from first to last; words: VegetationOccluder::middle.
void RS_vegetationOccluderHideColumns(unsigned int *words, int first, int last); // now they are hidden
void RS_vegetationOccluderClearColumns(unsigned int *words, int first, int last); // now they are not
int RS_vegetationOccluderAreColumnsHidden(const unsigned int *words, int first, int last); // whether all of them are hidden

// Whether an upright cylinder can be seen. hides: from now on it hides its columns, if it can be.
int RS_vegetationOccluderCanSee(VegetationOccluder *occluder, const Vec3 *place, int hides, float radius);
// It hides its columns. checks_height: only if place, its top, is above the picture.
void RS_vegetationOccluderAddCylinder(VegetationOccluder *occluder, const Vec3 *place, float radius, int checks_height);
// Divides it into so many upright strips and sets a bit for each one that can be seen, the lowest one for the one that is furthest right.
void RS_vegetationOccluderGetVisibleStrips(VegetationOccluder *occluder, const Vec3 *place, unsigned int *visible_strips, unsigned int count, float radius);

}

#endif
