// The class CSServices.

class type_info;
#pragma implementation "CSServices"

#include "audio/level_audio.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "system/pad.h"

// Hides the level's objects for a scene: those that the scripts have listed, or all others. The players' wingmen always are.
void RS_csServicesHideObjects(CSServices *services)
{
    int wingmen[8];

    if (services->mode == CS_HIDES_NOTHING) {
        services->hidden.count = 0;
        return;
    }

    if (services->mode == CS_HIDES_LIST) {
        if (services->listed.count) {
            for (unsigned int i = 0; i < services->listed.count; i++) {
                RS_l3dSetHidden(services->listed.objects[i], 1);
                RecordObjectIterator iterator;
                for (int handle = RS_recordObjectIterFirst(services->listed.objects[i],
                                                           &iterator); handle != -1; handle = RS_recordObjectIterNext(&iterator)) {
                    R3Object *object = RS_handleToObject(handle);
                    if (object && object->RS_getPriority() <= 14 && !object->RS_isHidden()) {
                        object->RS_setHidden(1, 0);
                        services->hidden.handles[services->hidden.count++] = handle;
                        object->RS_hide(1);
                    }
                }
            }
        }
    } else {
        services->hidden.count = 0;
        for (unsigned int type = 0; type < OBJECT_TYPE_COUNT; type++) {
            ObjectIterator iterator;
            for (int handle = RS_objectIterFirst(type, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
                if (services->hidden.RS_find(handle) == services->hidden.count) {
                    WObject *object = RS_handleResolve(handle);
                    if (object->RS_getPriority() <= 14 && !object->RS_isHidden())
                        services->hidden.handles[services->hidden.count++] = handle;
                }
            }
        }
        if (services->listed.count) {
            for (unsigned int i = 0; i < services->listed.count; i++) {
                RecordObjectIterator iterator;
                for (int handle = RS_recordObjectIterFirst(services->listed.objects[i],
                                                           &iterator); handle != -1; handle = RS_recordObjectIterNext(&iterator))
                    services->hidden.RS_remove(handle);
            }
        }
        for (unsigned int i = 0; i < services->hidden.count; i++) {
            if (services->hidden.handles[i] != -1) {
                R3Object *object = RS_handleToObject(services->hidden.handles[i]);
                if (!object->RS_isHidden()) {
                    object->RS_setHidden(1, 0);
                    object->RS_hide(1);
                }
            }
        }
    }

    int count = RS_wingmenGetHandles(&ai_shared, 8, wingmen);
    for (int i = 0; i < count; i++) {
        R3Object *object = RS_handleToObject(wingmen[i]);
        if (!object->RS_isHidden()) {
            object->RS_setHidden(1, 0);
            object->RS_hide(1);
        }
    }
}

// Shows the objects again that RS_csServicesHideObjects has hidden, and forgets the list of the scripts.
void RS_csServicesShowObjects(CSServices *services)
{
    int wingmen[8];

    for (unsigned int i = 0; i < services->hidden.count; i++) {
        R3Object *object = RS_handleToObject(services->hidden.handles[i]);
        if (object && object->RS_isHidden()) {
            object->RS_hide(0);
            object->RS_setHidden(0, 0);
        }
    }
    services->hidden.count = 0;

    for (unsigned int i = 0; i < services->listed.count; i++)
        RS_l3dSetHidden(services->listed.objects[i], 0);
    services->listed.count = 0;

    int count = RS_wingmenGetHandles(&ai_shared, 8, wingmen);
    for (int i = 0; i < count; i++) {
        R3Object *object = RS_handleToObject(wingmen[i]);
        if (object && object->RS_isHidden()) {
            object->RS_hide(0);
            object->RS_setHidden(0, 0);
        }
    }
}

// Whether the ambient sounds go on while a cutscene is shown: always, unless it is a CSPlayer, which has a version of its own.
int CSServices::RS_hasAmbience()
{
    return 1;
}

// Tells whether a player presses a button that ends a scene: A or START, or B or START after RS_csPlayerSetSkipButtons(1).
int RS_csPlayerSkipPressed(int player)
{
    unsigned int buttons = PAD_BUTTON_START | PAD_BUTTON_A;
    if (cutscene_skip_buttons)
        buttons = PAD_BUTTON_START | PAD_BUTTON_B;
    return RS_padGet(player)->new_buttons & buttons ? 1 : 0;
}

// Chooses the buttons that end a scene, see RS_csPlayerSkipPressed.
void RS_csPlayerSetSkipButtons(int kind)
{
    cutscene_skip_buttons = kind;
}

// Constructor of what a cutscene does to the rest of the game.
CSServices::CSServices()
{
    mode = -1;
    is_list_locked = 0;
    can_skip = 1;
}

CSServices::~CSServices()
{
}

// Forgets which objects the scripts have hidden or shown, and hides all or none.
void RS_csServicesResetObjectList(CSServices *services, int is_hidden)
{
    if (services->is_list_locked)
        return;
    if (services->mode != CS_HIDES_NOTHING) {
        services->hidden.count = 0;
        services->listed.count = 0;
    }
    if (is_hidden)
        services->mode = CS_HIDES_OTHERS;
    else
        services->mode = CS_HIDES_LIST;
}

// Hides an object during a scene, or shows it. The first one decides what the list is for; one that already is the way it should be is left out.
void RS_csServicesListObject(CSServices *services, L3Dobject *l3d_obj, int is_hidden)
{
    if (services->is_list_locked)
        return;
    if (services->mode == CS_HIDES_NOTHING) {
        if (is_hidden)
            services->mode = CS_HIDES_LIST;
        else
            services->mode = CS_HIDES_OTHERS;
    } else if (is_hidden) {
        if (services->mode == CS_HIDES_OTHERS)
            return;
    } else {
        if (services->mode == CS_HIDES_LIST)
            return;
    }

    for (unsigned int i = 0; i < services->listed.count; i++) {
        if (l3d_obj == services->listed.objects[i])
            return;
    }
    services->listed.objects[services->listed.count++] = l3d_obj;
}

// Makes all objects invulnerable when a cutscene starts, and vulnerable again when it ends.
void RS_csPlayerSetObjectsInvulnerable(CSPlayer *player, int is_invulnerable)
{
    for (unsigned int type = 0; type < OBJECT_TYPE_COUNT; type++) {
        ObjectIterator iterator;
        for (int handle = RS_objectIterFirst(type, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            R3Object *object = RS_handleToObject(handle);
            if (is_invulnerable)
                object->object_flags |= OBJECT_INVULNERABLE;
            else
                object->object_flags &= ~OBJECT_INVULNERABLE;
        }
    }
}

// Sets the lights of the level, for scenes that have none of their own.
void CSServices::RS_setLights()
{
    RS_getGame()->RS_setLights();
}

void CSServices::RS_loadFiles() {}

void CSServices::RS_end() {}

void CSServices::RS_moveCameras() {}

int CSServices::RS_canStartNext()
{
    return 1;
}

void CSServices::RS_setCanSkip(int can_skip)
{
    this->can_skip = can_skip;
}

int CSServices::RS_canSkip()
{
    return can_skip;
}
