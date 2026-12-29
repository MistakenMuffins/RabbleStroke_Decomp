#ifndef AREA_H
#define AREA_H

#include "level_data/level_data.h"
#include "math/vector.h"

// The areas of a level.

// Those without height count at any height.
enum {
    AREA_BALL = 0,
    AREA_CIRCLE = 1,
    AREA_BOX = 2,
    AREA_RECTANGLE = 3,
    AREA_TURNED_BOX = 4, // its sides don't lie along the axes of the world
    AREA_TURNED_RECTANGLE = 5
};

#define AREA_CARRIER_NONE 255

struct Area {
    unsigned char kind;
    unsigned char carrier; // which one of area_carriers it moves with, or AREA_CARRIER_NONE
    union {
        struct {
            Vec3 center;
            float radius_squared;
            float radius;
        } round;
        struct {
            Vec3 low;
            Vec3 size;
        } box;
        struct {
            Vec3 axes[3]; // of length 1
            float low[3]; // along each axis
            float high[3];
            float size[3];
        } turned;
    } u;
    Vec3 center;
};

// An object that areas move with.
struct AreaCarrier {
    L3Dobject *l3d_obj; // the first object that was made from this
    Matrix34 place; // of the areas on the object
    Matrix34 to_area; // from the world to where the areas are given; made by RS_areaContainsPoint
    int frame; // in which that was done, see RS_gamehubGetFrame
};

extern "C" {

extern Area *level_areas; // all areas
extern Area **areas_by_number; // the same, by the number of their level data
extern AreaCarrier *area_carriers; // may be 0

L3Dobject *RS_areaGetCarrier(L3Dobject *area); // the level data of the object that an area moves with, or 0
void RS_areasFree(); // frees all areas

}

#endif
