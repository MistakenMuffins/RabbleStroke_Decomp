// The class WPNsonicMine.

class type_info;
#pragma implementation "WPNsonicMine"

#include "asteroids/asteroid_field.h"
#include "audio/audio.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx_events.h"
#include "globals.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "tiles/tile_map.h"
#include "weapons/rocket.h"

// The settings of the effects of a sonic mine. A sphere that is tall and thin at first, and flat in the end.
FXPARAM_Shocksphere sonic_mine_shocksphere = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    useObjectShape: 0, expandRetract: 0, atBSphereCenter: 0, alwaysUpright: 0, startShape: VEC3(1.0f, 40.0f, 1.0f),
    endShape: VEC3(1.5f, 0.1f, 1.5f), startSizeMin: 10.0f, startSizeMax: 10.0f, endSizeMin: 10.0f, endSizeMax: 10.0f, timeMin: 0.8f,
    timeMax: 0.8f, timeAlphaFadeStart: 0.9f, timeIntoScale: 0.0f, attach2Object: 0, customTint: 1, tintIsRange: 0, alternateTexture: 1,
    tintA: {0, 229, 255, 176}, tintB: {0, 229, 255, 190}, spinMajorAxisOnly: 0, minSpinDeg: 0.0f, maxSpinDeg: 0.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

// The ring that grows from it.
FXPARAM_Shockwave3DO sonic_mine_shockwave = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 0.1f},
    startSizeMin: 4.0f, startSizeMax: 4.0f, endSizeMin: 800.0f, endSizeMax: 800.0f, startHeightMin: 10.0f, startHeightMax: 10.0f,
    endHeightMin: 10.0f, endHeightMax: 10.0f, timeMin: 4.0f, timeMax: 4.0f, timeIntrPol: 1, timeAlphaFadeStart: 0.3f, attach2Object: 0,
    customTint: 1, tintIsRange: 0, tintA: {0, 233, 255, 200}, tintB: {0, 242, 255, 20}, minSpinDeg: 0.0f, maxSpinDeg: 0.0f,
    dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f),
};

FXPARAM_WaterSplash sonic_mine_water_splash = {
    pPrio: 0, pProtected: false, pAttached: false, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    bsphere: {VEC3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f},
    startSizeMin: 0.5f, startSizeMax: 0.5f, endSizeMin: 0.5f, endSizeMax: 0.5f, startHeightMin: 120.0f, startHeightMax: 120.0f,
    endHeightMin: 120.0f, endHeightMax: 120.0f, timeMin: 0.7f, timeMax: 0.7f, timeIntoScale: 0.2f, timeAlphaFadeStart: 0.2f, tintIsRange: 1,
    tintA: {0, 229, 255, 201}, tintB: {0, 233, 255, 115},
};

// Four glows, one after the other: three that fade away, and one that lasts longer.
FXPARAM_GLOW sonic_mine_glow_1 = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    sizeScale: 100.0f, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f), sizeSpeed: -800.0f, alphaSpeed: 0.0f, lifeTime: 0.24f, delay: 0.0f,
    customColor: false, color: {192, 247, 255, 255},
};

FXPARAM_GLOW sonic_mine_glow_2 = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    sizeScale: 140.0f, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f), sizeSpeed: -800.0f, alphaSpeed: 0.0f, lifeTime: 0.2f, delay: 0.0f,
    customColor: false, color: {192, 247, 255, 255},
};

FXPARAM_GLOW sonic_mine_glow_4 = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    sizeScale: 120.0f, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f), sizeSpeed: -900.0f, alphaSpeed: 0.0f, lifeTime: 0.25f, delay: 0.0f,
    customColor: false, color: {192, 247, 255, 255},
};

FXPARAM_GLOW sonic_mine_glow_3 = {
    pPrio: 0, pProtected: false, pAttached: true, pOffset: VEC3(0.0f, 0.0f, 0.0f), pLocName: 0,
    sizeScale: 10.0f, dirAndSpeed: VEC3(0.0f, 0.0f, 0.0f), sizeSpeed: 20.0f, alphaSpeed: 60.0f, lifeTime: 1.0f, delay: 0.0f,
    customColor: false, color: {192, 247, 255, 255},
};

