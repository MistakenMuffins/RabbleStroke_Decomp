// The classes WPNimperialSubmarine, OBJimperialSubmarine and OBJimperialSubmarineAI.

class type_info;
#pragma implementation "WPNimperialSubmarine"
#pragma implementation "OBJimperialSubmarine"
#pragma implementation "OBJimperialSubmarineAI"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "globals.h"
#include "landscape/water.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "objects/object.h"
#include "vehicles/submarine_wake.h"

extern const RocketShotParams submarine_rocket_shot_params;
extern const RocketHomingParams submarine_rocket_homing_params;
extern const NodeNames submarine_node_names;

extern "C" {

void RS_submarineSetDiveState(OBJimperialSubmarineAI *submarine, int dive_state);

}

// The wakes at the two sides of the submarine of the Empire.
const FXPARAM_WaterWake submarine_wake_params = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, -20.0f), 20.0f, 0.1f}, lod: {{500.0f, 850.0f, 1200.0f}}, sizeOfPool: 96, useLocalOffset: 0,
    localOffset: VEC3(0.0f, 0.0f, 0.0f), alwaysUpright: 1, alwaysOnSurface: 1, surfaceOffset: 1.0f, maxUnderWaterDepth: 2.0f,
    maxAboveWater: 3.0f, loseIfAbove: 0, emitTime: 0.0f, emitTimeMinMul: 0, emitTimeMaxMul: 0, emitParticleMin: 0, emitParticleMax: 0,
    releasePerSecMin: 1.0f, releasePerSecMax: 1.0f, useSpeedRelease: 1, releaseSpeedMul: 0.75f, releaseClampMin: 5.0f, releaseClampMax: 30.0f,
    lifetime: 10.0f, lifetimeMinMul: 1, lifetimeMaxMul: 1, height: 0.5f, heightMinMul: 7, heightMaxMul: 12, useSpeedYScale: 0,
    yScaleSpeedMul: 0.0f, yScaleClampMin: 0.0f, yScaleClampMax: 0.0f, length: 1.0f, lengthMinMul: 10, lengthMaxMul: 10, useSpeedZScale: 0,
    zScaleSpeedMul: 0.0f, zScaleClampMin: 0.0f, zScaleClampMax: 0.0f, heightGrow: 0.2f, heightGrowMinMul: 50, heightGrowMaxMul: 80,
    lengthGrow: 0.0f, lengthGrowMinMul: 1, lengthGrowMaxMul: 1, frontLead: 0.3f, frontLeadMinMul: 1, frontLeadMaxMul: 1, xDisplace: 0.0f,
    xDisplaceMinMul: 1, xDisplaceMaxMul: 1, skew: 1.0f, skewMinMul: 5, skewMaxMul: 10, tiltStart: 0.0f, tiltStartMinMul: 0, tiltStartMaxMul: 0,
    tiltEnd: 90.0f, tiltEndMinMul: 1, tiltEndMaxMul: 1, tiltSpeed: 15.0f, tiltSpeedMinMul: 9, tiltSpeedMaxMul: 12, animSpeed: 20.0f,
    animSpeedMinMul: 1, animSpeedMaxMul: 1, alphaMin: 50, alphaMax: 80, alphaFade: 10.0f, alphaFadeMinMul: 8, alphaFadeMaxMul: 12,
    fadeOutWhenLifeBelow: 0.0f, additive: 0, scattering: 1, baseColor: {255, 255, 255, 255}, col_HUE_percentage: 0.0f,
    col_SAT_percentageMin: 0.0f, col_SAT_percentageMax: 0.0f, col_BRI_percentageMin: 0.0f, col_BRI_percentageMax: 0.0f,
};

// Whether a wake would be seen at this place of an object.
static inline int RS_isWakeSeen(const Transform *transform, const Transform *place, const FXPARAM_WaterWake *params)
{
    if (!RS_fxBoundsAreSeen(transform, &params->bsphere, params->lod.distances[2]))
        return 0;
    float water_height = RS_landscapeGetWaterHeight();
    Vec3 position;
    RS_transformPoint(transform, &position, &place->position);
    if (position.u.values[1] < water_height - params->maxUnderWaterDepth || position.u.values[1] > water_height + params->maxAboveWater)
        return 0;
    return 1;
}

