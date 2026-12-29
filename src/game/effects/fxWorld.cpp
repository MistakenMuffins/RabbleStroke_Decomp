// The class HARVEYS.

class type_info;
#pragma implementation "HARVEYS"

#include "audio/atmosphere.h"
#include "audio/events.h"
#include "effects/effect.h"
#include "effects/impact.h"
#include "effects/marks.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/view.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "math_asm.h"
#include "objects/generic_object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "vegetation/vegetation.h"
#include "weapons/laser.h"

// Lets four leaves fly in each frame where a player's craft touches a fern, on a level with VegetationSettings::uses_sprites (RS_vegetationFindTouchedFern).
void RS_worldHitsUpdateFernLeaves()
{
    for (int i = 0; i < world_hit_history.player_count; i++) {
        const PLAYERinfo *info = &player_manager->entries[i];
        PLAYER *player = info->player;
        R3Object *object = info->object;

        if (player && !RS_playerStateGet(&player->player_state) && object) {
            const Transform *transform = &object->transform;
            const Sphere *sphere = object->RS_getSphere();

            if (sphere) {
                FernPlaces places;

                if (RS_vegetationFindTouchedFern(&transform->position, sphere->radius, 16, 8, &places) && !places.unk_0) {
                    for (int j = 0; j < 4; j++)
                        RS_fxSpawnLeaf(&places.places[j], transform, &fxparam_tree_leaf);
                }
            }
        }
    }
}

// Whether something hit about the same place a moment ago. If not, it remembers this one, in place of the oldest of 16.
int RS_worldHitIsRepeated(const Vec3 *position)
{
    float distance_squared = world_hit_repeat_distance * world_hit_repeat_distance;
    float time = current_game->time;

    for (int i = 0; i < world_hit_history.count; i++) {
        if (RS_vec3DistanceSquared(&world_hit_history.places[i].position, position) < distance_squared && time < world_hit_history.places[i].time
            + world_hit_repeat_time)
            return 1;
    }

    world_hit_history.places[world_hit_history.next].position = *position;
    world_hit_history.places[world_hit_history.next].time = time;
    world_hit_history.next = (world_hit_history.next + 1) % 16;
    if (world_hit_history.count < 16)
        world_hit_history.count++;
    return 0;
}

// A large shot hits the ground: a burst, often smoke that digs into the ground, sometimes a piece of debris, a mark and a puff of dust.
void RS_worldHitGroundLarge(const Message *message)
{
    int chance = RS_randIntMax(1000);
    float time = RS_fxGetTime();
    Vec3 position;

    position.RS_setAlong(message->hit->position, message->hit->normal_2, 1.0f);
    RS_fxSpawnExplo(-1, &position, 10.0f, 2.0f, 2.0f, 0.6f, 0.0f, true, true);
    if (chance < 600)
        RS_fxSpawnSurfaceSmoke(message, 0, -1, RS_randRange(40.0f, 60.0f), &fxparam_surface_dig_in);
    if (chance < 300) {
        Transform start;

        RS_fxGetHitTransform(&start, message, 0.5f, 0);
        RS_randDirectionNear(&start.rotation[1], &start.rotation[1], 15.0f);

        DebrisPiece piece(start.position, start.rotation[1], 20.0f, 4.0f, 2.5f);

        piece.speed_max = 40.0f;
        piece.life_time_max = 5.0f;
        piece.size_max = 4.5f;
        piece.bounces = 1;
        piece.RS_setModels(16, 19);

        Color color = {254, 254, 254, 254};

        RS_vfxColorGetAtHit(&color, VFX_COLOR_SURFACEDEBRIS, message);
        piece.color = &color;
        RS_debrisAddPiece(&piece);
    }

    R3Object *sender = RS_handleToObject(message->sender_handle);
    float pause = sender && RS_objOwnerPlayerIndex(sender) >= 0 ? 0.05f : 0.2f;

    if (time - world_hit_history.last_mark_time > pause) {
        Transform place;
        Color color = {32, 32, 32, 255};

        world_hit_history.last_mark_time = time;
        RS_vfxColorGetAtHit(&color, VFX_COLOR_SCORCHMARKS, message);

        float height = RS_randIntMax(8) * 0.15f + 2.0f;
        float width = RS_randIntMax(8) * 0.15f + 2.0f;

        RS_markAdd(5, MARK_FADES_OUT, RS_fxGetHitTransform(&place, message, 0.0f, 1), width, height, 10.0f, &color, 0, 0);
    }

    Color color = {255, 255, 255, 255};
    Vec3 velocity;

    RS_vfxColorGetAtHit(&color, VFX_COLOR_SURFACEDUST, message);
    velocity.RS_set(0.0f, 6.0f, 0.0f);
    RS_fxSpawnSmokePuff(&position, 4.0f, 2.0f, 0.0f, 40.0f, 8.0f, 0.0f, 0.0f, 0.0f, 1, &color, &velocity, 0);
}

