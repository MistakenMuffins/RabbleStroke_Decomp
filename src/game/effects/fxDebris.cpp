// The classes PDLDomainValue, FXPDLDebris, FXPDLDebrisManager, FXPDLDebrisWithClsn, FXPDLAsteroidDebris and more.

class type_info;
#pragma implementation "PDLDomainValue"
#pragma implementation "FXPDLDebris"
#pragma implementation "FXPDLDebrisManager"
#pragma implementation "FXPDLDebrisWithClsn"
#pragma implementation "FXPDLAsteroidDebris"
#pragma implementation "FXPDLNewDebris"
#pragma implementation "PDLDomain"

#include "ai/homing.h"
#include "audio/atmosphere.h"
#include "audio/events.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx.h"
#include "effects/fx_events.h"
#include "effects/fx_settings.h"
#include "effects/impact.h"
#include "effects/marks.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "graphics/view.h"
#include "levels/level.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "physics/physics.h"
#include "player/player.h"
#include "shading/layered_fog.h"
#include "shading/tev.h"
#include "stdlib.h"
#include "tiles/tile_map.h"
#include "vegetation/vegetation.h"

// Sets up a new piece of the older debris: its place, speed, size, model, how it turns, and its trail of fire if it gets one.
void FXPDLDebris::RS_emit(void *data)
{
    DebrisParticle *particle = (DebrisParticle *)data;
    Vec3 axis_a;
    short speed;

    if (!use_emit_shape) {
        particle->position = position;
        particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y,
                                                                 &particle->direction.z, &speed, matrix, 0);
    } else {
        positions.RS_getRandomPoint(&particle->position);
        particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &speed,
                                                                 matrix, emit_outward_only ? &particle->position : 0);
        PSMTXMultVec(&particle->position, matrix, &particle->position);
    }

    Vec3 axis_b;
    float size = this->size.RS_getRandom();
    RS_storeShort(particle->size, size, 7);
    particle->age = 0;
    RS_storeShort(particle->life_time, life_time, 7);
    particle->model = RS_randIntMax(6);

    RS_randDirection(&axis_a);
    RS_STORE_PACKED_VECTOR(particle->spin_axis, axis_a);
    RS_SET_SPIN_SPEED(particle, spin_by_speed, 1.0f, spin_speed.RS_getRandom());
    RS_randDirection(&axis_a);
    RS_vec3Perpendicular(&axis_b, &axis_a);
    RS_STORE_PACKED_VECTOR(particle->axis_a, axis_a);
    RS_STORE_PACKED_VECTOR(particle->axis_b, axis_b);
    particle->collision = 0;
    particle->bounces = 0;
    particle->mark_delay = 0;
    particle->is_round = 0;

    if (RS_randIntMax(100) < trail_percentages[0]) {
        flags |= PDLSYS_MAKES_OTHERS;
        particle->trail = RS_fxSpawnFireSmokeAt(&particle->position, (const FXPARAM_FIRE_SMOKE *)RS_chooseSettings(trail_params[0], &trail_kind), 0);
        flags &= ~PDLSYS_MAKES_OTHERS;
    } else {
        particle->trail = -1;
    }
}

// A piece of debris bounces, starts the usual effect for that and leaves a mark. Not if the piece did that a moment ago.
void FXPDLDebris::RS_onBounce(DebrisParticle *particle, const GroundHit *hit, const Vec3 *velocity)
{
    if (particle->mark_delay != 1)
        return;

    DebrisHit debris_hit;
    Message message;
    Transform place;
    float size;

    message.RS_setHit(-1, 0, -1, 0, 0, velocity, hit);
    size = RS_loadShort(particle->size, 7);
    debris_hit.size = size;
    debris_hit.is_in_water = 0;
    place.position = particle->position;
    RS_LOAD_PACKED_VECTOR(place.rotation[0], particle->axis_a);
    RS_LOAD_PACKED_VECTOR(place.rotation[1], particle->axis_b);
    place.velocity = *velocity;
    place.speed = particle->speed;
    place.scale = 1.0f;
    RS_vec3Cross(&place.rotation[2], &place.rotation[0], &place.rotation[1]);
    flags |= PDLSYS_MAKES_OTHERS;
    RS_eventPlayFromHitAtPlace(&place, &message, &debris_hit, "VFX_debrisHitsWorld");
    flags &= ~PDLSYS_MAKES_OTHERS;

    if (hit->kind == HIT_KIND_TILE || hit->kind == HIT_KIND_LANDSCAPE) {
        Color color;
        float width;
        float height;

        const Vec3 &normal = hit->normal_2;

        place.position.RS_setAlongBy(hit->position, normal, 0.01f);
        place.rotation[1] = normal;
        place.rotation[2].RS_setPerpendicular(place.rotation[1]);
        RS_vec3Cross(&place.rotation[0], &place.rotation[1], &place.rotation[2]);
        height = (size - RS_randRange(size * 0.2f, size * 0.4f)) * mark_scale;
        width = (size - RS_randRange(size * 0.2f, size * 0.4f)) * mark_scale;
        RS_colourLerp(&color, mark_color_a, mark_color_b, RS_randFloat());
        RS_markAdd(mark_kind, MARK_FADES_OUT, &place, width, height, mark_duration, &color, 0, 0);
    }
    particle->mark_delay = 20;
}

// The piece is gone. Returns that it does not stay.
inline int RS_removePiece(FXPDLDebris *debris, DebrisParticle *particle)
{
    if (debris->trail)
        debris->trail->RS_stopEmitting();
    return 0;
}

// Moves a piece of debris for one frame: it falls, bounces, sinks and tumbles, and where it hits something it can start an effect and leave a mark.
// Returns whether it stays.
int FXPDLDebris::RS_updateParticle(void *data, float seconds)
{
    DebrisParticle *particle = (DebrisParticle *)data;

    trail = 0;
    if (particle->trail != -1) {
        trail = PDLManager::RS_getPtrById(particle->trail);
        if (!trail)
            particle->trail = -1;
    }

    float life_time = RS_loadShort(particle->life_time, 7);

    life_time -= seconds;
    RS_storeShort(particle->life_time, life_time, 7);
    if (life_time < 0.0f)
        return RS_removePiece(this, particle);

    if (particle->speed > 0.0f) {
        {
            Vec3 velocity;

            RS_LOAD_PACKED_VECTOR(velocity, particle->direction);
            velocity.RS_scale(particle->speed);
            if (particle->collision) {
                Vec3 direction;
                GroundHit hit;

                if (particle->mark_delay > 1)
                    particle->mark_delay--;
                VecNormalize(&direction, &velocity);

                float distance = particle->speed * seconds;

                if (distance > 0.01f
                    && RS_collideSweepRef(particle->position, direction, distance, 0.0f, particle->collision & DEBRIS_IN_WATER ? 12 : 28, &hit,
                                          &debris_hit_types,
                        1, 0, 0)) {
                    if (hit.kind == HIT_KIND_WATER) {
                        particle->collision |= DEBRIS_IN_WATER;

                        DebrisHit debris_hit;
                        Message message;
                        Transform place;

                        debris_hit.size = RS_loadShort(particle->size, 7);
                        debris_hit.is_in_water = 1;
                        message.RS_setHit(-1, 0, -1, 0, 0, &direction, &hit);
                        place.position = particle->position;
                        RS_LOAD_PACKED_VECTOR(place.rotation[0], particle->axis_a);
                        RS_LOAD_PACKED_VECTOR(place.rotation[1], particle->axis_b);
                        place.velocity = velocity;
                        place.speed = particle->speed;
                        place.scale = 1.0f;
                        RS_vec3Cross(&place.rotation[2], &place.rotation[0], &place.rotation[1]);
                        // BUG: the effect starts where the debris started (debris->transform), not at place, which is worked out for nothing.
                        RS_eventPlayFromHitAtPlace(&transform, &message, &debris_hit, "VFX_debrisHitsWorld");
                        velocity.RS_scale(0.3f);
                        RS_randDirectionNear(&velocity, &velocity, 5.0f);
                        particle->position.RS_addScaled(velocity, seconds);
                        if (life_time > 1.0f)
                            RS_storeShort(particle->life_time, 1.0f, 7);
                        if (particle->spin_speed > 0.0f)
                            particle->spin_speed = RS_randRange(40.0f, 80.0f);
                    } else if (particle->bounces-- == 0) {
                        if (die_after_bounce || !particle->is_round)
                            return RS_removePiece(this, particle);
                        particle->speed = 0.0f;
                    } else {
                        particle->position = hit.position;
                        if (!(particle->collision & DEBRIS_IN_WATER)) {
                            RS_onBounce(particle, &hit, &velocity);
                            RS_randDirectionNear(&velocity, &velocity, 5.0f);
                        } else {
                            RS_randDirectionNear(&velocity, &velocity, 1.0f);
                        }
                        RS_vec3Reflect(&velocity, &hit.normal_2, &velocity);
                        RS_vec3Cross(&direction, &hit.normal_2, &velocity);

                        float length = RS_vec3Length(&direction);

                        if (length > 0.000001f) {
                            direction.RS_scale(1.0f / length);
                            RS_STORE_PACKED_VECTOR(particle->spin_axis, direction);
                        }
                        velocity.RS_scale(bounce_friction_scale);
                        particle->spin_speed *= bounce_spin_decay;
                        particle->position.RS_addScaled(velocity, (1.0f - hit.fraction) * seconds);
                        velocity.RS_setBehind(velocity, gravity, seconds);
                        particle->speed = RS_vec3Normalize(&velocity);
                    }
                } else {
                    particle->position.RS_addScaled(velocity, seconds);
                    velocity.RS_setBehind(velocity, gravity, seconds);
                    particle->speed = RS_vec3Normalize(&velocity);
                }
            } else {
                particle->position.RS_addScaled(velocity, seconds);
                velocity.RS_setBehind(velocity, gravity, seconds);
                particle->speed = RS_vec3Normalize(&velocity);
            }
            RS_STORE_PACKED_VECTOR(particle->direction, velocity);
            if (particle->position.u.values[1] < height_min)
                return RS_removePiece(this, particle);
        }

        Vec3 axis;
        Quaternion turn;

        RS_LOAD_PACKED_VECTOR(axis, particle->spin_axis);
        if (particle->spin_speed < 0.0f)
            RS_quatFromUnitAxisDeg(&turn, &axis, particle->speed * 2.0f * seconds);
        else
            RS_quatFromUnitAxisDeg(&turn, &axis, particle->spin_speed * seconds);
        RS_LOAD_PACKED_VECTOR(axis, particle->axis_a);
        RS_vec3RotateByQuat(&axis, &axis, &turn);
        if (current_game->frame & 1)
            fn_8003EEF8(&axis);
        RS_STORE_PACKED_VECTOR(particle->axis_a, axis);
        RS_LOAD_PACKED_VECTOR(axis, particle->axis_b);
        RS_vec3RotateByQuat(&axis, &axis, &turn);
        if (!(current_game->frame & 1))
            fn_8003EEF8(&axis);
        RS_STORE_PACKED_VECTOR(particle->axis_b, axis);

        float age = RS_loadShort(particle->age, 7);

        age += seconds;
        RS_storeShort(particle->age, age, 7);
        if (age >= speed_decay_after_time && age <= speed_decay_up_to_time && particle->speed > speed_decay_minimum) {
            particle->speed -= speed_decay * seconds;
            if (particle->speed < speed_decay_minimum)
                particle->speed = speed_decay_minimum;
        }
        if (trail)
            trail->transform.position = particle->position;
    }
    return 1;
}

