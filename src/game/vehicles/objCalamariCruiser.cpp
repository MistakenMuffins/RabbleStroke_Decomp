// The classes WPNcalamariCruiser, OBJcalamariCruiser, OBJcalamariCruiserAI, WPNcalamariCruiserHQ, OBJcalamariCruiserHQ and more.

class type_info;
#pragma implementation "WPNcalamariCruiser"
#pragma implementation "OBJcalamariCruiser"
#pragma implementation "OBJcalamariCruiserAI"
#pragma implementation "WPNcalamariCruiserHQ"
#pragma implementation "OBJcalamariCruiserHQ"
#pragma implementation "OBJcalamariCruiserHQAI"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"

extern const EngineGlows calamari_cruiser_engine_glows;
extern const LaserParams calamari_cruiser_laser_params;
extern const SalvoShotParams calamari_cruiser_shot_params;
extern const float calamari_cruiser_aim_limit;
extern const EngineGlows calamari_headquarters_engine_glows;
extern const LaserParams calamari_headquarters_laser_params;
extern const SalvoShotParams calamari_headquarters_shot_params;
extern const float calamari_headquarters_aim_limit;

OBJcalamariCruiser *OBJcalamariCruiser::RS_create(int type)
{
    return new OBJcalamariCruiser(type);
}

OBJcalamariCruiserHQ *OBJcalamariCruiserHQ::RS_create(int type)
{
    return new OBJcalamariCruiserHQ(type);
}

WPNCtrlBase *WPNcalamariCruiser::RS_getWeapon(int index)
{
    return &laser;
}

OBJcalamariCruiserAI::OBJcalamariCruiserAI(int type) : OBJcalamariCruiser(type), AIMOVE(this)
{
}

WPNCtrlBase *WPNcalamariCruiserHQ::RS_getWeapon(int index)
{
    return &laser;
}

OBJcalamariCruiserHQAI::OBJcalamariCruiserHQAI(int type) : OBJcalamariCruiserHQ(type), AIMOVE(this)
{
}

const EngineGlows *OBJcalamariCruiser::RS_getEngineGlows()
{
    return &calamari_cruiser_engine_glows;
}

void WPNcalamariCruiser::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &calamari_cruiser_laser_params, &calamari_cruiser_shot_params, &calamari_cruiser_aim_limit);
    laser.weapon_type = WEAPON_ID_BIG_LASER;
}

void OBJcalamariCruiser::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a Mon Calamari cruiser that the computer does not control: its sound and its weapons.
void OBJcalamariCruiser::RS_init()
{
    RS_setUpCalamariCruiser(this);
}

// Removes what a Mon Calamari cruiser has: its sound, its weapons and its model.
void OBJcalamariCruiser::RS_free()
{
    RS_releaseCalamariCruiser(this);
}

// Updates a Mon Calamari cruiser for one frame: its engines and its weapons.
void OBJcalamariCruiser::RS_update()
{
    RS_updateEngine(frame_seconds);
    RS_weaponsUpdate(*this);
}

extern "C" {

int RS_calamaricruiserDestroyed(OBJcalamariCruiser *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_calamaricruiserXplo");
    RS_eventPlayFromHitAtObject(object, message, "calamaricruiserHQ_xplo");
    return 1;
}

void RS_calamariCruiserSetEngineEffect(OBJcalamariCruiser *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "calamari_cruiser_engine");
    else
        RS_eventTurnOffAtObject(*object, "calamari_cruiser_engine");
}

}

void OBJcalamariCruiser::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "calamari_cruiser_laser");
}

OBJcalamariCruiserAI *OBJcalamariCruiserAI::RS_create(int type)
{
    return new OBJcalamariCruiserAI(type);
}

// A computer-controlled Mon Calamari cruiser is removed from the level.
void OBJcalamariCruiserAI::RS_delete()
{
    RS_releaseCalamariCruiser(this);
    delete this;
}

// Sets up a computer-controlled Mon Calamari cruiser: the ship itself, its AI and its weapon.
void OBJcalamariCruiserAI::RS_initFromLevel(void *unk_record)
{
    RS_setUpCalamariCruiser(this);
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a computer-controlled Mon Calamari cruiser for one frame: its engines, its weapons and its AI.
void OBJcalamariCruiserAI::RS_update()
{
    RS_updateEngine(frame_seconds);
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

int OBJcalamariCruiserAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

const EngineGlows *OBJcalamariCruiserHQ::RS_getEngineGlows()
{
    return &calamari_headquarters_engine_glows;
}

void WPNcalamariCruiserHQ::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSalvoSetSettings(&laser, &calamari_headquarters_laser_params, &calamari_headquarters_shot_params,
                             &calamari_headquarters_aim_limit);
}

void OBJcalamariCruiserHQ::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a Calamari cruiser with the model for close by.
void OBJcalamariCruiserHQ::RS_init()
{
    node_names = &calamari_headquarters_node_names;
    RS_objectAddDrawFlags(this, 0, DRAW_ENGINES);
    RS_initWeapon(this);
}

void OBJcalamariCruiserHQ::RS_free()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Updates a Mon Calamari cruiser for one frame: its engines and its weapons.
void OBJcalamariCruiserHQ::RS_update()
{
    RS_updateEngine(frame_seconds);
    RS_weaponsUpdate(*this);
}

OBJcalamariCruiserHQAI *OBJcalamariCruiserHQAI::RS_create(int type)
{
    return new OBJcalamariCruiserHQAI(type);
}

// The Mon Calamari cruiser that is the rebels' headquarters is removed from the level.
void OBJcalamariCruiserHQAI::RS_delete()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Sets up the Mon Calamari cruiser that is the rebels' headquarters: the ship itself, its AI and its weapon. Unlike the others it has
// no sound, and the camera does not go through it.
void OBJcalamariCruiserHQAI::RS_initFromLevel(void *unk_record)
{
    node_names = &calamari_headquarters_node_names;
    RS_objectAddDrawFlags(this, 0, DRAW_ENGINES);
    RS_initWeapon(this);
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, unk_record, 0);
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a computer-controlled Mon Calamari cruiser for one frame: its engines, its weapons and its AI.
void OBJcalamariCruiserHQAI::RS_update()
{
    RS_updateEngine(frame_seconds);
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

int OBJcalamariCruiserHQAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}
