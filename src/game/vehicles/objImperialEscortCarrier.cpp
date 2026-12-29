// The classes OBJimperialEscortCarrier, OBJimperialEscortCarrierAI, WPNimpEscortCarrierFrontGun, OBJimpEscortCarrierFrontGun, OBJimpEscortCarrierFrontGunAI and
// more.

class type_info;
#pragma implementation "OBJimperialEscortCarrier"
#pragma implementation "OBJimperialEscortCarrierAI"
#pragma implementation "WPNimpEscortCarrierFrontGun"
#pragma implementation "OBJimpEscortCarrierFrontGun"
#pragma implementation "OBJimpEscortCarrierFrontGunAI"
#pragma implementation "WPNimpEscortCarrierCenterGun"
#pragma implementation "OBJimpEscortCarrierCenterGun"
#pragma implementation "OBJimpEscortCarrierCenterGunAI"
#pragma implementation "WPNimpEscortCarrierMainGun"
#pragma implementation "OBJimpEscortCarrierMainGun"
#pragma implementation "OBJimpEscortCarrierMainGunAI"

#include "asteroids/asteroid_field.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/craft_damage.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "vehicles/escort_carrier_guns.h"

extern const NodeNames escort_carrier_node_names;
extern const CraftDamageSettings escort_carrier_damage_settings;
extern const EngineGlows escort_carrier_engine_glows;
extern const LaserParams escort_carrier_front_gun_laser_params;
extern const SalvoShotParams escort_carrier_front_gun_shot_params;
extern const float escort_carrier_front_gun_aim_limit;
extern const NodeNames escort_carrier_front_gun_node_names;
extern const LaserParams escort_carrier_center_gun_laser_params;
extern const SalvoShotParams escort_carrier_center_gun_shot_params;
extern const float escort_carrier_center_gun_aim_limit;
extern const NodeNames escort_carrier_center_gun_node_names;
extern const LaserParams escort_carrier_main_gun_laser_params;
extern const SalvoShotParams escort_carrier_main_gun_shot_params;
extern const float escort_carrier_main_gun_aim_limit;
extern const NodeNames escort_carrier_main_gun_node_names;

// Sets up a computer-controlled escort carrier: the ship itself, its AI and its weapon, and its six guns.
void OBJimperialEscortCarrierAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    L3DescortCarrier *l3d_carrier = static_cast<L3DescortCarrier *>(l3d_obj);

    RS_init();
    RS_aiInit(l3d_carrier, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, l3d_carrier, 0);
    RS_addWeapon(&weapon);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    RS_modelInstanceUpdatePose(model_handle);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    for (unsigned int i = 0; i < 2; i++) {
        tracked_asteroids[i].asteroid = 0;
        tracked_asteroids[i].tracker = -1;
    }
    asteroid_time = 0.0f;

    // The level data for them: what the ship's own names, or the usual one.
    L3Dobject *l3d_gun;

    l3d_gun = RS_l3dFromHandle(l3d_carrier->gun);
    if (!l3d_gun)
        l3d_gun = level_data.table->class_defaults[L3D_CLASS_GUN_241];
    gun_handles[0] = RS_createFrontGun(priority, l3d_gun);
    gun_handles[1] = RS_createFrontGun(priority, l3d_gun);

    l3d_gun = RS_l3dFromHandle(l3d_carrier->gun);
    if (!l3d_gun)
        l3d_gun = level_data.table->class_defaults[L3D_CLASS_GUN_241];
    gun_handles[2] = RS_createCenterGun(priority, l3d_gun);
    gun_handles[3] = RS_createCenterGun(priority, l3d_gun);

    l3d_gun = RS_l3dFromHandle(l3d_carrier->gun);
    if (!l3d_gun)
        l3d_gun = level_data.table->class_defaults[L3D_CLASS_GUN_241];
    gun_handles[4] = RS_createMainGun(priority, l3d_gun);
    gun_handles[5] = RS_createMainGun(priority, l3d_gun);
}

static inline OBJasteroidTracker *RS_createTracker(int priority)
{
    return new OBJasteroidTracker(priority);
}

