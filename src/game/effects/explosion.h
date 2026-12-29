#ifndef EXPLOSION_H
#define EXPLOSION_H

// Explosions and smoke that are objects of their own.

#include "effects/effect.h"
#include "level_data/level_data.h"
#include "player/player.h"

// Pieces of fire that fly away from an explosion, with a trail of smoke.
struct OBJplumeExplo : R3Object {
    float time_left; // in seconds
    float spark_wait; // until the next particle
    Transform start_place;

    OBJplumeExplo(int type) : R3Object(type) {}
    virtual void RS_start(const Transform *place, float extra_time); // starts it; it lasts up to half of extra_time longer or shorter
    virtual void RS_update();
    virtual void RS_delete();
};

// Smoke in the air again and again, at a place that is in the level data: a ball or a box.
struct OBJflakSmokeHarvey : R3Object {
    const L3DsmokeBall *l3d_ball; // one of these two; the other one is 0
    const L3DsmokeBox *l3d_box;
    unsigned char unk_160[0x164 - 0x160];
    float height_range; // from the lowest place to the highest one
    float particle_count; // how many still have to be made
    float rate_low; // how many there are in a second: a random number between these two
    float rate_high;
    PDLDomainValue size;
    PDLDomainValue life_time; // in seconds
    PDLDomainValue growth;
    PDLDomainValue speed;
    PDLDomainValue angle; // how far from straight up it flies, in degrees
    int rotation_low; // in degrees per second, to either side
    int rotation_high;
    Message message; // for the craft that it has hit
    int target_handle; // of that craft
    Vec3 hit_direction; // from the smoke to the craft
    int damage; // in the middle of a puff
    int is_dangerous;
    int sends_message; // in the next frame
    float hit_radius; // as a part of the size that the puff has at the moment
    Transform place; // a unit ball or box becomes the whole place with this
    Sphere bounds; // around it

    OBJflakSmokeHarvey(int type) : R3Object(type) { RS_messageInit(&message); }

    // What the message says until something is hit.
    void RS_resetMessage()
    {
        message.shot_handle = -1;
        message.hit = 0;
        message.direction = 0;
        message.sender_handle = -1;
        message.damage = 0;
        message.side = SIDE_IMPERIAL;
        message.type = MESSAGE_FLAK;
        message.weapon = WEAPON_ID_EXPLOSION;
        sends_message = 0;
        target_handle = -1;
    }

    static OBJflakSmokeHarvey *RS_create(int type) NAMED(OBJflakSmokeHarvey__RS_create); // makes one
    int RS_initBall(const L3DsmokeBall *l3d_ball) NAMED(OBJflakSmokeHarvey__RS_initBall);
    int RS_initBox(const L3DsmokeBox *l3d_box) NAMED(OBJflakSmokeHarvey__RS_initBox);
    int RS_isConditionMet() const NAMED(OBJflakSmokeHarvey__RS_isConditionMet);
    virtual void RS_update();
    int RS_hitCraft(const Vec3 *position, float size, float progress) NAMED(OBJflakSmokeHarvey__RS_hitCraft);
    virtual int RS_calcSphere(Sphere *result);
    virtual const Sphere *RS_getSphere();
    virtual int RS_calcBox(Transform *result);
    virtual void RS_delete();
};

// Explosions in the air again and again, at a place that is in the level data. As in OBJflakSmokeHarvey.
struct OBJflakExploHarvey : R3Object {
    const L3DflakBall *l3d_ball;
    const L3DflakBox *l3d_box;
    unsigned char unk_160[0x164 - 0x160];
    float explosion_count;
    float rate_low;
    float rate_high;
    PDLDomainValue diameter;
    PDLDomainValue animation_speed;
    PDLDomainValue unk_190; // not used
    int rotation_low;
    int rotation_high;
    Message message;
    int target_handle;
    Vec3 hit_direction;
    int damage;
    int is_dangerous;
    int sends_message;
    float hit_radius;
    Transform place;
    Sphere bounds;

    OBJflakExploHarvey(int type) : R3Object(type) { RS_messageInit(&message); }

    // What the message says until something is hit.
    void RS_resetMessage()
    {
        message.shot_handle = -1;
        message.hit = 0;
        message.direction = 0;
        message.sender_handle = -1;
        message.damage = 0;
        message.side = SIDE_IMPERIAL;
        message.type = MESSAGE_FLAK;
        message.weapon = WEAPON_ID_EXPLOSION;
        sends_message = 0;
        target_handle = -1;
    }

    int RS_initBall(const L3DflakBall *l3d_ball) NAMED(OBJflakExploHarvey__RS_initBall); // starts it with a ball; returns 1
    int RS_initBox(const L3DflakBox *l3d_box) NAMED(OBJflakExploHarvey__RS_initBox); // and with a box
    // whether the flag and the counter in the level data allow the explosions now
    int RS_isConditionMet() const NAMED(OBJflakExploHarvey__RS_isConditionMet);
    virtual void RS_update();
    int RS_hitCraft(const Vec3 *position, float size, float progress) NAMED(OBJflakExploHarvey__RS_hitCraft);
    virtual int RS_calcSphere(Sphere *result);
    virtual const Sphere *RS_getSphere();
    virtual int RS_calcBox(Transform *result);
    virtual void RS_delete();
};

extern "C" {

// The colors of the smoke that an OBJplumeExplo leaves: one of the first at random, one of the second by how much light there is.
extern const Color plume_trail_smoke_colors[8];
extern const Color plume_end_smoke_colors[8];

void RS_flakExplosionsCreate(); // makes all flak explosions of the level data
void RS_flakSmokesCreate(); // makes all its smoke of the same kind

// While an explosion is there: whether it hits the craft of a player. Then it returns 0, so that it is not called again.
int RS_flakExplosionCallback(void *callback_data, const Vec3 *position, float size, float progress); // calls the next one

// The same for smoke.
int RS_flakSmokeCallback(void *callback_data, const Vec3 *position, float size, float progress);

}

#endif
