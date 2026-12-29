// The classes OBJtieInterceptorAI, TIEInterceptorLaser, TIEInterceptorWeapons, OBJtieInterceptor and AIMOVEtieInterceptor.

class type_info;
#pragma implementation "OBJtieInterceptorAI"
#pragma implementation "TIEInterceptorWeapons"
#pragma implementation "OBJtieInterceptor"
#pragma implementation "TIEInterceptorLaser"
#pragma implementation "AIMOVEtieInterceptor"
#pragma implementation "OBJtieCraft"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "levels/level_numbers.h"
#include "models/model.h"
#include "objects/object.h"

extern const LaserParams tie_interceptor_laser_params;
extern const SalvoShotParams tie_interceptor_shot_params;
extern const float tie_interceptor_aim_limit;
extern const DustSettings tie_interceptor_dust_settings;
extern const NodeNames tie_interceptor_node_names;

OBJtieInterceptor *OBJtieInterceptor::RS_create(int type)
{
    return new OBJtieInterceptor(type);
}

OBJtieInterceptorAI::OBJtieInterceptorAI(int type) : OBJtieInterceptor(type), AIMOVE(this)
{
}

int OBJtieInterceptorAI::RS_destroyObject(Message *message)
{
    return RS_destroyed(message) == 0;
}

void TIEInterceptorWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &tie_interceptor_laser_params, &tie_interceptor_shot_params, &tie_interceptor_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *TIEInterceptorWeapons::RS_getWeapon(int index)
{
    return &laser;
}

const DustSettings *OBJtieInterceptor::RS_getDustSettings()
{
    return &tie_interceptor_dust_settings;
}

void OBJtieInterceptor::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a TIE: what all TIEs have, its weapons, then its sound, except in the hangars.
void OBJtieInterceptor::RS_init()
{
    OBJtieCraft__RS_init(this);
    node_names = &tie_interceptor_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_FADES);

    int level = RS_levelHistoryGet(0, 0);
    if (level < LEVEL_NUMBER_HANGAR_CALAMARI || level > LEVEL_NUMBER_HANGAR_YAVIN)
        RS_setSoundOn(1);
}

void OBJtieInterceptor::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJtieCraft__RS_free(this);
}

// Its weapons, or its fall once it has no health left.
void OBJtieInterceptor::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);
    else
        RS_tieUpdateFall(this);
}

void OBJtieInterceptor::RS_updateEffects()
{
    RS_surfaceDustUpdate(*this, frame_seconds);
}

const char *OBJtieInterceptor::RS_getBrokenWingModelName(int wing)
{
    if (wing == 0)
        return "TieInterceptBrknWing01";
    return "TieInterceptBrknWing02";
}

AIfire *AIMOVEtieInterceptor::RS_getMainWeapon()
{
    return &static_cast<OBJtieInterceptorAI *>(object)->weapon;
}

void OBJtieInterceptor::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "tieinterceptor_laser");
}

extern "C" {

void RS_tieinterceptorSetEngineEffect(OBJtieInterceptor *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "tieinterceptor_engine");
    else
        RS_eventTurnOffAtObject(*object, "tieinterceptor_engine");
}

}

int OBJtieInterceptor::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

OBJtieInterceptorAI *OBJtieInterceptorAI::RS_create(int type)
{
    return new OBJtieInterceptorAI(type);
}

void OBJtieInterceptorAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a computer-controlled TIE Fighter or TIE Interceptor: the ship itself, its AI and its laser. The version of the other ships is in OBJaWingAI::RS_initFromLevel,
// the TIE Bomber's in OBJtieBomberAI::RS_initFromLevel.
void OBJtieInterceptorAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    if (!(current_game->flags & TIES_KEEP_SIZE))
        RS_modelInstanceSetCounterScale(model_handle, 6.0f);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_objectAddType(this, GRP_CHASE_CAM);
}

// What OBJtieInterceptor::RS_update does for the ship itself, then its AI.
void OBJtieInterceptorAI::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);
    else
        RS_tieUpdateFall(this);
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJtieInterceptorAI::RS_getMove()
{
    return this;
}
