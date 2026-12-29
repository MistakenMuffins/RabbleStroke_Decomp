#ifndef COCKPIT_H
#define COCKPIT_H

#include "player/input.h"
#include "player_craft/player_walker.h"
#include "vehicles/speeder_bike.h"

// How the picture shakes from inside after a hit.
struct CockpitShake {
    int is_on;
    Vec3 speed; // how fast it turns to and fro, for each angle
    float strength; // at first; fades to 0
    float duration;
    float time; // since it started
    float phase; // time with a random start
};

enum {
    COCKPIT_LOOKS_AHEAD = 1 // the player cannot look around
};

// The inside of a craft, as its player sees it.
struct PLAYERcockpit : R3Object, SIMAhandler {
    int player_type; // the player's type
    unsigned char panel_displays[4]; // on which of its displays each panel of the HUD is: HUD_PANEL_... (hud.h). The player's lasers read them, too
    Matrix34 displays[5]; // where the displays are in its model
    unsigned char display_count; // 5, or 4: the last one can be missing
    unsigned char has_displays; // its model has all of them
    unsigned char unk_26e[0x270 - 0x26e];
    int look_flags; // COCKPIT_LOOKS_AHEAD
    PLAYERconfigEntryCraft *config;
    Input *input;
    Vec3 look; // how far the player looks around, in degrees: x up or down, y to the side
    Vec3 view_offset;
    float sway_speed;
    Vec3 max_sway;
    Vec3 sway; // the cockpit moves a little against the turns of the craft
    DirectionTurner look_turner; // turns to where the player looks
    CockpitShake shake;

    PLAYERcockpit(int type = 14) NAMED(PLAYERcockpit__ctor); // hands its argument on to R3Object's constructor
    virtual ~PLAYERcockpit();
    virtual void RS_update() NAMED(PLAYERcockpit__RS_update);
    virtual void RS_draw(int mode) NAMED(PLAYERcockpit__RS_draw);
    virtual int RS_init(PLAYERcraft *player) NAMED(PLAYERcockpit__RS_init); // sets it up for the player
    virtual void RS_free() NAMED(PLAYERcockpit__RS_free); // the opposite
    virtual void RS_reset() NAMED(PLAYERcockpit__RS_reset); // resets it
    virtual void RS_loadModel() NAMED(PLAYERcockpit__RS_loadModel); // gives it its model
    virtual void RS_freeModel(); virtual void obj_unk_110(); virtual void obj_unk_118(); virtual void RS_setCraft(PLAYERcraft *player);
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft(); // its player's craft
    virtual void obj_unk_138();
    virtual void RS_updateLook() NAMED(PLAYERcockpit__RS_updateLook); // lets the player look around, for one frame
    virtual void obj_unk_148();
    virtual void RS_updateParts() NAMED(PLAYERcockpit__RS_updateParts); // moves its parts, for one frame
    virtual void RS_startShake(const Vec3 *speed, float duration, float strength) NAMED(PLAYERcockpit__RS_startShake); // starts to shake
    virtual void RS_stopShake() NAMED(PLAYERcockpit__RS_stopShake); // stops that
    virtual int RS_updateShake(Vec3 *angles) NAMED(PLAYERcockpit__RS_updateShake); // how far the shake turns it now; returns whether it shakes
    virtual void RS_shakeFromHit(const Vec3 *normal, float damage, int unk_r5) NAMED(PLAYERcockpit__RS_shakeFromHit); // shakes after a hit
    virtual void RS_moveToCraft() NAMED(PLAYERcockpit__RS_moveToCraft); // moves it to the craft

    // How far the camera in the cockpit is moved now, in the axes of what it follows; only that camera asks (PLAYERcameraCockpit::RS_update).
    void RS_getViewOffset(Vec3 *offset) NAMED(PLAYERcockpit__RS_getViewOffset);
    void RS_prepCockpitDisplays() NAMED(PLAYERcockpit__RS_prepCockpitDisplays); // finds the displays
    void RS_updateSway() NAMED(PLAYERcockpit__RS_updateSway); // moves sway, for one frame
    virtual int RS_handleMessage(Message *message);
};

struct PLAYERcockpitATST : PLAYERcockpit {
    PLAYERcraftATST *craft;
    float second_gun_angle; // how its model shows the gun turned, see PLAYERgunHandler
    float first_gun_angle;

    virtual void RS_moveToCraft();
    virtual void RS_updateParts();
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
};

struct PLAYERcockpitAWing : PLAYERcockpit {
    PLAYERcraftAWing *craft;
    float gun_angle; // how far its model shows the guns turned, in degrees

    virtual void RS_updateParts();
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
};

struct PLAYERcockpitXWing : PLAYERcockpit {
    PLAYERcraftXWing *craft;
    float wing_position; // how far its model shows the wings open

    virtual void RS_updateParts() NAMED(PLAYERcockpitXWing__RS_updateParts);
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
};

struct PLAYERcockpitMilleniumFalcon : PLAYERcockpit {
    PLAYERcraftMilleniumFalcon *craft;
    float shown_dish_pitch; // what its model shows now, see OBJmilleniumFalcon::part_angles
    float shown_dish_yaw;

    virtual void RS_updateParts();
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
};

struct PLAYERcockpitNSF : PLAYERcockpit {
    PLAYERcraftNSF *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

struct PLAYERcockpitRudi : PLAYERcockpit {
    PLAYERcraftRudi *craft;