// A shot hits the ground: a burst, sometimes smoke that digs into the ground, a mark and a puff of dust.
void RS_worldHitGroundMedium(const Message *message)
{
    int chance = RS_randIntMax(1000);
    float time = RS_fxGetTime();
    Vec3 position;

    position.RS_setAlong(message->hit->position, message->hit->normal_2, 0.5f);
    RS_fxSpawnExploWithRotation(-1, &position, 4.0f, 0.8f, 2.0f, 0.6f, 12, 20, 0.0f, true, true, false);
    if (chance < 400)
        RS_fxSpawnSurfaceSmoke(message, 0, -1, RS_randRange(20.0f, 32.0f), &fxparam_surface_dig_in_gnd);

    R3Object *sender = RS_handleToObject(message->sender_handle);
    float pause = sender && RS_objOwnerPlayerIndex(sender) >= 0 ? 0.05f : 0.2f;

    if (time - world_hit_history.last_mark_time > pause) {
        Transform place;
        Color color = {48, 48, 48, 255};

        world_hit_history.last_mark_time = time;
        RS_vfxColorGetAtHit(&color, VFX_COLOR_SCORCHMARKS, message);

        float height = RS_randIntMax(8) * 0.08f + 1.2f;
        float width = RS_randIntMax(8) * 0.08f + 1.2f;

        RS_markAdd(5, MARK_FADES_OUT, RS_fxGetHitTransform(&place, message, 0.0f, 1), width, height, 10.0f, &color, 0, 0);
    }

    Color color = {255, 255, 255, 255};
    Vec3 velocity;

    RS_vfxColorGetAtHit(&color, VFX_COLOR_SURFACEDUST, message);
    velocity.RS_set(0.0f, 4.0f, 0.0f);
    RS_fxSpawnSmokePuff(&position, 3.0f, 1.0f, 0.0f, 40.0f, 8.0f, 0.0f, 0.0f, 0.0f, 1, &color, &velocity, 0);
}

// A small shot hits the ground: a little burst, a mark and a puff of dust. A single shooter makes fewer marks if it is not a player.
void RS_worldHitGroundSmall(const Message *message)
{
    float time = RS_fxGetTime();
    Vec3 position;

    position.RS_setAlong(message->hit->position, message->hit->normal_2, 0.1f);
    RS_fxSpawnExploWithRotation(-1, &position, 1.0f, 0.2f, 2.0f, 0.6f, 12, 20, 0.0f, true, true, false);

    R3Object *sender = RS_handleToObject(message->sender_handle);
    float pause = sender && RS_objOwnerPlayerIndex(sender) >= 0 ? 0.05f : 0.2f;

    if (time - world_hit_history.last_mark_time > pause) {
        Transform place;
        Color color = {64, 64, 64, 255};

        world_hit_history.last_mark_time = time;
        RS_vfxColorGetAtHit(&color, VFX_COLOR_SCORCHMARKS, message);

        float height = RS_randIntMax(8) * 0.05f + 0.1f;
        float width = RS_randIntMax(8) * 0.05f + 0.1f;

        RS_markAdd(5, MARK_FADES_OUT, RS_fxGetHitTransform(&place, message, 0.0f, 1), width, height, 10.0f, &color, 0, 0);
    }

    Color color = {255, 255, 255, 255};
    Vec3 velocity;

    RS_vfxColorGetAtHit(&color, VFX_COLOR_SURFACEDUST, message);
    velocity.RS_set(0.0f, 1.2f, 0.0f);
    RS_fxSpawnSmokePuff(&position, 0.5f, 0.2f, 0.0f, 40.0f, 8.0f, 0.0f, 0.0f, 0.0f, 1, &color, &velocity, 0);
}

