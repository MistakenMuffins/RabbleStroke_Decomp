// The classes FXPDLBDroidDebris and PDLDomain.

class type_info;
#pragma implementation "FXPDLBDroidDebris"
#pragma implementation "PDLDomain"

#include "ai/homing.h"
#include "audio/atmosphere.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx_settings.h"
#include "effects/impact.h"
#include "effects/marks.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "tiles/tile_map.h"

static const char *part_names[5] = {"grndBattleDroid_arm", "grndBattleDroid_head", "grndBattleDroid_leg", "grndBattleDroid_torso",
    "grndBattleDroid_hip"};

// Gives an effect for the parts of a battle droid its settings and its place, and makes the parts. object: that they come from, or 0.
void FXPDLBDroidDebris::RS_init(R3Object *object, const EffectPlace *place, const FXPARAM_BattleDroid *settings)
{
    this->settings = settings;
    if (object) {
        transform = object->transform;

        const Sphere *sphere = object->RS_getSphere();

        if (sphere)
            transform.position = sphere->center;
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
    emitted_count = 0;
    directions.RS_setAngles(this->settings->emitAngleMin, this->settings->emitAngleMax, this->settings->emitAngleMin, this->settings->emitAngleMax);
    directions.RS_setSpeedFactor(this->settings->speed, this->settings->speedMinMul, this->settings->speedMaxMul);
    emit_count = 0;
    emit_rate = emit_rate_random = 0.0f;
    emit_rate_decrease = emit_rate_decrease_decrease = 0.0f;
    transform.velocity.RS_clear();
    transform.speed = 0.0f;
    positions.RS_setRadius(this->settings->emitRadiusMin, this->settings->emitRadiusMax);
    positions.RS_setHeight(this->settings->emitHeightMin, this->settings->emitHeightMax);

    if (!current_game->in_space
        && RS_landscapeSampleHeight(transform.position.u.values[0], transform.position.u.values[2], &height_min, 0))
        height_min -= 200.0f;
    else
        height_min = -10000.0f;
    RS_addParts();
    if (this->settings->preRollSec > 0.0f)
        PDLSystem::RS_preRoll(this->settings->preRollSec, retrace_seconds);
}

// Makes the seven parts of a battle droid that fly away: head, torso, hip, two arms and two legs. Most of them pull sparks along.
void FXPDLBDroidDebris::RS_addParts()
{
    Matrix34 matrix;
    Vec3 axis_a;
    short speed;

    RS_setPackedFormats();
    Mtx43ToMtxScaled(&transform, matrix);
    for (int part = 0; part <= 6; part++) {
        BDroidDebrisParticle *particle = (BDroidDebrisParticle *)RS_addParticle();

        positions.RS_getRandomPoint(&particle->position);
        particle->speed = directions.RS_getPackedRandomDirection(&particle->direction.x, &particle->direction.y, &particle->direction.z, &speed,
                                                                 matrix, settings->emitOutwardOnly ? &particle->position : 0);

        Vec3 velocity; // and later an axis
        const char *name;

        PSMTXMultVec(&particle->position, matrix, &particle->position);
        if (current_game->has_gravity) {
            RS_LOAD_PACKED_VECTOR(velocity, particle->direction);
            velocity.RS_scale(particle->speed);
            velocity.u.values[1] += settings->verticalBoost
                * RS_randIntRange(settings->verticalBoostMinMul, settings->verticalBoostMaxMul);
            particle->speed = RS_vec3Normalize(&velocity);
            do {
                RS_STORE_PACKED_VECTOR(particle->direction, velocity);
            } while (0);
        }
        float size = settings->size * RS_randIntRange(settings->sizeMinMul, settings->sizeMaxMul);
        RS_storeShort(particle->size, size, 7);
        particle->age = 0;
        RS_storeShort(particle->life_time, RS_randRange(settings->lifeTimeMin, settings->lifeTimeMax), 7);
        switch (part) {
        case 0:
            name = part_names[1];
            break;
        default:
            name = part_names[0];
            break;
        case 3:
        case 4:
            name = part_names[2];
            break;
        case 5:
            name = part_names[3];
            break;
        case 6:
            name = part_names[4];
            break;
        }
        particle->model = (int)RS_miniInstanceCreate(name, 0);

        RS_randDirection(&axis_a);
        RS_STORE_PACKED_VECTOR(particle->spin_axis, axis_a);

        float spin_speed;

        if (settings->spinBySpeedScale > 0.0f)
            spin_speed = -settings->spinBySpeedScale;
        else
            spin_speed = RS_randRange(settings->spinDegPerSecMin, settings->spinDegPerSecMax);
        particle->spin_speed = spin_speed;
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
        particle->trail = -1;
        if (RS_randIntMax(100) < 70) {
            Transform place;

            RS_transformFromUp(&place, &particle->position, &axis_a);
            flags |= PDLSYS_MAKES_OTHERS;

            EffectPlace effect_place(&place);

            particle->trail = RS_fxSpawnCustomSparks(0, effect_place, &fxparam_sparks_batte_droid);
            flags &= ~PDLSYS_MAKES_OTHERS;
        }

        PDLSystem *trail = PDLManager::RS_getPtrById(particle->trail);

        if (trail)
            trail->RS_setMovedFromOutside(1);
        DCStoreRange(particle, particle_size);
    }
}

// The piece is gone. Returns that it does not stay.
inline int RS_removePiece(FXPDLBDroidDebris *debris, BDroidDebrisParticle *particle)
{
    if (debris->trail)
        debris->trail->RS_stopEmitting();
    if (particle->model)
        RS_modelInstanceRemove(particle->model);
    return 0;
}

// Moves one part of a battle droid that flies away, for one frame: it falls, bounces, sinks and tumbles. Returns whether it stays.
int FXPDLBDroidDebris::RS_updateParticle(void *data, float seconds)
{
    BDroidDebrisParticle *particle = (BDroidDebrisParticle *)data;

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

                VecNormalize(&direction, &velocity);
                if (!(particle->collision & DEBRIS_IN_WATER)) {
                    flags = 28;
                    if (settings->collWith3do)
                        flags = 30;
                } else {
                    flags = 12;
                }
                if (RS_collideSweepRef(particle->position, direction, particle->speed * seconds, 0.0f, flags, &hit,
                                       &bdroid_debris_hit_types, 1, 0, 0)) {
                    if (hit.kind == HIT_KIND_WATER) {
                        particle->collision |= DEBRIS_IN_WATER;
                        velocity.RS_scale(0.3f);
                        RS_randDirectionNear(&velocity, &velocity, 5.0f);
                        particle->position.RS_addScaled(velocity, seconds);
                        if (life_time > 1.0f)
                            RS_storeShort(particle->life_time, 1.0f, 7);
                        if (particle->spin_speed > 0.0f)
                            particle->spin_speed = RS_randRange(40.0f, 80.0f);
                    } else if (particle->bounces-- == 0) {
                        if (settings->dieAfterBounce)
                            return RS_removePiece(this, particle);
                        particle->speed = 0.0f;
                        particle->position = hit.position;
                    } else {
                        particle->position = hit.position;
                        if (!(particle->collision & DEBRIS_IN_WATER))
                            RS_randDirectionNear(&velocity, &velocity, 5.0f);
                        else
                            RS_randDirectionNear(&velocity, &velocity, 1.0f);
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

extern "C" {

// Makes the parts of a battle droid that fly away. Returns the effect's handle, or -1.
int RS_fxSpawnBDroidDebris(R3Object *object, const EffectPlace *place, const FXPARAM_BattleDroid *settings)
{
    int priority = 16;

    if (settings->pPrio)
        priority = settings->pPrio;
    if (settings->sizeOfPool > 0) {
        int id = RS_pdlCreate<FXPDLBDroidDebris>(priority, 5, settings->sizeOfPool);
        FXPDLBDroidDebris *debris = dynamic_cast<FXPDLBDroidDebris *>(PDLManager::RS_getPtrById(id));

        if (debris) {
            if (settings->pPrio)
                debris->flags |= PDLSYS_HAS_PRIORITY;
            debris->RS_init(object, place, settings);
            RS_pdlSetData(id, settings);
            return id;
        }
    }
    return PDL_INVALID_ID;
}

}

// Would set up a new particle.
void FXPDLBDroidDebris::RS_emit(void *particle)
{
}

FXPDLBDroidDebris::FXPDLBDroidDebris(int max_particles) : PDLSystem(sizeof(BDroidDebrisParticle), max_particles)
{
    has_box = 0;
    flags |= 0x380;
}

// Each piece that is left gives back what it has, such as the trail that it pulls.
FXPDLBDroidDebris::~FXPDLBDroidDebris()
{
    PDLSystem::RS_forEachParticle(FXPDLBDroidDebris__RS_freeParticle);
    PDLSystem::RS_leaveManager();
}

// Works out where all parts are: the sphere around the box around them, if there is one, else the sphere of the settings.
void FXPDLBDroidDebris::RS_updateBounds()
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

// Called for each part of a battle droid that is left when the effect ends: removes the trail that it pulls and its model.
void FXPDLBDroidDebris::RS_freeParticle(void *particle)
{
    BDroidDebrisParticle *piece = (BDroidDebrisParticle *)particle;

    if (piece->trail != -1)
        delete PDLManager::RS_getPtrById(piece->trail);
    if (piece->model)
        RS_modelInstanceRemove(piece->model);
}

void FXPDLBDroidDebris::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Empties the box around the parts: the next one that is added sets its size.
void FXPDLBDroidDebris::RS_startUpdate(float)
{
    box.minimum.RS_set(1e37f, 1e37f, 1e37f);
    box.maximum.RS_set(-1e37f, -1e37f, -1e37f);
    has_box = 1;
}

// Draws one part of a battle droid that flies away. It fades at the end of its life.
void FXPDLBDroidDebris::RS_drawParticle(void *data, u8 **cursor)
{
    BDroidDebrisParticle *particle = (BDroidDebrisParticle *)data;
    float size = RS_loadShort(particle->size, 7);

    if (!RS_sphereInView(&particle->position, size, &current_view->camera->planes))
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
    u8 opacity;

    if (life_time <= settings->fadeOutWhenLifeBelow)
        opacity = (u8)(life_time / settings->fadeOutWhenLifeBelow * 255.0f);
    else
        opacity = 255;
    RS_modelInstanceSetOpacity(particle->model, opacity);
    RS_modelInstanceDraw(particle->model, 0, 0, matrix, 0, 0.0f, 0);
}

// Before each effect of this kind: turns the lights on that reach it.
void FXPDLBDroidDebris::RS_preDrawUpdate()
{
    RS_lightsUseForSphere(&transform.position, 1, settings->lightEmitterCollectRadius);
}

// Sets up the graphics chip for the parts of battle droids.
void FXPDLBDroidDebris::RS_preDraw()
{
    RS_setPackedFormats();
    RS_gfxSetDepth(3, 1);
}