    virtual void RS_reset() NAMED(PLAYERcockpitRudi__RS_reset);
    virtual void RS_updateParts() NAMED(PLAYERcockpitRudi__RS_updateParts);
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
};

// Gives a cockpit another value to show; shown is one of its own.
template <class Cockpit> inline void RS_show(Cockpit *cockpit, float &shown, float value)
{
    if (shown != value) {
        shown = value;
        cockpit->is_changed = 1;
    }
}

struct PLAYERcockpitSlave : PLAYERcockpit {
    PLAYERcraftSlave *craft;
    int is_changed; // one of the values below
    float wing_position; // what its model shows now
    float flap_1_angle;
    float flap_2_angle;
    float flap_3_angle;

    virtual void RS_showShipParts(); // passes the values that have changed on to its model
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

struct PLAYERcockpitTieVader : PLAYERcockpit {
    PLAYERcraftTieVader *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

struct PLAYERcockpitBWing : PLAYERcockpit {
    PLAYERcraftBWing *craft;
    float wing_position;

    virtual void RS_updateParts();
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
};

struct PLAYERcockpitYWing : PLAYERcockpit {
    PLAYERcraftYWing *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

struct PLAYERcockpitImperialShuttle : PLAYERcockpit {
    PLAYERcraftImperialShuttle *craft;
    int is_changed; // one of the values below
    float shown_parts[6]; // what its model shows now, see OBJimperialShuttle::gun_part_values
    float wing_position; // the same for the wings

    virtual void RS_showShipParts(); // passes the values that have changed on to its model
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

struct PLAYERcockpitTieBomber : PLAYERcockpit {
    PLAYERcraftTieBomber *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

struct PLAYERcockpitTieHunter : PLAYERcockpit {
    PLAYERcraftTieHunter *craft;
    float wing_position; // how far its model shows the wings open

    virtual void RS_updateParts();
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
};

struct PLAYERcockpitCloudCar : PLAYERcockpit {
    PLAYERcraftCloudCar *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

struct PLAYERcockpitSnowSpeeder : PLAYERcockpit {
    PLAYERcraftSnowSpeeder *craft;

    virtual void RS_reset() NAMED(PLAYERcockpitSnowSpeeder__RS_reset);
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_updateParts();
};

struct PLAYERcockpitTieFighter : PLAYERcockpit {
    PLAYERcraftTieFighter *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

struct PLAYERcockpitSkyHopper : PLAYERcockpit {
    PLAYERcraftSkyHopper *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

struct PLAYERcockpitJSF : PLAYERcockpit {
    PLAYERcraftJSF *craft;

    virtual void RS_reset() NAMED(PLAYERcockpitJSF__RS_reset);
    virtual void RS_updateParts() NAMED(PLAYERcockpitJSF__RS_updateParts);
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
};

struct PLAYERcockpitATPT : PLAYERcockpit {
    PLAYERcraftATPT *craft;
    float second_gun_angle; // how its model shows the gun turned
    float first_gun_angle;
    LaserMuzzle recoils[2]; // of its two guns
    int recoil_parts[2]; // of its model

    virtual int RS_init(PLAYERcraft *player) NAMED(PLAYERcockpitATPT__RS_init);
    virtual void RS_moveToCraft();
    virtual void RS_updateParts();
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
};

struct PLAYERcockpitSpeederBike : PLAYERcockpit {
    PLAYERcraftSpeederBike *craft;
    FLAPsimple flap;

    PLAYERcockpitSpeederBike() : flap(this, 4) {}
    virtual int RS_init(PLAYERcraft *player) NAMED(PLAYERcockpitSpeederBike__RS_init);
    virtual void RS_reset() NAMED(PLAYERcockpitSpeederBike__RS_reset);
    virtual void RS_updateParts() NAMED(PLAYERcockpitSpeederBike__RS_updateParts);
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual void RS_setCraft(PLAYERcraft *player);
};

struct PLAYERcockpitTieInterceptor : PLAYERcockpit {
    PLAYERcraftTieInterceptor *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_updateParts();
};

// Of the guns that a player can sit at, and of two vehicles.
struct PLAYERcraftImperialShuttleGun;
struct PLAYERcraftImperialTripodGun;
struct PLAYERcraftMilleniumFalconGun;
struct PLAYERcraftMilleniumFalconMiniGun;
struct PLAYERcraftATATGun;
struct PLAYERcraftSwoopBike;
struct PLAYERcraftLandSpeeder;

struct PLAYERcockpitImperialShuttleGun : PLAYERcockpit {
    PLAYERcraftImperialShuttleGun *craft;

    virtual void RS_updateParts();
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

struct PLAYERcockpitImperialTripodGun : PLAYERcockpit {
    PLAYERcraftImperialTripodGun *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_update();
};

struct PLAYERcockpitMilleniumFalconGun : PLAYERcockpit {
    PLAYERcraftMilleniumFalconGun *craft;

    virtual void RS_updateParts();
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

struct PLAYERcockpitMilleniumFalconMiniGun : PLAYERcockpit {
    PLAYERcraftMilleniumFalconMiniGun *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_update();
};

struct PLAYERcockpitATATGun : PLAYERcockpit {
    PLAYERcraftATATGun *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
    virtual void RS_reset();
    virtual void RS_update();
};

struct PLAYERcockpitSwoopBike : PLAYERcockpit {
    PLAYERcraftSwoopBike *craft;

    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
};

struct PLAYERcockpitLandSpeeder : PLAYERcockpit {
    PLAYERcraftLandSpeeder *craft;

    virtual void RS_reset() NAMED(PLAYERcockpitLandSpeeder__RS_reset);
    virtual PLAYERcraft *RS_getCraftConst();
    virtual PLAYERcraft *RS_getCraft();
    virtual void RS_delete();
    virtual int RS_init(PLAYERcraft *player);
    virtual void RS_setCraft(PLAYERcraft *player);
};

extern "C" {

extern float cockpit_sway_speed; // how fast cockpits sway
extern Vec3 cockpit_max_sway; // how far they sway at most

}

#endif
