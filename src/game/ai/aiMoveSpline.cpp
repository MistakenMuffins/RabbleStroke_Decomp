#include "ai/homing.h"
#include "ai/path.h"
#include "characters/character.h"
#include "math_asm.h"
#include "models/model.h"
#include "scripts/script.h"

// Puts an object onto the line that its level data says, where that says. If it has to wait for a flag it stands still at first. Returns 0 if it has no line.
int RS_pathInit(Path *path)
{
    L3Dobject *l3d_obj = path->move->l3d_obj;
    L3DlinePart *part = l3d_obj->RS_getLinePart();
    L3Dline *l3d_line;
    if (!part || !(l3d_line = RS_l3dLineFromHandle(part->line)))
        return 0;

    float max_lean;
    float lean_factor;
    float speed;
    L3DspeedPart *speed_part = l3d_obj->RS_getSpeedPart();
    if (speed_part) {
        speed = speed_part->speed;
        max_lean = speed_part->max_lean;
        lean_factor = speed_part->lean_factor;
    } else {
        speed = 30.0f;
        lean_factor = 0.1f;
        max_lean = 30.0f;
    }
    RS_putOnLine(path, l3d_line, speed, part->start, max_lean, lean_factor);

    if (part->height > 0.0f) {
        path->height = part->height;
        path->height_change = part->height_change;
        if (path->height_change > 0.0f) {
            path->sway_rate = 1.0f;
            path->old_sway = 0.0f;
            path->sway_place = 0.0f;
            path->new_sway = RS_randIntMax(100) * path->height_change * 0.01f;
        }
    }
    path->wait_flag = RS_getFlagNumber(part->flag);
    if (path->wait_flag && !RS_isFlagSet(path->wait_flag)) {
        path->old_speed = 0.0f;
        path->speed = 0.0f;
    }
    L3DroamingPart *roaming_part = l3d_obj->RS_getRoamingPart();
    if (roaming_part && roaming_part->moves_on_ground)
        path->moves_on_ground = 1;
    else
        path->moves_on_ground = 0;
    return 1;
}

// The rotation of a transform, without its size.
inline void RS_getRotation(Quaternion *result, const Transform &transform)
{
    Matrix34 matrix;
    Vec3 up;
    RS_setColumn(matrix, 0, transform.rotation[0]);
    RS_setColumn(matrix, 2, transform.rotation[2]);
    RS_vec3Cross(&up, &transform.rotation[2], &transform.rotation[0]);
    RS_setColumn(matrix, 1, up);
    RS_quatFromMtx(result, matrix);
}

// Turns a transform to a rotation; its size is 1 then.
inline void RS_setRotation(Transform &transform, const Quaternion &rotation)
{
    Matrix34 matrix;
    PSMTXQuat(matrix, &rotation);
    RS_mtxTranslate(matrix, &transform.position);
    RS_transformFromMtx(&transform, matrix);
}

