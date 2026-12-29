// The classes AIMOVEwalker and OBJwalker.

class type_info;
#pragma implementation "AIMOVEwalker"
#pragma implementation "OBJwalker"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"
#include "player/stats.h"
#include "player_craft/player_walker.h"
#include "scripts/script.h"

static inline int RS_isWaitFlagSet(unsigned short number) { return RS_isFlagSet(number); }

// Moves a walker that the computer controls for one frame: along its path, or as its bot says. The animation of its steps says how fast it goes. It
// starts and stops at the end of a step, and turns on the spot when it stands. The further away it is, the less often its animation moves.
void AIMOVEwalker::RS_updateWalk()
{
    Transform &transform = object->RS_changeTransform();
    AstHandler *animation = RS_aiGetAnimation();

    if (control == 0) {
        if (path->wait_flag && !RS_isWaitFlagSet(path->wait_flag)) {
            transform.position.u.values[1] = RS_aiMoveGetGroundHeight(this, transform.position.u.values[0], transform.position.u.values[1] + 2.0f,
                                                                      transform.position.u.values[2], 0, 0, 1, 0);
            return;
        }
        if (state == WALKER_STANDS && !wait && path->speed != 0.0f) {
            speed = usual_speed = path->new_speed;
            RS_startState(WALKER_WALKS, &transform, animation);
        }
    }
    if (unk_61 && !wait && control == 0 && ground_handle == -1)
        walker_unk_1e0();
    if (control == 1)
        speed = transform.speed;
    else if (control == 2)
        speed = transform.speed;

    float turn_speed = bot ? bot->turn_speed : 0.0f;
    switch (state) {
    case WALKER_STANDS:
        if (speed >= 1.0f) {
            RS_startState(WALKER_WALKS, &transform, animation);
        } else if (bot) {
            if (turn_speed > 0.0f)
                RS_startState(WALKER_TURNS, &transform, animation);
            else if (turn_speed < 0.0f)
                RS_startState(WALKER_TURNS_BACK, &transform, animation);
        }
        break;
    case WALKER_WALKS:
        if (speed < 1.0f) {
            float progress = RS_astGetProgress(animation);
            if (progress > 0.45f && progress < 0.6f)
                RS_startState(WALKER_STANDS, &transform, animation);
        } else {
            RS_astSetSpeed(*animation, speed, 1);
        }
        break;
    case WALKER_TURNS:
        if (speed >= 1.0f) {
            RS_startState(WALKER_WALKS, &transform, animation);
        } else if (turn_speed > 0.0f) {
            float animation_speed = turn_speed / (3.1415927f / 2.0);
            if (animation_speed > 2.0f)
                animation_speed = 2.0f;
            RS_astSetSpeed(*animation, animation_speed, 0);
        } else if (turn_speed == 0.0f) {
            if (walker_flags & WALKER_TURN_DONE)
                RS_startState(WALKER_STANDS, &transform, animation);
        } else {
            RS_startState(WALKER_TURNS_BACK, &transform, animation);
        }
        break;
    case WALKER_TURNS_BACK:
        if (speed >= 1.0f) {
            RS_startState(WALKER_WALKS, &transform, animation);
        } else if (turn_speed < 0.0f) {
            float animation_speed = -turn_speed / (3.1415927f / 2.0);
            if (animation_speed > 2.0f)
                animation_speed = 2.0f;
            RS_astSetSpeed(*animation, animation_speed, 0);
        } else if (turn_speed == 0.0f) {
            if (walker_flags & WALKER_TURN_DONE)
                RS_startState(WALKER_STANDS, &transform, animation);
        } else {
            RS_startState(WALKER_TURNS, &transform, animation);
        }
        break;
    }

    if (state == WALKER_TURNS || state == WALKER_TURNS_BACK) {
        if (walker_flags & WALKER_TURN_DONE) {
            walker_flags &= ~WALKER_TURN_DONE;
            if (bot)
                bot->flags |= BOT_KEEPS_TURNING;
        }
        if (!(walker_flags & WALKER_TURN_HALF_DONE)) {
            if (RS_astGetProgress(animation) >= 0.5f)
                walker_flags |= WALKER_TURN_HALF_DONE;
        } else if (RS_astGetProgress(animation) < 0.5f) {
            walker_flags = walker_flags & ~WALKER_TURN_HALF_DONE | WALKER_TURN_DONE;
            if (bot)
                bot->flags &= ~BOT_KEEPS_TURNING;
        }
    }

    Vec3 motion;
    motion = animation->RS_getAnimationVelocity();
    TOWcableTarget *target = dynamic_cast<TOWcableTarget *>(object);
    if (target && target->has_tow_cable)
        motion.RS_clear();
    if (wait)
        RS_updateWaiting(motion.u.values[2]);

    switch (control) {
    case 0:
        if (RS_abs(motion.u.values[2] - transform.speed) > 0.001f)
            RS_pathSetSpeedTarget(path, motion.u.values[2], 0.0f, 0);
        transform.rotation[1].u.values[2] = 0.0f;
        transform.rotation[1].u.values[1] = 1.0f;
        transform.rotation[1].u.values[0] = 0.0f;
        RS_vec3Cross(&transform.rotation[0], &transform.rotation[1], &transform.rotation[2]);
        RS_vec3CrossNormalized(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
        RS_vec3Cross(&transform.rotation[0], &transform.rotation[1], &transform.rotation[2]);
        transform.position.u.values[1] = RS_aiMoveGetGroundHeight(this, transform.position.u.values[0], transform.position.u.values[1] + 2.0f,
                                                                  transform.position.u.values[2], 0, 0, 1, 0);
        break;
    case 1: {
        float difference = motion.u.values[2] - transform.speed;
        if (RS_abs(difference) > 0.001f) {
            Vec3 step;
            step.RS_setScaled(transform.rotation[2], difference);
            transform.position.RS_addScaled(step, frame_seconds);
        }
        break;
    }
    case 7:
        if (walker_flags & WALKER_KEEPS_TO_GROUND)
            transform.position.u.values[1] = RS_aiMoveGetGroundHeight(this, transform.position.u.values[0], transform.position.u.values[1] + 2.0f,
                                                                      transform.position.u.values[2], 0, 0, 1, 0);
        break;
    }

    float distance = RS_camerasGetNearestZoomedDistance(&transform.position);
    float interval;
    if (state == WALKER_DESTROYED) {
        interval = 0.0f;
    } else {
        float start;
        float end;
        RS_getAnimationRange(&start, &end);
        interval = (distance - start) * (10.0f / game_frame_rate / (end - start)) + 1.0f / game_frame_rate;
        if (interval <= 1.0f / game_frame_rate)
            interval = 0.0f;
        else if (interval >= 10.0f / game_frame_rate)
            interval = 10.0f / game_frame_rate;
    }
    animation->update_interval = interval;
}

// Starts a state of a walker (WALKER_...) with its animation. While it turns on the spot, its bot has to go on turning until a step is over.
void AIMOVEwalker::RS_startState(int state, const Transform *transform, AstHandler *animation)
{
    this->state = state;
    switch (this->state) {
    case WALKER_STANDS:
        RS_astPlay(*animation, 2, 1.0f, 0);
        break;
    case WALKER_WALKS:
        RS_astPlay(*animation, 1, transform->speed, 1);
        break;
    case WALKER_TURNS:
        RS_astPlay(*animation, static_cast<OBJwalker *>(object)->RS_getTurnAnimation(), 1.0f, 0);
        break;
    case WALKER_TURNS_BACK:
        RS_astPlay(*animation, static_cast<OBJwalker *>(object)->RS_getTurnBackAnimation(), 1.0f, 0);
        break;
    }

    if (this->state == WALKER_TURNS || this->state == WALKER_TURNS_BACK) {
        walker_flags &= ~(WALKER_TURN_HALF_DONE | WALKER_TURN_DONE);
        if (bot)
            bot->flags |= BOT_KEEPS_TURNING;
    } else if (bot) {
        bot->flags &= ~BOT_KEEPS_TURNING;
    }
}

// Destroys a walker: the animation of its fall starts, and it does not shoot any more. If that counts for the player, it is counted and its script runs.
void AIMOVEwalker::RS_destroy(int number, float speed, int killer)
{
    state = WALKER_DESTROYED;
    RS_astPlay(*RS_aiGetAnimation(), number, speed, 0);
    RS_aiRemoveFromSides(this);
    AIfire *weapon = RS_aiGetWeapons();
    if (weapon)
        RS_aiFireStop(weapon);

    if (is_counted && !(object->object_flags & OBJECT_IS_COUNTED)) {
        L3DpickupPart *part = l3d_obj->RS_getPickupPart();
        if (part && part->pickup_script) {
            if (killer != -1)
                RS_scriptRunByHandle(l3d_obj->RS_getAddress(part->pickup_script), 1, l3d_obj, killer);
            else
                RS_scriptRun(l3d_obj->RS_getAddress(part->pickup_script), 1, l3d_obj, l3d_obj);
        }
        Message message;
        RS_initMessage(message);
        message.sender_handle = killer;
        RS_statsOnObjectKilled(&level_stats, object, l3d_obj, &message);
        object->object_flags |= OBJECT_IS_COUNTED;
    }
}

extern "C" {

// Does nothing.
void fn_7F2EE568(AIMOVEwalker *walker)
{
    unsigned char unused[136];
}

}

// Whether a walker that waits at a place on its path can go on: when the time is over, when something has hit it, or when a flag or the counters of the
// level say so.
int AIMOVEwalker::RS_isWaitOver()
{
    int is_over = 0;

    wait_time -= frame_seconds;
    if (wait_time <= 0.0f) {
        wait_time = 0.0f;
        is_over = 1;
    }
    if (this->wait->ends_with_hit && was_hit)
        is_over = 1;

    L3DlineWait *wait = this->wait;
    int number = RS_getHandleIndex(wait->end_flag);
    if (number >= 0 && RS_isFlagSet(number))
        is_over = 1;

    number = RS_getHandleIndex(wait->end_counter);
    if (number >= 0 && RS_getCounter(number) >= wait->end_minimum)
        is_over = 1;

    number = RS_getHandleIndex(wait->other_counter);
    if (number >= 0) {
        int value_counter = RS_getHandleIndex(wait->value_counter);
        if (value_counter >= 0) {
            int other = RS_getCounter(number);
            int value = RS_getCounter(value_counter);

            switch (wait->comparison) {
            case COMPARE_EQUAL:
                if (other == value)
                    is_over = 1;
                break;
            case COMPARE_NOT_EQUAL:
                if (other != value)
                    is_over = 1;
                break;
            case COMPARE_LESS:
                if (other > value)
                    is_over = 1;
                break;
            case COMPARE_NOT_MORE:
                if (other >= value)
                    is_over = 1;
                break;
            case COMPARE_MORE:
                if (other < value)
                    is_over = 1;
                break;
            case COMPARE_NOT_LESS:
                if (other <= value)
                    is_over = 1;
                break;
            }
        }
    }
    return is_over;
}

// Gives a walker that the computer controls its first values.
void AIMOVEwalker::RS_initFromLevel(L3Dobject *l3d_obj, int flags, int unk_r6, int is_attacking)
{
    RS_aiMoveInit(this, l3d_obj, flags, unk_r6);
    if (path)
        speed = usual_speed = path->speed;
    else
        speed = usual_speed = 0.0f;
    is_counted = 0;
    walker_flags = 0;
    unk_61 = is_attacking;
    object->object_flags |= OBJECT_FLAT_ON_RADAR;
}

// Lets a walker attack by itself while it follows its path, or not.
void AIMOVEwalker::RS_setAttacking(int is_attacking)
{
    unk_61 = is_attacking;
}

// A walker is destroyed: it stands still from now on, and stays in the level.
int AIMOVEwalker::RS_destroyObject(Message *message)
{
    object->RS_destroyed(message);
    Transform &transform = object->RS_changeTransform();
    transform.speed = 0.0f;
    transform.velocity.u.values[0] = 0.0f;
    transform.velocity.u.values[1] = 0.0f;
    transform.velocity.u.values[2] = 0.0f;
    object->RS_applyTransform();
    return 1;
}

// A walker stops at a place on its path and waits there, unless it is destroyed.
void AIMOVEwalker::RS_onLineEvent(L3DlineEvent *event)
{
    L3DlineWait *wait = static_cast<L3DlineWait *>(event);

    if (state == WALKER_DESTROYED)
        return;

    Transform *transform = &object->transform;
    AstHandler *animation = RS_aiGetAnimation();
    this->wait = wait;
    wait_time = wait->time;
    if (wait_time == 0.0f)
        wait_time = 1e37f;
    was_hit = 0;
    RS_startState(WALKER_STANDS, transform, animation);
    usual_speed = path->new_speed;
    speed = 0.0f;
    if (this->wait->script)
        RS_scriptRun(this->wait->RS_getAddress(this->wait->script), 1, l3d_obj, l3d_obj);
}

// Sets how fast a walker usually is.
void AIMOVEwalker::RS_setUsualSpeed(float speed)
{
    usual_speed = speed;
}

// The flags that a walker has at first when it roams: ROAMING_... It is on from the start only where Global_800A0908::has_no_landscape is not set.
int AIMOVEwalker::RS_getRoamingFlags()
{
    if (current_game->has_no_landscape)
        return ROAMING_ON_GROUND | ROAMING_IGNORES_LANDSCAPE;
    return ROAMING_ON_GROUND | ROAMING_IGNORES_LANDSCAPE | ROAMING_AVOIDS_OBSTACLES;
}

// The flags that its bot has at first.
int AIMOVEwalker::RS_getBotFlags()
{
    return BOT_NEVER_RUNS_AWAY;
}

// The kind of its bot.
int AIMOVEwalker::RS_getBotKind()
{
    return 4;
}

// 0: a player on foot who runs into it takes no damage.
int AIMOVEwalker::RS_aiMoveGetCrashDamage()
{
    return 0;
}

// Whether a walker stands still: its animation for that has come to the end once.
int AIMOVEwalker::RS_isStanding()
{
    AstHandler *animation = RS_aiGetAnimation();
    if (animation->current_animation != 2 || RS_astGetProgress(animation) < 1.0f)
        return 0;
    return 1;
}

// Updates a walker while it waits at a place on its path. The second parameter is not used.
void AIMOVEwalker::RS_updateWaiting(float)
{
    if (RS_isWaitOver())
        RS_endWaiting();
}

// A walker that has waited at a place on its path goes on, as fast as before.
void AIMOVEwalker::RS_endWaiting()
{
    wait = 0;
    speed = usual_speed;
    if (state == WALKER_STANDS && speed != 0.0f) {
        Transform &transform = object->RS_changeTransform();
        RS_startState(WALKER_WALKS, &transform, RS_aiGetAnimation());
    }
}

// The distances from the camera where the animation of a walker starts to move less often, and where that ends: so far away that it never does.
// AIMOVEwalker's version of RS_getAnimationRange.
void AIMOVEwalker::RS_getAnimationRange(float *start, float *end)
{
    *end = *start = 10000.0f;
}

// Starts the effect of a hit on a walker.
void OBJwalker::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    if (RS_objOwnerPlayerIndex(this) >= 0) {
        if (message->type == MESSAGE_FLAK)
            RS_eventPlayFromHitAtObject(this, message, "VFX_defaultHitPlayerWorld");
        else
            RS_eventPlayFromHitAtObject(this, message, "VFX_defaultHitPlayer");
    } else {
        RS_eventPlayFromHitAtObject(this, message, "VFX_defaultHit");
    }
}

