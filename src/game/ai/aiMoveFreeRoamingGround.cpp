#include "audio/atmosphere.h"
#include "characters/character.h"
#include "globals.h"
#include "models/model.h"
#include "tiles/tile_map.h"
#include "vehicles/speeder_bike.h"

// Makes a hovering object, such as a speeder bike, follow the ground for one frame: turns it up or down, so that it stays about 10 above the ground.
//
// lean: that of its AIMOVE (RS_getLean). x: the slope of the line along which it looks for the ground ahead, above 0: up; it is raised as long as the line
// hits the ground, and lowered else. y: how fast it turns down, in degrees per second, below 0: up. z: how steep the ground is to the side, in radians.
void RS_hoverFollowGround(Vec3 *lean, Transform *transform)
{
    Vec3 normal;
    float ground;
    if (!RS_landscapeSampleHeight(transform->position.u.values[0], transform->position.u.values[2], &ground, &normal))
        return;

    Vec3 ahead;
    ahead.u.values[0] = transform->rotation[2].u.values[0];
    ahead.u.values[2] = transform->rotation[2].u.values[2];
    ahead.u.values[1] = RS_sqrt(ahead.u.values[0] * ahead.u.values[0] + ahead.u.values[2] * ahead.u.values[2]) * lean->u.values[0];
    if (RS_vec3Normalize(&ahead) > 0.9f) {
        GroundHit hit;
        if (RS_rayHitsLandscape(&transform->position, &ahead, 100.0f, RAY_USUAL, &hit)) {
            const GroundHit *found = &hit;
            if (found->position.u.values[1] > ground)
                ground = found->position.u.values[1];
            float step = frame_seconds * 0.1f;
            lean->u.values[0] += game_frame_rate * step;
            if (lean->u.values[0] > 0.5f)
                lean->u.values[0] = 0.5f;
        } else {
            float step = frame_seconds * 0.1f;
            lean->u.values[0] -= game_frame_rate * step;
            if (lean->u.values[0] < -0.3f)
                lean->u.values[0] = -0.3f;
        }
    }

    float height = transform->position.u.values[1] - ground;
    float wanted_height = 10.0f;
    float wanted = 0.0f;
    float climb = RS_transformGetPitch(transform);
    Vec3 slope;
    Vec3 side;
    RS_vec3Cross(&slope, &normal, &transform->rotation[2]);
    lean->u.values[2] = RS_directionGetPitch(slope.u.values[0], slope.u.values[1], slope.u.values[2]);
    RS_vec3Cross(&slope, &normal, &transform->rotation[0]);
    float ground_fall = RS_directionGetPitch(slope.u.values[0], slope.u.values[1], slope.u.values[2]);
    float most = 20.0f; // it climbs at most so steeply, in degrees; more if the ground ahead rises
    if (ground_fall < 0.0f)
        most -= RS_toDegrees(ground_fall);
    if (height < wanted_height) {
        if (climb < most) { // BUG: climb is in radians here, so this is always true
            float wanted_climb;
            float missing = wanted_height - height;
            if (missing < 6.0f) {
                float per_unit = most / 6.0f;
                wanted_climb = missing * per_unit;
            } else
                wanted_climb = most;
            wanted = (RS_toDegrees(climb) - wanted_climb) * game_frame_rate * 0.2f;
        }
    } else if (height > 100.0f)
        wanted = 10.0f;

    float change = RS_abs(wanted - lean->u.values[1]);
    if (change > 80.0f)
        change *= 0.4f;
    else if (change > 50.0f)
        change *= 0.4f;
    else
        change *= 0.2f;
    if (lean->u.values[1] > wanted) {
        lean->u.values[1] -= change;
        if (lean->u.values[1] < wanted)
            lean->u.values[1] = wanted;
    } else if (lean->u.values[1] < wanted) {
        lean->u.values[1] += change;
        if (lean->u.values[1] > wanted)
            lean->u.values[1] = wanted;
    }
    wanted = lean->u.values[1];
    if (wanted != 0.0f) {
        // The axis to the side, level.
        if (transform->rotation[2].u.values[0] != 0.0f || transform->rotation[2].u.values[2] != 0.0f) {
            side.u.values[0] = transform->rotation[2].u.values[2];
            side.u.values[1] = 0.0f;
            side.u.values[2] = -transform->rotation[2].u.values[0];
        } else {
            side.u.values[0] = transform->rotation[1].u.values[0];
            side.u.values[1] = 0.0f;
            side.u.values[2] = transform->rotation[1].u.values[2];
        }
        RS_transformRotateAxisDeg(transform, &side, wanted * frame_seconds);
    }
}

// What an AI needs for something that hovers over the ground: at first it looks for that as steeply down as it can.
AiMoveFreeRoamingHoverModule::AiMoveFreeRoamingHoverModule()
{
    lean.u.values[0] = -0.3f;
    lean.u.values[1] = 0.0f;
    lean.u.values[2] = 0.0f;
}
