#ifndef FLOATY_FORCE_OBJECT_H
#define FLOATY_FORCE_OBJECT_H

// The X-wing in the swamp of Dagobah, which Luke lifts with the Force: the player has to tap at an even pace.

#include "level_data/level_data.h"
#include "objects/object.h"
#include "math/vector.h"

// Its level data.
struct L3DfloatyForceObject : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    unsigned char unk_50[0x8c - 0x50];
    unsigned int finish_flag; // these are handles; if this flag is set, it can be lifted all the way (can_finish)
    unsigned int hint_area;
    unsigned int keys[5]; // the places on its way, after its own; 0: no more
    float unk_a8[3]; // copied to the object
    int first_script; // these two run when it has been lifted for the first part; in bytes from its start, 0: none
    int last_script; // instead of the first one, if can_finish is set
};

// A point of its hull, for the splashes where it goes through the water.
struct HullPoint {
    Vec3 position;
    Vec3 velocity;
    float speed;
    float height; // above the water
    float crossing; // -1 at first; where the line to the next point goes through the water, from 0 to 1
};

struct OBJfloatyForceObjectAI;
extern "C" void RS_floatyAddTap(OBJfloatyForceObjectAI *object); // the player has tapped the button

enum { HULL_POINT_COUNT = 22, FLOATY_KEY_COUNT = 6, FLOATY_TAP_COUNT = 8 };

// What it does, in state.
enum {
    FLOATY_LIFTING = 0, // it rises while the player taps, and sinks else
    FLOATY_FALLING = 1, // back to where it started
    FLOATY_FINISHING = 2, // rises the rest of the way by itself
    FLOATY_DONE = 3
};

struct OBJfloatyForceObject : OBJsimple {
    OBJfloatyForceObject(int type) : OBJsimple(type) {}
    virtual void RS_delete();
};

struct OBJfloatyForceObjectAI : OBJfloatyForceObject {
    HullPoint hull_points[HULL_POINT_COUNT];
    float water_height;
    int has_hull_points;
    L3DfloatyForceObject *floaty_l3d_obj;
    L3Dobject *hint_area; // the hint is shown while the player is in it; can be 0
    int is_hint_shown;
    Quaternion rotations[FLOATY_KEY_COUNT]; // the way that it takes
    Vec3 positions[FLOATY_KEY_COUNT];
    float times[FLOATY_KEY_COUNT];
    unsigned int key_count;
    float time; // where on that way it is; 1 at the end of the first part
    int state;
    int makes_splashes; // 1: has_hull_points gets set, once it is on water
    float taps[FLOATY_TAP_COUNT]; // seconds between the player's taps, the newest first; below 0: none yet
    float tap_rate; // in a second
    float tap_unevenness;
    float speed; // of time
    float unk_590[3]; // from the level data
    int can_finish;

    int RS_isWater() const { return water_height >= -10000.0f; } // whether the level has any

    OBJfloatyForceObjectAI(int type) : OBJfloatyForceObject(type) {}
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_delete();
    virtual int RS_handleMessage(Message *message);
};

extern "C" {

extern float last_floaty_height; // how high the X-wing was in the last frame
extern const Vec3 floaty_hull_points[HULL_POINT_COUNT]; // where its hull points are on it

void RS_floatyUpdateSplashes(OBJfloatyForceObjectAI *object); // moves the hull points and makes the splashes
void RS_floatyUpdate(OBJfloatyForceObjectAI *object);
void RS_floatyMeasureTaps(OBJfloatyForceObjectAI *object); // works out tap_rate and tap_unevenness

}

#endif