// A bomb falls into water: a splash with drops, and a ripple.
void RS_worldHitWaterBombFlying(const Message *message)
{
    if (RS_worldHitIsRepeated(&message->hit->position))
        return;

    EffectPlace place;

    place.RS_clear();
    place.owner = -1;
    place.transform = 0;
    place.message = message;
    RS_dirtSplashThrow(message, &fxparam_world_hit_bomb_water_point_flt, 1);
    RS_fxSpawnWaterSplash(0, &place, &fxparam_world_hit_bomb_water_splash_flt);
    RS_fxSpawnWaterParticles(0, &place, &fxparam_world_hit_bomb_water_particles_flt);

    // The ripple lies flat, whatever the hit's normal is.
    Transform transform;

    transform.rotation[1] = y_vector;
    transform.rotation[2] = z_vector;
    transform.rotation[0] = x_vector;
    transform.position = message->hit->position;
    place.transform = &transform;
    place.message = 0;
    RS_fxSpawnWaterRipple(0, &place, &fxparam_world_hit_bomb_water_ripples_flt);
}

// A bomb falls into water: a splash with drops, and a ripple.
void RS_worldHitWaterBombOnFoot(const Message *message)
{
    if (RS_worldHitIsRepeated(&message->hit->position))
        return;

    EffectPlace place;

    place.RS_clear();
    place.owner = -1;
    place.transform = 0;
    place.message = message;
    RS_dirtSplashThrow(message, &fxparam_world_hit_bomb_water_point_bike, 1);
    RS_fxSpawnWaterSplash(0, &place, &fxparam_world_hit_bomb_water_splash_bike);
    RS_fxSpawnWaterParticles(0, &place, &fxparam_world_hit_bomb_water_particles_bike);

    // The ripple lies flat, whatever the hit's normal is.
    Transform transform;

    transform.rotation[1] = y_vector;
    transform.rotation[2] = z_vector;
    transform.rotation[0] = x_vector;
    transform.position = message->hit->position;
    place.transform = &transform;
    place.message = 0;
    RS_fxSpawnWaterRipple(0, &place, &fxparam_world_hit_bomb_water_ripples_bike);
}

// A shot hits something indoors: a mark and a sound. For a part of a tile that has a model of its own, the mark goes where the line of the shot hits that
// model; if it misses it, nothing happens.
void RS_worldHitIndoors(const Message *message)
{
    Transform place;
    const GroundHit *hit = message->hit;

    place.speed = 0.0f;
    place.velocity.RS_clear();
    place.rotation[1] = hit->normal;
    place.position.RS_setAlong(hit->position, place.rotation[1], 0.002f);
    if (hit->kind == HIT_KIND_ROOM) {
        HitNode node;

        if (RS_hitGetRoomModel(&node, hit)) {
            GroundHit model_hit;
            GroundHit *found = &model_hit;

            if (!RS_rayHitsModelTriangles(node.model, node.matrix, &message->hit->start, &message->hit->direction, message->hit->length, 0, found))
                return;
            place.rotation[1] = found->normal;
            place.position.RS_setAlong(found->position, place.rotation[1], 0.002f);
        }
    }
    place.rotation[0].RS_setPerpendicular(place.rotation[1]);
    RS_vec3Cross(&place.rotation[2], &place.rotation[0], &place.rotation[1]);
    RS_mtxRotateLocalAxisDeg(&place, 1, RS_randFloatMax(360.0f));

    Color color = {255, 255, 255, 255};

    RS_vfxColorGetAtHit(&color, VFX_COLOR_SCORCHMARKS, message);

    float height = RS_randFloatMax(0.05f) + 0.1f;
    float width = RS_randFloatMax(0.05f) + 0.1f;

    RS_markAdd(1, MARK_FADES_OUT, &place, width, height, 30.0f, &color, 0, 0);
    place.position.RS_setAlong(place.position, place.rotation[1], 0.03f);
    RS_eventPlayAtPlace(&place, "VFX_indoorPortalHit");
}

