// The classes OBJtieBomberAI, TIEBomberWeapons, WPNtieBomber, OBJtieBomber, AIMOVEtieBomber and more.

class type_info;
#pragma implementation "OBJtieBomberAI"
#pragma implementation "AIMOVEtieBomber"
#pragma implementation "WPNtieBomber"
#pragma implementation "OBJtieBomber"
#pragma implementation "TIEBomberWeapons"
#pragma implementation "TIEBomberLaser"
#pragma implementation "OBJtieCraft"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "levels/level_numbers.h"
#include "models/model.h"
#include "objects/object.h"
#include "vehicles/hangar_craft.h"
#include "weapons/weapon.h"

extern const LaserParams tie_bomber_laser_params;
extern const SalvoShotParams tie_bomber_shot_params;
extern const float tie_bomber_aim_limit;
extern const BombParams tie_bomber_bomb_params;
extern const RocketShotParams tie_bomber_rocket_shot_params;
extern const RocketHomingParams tie_bomber_rocket_homing_params;
extern const DustSettings tie_bomber_dust_settings;
extern const NodeNames tie_bomber_node_names;

OBJtieBomber *OBJtieBomber::RS_create(int type)
{
    return new OBJtieBomber(type);
}

// Sets up a computer-controlled TIE Bomber: the ship itself, its AI and its two weapons, the rockets and the bombs.
void OBJtieBomberAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    second_weapon.RS_set(this, 2, unk_record, 1);
    RS_addWeapon(&second_weapon);
    if (!(current_game->flags & TIES_KEEP_SIZE))
        RS_modelInstanceSetCounterScale(model_handle, 6.0f);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

OBJtieBomberAI::OBJtieBomberAI(int type) : OBJtieBomber(type), AIMOVEtieBomber(this)
{
}

int OBJtieBomberAI::RS_destroyObject(Message *message)
{
    return RS_destroyed(message) == 0;
}

void TIEBomberWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &tie_bomber_laser_params, &tie_bomber_shot_params, &tie_bomber_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *TIEBomberWeapons::RS_getWeapon(int index)
{
    return &laser;
}

unsigned int TIEBomberWeapons::RS_getWeaponCount()
{
    return 1;
}

// Fires its laser, the only weapon it has.
int TIEBomberWeapons::RS_fireWeapon(int index)
{
    if (index != 0)
        return 0;
    return laser.RS_fire();
}

// Sets up its bombs and its rockets.
void WPNtieBomber::RS_initWeapon(R3Object *owner)
{
    WPNCtrlBomb &bomb = this->bomb;

    RS_setOwner(owner);

    WPNCtrlRocket &rocket = this->rocket;

    RS_bombsSetSettings(&bomb, &tie_bomber_bomb_params);
    RS_bombsSetNode(&bomb, 2);
    bomb.params.damage = current_game->tie_bomber_bomb_damage;
    bomb.params.blast_radius = current_game->tie_bomber_bomb_radius;

    rocket.RS_setKind(&tie_bomber_rocket_shot_params, &tie_bomber_rocket_homing_params);
    rocket.RS_setMuzzleNode(3);
    rocket.flight_pattern = 7;
    rocket.smoke = 2;
}

// Gives the rockets for 0, else the bombs. The one for a ship with a laser is in OBJaWingWeapons::RS_getWeapon.
WPNCtrlBase *WPNtieBomber::RS_getWeapon(int index)
{
    return index == 0 ? &rocket : static_cast<WPNCtrlBase *>(&bomb);
}

unsigned int WPNtieBomber::RS_getWeaponCount()
{
    return 2;
}

const DustSettings *OBJtieBomber::RS_getDustSettings()
{
    return &tie_bomber_dust_settings;
}

void OBJtieBomber::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a TIE Bomber: what all TIEs have, its weapons, then its sound, except in the hangars.
void OBJtieBomber::RS_init()
{
    OBJtieCraft__RS_init(this);
    node_names = &tie_bomber_node_names;
    RS_initWeapon(this);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, DRAW_FADES);

    int level = RS_levelHistoryGet(0, 0);
    if (level < LEVEL_NUMBER_HANGAR_CALAMARI || level > LEVEL_NUMBER_HANGAR_YAVIN)
        RS_setSoundOn(1);
}

void OBJtieBomber::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJtieCraft__RS_free(this);
}

// Plays the sound of a TIE Bomber that fires a rocket (weapon 0) or drops a bomb (weapon 1).
void OBJtieBomber::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    switch (weapon) {
    case 0:
        RS_eventPlayAtPlace(sound_object, "tiebomber_missile");
        break;
    case 1:
        RS_eventPlayAtPlace(sound_object, "tiebomber_bomb");
        break;
    }
}

void RS_tiebomberSetEngineEffect(OBJtieBomber *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "tiebomber_engine");
    else
        RS_eventTurnOffAtObject(*object, "tiebomber_engine");
}

int OBJtieBomber::RS_answerSoundQuestion(int query, AUD::ServiceAnswer *answer)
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

// A ship without health falls; that of a player is left alone then.
void OBJtieBomber::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);
    else if (RS_objOwnerPlayerIndex(this) < 0)
        RS_tieUpdateFall(this);
}

void OBJtieBomber::RS_updateEffects()
{
    RS_surfaceDustUpdate(*this, frame_seconds);
}

AIfire *AIMOVEtieBomber::RS_getMainWeapon()
{
    return &static_cast<OBJtieBomberAI *>(object)->weapon;
}

OBJtieBomberAI *OBJtieBomberAI::RS_create(int type)
{
    return new OBJtieBomberAI(type);
}

void OBJtieBomberAI::RS_delete()
{
    RS_free();
    delete this;
}

// What OBJtieFighter::RS_update does for the ship itself, then its AI.
void OBJtieBomberAI::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);
    else if (RS_objOwnerPlayerIndex(this) < 0)
        RS_tieUpdateFall(this);
    RS_aiUpdate(frame_seconds);
}

AIMOVE *OBJtieBomberAI::RS_getMove()
{
    return this;
}