// Moves a sonic mine on for one frame. It flies for a moment, stops, glows, bursts, and then its ring spreads until the mine goes away.
void WPNsonicMine::RS_update()
{
    Transform &transform = RS_changeTransform();

    if (state == SONIC_MINE_FLIES)
        RS_missileFlight(this);
    sphere.center = transform.position;
    sphere.radius = 0.5f;

    if (state_time >= 0.0f) {
        state_time -= frame_seconds;
        if (state_time <= 0.0f) {
            switch (state) {
            case SONIC_MINE_FLIES:
                state = SONIC_MINE_STOPS;
                state_time = 0.01f;
                RS_gameObjSetModel(this, 0);
                transform.velocity.RS_set(0.0f, 0.0f, 0.0f);
                transform.speed = 0.0f;
                // and goes on with the next one
            case SONIC_MINE_STOPS: {
                sonic_mine_glow_1.dirAndSpeed = transform.velocity;
                EffectPlace place(&transform);
                RS_fxSpawnGlow(0, &place, &sonic_mine_glow_1);
                state = SONIC_MINE_CHARGES;
                state_time = retrace_seconds * 1.5f;
                RS_audioDuck(1);
                break;
            }
            case SONIC_MINE_CHARGES: {
                sonic_mine_glow_2.dirAndSpeed = transform.velocity;
                {
                    EffectPlace place(&transform);
                    RS_fxSpawnGlow(0, &place, &sonic_mine_glow_2);
                }
                sonic_mine_shocksphere.dirAndSpeed = transform.velocity;
                {
                    EffectPlace place(this);
                    RS_fxSpawnShocksphere(this, &place, &sonic_mine_shocksphere);
                }
                // One splash to each side.
                sonic_mine_water_splash.dirAndSpeed = transform.velocity;
                {
                    EffectPlace place(&transform);
                    RS_fxSpawnWaterSplash(0, &place, &sonic_mine_water_splash);
                }
                transform.rotation[1].RS_setNegative(transform.rotation[1]);
                {
                    EffectPlace place(&transform);
                    RS_fxSpawnWaterSplash(0, &place, &sonic_mine_water_splash);
                }
                state_time = sonic_mine_shocksphere.timeMin - retrace_seconds * 5.0f;
                state = SONIC_MINE_BURSTS;
                sonic_mine_glow_3.dirAndSpeed = transform.velocity;
                {
                    EffectPlace place(&transform);
                    RS_fxSpawnGlow(0, &place, &sonic_mine_glow_3);
                }
                break;
            }
            case SONIC_MINE_BURSTS: {
                sonic_mine_glow_4.dirAndSpeed = transform.velocity;
                {
                    EffectPlace place(&transform);
                    RS_fxSpawnGlow(0, &place, &sonic_mine_glow_4);
                }
                sonic_mine_shockwave.dirAndSpeed = transform.velocity;
                {
                    EffectPlace place(this);
                    RS_fxSpawnShockwave3DO(this, &place, &sonic_mine_shockwave);
                }
                state = SONIC_MINE_SPREADS;
                RS_startShell(sonic_mine_shockwave.startSizeMin, sonic_mine_shockwave.endSizeMin, sonic_mine_shockwave.timeMin, sonic_mine_shockwave.startHeightMin);
                if (is_from_jedi_starfighter)
                    RS_eventPlayAtPlace(&sound_place, "player_jsf_sonic_mine_xplo");
                else
                    RS_eventPlayAtPlace(&sound_place, "player_slave1_sonic_mine_xplo");
                RS_audioDuck(0);
                state_time = 3.9f;
                break;
            }
            case SONIC_MINE_SPREADS:
                RS_stopSound();
                RS_objectRemove(this);
                return;
            }
        }
    }

    if (state != SONIC_MINE_FLIES)
        transform.position.RS_addScaled(transform.velocity, frame_seconds);
    RS_applyTransform();
    RS_shellUpdate();
}

