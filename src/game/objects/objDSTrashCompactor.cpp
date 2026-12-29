// The classes OBJDSTrashCompactor, OBJDSTrashCompactorChildObject and WPNLaserDeflect.

// The unnamed namespace is that of d:/Projects/gc/Rogue3/prog/src/objects/objDSTrashCompactor.cpp aYbaaa
#define objDSTrashCompactor // no name

class type_info;
#pragma implementation "OBJDSTrashCompactor"
#pragma implementation "OBJDSTrashCompactorChildObject"
#pragma implementation "WPNLaserDeflect"

#include "characters/character.h"
#include "globals.h"
#include "graphics/image.h"
#include "models/model.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "stdlib.h"
#include "weapons/laser.h"

extern const NodeNames trash_compactor_parts;
extern const char *trash_compactor_model_names[10];

// Whether a shot may bounce off an object once more. Counts that, and gives the shot's place in the list. A shot that is not in it yet gets
// a new place; if there is none left, the oldest one goes.
int RS_shotDeflectorCountBounce(ShotDeflector *deflector, int number, int *index)
{
    for (unsigned int i = deflector->first; i != deflector->end; i = (i + 1) % ShotDeflector::MAX_SHOTS) {
        if (deflector->shots[i].number == number) {
            if ((unsigned int)deflector->shots[i].bounce_count++ < ShotDeflector::MAX_BOUNCES) {
                *index = i;
                return 1;
            }
            if (i != deflector->first) {
                // The others move up. BUG: % 8 takes the wrong one if the shot was at place 7 or after it.
                u16 next = (i + 1) % 8;
                while (next != deflector->end) {
                    deflector->shots[i] = deflector->shots[next];
                    i = next;
                    next = (int)(i + 1) % ShotDeflector::MAX_SHOTS;
                }
                if (deflector->end == 0)
                    deflector->end = ShotDeflector::MAX_SHOTS - 1;
                else
                    deflector->end--;
            } else
                deflector->first = (int)(i + 1) % ShotDeflector::MAX_SHOTS;
            return 0;
        }
    }

    u16 end = (deflector->end + 1) % ShotDeflector::MAX_SHOTS;
    if (end == deflector->first)
        deflector->first = (end + 1) % ShotDeflector::MAX_SHOTS;
    *index = deflector->end;
    deflector->shots[deflector->end].bounce_count = 1;
    deflector->end = end;
    return 1;
}

// A laser shot bounces off an object, up to eight times: makes a new shot that starts where the old one has hit.
void RS_shotDeflectorBounceShot(ShotDeflector *deflector, const Message *message, int handle)
{
    Transform start;
    int index;

    if (!message->hit || !message->direction || !message->get_laser_info)
        return;
    const LaserInfo *info = message->get_laser_info(0);
    if (!info || !RS_shotDeflectorCountBounce(deflector, info->number, &index))
        return;
    start.position = message->hit->position;
    start.speed = 0.0f;
    start.velocity.RS_clear();
    start.scale = 1.0f;
    RS_vec3Reflect(&start.rotation[2], &message->hit->normal_2, message->direction);
    RS_vec3Normalize(&start.rotation[2]);
    start.rotation[0].RS_setPerpendicular(start.rotation[2]);
    RS_vec3Cross(&start.rotation[1], &start.rotation[0], &start.rotation[2]);
    deflector->shots[index].number = RS_laserShotCreate(&info->shot, &start, message->sender_handle, 0.0f, 0.0f, 0, handle, 0);
}

WPNLaserDeflect::WPNLaserDeflect()
{
    first = end = 0;
}

inline OBJDSTrashCompactorChildObject::OBJDSTrashCompactorChildObject(int type) : R3Object(type)
{
}

// Sets up the trash compactor from its level data.
void OBJDSTrashCompactor::RS_init(L3Dobject *record)
{
    L3DtrashCompactor *l3d_obj = static_cast<L3DtrashCompactor *>(record);
    char text[136];

    node_names = &trash_compactor_parts;
    Transform &transform = RS_changeTransform();
    RS_objectSetModelByName(this, l3d_obj->model_name, 0, 0);
    flags |= TRANSFORM_CHANGED;
    RS_l3dGetTransform(&transform, l3d_obj);
    RS_applyTransform();
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);

    for (unsigned int i = 0; i < 10; i++) {
        OBJDSTrashCompactorChildObject *part = new OBJDSTrashCompactorChildObject(GRP_AI);
        parts[i] = part;
        part->RS_init(trash_compactor_model_names[i]);
    }

    sprintf(text, "%s_an", l3d_obj->model_name);
    AnimClip *clip = (AnimClip *)RS_textureFind(text, 0); // it finds any file in memory
    RS_modelInstancePrepareClip(model_handle, clip, &range);
    RS_modelInstanceStartClip(model_handle, &range, 0);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates the Death Star's trash compactor for one frame: the walls come nearer, and its ten parts follow the nodes of its model.