// Updates the submarine of the Empire for one frame: the moving parts of its model, its missiles and the wakes at its two sides. There is only a wake
// while that place is seen and near the surface of the water.
void OBJimperialSubmarine::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_weaponsUpdate(*this);

    Transform place;
    RS_transformReset(&place);
    place.position.u.values[1] = -0.91f;
    place.position.u.values[2] = -11.3f;
    for (int i = 0; i < 2; i++) {
        if (i == 0)
            place.position.u.values[0] = 3.67f;
        else
            place.position.u.values[0] = -3.67f;

        if (wake_handles[i] == NO_HANDLE || !PDLManager::RS_getPtrById(wake_handles[i])) {
            if (RS_isWakeSeen(&transform, &place, &submarine_wake_params))
                wake_handles[i] = RS_fxSpawnWaterWake(WObject::handle, &place, -1, &submarine_wake_params);
        } else if (!RS_isWakeSeen(&transform, &place, &submarine_wake_params)) {
            PDLManager::RS_remove(wake_handles[i]);
            wake_handles[i] = NO_HANDLE;
        }
    }
}

// Updates a computer-controlled submarine of the Empire for one frame: the submarine itself and its AI. While it is up, its missile launcher comes
// out, and it fires.
void OBJimperialSubmarineAI::RS_update()
{
    AIMOVE &move = *this;

    OBJimperialSubmarine::RS_update();
    RS_aiUpdate(frame_seconds);
    float lean = RS_aiMoveGetPathLean(&move);
    RS_simaSetPart(*this, 7, lean * 1.57f);

    switch (launcher_state) {
    case LAUNCHER_CLOSED:
        if (dive_state == SUBMARINE_SURFACED) {
            launcher_state = LAUNCHER_OPENING;
            unk_254 = 0.0f;
        }
        break;
    case LAUNCHER_OPENING:
        launcher_position += frame_seconds * 2.0f;
        if (launcher_position >= 1.0f) {
            launcher_state = LAUNCHER_OPEN;
            unk_254 = 0.0f;
            launcher_position = 1.0f;
            weapon.wait_time = 0.1f;
        }
        break;
    case LAUNCHER_CLOSING:
        launcher_position -= frame_seconds * 2.0f;
        if (launcher_position <= 0.0f) {
            launcher_state = LAUNCHER_CLOSED;
            unk_254 = 0.0f;
            launcher_position = 0.0f;
        }
        break;
    case LAUNCHER_OPEN:
        if (dive_state != SUBMARINE_SURFACED) {
            launcher_state = LAUNCHER_CLOSING;
            unk_254 = 0.0f;
            weapon.wait_time = 1000000.0f;
        }
        break;
    }

    // It comes out, turns once around itself and then lies down.
    SIMAhandler &parts = *this;
    RS_simaSetPart(parts, 8, launcher_position);
    RS_simaSetPart(parts, 5, launcher_position * 3.14159274f * 2.0f);
    RS_simaSetPart(parts, 6, RS_clamp((launcher_position - 0.5f) * 3.14159274f, 0.0f, 1.57079637f));
}

// Moves the submarine of the Empire up and down for one frame: it dives, stays under water, rises and stays up for a while. The level data says for how
// long. Returns its height.
float OBJimperialSubmarineAI::RS_getFlockLeaderHeight()
{
    float water_height = RS_landscapeGetWaterHeight();
    const L3Dsubmarine *l3d_submarine = (const L3Dsubmarine *)l3d_obj;

    switch (dive_state) {
    case SUBMARINE_DIVING:
        if (height >= water_height - 20.0f) {
            height -= frame_seconds * 5.0f;
        } else {
            RS_submarineSetDiveState(this, SUBMARINE_SUBMERGED);
            dive_time = l3d_submarine->submerged_time + RS_randFloatMax(l3d_submarine->extra_submerged_time);
        }
        break;
    case SUBMARINE_SUBMERGED:
        dive_time -= frame_seconds;
        if (dive_time < 0.0f)
            RS_submarineSetDiveState(this, SUBMARINE_RISING);
        break;
    case SUBMARINE_RISING:
        if (height <= water_height + 0.6f) {
            height += frame_seconds * 5.0f;
        } else {
            RS_submarineSetDiveState(this, SUBMARINE_SURFACED);
            dive_time = l3d_submarine->surfaced_time + RS_randFloatMax(l3d_submarine->extra_surfaced_time);
        }
        break;
    case SUBMARINE_SURFACED:
        dive_time -= frame_seconds;
        if (dive_time < 0.0f)
            RS_submarineSetDiveState(this, SUBMARINE_DIVING);
        break;
    }
    return height;
}

