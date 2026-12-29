// The classes OBJhothImperialTripod, OBJhothRebelTripod, OBJimperialTripod, OBJmannedTripodGun, OBJhothImperialTripodWeapons and more.

class type_info;
#pragma implementation "OBJhothImperialTripod"
#pragma implementation "OBJhothImperialTripodWeapons"
#pragma implementation "OBJmannedTripodGun"
#pragma implementation "OBJhothRebelTripod"
#pragma implementation "OBJhothRebelTripodWeapons"
#pragma implementation "OBJimperialTripod"
#pragma implementation "OBJimperialTripodWeapons"
#pragma implementation "OBJhothImperialTripodAI"
#pragma implementation "OBJhothRebelTripodAI"
#pragma implementation "OBJimperialTripodAI"
#pragma implementation "OBJmannedTripodGunWeapons"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "objects/object.h"

// The tripod gun in the level data.
struct L3Dtripod : L3Dobject {
    unsigned char unk_34[0xbc - 0x34];
    float remove_delay; // seconds until a destroyed gun fades out; 0: it stays
};

extern const LaserParams hoth_imperial_tripod_space_laser_params;
extern const LaserParams hoth_imperial_tripod_laser_params;
extern const SalvoShotParams hoth_imperial_tripod_space_salvo_params;
extern const SalvoShotParams hoth_imperial_tripod_salvo_params;
extern const float hoth_imperial_tripod_aim_limit;
extern const LaserParams hoth_rebel_tripod_space_laser_params;
extern const LaserParams hoth_rebel_tripod_laser_params;
extern const SalvoShotParams hoth_rebel_tripod_space_salvo_params;
extern const SalvoShotParams hoth_rebel_tripod_salvo_params;
extern const float hoth_rebel_tripod_aim_limit;
extern const LaserParams imperial_tripod_space_laser_params;
extern const LaserParams imperial_tripod_laser_params;
extern const SalvoShotParams imperial_tripod_space_salvo_params;
extern const SalvoShotParams imperial_tripod_salvo_params;
extern const float imperial_tripod_aim_limit;

// What all guns on tripods have, without the AI.
template <class TRIPOD> static inline void RS_setUpTripod(TRIPOD *gun)
{
    gun->node_names = &tripod_gun_node_names;
    gun->OBJturret::RS_init(1, 2, 0);
    gun->min_turn = -1.5707964f; // -90 degrees
    gun->max_turn = 1.5707964f;
    gun->RS_setPitchLimits(-1.5707964f, 1.5707964f);
    gun->has_turn_from_zero = 0;
    gun->RS_initWeapons(gun);
    gun->RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(gun, SHADOW_FAR_DETAIL, 0);
}

// Sets up a gun of the Empire on a tripod, on Hoth, from the level data.
void OBJhothImperialTripodAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpTripod(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    min_pitch = max_pitch = 0.0f; // it only turns
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    destroyed_frame = 0.0f;
    remove_timer = 0.0f;
    opacity = 255.0f;
}

// Updates a tripod gun for one frame. Once it is destroyed it plays its last animation, waits, fades out and is removed.
void OBJhothImperialTripodAI::RS_update()
{
    if (is_object_destroyed) {
        if (destroyed_frame < 10.0f) {
            destroyed_frame += frame_seconds * 20.0f;
            if (destroyed_frame >= 10.0f) {
                destroyed_frame = 10.0f;
                float delay = static_cast<L3Dtripod *>(l3d_obj)->remove_delay;
                if (delay == 0.0f)
                    remove_timer = -1.0f;
                else
                    remove_timer = delay;
            }
            RS_simaSetPart(*this, 3, destroyed_frame);
        } else if (remove_timer >= 0.0f) {
            if (remove_timer != 0.0f) {
                remove_timer -= frame_seconds;
                if (remove_timer <= 0.0f)
                    remove_timer = 0.0f;
            } else {
                opacity -= frame_seconds * 256.0f;
                if (opacity <= 0.0f) {
                    RS_objectRemove(this);
                    return;
                }
                RS_modelInstanceSetOpacity(model_handle, (unsigned char)opacity);
            }
        }
    }
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
    RS_modelInstanceUpdatePose(model_handle);
}

