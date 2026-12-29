// The classes OBJsnowSpeederAI, OBJsnowSpeederLaser, OBJsnowSpeederWeapons, OBJsnowSpeeder and AIMOVEsnowSpeeder.

class type_info;
#pragma implementation "OBJsnowSpeederAI"
#pragma implementation "AIMOVEsnowSpeeder"
#pragma implementation "OBJsnowSpeederWeapons"
#pragma implementation "OBJsnowSpeeder"
#pragma implementation "OBJsnowSpeederLaser"

#include "audio/events.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "objects/object.h"
#include "objects/object_table.h"

extern const LaserParams snowspeeder_laser_params;
extern const LaserShotParams snowspeeder_laser_shot_params;
extern const float snowspeeder_laser_aim_limit;
extern const ContrailSettings snowspeeder_contrail_settings;
extern const DustSettings snowspeeder_dust_settings;
extern const NodeNames snowspeeder_node_names;

// Lets it fire from the muzzle whose turn it is.
inline void RS_laserTakeMuzzle(OBJsnowSpeederLaser *laser)
{
    if (laser->shooter_handle == NO_HANDLE)
        RS_laserSetMuzzle(laser, snowspeeder_muzzles[laser->next_muzzle]);
    else
        RS_laserSetMuzzleOfObject(laser, snowspeeder_muzzles[laser->next_muzzle], laser->shooter_handle);
}

// Fires the laser of a snowspeeder. It has two muzzles, on the ship itself or on another object that stands for it.
int OBJsnowSpeederLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, from each muzzle in turn
        RS_laserTakeMuzzle(this);
        next_muzzle ^= 1;
        return RS_projectileFire(this);

    case 1: // one shot from each muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserTakeMuzzle(this);
            next_muzzle ^= 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // two shots from the same muzzle; returns 0 even when both were fired
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserTakeMuzzle(this);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

OBJsnowSpeeder::OBJsnowSpeeder(int type)
    : OBJcraft(type), SIMAhandler(this), FXCraftContrail(this, 0), FXCraftSurfaceDust(this), flap_1(this, 9), flap_2(this, 10),
      flap_3(this, 11), flap_4(this, 12), tow_cable_handle(-1)
{
}

int OBJsnowSpeeder::RS_getPilotCount()
{
    return 2;
}

// The node of its model where one of them sits.
int OBJsnowSpeeder::RS_getPilotNode(int pilot)
{
    return pilot == 0 ? 7 : 8;
}

// It can use another object's muzzle: none at first.
void OBJsnowSpeederLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    shooter_handle = -1;
    RS_resetSettings(0);
}

void OBJsnowSpeederLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJsnowSpeederLaser::RS_setMuzzle(int object_handle, int muzzle)
{
    shooter_handle = object_handle;
    RS_laserSetMuzzleOfObject(this, muzzle, object_handle);
}

void OBJsnowSpeederLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
    switch (fire_mode) {
    case 1:
        next_muzzle &= ~1;
        break;
    case 2:
        next_muzzle = 0;
        break;
    }
}

void OBJsnowSpeederWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &snowspeeder_laser_params, &snowspeeder_laser_shot_params, &snowspeeder_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *OBJsnowSpeederWeapons::RS_getWeapon(int index)
{
    return &laser;
}

unsigned int OBJsnowSpeederWeapons::RS_getWeaponCount()
{
    return 1;
}

int OBJsnowSpeederWeapons::RS_fireWeapon(int index)
{
    if (index != 0)
        return 0;
    return laser.RS_fire();
}

void OBJsnowSpeederWeapons::RS_setWeaponMuzzle(int object_handle, int muzzle)
{
    OBJsnowSpeederLaser &laser = this->laser;
    laser.shooter_handle = object_handle;
    RS_laserSetMuzzleOfObject(&laser, muzzle, object_handle);
}

// Folds the flaps of a snowspeeder in.
void OBJsnowSpeeder::RS_resetModelParts()
{
    RS_simaSetPart(*this, 9, 0.0f);
    RS_simaSetPart(*this, 10, 0.0f);
    RS_simaSetPart(*this, 11, 0.0f);
    RS_simaSetPart(*this, 12, 0.0f);
}

const ContrailSettings *OBJsnowSpeeder::RS_getContrailSettings()
{
    return &snowspeeder_contrail_settings;
}

const DustSettings *OBJsnowSpeeder::RS_getDustSettings()
{
    return &snowspeeder_dust_settings;
}

// Makes a snowspeeder.
OBJsnowSpeeder *RS_snowspeederCreate(int type)
{
    return new OBJsnowSpeeder(type);
}

void OBJsnowSpeeder::RS_delete()
{
    RS_free();
    delete this;
}

void OBJsnowSpeeder::RS_init()
{
    OBJcraft::RS_init();
    node_names = &snowspeeder_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_setFlapLimits();
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_setSoundOn(1);
}