// Moves the object of a path along its line for one frame. This changes its speed and does the events that it comes to; at the end it goes on with the next
// line or is removed. The object looks where the line goes, or is turned away from that; it can also keep to the ground instead of the line's height.
void RS_pathFollowerUpdate(Path *path, float seconds)
{
    Transform &transform = path->move->object->RS_changeTransform();

    if (path->wait_flag && RS_isFlagSet(path->wait_flag)) { // it goes on: within a second it is as fast as new_speed
        path->wait_flag = 0;
        path->is_change_by_distance = 0;
        path->is_speed_changing = 1;
        path->change_place = 0.0f;
        path->change_rate = 1.0f;
    }
    float done;
    if (path->is_speed_changing) {
        if (!path->is_change_by_distance) {
            path->change_place += path->change_rate * seconds;
            done = path->change_place;
        } else
            done = (path->change_rate - (path->change_place - path->distance)) / path->change_rate;
        if (done >= 1.0f) {
            path->is_speed_changing = 0;
            path->speed = path->new_speed;
        } else
            path->speed = done * (path->new_speed - path->old_speed) + path->old_speed;
    }
    if (path->turn.is_on && !path->turn.is_by_distance)
        path->turn.place += path->turn.rate * seconds;

    float distance = path->speed * seconds;
    if (distance < 0.0f) {
        if (path->distance + distance < 0.0f) { // it stops at the start
            path->distance = 0.0f;
            path->speed = 0.0f;
            distance = 0.0f;
        }
    } else {
        while (path->distance + distance >= path->next_event_distance) {
            RS_pathRunEvent(path, path->l3d_line->events[path->next_event].event);
            path->next_event++;
            if (path->next_event < path->l3d_line->line.event_count)
                path->next_event_distance = path->l3d_line->events[path->next_event].distance;
            else
                path->next_event_distance = 1000000.0f; // ten times less than NO_LINE_EVENT; probably a slip
        }
    }
    path->distance += distance;

    if (path->distance > path->line.RS_getLength()) {
        path->line_count++;
        L3Dline *l3d_line = path->l3d_line;
        RS_changeCounter(l3d_line->counter, l3d_line->amount);
        RS_changeFlag(l3d_line->flag, l3d_line->flag_change);
        if (l3d_line->script)
            RS_scriptRun(l3d_line->RS_getAddress(l3d_line->script), 1, l3d_line, path->move->l3d_obj);
        if (path->next_l3d_line || RS_pathChooseNextLine(path)) {
            path->distance -= path->line.RS_getLength();
            path->l3d_line = path->next_l3d_line;
            path->next_l3d_line = 0;
            RS_linePlaceInit(&path->line, path->l3d_line);
        } else {
            RS_objectRemove(path->move->object);
            return;
        }
        path->next_event = 0;
        if (path->l3d_line->line.event_count)
            path->next_event_distance = path->l3d_line->events[0].distance;
        else
            path->next_event_distance = NO_LINE_EVENT;
    } else if (path->distance < 0.0f) {
        RS_debugPrint("Warning - spline pos wanted to be negative!\n");
        path->distance = 0.0f;
    }

    RS_linePlaceSetDistance(&path->line, path->distance, path->speed);
    float old_height = transform.position.u.values[1];
    RS_linePlaceGetTransform(&path->line, &transform, &path->l3d_line->position);
    if (path->height > 0.0f)
        transform.position.u.values[1] = old_height;

    if (path->turn.is_on) {
        Quaternion rotation;
        if (path->turn.needs_start)
            RS_getRotation(&path->turn.start, transform);
        else if (path->turn.is_back)
            RS_getRotation(&path->turn.wanted, transform);

        if (path->turn.is_by_distance == 1)
            done = (path->turn.rate - (path->turn.place - path->distance)) / path->turn.rate;
        else
            done = path->turn.place;
        switch (path->turn.easing) {
        case PATH_TURN_EVENLY:
            break;
        case PATH_TURN_EASE_BOTH:
            done = (sinf(done * 3.1415927f - 1.5707964f) + 1.0f) * 0.5f;
            break;
        case PATH_TURN_EASE_IN:
            done = sinf(done * 1.5707964f - 1.5707964f) + 1.0f;
            break;
        case PATH_TURN_EASE_OUT:
            done = sinf(done * 1.5707964f) + 1.0f; // BUG: 1 to 2 instead of 0 to 1, so the turn is over at once
            break;
        }

        if (done >= 1.0f) {
            if (path->turn.is_back)
                path->turn.is_on = 0;
            else {
                path->turn.place = 1.0f;
                path->turn.is_by_distance = 0;
                path->turn.needs_start = 0;
            }
            RS_setRotation(transform, path->turn.wanted);
        } else {
            RS_quatSlerp(&rotation, &path->turn.start, &path->turn.wanted, done);
            RS_setRotation(transform, rotation);
        }
    }

    if (path->height > 0.0f) {
        float sway = 0.0f;
        if (path->height_change > 0.0f) {
            path->sway_place += seconds * path->sway_rate;
            if (path->sway_place > 1.0f) {
                path->old_sway = path->new_sway;
                path->new_sway = RS_randIntMax(100) * path->height_change * 0.01f;
                path->sway_place -= 1.0f;
            }
            sway = RS_sin(path->sway_place * 3.1415927f * 2.0f) * (path->old_sway * (1.0f - path->sway_place) + path->new_sway * path->sway_place);
        }
        path->move->RS_getBlokePlane(); // not used
        float ground = RS_aiMoveGetGroundHeight(path->move, transform.position.u.values[0], transform.position.u.values[1],
                                                transform.position.u.values[2], 0, 0, 0, 0);
        float change = ground + path->height - sway - transform.position.u.values[1];
        transform.position.u.values[1] += change * 2.0f * frame_seconds;
        if (transform.position.u.values[1] < ground)
            transform.position.u.values[1] = ground;
    }
}