// Draws a walker, or its shadow (mode 0).
void OBJwalker::RS_draw(int mode)
{
    if (mode == 0)
        RS_modelInstanceCastShadow(model_handle, matrix, 0.5f);
    else
        RS_objectDrawModel(*this, mode, model_handle);
}

// Turns the head or the gun of a walker back to the front by one frame's part, 100 degrees in a second. The angles are in radians.
void OBJwalker::RS_relaxAim(float *side, float *up)
{
    float new_side = *side;
    float new_up = *up;
    float step = frame_seconds * 1.7453293f;

    if (new_side > 0.0f) {
        new_side -= step;
        if (new_side < 0.0f)
            new_side = 0.0f;
    } else if (new_side < 0.0f) {
        new_side += step;
        if (new_side > 0.0f)
            new_side = 0.0f;
    }
    if (new_up > 0.0f) {
        new_up -= step;
        if (new_up < 0.0f)
            new_up = 0.0f;
    } else if (new_up < 0.0f) {
        new_up += step;
        if (new_up > 0.0f)
            new_up = 0.0f;
    }
    *side = new_side;
    *up = new_up;
}

int OBJwalker::RS_getTurnAnimation()
{
    return 0;
}

int OBJwalker::RS_getTurnBackAnimation()
{
    return 0;
}
