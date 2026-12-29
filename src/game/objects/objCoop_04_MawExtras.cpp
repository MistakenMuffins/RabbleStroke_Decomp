// The classes OBJmawBase, OBJmawBaseAI, OBJmawTrainEngine, OBJmawTrainEngineAI, WPNmawGunSphere and more.

class type_info;
#pragma implementation "OBJmawBase"
#pragma implementation "OBJmawBaseAI"
#pragma implementation "OBJmawTrainEngine"
#pragma implementation "OBJmawTrainEngineAI"
#pragma implementation "WPNmawGunSphere"
#pragma implementation "OBJmawGunSphere"
#pragma implementation "OBJmawGunSphereAI"
#pragma implementation "WPNmawGunTower"
#pragma implementation "OBJmawGunTower"
#pragma implementation "OBJmawGunTowerAI"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "models/model.h"
#include "objects/object.h"
#include "particles/pdl_manager.h"
#include "player/player.h"
#include "player/stats.h"
#include "stdlib.h"

struct MawKind {
    const char *model_name;
    int kind; // see MAW_...
};

extern const MawKind maw_kinds[]; // up to one without a name
extern const NodeNames maw_gun_tower_parts;
extern const LaserParams maw_gun_sphere_laser_params;
extern const SalvoShotParams maw_gun_sphere_shot_params;
extern const float maw_gun_sphere_aim_limit;
extern const NodeNames maw_gun_sphere_parts;
extern const LaserParams maw_gun_tower_laser_params;
extern const SalvoShotParams maw_gun_tower_shot_params;
extern const float maw_gun_tower_aim_limit;

// The torch of a refinery of the Maw: it burns for a while, then it is out for a while. It only starts while one of the views can see it.
void RS_mawTorchUpdate(OBJmawBase *base, float seconds)
{
    if (base->kind != MAW_REFINERY)
        return;

    if (base->torch_effect == -1) {
        base->torch_time -= seconds;
        if (base->torch_time <= 0.0f) {
            Matrix34 matrix;
            Transform place;

            RS_modelGetNodeMatrix(matrix, base->model_handle, base->matrix, base->torch_node);
            RS_transformFromMtx(&place, matrix);
            place.velocity.RS_clear();
            place.speed = 0.0f;
            if (RS_fxIsSphereVisible(&place.position, 40.0f, 3000.0f)) {
                RS_mtxRotateLocalAxisDeg(&place, 0, 90.0f);
                RS_eventPlayAtPlace(&place, "VFX_mawrefineryTorch");
                base->torch_effect = last_effect_handle;
                base->torch_time = RS_randIntMax(20) * 0.5f + 20.0f;
            } else {
                base->torch_time = RS_randRange(1.0f, 3.0f);
            }
        }
    } else {
        base->torch_time -= seconds;
        if (base->torch_time <= 0.0f) {
            base->torch_time = RS_randIntMax(10) * 0.5f + 4.0f;
            PDLSystem *fire = PDLManager::RS_getPtrById(base->torch_effect);
            if (fire)
                fire->RS_stopEmitting();
            base->torch_effect = -1;
        } else if (!PDLManager::RS_getPtrById(base->torch_effect)) {
            base->torch_time = RS_randIntMax(10) * 0.5f + 4.0f;
            base->torch_effect = -1;
        }
    }
}

// Sets up a building or a rail of the Maw from the level data. What kind it is follows from the name of its model.
void OBJmawBaseAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimple::l3d_obj = l3d_obj;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);

    if (OBJsimple::l3d_obj) {
        const char *model_name = static_cast<L3DmawBase *>(OBJsimple::l3d_obj)->model_name;
        for (int i = 0; maw_kinds[i].model_name; i++) {
            if (RS_stringCompareNoCase(maw_kinds[i].model_name, model_name) == 0) {
                kind = maw_kinds[i].kind;
                break;
            }
        }
    }
    RS_mawTorchInit(this);
    RS_objectAddDrawFlags(this, 0, DRAW_SINKS);
    if (kind == MAW_BIG_LANDING || kind == MAW_BASE)
        RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
}

