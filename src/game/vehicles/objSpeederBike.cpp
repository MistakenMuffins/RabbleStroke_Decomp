// The classes OBJspeederBikeAI, OBJtychoSpeederBike, SPBikeLaser, SPBikeWeapons, OBJspeederBike and more.

class type_info;
#pragma implementation "OBJspeederBikeAI"
#pragma implementation "AIMOVEspeederBike"
#pragma implementation "SPBikeWeapons"
#pragma implementation "OBJspeederBike"
#pragma implementation "OBJtychoSpeederBike"
#pragma implementation "SPBikeLaser"
#pragma implementation "OBJtychoSpeederBikeAI"
#pragma implementation "AiMoveFreeRoamingHoverModule"
#pragma implementation "OBJvehicle"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"
#include "shading/model_picture.h"
#include "vehicles/speeder_bike.h"
#include "weapons/weapon.h"

extern const LaserParams speeder_bike_laser_params;
extern const SalvoShotParams speeder_bike_shot_params;
extern const float speeder_bike_aim_limit;
extern const DustSettings speeder_bike_dust_settings;
extern const NodeNames speeder_bike_node_names;
extern const ContrailSettings tycho_speeder_bike_contrail_settings;

// Updates the bike for one frame: its weapon, its model and its AI. A part of the model leans with the bike, and far to one side while it rams
// another one.
void OBJspeederBikeAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_simaUpdateModel(*this);
    RS_aiUpdate(frame_seconds);

    if (free_roaming && free_roaming->state == ROAMING_FOLLOW_LINE && RS_roamChaseIsRamming(free_roaming)) {
        if (free_roaming->RS_isNotOnSideOne())
            lean = 10.0f;
        else
            lean = -10.0f;
    } else {
        lean = transform.rotation[0].u.values[1] * 100.0f;
        if (lean > 5.0f)
            lean = 5.0f;
        else if (lean < -5.0f)
            lean = -5.0f;
    }

    if (shown_lean > lean) {
        shown_lean -= frame_seconds * 40.0f;
        if (shown_lean < lean)
            shown_lean = lean;
    } else if (shown_lean < lean) {
        shown_lean += frame_seconds * 40.0f;
        if (shown_lean > lean)
            shown_lean = lean;
    }
    RS_simaSetPart(*this, 8, shown_lean);
}

OBJtychoSpeederBikeAI *OBJtychoSpeederBikeAI::RS_create(int type)
{
    return new OBJtychoSpeederBikeAI(type);
}

// Updates the bike for one frame: its weapon, its model and its AI. A part of the model leans with the bike, and far to one side while it rams
// another one.
void OBJtychoSpeederBikeAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_simaUpdateModel(*this);
    RS_aiUpdate(frame_seconds);

    if (free_roaming && free_roaming->state == ROAMING_FOLLOW_LINE && RS_roamChaseIsRamming(free_roaming)) {
        if (free_roaming->RS_isNotOnSideOne())
            lean = 10.0f;
        else
            lean = -10.0f;
    } else {
        lean = transform.rotation[0].u.values[1] * 100.0f;
        if (lean > 5.0f)
            lean = 5.0f;
        else if (lean < -5.0f)
            lean = -5.0f;
    }

    if (shown_lean > lean) {
        shown_lean -= frame_seconds * 40.0f;
        if (shown_lean < lean)
            shown_lean = lean;
    } else if (shown_lean < lean) {
        shown_lean += frame_seconds * 40.0f;
        if (shown_lean > lean)
            shown_lean = lean;
    }
    RS_simaSetPart(*this, 8, shown_lean);
}

OBJspeederBike::OBJspeederBike(int type) : OBJvehicle(type), SIMAhandler(this), FXCraftSurfaceDust(this)
{
}

OBJtychoSpeederBike::~OBJtychoSpeederBike()
{
}

void SPBikeLaser::RS_setOwner(R3Object *owner)
{
    WPNCtrlSalvoLaser::RS_setOwner(owner);
    RS_resetSettings(0);
}

// The settings that the laser of a speeder bike starts with.
void SPBikeLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    fire_mode = 0;
}