// Finds the line that a path goes on with, for its end. The first one with a condition that is true now is taken; if there is none, any one of those
// without a condition, and else the same line starts again. Returns 0 if the object is to go away at the end.
int RS_pathChooseNextLine(Path *path)
{
    L3Dline *l3d_line = path->l3d_line;
    if (l3d_line->is_last)
        return 0;

    unsigned int lines[4]; // those without a condition
    int is_met = 0;
    int count = 0;
    int number; // of a flag, of a counter and of one of the lines
    const L3DlineExit *exit = l3d_line->exits;
    for (int i = 0; i < 4; i++, exit++) {
        if (!RS_l3dLineFromHandle(exit->line))
            continue;
        number = RS_getFlagNumber(exit->flag);
        if (number) {
            if (!RS_isFlagSet(number))
                continue;
            is_met = 1;
        }
        number = RS_getCounterNumber(exit->counter);
        if (number) {
            int value = RS_getCounter(number);
            switch (exit->comparison) {
            case EXIT_NOT_LESS:
                is_met = value >= exit->value;
                break;
            case EXIT_MORE:
                is_met = value > exit->value;
                break;
            case EXIT_EQUAL:
                is_met = value == exit->value;
                break;
            case EXIT_NOT_EQUAL:
                is_met = value != exit->value;
                break;
            case EXIT_LESS:
                is_met = value < exit->value;
                break;
            case EXIT_NOT_MORE:
                is_met = value <= exit->value;
                break;
            }
            if (!is_met)
                continue;
        }
        if (is_met) {
            path->next_l3d_line = RS_l3dLineFromHandle(exit->line);
            if (path->next_l3d_line)
                return 1;
            is_met = 0;
        } else
            lines[count++] = exit->line;
    }
    if (count > 0) {
        number = RS_randIntMax(count);
        if (number >= count)
            number = count - 1;
        path->next_l3d_line = RS_l3dLineFromHandle(lines[number]);
        if (path->next_l3d_line)
            return 1;
    }
    path->next_l3d_line = path->l3d_line;
    return 1;
}