// Draws a piece of the older debris, if the camera can see it.
void FXPDLDebris::RS_drawParticle(void *data, u8 **)
{
    DebrisParticle *particle = (DebrisParticle *)data;
    float size = RS_loadShort(particle->size, 7);

    if (!RS_sphereInView(&particle->position, debris_models.radius[(signed char)particle->model] * size, &current_view->camera->planes))
        return;

    Matrix34 matrix;
    Vec3 axis_a;
    Vec3 axis_b;
    Vec3 axis_c;

    RS_LOAD_PACKED_VECTOR(axis_a, particle->axis_a);
    RS_LOAD_PACKED_VECTOR(axis_b, particle->axis_b);
    RS_vec3Cross(&axis_c, &axis_a, &axis_b);
    RS_mtxFromAxesScaled(matrix, &axis_a, &axis_b, &axis_c, &particle->position, size);

    float life_time = RS_loadShort(particle->life_time, 7);
    u8 alpha = life_time > fade_out ? 255 : (u8)(life_time / fade_out * 255.0f);

    RS_constantColorSetAlpha(0, alpha);

    PSMTXConcat(matrix, current_view->camera->view_matrix[0], matrix);
    GXLoadPosMtxImm(matrix, 0);
    GXLoadNrmMtxImm(matrix, 0);

    const ModelDisplayList &display_list = debris_models.bundle->parts[(signed char)particle->model].batch->display_list;

    RS_callDisplayList(display_list.commands, display_list.size);
}

// Works out how much of the older debris a model falls apart into. Returns how many pieces, 0: none.
int RS_shapeDebrisCountPieces(R3Object *object, const FXPARAM_ShapeDebris *settings, PlacedVolume **volumes, int *volume_count, float *total_volume,
                              float *max_scale)
{
    Transform box; // its velocity is half the size
    float box_volume;

    if (object->RS_calcBox(&box))
        box_volume = box.velocity.u.values[0] * box.velocity.u.values[1] * box.velocity.u.values[2] * 8.0f;
    else
        box_volume = -1.0f;

    int box_count;
    int sphere_count;

    *volumes = RS_fxModelVolumes(&box_count, &sphere_count, total_volume, &object->transform, object->model_handle, 0.0f);
    *volume_count = box_count + sphere_count;
    if (*volume_count == 0)
        return 0;

    if (*total_volume > box_volume && box_volume > 0.0f)
        *total_volume = box_volume;

    float piece_volume = settings->particleVolumeInM3 * (settings->size * settings->sizeMaxMul);
    int count = fn_8003E6C4(*total_volume / piece_volume);

    if (settings->sizeOfPool < count)
        count = settings->sizeOfPool;
    count = (count + 32) & ~31; // PDLBits come in groups of 32; always at least one more than needed
    if (count * piece_volume >= *total_volume)
        *max_scale = 0.0f;
    else
        *max_scale = *total_volume / (count * piece_volume);
    if (*max_scale > settings->sizeUpscaleMax)
        *max_scale = settings->sizeUpscaleMax;
    *max_scale += 1.0f;
    return count;
}

// Fills the volumes of an object with pieces of the older debris, all of them at once: the bigger a volume, the more pieces come out of it.
void FXPDLDebris::RS_fillVolumes(const FXPARAM_ShapeDebris *settings, const Vec3 *velocity, const PlacedVolume *volumes, int volume_count,
                                 float total_volume, float piece_volume, float max_scale, int min_one_per_volume, const PDLDomainValue *boost)
{
    int number = 0;
    float density = (unsigned int)particle_room / total_volume;

    RS_setPackedFormats();
    if (!volumes || !volume_count)
        return;

    for (int i = 0; i < volume_count; i++, volumes++) {
        if (volumes->volume < 0.0001f)
            continue;

        int count = fn_8003E69C(volumes->volume * density);

        if (count == 0 && min_one_per_volume)
            count = 1;
        if (count <= 0)
            continue;

        // The fewer pieces a volume gets, the bigger they are.
        float scale = count * piece_volume / volumes->volume;

        if (scale >= 1.0f)
            scale = 1.0f;
        else if (scale > 0.0f)
            scale = 1.0f / scale;
        else
            scale = 1.0f;
        scale = RS_clamp(scale, 1.0f, max_scale);

        while (count-- > 0) {
            DebrisParticle *particle = (DebrisParticle *)RS_addParticle();

            if (!particle)
                continue;

            Vec3 vector; // its place in the volume, then its velocity, and then an axis

            switch (volumes->kind) {
            case PLACED_BOX:
                vector.u.values[0] = RS_randRange(-1.0f, 1.0f);
                vector.u.values[1] = RS_randRange(-1.0f, 1.0f);
                vector.u.values[2] = RS_randRange(-1.0f, 1.0f);
                vector.RS_multiply(volumes->half_size);
                RS_GET_PLACE_IN_BOX(particle->position, *volumes, vector)
                break;
            case PLACED_SPHERE:
                RS_randDirection(&vector);
                particle->position.RS_setAlong(volumes->center, vector, RS_randFloat());
                break;
            }

            directions.RS_getRandomVelocity(&vector, 0);
            if (RS_randIntMax(100) < 20)
                vector.RS_scale(4.0f);
            if (current_game->has_gravity)
                vector.u.values[1] += boost->RS_getRandom();
            vector.RS_add(*velocity);
            particle->speed = RS_vec3Normalize(&vector);
            RS_STORE_PACKED_VECTOR(particle->direction, vector);

            RS_storeShort(particle->size, settings->size * RS_randIntRange(settings->sizeMinMul,
                settings->sizeMaxMul) * scale * size_scale, 7);
            // BUG: the second number is the lifeTimeRndAdd of the settings, but it is used as the highest life time and not added to the first.
            RS_storeShort(particle->life_time, RS_randRange(new_life_time, new_life_time_random), 7);
            particle->age = 0;
            if (settings->usesSmallModels) {
                particle->model = RS_randIntMax(6) + 7;
                particle->is_round = 1;
            } else {
                particle->model = RS_randIntMax(6);
                particle->is_round = 0;
            }

            Vec3 axis_b;

            RS_randDirection(&vector);
            RS_STORE_PACKED_VECTOR(particle->spin_axis, vector);
            RS_SET_SPIN_SPEED(particle, spin_by_speed, 1.0f, spin_speed.RS_getRandom());
            RS_randDirection(&vector);
            RS_vec3Perpendicular(&axis_b, &vector);
            RS_STORE_PACKED_VECTOR(particle->axis_a, vector);
            RS_STORE_PACKED_VECTOR(particle->axis_b, axis_b);

            switch ((signed char)particle->model) {
            case 2:
            case 3:
                particle->is_round = 1;
            case 8:
            case 12:
            case 13:
                if (RS_randIntMax(100) < trail_percentages[0]) {
                    flags |= PDLSYS_MAKES_OTHERS;
                    particle->trail = RS_fxSpawnFireSmokeAt(&particle->position,
                                                            (const FXPARAM_FIRE_SMOKE *)RS_chooseSettings(trail_params[0],
                                                                &trail_kind), 1);
                    flags &= ~PDLSYS_MAKES_OTHERS;
                    break;
                }
            default:
                particle->trail = -1;
                break;
            }

            if (bounce_every > 0 && ++number % bounce_every == 0) {
                particle->collision = DEBRIS_COLLIDES;
                particle->bounces = RS_randIntRange(bounces_min, bounces_max);
            } else {
                particle->collision = 0;
                particle->bounces = 0;
            }
            particle->mark_delay = create_marks ? 1 : 0;
            DCStoreRange(particle, particle_size);
        }
    }
}

// Makes the debris of an object.
void RS_fxSpawnDebris(R3Object *object, const EffectPlace *, const FXPARAM_Debris *params)
{
    int id;

    if (params->usesHitSettings)
        id = RS_pdlCreate<FXPDLDebrisWithClsn>(16, 6, params->sizeOfPool);
    else
        id = RS_pdlCreate<FXPDLDebris>(16, 6, params->sizeOfPool);

    FXPDLDebris *debris = dynamic_cast<FXPDLDebris *>(PDLManager::RS_getPtrById(id));

    if (!debris)
        return;

    Transform transform = object->transform;

    debris->RS_setPlace(&transform);
    if (params->pProtected)
        debris->flags |= PDLSYS_FLAG_REALLY_DELETE_PROTECTED;
    debris->emit_count = RS_randIntRange(params->numParticlesMin, params->numParticlesMax);
    debris->emit_rate = params->releasePerSecMin != 0.0f ? params->releasePerSecMin : 1000000.0f;
    debris->emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
    debris->emit_rate_decrease = debris->emit_rate_decrease_decrease = 0.0f;
    debris->new_life_time = params->lifeTimeMin;
    debris->new_life_time_random = params->lifeTimeMax - params->lifeTimeMin;
    debris->directions.RS_setAngles(0.0f, params->emitAngleMax, 0.0f, params->emitAngleMax);
    debris->directions.RS_setSpeed(params->speedMin, params->speedMax - params->speedMin);
    debris->gravity.RS_set(0.0f, current_game->has_gravity ? params->gravity : 0.0f, 0.0f);
    debris->bounce_friction_scale = 0.4f;
    debris->bounce_spin_decay = 0.9f;
    debris->size.RS_set(params->sizeMin, params->sizeMax);
    debris->spin_speed.RS_set(params->spinDegPerSecMin, params->spinDegPerSecMax);
    debris->spin_by_speed = 0;
    debris->trail_percentages[0] = params->fireSmokeTrailPercentage;
    debris->trail_params[0] = params->fireSmokeParam;
    debris->trail_percentages[1] = params->fireTrailPercentage;
    debris->trail_params[1] = params->fireTrailParam;
    debris->trail_percentages[2] = params->smokeTrailPercentage;
    debris->trail_params[2] = params->smokeTrailParam;
    debris->use_emit_shape = params->useEmitShape;
    if (debris->use_emit_shape) {
        debris->emit_outward_only = params->emitOutwardOnly;
        debris->positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
        debris->positions.RS_setHeight(params->emitHeightMin, params->emitHeightMax);
    }

    if (!current_game->in_space
        && RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &debris->height_min, 0))
        debris->height_min = debris->height_min - 200.0f;
    else
        debris->height_min = -10000.0f;
    debris->fade_out = params->fadeOutWhenLifeBelow;
    debris->light_radius = params->lightEmitterCollectRadius;
    debris->speed_decay_after_time = current_game->has_gravity ? params->speedDecayGravAfterTime : params->speedDecayAfterTime;
    debris->speed_decay_up_to_time = current_game->has_gravity ? params->speedDecayGravUpToTime : params->speedDecayUpToTime;
    debris->speed_decay_minimum = current_game->has_gravity ? params->speedDecayGravMinSpeedThreshold : params->speedDecayMinSpeedThreshold;
    debris->speed_decay = current_game->has_gravity ? params->speedDecayGravPerSecond : params->speedDecayPerSecond;

    if (params->usesHitSettings) {
        FXPDLDebrisWithClsn *hitting_debris = (FXPDLDebrisWithClsn *)debris;

        hitting_debris->end_height = params->endHeight;
        hitting_debris->hit_height = params->hitHeight;
        hitting_debris->hits_when_falling = params->hitsWhenFalling;
        hitting_debris->hit_event = params->hitEventName;
        hitting_debris->stays_after_hit = params->staysAfterHit;
    }

    RS_pdlSetData(id, params);
    if (params->preRollSec > 0.0f)
        debris->RS_preRoll(params->preRollSec, params->preRollSec);
}

