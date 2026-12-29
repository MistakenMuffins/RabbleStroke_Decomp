#ifndef CLOAKING_DEVICE_H
#define CLOAKING_DEVICE_H

#include "characters/character.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"

// A flash of lightning that comes down from a place. Its picture always stands upright and turns towards the camera.
struct Arc {
    float time_left; // below 0: so long until it starts
    float duration;
    float flicker_time; // until it changes its picture
    Vec3 position; // the middle of its upper end
    short half_width;
    short height;
    unsigned char texture;
    unsigned char unk_1d[3];
};

enum { ARC_TEXTURE_COUNT = 3, ARC_COUNT = 30 };

struct OBJcloakingDeviceAI : OBJsimpleAI {
    TextureObject textures[ARC_TEXTURE_COUNT]; // lightning0, lightning1, ...
    Material material;
    unsigned char texture_count;
    Arc arcs[ARC_COUNT];
    unsigned char arc_count;
    float longest_pause;
    float longest_duration;
    float width;
    float height;

    OBJcloakingDeviceAI(int type) NAMED(OBJcloakingDeviceAI__ctor);
    virtual void RS_draw(int mode) NAMED(OBJcloakingDeviceAI__RS_draw);
    virtual void RS_delete();
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual int RS_destroyed(Message *message);
    virtual void RS_update();
};

extern "C" {

void RS_arcEffectInit(OBJcloakingDeviceAI *device);
void RS_cloakingArcRandomize(OBJcloakingDeviceAI *device, Arc *arc); // gives it new random values
void RS_cloakingArcsUpdate(OBJcloakingDeviceAI *device, float seconds);
void RS_cloakingArcsDraw(OBJcloakingDeviceAI *device, int mode);
}

#endif