// Sets how the laser of a speeder bike fires: 2 is a salvo.
void SPBikeLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
}

// One shot, or a salvo in mode 2. Does nothing while a salvo is still under way.
int SPBikeLaser::RS_fire()
{
    if (shots_left)
        return 1;
    if (fire_mode == 2) {
        WPNCtrlSalvoLaser::RS_fire();
        return 1;
    }
    RS_laserSetMuzzle(this, speeder_bike_muzzles[0]);
    RS_projectileFire(this);
    has_fired = 1;
    return 1;
}

void SPBikeWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &speeder_bike_laser_params, &speeder_bike_shot_params, &speeder_bike_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *SPBikeWeapons::RS_getWeapon(int index)
{
    return &laser;
}

const DustSettings *OBJspeederBike::RS_getDustSettings()
{
    return &speeder_bike_dust_settings;
}

// Makes a speeder bike.
OBJspeederBike *RS_speederBikeCreate(int type)
{
    return new OBJspeederBike(type);
}

void OBJspeederBike::RS_delete()
{
    RS_free();
    delete this;
}

void OBJspeederBike::RS_init()
{
    OBJcraft::RS_init();
    node_names = &speeder_bike_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_FADES_NEARER);
    RS_setSoundOn(1);
}

void OBJspeederBike::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// Puts the parts of a speeder bike that move back to where they are at first.
void OBJspeederBike::RS_resetModelParts()
{
    RS_simaSetPart(*this, 2, 0.0f);
    RS_simaSetPart(*this, 3, 0.0f);
    RS_simaSetPart(*this, 4, 0.0f);
    RS_simaSetPart(*this, 5, 0.0f);
    RS_simaSetPart(*this, 6, 0.0f);
    RS_simaSetPart(*this, 7, 0.0f);
}

// A speeder bike takes the damage of a hit. A hit from close by looks different if it was a light saber.
void OBJspeederBike::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    if (message->type == MESSAGE_CLOSE_HIT) {
        OBJcharacterWeaponLightSaber *saber = dynamic_cast<OBJcharacterWeaponLightSaber *>(RS_handleToObject(message->shot_handle));

        if (saber) {
            RS_eventPlayFromHitAtObject(this, message, "speederbike_lsaberhit");
            RS_eventPlayFromHitAtObject(this, message, "VFX_speederbikeSaberHit");
        } else {
            RS_eventPlayFromHitAtObject(this, message, "VFX_defaultHitPlayer");
        }
    } else {
        OBJcraft::RS_showHit(message);
    }
}

int OBJspeederBike::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    if (query == AUD::SOUND_QUESTION_ENGINE_SPEEDS) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes)) {
            answer->engine_speeds.low = answer->engine_speeds.high = 25.0f;
        } else {
            answer->engine_speeds.low = 0.0f;
            answer->engine_speeds.high = 50.0f;
        }
        return 1;
    }
    return R3Object::RS_answerSoundQuestion(query, answer);
}

void OBJspeederBike::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_speederbike_laser");
        else
            RS_eventPlayAtPlace(sound_object, "speederbike_main_laser");
    }
}

extern "C" {

void RS_speederbikeSetEngineEffect(OBJspeederBike *object, int is_on)
{
    if (is_on) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOnAtObject(*object, "cutscene_speederbike_engine");
        else
            RS_eventTurnOnAtObject(*object, "speederbike_engine");
    } else {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventTurnOffAtObject(*object, "cutscene_speederbike_engine");
        else
            RS_eventTurnOffAtObject(*object, "speederbike_engine");
    }
}

}

// A speeder bike or a swoop bike explodes.
int OBJspeederBike::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "generic_small_xplo");
    if (RS_objOwnerPlayerIndex(this) >= 0)
        RS_eventPlayFromHitAtObject(this, message, "VFX_playerCraftXplo");
    else
        RS_eventPlayFromHitAtObject(this, message, "VFX_speederbikeXplo");
    return 0;
}

// Updates its weapons and moves the model for one frame. OBJspeederBikeBase::RS_update calls it for a player's bike.
void OBJspeederBike::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_simaUpdateModel(*this);
}