// Which of the two kinds of marks the pieces leave.
inline unsigned char RS_getMarkKind(const FXPARAM_ShapeDebris *params) { return params->markType != false; }

// Makes the debris of an object from its shape: it comes out of all the volumes that its model consists of.
void RS_fxSpawnShapeDebris(R3Object *object, const EffectPlace *place, const FXPARAM_ShapeDebris *params)
{
    PlacedVolume *volumes;
    int volume_count;
    float total_volume;
    float scale;
    int pool_size = RS_shapeDebrisCountPieces(object, params, &volumes, &volume_count, &total_volume, &scale);

    if (!pool_size)
        return;

    int id = RS_pdlCreate<FXPDLDebris>(16, 6, pool_size);
    FXPDLDebris *debris = dynamic_cast<FXPDLDebris *>(PDLManager::RS_getPtrById(id));

    if (!debris)
        return;

    Transform transform;

    if (object) {
        transform = object->transform;
    } else if (place->message && place->message->hit) {
        transform.position = place->message->hit->position;
        transform.rotation[1] = place->message->hit->normal_2;
        transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
        RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
        transform.velocity.RS_clear();
        transform.speed = 0.0f;
        transform.scale = 1.0f;
    } else if (place->transform) {
        transform = *place->transform;
        transform.velocity.RS_clear();
        transform.speed = 0.0f;
        transform.scale = 1.0f;
    }

    debris->RS_setPlace(&transform);
    if (params->pProtected)
        debris->flags |= PDLSYS_FLAG_REALLY_DELETE_PROTECTED;
    debris->emit_count = 0;
    debris->emit_rate = debris->emit_rate_random = 0.0f;
    debris->emit_rate_decrease = debris->emit_rate_decrease_decrease = 0.0f;
    debris->new_life_time = params->lifeTimeMin;
    debris->new_life_time_random = params->lifeTimeRndAdd;
    debris->directions.RS_setAngles(0.0f, 180.0f, 0.0f, 180.0f);
    debris->directions.RS_setSpeed(params->speedMin, params->speedMax - params->speedMin);
    debris->gravity.RS_set(0.0f, current_game->has_gravity ? params->gravity : 0.0f, 0.0f);
    debris->bounce_friction_scale = params->bounceFrictionScale;
    debris->bounce_spin_decay = params->bounceSpinDecay;
    debris->size.RS_set(params->size * params->sizeMinMul * scale, params->size * params->sizeMaxMul * scale);
    debris->spin_speed.RS_set(params->spinDegPerSecMin, params->spinDegPerSecMax);
    debris->spin_by_speed = params->spinBySpeed;
    debris->trail_percentages[0] = params->fireSmokeTrailPercentage;
    debris->trail_params[0] = params->fireSmokeParam;
    debris->trail_percentages[1] = params->fireTrailPercentage;
    debris->trail_params[1] = params->fireTrailParam;
    debris->trail_percentages[2] = params->smokeTrailPercentage;
    debris->trail_params[2] = params->smokeTrailParam;
    debris->use_emit_shape = 0;
    debris->fade_out = params->fadeOutWhenLifeBelow;
    debris->light_radius = params->lightEmitterCollectRadius;
    debris->speed_decay_after_time = current_game->has_gravity ? params->speedDecayGravAfterTime : params->speedDecayAfterTime;
    debris->speed_decay_up_to_time = current_game->has_gravity ? params->speedDecayGravUpToTime : params->speedDecayUpToTime;
    debris->speed_decay_minimum = current_game->has_gravity ? params->speedDecayGravMinSpeedThreshold : params->speedDecayMinSpeedThreshold;
    debris->speed_decay = current_game->has_gravity ? params->speedDecayGravPerSecond : params->speedDecayPerSecond;
    RS_pdlSetData(id, params);

    if (!current_game->in_space
        && RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &debris->height_min, 0))
        debris->height_min = debris->height_min - 200.0f;
    else
        debris->height_min = -10000.0f;

    PDLDomainValue speeds;
    speeds.RS_set(params->verticalBoostMin, params->verticalBoostMax);
    Vec3 velocity;

    // BUG: object can be 0 (above, the place counts then), but here its speed is read anyway.
    velocity.RS_setScaled(object->transform.velocity, params->parentObjSpeedScale);
    debris->bounce_every = params->bounceEvery;
    debris->bounces_min = params->minBounces;
    debris->bounces_max = params->maxBounces;
    debris->die_after_bounce = params->collWith3do;
    debris->create_marks = params->createMarks;
    debris->mark_kind = RS_getMarkKind(params);
    debris->mark_scale = params->markScale;
    debris->mark_color_a = &params->markColors.from;
    debris->mark_color_b = &params->markColors.to;
    debris->mark_duration = params->markDuration;
    debris->size_scale = scale;
    debris->RS_fillVolumes(params, &velocity, volumes, volume_count, total_volume, params->particleVolumeInM3, params->sizeUpscaleMax,
                           params->minOf1perVolume, &speeds);
}

// Constructor of the effect for the pieces of debris that other code asks for one by one. It has no settings, so the values that all pieces share are set here.
FXPDLDebris::FXPDLDebris(int max_particles) : PDLSystem(sizeof(DebrisParticle), max_particles)
{
    trail_params[0] = 0;
    flags |= PDLSYS_DRAWS_EACH | PDLSYS_CAN_BE_DELETED | PDLSYS_HAS_DRAW_UPDATE;
    trail_kind = -1;
}

FXPDLDebrisManager::FXPDLDebrisManager(int max_particles) : FXPDLDebris(max_particles)
{
    flags |= PDLSYS_IS_PROTECTED | PDLSYS_IGNORES_ROOMS;
    emit_rate = 0.0f;
    emit_rate_random = 0.0f;
    emit_rate_decrease = 0.0f;
    emit_rate_decrease_decrease = 0.0f;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = -1;
    bounce_friction_scale = 0.5f;
    bounce_spin_decay = 0.9f;
    bounce_every = 5;
    bounces_min = 1;
    bounces_max = 1;
    die_after_bounce = 1;
    mark_kind = 0;
    mark_scale = 0.3f;
    mark_duration = 2.0f;
    mark_color_a = &debris_mark_color_a;
    mark_color_b = &debris_mark_color_b;
    height_min = RS_fxGetLowestHeight();
    fade_out = 0.5f;
    light_radius = current_game->has_no_landscape ? 50.0f : 10.0f;
    speed_decay_up_to_time = 1e37f;
    speed_decay_after_time = 1e37f;
    speed_decay = 0.0f;
    speed_decay_minimum = 0.0f;
    next_color = 0;
}

inline float RS_randBetween(float low, float high) { return low == high ? low : RS_randRange(low, high); }

// Adds a piece of debris, if there is room.
void FXPDLDebrisManager::RS_addPiece(const DebrisPiece *piece)
{
    DebrisParticle *particle = (DebrisParticle *)RS_newParticle();

    if (!particle)
        return;

    Vec3 axis_a;
    Vec3 axis_b;
    float value; // one variable for all of them

    particle->trail = -1;
    particle->position = piece->position;
    RS_randDirection(&axis_a);
    RS_vec3Perpendicular(&axis_b, &axis_a);
    RS_STORE_PACKED_VECTOR(particle->axis_a, axis_a);
    RS_STORE_PACKED_VECTOR(particle->axis_b, axis_b);
    RS_randDirection(&axis_a);
    RS_STORE_PACKED_VECTOR(particle->spin_axis, axis_a);
    particle->spin_speed = RS_randRange(200.0f, 400.0f);
    RS_STORE_PACKED_VECTOR(particle->direction, piece->velocity);
    particle->speed = RS_randBetween(piece->speed_min, piece->speed_max);
    value = RS_randBetween(piece->life_time_min, piece->life_time_max);
    RS_storeShort(particle->life_time, value, 7);
    particle->age = 0;
    value = RS_randBetween(piece->size_min, piece->size_max);
    RS_storeShort(particle->size, value, 7);

    if (piece->color) {
        colors[next_color] = *piece->color;
        particle->color = next_color;
        next_color = (next_color + 1) % 64;
    } else {
        particle->color = 255;
    }
    if (piece->bounces) {
        particle->bounces = 255;
        particle->collision = DEBRIS_COLLIDES;
        particle->mark_delay = 1;
    } else {
        particle->bounces = 0;
        particle->collision = DEBRIS_COLLIDES;
        particle->mark_delay = 0;
    }
    particle->model = RS_randIntRange(piece->first_model, piece->last_model);
    particle->is_round = 0;
    if (piece->has_trail) {
        flags |= PDLSYS_MAKES_OTHERS;
        particle->trail = RS_fxSpawnFireBurstAt(&particle->position, &fxparam_debris_fire_trail01, 0, 0.0f);
        flags &= ~PDLSYS_MAKES_OTHERS;
    }
    DCStoreRange(particle, particle_size);
}

