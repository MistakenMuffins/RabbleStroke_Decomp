#ifndef PATH_H
#define PATH_H

// What the functions that move an object along its Path share.

#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "scripts/script.h"

// Path::next_event_distance if no more events follow: farther away than any line is long.
#define NO_LINE_EVENT 10000000.0f

// As the rate of a change: it is over at once.
#define PATH_CHANGE_AT_ONCE 1000000000.0f

// Puts an object onto a line, as RS_pathSetLine does. start: 0 to 1, as a part of the length.
inline void RS_putOnLine(Path *path, L3Dline *l3d_line, float speed, float start, float max_lean, float lean_factor)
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
}

// A distance along a line, kept between its start and its end.
inline float RS_keepOnLine(const LinePlace *line, float distance)
{
    return RS_clamp(distance, 0.0f, line->RS_getLength());
}

// Where a line is now and which way it goes there, in the level, as RS_pathLineGetTransform gives it.
inline void RS_getLineTransform(PathLine *line, Transform *result)
{
    RS_linePlaceGetTransform(line, result, 0);
    result->position.RS_add(line->l3d_obj->position);
}

#endif
