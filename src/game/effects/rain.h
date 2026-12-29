#ifndef RAIN_H
#define RAIN_H

// The rain around the camera. The space that the camera sees is divided into cubes, which move down with the wind. All cubes use the same
// display list, but each one begins at another place in a long list of random drops.

#include "common.h"
#include "levels/level.h"
#include "math/vector.h"

// One end of a drop in the display list.
struct RainVertex {
    u8 matrix; // which of the two position matrices: 0 for the front of a drop, 3 for its tail
    u16 position; // in the list of places
    u16 color;
} __attribute__((packed));

struct RainDrop {
    RainVertex front;
    RainVertex tail;
};

struct RainDisplayList {
    u8 command; // DISPLAY_LIST_LINES
    u16 vertex_count;
    RainDrop drops[0]; // as many as there are in a cube
} __attribute__((packed));

struct FXrain2 {
    int is_off; // 1: neither drawn nor moved on, during some cutscenes
    float strength; // 0: no rain, 1: all drops
    float target_strength;
    float strength_speed; // how much the strength changes per second until it is there
    Vec3 offset; // how far the cubes have moved
    unsigned int boxes_per_side; // how many cubes there are along each axis, an odd number
    float box_size;
    float box_radius;
    u8 *display_list; // for one cube; the places and the colors are behind it
    unsigned int display_list_size;
    unsigned char unk_30[0x3c - 0x30];
    short *positions; // x, y and z of both ends of each random drop, with 15 bits behind the point
    u16 *colors; // of both ends of each drop, for each step of the strength (4 bits for each channel)
    const RainSettings *settings;

    FXrain2(const RainSettings *settings) NAMED(FXrain2__ctor);
    ~FXrain2();

    void RS_setupDisplayData() NAMED(FXrain2__RS_setupDisplayData);
    RainDrop drops[0]; // as many as there are in a cube
    void RS_setupDraw() NAMED(FXrain2__RS_setupDraw); // sets the graphics chip up for the drops
    void RS_drawBoxes(ViewCamera *camera) NAMED(FXrain2__RS_drawBoxes); // draws all cubes that the camera sees
    void RS_update(float seconds) NAMED(FXrain2__RS_update); // moves the rain
    void RS_draw() NAMED(FXrain2__RS_draw); // draws it
    void RS_setStrength(float strength, float seconds) NAMED(FXrain2__RS_setStrength); // it gets this strong within so many seconds
    void RS_moveDrops(float seconds) NAMED(FXrain2__RS_moveDrops); // lets the drops fall
    void RS_updateStrength(float seconds) NAMED(FXrain2__RS_updateStrength); // changes the strength
    void RS_getDirection(Vec3 *direction) const NAMED(FXrain2__RS_getDirection); // that the drops fall in
    void RS_getDropLine(Vec3 *line, Matrix34 matrix) const NAMED(FXrain2__RS_getDropLine); // from the front of a drop to its tail, turned by matrix
};

extern "C" {

extern FXrain2 *level_rain; // or 0
extern Color rain_material_color; // the drops are lit with this one

void RS_rainUpdate(float seconds); // these two do the same for the rain of the level, if it has any
void RS_rainDraw();
float cbrtf(float value); // cbrtf of the C runtime: the cube root

}

// The direction that the rain falls in.
inline void RS_getRainDirection(const FXrain2 *rain, Vec3 *direction)
{
    Matrix34 rotation;
    float pitch = rain->settings->direction_pitch;
    float yaw = rain->settings->direction_yaw;

    RS_mtxFromRotX(rotation, pitch);
    RS_mtxRotY(rotation, yaw);
    fn_8003E8E0(direction, rotation, &z_vector);
}

#endif