// Updates a computer-controlled escort carrier for one frame: its engines, the effects of its damage, its AI and where its guns are. Twice per second
// it looks for large asteroids in front of it, and lets its two main guns shoot at them.
void OBJimperialEscortCarrierAI::RS_update()
{
    WObject::RS_update();
    RS_updateEngine(frame_seconds);
    RS_fxCraftDamageUpdate(*this, frame_seconds);
    if (!RS_csServicesIsPlaying(&current_game->cutscenes))
        RS_aiUpdate(frame_seconds);
    RS_objectsMoveToNodes(gun_handles, model_handle, &transform, escort_carrier_gun_nodes, 6);

    asteroid_time -= frame_seconds;
    if (asteroid_time > 0.0f)
        return;
    asteroid_time = 0.5f;

    unsigned short found[10];
    unsigned int found_count = RS_asteroidsFindNearLine(&transform.position, &transform.rotation[2], 1000.0f, 10, 100.0f, found);

    for (unsigned int i = 0; i < 2; i++) {
        // An asteroid that it doesn't find any more loses its tracker.
        if (tracked_asteroids[i].tracker != -1) {
            if (!RS_handleToObject(tracked_asteroids[i].tracker))
                tracked_asteroids[i].tracker = -1;
            if (tracked_asteroids[i].tracker != -1) {
                unsigned int j;
                for (j = 0; j < found_count; j++) {
                    if (found[j] == tracked_asteroids[i].asteroid)
                        break;
                }
                if (j >= found_count) {
                    RS_objectRemoveByHandle(tracked_asteroids[i].tracker);
                    tracked_asteroids[i].tracker = -1;
                }
            }
        }

        R3Object *gun;
        if (gun_handles[i + 4] == -1 || !(gun = RS_handleToObject(gun_handles[i + 4]))) {
            gun_handles[i + 4] = -1;
            continue;
        }
        if (tracked_asteroids[i].tracker == -1 && found_count) {
            OBJasteroidTracker *tracker = RS_createTracker(priority);

            tracker->RS_setAsteroid(found_count > i ? found[i] : found[0]);
            tracked_asteroids[i].tracker = tracker->WObject::handle;
            tracked_asteroids[i].asteroid = tracker->asteroid;

            AIturret *turret = dynamic_cast<AIturret *>(gun);
            if (turret) {
                AIfire *weapon = turret->RS_getMainWeapon();
                if (weapon) {
                    RS_targetFinderClear(weapon);
                    RS_targetFinderAddObject(weapon, tracker->WObject::handle);
                }
            }
        }
    }
}

OBJimpEscortCarrierFrontGunAI::OBJimpEscortCarrierFrontGunAI(int type) : OBJimpEscortCarrierFrontGun(type), AIturret(this)
{
}

int OBJimpEscortCarrierFrontGunAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJimpEscortCarrierCenterGunAI::OBJimpEscortCarrierCenterGunAI(int type) : OBJimpEscortCarrierCenterGun(type), AIturret(this)
{
}

int OBJimpEscortCarrierCenterGunAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJimpEscortCarrierMainGunAI::OBJimpEscortCarrierMainGunAI(int type) : OBJimpEscortCarrierMainGun(type), AIturret(this)
{
}

int OBJimpEscortCarrierMainGunAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

void OBJimperialEscortCarrier::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up an Imperial escort carrier. Its guns are made later.
void OBJimperialEscortCarrier::RS_init()
{
    OBJcraft::RS_init();
    node_names = &escort_carrier_node_names;
    for (unsigned int i = 0; i < 6; i++)
        gun_handles[i] = NO_HANDLE;
    RS_objectAddDrawFlags(this, 0, DRAW_ENGINES);
    RS_setSoundOn(1);
}

// Removes what belongs to an Imperial escort carrier: its guns, and what all ships have.
void OBJimperialEscortCarrier::RS_free()
{
    for (unsigned int i = 0; i < 6; i++) {
        if (gun_handles[i] != NO_HANDLE) {
            RS_objectRemoveByHandle(gun_handles[i]);
            gun_handles[i] = NO_HANDLE;
        }
    }
    RS_setSoundOn(0);
    OBJcraft::RS_free();
}

// Updates the escort carrier of the Empire for one frame: its engines and the effects of its damage.
void RS_escortCarrierUpdateB(OBJimperialEscortCarrier *carrier)
{
    carrier->WObject::RS_update();
    carrier->RS_updateEngine(frame_seconds);
    RS_fxCraftDamageUpdate(*carrier, frame_seconds);
}

extern "C" {

int RS_imperialescortcarrierDestroyed(OBJimperialEscortCarrier *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_imperialescortcarrierXplo");
    RS_eventPlayFromHitAtObject(object, message, "imperial_escort_xplo");
    return 1;
}

void RS_imperialEscortSetEngineEffect(OBJimperialEscortCarrier *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "imperial_escort_engine");
    else
        RS_eventTurnOffAtObject(*object, "imperial_escort_engine");
}

}

void OBJimperialEscortCarrier::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "imperial_escort_laser");
}

extern "C" {

// The settings for the damage effects of the escort carrier.
const CraftDamageSettings *RS_fxcdEscortCarrierParams(OBJimperialEscortCarrier *carrier)
{
    return &escort_carrier_damage_settings;
}

}

const EngineGlows *OBJimperialEscortCarrier::RS_getEngineGlows()
{
    return &escort_carrier_engine_glows;
}

