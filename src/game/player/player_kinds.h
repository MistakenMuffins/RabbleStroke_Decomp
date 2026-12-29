#ifndef PLAYER_KINDS_H
#define PLAYER_KINDS_H

// More of what a player can be.

#include "player_craft/player_walker.h"
#include "vehicles/speeder_bike.h"

struct PLAYERcraftLandSpeeder : PLAYERcraft {
    int unk_798;
    float high_time; // sets the speeder up

    PLAYERcraftLandSpeeder(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_LAND_SPEEDER; }
    virtual ~PLAYERcraftLandSpeeder();
    virtual void RS_initControls() NAMED(PLAYERcraftLandSpeeder__RS_initControls);
    virtual void RS_initClsnHandler() NAMED(PLAYERcraftLandSpeeder__RS_initClsnHandler);
    virtual PLAYERclsnHandler *RS_createClsnHandler() NAMED(PLAYERcraftLandSpeeder__RS_createClsnHandler);
    virtual void RS_resetValues(int flags, int reason) NAMED(PLAYERcraftLandSpeeder__RS_resetValues);
    virtual float RS_getCeilingHeight() NAMED(PLAYERcraftLandSpeeder__RS_getCeilingHeight);
    virtual float RS_getCollisionDamageScale(const GroundHit *hit) NAMED(PLAYERcraftLandSpeeder__RS_getCollisionDamageScale);
    virtual int RS_handleCollision(const Vec3 &direction, const GroundHit *hit, int is_fatal) NAMED(PLAYERcraftLandSpeeder__RS_handleCollision);
    virtual int RS_applyForces(float seconds, Vec3 *way, Quaternion *rotation) NAMED(PLAYERcraftLandSpeeder__RS_applyForces);
    virtual int RS_avoidsGround() NAMED(PLAYERcraftLandSpeeder__RS_avoidsGround);
    virtual float RS_getFatalCollisionAngle(const GroundHit *hit) NAMED(PLAYERcraftLandSpeeder__RS_getFatalCollisionAngle);
    virtual float RS_getHoverRoom() NAMED(PLAYERcraftLandSpeeder__RS_getHoverRoom);
    virtual void RS_updateAutopilot(float seconds) NAMED(PLAYERcraftLandSpeeder__RS_updateAutopilot);
    virtual float RS_getNewVelocity(float seconds, const Transform *transform, Vec3 *velocity) NAMED(PLAYERcraftLandSpeeder__RS_getNewVelocity);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_updateSpecialControls(float seconds);
};

struct OBJlandSpeederPlayer : PLAYERcraftLandSpeeder, OBJlandSpeeder {
    LukeFarmboyRider *rider; // 0 at first

    OBJlandSpeederPlayer(int object_type) NAMED(OBJlandSpeederPlayer__ctor);
    virtual int RS_initCraft(int player) NAMED(OBJlandSpeederPlayer__RS_init); // sets the speeder up (OBJlandSpeederPlayer::RS_initCraft)
    virtual void RS_update();
    static OBJlandSpeederPlayer *RS_create(int type) NAMED(OBJlandSpeederPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_applyVelocity();
    virtual void RS_draw(int mode);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_startSpeedup();
};

struct PLAYERcraftSwoopBike : PLAYERcraftBikeBase {
    PLAYERcraftSwoopBike(R3Object *craft) : PLAYERcraftBikeBase(craft) { type = PLAYER_TYPE_SWOOP_BIKE; }
    virtual void RS_createCockpit();
};

template <class CRAFT, class VEHICLE, class RIDER, PLAYER::PLAYER_TYPE TYPE>
struct OBJswoopBikeBase : CRAFT, VEHICLE {
    RIDER *rider;

    OBJswoopBikeBase(int object_type);
    virtual int unk_ab8(int player); // sets the bike up: creates the rider
    static OBJswoopBikeBase *RS_create(int type);
    virtual void RS_delete();
    virtual PLAYERrider *RS_getRider();
    virtual const PLAYERrider *RS_getRiderConst();
    virtual void RS_update();
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_draw(int mode);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_applyVelocity();
    virtual void RS_userEvent(unsigned int event, int unk_r5, float value);
    virtual void RS_startSpeedup();
    virtual int RS_destroyed(Message *message);
};

typedef OBJswoopBikeBase<PLAYERcraftSwoopBike, OBJswoopBike, LukeFarmboyRider, PLAYER::PLAYER_TYPE_SWOOP_BIKE> LukeSwoopBikePlayer;

struct PLAYERactorDarthVader : PLAYERactor {
    PLAYERactorDarthVader(OBJcharacter *object) : PLAYERactor(object) { type = PLAYER_TYPE_DARTH_VADER; }
    virtual ~PLAYERactorDarthVader();
    virtual void RS_initControls() NAMED(PLAYERactorDarthVader__RS_initControls);
    virtual void RS_createCameraManager() NAMED(PLAYERactorDarthVader__RS_createCameraManager);
    virtual void RS_giveStartWeapons() NAMED(PLAYERactorDarthVader__RS_giveStartWeapons); // only the shared version, which does nothing
    virtual int RS_initPlayer(int player) = 0; // he comes into the level as this player
    virtual void RS_removeHeldWeapon(int weapon_type);
    virtual int RS_getMuzzleNode();
};

struct OBJdarthVaderPlayer : PLAYERactorDarthVader, OBJdarthVadarCharacter {
    unsigned char unk_1728[0x1730 - 0x1728];

