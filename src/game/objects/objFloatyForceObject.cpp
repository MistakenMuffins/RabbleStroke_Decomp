// The classes OBJfloatyForceObject and OBJfloatyForceObjectAI.

class type_info;
#pragma implementation "OBJfloatyForceObject"
#pragma implementation "OBJfloatyForceObjectAI"

#include "ai/homing.h"
#include "audio/events.h"
#include "effects/effect.h"
#include "effects/vfx_color.h"
#include "globals.h"
#include "hud/hud.h"
#include "landscape/water.h"
#include "level_data/level_objects.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/floaty_force_object.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "player/player.h"
#include "scripts/script.h"

// The hull points of an object that floats, as they are on it.
const Vec3 floaty_hull_points[HULL_POINT_COUNT] = {
    VEC3(-0.5f, -0.4f, 10.3f),
    VEC3(-1.0f, -0.7f, 2.5f),
    VEC3(-2.0f, -0.7f, 1.58f),
    VEC3(-4.64f, -0.38f, 1.58f),
    VEC3(-4.64f, -0.38f, 6.5f),
    VEC3(-5.34f, -0.38f, 6.5f),
    VEC3(-5.43f, -0.38f, -0.54f),
    VEC3(-2.0f, -0.7f, -1.04f),
    VEC3(-1.8f, -0.7f, -2.51f),
    VEC3(-0.91f, -0.7f, -2.51f),
    VEC3(-0.91f, -0.7f, -1.8f),
    VEC3(0.91f, -0.7f, -1.8f),
    VEC3(0.91f, -0.7f, -2.51f),
    VEC3(1.8f, -0.7f, -2.51f),
    VEC3(2.0f, -0.7f, -1.04f),
    VEC3(5.43f, -0.38f, -0.54f),
    VEC3(5.34f, -0.38f, 6.5f),
    VEC3(4.64f, -0.38f, 6.5f),
    VEC3(4.64f, -0.38f, 1.58f),
    VEC3(2.0f, -0.7f, 1.58f),
    VEC3(1.0f, -0.7f, 2.5f),
    VEC3(0.5f, -0.4f, 10.3f),
};

// Marks the places on the way of the X-wing that Luke lifts: they are not made into objects.
int RS_floatyPrepareLevelData(L3Dobject *base_l3d_obj)
{
    L3DfloatyForceObject *l3d_obj = (L3DfloatyForceObject *)base_l3d_obj;

    for (int i = 0; i < 5; i++) {
        L3Dobject *key = RS_l3dFromHandle(l3d_obj->keys[i]);

        if (key) {
            L3Dcommon *common = key->RS_getCommon();
            if (common)
                common->flags |= L3D_COMMON_NEVER_FAR;
        }
    }
    return 0;
}

