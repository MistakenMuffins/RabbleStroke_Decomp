// The classes OBJdsDeflectorTower, OBJdsExhaust and OBJdsExhaustAI.

class type_info;
#pragma implementation "OBJdsDeflectorTower"
#pragma implementation "OBJdsExhaust"
#pragma implementation "OBJdsExhaustAI"

#include "audio/events.h"
#include "characters/character.h"
#include "common.h"
#include "effects/impact.h"
#include "globals.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "scripts/script.h"
#include "weapons/rocket.h"

extern const Color deflector_near_light_color; // the colors of the two lights
extern const Color deflector_far_light_color;

// The deflector tower of the Death Star is destroyed: two lights beside it, one twice as far as the other, and the effects of the explosion.
int OBJdsDeflectorTower::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    Vec3 place;
    place.RS_setAlong(transform.position, transform.rotation[1], 60.0f);
    LightEffect light(&place, 250.0f, &deflector_near_light_color, 1.0f, 0.3f);
    RS_lightEffectStart(&light);
    place.RS_addScaled(transform.rotation[1], 120.0f);
    light.RS_setTwoColors(&deflector_far_light_color, 0);
    light.RS_setRadius(250.0f);
    RS_lightEffectStart(&light);

    RS_eventPlayFromHitAtObject(this, message, "VFX_dsdeflectorXplo");
    RS_eventPlayFromHitAtObject(this, message, "deathstar_deflector_xplo");
    RS_eventPlayAtObject(*this, "deathstar_deflector_debris_impact");
    return 1;
}

// Updates the exhaust port of the Death Star for one frame. It pulls in the proton torpedoes that come near it: they turn to it, go down when they are above
// it, and when they are deep enough, its flag in the level is set.
void OBJdsExhaustAI::RS_update()
{
    int handles[EXHAUST_TORPEDO_COUNT];
    Vec3 way;
    int types[2] = { GRP_ROCKETS, OBJECT_TYPE_COUNT };
    int i;
    WObject *torpedo;
    float distance;
    const Transform &port = transform;

    for (i = 0; i < EXHAUST_TORPEDO_COUNT; i++) {
        if (caught_handles[i] == NO_HANDLE)
            continue;
        torpedo = RS_handleResolve(caught_handles[i]);
        if (!torpedo) {
            RS_exhaustRemoveCaughtTorpedo(this, caught_handles[i]);
            continue;
        }

        turned[i] += frame_seconds * 20.0f;
        if (turned[i] > 1.0f)
            turned[i] = 1.0f;

        Transform &place = torpedo->RS_changeTransform();
        way.RS_setDifference(port.position, torpedo->transform.position);
        way.u.values[1] = 0.0f;
        distance = RS_vec3Normalize(&way);
        place.rotation[2].u.values[0] = (place.rotation[2].u.values[0] * (1.0f - turned[i]) + way.u.values[0] * turned[i]) * 0.5f;
        place.rotation[2].u.values[1] = (place.rotation[2].u.values[1] * (1.0f - turned[i]) + way.u.values[1] * turned[i]) * 0.5f;
        place.rotation[2].u.values[2] = (place.rotation[2].u.values[2] * (1.0f - turned[i]) + way.u.values[2] * turned[i]) * 0.5f;
        if (distance < 7.0f) { // it is above the port
            place.rotation[2].u.values[0] *= distance * 0.1f;
            place.rotation[2].u.values[2] *= distance * 0.1f;
            place.rotation[2].u.values[1] = distance * 0.1f - 1.0f;
        }
        RS_transformStraighten(&place);

        if (port.position.u.values[1] - place.position.u.values[1] > 100.0f) {
            int flag = RS_getFlagNumber(((L3DdeathStarExhaust *)l3d_obj)->hit_flag);
            if (flag > 0)
                level_script_flags.words[flag >> 5 & 3] |= 1 << (flag & 31);
            RS_onTorpedoHit();
            RS_objectRemoveByHandle(caught_handles[i]);
            RS_exhaustRemoveCaughtTorpedo(this, caught_handles[i]);
            RS_exhaustRemoveNearTorpedo(this, caught_handles[i]);
        } else {
            torpedo->transform.velocity.RS_setScaled(torpedo->transform.rotation[2], place.speed);
            torpedo->transform.position.RS_addScaled(torpedo->transform.velocity, frame_seconds);
            torpedo->RS_applyTransform();
        }
    }

    for (i = 0; i < EXHAUST_TORPEDO_COUNT; i++) {
        if (near_handles[i] == NO_HANDLE)
            continue;
        torpedo = RS_handleResolve(near_handles[i]);
        if (!torpedo) {
            RS_exhaustRemoveNearTorpedo(this, near_handles[i]);
            RS_onTorpedoMissed(&last_places[i]);
        } else {
            last_places[i] = torpedo->transform.position;
        }
    }

    int count = RS_objectFindNearestOfTypes(handles, EXHAUST_TORPEDO_COUNT, &port, types);
    if (count > 0) {
        for (i = 0; i < count; i++) {
            torpedo = RS_handleResolve(handles[i]);
            if (!torpedo)
                continue;
            WPNprotonTorpedoEx *rocket = dynamic_cast<WPNprotonTorpedoEx *>(torpedo);
            if (!rocket)
                continue;
            way.RS_setDifference(port.position, rocket->transform.position);
            distance = RS_vec3Normalize(&way);
            if (distance > near_distance) {
                RS_exhaustRemoveNearTorpedo(this, handles[i]);
            } else {
                RS_exhaustAddNearTorpedo(this, handles[i]);
                if (!(distance > catch_distance) && !RS_exhaustAddCaughtTorpedo(this, handles[i]))
                    rocket->RS_setStopped(1);
            }
        }
    }
    OBJsimple::RS_update();
}

