#ifndef PLAYER_GUN_H
#define PLAYER_GUN_H

// The guns that a player can sit at.

#include "math/angle.h"
#include "player_craft/gun_aim.h"
#include "player/player.h"

// The second or third part of the gun's model turns to this angle, in radians. For the first part each gun has a function of its own
// (OBJmilleniumFalconGun::RS_setAimPitch).
template <class GUN>
inline void RS_setSecondAimAngle(GUN &gun, float angle)
{
    if (gun.aim_angles[1] != angle) {
        gun.aim_angles[1] = angle;
        gun.is_aim_changed = 1;
    }
}

template <class GUN>
inline void RS_setThirdAimAngle(GUN &gun, float angle)
{
    if (gun.aim_angles[2] != angle) {
        gun.aim_angles[2] = angle;
        gun.is_aim_changed = 1;
    }
}

struct PLAYERcraftMilleniumFalconGun : PLAYERcraft {
    int is_on_other_craft;
    unsigned char unk_79c[0x7a0 - 0x79c];

    PLAYERcraftMilleniumFalconGun(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_FALCON_GUN; }
    virtual ~PLAYERcraftMilleniumFalconGun();
    virtual int RS_isOnOtherCraft(); // gets is_on_other_craft
    virtual void RS_setOnOtherCraft(int is_other_type); // sets is_on_other_craft
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_initControls();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_updateAutopilot(float seconds);
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_updateMovement(float seconds);
};

struct OBJmilleniumFalconGunPlayer : PLAYERcraftMilleniumFalconGun, OBJmilleniumFalconGun {
    WPNPlayerLaser *laser;
    int stick_curves[4]; // see RS_responseCurve: for the main stick (to the side, up) and the C-stick
    GunAim aim;
    GunAim second_aim; // for the part that only turns to the side, with the other stick
    float max_heading; // the limits of its angles, in degrees
    float max_pitch;
    float min_pitch;
    float second_max_heading;
    float turn_speed; // so many times what is left to turn, per second
    float second_turn_speed;
    float main_stick_shares[2]; // of the main stick (to the side, up); the other one has the rest
    int has_turned; // set when it turns, or is set up