// Moves the points of the X-wing's hull and makes the splashes where it goes through the water: along each line from one point to the next whose
// first point sinks, between the places where the line went through the water in the last frame and now.
void RS_floatyUpdateSplashes(OBJfloatyForceObjectAI *object)
{
    if (!object->has_hull_points || frame_seconds < 0.000001f)
        return;

    const Transform *transform = &object->transform;
    for (int i = 0; i < HULL_POINT_COUNT; i++) {
        Vec3 position;
        Vec3 next_position;
        Vec3 way;
        Vec3 direction;
        int next = (i + 1) % HULL_POINT_COUNT;

        RS_transformPoint(transform, &position, &floaty_hull_points[i]);
        RS_transformPoint(transform, &next_position, &floaty_hull_points[next]);
        object->hull_points[i].velocity.RS_setScaledDifference(position, object->hull_points[i].position, 1.0f / frame_seconds);
        float speed = RS_vec3Length(&object->hull_points[i].velocity);
        if (speed < 0.001f) {
            speed = 0.0f;
            object->hull_points[i].velocity.RS_setAll(speed);
        }
        object->hull_points[i].speed = speed;
        // From the place in the last frame: the new one is only stored after it.
        object->hull_points[i].height = object->hull_points[i].position.u.values[1] - object->water_height;
        object->hull_points[i].position = position;

        way.RS_setDifference(next_position, position);
        float old_crossing = 0.0f;
        old_crossing = object->hull_points[i].crossing;
        float length = VecNormalize(&direction, &way);
        if (direction.u.values[1] != 0.0f) {
            float crossing = (object->water_height - position.u.values[1]) / (-length * -direction.u.values[1]);
            if (crossing >= 0.0f && crossing <= 1.0f)
                object->hull_points[i].crossing = crossing;
            else
                object->hull_points[i].crossing = object->hull_points[i].height > 0.0f ? 0.0f : 1.0f;
        } else
            object->hull_points[i].crossing = object->hull_points[i].height > 0.0f ? 0.0f : 1.0f;

        if (object->hull_points[i].velocity.u.values[1] < 0.0f && old_crossing >= 0.0f && length > 0.0f
            && !fn_8003E6EC(object->hull_points[i].crossing, old_crossing, 0.000001f)) {
            int count = fn_8003E6C4(length * RS_abs(object->hull_points[i].crossing - old_crossing) * 2.0f);
            float step = (object->hull_points[i].crossing - old_crossing) / count;
            float at = step * 0.5f + old_crossing;

            for (; count > 0; count--) {
                Vec3 place;
                Vec3 velocity;
                Vec3 fall;
                Vec3 side;
                Color color;

                place.RS_setAlong(object->hull_points[i].position, way, at);
                at += step;
                color.r = color.g = color.b = 255;
                color.a = RS_randIntRange(20, 50);
                RS_vfxColorGetAtPlace(&color, 4, &place);
                fall.RS_set(0.0f, -RS_randRange(0.0f, 0.4f), 0.0f);
                RS_vec3Cross(&side, &y_vector, &way);
                RS_vec3RemoveAxis(&side, &side, &y_vector);
                RS_vec3Normalize(&side);
                place.RS_addScaled(side, RS_randIntRange(0, 5) * 0.05f);
                velocity.RS_set(0.0f, RS_randRange(0.1f, 0.4f), 0.0f);
                RS_rotateAroundAxisDeg(velocity, velocity, direction, RS_randIntRange(4, 14));
                float growth = RS_randRange(0.3f, 0.6f);
                float start_frame = RS_randFloatMax(2.0f);
                float delay = RS_randFloatMax(0.2f);
                RS_fxSpawnSmokePuff(&place, 0.8f, 0.5f, growth, 10.0f, 4.0f, start_frame, delay, 3.0f, 1, &color, &velocity, &fall);
            }
        }
    }
}

// Sets up the X-wing that Luke lifts out of the swamp, from the level data: its way goes from its own place through up to five
// others. The times are the parts of that way; the last place but one is at 1.
void OBJfloatyForceObjectAI::RS_init(L3Dobject *record)
{
    L3DfloatyForceObject *l3d_obj = static_cast<L3DfloatyForceObject *>(record);
    Matrix34 matrix;
    unsigned int i;

    RS_simpleObjectInit(this, l3d_obj);
    floaty_l3d_obj = l3d_obj;
    hint_area = RS_l3dFromHandle(l3d_obj->hint_area);
    is_hint_shown = 0;
    makes_splashes = 0;
    if (RS_stringCompareNoCase(floaty_l3d_obj->model_name, "xwing_dagobah") == 0)
        makes_splashes = 1;
    has_hull_points = 0;

    RS_l3dGetMatrix(matrix, l3d_obj);
    RS_quatFromMtx(&rotations[0], matrix);
    RS_mtxGetPosition(&positions[0], matrix);
    unsigned int count;
    for (i = 0, count = 1; i < 5; i++) {
        L3Dobject *key = RS_l3dFromHandle(*(floaty_l3d_obj->keys + i));
        if (key) {
            RS_l3dGetMatrix(matrix, key);
            RS_quatFromMtx(&rotations[count], matrix);
            RS_mtxGetPosition(&positions[count], matrix);
            count++;
        }
    }
    key_count = count;

    for (i = 0; i < key_count; i++) {
        times[i] = i ? times[i - 1] + RS_vec3Distance(&positions[i], &positions[i - 1]) : 0.0f;
    }
    float length = times[key_count - 2];
    for (i = 0; i < key_count; i++)
        times[i] /= length;

    time = 0.0f;
    for (i = 0; i < FLOATY_TAP_COUNT; i++)
        taps[i] = -1.0f;
    tap_rate = 0.0f;
    tap_unevenness = 0.0f;
    speed = -1.0f;
    state = FLOATY_LIFTING;
    unk_590[0] = floaty_l3d_obj->unk_a8[0];
    unk_590[1] = floaty_l3d_obj->unk_a8[1];
    unk_590[2] = floaty_l3d_obj->unk_a8[2];
    int can_finish = 0;
    int number = RS_getHandleIndex(floaty_l3d_obj->finish_flag);
    if (number >= 0 && RS_isFlagSet(RS_getHandleIndex(floaty_l3d_obj->finish_flag)))
        can_finish = 1;
    this->can_finish = can_finish;
}