void OBJspeederBike::RS_updateEffects()
{
    RS_surfaceDustUpdate(*this, frame_seconds);
}

// How far a speeder bike leans by itself.
Vec3 *AIMOVEspeederBike::RS_getLean()
{
    return &static_cast<AiMoveFreeRoamingHoverModule *>(static_cast<OBJspeederBikeAI *>(object))->lean;
}

int AIMOVEspeederBike::RS_getRoamingFlags()
{
    return ROAMING_OBJECT_LEANS;
}

// The weapon of a speeder bike.
AIfire *AIMOVEspeederBike::RS_getMainWeapon()
{
    return &static_cast<OBJspeederBikeAI *>(object)->weapon;
}

// A speeder bike that roams looks whether it flies into something.
void AIMOVEspeederBike::RS_checkCrash(Transform *transform)
{
    if (free_roaming)
        RS_roamChaseCheckCrash(free_roaming, transform);
}

// A hit does not make a speeder bike spin.
float AIMOVEspeederBike::RS_getHitSpin()
{
    return 0.0f;
}

OBJspeederBikeAI *OBJspeederBikeAI::RS_create(int type)
{
    return new OBJspeederBikeAI(type);
}

void OBJspeederBikeAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a speeder bike that the computer rides: the bike, its AI and its weapon.
void OBJspeederBikeAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    if (!(current_game->flags & 0x200))
        RS_modelInstanceSetCounterScale(model_handle, 18.0f);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    lean = shown_lean = 0.0f;
}

inline void RS_messageCopy(Message *result, const Message *message)
{
    RS_messageInit(result);
    *result = *message;
}

// Something has hit a speeder bike that the computer rides. When a player hits it from close by, as with his own bike, there is only a noise.
int OBJspeederBikeAI::RS_handleMessage(Message *message)
{
    if (message->type == MESSAGE_CLOSE_HIT && RS_playerIndexFromHandle(&ai_shared, message->shot_handle) != -1) {
        Message noise;

        RS_messageCopy(&noise, message);
        noise.type = 0;
        RS_eventPlayFromHitAtObject(this, &noise, "player_speederbike_collision_ext");
        return -1;
    }
    return RS_takeHit(message, 0);
}

const ContrailSettings *OBJtychoSpeederBike::RS_getContrailSettings()
{
    return &tycho_speeder_bike_contrail_settings;
}

// Updates the dust and the contrails of Tycho's speeder bike for one frame.
void OBJtychoSpeederBike::RS_updateEffects()
{
    RS_surfaceDustUpdate(*this, frame_seconds);
    RS_contrailUpdate(*this, frame_seconds);
}

// Event of a script for Tycho's speeder bike: 100 shows the trails behind it, as strong as value says, or ends them with 0.
void OBJtychoSpeederBike::RS_userEvent(unsigned int event, int unk_r5, float value)
{
    R3Object::RS_userEvent(event, unk_r5, value);
    if (event == 100)
        FXCraftContrail::RS_force(value > 0.0f, value < 0.0f ? 0.0f : value);
}

void OBJtychoSpeederBikeAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a speeder bike that the computer rides, of the kind for Tycho's level: the bike, its AI and its weapon.
void OBJtychoSpeederBikeAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    if (!(current_game->flags & 0x200))
        RS_modelInstanceSetCounterScale(model_handle, 18.0f);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    lean = shown_lean = 0.0f;
}

// Something has hit a speeder bike that the computer rides. When a player hits it from close by, as with his own bike, there is only a noise.
int OBJtychoSpeederBikeAI::RS_handleMessage(Message *message)
{
    if (message->type == MESSAGE_CLOSE_HIT && RS_playerIndexFromHandle(&ai_shared, message->shot_handle) != -1) {
        Message noise;

        RS_messageCopy(&noise, message);
        noise.type = 0;
        RS_eventPlayFromHitAtObject(this, &noise, "player_speederbike_collision_ext");
        return -1;
    }
    return RS_takeHit(message, 0);
}