// The object of a path has come to an event of its line: does what that says, unless its flag is not set or its counter is too low.
void RS_pathRunEvent(Path *path, unsigned int event)
{
    int i; // the number of its flag, then that of its counter, then an index
    L3DlineEvent *l3d_event = static_cast<L3DlineEvent *>(RS_l3dObjectFromHandle(event));
    if (!l3d_event)
        return;
    i = RS_getFlagNumber(l3d_event->flag);
    if (i && !RS_isFlagSet(i))
        return;
    i = RS_getCounterNumber(l3d_event->counter);
    if (i && RS_getCounter(i) < l3d_event->minimum)
        return;

    switch (l3d_event->object_class) {
    case L3D_CLASS_LINE_TRIGGER: {
        L3DlineTrigger *trigger = static_cast<L3DlineTrigger *>(l3d_event);
        RS_changeFlag(trigger->action.flag, trigger->action.flag_change);
        RS_changeCounter(trigger->action.counter, trigger->action.amount);
        if (trigger->action.script)
            RS_scriptRunByHandle(&trigger->bytes[trigger->action.script], 1, trigger, path->move->object->handle);
        break;
    }
    case L3D_CLASS_LINE_SPEED: {
        L3DlineSpeed *change = static_cast<L3DlineSpeed *>(l3d_event);
        float speed = change->is_factor ? path->speed * change->speed : change->speed;
        if (!change->place)
            RS_pathSetSpeedTarget(path, speed, change->time, 0);
        else {
            for (i = path->next_event; i < path->l3d_line->line.event_count; i++) {
                if (path->l3d_line->events[i].event == change->place)
                    break;
            }
            if (i >= path->l3d_line->line.event_count)
                return;
            RS_pathSetSpeedTarget(path, speed, path->l3d_line->events[i].distance, 1);
        }
        if (change->script)
            RS_scriptRunByHandle(&change->bytes[change->script], 1, change, path->move->object->handle);
        break;
    }
    case L3D_CLASS_LINE_TURN: {
        L3DlineTurn *change = static_cast<L3DlineTurn *>(l3d_event);
        if (change->is_off)
            return;
        path->turn.start = path->turn.wanted;
        path->turn.is_back = 0;
        path->turn.needs_start = 0;
        if (change->is_turning_back)
            path->turn.is_back = 1;
        else {
            L3Dobject *wanted = change;
            if (change->looks_ahead) { // the next event of this kind says how, and where the turn is over if this one does not
                for (i = path->next_event + 1; i < path->l3d_line->line.event_count; i++) {
                    L3Dobject *next = RS_l3dFromHandle(path->l3d_line->events[i].event);
                    if (next && next->object_class == L3D_CLASS_LINE_TURN) {
                        wanted = next;
                        if (!change->place && change->time <= 0.0f)
                            change->place = next->number;
                        break;
                    }
                }
            }
            if (!path->turn.is_on)
                path->turn.needs_start = 1;
            Matrix34 matrix;
            RS_mtxFromRotX(matrix, wanted->rotation[0]);
            RS_mtxRotY(matrix, wanted->rotation[1]);
            RS_mtxRotZ(matrix, wanted->rotation[2]);
            RS_quatFromMtx(&path->turn.wanted, matrix);
        }
        if (!change->place) {
            if (change->time <= 0.0f)
                path->turn.rate = PATH_CHANGE_AT_ONCE;
            else
                path->turn.rate = 1.0f / change->time;
            path->turn.place = 0.0f;
            path->turn.is_by_distance = 0;
        } else {
            for (i = path->next_event; i < path->l3d_line->line.event_count; i++) {
                if (path->l3d_line->events[i].event == change->place)
                    break;
            }
            if (i >= path->l3d_line->line.event_count)
                return;
            float place = path->l3d_line->events[i].distance;
            float distance = place - path->distance;
            if (distance <= 0.0f) {
                path->turn.place = 0.0f;
                path->turn.rate = PATH_CHANGE_AT_ONCE;
                path->turn.is_by_distance = 0;
            } else {
                path->turn.place = place;
                path->turn.rate = distance;
                path->turn.is_by_distance = 1;
            }
        }
        switch (change->easing) {
        case LINE_TURN_EASE_BOTH:
            path->turn.easing = PATH_TURN_EASE_BOTH;
            break;
        case LINE_TURN_EASE_IN:
            path->turn.easing = PATH_TURN_EASE_IN;
            break;
        case LINE_TURN_EASE_OUT:
            path->turn.easing = PATH_TURN_EASE_OUT;
            break;
        default:
            path->turn.easing = PATH_TURN_EVENLY;
            break;
        }
        path->turn.is_on = 1;
        break;
    }
    case L3D_CLASS_LINE_38:
        path->move->RS_onLineEvent(l3d_event);
        break;
    }
}