void OBJDSTrashCompactor::RS_update()
{
    Transform place;
    Vec3 velocity;

    WObject::RS_update();
    if (is_moving) {
        progress += frame_seconds * speed;
        if (progress > 1.0f)
            is_moving = 0;
        float frame = progress * 79.0f;
        for (unsigned int part = 10; part < 20; part++)
            RS_modelInstanceSetPartValue(model_handle, part, frame, 0);
        RS_modelInstanceSetTrackFrame(model_handle, 0, frame);
        RS_modelInstanceUpdatePose(model_handle);
    }

    const Transform &transform = this->transform;
    for (unsigned int i = 0; i < 10; i++) {
        RS_modelGetNodeTransform(&place, model_handle, &transform, i);
        place.velocity = zero_vector;
        place.speed = 0.0f;
        if (is_moving && frame_seconds >= 0.000001f) {
            velocity.RS_setDifference(place.position, parts[i]->transform.position);
            velocity.RS_scale(1.0f / frame_seconds);
            if (!RS_isNear(velocity, zero_vector)) {
                place.velocity = velocity;
                place.speed = RS_vec3Length(&velocity);
            }
        }
        parts[i]->RS_changeTransform() = place;
        parts[i]->RS_applyTransform();
        parts[i]->RS_update();
    }
}

OBJDSTrashCompactorChildObject::~OBJDSTrashCompactorChildObject()
{
}

extern "C" {

// Sets up one of the ten parts of the Death Star's trash compactor.
void objDSTrashCompactor__OBJDSTrashCompactorChildObject__RS_init(OBJDSTrashCompactorChildObject *part, const char *model_name)
{
    RS_objectSetModelByName(part, model_name, 0, 0);
    RS_transformReset(&part->RS_changeTransform());
    part->RS_applyTransform();
    RS_objectAddType(part, GRP_DESTRUCTIBLE);
    RS_objectAddType(part, GRP_WALKABLE);
    part->tree_item = RS_collideAddObject(part);
    RS_objectFindRooms(part);
}

// Releases what the object holds in model_handle, without checking that there is something, then deletes it.
void objDSTrashCompactor__OBJDSTrashCompactorChildObject__RS_delete(R3Object *object)
{
    RS_modelInstanceRemove(object->model_handle);
    delete object;
}

}

// A part of the Death Star's trash compactor is hit: the shot bounces off.
int OBJDSTrashCompactorChildObject::RS_handleMessage(Message *message)
{
    RS_showHit(message);
    ShotDeflector &deflector = *this;
    RS_shotDeflectorBounceShot(&deflector, message, handle);
    return -1;
}

// Destructor of the trash compactor: frees the list of its parts. The parts themselves are objects of their own.
OBJDSTrashCompactor::~OBJDSTrashCompactor()
{
    delete[] parts;
}

OBJDSTrashCompactor *OBJDSTrashCompactor::RS_create(int type)
{
    return new OBJDSTrashCompactor(type);
}

// Removes the trash compactor of the Death Star, with its ten parts.
void OBJDSTrashCompactor::RS_delete()
{
    for (unsigned int i = 0; i < 10; i++)
        parts[i]->RS_delete();
    RS_modelInstanceRemove(model_handle);
    delete this;
}

// A level's script has an event for the Death Star's trash compactor: event 0: its walls stop, any other: they move. value: how many
// seconds they take for the whole way.
void OBJDSTrashCompactor::RS_userEvent(unsigned int event, int, float value)
{
    if (event) {
        RS_trashCompactorSetMoving(this, 1);
        RS_trashCompactorSetTime(this, value);
    } else {
        RS_trashCompactorSetMoving(this, 0);
        RS_trashCompactorSetTime(this, value);
    }
}

// Draws the Death Star's trash compactor and its ten parts.
void OBJDSTrashCompactor::RS_draw(int mode)
{
    RS_objectDrawModel(*this, mode, model_handle);
    for (unsigned int i = 0; i < 10; i++)
        parts[i]->RS_draw(mode);
}

// Starts or stops the walls of the trash compactor of the Death Star.
void RS_trashCompactorSetMoving(OBJDSTrashCompactor *object, int is_moving)
{
    object->is_moving = is_moving;
}

// Sets how long the walls of the trash compactor of the Death Star take for their whole way.
void RS_trashCompactorSetTime(OBJDSTrashCompactor *object, float seconds)
{
    object->speed = 1.0f / seconds;
}
