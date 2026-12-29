// The classes TIEVaderWeapons, OBJtieVader and TIEVaderLaser.

class type_info;
#pragma implementation "TIEVaderWeapons"
#pragma implementation "OBJtieVader"
#pragma implementation "TIEVaderLaser"
#pragma implementation "OBJtieCraft"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "levels/level_numbers.h"
#include "models/model.h"
#include "objects/object.h"
#include "vehicles/hangar_craft.h"

extern const LaserParams tie_vader_laser_params;
extern const SalvoShotParams tie_vader_salvo_params;
extern const float tie_vader_aim_limit;
extern const RocketShotParams tie_vader_rocket_params;
extern const RocketHomingParams tie_vader_homing_params;
extern const DustSettings tie_vader_dust_settings;
extern const NodeNames tie_vader_node_names;

WPNCtrlBase *TIEVaderWeapons::RS_getWeapon(int index)
{
    return index == 0 ? &laser : static_cast<WPNCtrlBase *>(&rocket);
}

unsigned int TIEVaderWeapons::RS_getWeaponCount()
{
    return 2;
}

OBJtieVader::OBJtieVader(int type) : OBJtieCraft<OBJcraft>(type), FXCraftSurfaceDust(this)
{
}

// Sets up the weapons of Vader's TIE: its laser and its rockets.
void TIEVaderWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &tie_vader_laser_params, &tie_vader_salvo_params, &tie_vader_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&tie_vader_rocket_params, &tie_vader_homing_params);
    rocket.is_unguided = 1;
    rocket.flight_pattern = 3;
}

int TIEVaderWeapons::RS_fireWeapon(int index)
{
    if (index == 0)
        return laser.RS_fire();
    if (index == 1)
        return rocket.RS_fire();
    return 0;
}

const DustSettings *OBJtieVader::RS_getDustSettings()
{
    return &tie_vader_dust_settings;
}

OBJtieVader *OBJtieVader::RS_create(int type)
{
    return new OBJtieVader(type);
}

void OBJtieVader::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a TIE: what all TIEs have, its weapons, then its sound, except in the hangars.
void OBJtieVader::RS_init()
{
    OBJtieCraft__RS_init(this);
    node_names = &tie_vader_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_FADES);

    int level = RS_levelHistoryGet(0, 0);
    if (level < LEVEL_NUMBER_HANGAR_CALAMARI || level > LEVEL_NUMBER_HANGAR_YAVIN)
        RS_setSoundOn(1);
}

void OBJtieVader::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJtieCraft__RS_free(this);
}

// A ship without health falls; that of a player is left alone then.
void OBJtieVader::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);
    else if (RS_objOwnerPlayerIndex(this) < 0)
        RS_tieUpdateFall(this);
}

void OBJtieVader::RS_updateEffects()
{
    RS_surfaceDustUpdate(*this, frame_seconds);
}

void OBJtieVader::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes))
            RS_eventPlayAtPlace(sound_object, "cutscene_vader_tie_laser");
        else
            RS_eventPlayAtPlace(sound_object, "vader_tie_laser");
    } else {
        RS_eventPlayAtPlace(sound_object, "vader_tie_missile");
    }
}

void RS_vaderTieSetEngineEffect(OBJtieVader *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "vader_tie_engine");
    else
        RS_eventTurnOffAtObject(*object, "vader_tie_engine");
}

int OBJtieVader::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
{
    if (query == AUD::SOUND_QUESTION_ENGINE_SPEEDS) {
        if (RS_csServicesIsPlaying(&current_game->cutscenes)) {
            answer->engine_speeds.low = answer->engine_speeds.high = 200.0f;
        } else {
            answer->engine_speeds.low = 0.0f;
            answer->engine_speeds.high = 400.0f;
        }
        return 1;
    }
    return R3Object::RS_answerSoundQuestion(query, answer);
}

// Sets up a computer-controlled TIE Advanced (OBJtieVader): what all ships have in common, and how big it is drawn.
void OBJtieVaderAI::RS_initFromLevel(void *unk_record)
{
    RS_initCraftAI(unk_record);
    RS_modelInstanceSetCounterScale(model_handle, 6.0f);
}