    OBJdarthVaderPlayer(int object_type) : PLAYERactorDarthVader(this), OBJdarthVadarCharacter(object_type)
    {
        character = this;
        animation = this;
    }
    virtual void RS_delete() NAMED(OBJdarthVaderPlayer__RS_delete);
    virtual int RS_initPlayer(int player) NAMED(OBJdarthVaderPlayer__RS_initPlayer);
    virtual void RS_initAnimation() NAMED(OBJdarthVaderPlayer__RS_initAnimation);
    virtual void RS_freeAnimation() NAMED(OBJdarthVaderPlayer__RS_freeAnimation); // only calls PLAYER's, which does nothing
    virtual void RS_resetActorState(int kind) NAMED(OBJdarthVaderPlayer__RS_resetActorState);
    virtual void RS_changeActorState(ActorState state, const Transform *transform, int play_flags) NAMED(OBJdarthVaderPlayer__RS_changeActorState);
    virtual void RS_updateActorState(const Transform *transform) NAMED(OBJdarthVaderPlayer__RS_updateActorState);
    virtual void RS_onWeaponChanged() NAMED(OBJdarthVaderPlayer__RS_onWeaponChanged);
    virtual void RS_draw(int mode) NAMED(OBJdarthVaderPlayer__RS_draw);
    virtual void RS_setActorState(ActorState state);
    static OBJdarthVaderPlayer *RS_create(int type) NAMED(OBJdarthVaderPlayer__RS_create);
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
};

struct PLAYERactorTaunTaun : PLAYERactor {
    PLAYERactorTaunTaun(OBJcharacter *object) : PLAYERactor(object) { type = PLAYER_TYPE_TAUNTAUN; }
    virtual ~PLAYERactorTaunTaun();
    virtual void RS_initControls() NAMED(PLAYERactorTaunTaun__RS_initControls);
    virtual void RS_createCameraManager() NAMED(PLAYERactorTaunTaun__RS_createCameraManager);
    virtual void RS_giveStartWeapons() NAMED(PLAYERactorTaunTaun__RS_giveStartWeapons);
    virtual void RS_startCraftSwitch(int handle, const Transform *transform) NAMED(PLAYERactorTaunTaun__RS_startCraftSwitch);
    virtual void RS_updateCraftSwitch(float seconds) NAMED(PLAYERactorTaunTaun__RS_updateCraftSwitch);
    virtual int RS_initPlayer(int player) = 0; // he comes into the level as this player
    virtual void RS_checkGetOff() = 0; // gets off when the button for that is down
    virtual int RS_hasSlowStick();
    virtual void RS_removeHeldWeapon(int weapon_type);
};

struct OBJtaunTaunPlayer : PLAYERactorTaunTaun, OBJtaunTaunLukeCharacter {
    unsigned char unk_1840[0x1848 - 0x1840];

    OBJtaunTaunPlayer(int object_type) NAMED(OBJtaunTaunPlayer__ctor);
    virtual void RS_delete() NAMED(OBJtaunTaunPlayer__RS_delete);
    virtual void RS_setSoundOn(int is_on) NAMED(OBJtaunTaunPlayer__RS_setSoundOn);
    virtual void RS_checkGetOff() NAMED(OBJtaunTaunPlayer__RS_checkGetOff);
    virtual int RS_initPlayer(int player) NAMED(OBJtaunTaunPlayer__RS_initPlayer);
    virtual void RS_initAnimation() NAMED(OBJtaunTaunPlayer__RS_initAnimation);
    virtual void RS_freeAnimation() NAMED(OBJtaunTaunPlayer__RS_freeAnimation); // only calls PLAYER's, which does nothing
    virtual void RS_resetActorState(int kind) NAMED(OBJtaunTaunPlayer__RS_resetActorState);
    virtual void RS_changeActorState(ActorState state, const Transform *transform, int play_flags) NAMED(OBJtaunTaunPlayer__RS_changeActorState);
    virtual void RS_setInsideView(int is_inside) NAMED(OBJtaunTaunPlayer__RS_setInsideView);
    virtual void RS_updateActorState(const Transform *transform) NAMED(OBJtaunTaunPlayer__RS_updateActorState);
    virtual void RS_onWeaponChanged() NAMED(OBJtaunTaunPlayer__RS_onWeaponChanged);
    virtual void RS_draw(int mode) NAMED(OBJtaunTaunPlayer__RS_draw);
    virtual void RS_setActorState(ActorState state);
    virtual int RS_getMuzzleNode();
    static OBJtaunTaunPlayer *RS_create(int object_type) NAMED(OBJtaunTaunPlayer__RS_create); // makes one
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
};

#endif
