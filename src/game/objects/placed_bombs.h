#ifndef PLACED_BOMBS_H
#define PLACED_BOMBS_H

// Bombs that a player carries to their place.

#include "characters/character.h"
#include "collision/clsn.h"
#include "level_data/level_data.h"
#include "player/player.h"

struct L3DdetonatorCharge;

// The charge that Han places on Endor.
struct OBJdetonatorCharge : OBJsimple {
    int is_hint_shown; // the player sees the hint that he can place it
    int is_placed; // or he is just doing that
    float unk_170; // 0 at first
    L3DdetonatorCharge *record;
    Transform place; // where it belongs
    int is_in_place; // it is there; before that he has it in his hand

    OBJdetonatorCharge(int type) : OBJsimple(type) {}
    virtual ~OBJdetonatorCharge();
};

struct OBJdetonatorChargeAI : OBJdetonatorCharge {
    OBJdetonatorChargeAI(int type) : OBJdetonatorCharge(type) {}
    virtual void RS_update();
    void RS_place() NAMED(OBJdetonatorChargeAI__RS_place); // the player places it: runs its script and puts it in front of him, probably
    virtual void RS_init(L3Dobject *l3d_obj);
};

// How the bomb moves on Ralltiir: it hangs on a cable, and explodes when it hits something other than the ground.
struct CLSNhandlerRalltiirBomb : CLSNhandler {
    CLSNhandlerRalltiirBomb() : CLSNhandler(1) {}
    virtual ~CLSNhandlerRalltiirBomb();
    virtual void RS_turn(); virtual void RS_moveAndTurn(); virtual void RS_moveObject(); virtual void RS_testObjectMove();
    virtual int RS_onHit(const Vec3 *movement, const GroundHit *hit, int explodes) NAMED(CLSNhandlerRalltiirBomb__RS_onHit); // it hits something; returns whether it goes on
};

// The bomb in the level data (L3D_CLASS_RALLTIIR_BOMB).
struct L3DralltiirBomb : L3Dobject {
    unsigned char unk_34[0x8c - 0x34];
    float lift_range; // the player is shown the hint from here on
    float lift_cosine; // and if he looks this much towards the bomb
    int lift_script; // runs when it is lifted; in bytes from the start of the L3Dobject, 0: none
};

// The bomb that a snow speeder picks up on Ralltiir.
struct OBJralltiirBomb : R3Object {
    OBJralltiirBomb(int type) : R3Object(type) { object_flags |= OBJECT_IS_SIMPLE; }
    virtual void RS_delete();
};

struct OBJralltiirBombAI : OBJralltiirBomb, AI {
    int can_lift[2]; // for each player: this is the bomb that is nearest to him
    int has_hint[2]; // for each player: the hint for lifting it is shown
    int is_lifted;
    int player; // the number of the one who has lifted it, or -1
    CLSNhandlerRalltiirBomb *collision;
    int has_hit; // it explodes in the next frame
    int hit_handle; // what it has hit, or -1

    void RS_setCanLift(int player, int can_lift) { this->can_lift[player] = can_lift; }

    OBJralltiirBombAI(int type) : OBJralltiirBomb(type), AI(this) {}
    virtual void RS_explode(int handle) NAMED(OBJralltiirBombAI__RS_explode); // it explodes; handle: what it has hit, or -1
    virtual void RS_hurtNearby(int handle) NAMED(OBJralltiirBombAI__RS_hurtNearby); // hurts everything that is near, and what it has hit
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJralltiirBombAI__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_setTransform(const Transform *transform);
    virtual void RS_delete();
};

extern "C" {

void RS_ralltiirBombLift(OBJralltiirBombAI *bomb, int player); // the player's snow speeder lifts it
void RS_ralltiirBombsFindNearest(OBJralltiirBombAI *bomb); // finds the nearest bomb for each player
int RS_ralltiirBombOnHit(OBJralltiirBombAI *bomb, const Vec3 *unk_r4, const GroundHit *hit, int explodes); // it hits something; returns whether it goes on
int RS_ralltiirBombCreate(const Transform *place); // makes a new bomb there; its handle, or -1
int RS_snowspeederIsBombTooFar(PLAYERcraftSnowSpeeder *speeder); // whether the cable with the bomb is stretched to more than twice what it may be

extern int ralltiir_bomb_search_frame; // the frame in which RS_ralltiirBombsFindNearest ran last, see RS_gamehubGetFrame

}

#endif