// Something is in the way of a sonic mine before it has stopped: hurts that, and everything within 10 metres less with the distance. The mine stops
// at once then.
int WPNsonicMine::RS_onImpact(const GroundHit *hit)
{
    Message message;
    ObjectIterator iterator;

    float radius = 10.0f;
    message.RS_set(this->handle, handles[0], affiliation, MESSAGE_EXPLOSION, damage, &RS_seeTransform().rotation[2], hit);
    message.shot_handle = -1;
    message.weapon = weapon_type;

    for (int handle = RS_objectIterFirst(GRP_DESTRUCTIBLE, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        if (handle == handles[0])
            continue;
        R3Object *object = RS_handleToObject(handle);
        if (!object)
            continue;
        const Sphere *sphere = object->RS_getSphere();
        if (!sphere)
            continue;
        float distance = RS_vec3Distance(&sphere->center, &hit->position);
        if (distance > 0.00001f && handle != hit->object_handle) {
            float reach = sphere->radius + radius;
            if (distance < reach) {
                float share = RS_clamp(reach - distance, 0.0f, reach) / reach;
                if (share > 0.0f) {
                    message.damage = (int)(damage * share);
                    RS_objectSendMessage(&message, object);
                }
            }
        } else {
            message.damage = damage;
            RS_objectSendMessage(&message, object);
        }
    }

    RS_fxSpawnExplo(hit->object_handle, &RS_seeTransform().position, 40.0f, 0.0f, 1.0f, 0.0f, 0.0f, true, true);
    state_time = 0.0f;
    return 1;
}

// Finds the objects of the listed types that a flat ring touches: those that are near its plane, and whose distance from the center lies between
// its two radii.
int WPNsonicMine::RS_gatherInShell(int *handles, int max_count, const Transform *place, float inner_radius, float outer_radius, const int *types,
                                   float half_height)
{
    int count = 0;

    for (int i = 0; types[i] != OBJECT_TYPE_COUNT; i++) {
        ObjectIterator iterator;
        for (int handle = RS_objectIterFirst(types[i], &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            WObject *object = RS_handleResolve(handle);
            if (!object)
                continue;
            const Sphere *sphere = object->RS_getSphere();
            if (!sphere)
                continue;

            Vec3 way;
            float height = way.RS_setDifference(sphere->center, place->position).RS_dot(place->rotation[1]);
            if (RS_abs(height) - sphere->radius > half_height)
                continue;

            // BUG: the height above the plane is multiplied by half_height, so this is not the distance within the plane.
            way.RS_setBehind(place->position, place->rotation[1], height * half_height);
            way.RS_setDifference(sphere->center, way);
            float distance = RS_vec3Length(&way);
            if (distance + sphere->radius >= inner_radius && distance - sphere->radius <= outer_radius) {
                handles[count++] = handle;
                if (count >= max_count)
                    return count;
            }
        }
    }
    return count;
}

// The ring of a sonic mine gets bigger and hurts what it touches: each object once, as long as nothing is in between, and asteroids.
void WPNsonicMine::RS_shellUpdate()
{
    if (!has_ring)
        return;

    Vec3 center = RS_seeTransform().position;
    Curve &growth = ring_growth;

    RS_curveStep(&growth, frame_seconds);
    float outer_radius = (start_radius + (end_radius - start_radius) * growth.value) * 2.0f;
    this->outer_radius = outer_radius;
    float inner_radius = outer_radius * 0.5f;
    float half_height = ring_height * 0.5f;

    if (hit_count < SONIC_MINE_MAX_HITS) {
        int handles[128];
        int count = WPNsonicMine::RS_gatherInShell(handles, 128, &RS_seeTransform(), inner_radius, outer_radius, sonic_mine_hit_types, half_height);

        if (count > 0) {
            for (int i = 0; i < count; i++) {
                int j;
                for (j = 0; j < hit_count; j++) {
                    if (hit_handles[j] == handles[i])
                        break;
                }
                if (j != hit_count)
                    continue;
                R3Object *object = RS_handleToObject(handles[i]);
                if (!object)
                    continue;

                Vec3 way;
                way.RS_setDifference(object->transform.position, center);
                float length = RS_vec3Normalize(&way);
                if (length > 0.000001f) {
                    GroundHit hit;
                    if (RS_rayHitObject(handles[i], &center, &way, length, 0.0f, 34, &hit)) {
                        hit_handles[hit_count++] = handles[i];

                        Message message;
                        message.RS_set(handle, this->handles[0], affiliation, MESSAGE_ROCKET_HIT, 1000, &way, &hit);
                        message.weapon = weapon_type;
                        RS_objectSendMessage(&message, object);
                    }
                }
            }
        }
    }

    unsigned short asteroids[64];
    int count = RS_asteroidsFindInRing(asteroids, 64, &center, inner_radius, outer_radius, half_height, &RS_seeTransform().rotation[1]);
    for (int i = 0; i < count; i++) {
        const Asteroid *asteroid = RS_asteroidsGetExisting(asteroids[i]);
        if (!asteroid)
            continue;

        Vec3 way;
        way.RS_setDifference(asteroid->position, center);
        float length = RS_vec3Normalize(&way);
        if (length > 0.000001f) {
            GroundHit hit;
            if (RS_collideSweepRef(center, way, length, 0.0f, 16, &hit, 0, 0, 0, 0)) {
                Message message;
                message.RS_set(handle, this->handles[0], affiliation, MESSAGE_ROCKET_HIT, 10000, &way, &hit);
                message.weapon = weapon_type;
                RS_objectSendMessageByHandle(&message, hit.object_handle);
            }
        }
    }
}

// Lets all other sounds fade out while a sonic mine blows up, and back in afterwards. The mine's own sound gets a volume group of its own before.
void WPNsonicMine::RS_audioDuck(int is_quiet)
{
    u16 sound;
    if (is_from_jedi_starfighter)
        sound = RS_audioGetEventSound("player_jsf_sonic_mine_xplo");
    else
        sound = RS_audioGetEventSound("player_slave1_sonic_mine_xplo");
    if (sound == SOUND_NO_ID)
        return;

    if (is_quiet) {
        RS_soundVolumesFade(&sound_volumes, 0.0f, 0.0f, 1.0f, 0.3f);
        fn_7F64439C(127, 0, 0);
        sndAssignVolGroup2FXId(sound, 0);
        sound_place = RS_seeTransform();
        unk_1f0 = 0;
    } else {
        RS_soundVolumesFade(&sound_volumes, 0.0f, 1.0f, 1.0f, 0.5f);
    }
}

// Creates a rocket, sets it up and returns it.
WPNsonicMine *WPNsonicMine::RS_create(const Transform *place, int damage, int owner_handle, const WeaponTarget *target, int weapon_type)
{
    WPNsonicMine *rocket = new WPNsonicMine(4);

    rocket->RS_init(place, damage, owner_handle, target);
    rocket->weapon_type = weapon_type;
    return rocket;
}

// Sets a sonic mine up. It keeps in mind whether a Jedi starfighter or Slave I has fired it, because their mines sound different.
void WPNsonicMine::RS_init(const Transform *place, int damage, int owner_handle, const WeaponTarget *)
{
    this->owner_handle = owner_handle;
    is_from_jedi_starfighter = 0;
    R3Object *owner = RS_handleToObject(owner_handle);
    if (owner && dynamic_cast<OBJjSF *>(owner))
        is_from_jedi_starfighter = 1;
    RS_missileBaseInit(this, place, damage, owner_handle, "SFXSonicMine");
    RS_reset();
}

void WPNsonicMine::RS_delete()
{
    RS_rocketRelease(this);
    delete this;
}

// The sphere around it. Without a model it is a sphere of its own.
const Sphere *WPNsonicMine::RS_getSphere()
{
    if (model_handle)
        return WObject::RS_getSphere();
    return &sphere;
}

// The sphere around a sonic mine: its own one once its model is gone. Returns 0 if there is none.
int WPNsonicMine::RS_calcSphere(Sphere *result)
{
    if (model_handle)
        return WObject::RS_calcSphere(result);
    *result = sphere;
    return 1;
}

// The ring of a sonic mine begins to spread, and has not hit anything yet.
void WPNsonicMine::RS_startShell(float start_radius, float end_radius, float time, float height)
{
    this->end_radius = end_radius;
    ring_height = height;
    outer_radius = start_radius;
    this->start_radius = start_radius;
    has_ring = 1;
    unk_2b8 = 0;
    RS_curveStart(&ring_growth, 0.0f, 1.0f, time, CURVE_SQUARE, 0);
    for (unsigned int i = 0; i < 16; i++)
        unk_278[i] = start_radius;
    hit_count = 0;
}

// A new sonic mine flies for 1.2 seconds before it stops.
void WPNsonicMine::RS_reset()
{
    state_time = 1.2f;
    state = SONIC_MINE_FLIES;
    has_ring = 0;
}

// Ends the sound of a sonic mine's blast within 0.3 seconds, and brings all other sounds back.
void WPNsonicMine::RS_stopSound()
{
    u16 sound;
    if (is_from_jedi_starfighter)
        sound = RS_audioGetEventSound("player_jsf_sonic_mine_xplo");
    else
        sound = RS_audioGetEventSound("player_slave1_sonic_mine_xplo");
    if (sound == SOUND_NO_ID)
        return;

    fn_7F64439C(0, 300, 0);
    sndAssignVolGroup2FXId(sound, 254);
    RS_soundVolumesFade(&sound_volumes, 1.0f, 1.0f, 1.0f, 0.3f);
}