// Moves a piece of debris that can start an effect of its own where it hits something, for one frame. Returns whether it stays.
int FXPDLDebrisWithClsn::RS_updateParticle(void *data, float seconds)
{
    DebrisParticle *particle = (DebrisParticle *)data;

    if (!FXPDLDebris::RS_updateParticle(data, seconds))
        return 0;
    if (particle->position.u.values[1] < end_height) {
        if (trail)
            trail->RS_stopEmitting();
        return 0;
    }

    if (particle->speed > 0.0f && (!hits_when_falling || particle->direction.y < 0) && particle->position.u.values[1] < hit_height) {
        Vec3 direction;
        GroundHit hit;
        int flags = 28;

        RS_LOAD_PACKED_VECTOR(direction, particle->direction);
        RS_vec3Normalize(&direction);

        float distance = particle->speed * seconds;

        if (distance > 0.01f && RS_collideSweepRef(particle->position, direction, distance, 0.0f, flags, &hit, 0, 0, 0, 0)) {
            if (hit_event) {
                Message message;

                this->flags |= PDLSYS_MAKES_OTHERS;
                message.RS_setHit(-1, 0, -1, 0, 0, 0, &hit);
                RS_eventPlayFromHitAtObject(0, &message, hit_event);
                this->flags &= ~PDLSYS_MAKES_OTHERS;
                RS_setPackedFormats(); // the effect may have changed the formats
            }
            if (!stays_after_hit) {
                if (trail)
                    trail->RS_stopEmitting();
                return 0;
            }
            particle->speed = 0.0f;
        }
    }
    return 1;
}

// Sets up the pieces of an asteroid from their settings.
void FXPDLAsteroidDebris::RS_init(const FXPARAM_ASTEROID_DEBRIS *params)
{
    emit_count = RS_randIntRange(params->numDebrisMin, params->numDebrisMax);
    emit_rate = params->bitsPerSecondMin != 0.0f ? params->bitsPerSecondMin : 1000000.0f;
    emit_rate_random = params->bitsPerSecondMax - params->bitsPerSecondMin;
    emit_rate_decrease_decrease = 0.0f;
    emit_rate_decrease = 0.0f;
    new_life_time = params->lifeTimeMin;
    new_life_time_random = params->lifeTimeMax - params->lifeTimeMin;

    directions.RS_setAngles(0.0f, params->emitAngle, 0.0f, params->emitAngle);
    directions.RS_setSpeed(params->speedMin, params->speedMax - params->speedMin);
    size.RS_set(params->sizeMin, params->sizeMax);
    spin_speed.RS_set(params->spinDegPerSecMin, params->spinDegPerSecMax);
    model_count = params->maxModelIndex > 6 ? 6 : params->maxModelIndex;
    emit_outward_only = params->emitOutwardOnly;
    positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
    cylindrical = params->cylindrical;
    if (cylindrical)
        positions.RS_setHeight(params->emitHeightMin, params->emitHeightMax);
    fade_out = params->fadeOutWhenLifeBelow;
    light_radius = params->lightEmitterCollectRadius;
    speed_decay_after_time = current_game->has_gravity ? params->speedDecayGravAfterTime : params->speedDecayAfterTime;
    speed_decay_up_to_time = current_game->has_gravity ? params->speedDecayGravUpToTime : params->speedDecayUpToTime;
    speed_decay_min = current_game->has_gravity ? params->speedDecayGravMinSpeedThreshold : params->speedDecayMinSpeedThreshold;
    speed_decay = current_game->has_gravity ? params->speedDecayGravPerSecond : params->speedDecayPerSecond;
    colors[0] = params->color;

    int part;

    switch (RS_fxGetLevel(&part)) {
    case LEVEL_NUMBER_COOP_04_MAW:
        colors[0].r = 142;
        colors[0].g = 130;
        colors[0].b = 130;
        colors[0].a = 255;
        break;
    case LEVEL_NUMBER_COOP_12_ASTEROIDS:
        colors[0].r = 142;
        colors[0].g = 121;
        colors[0].b = 105;
        colors[0].a = 255;
        break;
    }

    for (int i = 1; i < 16; i++) {
        colors[i] = colors[0];
        RS_fxColorRandomize(&colors[i], 0.02f, 0.04f, 0.1f);
    }
}

// Sets up a new piece of an asteroid: its place, speed, size, model, color and how it turns.
void FXPDLAsteroidDebris::RS_emit(void *data)
{
    AsteroidDebrisParticle *particle = (AsteroidDebrisParticle *)data;
    Vec3 axis_a;
    short speed;

    positions.RS_getRandomPoint(&particle->position);
    particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &speed, matrix,
                                                             emit_outward_only ? &particle->position : 0);
    PSMTXMultVec(&particle->position, matrix, &particle->position);

    Vec3 axis_b;

    particle->size = size.RS_getRandom();
    particle->age = 0;
    RS_storeShort(particle->life_time, life_time, 7);
    particle->model = RS_randIntMax(model_count - 1);
    particle->color = RS_randIntMax(15);

    RS_randDirection(&axis_a);
    RS_STORE_PACKED_VECTOR(particle->spin_axis, axis_a);
    particle->spin_speed = spin_speed.RS_getRandom();
    RS_randDirection(&axis_a);
    RS_vec3Perpendicular(&axis_b, &axis_a);
    RS_STORE_PACKED_VECTOR(particle->axis_a, axis_a);
    RS_STORE_PACKED_VECTOR(particle->axis_b, axis_b);
}

// Moves a piece of an asteroid for one frame: it flies straight on, tumbles and gets slower. Returns whether it stays.
int FXPDLAsteroidDebris::RS_updateParticle(void *data, float seconds)
{
    AsteroidDebrisParticle *particle = (AsteroidDebrisParticle *)data;
    float life_time = RS_loadShort(particle->life_time, 7);

    life_time -= seconds;
    RS_storeShort(particle->life_time, life_time, 7);
    if (life_time < 0.0f)
        return 0;

    Vec3 axis; // at first how fast it flies
    Quaternion turn;

    RS_LOAD_PACKED_VECTOR(axis, particle->direction);
    axis.RS_scale(particle->speed);
    particle->position.RS_addScaled(axis, seconds);

    float speed = RS_vec3Normalize(&axis);

    particle->speed = speed;
    RS_STORE_PACKED_VECTOR(particle->direction, axis);

    RS_LOAD_PACKED_VECTOR(axis, particle->spin_axis);
    if (particle->spin_speed < 0.0f)
        RS_quatFromUnitAxisDeg(&turn, &axis, speed * 2.0f * seconds);
    else
        RS_quatFromUnitAxisDeg(&turn, &axis, particle->spin_speed * seconds);
    RS_LOAD_PACKED_VECTOR(axis, particle->axis_a);
    RS_vec3RotateByQuat(&axis, &axis, &turn);
    if (current_game->frame & 1)
        fn_8003EEF8(&axis);
    RS_STORE_PACKED_VECTOR(particle->axis_a, axis);
    RS_LOAD_PACKED_VECTOR(axis, particle->axis_b);
    RS_vec3RotateByQuat(&axis, &axis, &turn);
    if (!(current_game->frame & 1))
        fn_8003EEF8(&axis);
    RS_STORE_PACKED_VECTOR(particle->axis_b, axis);

    float age = RS_loadShort(particle->age, 7);

    age += seconds;
    RS_storeShort(particle->age, age, 7);
    if (age >= speed_decay_after_time && age <= speed_decay_up_to_time && particle->speed > speed_decay_min)
        particle->speed -= speed_decay * seconds;
    return 1;
}

// Draws a piece of an asteroid, if the camera can see it.
void FXPDLAsteroidDebris::RS_drawParticle(void *data, u8 **)
{
    AsteroidDebrisParticle *particle = (AsteroidDebrisParticle *)data;

    if (!RS_sphereInView(&particle->position, debris_models.radius[particle->model + DEBRIS_FIRST_ASTEROID] * particle->size,
                         &current_view->camera->planes))
        return;

    Matrix34 matrix;
    Vec3 axis_a;
    Vec3 axis_b;
    Vec3 axis_c;

    RS_LOAD_PACKED_VECTOR(axis_a, particle->axis_a);
    RS_LOAD_PACKED_VECTOR(axis_b, particle->axis_b);
    RS_vec3Cross(&axis_c, &axis_a, &axis_b);
    RS_mtxFromAxesScaled(matrix, &axis_a, &axis_b, &axis_c, &particle->position, particle->size);

    float life_time = RS_loadShort(particle->life_time, 7);
    u8 alpha = life_time > fade_out ? 255 : (u8)(life_time / fade_out * 255.0f);

    colors[particle->color].a = alpha;
    RS_constantColorSet(0, &colors[particle->color]);

    PSMTXConcat(matrix, current_view->camera->view_matrix[0], matrix);
    GXLoadPosMtxImm(matrix, 0);
    GXLoadNrmMtxImm(matrix, 0);

    const ModelDisplayList &display_list = debris_models.bundle->parts[particle->model + DEBRIS_FIRST_ASTEROID].batch->display_list;

    RS_callDisplayList(display_list.commands, display_list.size);
}

