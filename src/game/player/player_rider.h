#ifndef PLAYER_RIDER_H
#define PLAYER_RIDER_H

#include "player/input.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "player/player_config.h"

// The part of a player that rides on something: his pilot, who aims with the stick.
struct PLAYERrider {
    OBJcharacter *character;
    AstHandler *animation;
    PLAYER *player;
    R3Object *object; // the same as character
    TAGpoint tag_point; // where he sits: a node of what he rides on
    PLAYERcontrollerInfo controller_info;
    DirectionTurner turner; // turns to where he looks
    Vec3 look_direction; // where he shall look: in the world, or in his own axes while RS_turnTowards works it out
    int is_aiming; // the stick is moved, or was a moment ago; see RS_updateAiming
    float aiming_time; // seconds since is_aiming changed
    float aiming_time_left; // 1 while the stick is used; after that he aims until it has gone down to 0, in seconds
    float yaw; // where he aims with his head, in degrees; these two in his own axes
    float pitch;
    PLAYERconfigEntryActor *config; // the one of the players on foot
    CLOTHmanager *cloth;

    PLAYERrider(PLAYER *player, R3Object *object) : player(player), object(object), controller_info(player) { cloth = 0; }
    virtual ~PLAYERrider();
    virtual void RS_sitDown(int node) NAMED(PLAYERrider__RS_sitDown); // sits down on a node of the player's object
    virtual void RS_getOff() NAMED(PLAYERrider__RS_getOff); // the opposite: lets go of his things
    virtual void RS_initModel() NAMED(PLAYERrider__RS_initModel); // gives him his model
    virtual void RS_playerDraw() NAMED(PLAYERrider__RS_draw); // nothing here
    virtual PLAYER *RS_getPlayerConst() NAMED(PLAYERrider__RS_getPlayerConst); virtual PLAYER *RS_getPlayer() NAMED(PLAYERrider__RS_getPlayer); // most of the getters are there twice
    virtual R3Object *RS_getObjectConst() NAMED(PLAYERrider__RS_getObjectConst); virtual R3Object *RS_getObject() NAMED(PLAYERrider__RS_getObject);
    virtual OBJcharacter *RS_getCharacterConst() NAMED(PLAYERrider__RS_getCharacterConst); virtual OBJcharacter *RS_getCharacter() NAMED(PLAYERrider__RS_getCharacter);
    virtual AstHandler *RS_getAnimationConst() NAMED(PLAYERrider__RS_getAnimationConst); virtual AstHandler *RS_playerGetAnimation() NAMED(PLAYERrider__RS_getAnimation);
    virtual TAGpoint &RS_getSeatConst() NAMED(PLAYERrider__RS_getSeatConst); virtual TAGpoint &RS_getSeat() NAMED(PLAYERrider__RS_getSeat);
    virtual int RS_getSeatNode() NAMED(PLAYERrider__RS_getSeatNode); // the node of his model that is put on tag_point; -1: his origin
    virtual PLAYERconfigEntryActor *RS_getConfigConst() NAMED(PLAYERrider__RS_getConfigConst); virtual PLAYERconfigEntryActor *RS_getConfig() NAMED(PLAYERrider__RS_getConfig);
    virtual PLAYERcontrollerInfo &RS_getControllerInfo() NAMED(PLAYERrider__RS_getControllerInfo); virtual PLAYERcontrollerInfo &RS_getControllerInfoConst() NAMED(PLAYERrider__RS_getControllerInfoConst);
    virtual const Vec3 *RS_getTurnedDirection() NAMED(PLAYERrider__RS_getTurnedDirection); // the direction of turner
    virtual Vec3 *RS_getLookDirection() NAMED(PLAYERrider__RS_getLookDirection);
    virtual float RS_getAimingTime() NAMED(PLAYERrider__RS_getAimingTime);
    virtual void RS_setAimingTime(float seconds) NAMED(PLAYERrider__RS_setAimingTime); // sets it
    virtual float RS_getAimingTimeLeft() NAMED(PLAYERrider__RS_getAimingTimeLeft);
    virtual void RS_setAimingTimeLeft(float seconds) NAMED(PLAYERrider__RS_setAimingTimeLeft); // sets it
    virtual int RS_isAiming() NAMED(PLAYERrider__RS_isAiming);
    virtual void RS_setAiming(int new_is_aiming) NAMED(PLAYERrider__RS_setAiming); // sets it
    virtual float RS_getTurnSpeed() NAMED(PLAYERrider__RS_getTurnSpeed);
    virtual float RS_getYaw() NAMED(PLAYERrider__RS_getYaw);
    virtual void RS_setYaw(float new_yaw) NAMED(PLAYERrider__RS_setYaw); // sets it
    virtual float RS_getPitch() NAMED(PLAYERrider__RS_getPitch);
    virtual void RS_setPitch(float new_pitch) NAMED(PLAYERrider__RS_setPitch); // sets it
    virtual void RS_getAimNodeTransform(Transform *result) NAMED(PLAYERrider__RS_getAimNodeTransform); // where the node RS_getAimNode of his model is in the world: his head
    virtual int RS_getAimNode() NAMED(PLAYERrider__RS_getAimNode); // 0
    virtual int RS_canFire() NAMED(PLAYERrider__RS_canFire); // whether his weapon can fire
    virtual Input *RS_getInputConst() NAMED(PLAYERrider__RS_getInputConst); virtual Input *RS_getInput() NAMED(PLAYERrider__RS_getInput);
    virtual const Transform *RS_getTransform() NAMED(PLAYERrider__RS_getTransform); // that of his object
    // Back to the start: he looks ahead and does not aim. is_first: he has just sat down; else he is also put to his place.
    virtual void RS_reset(int is_first) NAMED(PLAYERrider__RS_reset);
    virtual void RS_getWantedDirection(Vec3 *direction, PLAYERcontrollerInfo **info) NAMED(PLAYERrider__RS_getWantedDirection); // where the stick points, or ahead; info: whose stick it is
    virtual void RS_updateControls(float seconds) NAMED(PLAYERrider__RS_updateControls); // his controls and where he looks, for one frame
    virtual void RS_playerUpdate(float seconds) NAMED(PLAYERrider__RS_update);
    virtual void RS_directionToLocal(Vec3 *direction, const Transform *transform) NAMED(PLAYERrider__RS_directionToLocal); // the other way round than RS_directionToWorld
    virtual void RS_directionToWorld(Vec3 *direction, const Transform *transform) NAMED(PLAYERrider__RS_directionToWorld); // from the axes of transform, or his own, to those of the world
    virtual void RS_aimByAngles(float yaw, float pitch) NAMED(PLAYERrider__RS_aimByAngles); // he looks there, in degrees
    virtual void RS_aimAtPoint(const Vec3 &point) NAMED(PLAYERrider__RS_aimAtPoint); // he looks at a point
    virtual void RS_aimInDirection(const Vec3 *direction, const Transform *transform) NAMED(PLAYERrider__RS_aimInDirection); // he looks in a direction in the axes of RS_directionToLocal
    virtual void RS_aimInLocalDirection(const Vec3 *direction) NAMED(PLAYERrider__RS_aimInLocalDirection); // the same in his own axes; not farther than he can
    virtual void RS_turnTowards(float seconds, const Vec3 *direction) NAMED(PLAYERrider__RS_turnTowards); // turns to a direction, or to a target near it, for one frame
    virtual void RS_updateAiming(float seconds) NAMED(PLAYERrider__RS_updateAiming); // starts or stops to aim, by the stick
    // An object that he is helped to aim at, near a line. Returns its handle, or -1. See PLAYER::RS_findAimTarget.
    virtual int RS_findAimTarget(int unk_r4, const Vec3 *place, const Vec3 *direction, float min_range, float range, float angle, int is_flat) NAMED(PLAYERrider__RS_findAimTarget);
    virtual void RS_updatePlace(float seconds) NAMED(PLAYERrider__RS_updatePlace); // puts his object where he sits

