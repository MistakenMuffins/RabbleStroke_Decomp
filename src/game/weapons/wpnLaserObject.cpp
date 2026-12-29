// The class OBJlaser.

class type_info;
#pragma implementation "OBJlaser"

#include "globals.h"
#include "objects/object.h"
#include "weapons/laser.h"

// Moves a laser that is an object of its own for one frame. Returns whether it still flies.
int OBJlaser::RS_move()
{
    Transform &transform = RS_changeTransform();
    R3Object *owner = RS_handleToObject(owner_handle);
    Vec3 owner_way;
    Vec3 way;

    if (owner)
        owner_way.RS_setScaled(owner->transform.velocity, frame_seconds);
    else
        owner_way.RS_clear();
    way.RS_setScaled(transform.rotation[2], speed * frame_seconds);
    transform.position.RS_add(owner_way);
    transform.position.RS_add(way);
    range_left -= speed * frame_seconds;
    return range_left > 0.0f;
}

void OBJlaser::RS_delete()
{
    delete this;
}

// Updates a laser that is an object of its own for one frame. It is removed at the end of its way.
void OBJlaser::RS_update()
{
    if (!RS_move())
        RS_objectRemove(this);
}

// Draws a laser that is an object of its own: a white line.
void OBJlaser::RS_draw(int mode)
{
    if (mode == 1) {
        Vec3 end;

        end.RS_setAlong(transform.position, transform.rotation[2], 2.0f);
        RS_lineDraw(&transform.position, &end, 255, 255, 255);
    }
}