OBJimperialEscortCarrierAI *OBJimperialEscortCarrierAI::RS_create(int type)
{
    return new OBJimperialEscortCarrierAI(type);
}

// Gives the place where the escort carrier lets something out: one of eight nodes of its model, or the sixth one for place 0.
void OBJimperialEscortCarrierAI::RS_getTransform(Transform *result, int place)
{
    int node;

    switch (place) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        node = place - 1;
        break;
    default:
        RS_debugPrint("escort carrier unknown generator location!\n");
    case 0:
        node = 5;
        break;
    }
    RS_modelGetNodeTransform(result, model_handle, &transform, node);
}

// It moves itself.
AIMOVE *OBJimperialEscortCarrierAI::RS_getMove()
{
    return this;
}

AIfire *OBJimperialEscortCarrierAI::RS_getMainWeapon()
{
    return &weapon;
}

float OBJimperialEscortCarrierAI::RS_getHitSpin()
{
    return 0.0f;
}

void WPNimpEscortCarrierFrontGun::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &escort_carrier_front_gun_laser_params, &escort_carrier_front_gun_shot_params,
                             &escort_carrier_front_gun_aim_limit);
    laser.weapon_type = WEAPON_ID_BIG_LASER;
}

void OBJimpEscortCarrierFrontGun::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJimpEscortCarrierFrontGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "imperial_escort_laser");
}

void OBJimpEscortCarrierFrontGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

static inline void RS_setUpFrontGun(OBJimpEscortCarrierFrontGun *gun)
{
    gun->node_names = &escort_carrier_front_gun_node_names;
    gun->RS_initWeapon(gun);
    gun->RS_init(1, 2, 0);
    gun->min_turn = -1.5707964f; // -90 degrees
    gun->max_turn = 1.5707964f;
    gun->min_pitch = 0.0f;
    gun->max_pitch = 1.4835298f; // 85 degrees
    gun->has_turn_from_zero = 0;
}

// Sets up a small gun at the front of an escort carrier: its laser, the limits of its angles, its AI and its model.
void OBJimpEscortCarrierFrontGunAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpFrontGun(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectSetModelByName(this, "fltImpEscortCarrierSmallGunFront", 0, 0);
    RS_turretSetNodes(*this, 0, -1);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJimpEscortCarrierFrontGunAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

void WPNimpEscortCarrierCenterGun::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &escort_carrier_center_gun_laser_params, &escort_carrier_center_gun_shot_params,
                             &escort_carrier_center_gun_aim_limit);
    laser.weapon_type = WEAPON_ID_BIG_LASER;
}

void OBJimpEscortCarrierCenterGun::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJimpEscortCarrierCenterGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "imperial_escort_laser");
}

void OBJimpEscortCarrierCenterGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

static inline void RS_setUpCenterGun(OBJimpEscortCarrierCenterGun *gun)
{
    gun->node_names = &escort_carrier_center_gun_node_names;
    gun->RS_initWeapon(gun);
    gun->RS_init(2, 3, 0);
    gun->min_pitch = 0.0f;
    gun->max_pitch = 1.4835298f; // 85 degrees
}

// Sets up a small gun in the middle of an escort carrier: its laser, the limits of its angles, its AI and its model.
void OBJimpEscortCarrierCenterGunAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpCenterGun(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectSetModelByName(this, "fltImpEscortCarrierSmallGunMiddle", 0, 0);
    RS_turretSetNodes(*this, 0, 1);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJimpEscortCarrierCenterGunAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

void WPNimpEscortCarrierMainGun::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &escort_carrier_main_gun_laser_params, &escort_carrier_main_gun_shot_params, &escort_carrier_main_gun_aim_limit);
    laser.weapon_type = WEAPON_ID_TURRET;
}

void OBJimpEscortCarrierMainGun::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJimpEscortCarrierMainGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "imperial_escort_laser");
}

void OBJimpEscortCarrierMainGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

static inline void RS_setUpMainGun(OBJimpEscortCarrierMainGun *gun)
{
    gun->node_names = &escort_carrier_main_gun_node_names;
    gun->RS_initWeapon(gun);
    gun->RS_init(1, 2, 0);
    gun->min_pitch = 0.0f;
    gun->max_pitch = 1.3089969f; // 75 degrees
    gun->has_turn_from_zero = 0;
}

// Sets up one of the two big guns of an escort carrier: its laser, the limits of its angles, its AI and its model.
void OBJimpEscortCarrierMainGunAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpMainGun(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectSetModelByName(this, "fltImpEscortCarrierBigGun", 0, 0);
    RS_turretSetNodes(*this, 0, -1);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

void OBJimpEscortCarrierMainGunAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}