// Updates the X-wing that Luke lifts out of the swamp: shows its hint, moves it along its way at the pace of the player's taps, and
// plays the sounds when it leaves the water or falls back.
void RS_floatyUpdate(OBJfloatyForceObjectAI *object)
{
    int shows_hint = 0;
    PLAYER *player = player_manager->RS_getPlayer(0);

    if (object->hint_area) {
        int is_off = 0;
        int number;
        L3DhintPart *part = object->hint_area->RS_getHintPart();

        if (part) {
            number = RS_getFlagNumber(part->flag);

            if (number && !RS_isFlagSet(number))
                is_off = 1;

            number = RS_getCounterNumber(part->counter);

            if (number) {
                int minimum = part->minimum;

                if (RS_getCounter(number) < minimum)
                    is_off = 1;
            }
        }
        if (!is_off && RS_areaContainsPoint(&player->RS_getTransform()->position, object->hint_area, 1.0f))
            shows_hint = 1;
    }

    if (shows_hint) {
        if (!object->is_hint_shown) {
            RS_hintsShowFloaty(&hints_switch, 0, object->handle);
            object->is_hint_shown = 1;
        }
    } else {
        if (object->is_hint_shown) {
            RS_hintsHideFloaty(&hints_switch, 0, object->handle);
            object->is_hint_shown = 0;
        }
    }

    if (object->taps[0] >= 0.0f) {
        object->taps[0] += frame_seconds;
        if (object->taps[0] > object->taps[1])
            RS_floatyMeasureTaps(object);
    }

    if (!object->has_hull_points && object->makes_splashes == 1) {
        object->water_height = RS_landscapeGetWaterHeight();
        if (object->RS_isWater()) {
            const Transform *place = &object->transform;

            for (int i = 0; i < HULL_POINT_COUNT; i++) {
                RS_transformPoint(place, &object->hull_points[i].position, &floaty_hull_points[i]);
                object->hull_points[i].height = object->hull_points[i].position.u.values[1] - object->water_height;
                object->hull_points[i].velocity.RS_clear();
                object->hull_points[i].speed = 0.0f;
                object->hull_points[i].crossing = -1.0f;
            }
            object->has_hull_points = 1;
        }
    }

    Transform *transform = &object->transform;

    // The best pace is seven and a half taps in a second; five and ten are the limits.
    float slowest = 5.0f;
    float most_uneven = 0.03f;
    float pace = (object->tap_rate - slowest) / slowest;

    if (pace < 0.0f || pace > 1.0f || object->tap_unevenness > most_uneven)
        pace = -1.0f;
    else
        pace = 1.0f - RS_abs(pace - 0.5f) * 2.0f;
    float change = (pace - object->speed) * 0.5f;

    object->speed += change;

    switch (object->state) {
    case FLOATY_LIFTING:
        object->time += object->speed * frame_seconds * 0.2f;
        object->time = RS_max(object->time, 0.0f);
        if (object->time >= 1.0f) {
            if (object->can_finish) {
                if (object->floaty_l3d_obj->last_script)
                    RS_scriptRun(object->floaty_l3d_obj->RS_getAddress(object->floaty_l3d_obj->last_script), 1,
                        object->floaty_l3d_obj, object->floaty_l3d_obj);
                object->state = FLOATY_FINISHING;
            } else {
                if (object->floaty_l3d_obj->first_script)
                    RS_scriptRun(object->floaty_l3d_obj->RS_getAddress(object->floaty_l3d_obj->first_script), 1,
                        object->floaty_l3d_obj, object->floaty_l3d_obj);
                object->state = FLOATY_FALLING;
            }
        }
        RS_floatyUpdateSplashes(object);
        break;
    case FLOATY_FALLING:
        object->speed = -4.5f - RS_abs(1.0f - object->time) * 2.0f;
        object->time += object->speed * frame_seconds * 0.2f;
        if (object->time <= 0.0f) {
            object->time = 0.0f;
            object->state = FLOATY_LIFTING;
        }
        RS_floatyUpdateSplashes(object);
        break;
    case FLOATY_FINISHING:
        object->time += frame_seconds * 0.2f;
        if (object->time >= object->times[object->key_count - 1]) {
            object->time = object->times[object->key_count - 1] - 0.01f;
            object->state = FLOATY_DONE;
        }
        break;
    }

    object->flags |= TRANSFORM_CHANGED;

    unsigned int key;

    for (key = 0; key < object->key_count; key++) {
        if (object->times[key + 1] > object->time)
            break;
    }

    float part = (object->time - object->times[key]) / (object->times[key + 1] - object->times[key]);
    Quaternion rotation;
    Vec3 position;
    Vec3 way;
    Matrix34 matrix;

    RS_quatSlerp(&rotation, &object->rotations[key], &object->rotations[key + 1], part);
    RS_vec3Lerp(&position, &object->positions[key + 1], &object->positions[key], part);
    transform->RS_getWayTo(way, position);
    PSMTXQuat(matrix, &rotation);
    RS_mtxTranslate(matrix, &position);
    RS_transformFromMtxWithSpeed(transform, matrix);

    transform->speed = RS_vec3Normalize(&way);

    float speed;

    if (frame_seconds > 0.0f)
        speed = transform->speed / frame_seconds;
    else
        speed = 0.0f;
    transform->RS_setVelocity(way, speed);

    if (last_floaty_height < -0.7f && transform->position.u.values[1] > -0.7f)
        RS_eventPlayAtObject(*object, "dagobah_xwing_raise");
    if (transform->position.u.values[1] < 0.2f && last_floaty_height > 0.2f)
        RS_eventPlayAtObject(*object, "dagobah_xwing_splash");
    last_floaty_height = transform->position.u.values[1];
}