    OBJmilleniumFalconGunPlayer(int object_type) NAMED(OBJmilleniumFalconGunPlayer__ctor);
    virtual int RS_initCraft(int player) NAMED(OBJmilleniumFalconGunPlayer__RS_init);
    virtual void RS_setSoundOn(int is_on) NAMED(OBJmilleniumFalconGunPlayer__RS_setSoundOn); // starts or stops its sound
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_joinPlayer(int player);
    virtual void RS_updateControls(float seconds);
    static OBJmilleniumFalconGunPlayer *RS_create(int object_type) NAMED(OBJmilleniumFalconGunPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct PLAYERcraftImperialShuttleGun : PLAYERcraft {
    int is_on_other_craft;
    TAGpoint tag_point; // moves the gun

    PLAYERcraftImperialShuttleGun(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_IMPERIAL_SHUTTLE_GUN; }
    virtual ~PLAYERcraftImperialShuttleGun();
    virtual int RS_isOnOtherCraft(); // gets is_on_other_craft
    virtual void RS_setOnOtherCraft(int is_other_type); // sets is_on_other_craft
    virtual TAGpoint &RS_getTagPoint(); virtual const TAGpoint &RS_getTagPointConst(); // both give tag_point
    virtual void RS_resetValues(int flags, int kind) NAMED(PLAYERcraftImperialShuttleGun__RS_resetValues);
    virtual void RS_updateMovement(float seconds);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_initControls();
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_updateAutopilot(float seconds);
    virtual void RS_updateWantedSpeed(float seconds);
};

struct OBJimperialShuttleGunPlayer : PLAYERcraftImperialShuttleGun, PLAYERaiming, OBJimperialShuttleGun {
    WPNPlayerLaser *laser;
    int stick_curves[4]; // see RS_responseCurve: for the main stick (to the side, up) and the C-stick
    GunAim aim;
    float max_heading; // the limits of its angles, in degrees
    float max_pitch;
    float min_pitch;
    float turn_speed; // so many times what is left to turn, per second
    float main_stick_shares[2]; // of the main stick (to the side, up); the other one has the rest
    GunAim second_aim; // for what tag_point moves, with the other stick
    float second_max_heading;
    float second_max_pitch;
    float second_min_pitch;
    float second_turn_speed;
    int has_turned; // set when it turns, or is set up

    OBJimperialShuttleGunPlayer(int object_type) NAMED(OBJimperialShuttleGunPlayer__ctor);
    virtual void RS_setSoundOn(int is_on) NAMED(OBJimperialShuttleGunPlayer__RS_setSoundOn); // starts or stops its sound
    virtual int RS_initCraft(int player) NAMED(OBJimperialShuttleGunPlayer__RS_init);
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_joinPlayer(int player);
    virtual void RS_updateControls(float seconds);
    static OBJimperialShuttleGunPlayer *RS_create(int object_type) NAMED(OBJimperialShuttleGunPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct PLAYERcraftMilleniumFalconMiniGun : PLAYERcraft {
    int is_on_other_craft;
    unsigned char unk_79c[0x7a0 - 0x79c];

    PLAYERcraftMilleniumFalconMiniGun(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_FALCON_MINI_GUN; }
    virtual ~PLAYERcraftMilleniumFalconMiniGun();
    virtual int RS_isOnOtherCraft(); // gets is_on_other_craft
    virtual void RS_setOnOtherCraft(int is_other_type); // sets is_on_other_craft
    virtual void RS_initControls();
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_updateAutopilot(float seconds);
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_updateMovement(float seconds);
};

struct OBJmilleniumFalconMiniGunPlayer : PLAYERcraftMilleniumFalconMiniGun, PLAYERaiming, OBJmilleniumFalconMiniGun {
    WPNPlayerLaser *laser;
    int stick_curves[4]; // see RS_responseCurve: for the main stick (to the side, up) and the C-stick
    GunAim aim;
    float max_heading; // the limits of its angles, in degrees
    float max_pitch;
    float min_pitch;
    float heading_speed; // so many times what is left to turn, per second
    float pitch_speed;
    float main_stick_shares[2]; // of the main stick (to the side, up); the other one has the rest
    int has_turned; // set when it turns, or is set up

    OBJmilleniumFalconMiniGunPlayer(int object_type) NAMED(OBJmilleniumFalconMiniGunPlayer__ctor);
    virtual int RS_initCraft(int player) NAMED(OBJmilleniumFalconMiniGunPlayer__RS_init);
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_joinPlayer(int player);
    virtual void RS_updateControls(float seconds);
    static OBJmilleniumFalconMiniGunPlayer *RS_create(int object_type) NAMED(OBJmilleniumFalconMiniGunPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_updateDeath(float seconds);
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual void RS_die(Message *message, int kind);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

struct PLAYERcraftImperialTripodGun : PLAYERcraft {
    int is_on_other_craft;
    unsigned char unk_79c[0x7a0 - 0x79c];

    PLAYERcraftImperialTripodGun(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_IMPERIAL_TRIPOD_GUN; }
    virtual ~PLAYERcraftImperialTripodGun();
    virtual int RS_isOnOtherCraft(); // gets is_on_other_craft
    virtual void RS_setOnOtherCraft(int is_other_type); // sets is_on_other_craft
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_initControls();
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_updateAutopilot(float seconds);
    virtual void RS_updateWantedSpeed(float seconds);
    virtual void RS_updateMovement(float seconds);
};

struct PLAYERcraftATATGun : PLAYERcraft {
    int is_on_other_craft;
    TAGpoint tag_point; // moves the gun

    PLAYERcraftATATGun(R3Object *craft) : PLAYERcraft(craft) { type = PLAYER_TYPE_ATAT_GUN; }
    virtual ~PLAYERcraftATATGun();
    virtual int RS_isOnOtherCraft(); // gets is_on_other_craft
    virtual void RS_setOnOtherCraft(int is_other_type); // sets is_on_other_craft
    virtual TAGpoint &RS_getTagPoint(); virtual const TAGpoint &RS_getTagPointConst(); // both give tag_point
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_updateMovement(float seconds);
    virtual void RS_createCockpit();
    virtual void RS_createCameraManager();
    virtual void RS_initControls();
    virtual void RS_updateSpecialControls(float seconds);
    virtual void RS_updateSpeedFactors(float seconds);
    virtual void RS_updateAutopilot(float seconds);
    virtual void RS_updateWantedSpeed(float seconds);
    virtual int RS_canUseTargetingComputer();
};

// The object with a handle, or 0 for -1.
inline R3Object *RS_getObject(int handle) { return handle != -1 ? RS_handleToObject(handle) : 0; }

struct OBJimperialTripodGunPlayer : PLAYERcraftImperialTripodGun, PLAYERaiming, OBJimperialTripodGun {
    WPNPlayerLaser *laser;
    int unk_a58;
    int stick_curves[4]; // see RS_responseCurve: for the main stick (to the side, up) and the C-stick
    GunAim aim;
    float max_heading; // the limits of its angles, in degrees
    float max_pitch;
    float min_pitch;
    float turn_speed; // so many times what is left to turn, per second
    float main_stick_shares[2]; // of the main stick (to the side, up); the other one has the rest
    int has_turned; // set when it turns, or is set up

    OBJimperialTripodGunPlayer(int object_type)
        : PLAYERcraftImperialTripodGun(this), PLAYERaiming(this), OBJimperialTripodGun(object_type)
    {
        RS_initGun();
    }
    void RS_initGun() NAMED(OBJimperialTripodGunPlayer__RS_initGun); // its own fields get their first values
    virtual int RS_initCraft(int player) NAMED(OBJimperialTripodGunPlayer__RS_init);
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_joinPlayer(int player);
    virtual void RS_updateControls(float seconds);
    static OBJimperialTripodGunPlayer *RS_create(int object_type) NAMED(OBJimperialTripodGunPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_applyVelocity();
    virtual void RS_updateDeath(float seconds);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_draw(int mode);
    virtual int RS_destroyed(Message *message);
    virtual void RS_die(Message *message, int kind);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

// The gun on an AT-AT that the computer controls.
struct OBJaTATGunPlayer : PLAYERcraftATATGun, PLAYERaiming, OBJaTATGun {
    WPNPlayerLaser *laser;
    int stick_curves[4]; // see RS_responseCurve: for the main stick (to the side, up) and the C-stick
    float main_stick_shares[2]; // of the main stick (to the side, up); the other one has the rest
    GunAim aim;
    float max_heading; // the limits of its angles, in degrees
    float max_pitch;
    float min_pitch;
    float turn_speed; // so many times what is left to turn, per second
    int has_turned; // set when it turns, or is set up
    int walker_handle; // the AT-AT that the gun is on, or -1
    L3Dobject *walker_l3d_obj; // its level data
    L3Dobject *walker_l3d_line; // where the AT-AT was on its path the last time: the line,
    float walker_distance; // how far it was
    float walker_speed; // and its speed

    OBJaTATGunPlayer(int object_type) : PLAYERcraftATATGun(this), PLAYERaiming(this), OBJaTATGun(object_type)
    {
        walker_handle = -1;
        walker_l3d_line = 0;
        walker_speed = 0.0f;

        AUD::OBJservices *sounds = this;
        sounds->RS_setSoundOn(1);
    }
    virtual void RS_setSoundOn(int is_on) NAMED(OBJaTATGunPlayer__RS_setSoundOn); // starts or stops its sound

    R3Object *RS_getWalker() { return ::RS_getObject(walker_handle); }
    virtual int RS_initCraft(int player) NAMED(OBJaTATGunPlayer__RS_init);
    virtual void RS_resetValues(int flags, int kind);
    virtual void RS_joinPlayer(int player);
    virtual void RS_updateControls(float seconds);
    virtual void RS_update();
    virtual void RS_destroy(const GroundHit *hit, Message *message);
    static OBJaTATGunPlayer *RS_create(int object_type) NAMED(OBJaTATGunPlayer__RS_create);
    virtual void RS_delete();
    virtual void RS_applyVelocity();
    virtual int RS_handleMessage(Message *message);
    void RS_setWalker(int walker_handle, int craft_after_gun) NAMED(OBJaTATGunPlayer__RS_setWalker); // puts the gun on an AT-AT, -1: on none
    void RS_keepWalkerPlace() NAMED(OBJaTATGunPlayer__RS_keepWalkerPlace);
    virtual void RS_updateDeath(float seconds);
    virtual void RS_endDeath();
    virtual void RS_draw(int mode);
    virtual void RS_die(Message *message, int kind);
    virtual void RS_playWeaponSound(int weapon, void *sound_object, int unk_r6);
};

extern "C" {

extern const NodeNames atat_gun_node_names; // for the gun on an AT-AT

}

#endif