// Fills the volumes of an object with pieces of debris, all of them at once: the bigger a volume, the more pieces come out of it.
void FXPDLNewDebris::RS_fillVolumes(const PlacedVolume *volumes, int volume_count, float total_volume, float max_scale, Matrix34 matrix)
{
    emitted_count = 0;

    float density = emit_count / total_volume;

    RS_setPackedFormats();
    for (int i = 0; i < volume_count; i++, volumes++) {
        if (volumes->volume < 0.0001f)
            continue;

        int count = fn_8003E69C(volumes->volume * density);

        if (count == 0 && settings->minOf1perVolume)
            count = 1;
        if (count <= 0)
            continue;

        // The fewer pieces a volume gets, the bigger they are.
        float scale = count * settings->particleVolumeInM3 / volumes->volume;

        if (scale >= 1.0f)
            scale = 1.0f;
        else if (scale > 0.0f)
            scale = 1.0f / scale;
        else
            scale = 1.0f;
        scale = RS_clamp(scale, 1.0f, max_scale);

        while (count-- > 0) {
            DebrisParticle *particle = (DebrisParticle *)RS_addParticle();

            if (!particle)
                continue;

            Vec3 vector; // its place in the volume, then its velocity, and then an axis

            switch (volumes->kind) {
            case PLACED_BOX:
                vector.u.values[0] = RS_randRange(-1.0f, 1.0f);
                vector.u.values[1] = RS_randRange(-1.0f, 1.0f);
                vector.u.values[2] = RS_randRange(-1.0f, 1.0f);
                vector.RS_multiply(volumes->half_size);
                RS_GET_PLACE_IN_BOX(particle->position, *volumes, vector)
                break;
            case PLACED_SPHERE:
                RS_randDirection(&vector);
                particle->position.RS_setAlong(volumes->center, vector, RS_randFloat());
                break;
            }

            directions.RS_getRandomVelocity(&vector, 0);
            if (matrix)
                fn_8003E8E0(&vector, matrix, &vector);
            if (current_game->has_gravity)
                vector.u.values[1] += settings->verticalBoost
                    * RS_randIntRange(settings->verticalBoostMinMul, settings->verticalBoostMaxMul);
            vector.RS_add(emitter_velocity);
            particle->speed = RS_vec3Normalize(&vector);
            RS_STORE_PACKED_VECTOR(particle->direction, vector);

            RS_storeShort(particle->size, settings->size * RS_randIntRange(settings->sizeMinMul,
                settings->sizeMaxMul) * scale, 7);
            RS_storeShort(particle->life_time, new_life_time + RS_randFloatMax(new_life_time_random), 7);
            particle->age = 0;
            RS_chooseModel(particle);

            Vec3 axis_b;

            RS_randDirection(&vector);
            RS_STORE_PACKED_VECTOR(particle->spin_axis, vector);
            particle->spin_speed = settings->spinBySpeedScale > 0.0f ? -settings->spinBySpeedScale : RS_randRange(settings->spinDegPerSecMin,
                settings->spinDegPerSecMax);
            RS_randDirection(&vector);
            RS_vec3Perpendicular(&axis_b, &vector);
            RS_STORE_PACKED_VECTOR(particle->axis_a, vector);
            RS_STORE_PACKED_VECTOR(particle->axis_b, axis_b);

            particle->trail = -1;
            if (particle->is_round) {
                int chance = RS_randIntMax(100);

                if (chance < settings->fireSmokeTrailPercentage) {
                    flags |= PDLSYS_MAKES_OTHERS;
                    particle->trail = RS_fxSpawnFireSmokeAt(&particle->position,
                        (const FXPARAM_FIRE_SMOKE *)RS_chooseSettings(settings->fireSmokeParam, &trail_kind), 1);
                    flags &= ~PDLSYS_MAKES_OTHERS;
                } else if (chance < settings->fireTrailPercentage) {
                    Transform place;

                    flags |= PDLSYS_MAKES_OTHERS;

                    EffectPlace effect_place(&place);

                    RS_transformReset(&place);
                    place.position = particle->position;
                    particle->trail = RS_fxSpawnFireBurst(0, &effect_place,
                                                          (const FXPARAM_FireBurst *)RS_chooseSettings(settings->fireTrailParam,
                                                              0), 0, 0, 0.0f);
                    flags &= ~PDLSYS_MAKES_OTHERS;
                } else if (chance < settings->smokeTrailPercentage) {
                    // UNUSED: a trail of smoke has settings, but nothing is made from them.
                    flags &= ~PDLSYS_MAKES_OTHERS;
                }

                PDLSystem *trail = PDLManager::RS_getPtrById(particle->trail);

                if (trail)
                    trail->RS_setMovedFromOutside(1);
            }

            emitted_count++;
            if (((current_game->has_gravity && settings->bounceEvery > 0) || settings->collWith3do)
                && emitted_count == emitted_count / (unsigned int)settings->bounceEvery * settings->bounceEvery) {
                particle->collision = DEBRIS_COLLIDES;
                particle->bounces = RS_randIntRange(settings->minBounces, settings->maxBounces);
            } else {
                particle->collision = 0;
                particle->bounces = 0;
            }
            particle->event_chance = 64;
            particle->mark_delay = settings->createMarks ? 1 : 0;
            DCStoreRange(particle, particle_size);
            if (emitted_count >= (unsigned int)emit_count)
                return;
        }
    }
}

// Sets up new debris from its settings: where it starts, the ways and the speeds of its pieces, and their color. The pieces come out of the volumes of an object, all of
// them at once, or out of a cylinder.
void FXPDLNewDebris::RS_init(R3Object *object, const EffectPlace *place, const FXPARAM_FinalDebris *settings, int count, const PlacedVolume *volumes,
                             int volume_count, int sets_data, float total_volume, float max_scale)
{
    if (sets_data)
        PDLSystem::RS_setOwnData(settings);
    this->settings = settings;
    if (settings->pProtected)
        flags |= PDLSYS_FLAG_REALLY_DELETE_PROTECTED;

    if (object) {
        transform = object->transform;
    } else if (place->message && place->message->hit) {
        transform.position = place->message->hit->position;
        transform.rotation[1] = place->message->hit->normal_2;
        transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
        RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
        transform.velocity.RS_clear();
        transform.scale = 1.0f;
        transform.speed = 0.0f;
        if (this->settings->pAttached && place->owner != -1) {
            R3Object *owner = RS_handleToObject(place->owner);

            if (owner) {
                transform.speed = owner->transform.speed;
                transform.velocity = owner->transform.velocity;
            }
        }
    } else if (place->transform) {
        transform = *place->transform;
        transform.velocity.RS_clear();
        transform.speed = 0.0f;
        transform.scale = 1.0f;
    }
    RS_transformMoveLocal(&transform, &this->settings->pOffset);

    emitter_velocity.RS_setScaled(transform.velocity, this->settings->parentObjSpeedScale);
    new_life_time = this->settings->lifeTimeMin;
    new_life_time_random = this->settings->lifeTimeMax - this->settings->lifeTimeMin;

    odds = 0;
    odds += this->settings->Odds_MtlLrgRound;
    odds += this->settings->Odds_MtlLrgTwist;
    odds += this->settings->Odds_MtlSmlRound;
    odds += this->settings->Odds_MtlSmlTwist;
    odds += this->settings->Odds_StnSmlRound;
    odds += this->settings->Odds_StnMedRound;
    odds += this->settings->Odds_StnLrgRound;

    enable_tint = this->settings->enableTint;
    if (enable_tint) {
        if (this->settings->useHMapColorAtEmitPos) {
            if (!RS_landscapeSampleColor(&color, &transform.position))
                color.r = color.g = color.b = 254;
            color.a = 254;
        } else {
            color = this->settings->baseColor;
        }
        RS_fxColorRandomizeRange(&color, this->settings->col_HUE_percentage, this->settings->col_SAT_percentageMin,
                                 this->settings->col_SAT_percentageMax, this->settings->col_BRI_percentageMin, this->settings->col_BRI_percentageMax);
        // All white and 255 are left out.
        if (color.r == 255 && color.g == 255 && color.b == 255)
            color.r = color.g = color.b = color.a = 254;
        if (color.a == 255)
            color.a--;
    } else {
        color.r = color.g = color.b = color.a = 254;
    }

    emitted_count = 0;
    directions.RS_setAngles(this->settings->emitAngleMin, this->settings->emitAngleMax, this->settings->emitAngleMin, this->settings->emitAngleMax);
    directions.RS_setSpeedFactor(this->settings->speed, this->settings->speedMinMul, this->settings->speedMaxMul);

    if (this->settings->shapeDebris) {
        emit_count = count;
        emit_rate = emit_rate_random = 0.0f;
        emit_rate_decrease = emit_rate_decrease_decrease = 0.0f;
        if (this->settings->emitAngleMin != 0.0f || this->settings->emitAngleMax != 180.0f) {
            Matrix34 matrix;

            Mtx43ToMtxScaled(&transform, matrix);
            RS_fillVolumes(volumes, volume_count, total_volume, max_scale, matrix);
        } else {
            RS_fillVolumes(volumes, volume_count, total_volume, max_scale, 0);
        }
        emit_count = 0;
        transform.velocity.RS_clear();
        transform.speed = 0.0f;
    } else {
        positions.RS_setRadius(this->settings->emitRadiusMin, this->settings->emitRadiusMax);
        positions.RS_setHeight(this->settings->emitHeightMin, this->settings->emitHeightMax);
        emit_count = RS_randIntRange(this->settings->numToEmitMin, this->settings->numToEmitMin);
        emit_rate = this->settings->releasePerSecMin > 0.0f ? this->settings->releasePerSecMin : 100000000.0f;
        emit_rate_random = this->settings->releasePerSecMax - this->settings->releasePerSecMin;
        emit_rate_decrease = emit_rate_decrease_decrease = 0.0f;
    }

    if (!current_game->in_space
        && RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &height_min, 0))
        height_min -= 200.0f;
    else
        height_min = -10000.0f;
    if (this->settings->preRollSec > 0.0f)
        PDLSystem::RS_preRoll(this->settings->preRollSec, retrace_seconds);
    marks_left = 100;
}

// Chooses the model of a piece of debris by the odds in its settings: metal or stone, large or small, round or twisted.
void FXPDLNewDebris::RS_chooseModel(DebrisParticle *particle)
{
    unsigned int random = RS_randInt();
    unsigned int choice = random % this->odds;
    const short *odds = &settings->Odds_MtlLrgRound;
    int sum = 0;
    int kind;

    for (kind = 0; kind <= 6; kind++) {
        sum += odds[kind];
        if (odds[kind] > 0 && choice < sum)
            break;
    }
    random -= this->odds;

    switch (kind) {
    case 0: // large round metal
        particle->model = random & 1 ? 2 : 3;
        particle->is_round = 1;
        break;
    case 1: // large twisted metal
        particle->model = large_twisted_debris_models[random % 5];
        particle->is_round = 0;
        break;
    case 2: // small round metal
        particle->model = small_round_debris_models[random % 3];
        particle->is_round = 1;
        break;
    case 3: // small twisted metal
        particle->model = small_twisted_debris_models[random & 3];
        particle->is_round = 0;
        break;
    case 4: // small stone
        particle->model = random & 1 ? 14 : 15;
        particle->is_round = 1;
        break;
    case 5: // medium stone
        particle->model = random & 1 ? 16 : 17;
        particle->is_round = 1;
        break;
    case 6: // large stone
        particle->model = random & 1 ? 18 : 19;
        particle->is_round = 1;
        break;
    }
}