// Works out how fast and how evenly the player taps to lift the X-wing out of the swamp.
void RS_floatyMeasureTaps(OBJfloatyForceObjectAI *object)
{
    if (object->taps[0] <= 0.0f)
        return;

    float unevenness = 0.0f;
    float total = 0.0f;
    float weights = 0.0f;
    float weight = 1.0f; // the last taps count most
    unsigned int i;

    for (i = 0; i < FLOATY_TAP_COUNT && object->taps[i] > 0.0f; i++) {
        total += object->taps[i];
        if (i)
            unevenness += RS_abs(object->taps[i] - object->taps[i - 1]) * weight;
        weights += weight;
        weight *= 0.5f;
    }

    total /= i;
    unevenness /= weights;
    object->tap_rate = 1.0f / total;
    object->tap_unevenness = unevenness;
}

void OBJfloatyForceObject::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

void OBJfloatyForceObjectAI::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

// The player has tapped the button: the times of his taps move on by one, and a new one starts.
void RS_floatyAddTap(OBJfloatyForceObjectAI *object)
{
    RS_floatyMeasureTaps(object);
    for (int i = FLOATY_TAP_COUNT - 1; i > 0; i--)
        object->taps[i] = object->taps[i - 1];
    object->taps[0] = 0.0f;
}

// The X-wing gets a message: only the effects of a hit are shown.
int OBJfloatyForceObjectAI::RS_handleMessage(Message *message)
{
    RS_showHit(message);
    return -1;
}