// A building of the Maw is destroyed: so are those that the level data names, and then it gets its destroyed model. Returns whether it has one.
int OBJmawBaseAI::RS_destroyObject(Message *message)
{
    L3DmawBase *l3d_base = static_cast<L3DmawBase *>(AI::l3d_obj);

    RS_destroyed(message);
    if (l3d_base) {
        for (unsigned int i = 0; i < 5; i++) {
            const unsigned int &other_handle = l3d_base->others[i];
            L3Dobject *other = RS_l3dFromHandle(other_handle);
            if (other) {
                int handle = RS_recordObjectIterFirst(other, 0);
                if (handle != -1) {
                    R3Object *object = RS_handleToObject(handle);
                    if (object && object->health > 0)
                        RS_objectPassOnHit(handle, 10000, message);
                }
            }
        }
    }
    if (!RS_simpleObjectSetDestroyedModel(this, 0))
        return 0;
    return 1;
}

// What a gun tower has without its AI.
static inline void RS_setUpTower(OBJmawGunTower *tower)
{
    tower->node_names = &maw_gun_tower_parts;
    tower->RS_initWeapon(tower);
    tower->RS_init(4, 5, 0);
    tower->min_pitch = 0.0f;
    tower->max_pitch = 1.483529806f; // 85 degrees
    RS_eventTurnOnAtObject(*tower, "maw_turret_motor");
    RS_objectAddDrawFlags(tower, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, DRAW_SINKS);
}

// Sets up a gun tower of the Maw from the level data. That can name a place for it to aim at.
void OBJmawGunTowerAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpTower(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, 3);
    RS_setAimNode(6);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);

    L3Dobject *target = RS_l3dFromHandle(static_cast<L3DmawGunTower *>(l3d_obj)->target);
    if (target) {
        AIturretBase &aim = *this;
        RS_turretSetAimPlace(&aim, &target->position);
    }
}

int OBJmawTrainEngineAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJmawGunSphereAI::OBJmawGunSphereAI(int type) : OBJmawGunSphere(type), AIturret(this)
{
}

int OBJmawGunSphereAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJmawGunTowerAI::OBJmawGunTowerAI(int type) : OBJmawGunTower(type), AIturret(this)
{
}

int OBJmawGunTowerAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Deletes a building of the Maw, and its torch.
void OBJmawBase::RS_delete()
{
    RS_mawTorchFree(this);
    OBJsimple::RS_delete();
}

void OBJmawBase::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_mawbaseHit");
    RS_hitPlaySound(message);
}

// A part of the base in the Maw is destroyed: it explodes and burns. It stays in the level.
int OBJmawBase::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_mawbaseXplo");
    RS_eventPlayFromHitAtObject(this, message, "maw_base_xplo");
    RS_eventTurnOnAtObject(*this, "maw_base_burning");
    return 1;
}

// Updates a building of the Maw for one frame: what all simple objects do, and its torch.
void OBJmawBase::RS_update()
{
    OBJsimple::RS_update();
    RS_mawTorchUpdate(this, frame_seconds);
}

// Gives the torch of a refinery of the Maw its first values. Other buildings have none.
void RS_mawTorchInit(OBJmawBase *base)
{
    if (base->kind == MAW_REFINERY) {
        base->torch_effect = -1;
        base->torch_time = RS_randRange(2.0f, 5.0f);
        base->torch_node = RS_modelInstanceFindLocator(base->model_handle, "loc_flame_1");
    }
}

// Ends the torch of a refinery of the Maw.
void RS_mawTorchFree(OBJmawBase *base)
{
    if (base->kind == MAW_REFINERY) {
        PDLManager::RS_remove(base->torch_effect);
        base->torch_effect = -1;
    }
}

OBJmawBaseAI *OBJmawBaseAI::RS_create(int type)
{
    return new OBJmawBaseAI(type);
}

