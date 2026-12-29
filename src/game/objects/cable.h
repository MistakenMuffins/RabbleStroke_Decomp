#ifndef CABLE_H
#define CABLE_H

// Not in object.h because of the TAGpoint.

#include "objects/object.h"
#include "physics/physics.h"
#include "player/tag_point.h"
#include "shading/tev.h"

struct TextureFile;

enum { // OBJbasicCable::cable_flags
    CABLE_IS_OUT = 1,
    CABLE_UNK_2 = 2 // always set and cleared along with it
};

struct OBJbasicCable : R3Object {
    unsigned char unk_158[0x15c - 0x158];
    int cable_flags; // CABLE_...
    PHYSICScloth *cloth; // the cable is a cloth with one row of particles, which are all held at first
    PHYSICScollisionGame *ground;
    unsigned int spring_count; // these connect each particle with the next one
    PHYSICSforceSpring **springs;
    unsigned int bend_spring_count; // these connect it with the one after that
    PHYSICSforceSpring **bend_springs;
    unsigned int segment_count; // which is also the number of particles
    unsigned int particle_count; // how many of them are out; the cable gets longer by one at a time
    float segment_length;
    Vec3 last_place; // where the start was when the newest particle came out; the next one comes out when it is far enough away from there
    TAGpoint start; // where the cable comes out; the newest particle is the one next to it
    TAGpoint end; // where its first particle is while that is held; see also RS_cableCarryObject
    int unk_618;
    int tears_off_start; // whether it tears off its start, and off its end, when the spring there is too long
    int tears_off_end;
    float start_tear_stretch; // how far that spring is stretched when it does so (PHYSICSforceSpring::RS_getStretch), at the start and at the end
    float end_tear_stretch;
    int carries_object;

    // Where the newest particle is.
    Vec3 &RS_getNewestPosition()
    {
        PHYSICSparticleSystem &system = cloth->system;

        return system.positions[RS_getParticleCount() - 1];
    }

    OBJbasicCable(int type) : R3Object(type) {}
    virtual void RS_draw(int mode) NAMED(OBJbasicCable__RS_draw);
    virtual int RS_init(unsigned int segment_count, float length) NAMED(OBJbasicCable__RS_init);
    virtual void RS_makeCloth() NAMED(OBJbasicCable__RS_makeCloth);
    virtual void RS_initMaterial() NAMED(OBJbasicCable__RS_initMaterial); // finds the texture and makes the material for drawing, for all cables
    virtual unsigned int RS_getSegmentCount() NAMED(OBJbasicCable__RS_getSegmentCount);
    virtual unsigned int RS_getParticleCount() NAMED(OBJbasicCable__RS_getParticleCount);
    virtual float RS_getSegmentLength() NAMED(OBJbasicCable__RS_getSegmentLength);
    virtual unsigned int RS_getSpringCount() NAMED(OBJbasicCable__RS_getSpringCount);
    virtual void RS_reset() NAMED(OBJbasicCable__RS_reset);
    virtual void RS_tieEnds() NAMED(OBJbasicCable__RS_tieEnds);
    virtual int RS_canGrow() NAMED(OBJbasicCable__RS_canGrow); // whether the next particle can come out
    virtual void RS_grow() NAMED(OBJbasicCable__RS_grow); // lets it out
    virtual void RS_updateCloth() NAMED(OBJbasicCable__RS_updateCloth);
    virtual void RS_pullOut(const TAGpoint &new_start, const TAGpoint &new_end) NAMED(OBJbasicCable__RS_pullOut); // sets both and lets out as much as is needed
    virtual void RS_moveToStart() NAMED(OBJbasicCable__RS_moveToStart); // puts all particles there, if it is not in use yet
    virtual void RS_pullIn() NAMED(OBJbasicCable__RS_pullIn); // resets it if it is out
    virtual void RS_moveTo(const Vec3 &position) NAMED(OBJbasicCable__RS_moveTo);

    const Vec3 &RS_getEnd() NAMED(OBJbasicCable__RS_getEnd); // where its free end is: its first particle, or what it hangs on as long as none is out.
    virtual void RS_delete() NAMED(OBJbasicCable__RS_delete); // deletes it, with its cloth
    void RS_drawLines() NAMED(OBJbasicCable__RS_drawLines); // and this draws it, as lines
    static OBJbasicCable *RS_create(int type, unsigned int segment_count, float length) NAMED(OBJbasicCable__RS_create);
    virtual void RS_update() NAMED(OBJbasicCable__RS_update);
    void RS_setupDraw() NAMED(OBJbasicCable__RS_setupDraw); // prepares the graphics chip for drawing it
    virtual int RS_handleMessage(Message *message);
};

extern "C" {

int RS_cableIsStartHeld(OBJbasicCable *cable); // whether its last particle is held
int RS_cableIsEndHeld(OBJbasicCable *cable); // whether its first particle is held
// Takes the object that the end is attached to along with the first particle. moves_object: with its RS_setTransform, and the particle
// follows to where it went.
void RS_cableCarryObject(OBJbasicCable *cable, int moves_object);

void RS_cableLetGoStart(OBJbasicCable *cable); // lets its last particle go, which the start holds
void RS_cableLetGoEnd(OBJbasicCable *cable); // and its first one, which the end holds
void RS_cableCheckTear(OBJbasicCable *cable); // calls these two if it is pulled so much that it tears off (OBJbasicCable::tears_off_start)
float RS_cableGetEndStretch(OBJbasicCable *cable); // how far its first spring is stretched (PHYSICSforceSpring::RS_getStretch), 1 if it has none
void RS_cableSetGravity(OBJbasicCable *cable, float gravity); // sets the gravity of its cloth: along y

extern int cable_count; // how many cables there are, or rather: how often one was set up and not deleted yet
extern TextureObject cable_texture_object; // that and the next one: for drawing all cables
extern Material cable_material;
extern TextureFile *cable_texture; // the texture of all cables, or 0: then the next one that is set up finds it and makes the material again

}

#endif