// Sets up a new piece of debris: its place, speed, size, model, how it turns and bounces, and its trail of fire if it gets one.
void FXPDLNewDebris::RS_emit(void *data)
{
    DebrisParticle *particle = (DebrisParticle *)data;
    Vec3 axis_a;
    short speed;

    positions.RS_getRandomPoint(&particle->position);
    particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &speed, matrix,
                                                             settings->emitOutwardOnly ? &particle->position : 0);
    PSMTXMultVec(&particle->position, matrix, &particle->position);

    Vec3 velocity; // and later an axis

    if (current_game->has_gravity) {
        RS_LOAD_PACKED_VECTOR(velocity, particle->direction);
        velocity.RS_scale(particle->speed);
        velocity.u.values[1] += settings->verticalBoost
            * RS_randIntRange(settings->verticalBoostMinMul, settings->verticalBoostMaxMul);
        particle->speed = RS_vec3Normalize(&velocity);
        RS_STORE_PACKED_VECTOR(particle->direction, velocity);
    }

    float size = settings->size * RS_randIntRange(settings->sizeMinMul, settings->sizeMaxMul);
    RS_storeShort(particle->size, size, 7);
    particle->age = 0;
    RS_storeShort(particle->life_time, life_time, 7);
    RS_chooseModel(particle);

    RS_randDirection(&axis_a);
    RS_STORE_PACKED_VECTOR(particle->spin_axis, axis_a);
    RS_SET_SPIN_SPEED(particle, settings->spinBySpeedScale > 0.0f, settings->spinBySpeedScale,
        RS_randRange(settings->spinDegPerSecMin, settings->spinDegPerSecMax));
    RS_randDirection(&axis_a);
    RS_vec3Perpendicular(&velocity, &axis_a);
    RS_STORE_PACKED_VECTOR(particle->axis_a, axis_a);
    RS_STORE_PACKED_VECTOR(particle->axis_b, velocity);

    emitted_count++;
    if (((!current_game->in_space && settings->bounceEvery > 0) || settings->collWith3do)
        && emitted_count == emitted_count / (unsigned int)settings->bounceEvery * settings->bounceEvery) {
        particle->collision = DEBRIS_COLLIDES;
        particle->bounces = RS_randIntRange(settings->minBounces, settings->maxBounces);
    } else {
        particle->collision = 0;
        particle->bounces = 0;
    }
    particle->event_chance = 64;
    particle->mark_delay = settings->createMarks ? 1 : 0;
    particle->trail = -1;
    if (!particle->is_round)
        return;

    int chance = RS_randIntMax(100);

    if (chance < settings->fireSmokeTrailPercentage) {
        flags |= PDLSYS_MAKES_OTHERS;
        particle->trail = RS_fxSpawnFireSmokeAt(&particle->position,
            (const FXPARAM_FIRE_SMOKE *)RS_chooseSettings(settings->fireSmokeParam, &trail_kind), 1);
        flags &= ~PDLSYS_MAKES_OTHERS;
    } else if (chance < settings->fireTrailPercentage) {
        Transform place;

        flags |= PDLSYS_MAKES_OTHERS;

        EffectPlace effect_place(&place);

        RS_transformReset(&place);
        place.position = particle->position;
        particle->trail = RS_fxSpawnFireBurst(0, &effect_place,
                                              (const FXPARAM_FireBurst *)RS_chooseSettings(settings->fireTrailParam, 0), 0, 0, 0.0f);
        flags &= ~PDLSYS_MAKES_OTHERS;
    } else if (chance < settings->smokeTrailPercentage) {
        // UNUSED: a trail of smoke has settings, but nothing is made from them.
        flags &= ~PDLSYS_MAKES_OTHERS;
    }

    PDLSystem *trail = PDLManager::RS_getPtrById(particle->trail);

    if (trail)
        trail->RS_setMovedFromOutside(1);
}

// Tells the world that a piece of debris has hit it: starts the usual effect for that, or the one that its settings name, or both.
void FXPDLNewDebris::RS_startHitEvents(const DebrisParticle *particle, const GroundHit *hit, const Vec3 *velocity, int is_in_water)
{
    if (!settings->triggerDefaultEvent && !settings->hitEventName)
        return;

    DebrisHit debris_hit;
    Message message;
    Transform place;

    message.RS_setHit(-1, 0, -1, 0, 0, velocity, hit);
    debris_hit.size = RS_loadShort(particle->size, 7);
    debris_hit.is_in_water = is_in_water;
    place.position = hit->position;
    RS_LOAD_PACKED_VECTOR(place.rotation[0], particle->axis_a);
    RS_LOAD_PACKED_VECTOR(place.rotation[1], particle->axis_b);
    place.velocity = *velocity;
    place.speed = particle->speed;
    place.scale = 1.0f;
    RS_vec3Cross(&place.rotation[2], &place.rotation[0], &place.rotation[1]);

    flags |= PDLSYS_MAKES_OTHERS;
    if (settings->triggerDefaultEvent)
        RS_eventPlayFromHitAtPlace(&place, &message, &debris_hit, "VFX_debrisHitsWorld");
    if (settings->hitEventName)
        RS_eventPlayFromHitAtPlace(&place, &message, &debris_hit, settings->hitEventName);
    RS_setPackedFormats(); // the effects may have changed the formats
    flags &= ~PDLSYS_MAKES_OTHERS;
}

// A piece of debris bounces: tells the world, and leaves a mark on ground that is not too steep. Not if the piece did that a moment ago.
void FXPDLNewDebris::RS_onBounce(DebrisParticle *particle, const GroundHit *hit, const Vec3 *velocity)
{
    if (particle->mark_delay != 1)
        return;

    RS_startHitEvents(particle, hit, velocity, 0);
    if (hit->kind == HIT_KIND_TILE || hit->kind == HIT_KIND_LANDSCAPE) {
        const float steepest = 0.5f;

        if (marks_left > 0 && settings->markScale > 0.0f) {
            const Vec3 &normal = hit->normal_2;

            if (normal.RS_dot(y_vector) > steepest) {
                Transform place;
                Color color;
                float size;
                float width;
                float height;
                int kind;

                marks_left--;
                size = RS_loadShort(particle->size, 7);
                place.velocity = *velocity;
                place.speed = particle->speed;
                place.scale = 1.0f;
                place.position.RS_setAlongBy(hit->position, normal, 0.01f);
                place.rotation[1] = normal;
                place.rotation[2].RS_setPerpendicular(place.rotation[1]);
                RS_vec3Cross(&place.rotation[0], &place.rotation[1], &place.rotation[2]);
                height = (size - RS_randRange(size * 0.2f, size * 0.4f)) * settings->markScale;
                width = (size - RS_randRange(size * 0.2f, size * 0.4f)) * settings->markScale;
                RS_colourLerp(&color, &settings->markColorA, &settings->markColorB, RS_randFloat());
                switch (settings->markType) {
                case 0:
                    kind = 0;
                    break;
                case 1:
                    kind = 5;
                    break;
                default:
                    kind = 1;
                    break;
                }
                RS_markAdd(kind, MARK_FADES_OUT, &place, width, height, settings->markDuration, &color, 0, 0);
            }
        }
    }
    particle->mark_delay = 20;
}

// The piece is gone. Returns that it does not stay.
inline int RS_removePiece(FXPDLNewDebris *debris, DebrisParticle *particle)
{
    if (debris->trail)
        debris->trail->RS_stopEmitting();
    return 0;
}

// Moves a piece of debris for one frame: it falls, bounces, sinks and tumbles, and where it hits something it can start an effect and leave a mark.
// Returns whether it stays.
int FXPDLNewDebris::RS_updateParticle(void *data, float seconds)
{
    DebrisParticle *particle = (DebrisParticle *)data;

    trail = 0;
    if (particle->trail != -1) {
        trail = PDLManager::RS_getPtrById(particle->trail);
        if (!trail)
            particle->trail = -1;
    }

    float life_time = RS_loadShort(particle->life_time, 7);

    life_time -= seconds;
    RS_storeShort(particle->life_time, life_time, 7);
    if (life_time <= 0.0f)
        return RS_removePiece(this, particle);

    if (particle->speed > 0.0f) {
        {
            Vec3 velocity;

            RS_LOAD_PACKED_VECTOR(velocity, particle->direction);
            velocity.RS_scale(particle->speed);
            if (particle->collision) {
                Vec3 direction;
                GroundHit hit;
                int flags;

                if (particle->mark_delay > 1)
                    particle->mark_delay--;
                VecNormalize(&direction, &velocity);
                if (!(particle->collision & DEBRIS_IN_WATER)) {
                    flags = 28;
                    if (settings->collWith3do)
                        flags = 30;
                } else {
                    flags = 12;
                }

                float distance = particle->speed * seconds;

                if (distance > 0.01f && RS_collideSweepRef(particle->position, direction, distance, 0.0f, flags, &hit,
                                                           &new_debris_hit_types, 1, 0, 0)) {
                    if (hit.kind == HIT_KIND_WATER) {
                        particle->collision |= DEBRIS_IN_WATER;
                        RS_startHitEvents(particle, &hit, &velocity, 1);
                        velocity.RS_scale(0.3f);
                        RS_randDirectionNear(&velocity, &velocity, 5.0f);
                        particle->position.RS_addScaled(velocity, seconds);
                        if (life_time > 1.0f)
                            RS_storeShort(particle->life_time, 1.0f, 7);
                        if (particle->spin_speed > 0.0f)
                            particle->spin_speed = RS_randRange(40.0f, 80.0f);
                    } else if (particle->bounces-- == 0) {
                        if (settings->dieAfterBounce || !particle->is_round)
                            return RS_removePiece(this, particle);
                        particle->speed = 0.0f;
                        particle->position = hit.position;
                    } else {
                        particle->position = hit.position;
                        if (!(particle->collision & DEBRIS_IN_WATER)) {
                            if ((RS_randInt() & 0xff) < particle->event_chance) {
                                RS_onBounce(particle, &hit, &velocity);
                                particle->event_chance = 20;
                            }
                            RS_randDirectionNear(&velocity, &velocity, 5.0f);
                        } else {
                            RS_randDirectionNear(&velocity, &velocity, 1.0f);
                        }
                        RS_vec3Reflect(&velocity, &hit.normal_2, &velocity);
                        RS_vec3Cross(&direction, &hit.normal_2, &velocity);

                        float length = RS_vec3Length(&direction);

                        if (length > 0.000001f) {
                            direction.RS_scale(1.0f / length);
                            RS_STORE_PACKED_VECTOR(particle->spin_axis, direction);
                        }
                        velocity.RS_scale(settings->bounceFrictionScale);
                        particle->spin_speed *= settings->bounceSpinDecay;
                        particle->position.RS_addScaled(velocity, (1.0f - hit.fraction) * seconds);
                        if (current_game->has_gravity)
                            velocity.u.values[1] -= settings->gravity * seconds;
                        particle->speed = RS_vec3Normalize(&velocity);
                    }
                } else {
                    particle->position.RS_addScaled(velocity, seconds);
                    if (current_game->has_gravity)
                        velocity.u.values[1] -= settings->gravity * seconds;
                    particle->speed = RS_vec3Normalize(&velocity);
                }
            } else {
                particle->position.RS_addScaled(velocity, seconds);
                if (current_game->has_gravity)
                    velocity.u.values[1] -= settings->gravity * seconds;
                particle->speed = RS_vec3Normalize(&velocity);
            }
            RS_STORE_PACKED_VECTOR(particle->direction, velocity);
            if (particle->position.u.values[1] < height_min)
                return RS_removePiece(this, particle);
        }

        Vec3 axis;
        Quaternion turn;

        RS_LOAD_PACKED_VECTOR(axis, particle->spin_axis);
        if (particle->spin_speed < 0.0f)
            RS_quatFromUnitAxisDeg(&turn, &axis, particle->speed * particle->spin_speed * seconds);
        else
            RS_quatFromUnitAxisDeg(&turn, &axis, particle->spin_speed * seconds);
        RS_LOAD_PACKED_VECTOR(axis, particle->axis_a);
        RS_vec3RotateByQuat(&axis, &axis, &turn);
        if (current_game->frame & 1)
            fn_8003EEF8(&axis);
        RS_STORE_PACKED_VECTOR(particle->axis_a, axis);
        RS_LOAD_PACKED_VECTOR(axis, particle->axis_b);
        RS_vec3RotateByQuat(&axis, &axis, &turn);
        if (!(current_game->frame & 1))
            fn_8003EEF8(&axis);
        RS_STORE_PACKED_VECTOR(particle->axis_b, axis);

        float age = RS_loadShort(particle->age, 7);

        age += seconds;
        RS_storeShort(particle->age, age, 7);
        if (current_game->has_gravity) {
            if (age >= settings->speedDecayGravAfterTime && age <= settings->speedDecayGravUpToTime
                && particle->speed > settings->speedDecayGravMinSpeedThreshold) {
                particle->speed -= settings->speedDecayGravPerSecond * seconds;
                if (particle->speed < settings->speedDecayGravMinSpeedThreshold)
                    particle->speed = settings->speedDecayGravMinSpeedThreshold;
            }
        } else {
            if (age >= settings->speedDecayAfterTime && age <= settings->speedDecayUpToTime
                && particle->speed > settings->speedDecayMinSpeedThreshold) {
                particle->speed -= settings->speedDecayPerSecond * seconds;
                if (particle->speed < settings->speedDecayMinSpeedThreshold)
                    particle->speed = settings->speedDecayMinSpeedThreshold;
            }
        }
        if (trail)
            trail->transform.position = particle->position;
    }
    RS_growBox(box.maximum, box.minimum, particle->position);
    return 1;
}