// A building of the Maw gets a message. Only explosions and ion weapons do damage; other hits just show and count for the player.
int OBJmawBaseAI::RS_handleMessage(Message *message)
{
    if (message->type != MESSAGE_EXPLOSION && message->type != MESSAGE_ION_HIT) {
        int player = RS_playerIndexFromHandle(&ai_shared, message->sender_handle);
        if (player >= 0)
            RS_statsAddHit(&level_stats, player);
        RS_showHit(message);
        return -1;
    }
    return RS_takeHit(message, 0);
}

void OBJmawTrainEngine::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

void OBJmawTrainEngine::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_mawtrainHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_mawtrainDestroyed(OBJmawTrainEngine *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_mawtrainXplo");
    RS_eventPlayFromHitAtObject(object, message, "maw_train_xplo");
    return 1;
}

}

OBJmawTrainEngineAI *OBJmawTrainEngineAI::RS_create(int type)
{
    return new OBJmawTrainEngineAI(type);
}

// Sets up a part of the train of the Maw from the level data. The name of its model tells whether it is the engine.
void OBJmawTrainEngineAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    object_flags |= OBJECT_FLAT_ON_RADAR;
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_modelInstanceUpdatePose(model_handle);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    is_engine = RS_stringCompareNoCase(l3d_obj->RS_getCommon()->vrml, "fltMawTrainengine") == 0;
}

// Only updates its AI. The ship's own version does nothing.
void OBJmawTrainEngineAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

void WPNmawGunSphere::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSalvoSetSettings(&laser, &maw_gun_sphere_laser_params, &maw_gun_sphere_shot_params, &maw_gun_sphere_aim_limit);
}

// Releases what a gun of the Maw in the form of a ball has: its sound, its weapon and what all turrets have.
void OBJmawGunSphere::RS_delete()
{
    RS_eventTurnOffAtObject(*this, "maw_sphere_motor");
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJmawGunSphere::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_mawgunsphereHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_mawgunsphereDestroyed(OBJmawGunSphere *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_mawgunsphereXplo");
    RS_eventPlayFromHitAtObject(object, message, "maw_sphere_xplo");
    return 1;
}

}

void OBJmawGunSphere::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "maw_sphere_shot");
}

void OBJmawGunSphere::RS_update()
{
    RS_weaponsUpdate(*this);
}

// Removes a gun of the Maw in the form of a ball that the computer controls. The first part is OBJmawGunSphere::RS_delete once more.
void OBJmawGunSphereAI::RS_delete()
{
    RS_eventTurnOffAtObject(*this, "maw_sphere_motor");
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// What a gun in the form of a ball has without its AI.
static inline void RS_setUpSphere(OBJmawGunSphere *sphere)
{
    sphere->node_names = &maw_gun_sphere_parts;
    sphere->RS_initWeapon(sphere);
    sphere->RS_init(4, 5, 0);
    sphere->has_pitch_from_zero = 1;
    RS_eventTurnOnAtObject(*sphere, "maw_sphere_motor");
}

// Sets up a gun of the Maw in the form of a ball from the level data.
void OBJmawGunSphereAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpSphere(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, 3);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJmawGunSphereAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

void WPNmawGunTower::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    RS_laserSalvoSetSettings(&laser, &maw_gun_tower_laser_params, &maw_gun_tower_shot_params, &maw_gun_tower_aim_limit);
}

void OBJmawGunTower::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJmawGunTower::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJmawGunTower::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_mawguntowerHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_mawguntowerDestroyed_7F260C10(OBJmawGunTower *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_mawguntowerXplo");
    RS_eventPlayFromHitAtObject(object, message, "maw_turret_xplo");
    return 1;
}

}

void OBJmawGunTower::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "maw_turret_shot");
}

// Shows a gun tower of the Maw destroyed: with one of two destroyed models, by chance. Returns whether there is one.
int OBJmawGunTower::RS_setDestroyedModel(const char *)
{
    char model_name[80];
    const char *model = RS_modelInstanceGetName(model_handle);

    sprintf(model_name, "%s%s", model, RS_randIntMax(100) > 50 ? "DSTROYD" : "DSTROYD02");
    return OBJturret::RS_setDestroyedModel(model_name);
}

void OBJmawGunTowerAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

void OBJmawGunTowerAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}