// A shot hits a building on a planet: sparks, an explosion, a puff of dust, and on Ralltiir sometimes debris.
void RS_worldHitBuildingOnPlanet(const Message *message)
{
    Transform transform;

    RS_getHitTransform(transform, message);

    EffectPlace place;

    place.RS_set(&transform, -1, message, 0);
    RS_fxSpawnCustomSparks(0, place, &fxparam_world_hit_tile_building_sparks_atmo);
    RS_fxSpawnExplosions(0, place, &fxparam_world_hit_tile_building_explo_atmo, 0);

    Color color = {32, 32, 32, 255};
    Vec3 velocity;
    Vec3 dust_position;

    RS_vfxColorGetAtHit(&color, VFX_COLOR_SURFACEDUST, message);
    velocity.RS_set(0.0f, 2.0f, 0.0f);
    dust_position.RS_setAlong(transform.position, transform.rotation[1], 2.2f); // UNUSED: the dust starts at the hit itself
    RS_fxSpawnSmokePuff(&transform.position, 5.4f, 1.8f, 1.0f, 20.0f, 8.0f, 0.0f, 0.0f, 0.0f, 1, &color, &velocity, 0);

    if (world_hit_history.has_building_debris && RS_randIntMax(100) < 40) {
        for (int count = RS_randIntRange(1, 8); count > 0; count--) {
            Vec3 direction;

            RS_randDirectionNear(&direction, &transform.rotation[1], RS_randFloatMax(70.0f));
            direction.u.values[1] += RS_randIntMax(10) * 0.1f;
            RS_vec3Normalize(&direction);

            DebrisPiece piece(transform.position, direction, 10.0f, 2.0f, 10.0f);

            piece.speed_max = 20.0f;
            piece.life_time_max = 3.4f;
            piece.size_max = 26.0f;
            piece.RS_setModels(14, 15);
            RS_debrisAddPiece(&piece);
        }
    }
}

// A shot hits a building in space: sparks and an explosion.
void RS_worldHitBuildingInSpace(const Message *message)
{
    Transform transform;

    RS_getHitTransform(transform, message);

    EffectPlace place;

    place.RS_set(&transform, -1, message, 0);
    RS_fxSpawnCustomSparks(0, place, &fxparam_world_hit_tile_building_sparks_space);
    RS_fxSpawnExplosions(0, place, &fxparam_world_hit_tile_building_explo_space, 0);
}

// A large shot hits another kind of ground.
void RS_worldHitExplosionLarge(const Message *message)
{
    if (RS_worldHitIsRepeated(&message->hit->position))
        return;

    Vec3 position;
    LightEffect light;

    position.RS_setAlong(message->hit->position, message->hit->normal_2, 10.0f);
    light.RS_set(&position, 50.0f, LIGHT_PALETTE_RED_YELLOW, 1.0f, 0.3f);
    RS_lightEffectStart(&light);

    Transform place;
    Color color = {200, 200, 200, 255};
    float height = RS_randIntMax(10) * 0.5f + 18.0f;
    float width = RS_randIntMax(10) * 0.5f + 18.0f;

    RS_markAdd(1, MARK_FADES_OUT, RS_fxGetHitTransform(&place, message, 0.0f, 1), width, height, 15.0f, &color, 0, 0);

    int percent;
    const FXPARAM_SurfacePointSplash *dirt;

    if (message->type == MESSAGE_ROCKET_HIT && message->weapon == WEAPON_ID_RALLTIIR_MISSILE) {
        percent = RS_randIntMax(100);
        dirt = &fxparam_world_hit_bomb_dirt_splash_ralltiir;
        position.RS_setAlong(message->hit->position, message->hit->normal_2, 5.0f);
        RS_fxSpawnExplo(-1, &position, 60.0f, 10.0f, 1.8f, 0.5f, 0.0f, false, true);
    } else {
        percent = 0;
        dirt = &fxparam_world_hit_bomb_dirt_splash_flt;
        position.RS_setAlong(message->hit->position, message->hit->normal_2, 5.0f);
        RS_fxSpawnExplo(-1, &position, 60.0f, 10.0f, 1.8f, 0.5f, 0.0f, false, false);
    }

    if (percent < 90) {
        float time = RS_fxGetTime();

        if (time - world_hit_history.last_dirt_time >= 0.5f) {
            world_hit_history.last_dirt_time = time;
            RS_dirtSplashThrow(message, dirt, 0);
        }
    }

    // Steep ground breaks off more often.
    float debris_percent = message->hit->normal_2.RS_dot(y_vector);

    debris_percent = debris_percent > 0.0f ? (1.0f / debris_percent - 1.0f) * 80.0f : 0.0f;
    debris_percent = RS_min(debris_percent, 80.0f);
    if (percent < debris_percent) {
        Transform start;

        RS_fxGetHitTransform(&start, message, 0.5f, 0);
        for (int count = RS_randIntRange(7, 12); count > 0; count--) {
            RS_randDirectionNear(&start.velocity, &start.rotation[1], RS_randFloatMax(30.0f));

            DebrisPiece piece(start.position, start.velocity, 30.0f, 3.0f, 6.0f);

            piece.speed_max = 50.0f;
            piece.life_time_max = 5.0f;
            piece.size_max = 10.0f;
            piece.bounces = 1;
            piece.RS_setModels(17, 19);
            RS_debrisAddPiece(&piece);
        }
    }

    if (world_hit_history.level_number == LEVEL_NUMBER_L_03_RALLTIIR) {
        EffectPlace smoke_place;

        smoke_place.RS_clear();
        smoke_place.message = message;
        RS_fxSpawnSmoke(0, smoke_place, &fxparam_ralltiir_laser_smoke, 0);
    }
}