    // Whose axes RS_directionToLocal and RS_directionToWorld use: transform, or his own if that is 0.
    const Transform *RS_getAxes(const Transform *transform)
    {
        if (transform)
            return transform;
        return RS_getTransform();
    }
};

template <class CHARACTER>
struct OBJlukeEndorJediRiderCharacterIK : CHARACTER {
    OBJlukeEndorJediRiderCharacterIK(int type) : CHARACTER(type) {}
    virtual const char *const *RS_getAnimationNames();
    virtual int RS_isMovedByAnimation(unsigned char animation);
};

template <class CHARACTER>
struct OBJlukeDantooineRiderCharacterIK : CHARACTER {
    OBJlukeDantooineRiderCharacterIK(int type) : CHARACTER(type) {}
};

template <class CHARACTER>
struct OBJlukeFarmboyRiderCharacterIK : CHARACTER {
    OBJlukeFarmboyRiderCharacterIK(int type) : CHARACTER(type) {}
    virtual const char *const *RS_getAnimationNames();
};

template <class RIDER, class CHARACTER>
struct OBJlukeRiderBase : RIDER, CHARACTER {
    OBJlukeRiderBase(PLAYER *player, int type);
    virtual void RS_sitDown(int node);
    virtual int RS_getSeatNode(); // 40
    virtual int RS_getAimNode(); // 0
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_onWeaponChanged();
};

typedef OBJlukeRiderBase<PLAYERrider, OBJlukeEndorJediRiderCharacterIK<LukeCharacter> > LukeEndorJediRider;
typedef OBJlukeRiderBase<PLAYERrider, OBJlukeDantooineRiderCharacterIK<OBJlukeEndorJediRiderCharacterIK<LukeCharacter> > >
    LukeDantooineRider;
typedef OBJlukeRiderBase<PLAYERrider, OBJlukeFarmboyRiderCharacterIK<LukeCharacter> > LukeFarmboyRider;

#endif