// Sets up a gun of the Rebels on a tripod, on Hoth, from the level data.
void OBJhothRebelTripodAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpTripod(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    min_pitch = max_pitch = 0.0f; // it only turns
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Sets up a gun of the Empire on a tripod from the level data.
void OBJimperialTripodAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpTripod(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    min_pitch = max_pitch = 0.0f; // it only turns
    RS_targetFinderAddType(RS_aiGetWeapons(), GRP_AIMING_AID_TEAM_4);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_WALKABLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    destroyed_frame = 0.0f;
    remove_timer = 0.0f;
    opacity = 255.0f;
}

// Updates a tripod gun for one frame. Once it is destroyed it plays its last animation, waits, fades out and is removed.
void OBJimperialTripodAI::RS_update()
{
    if (is_object_destroyed) {
        if (destroyed_frame < 10.0f) {
            destroyed_frame += frame_seconds * 20.0f;
            if (destroyed_frame >= 10.0f) {
                destroyed_frame = 10.0f;
                float delay = static_cast<L3Dtripod *>(l3d_obj)->remove_delay;
                if (delay == 0.0f)
                    remove_timer = -1.0f;
                else
                    remove_timer = delay;
            }
            RS_simaSetPart(*this, 3, destroyed_frame);
        } else if (remove_timer >= 0.0f) {
            if (remove_timer != 0.0f) {
                remove_timer -= frame_seconds;
                if (remove_timer <= 0.0f)
                    remove_timer = 0.0f;
            } else {
                opacity -= frame_seconds * 256.0f;
                if (opacity <= 0.0f) {
                    RS_objectRemove(this);
                    return;
                }
                RS_modelInstanceSetOpacity(model_handle, (unsigned char)opacity);
            }
        }
    }
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
    RS_modelInstanceUpdatePose(model_handle);
}

OBJhothImperialTripod::OBJhothImperialTripod(int type) : OBJmannedTripodGun(type)
{
}

int OBJhothImperialTripodAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJhothRebelTripod::OBJhothRebelTripod(int type) : OBJmannedTripodGun(type)
{
}

int OBJhothRebelTripodAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJimperialTripod::OBJimperialTripod(int type) : OBJmannedTripodGun(type)
{
}

int OBJimperialTripodAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Releases what a tripod gun with a gunner holds: the same as for every turret.
void OBJmannedTripodGun::RS_delete()
{
    OBJturret::RS_delete();
}

// Sets up what the guns on a tripod and the rail gun on a skiff share: the parts that turn them, and how far they can turn.
void OBJmannedTripodGun::RS_init()
{
    node_names = &tripod_gun_node_names;
    OBJturret::RS_init(1, 2, 0);
    RS_setTurnLimits(-1.5707964f, 1.5707964f);
    RS_setPitchLimits(-1.5707964f, 1.5707964f);
    has_turn_from_zero = 0;
}

void OBJmannedTripodGun::RS_update()
{
}

// Sets up the laser of the Empire's tripod gun on Hoth, with other settings in a level without a landscape.
void OBJhothImperialTripodWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSalvoSetSettings(&laser, &hoth_imperial_tripod_space_laser_params, &hoth_imperial_tripod_space_salvo_params,
                                 &hoth_imperial_tripod_aim_limit);
    else
        RS_laserSalvoSetSettings(&laser, &hoth_imperial_tripod_laser_params, &hoth_imperial_tripod_salvo_params,
                                 &hoth_imperial_tripod_aim_limit);
    laser.RS_setWeaponType(1);
}

void OBJhothImperialTripod::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJhothImperialTripod::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJhothImperialTripod::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "hoth_tripod_laser_fire");
}

extern "C" {

int RS_imptripodDestroyed_7F2E9EF4(OBJhothImperialTripod *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_imptripodXplo");
    RS_eventPlayFromHitAtObject(object, message, "hoth_tripod_laser_xplo");
    return 1;
}

}

OBJhothImperialTripodAI *OBJhothImperialTripodAI::RS_create(int type)
{
    return new OBJhothImperialTripodAI(type);
}

void OBJhothImperialTripodAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// The gun is destroyed. Returns whether it stays in the level: not in one without a landscape, where it explodes instead.
int OBJhothImperialTripodAI::RS_destroyObject(Message *message)
{
    AI &ai = *this;

    if (current_game->has_no_landscape) {
        ai.object->RS_destroyed(message);
        return 0;
    }
    return 1;
}

// Sets up the laser of the Rebels' tripod gun on Hoth, with other settings in a level without a landscape.
void OBJhothRebelTripodWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSalvoSetSettings(&laser, &hoth_rebel_tripod_space_laser_params, &hoth_rebel_tripod_space_salvo_params,
                                 &hoth_rebel_tripod_aim_limit);
    else
        RS_laserSalvoSetSettings(&laser, &hoth_rebel_tripod_laser_params, &hoth_rebel_tripod_salvo_params, &hoth_rebel_tripod_aim_limit);
    laser.RS_setWeaponType(1);
}

void OBJhothRebelTripod::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJhothRebelTripod::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJhothRebelTripod::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "hoth_tripod_laser_fire");
}

extern "C" {

int RS_rebeltripodDestroyed(OBJhothRebelTripod *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_rebeltripodXplo");
    RS_eventPlayFromHitAtObject(object, message, "hoth_tripod_laser_xplo");
    return 1;
}

}

OBJhothRebelTripodAI *OBJhothRebelTripodAI::RS_create(int type)
{
    return new OBJhothRebelTripodAI(type);
}

void OBJhothRebelTripodAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// Updates a tripod gun of the rebels on Hoth that the computer controls: its weapons, its AI and its model. Its pitch is always set to 180 degrees.
void OBJhothRebelTripodAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
    RS_modelInstanceUpdatePose(model_handle);
    RS_setPitch(3.1415927f);
    OBJturret::RS_updateModel(1);
}

// Sets up the laser of the Empire's tripod gun, with other settings in a level without a landscape.
void OBJimperialTripodWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSalvoSetSettings(&laser, &imperial_tripod_space_laser_params, &imperial_tripod_space_salvo_params,
                                 &imperial_tripod_aim_limit);
    else
        RS_laserSalvoSetSettings(&laser, &imperial_tripod_laser_params, &imperial_tripod_salvo_params, &imperial_tripod_aim_limit);
    laser.RS_setWeaponType(1);
}

void OBJimperialTripod::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJimperialTripod::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJimperialTripod::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "hoth_tripod_laser_fire");
}

extern "C" {

int RS_imptripodDestroyed_7F2EA484(OBJimperialTripod *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_imptripodXplo");
    RS_eventPlayFromHitAtObject(object, message, "hoth_tripod_laser_xplo");
    return 1;
}

}

void OBJimperialTripodAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// The gun is destroyed. Returns whether it stays in the level: not in one without a landscape, where it explodes instead.
int OBJimperialTripodAI::RS_destroyObject(Message *message)
{
    AI &ai = *this;

    if (current_game->has_no_landscape) {
        ai.object->RS_destroyed(message);
        return 0;
    }
    return 1;
}