// A shot hits the ground: a burst, a flash of light, a mark, dirt, and debris if the ground is steep.
void RS_worldHitExplosionSmall(const Message *message)
{
    if (RS_worldHitIsRepeated(&message->hit->position))
        return;

    Vec3 position;

    position.RS_setAlong(message->hit->position, message->hit->normal_2, 2.0f);
    RS_fxSpawnExplo(-1, &position, 30.0f, 6.0f, 1.8f, 0.5f, 0.0f, false, false);

    LightEffect light;

    position.RS_setAlong(message->hit->position, message->hit->normal_2, 7.0f);
    light.RS_set(&position, 30.0f, LIGHT_PALETTE_RED_YELLOW, 1.0f, 0.3f);
    RS_lightEffectStart(&light);

    Transform place;
    Color color = {200, 200, 200, 255};
    float height = RS_randIntMax(8) * 0.3f + 10.0f;
    float width = RS_randIntMax(8) * 0.3f + 10.0f;

    RS_markAdd(1, MARK_FADES_OUT, RS_fxGetHitTransform(&place, message, 0.0f, 1), width, height, 15.0f, &color, 0, 0);

    int percent = 0;
    const FXPARAM_SurfacePointSplash *dirt = &fxparam_world_hit_bomb_dirt_splash_bike;

    if (percent < 90) {
        float time = RS_fxGetTime();

        if (time - world_hit_history.last_dirt_time >= 0.5f) {
            world_hit_history.last_dirt_time = time;
            RS_dirtSplashThrow(message, dirt, 0);
        }
    }

    // Steep ground breaks off more often.
    float debris_percent = message->hit->normal_2.RS_dot(y_vector);

    debris_percent = debris_percent > 0.0f ? (1.0f / debris_percent - 1.0f) * 80.0f : 0.0f;
    debris_percent = RS_min(debris_percent, 80.0f);
    if (percent < debris_percent) {
        Transform start;

        RS_fxGetHitTransform(&start, message, 0.5f, 0);
        for (int count = RS_randIntRange(7, 12); count > 0; count--) {
            RS_randDirectionNear(&start.velocity, &start.rotation[1], RS_randFloatMax(30.0f));

            DebrisPiece piece(start.position, start.velocity, 30.0f, 3.0f, 2.0f);

            piece.speed_max = 50.0f;
            piece.life_time_max = 5.0f;
            piece.size_max = 4.0f;
            piece.bounces = 1;
            piece.RS_setModels(17, 19);
            RS_debrisAddPiece(&piece);
        }
    }
}

static inline void RS_copyVector(Vec3 *result, const Vec3 *source)
{
    *result = *source;
}