// Draws a piece of debris, if the camera can see it.
void FXPDLNewDebris::RS_drawParticle(void *data, u8 **)
{
    DebrisParticle *particle = (DebrisParticle *)data;
    float size = RS_loadShort(particle->size, 7);

    if (!RS_sphereInView(&particle->position, debris_models.radius[particle->model] * size, &current_view->camera->planes))
        return;

    Matrix34 matrix;
    Vec3 axis_a;
    Vec3 axis_b;
    Vec3 axis_c;

    RS_LOAD_PACKED_VECTOR(axis_a, particle->axis_a);
    RS_LOAD_PACKED_VECTOR(axis_b, particle->axis_b);
    RS_vec3Cross(&axis_c, &axis_a, &axis_b);
    RS_mtxFromAxesScaled(matrix, &axis_a, &axis_b, &axis_c, &particle->position, size);

    float life_time = RS_loadShort(particle->life_time, 7);
    u8 alpha = life_time > settings->fadeOutWhenLifeBelow ? 255 : (u8)(life_time / settings->fadeOutWhenLifeBelow * 255.0f);

    RS_constantColorSetAlpha(0, alpha);

    PSMTXConcat(matrix, current_view->camera->view_matrix[0], matrix);
    GXLoadPosMtxImm(matrix, 0);
    GXLoadNrmMtxImm(matrix, 0);

    const ModelDisplayList &display_list = debris_models.bundle->parts[particle->model].batch->display_list;

    RS_callDisplayList(display_list.commands, display_list.size);
}

// Works out how much debris a model falls apart into: the bigger its volumes, the more. If its pool has no room for all of it, the pieces get bigger instead. Returns
// how many pieces, 0: none.
int RS_newDebrisCountPieces(R3Object *object, const FXPARAM_FinalDebris *settings, PlacedVolume **volumes, int *volume_count, float *total_volume,
                            float *max_scale)
{
    Transform box; // its velocity is half the size
    float box_volume;

    if (object->RS_calcBox(&box))
        box_volume = box.velocity.u.values[0] * box.velocity.u.values[1] * box.velocity.u.values[2] * 8.0f;
    else
        box_volume = -1.0f;

    int box_count;
    int sphere_count;

    if (!settings->subMatrixName)
        *volumes = RS_fxModelVolumes(&box_count, &sphere_count, total_volume, &object->transform, object->model_handle, 0.0f);
    else
        *volumes = RS_fxModelNamedPartVolumes(&box_count, &sphere_count, total_volume, &object->transform, object->model_handle,
                                              settings->subMatrixName, 0.0f);
    *volume_count = box_count + sphere_count;
    if (*volume_count == 0)
        return 0;

    if (*total_volume > box_volume && box_volume > 0.0f)
        *total_volume = box_volume;

    float piece_volume = settings->particleVolumeInM3 * (settings->size * settings->sizeMaxMul);
    int count = fn_8003E6C4(*total_volume / piece_volume);

    if (settings->sizeOfPool < count)
        count = settings->sizeOfPool;
    if (count * piece_volume >= *total_volume)
        *max_scale = 0.0f;
    else
        *max_scale = *total_volume / (count * piece_volume);
    if (*max_scale > settings->sizeUpscaleMax)
        *max_scale = settings->sizeUpscaleMax;
    *max_scale += 1.0f;
    return count;
}

// Loads the models of debris: seven large pieces, seven small ones and six of asteroids. Then it makes the effect for the pieces that other code adds.
void RS_fxDebrisInit(const DebrisManagerSettings *settings)
{
    char name[256];
    Sphere sphere;
    int count = 0;
    unsigned int i;

    RS_memClear(&debris_models, sizeof(debris_models));

    for (i = 0; i < 7; i++) {
        sprintf(name, "DebrisGeneral%02ld", i + 1);
        debris_models.models[i] = RS_miniInstanceCreate(name, 0);
        RS_modelInstanceGetLocalSphere((int)debris_models.models[i], &sphere);
        debris_models.radius[count++] = sphere.radius;
    }
    for (i = 0; i < 7; i++) {
        sprintf(name, "DebrisGeneralSmall%02ld", i + 1);
        debris_models.small_models[i] = RS_miniInstanceCreate(name, 0);
        RS_modelInstanceGetLocalSphere((int)debris_models.small_models[i], &sphere);
        debris_models.radius[count++] = sphere.radius;
    }
    for (i = 0; i < 6; i++) {
        sprintf(name, "DebrisAsteroid%02ld", i + 1);
        debris_models.asteroid_models[i] = RS_miniInstanceCreate(name, 0);
        RS_modelInstanceGetLocalSphere((int)debris_models.asteroid_models[i], &sphere);
        debris_models.radius[count++] = sphere.radius;
    }

    // All of them get into one bundle, in this order.
    RS_modelBundleStart();
    for (i = 0; i < 7; i++)
        RS_modelBundleAddModel(debris_models.models[i], 0);
    for (i = 0; i < 7; i++)
        RS_modelBundleAddModel(debris_models.small_models[i], 0);
    for (i = 0; i < 6; i++)
        RS_modelBundleAddModel(debris_models.asteroid_models[i], 0);
    debris_models.bundle = RS_modelBundleCreate(1, 0, 0.0f);

    if (settings->max_particles) {
        debris_models.manager = dynamic_cast<FXPDLDebrisManager *>(PDLManager::RS_getPtrById(RS_pdlCreate<FXPDLDebrisManager>(29, 35,
            settings->max_particles)));
        debris_models.manager->gravity.RS_set(0.0f, current_game->has_gravity ? settings->gravity : 0.0f, 0.0f);
    }
}

// Ends the effect for the pieces of debris that other code adds, and frees the models of debris. RS_fxDebrisInit makes them.
void RS_fxDebrisFree()
{
    int i;

    delete debris_models.manager;
    fn_7F514810();
    RS_modelBundleFree(debris_models.bundle);
    for (i = 0; i < 7; i++) {
        if (debris_models.models[i])
            RS_modelInstanceRemove((int)debris_models.models[i]);
    }
    for (i = 0; i < 7; i++) {
        if (debris_models.small_models[i])
            RS_modelInstanceRemove((int)debris_models.small_models[i]);
    }
    for (i = 0; i < 6; i++) {
        if (debris_models.asteroid_models[i])
            RS_modelInstanceRemove((int)debris_models.asteroid_models[i]);
    }
    RS_memClear(&debris_models, sizeof(debris_models));
}

// Makes debris. Returns the effect's handle, or -1.
int RS_fxSpawnNewDebris(R3Object *object, const EffectPlace *place, const FXPARAM_FinalDebris *settings)
{
    int priority = 16;
    PlacedVolume *volumes;
    int volume_count;
    float total_volume;
    float max_scale;
    int count;

    if (settings->pPrio)
        priority = settings->pPrio;
    if (settings->shapeDebris)
        count = RS_newDebrisCountPieces(object, settings, &volumes, &volume_count, &total_volume, &max_scale);
    else
        count = settings->sizeOfPool;
    if (count) {
        int id = RS_pdlCreate<FXPDLNewDebris>(priority, 7, count);
        FXPDLNewDebris *debris = dynamic_cast<FXPDLNewDebris *>(PDLManager::RS_getPtrById(id));

        if (debris) {
            if (settings->pPrio)
                debris->flags |= PDLSYS_HAS_PRIORITY;
            debris->RS_init(object, place, settings, count, volumes, volume_count, 0, total_volume, max_scale);
            RS_pdlSetData(id, settings);
            return id;
        }
    }
    return PDL_INVALID_ID;
}

// Makes the pieces of an asteroid, unless it is too far away or not in a view.
void RS_fxSpawnAsteroidDebris(R3Object *, const EffectPlace *place, const FXPARAM_ASTEROID_DEBRIS *params)
{
    if (!RS_fxIsSphereVisible(&place->transform->position, 100.0f, 1000.0f))
        return;

    int id = RS_pdlCreate<FXPDLAsteroidDebris>(19, 23, params->sizeOfPool);
    FXPDLAsteroidDebris *debris = dynamic_cast<FXPDLAsteroidDebris *>(PDLManager::RS_getPtrById(id));

    if (debris) {
        debris->RS_setPlace(place->transform);
        debris->RS_init(params);
        RS_pdlSetData(id, params);
        if (params->preRollSec > 0.0f)
            debris->RS_preRoll(params->preRollSec, retrace_seconds * 2.0f);
    }
}

