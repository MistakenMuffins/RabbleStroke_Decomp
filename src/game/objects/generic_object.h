// Objects of a level that only need a model. Their classes are in character.h.
#ifndef GENERIC_OBJECT_H
#define GENERIC_OBJECT_H

#include "characters/character.h"

// In kind of L3DgenericStatic. Only what the code shows.
enum {
    GENERIC_STATIC_METAL = 0, // these two: what its hits and the steps on it sound like (RS_hitPlaySound, RS_footstepGetSurface)
    GENERIC_STATIC_EARTH = 3,
    GENERIC_STATIC_UNK_5 = 5, // OBJgenericStatic::RS_initFromLevel sets a number of its model
    GENERIC_STATIC_UNK_6 = 6, // the flag 6 is only set if it is lower than -1500
    GENERIC_STATIC_WOOD = 7, // as the first two
    GENERIC_STATIC_WOODEN_FLOOR = 8, // steps on it sound like on wood, hits do not
    GENERIC_STATIC_LANDSCAPE = 9 // hits look like hits on the landscape (OBJgenericStatic::RS_showHit)
};

// One with an animated model.
struct L3DgenericAnimated : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    unsigned char unk_50[0x60 - 0x50];
    int is_hidden_first; // it is not drawn before its animation begins
    int is_looping; // it plays from the start and never ends
    float speed; // 1: 24 frames per second
    int unk_6c; // two settings for the flags of the object
    int unk_70;
};

// In kind of L3DgenericMoving.
enum {
    GENERIC_MOVING_EXPLODES = 2, // it explodes when it hits something
    GENERIC_MOVING_TURBINE = 3, // a turbine, from the effect of its hits
    GENERIC_MOVING_SWIMS = 4, // a fish: it leaves a wake on the water, and ripples and a sound when it comes up; steps on it sound like on mud
    GENERIC_MOVING_EARTH = 5, // these two: what steps on it sound like
    GENERIC_MOVING_WOOD = 6
};

// In play_state of OBJgenericStaticAnimated.
enum {
    GENERIC_ANIMATION_WAITS = 0,
    GENERIC_ANIMATION_PLAYS = 1,
    GENERIC_ANIMATION_DONE = 2
};

// An animation as a file has it: where its clip begins, counted from the start of the file.
struct AnimationFile {
    union {
        int clip_offset;
        unsigned char bytes[4]; // the real length is in the file
    };

    AnimClip *RS_getClip() { return (AnimClip *)&bytes[clip_offset]; }
};

typedef OBJgeneric<R3Object> GenericObject;

extern "C" {

// Looks where a line hits a model. Returns 0 if it misses it.
int RS_rayHitsModelTriangles(int model_handle, Matrix34 matrix, const Vec3 *start, const Vec3 *direction, float length, int unk_r7, GroundHit *hit);
extern const Vec3 generic_water_effect_places[2]; // where its wake starts, (0, 0, -2), and how far ahead of it the ripples start, (0, 0, 2)
extern const int generic_moving_hit_type; // the only type of objects that it can hit in OBJgenericMoving::RS_update
int RS_genericObjectShowDestroyedModel(GenericObject *object, Message *message);
void OBJgeneric__RS_showHit(GenericObject *object, Message *message);

}

#endif
