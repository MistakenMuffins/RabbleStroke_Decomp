#include "audio/atmosphere.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx_events.h"
#include "effects/impact.h"
#include "effects/marks.h"
#include "globals.h"
#include "levels/level.h"
#include "tiles/tile_map.h"

// Leaves the footprint of a walker or an animal on the ground at a place. Of the four types only the first two leave any in flight.
void RS_fxSpawnFootPrint(R3Object *, const EffectPlace *place, const FXPARAM_FootPrint *params)
{
    Transform transform = *place->transform;
    float foot_height = transform.position.u.values[1];
    float water_height;
    Vec3 normal;

    if (!RS_landscapeGetHeights(transform.position.u.values[0], transform.position.u.values[2], &transform.position.u.values[1], &water_height,
                                &normal, 0))
        return;
    if (water_height > transform.position.u.values[1])
        return;

    switch (params->type) {
    default:
        // Its y axis is where the foot points to; that becomes the z axis of the mark.
        transform.rotation[1].RS_setNegative(place->transform->rotation[2]);
        transform.rotation[2] = place->transform->rotation[1];
        transform.rotation[0] = place->transform->rotation[0];
        RS_transformAimAxis(&transform, &y_vector, 1);
        break;
    case 2:
    case 3:
        RS_transformAimAxis(&transform, &normal, 1);
        break;
    }

    Color color;
    int part;

    color.r = color.g = color.b = 255;
    if (RS_fxGetLevel(&part) == 23) // in this level feet leave no marks
        return;

    float width;
    float height;
    bool is_on_ground;

    switch (params->type) {
    case 0:
        if (current_game->has_no_landscape) {
            width = RS_randFloatMax(0.375f) + 1.5f;
            height = RS_randFloatMax(0.5f) + 3.0f;
            transform.position.RS_setAlong(transform.position, transform.rotation[2], 1.0f);
            transform.position.RS_addScaled(transform.rotation[1], 0.12f);
        } else {
            width = RS_randFloatMax(0.1f) + 0.4f;
            height = RS_randFloatMax(0.15f) + 0.8f;
            transform.position.RS_addScaled(transform.rotation[2], 0.3f);
            transform.position.RS_addScaled(transform.rotation[1], 0.06f);
        }
        color.a = 150 - (RS_randInt() & 63);
        if (current_game->has_no_landscape)
            is_on_ground = true;
        else
            is_on_ground = foot_height - transform.position.u.values[1] < 0.2f;
        if (is_on_ground)
            RS_markAdd(3, MARK_FADES_OUT | MARK_FADES_IN, &transform, height, width, 12.5f, &color, 0, 0);
        break;
    case 1:
        if (current_game->has_no_landscape) {
            width = RS_randFloatMax(0.5f) + 7.0f;
            height = RS_randFloatMax(0.5f) + 7.0f;
            transform.position.RS_addScaled(transform.rotation[1], 0.2f);
        } else {
            width = RS_randFloatMax(0.5f) + 2.8f;
            height = RS_randFloatMax(0.5f) + 2.8f;
            transform.position.RS_addScaled(transform.rotation[1], 0.1f);
        }
        color.a = 110 - (RS_randInt() & 63);
        if (current_game->has_no_landscape)
            is_on_ground = true;
        else
            is_on_ground = foot_height - transform.position.u.values[1] < 0.2f;
        if (is_on_ground)
            RS_markAdd(4, MARK_FADES_OUT | MARK_FADES_IN, &transform, height, width, 15.0f, &color, 0, 0);
        break;
    case 2:
        if (current_game->has_no_landscape)
            break;
        width = 0.1f;
        height = 0.12f;
        transform.position.RS_addScaled(transform.rotation[1], width);
        color.a = 128;
        if (foot_height - transform.position.u.values[1] < 0.2f)
            RS_markAdd(0, MARK_FADES_OUT, &transform, height, width, 10.0f, &color, 0, 0);
        break;
    case 3:
        if (current_game->has_no_landscape)
            break;
        width = 0.4f;
        transform.position.RS_addScaled(transform.rotation[2], 0.05f);
        transform.position.RS_addScaled(transform.rotation[1], 0.1f);
        color.a = 175 - (RS_randInt() & 63);
        if (foot_height - transform.position.u.values[1] < 0.2f)
            RS_markAdd(2, MARK_FADES_OUT, &transform, width, width, 10.0f, &color, 0, 0);
        break;
    }
}

// Leaves a scorch mark: on the ground at a place or below an object, or in mode st on what was hit.
void RS_fxSpawnScorchMark(R3Object *object, const EffectPlace *place, const FXPARAM_ScorchMark *params)
{
    Transform transform;

    if (!params->stMode) {
        if (place->transform) {
            transform = *place->transform;
        } else if (object) {
            transform = object->transform;
        } else if (place->message && place->message->hit) {
            RS_transformReset(&transform);
            transform.position = place->message->hit->position;
        } else {
            return;
        }

        Vec3 normal;
        float water_height;

        if (!RS_landscapeGetHeights(transform.position.u.values[0], transform.position.u.values[2], &transform.position.u.values[1], &water_height,
                                    &normal, 0))
            return;
        if (water_height > transform.position.u.values[1])
            return;
        transform.position.u.values[1] += current_game->has_no_landscape ? params->fltRaiseY : params->gndRaiseY;
        if (transform.rotation[1].RS_dot(normal) >= 0.000001f) {
            transform.rotation[1] = normal;
            RS_vec3RemoveAxis(&transform.rotation[2], &transform.rotation[2], &transform.rotation[1]);
            RS_vec3Normalize(&transform.rotation[2]);
            RS_vec3Cross(&transform.rotation[0], &transform.rotation[1], &transform.rotation[2]);
        } else {
            RS_transformAimAxis(&transform, &normal, 1);
        }
    } else {
        if (!place->message || !place->message->hit)
            return;
        transform.rotation[1] = place->message->hit->normal;
        transform.position.RS_setAlong(place->message->hit->position, transform.rotation[1], params->gndRaiseY);
        transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
        RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
    }

    if (params->maxRndRotate > 0.0f)
        RS_mtxRotateLocalAxisDeg(&transform, 1, RS_randRange(-params->maxRndRotate, params->maxRndRotate));

    float scale_x;
    float scale_z;
    float life_time;
    Color color;

    if (current_game->has_no_landscape && !params->stMode) {
        scale_x = RS_randRange(params->fltScaleXmin, params->fltScaleXmax);
        scale_z = RS_randRange(params->fltScaleZmin, params->fltScaleZmax);
        color = params->fltColor;
        color.a = RS_randIntRange(params->fltMinAlpha, params->fltMaxAlpha);
        life_time = params->fltLifeTime;
    } else {
        scale_x = RS_randRange(params->gndScaleXmin, params->gndScaleXmax);
        scale_z = RS_randRange(params->gndScaleZmin, params->gndScaleZmax);
        color = params->gndColor;
        color.a = RS_randIntRange(params->gndMinAlpha, params->gndMaxAlpha);
        life_time = params->gndLifeTime;
    }

    switch (params->type) {
    case 0:
    default:
        RS_markAdd(5, MARK_FADES_OUT, &transform, scale_z, scale_x, life_time, &color, 0, 0);
        break;
    case 1:
        RS_markAdd(1, MARK_FADES_OUT, &transform, scale_z, scale_x, life_time, &color, 0, 0);
        break;
    }
}