OBJimperialSubmarineAI::OBJimperialSubmarineAI(int type) : OBJimperialSubmarine(type), AIMOVE(this)
{
}

// Sets up the missiles of the submarine of the Empire: they fly in spirals.
void WPNimperialSubmarine::RS_initWeapon(R3Object *owner)
{
    WPNCtrlRocket &rocket = this->rocket;

    RS_weaponsSetOwner(this, owner);
    rocket.RS_setKind(&submarine_rocket_shot_params, &submarine_rocket_homing_params);
    rocket.RS_setMuzzleNode(2);
    if (rocket.homing.turn_speed > 0.0f)
        rocket.is_unguided = 0;
    rocket.flight_pattern = 2;
}

WPNCtrlBase *WPNimperialSubmarine::RS_getWeapon(int index)
{
    return &rocket;
}

unsigned int WPNimperialSubmarine::RS_getWeaponCount()
{
    return 1;
}

OBJimperialSubmarine *OBJimperialSubmarine::RS_create(int type)
{
    return new OBJimperialSubmarine(type);
}

void OBJimperialSubmarine::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the submarine of the Empire.
void OBJimperialSubmarine::RS_init()
{
    OBJcraft::RS_init();
    node_names = &submarine_node_names;
    RS_initWeapon(this);
    RS_setSoundOn(1);
    wake_handles[1] = -1;
    wake_handles[0] = -1;
}

// Releases what the submarine of the Empire has: its sound, its missiles and what all ships have.
void OBJimperialSubmarine::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// Starts an object's own effect for being hit, then does the shared part (RS_hitPlaySound).
void OBJimperialSubmarine::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_imperialsubmarineHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_imperialsubmarineDestroyed(OBJimperialSubmarine *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_imperialsubmarineXplo");
    RS_eventPlayFromHitAtObject(object, message, "imperial_sub_xplo");
    return 1;
}

}

void OBJimperialSubmarine::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "imperial_sub_missile");
}

extern "C" {

void RS_imperialSubSetEngineEffect(OBJimperialSubmarine *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "imperial_sub_engine");
    else
        RS_eventTurnOffAtObject(*object, "imperial_sub_engine");
}

}

OBJimperialSubmarineAI *OBJimperialSubmarineAI::RS_create(int type)
{
    return new OBJimperialSubmarineAI(type);
}

// Sets up a computer-controlled submarine of the Empire: the ship itself, its AI and its weapon. It starts at the height of the water and
// dives first.
void OBJimperialSubmarineAI::RS_initFromLevel(void *unk_record)
{
    RS_init();
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    AIfire *weapon = &this->weapon;
    weapon->RS_set(this, 2, unk_record, 0);
    weapon->wait_time = 100000.0f; // it does not fire by itself
    RS_addWeapon(weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    height = RS_landscapeGetWaterHeight();
    dive_state = SUBMARINE_DIVING;
    launcher_state = LAUNCHER_CLOSED;
    dive_time = 0.0f;
    launcher_position = 0.0f;
    unk_254 = 0.0f;
}

int OBJimperialSubmarineAI::RS_getRoamingFlags()
{
    return ROAMING_FLOCK_HEIGHT;
}

// The members of its flock keep to its own height.
float OBJimperialSubmarineAI::RS_getFlockMemberHeight()
{
    return height;
}

extern "C" {

// Makes the submarine of the Empire dive, rise or wait, and with it all others of its flock.
void RS_submarineSetDiveState(OBJimperialSubmarineAI *submarine, int dive_state)
{
    submarine->dive_state = dive_state;
    if (submarine->free_roaming && submarine->free_roaming->flock) {
        OBJflock *flock = submarine->free_roaming->flock;
        int count = flock->member_count;
        AIMOVE **members = flock->members;
        for (int i = 0; i < count; i++) {
            AIMOVE *member = members[i];
            if (member)
                ((OBJimperialSubmarineAI *)member->object)->dive_state = dive_state;
        }
    }
}

}

AIMOVE *OBJimperialSubmarineAI::RS_getMove()
{
    return this;
}