// Makes the effects of a hit on the world, by what was hit and with what. Nothing happens far away from all views.
void RS_worldHitShowEffects(const Message *message)
{
    if (!message->hit)
        return;
    if (message->type == MESSAGE_CLOSE_HIT && message->weapon != WEAPON_ID_WRECK && message->weapon != WEAPON_ID_PROBE_DROID)
        return;
    if (!RS_fxIsSphereVisible(&message->hit->position, world_hit_history.play_mode != IMPACTS_ON_FOOT ? 250.0f : 80.0f,
            world_hit_history.play_mode != IMPACTS_ON_FOOT ? 1500.0f : 300.0f))
        return;

    switch (message->hit->kind) {
    case 3: // the ground
        switch (message->type) {
        case MESSAGE_EXPLOSION:
            switch (world_hit_history.play_mode) {
            case IMPACTS_FLYING:
                RS_worldHitExplosionLarge(message);
                break;
            case IMPACTS_ON_FOOT:
            case IMPACTS_BIKE:
                RS_worldHitExplosionSmall(message);
                break;
            }
            break;
        case MESSAGE_LASER_HIT:
        default:
            if (current_game->has_no_landscape)
                RS_worldHitGroundLarge(message);
            else if (message->weapon != WEAPON_ID_SMALL_LASER)
                RS_worldHitGroundMedium(message);
            else
                RS_worldHitGroundSmall(message);
            break;
        }
        break;
    case 4: // water
        if (message->type == MESSAGE_CLOSE_HIT) {
            switch (message->weapon) {
            case 11: {
                Transform place;

                RS_transformReset(&place);
                RS_copyVector(&place.position, &message->hit->position);
                RS_eventPlayAtPlace(&place, "VFX_tieWaterSplash");
                break;
            }
            case 12: {
                Transform place;

                RS_transformReset(&place);
                RS_copyVector(&place.position, &message->hit->position);
                RS_eventPlayAtPlace(&place, "VFX_probedroidWaterSplash");
                break;
            }
            }
        } else if (world_hit_history.play_mode == IMPACTS_FLYING) {
            if (message->type == MESSAGE_ROCKET_HIT || message->type == MESSAGE_EXPLOSION) {
                RS_worldHitWaterBombFlying(message);
            } else {
                EffectPlace place;

                place.RS_clear();
                place.owner = -1;
                place.transform = 0;
                place.message = message;
                RS_fxSpawnWaterParticles(0, &place, &fxparam_world_hit_laser_water_particles_flt);
                RS_fxSpawnWaterSplash(0, &place, &fxparam_world_hit_laser_water_splash_flt);
            }
        } else if (world_hit_history.play_mode == IMPACTS_ON_FOOT) {
            if (message->type == MESSAGE_ROCKET_HIT || message->type == MESSAGE_EXPLOSION) {
                RS_worldHitWaterBombOnFoot(message);
            } else {
                EffectPlace place;

                place.RS_clear();
                place.owner = -1;
                place.transform = 0;
                place.message = message;
                RS_fxSpawnWaterParticles(0, &place, &fxparam_world_hit_laser_water_particles_gnd);
                RS_fxSpawnWaterSplash(0, &place, &fxparam_world_hit_laser_water_splash_gnd);
            }
        } else {
            if (message->type == MESSAGE_ROCKET_HIT || message->type == MESSAGE_EXPLOSION) {
                RS_worldHitWaterBombOnFoot(message);
            } else {
                EffectPlace place;

                place.RS_clear();
                place.owner = -1;
                place.transform = 0;
                place.message = message;
                RS_fxSpawnWaterParticles(0, &place, &fxparam_world_hit_laser_water_particles_bike);
                RS_fxSpawnWaterSplash(0, &place, &fxparam_world_hit_laser_water_splash_bike);
            }
        }
        break;
    case 5: // a tile
        if (message->type == MESSAGE_EXPLOSION) {
            switch (world_hit_history.play_mode) {
            case IMPACTS_FLYING:
            case IMPACTS_ON_FOOT:
            case IMPACTS_BIKE:
                RS_worldHitExplosionLarge(message);
                break;
            }
        } else {
            switch (world_hit_history.play_mode) {
            case IMPACTS_FLYING:
            case IMPACTS_BIKE:
                if (current_game->in_space)
                    RS_worldHitBuildingInSpace(message);
                else
                    RS_worldHitGroundLarge(message);
                break;
            case IMPACTS_ON_FOOT:
                RS_worldHitIndoors(message);
                break;
            }
        }
        break;
    case 1:
        if (current_game->has_no_landscape && current_game->in_space)
            RS_worldHitBuildingInSpace(message);
        break;
    case 2:
        if (current_game->has_no_landscape) {
            if (current_game->in_space)
                RS_worldHitBuildingInSpace(message);
            else
                RS_worldHitBuildingOnPlanet(message);
        }
        break;
    }
}