// Turns the object of a path away from the way of the line, over a time in seconds. angles: in degrees, 0: it turns back to the way of the line. is_relative:
// the angles are from the way that the object has now.
void RS_pathSetAttitudeBlend(Path *path, const Vec3 *angles, int is_relative, float time)
{
    path->turn.start = path->turn.wanted;
    path->turn.is_back = 0;
    path->turn.needs_start = 0;
    if (!path->turn.is_on)
        path->turn.needs_start = 1;
    if (!angles) {
        if (!path->turn.is_on)
            return;
        path->turn.is_back = 1;
    } else {
        Matrix34 matrix;
        if (is_relative) {
            Transform transform = path->move->object->transform;
            if (angles->u.values[0] != 0.0f)
                RS_mtxRotateLocalAxisDeg(&transform, 0, angles->u.values[0]);
            if (angles->u.values[1] != 0.0f)
                RS_mtxRotateLocalAxisDeg(&transform, 1, angles->u.values[1]);
            if (angles->u.values[2] != 0.0f)
                RS_mtxRotateLocalAxisDeg(&transform, 2, angles->u.values[2]);
            Mtx43ToMtxScaled(&transform, matrix);
        } else {
            RS_mtxFromRotX(matrix, angles->u.values[0]);
            RS_mtxRotY(matrix, angles->u.values[1]);
            RS_mtxRotZ(matrix, angles->u.values[2]);
        }
        RS_quatFromMtx(&path->turn.wanted, matrix);
    }
    if (time == 0.0f)
        time = 1.0f;
    path->turn.place = 0.0f;
    path->turn.is_by_distance = 0;
    path->turn.rate = 1.0f / time;
    path->turn.is_on = 1;
}

// Puts something onto the line of an L3DlinePart, where that says.
void RS_pathLineInitFromPart(PathLine *line, const L3DlinePart *part)
{
    L3Dline *l3d_line = RS_l3dLineFromHandle(part->line);
    if (!l3d_line) {
        RS_debugPrint("AiSpline::Error not attached to a spline\n");
        return;
    }
    line->next_l3d_line = 0;
    line->l3d_obj = l3d_line;
    RS_linePlaceInit(line, l3d_line);
    RS_linePlaceSetLean(line, 45.0f, 0.1f);
    RS_pathLineFindEnds(line);
    if (part->line_start <= 1.0f)
        line->distance = part->line_start * line->RS_getLength();
    else
        line->distance = 0.0f;
    RS_linePlaceSetDistance(line, line->distance, 0.0f);
}

// Moves on along a line, onto the next one at its end; without one it stays there.
void RS_pathLineAdvance(PathLine *line, float distance, float speed)
{
    line->distance += distance;
    if (line->distance > line->RS_getLength()) {
        L3Dline *l3d_line = line->l3d_obj;
        RS_changeCounter(l3d_line->counter, l3d_line->amount);
        RS_changeFlag(l3d_line->flag, l3d_line->flag_change);
        if (line->next_l3d_line || RS_pathLineChooseNextLine(line)) {
            line->distance -= line->RS_getLength();
            line->l3d_obj = line->next_l3d_line;
            line->next_l3d_line = 0;
            RS_linePlaceInit(line, line->l3d_obj);
        } else
            line->distance = line->RS_getLength();
    }
    line->distance = RS_keepOnLine(line, line->distance);
    RS_linePlaceSetDistance(line, line->distance, speed);
}