// Makes the debris that a level has at one of its places: a box is filled with pieces at once. The level's own settings are a short form of the full
// ones; the rest comes from the defaults. Returns the effect's handle, or -1. box: its velocity is half the size.
int RS_fxL3DDebris(const Transform *transform, const Transform *box, const FXPARAM_L3DCustomDebris *params)
{
    if (params->sizeOfPool < 1 || params->sizeOfPool > 512)
        return PDL_INVALID_ID;

    FXPARAM_FinalDebris *settings = (FXPARAM_FinalDebris *)RS_memAlloc(sizeof(FXPARAM_FinalDebris), 0);

    RS_memCopy(settings, &fxparam_final_debris_l3d_defaults, sizeof(FXPARAM_FinalDebris));
    settings->shapeDebris = true;
    settings->sizeOfPool = params->sizeOfPool;
    settings->preRollSec = params->preRollSec;
    settings->size = params->size;
    settings->sizeMinMul = params->sizeMinMul;
    settings->sizeMaxMul = params->sizeMaxMul;
    settings->speed = params->speed;
    settings->speedMinMul = params->speedMinMul;
    settings->speedMaxMul = params->speedMaxMul;
    settings->emitAngleMin = params->emitAngleMin;
    settings->emitAngleMax = params->emitAngleMax;
    settings->lifeTimeMin = params->lifeTimeMin;
    settings->lifeTimeMax = params->lifeTimeMax;
    settings->spinDegPerSecMin = params->spinDegPerSecMin;
    settings->spinDegPerSecMax = params->spinDegPerSecMax;
    settings->gravity = params->gravity;
    settings->Odds_MtlLrgRound = params->Odds_MtlLrgRound;
    settings->Odds_MtlLrgTwist = params->Odds_MtlLrgTwist;
    settings->Odds_MtlSmlRound = params->Odds_MtlSmlRound;
    settings->Odds_MtlSmlTwist = params->Odds_MtlSmlTwist;
    settings->Odds_StnSmlRound = params->Odds_StnSmlRound;
    settings->Odds_StnMedRound = params->Odds_StnMedRound;
    settings->Odds_StnLrgRound = params->Odds_StnLrgRound;
    settings->collWith3do = params->collWith3do;
    settings->bounceEvery = params->bounceEvery;
    settings->minBounces = params->minBounces;
    settings->maxBounces = params->maxBounces;
    settings->dieAfterBounce = params->dieAfterBounce;
    settings->bounceFrictionScale = params->bounceFrictionScale;
    settings->bounceSpinDecay = params->bounceSpinDecay;
    settings->enableTint = params->enableTint;
    settings->baseColor = params->baseColor;
    settings->col_HUE_percentage = params->col_HUE_percentage;
    settings->col_SAT_percentageMin = params->col_SAT_percentageMin;
    settings->col_SAT_percentageMax = params->col_SAT_percentageMax;
    settings->col_BRI_percentageMin = params->col_BRI_percentageMin;
    settings->col_BRI_percentageMax = params->col_BRI_percentageMax;

    int id = RS_pdlCreate<FXPDLNewDebris>(16, 7, settings->sizeOfPool);
    FXPDLNewDebris *debris = dynamic_cast<FXPDLNewDebris *>(PDLManager::RS_getPtrById(id));

    if (debris) {
        PlacedVolume volume;

        volume.kind = PLACED_BOX;
        volume.center = box->position;
        volume.axes[0] = box->rotation[0];
        volume.axes[1] = box->rotation[1];
        volume.axes[2] = box->rotation[2];
        volume.half_size = box->velocity;
        volume.volume = box->velocity.u.values[0] * box->velocity.u.values[1] * box->velocity.u.values[2];

        EffectPlace place(transform);

        debris->RS_init(0, &place, settings, settings->sizeOfPool, &volume, 1, 1, 1.0f, 1.0f);
        RS_pdlSetData(id, params);
        return id;
    }

    RS_memFree(settings);
    return PDL_INVALID_ID;
}

const Sphere *FXPDLDebris::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

// Removes the trails that the pieces still pull.
FXPDLDebris::~FXPDLDebris()
{
    PDLSystem::RS_forEachParticle(FXPDLDebris__RS_freeParticle);
    PDLSystem::RS_leaveManager();
}

// Called for each piece of debris that is left when the effect ends: removes the trail that it pulls.
void FXPDLDebris::RS_freeParticle(void *particle)
{
    DebrisParticle *piece = (DebrisParticle *)particle;

    if (piece->trail != -1)
        delete PDLManager::RS_getPtrById(piece->trail);
}

void FXPDLDebris::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Before each effect of this kind: turns the lights on that reach it.
void FXPDLDebris::RS_preDrawUpdate()
{
    RS_lightsUseForSphere(&transform.position, 1, light_radius);
}

// Sets up the graphics chip for the models of this debris, and the lights around it.
void FXPDLDebris::RS_preDraw()
{
    RS_modelBundleSetupDraw(debris_models.bundle);
    RS_modelBundleSetupMaterial(debris_models.bundle, 0, &debris_model_color, 0, 0, 0);
    RS_gfxSetDepth(3, 1);
    RS_lightsUseForSphere(&transform.position, 1, light_radius);
    RS_setPackedFormats();
}

// The bounds as its data has them. There are none.
const Sphere *FXPDLDebrisManager::RS_getDataBounds(float *growth_scale)
{
    return 0;
}

FXPDLDebrisManager::~FXPDLDebrisManager()
{
    PDLSystem::RS_leaveManager();
}

// Draws one piece of debris of the FXPDLDebrisManager, in its own color if it has one.
void FXPDLDebrisManager::RS_drawParticle(void *data, u8 **cursor)
{
    DebrisParticle *particle = (DebrisParticle *)data;

    RS_lightsUseForSphere(&particle->position, 1, light_radius);
    if (particle->color == 255)
        RS_constantColorSet(0, &debris_default_color);
    else
        RS_constantColorSet(0, &colors[particle->color]);
    FXPDLDebris::RS_drawParticle(data, cursor);
}

// Sets up the graphics chip for the models of debris.
void FXPDLDebrisManager::RS_preDraw()
{
    RS_modelBundleSetupDraw(debris_models.bundle);

    int fog_mask = RS_layeredFogObjectMask(0, 0.0f, 100000.0f);

    RS_modelBundleSetupMaterial(debris_models.bundle, 0, &debris_manager_model_color, 0, 0, fog_mask);
    RS_gfxSetDepth(3, 1);
    RS_setPackedFormats();
}

// Throws a piece of debris, if the level has debris.
void RS_debrisAddPiece(const DebrisPiece *piece)
{
    if (debris_models.manager)
        debris_models.manager->RS_addPiece(piece);
}

const Sphere *FXPDLDebrisWithClsn::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLDebrisWithClsn::FXPDLDebrisWithClsn(int max_particles) : FXPDLDebris(max_particles)
{
    hit_event = 0;
}

FXPDLDebrisWithClsn::~FXPDLDebrisWithClsn()
{
    PDLSystem::RS_leaveManager();
}

const Sphere *FXPDLAsteroidDebris::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLAsteroidDebris::FXPDLAsteroidDebris(int max_particles) : PDLSystem(sizeof(AsteroidDebrisParticle), max_particles)
{
    flags |= PDLSYS_HAS_DRAW_UPDATE | PDLSYS_CAN_BE_DELETED | PDLSYS_DRAWS_EACH;
}

// Each piece that is left gives back what it has, such as the trail that it pulls.
FXPDLAsteroidDebris::~FXPDLAsteroidDebris()
{
    PDLSystem::RS_forEachParticle(FXPDLAsteroidDebris__RS_freeParticle);
    PDLSystem::RS_leaveManager();
}

// Does nothing. It belongs to the debris of asteroids (FXPDLAsteroidDebris) and gets one of its particles.
void FXPDLAsteroidDebris::RS_freeParticle(void *particle)
{
}

void FXPDLAsteroidDebris::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Before each effect of this kind: turns the lights on that reach it.
void FXPDLAsteroidDebris::RS_preDrawUpdate()
{
    RS_lightsUseForSphere(&transform.position, 1, light_radius);
}

// Sets up the graphics chip for the models of pieces of asteroids, and the lights around them.
void FXPDLAsteroidDebris::RS_preDraw()
{
    RS_modelBundleSetupDraw(debris_models.bundle);
    RS_modelBundleSetupMaterial(debris_models.bundle, 0, &asteroid_debris_model_color, 0, 0, 0);
    RS_gfxSetDepth(3, 1);
    RS_lightsUseForSphere(&transform.position, 1, light_radius);
    RS_setPackedFormats();
}

FXPDLNewDebris::FXPDLNewDebris(int max_particles) : PDLSystem(sizeof(DebrisParticle), max_particles)
{
    trail_kind = -1;
    has_box = 0;
    flags |= 0x380;
}

// Each piece that is left gives back what it has, such as the trail that it pulls.
FXPDLNewDebris::~FXPDLNewDebris()
{
    PDLSystem::RS_forEachParticle(FXPDLNewDebris__RS_freeParticle);
    PDLSystem::RS_leaveManager();
}

// Works out where all parts are: the sphere around the box around them, if there is one, else the sphere of the settings.
void FXPDLNewDebris::RS_updateBounds()
{
    if (!has_box) {
        PDLSystem::RS_updateBounds();
        return;
    }

    Vec3 half_size;

    half_size.RS_setScaledDifference(box.maximum, box.minimum, 0.5f);
    bounds.center.RS_setSum(box.minimum, half_size);
    bounds.radius = RS_vec3Length(&half_size);
    PDLSystem::RS_updateRooms(&bounds);
}

// Called for each piece of debris that is left when the effect ends: removes the trail that it pulls.
void FXPDLNewDebris::RS_freeParticle(void *particle)
{
    DebrisParticle *piece = (DebrisParticle *)particle;

    if (piece->trail != -1)
        delete PDLManager::RS_getPtrById(piece->trail);
}

void FXPDLNewDebris::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Empties the box around the parts: the next one that is added sets its size.
void FXPDLNewDebris::RS_startUpdate(float)
{
    box.minimum.RS_set(1e37f, 1e37f, 1e37f);
    box.maximum.RS_set(-1e37f, -1e37f, -1e37f);
    has_box = 1;
}

// Before each effect of this kind: sets its color, and turns the lights on that reach it.
void FXPDLNewDebris::RS_preDrawUpdate()
{
    RS_constantColorSet(0, &color);
    RS_lightsUseForSphere(&transform.position, 1, settings->lightEmitterCollectRadius);
}

// Sets up the graphics chip for the models of this debris.
void FXPDLNewDebris::RS_preDraw()
{
    RS_modelBundleSetupDraw(debris_models.bundle);

    int fog_mask = RS_layeredFogObjectMask(0, 0.0f, 100000.0f);

    RS_modelBundleSetupMaterial(debris_models.bundle, 0, &color, 0, 0, fog_mask);
    RS_gfxSetDepth(3, 1);
    RS_setPackedFormats();
}

// Does nothing.
void fn_7F514810()
{
}