// The effects of the world for each frame: leaves, but only when the level is flown.
void RS_worldHitsUpdate(float)
{
    if (world_hit_history.play_mode == IMPACTS_FLYING)
        RS_worldHitsUpdateFernLeaves();
}

// How the level is played: on foot, on a speeder bike or flying. Which settings the effects take depends on it.
static inline void RS_setPlayMode(ImpactHistory *history)
{
    int mode;

    if (current_game->is_on_speeder_bike)
        mode = IMPACTS_BIKE;
    else
        mode = current_game->has_no_landscape == 0; // IMPACTS_ON_FOOT or IMPACTS_FLYING
    history->play_mode = mode;
}

extern "C" {

// Gets the history of what shots have hit ready for a level: nothing so far, and which settings the effects take, which depends on how the level is played.
void RS_worldHitsInit()
{
    RS_memClear(&world_hit_history, sizeof(world_hit_history));
    world_hit_history.last_mark_time = world_hit_history.last_dirt_time = 0.0f;
    world_hit_history.level_number = RS_fxGetLevel(&world_hit_history.level_part);
    if (world_hit_history.level_number == LEVEL_NUMBER_L_03_RALLTIIR)
        world_hit_history.has_building_debris = 1;
    else
        world_hit_history.has_building_debris = 0;
    RS_setPlayMode(&world_hit_history);
    world_hit_history.player_count = current_game->player_count;
}

}

// The splash of dirt that a piece of debris makes where it hits the ground: the bigger the piece, the bigger the splash.
void RS_fxSpawnDebrisDirtSplash(R3Object *, const EffectPlace *place, const FXPARAM_SurfacePointSplashScale *scale)
{
    if (!place->debris_hit->is_in_water)
        RS_fxSpawnDirtSplash(place->message, scale, place->debris_hit->size, 2);
}

// Called after the files of the level have been loaded. The classes of the levels have their own.
void HARVEYS::RS_resetBattle()
{
}

extern "C" {

// It does nothing.
void fn_7F598690(HARVEYS *harveys)
{
}

}

// For each frame, while the level runs.
void HARVEYS::RS_updateBattle(float seconds)
{
}

// Switches a battle in the background on or off; returns whether it was on.
int HARVEYS::RS_setBattleOn(int new_is_on)
{
    int before = is_on;

    is_on = new_is_on;
    return before;
}

// Gives a random direction near an axis: first one near the y axis, which is then turned so that the y axis becomes the axis.
void HARVEYS::RS_getRandomDirectionNear(Vec3 *result, const Vec3 *axis, float min_angle, float max_angle)
{
    Matrix34 matrix;
    Vec3 x_axis;
    Vec3 z_axis;
    float heading_cosine;
    float cosine;

    float heading_sine = fn_8003DD68(&heading_cosine, RS_randFloatAroundZero(3.1415927f));
    float sine = fn_8003DD68(&cosine, RS_randFloat() * (max_angle - min_angle) + min_angle);
    result->u.values[0] = heading_cosine * sine;
    result->u.values[1] = cosine;
    result->u.values[2] = heading_sine * sine;

    x_axis.RS_setPerpendicular(*axis);
    RS_vec3Cross(&z_axis, axis, &x_axis);
    RS_mtxFromAxes(matrix, &x_axis, axis, &z_axis);
    fn_8003E8E0(result, matrix, result);
    fn_8003EEF8(result);
}