// The same as RS_pathChooseNextLine for a line without a Path: that only starts again if it is a loop. Returns whether it goes on.
int RS_pathLineChooseNextLine(PathLine *line)
{
    L3Dline *l3d_line = line->l3d_obj;
    if (l3d_line->is_last)
        return 0;

    unsigned int lines[4]; // those without a condition
    int is_met = 0;
    int count = 0;
    int number; // of a flag, of a counter and of one of the lines
    const L3DlineExit *exit = l3d_line->exits;
    for (int i = 0; i < 4; i++, exit++) {
        if (!RS_l3dLineFromHandle(exit->line))
            continue;
        number = RS_getFlagNumber(exit->flag);
        if (number) {
            if (!RS_isFlagSet(number))
                continue;
            is_met = 1;
        }
        number = RS_getCounterNumber(exit->counter);
        if (number) {
            int value = RS_getCounter(number);
            switch (exit->comparison) {
            case EXIT_NOT_LESS:
                is_met = value >= exit->value;
                break;
            case EXIT_MORE:
                is_met = value > exit->value;
                break;
            case EXIT_EQUAL:
                is_met = value == exit->value;
                break;
            case EXIT_NOT_EQUAL:
                is_met = value != exit->value;
                break;
            case EXIT_LESS:
                is_met = value < exit->value;
                break;
            case EXIT_NOT_MORE:
                is_met = value <= exit->value;
                break;
            }
            if (!is_met)
                continue;
        }
        if (is_met) {
            line->next_l3d_line = RS_l3dLineFromHandle(exit->line);
            if (line->next_l3d_line)
                return 1;
            is_met = 0;
        } else
            lines[count++] = exit->line;
    }
    if (count > 0) {
        number = RS_randIntMax(count);
        if (number >= count)
            number = count - 1;
        line->next_l3d_line = RS_l3dLineFromHandle(lines[number]);
        if (line->next_l3d_line)
            return 1;
    }
    if (line->is_loop) {
        line->next_l3d_line = line->l3d_obj;
        return 1;
    }
    line->next_l3d_line = 0;
    return 0;
}

// Constructor of Path: an object gets a path, but no line yet.
Path::Path(AIMOVE *move) : move(move)
{
    RS_memClear(&line, sizeof(line));
}

// Puts an object onto a line, at start (0 to 1, as a part of its length), and lets it follow that with this speed. Always returns 1. unused_1 and unused_2
// are not used.
int RS_pathSetLine(Path *path, L3Dline *l3d_line, float speed, float start, float unused_1, float unused_2, float max_lean, float lean_factor)
{
    path->l3d_line = l3d_line;
    path->next_l3d_line = 0;
    RS_linePlaceInit(&path->line, l3d_line);
    RS_linePlaceSetLean(&path->line, max_lean, lean_factor);
    path->line_count = 0;
    path->old_speed = path->new_speed = speed;
    path->is_speed_changing = 0;
    path->turn.is_on = 0;
    path->speed = speed;
    path->wait_flag = 0;
    if (start <= 1.0f)
        path->distance = start * path->line.RS_getLength();
    else
        path->distance = 0.0f;
    if (l3d_line->line.event_count)
        path->next_event_distance = l3d_line->events[0].distance;
    else
        path->next_event_distance = NO_LINE_EVENT;
    path->next_event = 0;
    path->height = path->height_change = 0.0f;
    R3Object *object = path->move->object;
    Transform &transform = object->RS_changeTransform();
    RS_linePlaceSetDistance(&path->line, path->distance, 0.0f);
    RS_linePlaceGetTransform(&path->line, &transform, &path->l3d_line->position);
    path->move->object->RS_applyTransform();
    return 1;
}

// Whether an object of the level data has a line to follow.
int RS_l3dObjectHasLine(L3Dobject *l3d_obj)
{
    L3DlinePart *part = l3d_obj->RS_getLinePart();
    if (!part)
        return 0;
    return RS_l3dLineFromHandle(part->line) != 0;
}