// Sets the limits of its flaps.
void OBJsnowSpeeder::RS_setFlapLimits()
{
    flap_1.RS_setLimits(-1.0f, 0.0f);
    flap_2.RS_setLimits(-1.0f, 0.0f);
    flap_3.RS_setLimits(-1.0f, 0.0f);
    flap_4.RS_setLimits(-1.0f, 0.0f);
}

// Releases what a snowspeeder holds, its tow cable as well.
void OBJsnowSpeeder::RS_free()
{
    RS_setSoundOn(0);
    if (tow_cable_handle != NO_HANDLE) {
        OBJminiTowCable *cable = static_cast<OBJminiTowCable *>(RS_handleResolve(tow_cable_handle));
        if (cable)
            cable->RS_letGo(1);
        tow_cable_handle = NO_HANDLE;
    }
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// Resets its flaps.
void OBJsnowSpeeder::RS_resetFlaps()
{
    flap_1.RS_reset();
    flap_2.RS_reset();
    flap_3.RS_reset();
    flap_4.RS_reset();
}

// Moves its flaps for one frame.
void OBJsnowSpeeder::RS_updateFlaps()
{
    flap_1.RS_update(frame_seconds);
    flap_2.RS_update(frame_seconds);
    flap_3.RS_update(frame_seconds);
    flap_4.RS_update(frame_seconds);
}

// Moves the flaps and then the model for one frame.
void OBJsnowSpeeder::RS_update()
{
    RS_updateFlaps();
    RS_simaUpdateModel(*this);
}

// Updates the weapons, the contrails and the dust for one frame.
void OBJsnowSpeeder::RS_updateEffects()
{
    RS_weaponsUpdate(*this);
    RS_contrailUpdate(*this, frame_seconds);
    RS_surfaceDustUpdate(*this, frame_seconds);
}

extern "C" {

void RS_snowspeederSetEngineEffect(OBJsnowSpeeder *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_snowspeeder_engine");
        else
            RS_eventTurnOnAtObject(*object, "wingmen_snowspeeder_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_snowspeeder_engine");
        else
            RS_eventTurnOffAtObject(*object, "wingmen_snowspeeder_engine");
    }
}

}

int OBJsnowSpeeder::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    if (query == AUD::SOUND_QUESTION_ENGINE_SPEEDS) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes)) {
            answer->engine_speeds.low = answer->engine_speeds.high = 100.0f;
        } else {
            answer->engine_speeds.low = 0.0f;
            answer->engine_speeds.high = 200.0f;
        }
        return 1;
    }
    return R3Object::RS_answerSoundQuestion(query, answer);
}

void OBJsnowSpeeder::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_snowspeeder_laser");
        else
            RS_eventPlayAtPlace(sound_object, "wingmen_snowspeeder_laser");
    }
}

extern "C" {

int RS_snowspeederDestroyed(OBJsnowSpeeder *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_snowspeederXplo");
    if (object->craft_flags & 1)
        RS_eventPlayFromHitAtObject(object, message, "wingmen_craft_small_xplo");
    else
        RS_eventPlayFromHitAtObject(object, message, "player_craft_small_xplo");
    return 1;
}

}

// An event of a cutscene for a snowspeeder: it shoots its tow cable, or takes it away again.
int OBJsnowSpeeder::RS_csSendEvent(const CSEventMessage *event, int *is_done)
{
    switch (event->type) {
    default:
        return CSObjServices::RS_csSendEvent(event, is_done);
    case CUTEVENT_TYPE_towcableAttach: {
        int priority = this->priority + 1;
        if (priority > 15)
            priority = 15;
        OBJminiTowCable *cable = OBJminiTowCable::RS_create(priority);
        cable->RS_shoot(WObject::handle, NO_HANDLE, -1, -1);
        tow_cable_handle = cable->handle;
        *is_done = 1;
        return 3;
    }
    case CUTEVENT_TYPE_towcableDetach:
        if (tow_cable_handle != NO_HANDLE) {
            OBJminiTowCable *cable = (OBJminiTowCable *)RS_handleResolve(tow_cable_handle);
            if (cable)
                cable->RS_letGo(1);
            tow_cable_handle = NO_HANDLE;
        }
        *is_done = 1;
        return 3;
    }
}

// The weapon of a snowspeeder.
AIfire *AIMOVEsnowSpeeder::RS_getMainWeapon()
{
    return &static_cast<OBJsnowSpeederAI *>(object)->weapon;
}

OBJsnowSpeederAI *OBJsnowSpeederAI::RS_create(int type)
{
    return new OBJsnowSpeederAI(type);
}

void OBJsnowSpeederAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a snowspeeder that the computer flies: the ship, its AI and its weapon.
void OBJsnowSpeederAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Moves the flaps and the model, then updates its AI.
void OBJsnowSpeederAI::RS_update()
{
    RS_updateFlaps();
    RS_simaUpdateModel(*this);
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJsnowSpeederAI::RS_getMove()
{
    return this;
}