// Gives a random place around a center: distance_range is how much the distance can change in all.
void HARVEYS::RS_getRandomPlaceAround(Vec3 *result, const Vec3 *center, float distance, float distance_range, float min_angle, float max_angle)
{
    float cosine;
    float heading_cosine;
    Vec3 direction;

    distance += RS_randFloatAroundZero(distance_range) * 0.5f;
    float sine = fn_8003DD68(&cosine, RS_randRange(-0.5f * 3.1415927f, 0.5f * 3.1415927f));
    float heading_sine = fn_8003DD68(&heading_cosine, RS_randRange(min_angle, max_angle));
    direction.u.values[0] = cosine * heading_cosine;
    direction.u.values[1] = sine;
    direction.u.values[2] = cosine * heading_sine;
    result->RS_setAlong(*center, direction, distance);
}

void HARVEYS::RS_getRandomPlaceInBox(Vec3 *result, float x_min, float y_min, float z_min, float x_max, float y_max, float z_max)
{
    result->u.values[0] = RS_randFloat() * (x_max - x_min) + x_min;
    result->u.values[1] = RS_randFloat() * (y_max - y_min) + y_min;
    result->u.values[2] = RS_randFloat() * (z_max - z_min) + z_min;
}

// Gives a random place around the middle of all cameras, farther away than any of them.
void HARVEYS::RS_getRandomPlaceAroundCameras(Vec3 *result, volatile float distance, float distance_range, float min_height, float max_height,
                                             int above_ground)
{
    Vec3 middle;

    middle.RS_clear();
    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        const ViewCamera *camera = RS_viewGet(i)->camera;

        middle.RS_addScaled(camera->draw_position, 1.0f / RS_viewGetCount());
    }
    RS_getRandomPlaceBeyondCameras(result, distance, &middle, distance_range, min_height, max_height, above_ground);
}

// Gives a random place around a center, farther away than the camera that is the farthest from it: distance and up to half of distance_range either way are added.
void HARVEYS::RS_getRandomPlaceBeyondCameras(Vec3 *result, float distance, const Vec3 *center, float distance_range, float min_height,
                                             float max_height, int above_ground)
{
    float farthest = -9.9999999e36f;

    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        float camera_distance = RS_vec3DistanceSquared(center, &RS_viewGet(i)->camera->draw_position);

        if (camera_distance > farthest)
            farthest = camera_distance;
    }
    distance += RS_estimateSqrt(farthest);

    float angle = RS_randFloatAroundZero(3.1415927f);
    float height = RS_randFloat() * (max_height - min_height) + min_height;

    distance += RS_randFloatAroundZero(distance_range) * 0.5f;

    float cosine;
    float sine = fn_8003DD68(&cosine, angle);

    result->u.values[0] = distance * cosine + center->u.values[0];
    result->u.values[1] = height;
    result->u.values[2] = center->u.values[2] - distance * sine;
    if (above_ground) {
        float ground;

        if (RS_landscapeSampleHeight(result->u.values[0], result->u.values[2], &ground, 0))
            result->u.values[1] += ground;
    }
}

// Constructor of a row of bits: allocates them, one word for each 32. None is set at first.
PDLBits::PDLBits(u16 new_size)
{
    unsigned int word_count = (new_size + 31u) / 32;

    size = new_size;
    count = 0;
    number_of_words = word_count;
    words = (u32 *)RS_memAlloc(word_count * sizeof(u32), 0x100); // 0x100: cleared
}

// Destructor of a list of bits: frees its words.
PDLBits::~PDLBits()
{
    RS_memFree(words);
}

// Sets the first bit that is not set yet, and returns its index, or 0xffff if all of them are set.
int RS_bitsTakeFirstFree(PDLBits *bits)
{
    if (bits->count == bits->size)
        return 0xffff;
    for (u16 i = 0; i < bits->number_of_words; i++) {
        u32 word = bits->words[i];

        if (word != 0xffffffff) {
            int bit = RS_findFirstClearBit(word);

            bits->words[i] = word | 0x80000000 >> bit;
            bits->count++;
            return (u16)(i * 32 + bit);
        }
    }
    return 0xffff;
}

// Sets one bit, and counts it if it was not set before.
void RS_bitsSet(PDLBits *bits, u16 index)
{
    u32 bit = 1 << (31 - (index & 31));

    if (!(bits->words[index >> 5] & bit))
        bits->count++;
    bits->words[index >> 5] |= bit;
}