// Makes the speed on a path change to another one, bit by bit. mode 0: time is how many seconds that takes; else: how far along the line it is done.
void RS_pathSetSpeedTarget(Path *path, float speed, float time, int mode)
{
    path->new_speed = speed;
    if (speed == path->speed)
        return;
    path->old_speed = path->speed;

    if (mode == 0) {
        if (time <= 0.0f)
            path->change_rate = PATH_CHANGE_AT_ONCE;
        else
            path->change_rate = 1.0f / time;
        path->change_place = 0.0f;
        path->is_change_by_distance = 0;
    } else {
        float distance = time - path->distance;
        if (distance <= 0.0f) {
            path->change_place = 0.0f;
            path->change_rate = PATH_CHANGE_AT_ONCE;
            path->is_change_by_distance = 0;
        } else {
            path->change_place = time;
            path->change_rate = distance;
            path->is_change_by_distance = 1;
            if (path->old_speed == 0.0f) // from 0 it would never get anywhere
                path->old_speed = 0.5f;
        }
    }
    path->is_speed_changing = 1;
}

// Lets something wait on its path until a flag of the level is set. unused is not used.
void RS_pathWaitForFlag(Path *path, int flag, float unused)
{
    if (flag > 0 && !RS_isFlagSet(flag)) {
        path->wait_flag = flag;
        path->old_speed = 0.0f;
        path->speed = 0.0f;
    }
}

// Where on the line of a path an event is, from its handle; -1 if it is not on that.
float RS_pathDistanceOfLink(const Path *path, unsigned int event)
{
    if (RS_getHandleKind(event) != HANDLE_LEVEL_DATA)
        return -1.0f;
    L3Dline *l3d_line = path->l3d_line;
    for (int i = 0; i < l3d_line->line.event_count; i++) {
        if (l3d_line->events[i].event == event)
            return l3d_line->events[i].distance;
    }
    return -1.0f;
}

// Constructor of PathLine: it has no line yet.
PathLine::PathLine()
{
    l3d_obj = 0;
    next_l3d_line = 0;
    is_loop = 1;
    RS_memClear(static_cast<LinePlace *>(this), sizeof(LinePlace));
}

// Puts something onto the line that an object follows, if that has one.
void RS_pathLineInitFromObject(PathLine *line, L3Dobject *l3d_obj)
{
    L3DlinePart *part = l3d_obj->RS_getLinePart();
    if (part)
        RS_pathLineInitFromPart(line, part);
}

// Puts something at the start of a line.
void RS_pathLineInit(PathLine *line, L3Dline *l3d_line)
{
    line->next_l3d_line = 0;
    line->l3d_obj = l3d_line;
    RS_linePlaceInit(line, l3d_line);
    RS_linePlaceSetLean(line, 45.0f, 0.1f);
    RS_pathLineFindEnds(line);
    line->distance = 0.0f;
    RS_linePlaceSetDistance(line, line->distance, 0.0f);
}

// Where a line is now, in the level: its points are relative to the position of the object that it was made from.
void RS_pathLineGetPosition(PathLine *line, Vec3 *result)
{
    result->RS_setSum(line->position, line->l3d_obj->position);
}

// Where a line is now and which way it goes, seen from the object of the level data that it was made from.
void RS_pathLineGetLocalTransform(PathLine *line, Transform *result)
{
    RS_linePlaceGetTransform(line, result, 0);
}

// Where a line is now and which way it goes there, in the level.
void RS_pathLineGetTransform(PathLine *line, Transform *result)
{
    RS_getLineTransform(line, result);
}

// How far along a line the place on it is that is next to position.
float RS_pathLineFindDistance(PathLine *line, const Vec3 *position)
{
    float distance = RS_linePlaceFindNearest(line, position, &line->l3d_obj->position, line->is_loop);
    return RS_keepOnLine(line, distance);
}

// Works out where a line starts and where it ends, in the level, and which way it goes there. The line stays at its end then.
void RS_pathLineFindEnds(PathLine *line)
{
    RS_linePlaceSetDistance(line, 0.0f, 0.0f);
    RS_getLineTransform(line, &line->start);
    RS_linePlaceSetDistance(line, line->RS_getLength(), 0.0f);
    RS_getLineTransform(line, &line->end);
}