OBJdsDeflectorTower *OBJdsDeflectorTower::RS_create(int type)
{
    return new OBJdsDeflectorTower(type);
}

// Sets up a deflector tower on the Death Star.
void OBJdsDeflectorTower::RS_init(L3Dobject *l3d_obj)
{
    OBJsimpleAI::RS_init(l3d_obj);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
}

// Something hits the deflector tower of the Death Star. While it stands it is an object that can be destroyed.
int OBJdsDeflectorTower::RS_handleMessage(Message *message)
{
    int health = RS_takeHit(message, 0);

    if (health == 0 && !RS_objectHasType(this, GRP_DESTRUCTIBLE))
        RS_objectAddType(this, GRP_DESTRUCTIBLE);
    return health;
}

void OBJdsDeflectorTower::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_dsdeflectorHit");
    RS_hitPlaySound(message);
}

void OBJdsExhaust::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_dsexhaustHit");
    RS_hitPlaySound(message);
}

int OBJdsExhaust::RS_destroyed(Message *message)
{
    RS_simpleObjectRemoveShadow(this);
    RS_eventPlayFromHitAtObject(this, message, "VFX_dsexhaustXplo");
    return 1;
}

OBJdsExhaustAI *OBJdsExhaustAI::RS_create(int type)
{
    return new OBJdsExhaustAI(type);
}

// Sets up the exhaust port of the Death Star: no proton torpedo is near it yet.
void OBJdsExhaustAI::RS_init(L3Dobject *l3d_obj)
{
    RS_simpleObjectInit(this, l3d_obj);
    for (int i = 0; i < EXHAUST_TORPEDO_COUNT; i++) {
        near_handles[i] = NO_HANDLE;
        caught_handles[i] = NO_HANDLE;
    }
    catch_distance = 25.0f;
    unk_22c = 13.0f;
    near_distance = 100.0f;
    RS_objectAddType(this, GRP_AIMING_AID_TEAM_1);
}

// Which of its points to aim at, or -1; line may be 0.
int OBJdsExhaustAI::RS_chooseAimPoint(const Vec3 *, const Vec3 *)
{
    return 0;
}

// Gives the place in the exhaust port that a weapon aims at: above it.
int OBJdsExhaustAI::RS_getAimPoint(int point, Vec3 *result)
{
    result->RS_setAlong(transform.position, transform.rotation[1], 10.0f);
    return 1;
}

// Remembers a proton torpedo that is near the exhaust port, unless there are too many. Returns whether it was there already.
int RS_exhaustAddNearTorpedo(OBJdsExhaustAI *exhaust, int handle)
{
    int i;
    int free_index;

    for (i = 0, free_index = -1; i < EXHAUST_TORPEDO_COUNT; i++) {
        if (exhaust->near_handles[i] == handle)
            return 1;
        if (free_index < 0 && exhaust->near_handles[i] == NO_HANDLE)
            free_index = i;
    }
    if (free_index >= 0)
        exhaust->near_handles[free_index] = handle;
    return 0;
}

// Forgets a proton torpedo that was near the exhaust port. Returns whether it was there.
int RS_exhaustRemoveNearTorpedo(OBJdsExhaustAI *exhaust, int handle)
{
    for (int i = 0; i < EXHAUST_TORPEDO_COUNT; i++) {
        if (exhaust->near_handles[i] == handle) {
            exhaust->near_handles[i] = NO_HANDLE;
            return 1;
        }
    }
    return 0;
}

// The exhaust port pulls in a proton torpedo from now on, unless there are too many. Returns whether it did already.
int RS_exhaustAddCaughtTorpedo(OBJdsExhaustAI *exhaust, int handle)
{
    int i;
    int free_index;

    for (i = 0, free_index = -1; i < EXHAUST_TORPEDO_COUNT; i++) {
        if (exhaust->caught_handles[i] == handle)
            return 1;
        if (free_index < 0 && exhaust->caught_handles[i] == NO_HANDLE)
            free_index = i;
    }
    if (free_index >= 0) {
        exhaust->caught_handles[free_index] = handle;
        exhaust->turned[free_index] = 0.0f;
    }
    return 0;
}

// The exhaust port does not pull in a proton torpedo any more. Returns whether it did.
int RS_exhaustRemoveCaughtTorpedo(OBJdsExhaustAI *exhaust, int handle)
{
    for (int i = 0; i < EXHAUST_TORPEDO_COUNT; i++) {
        if (exhaust->caught_handles[i] == handle) {
            exhaust->caught_handles[i] = NO_HANDLE;
            return 1;
        }
    }
    return 0;
}

void OBJdsExhaustAI::RS_onTorpedoHit()
{
}

// Does nothing. It is called when a missile has missed the exhaust port of the Death Star and exploded there.
void OBJdsExhaustAI::RS_onTorpedoMissed(Vec3 *)
{
}
