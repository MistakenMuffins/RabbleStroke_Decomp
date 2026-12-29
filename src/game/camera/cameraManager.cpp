// The class CAMERAmanager.

#define Transform ST

class type_info;
#pragma implementation "CAMERAmanager"

#include "camera/camera.h"
#include "graphics/view.h"
#include "hud/pause.h"
#include "levels/level.h"
#include "main/game_state.h"
#include "models/model.h"
#include "physics/physics.h"
#include "system/array.h"
#include "system/array_code.h"

// Finds a camera by its id.
CAMERA *RS_cameraManagerFindCamera(CAMERAmanager *manager, int id)
{
    if (id == -1)
        return 0;

    mmlListItr<CAMERA *> camera;

    for (camera = manager->cameras.RS_begin(); camera != manager->cameras.RS_end(); ++camera) {
        if ((*camera)->id == id)
            return *camera;
    }
    return 0;
}

// Whether there is a camera with this id.
int RS_cameraManagerHasCamera(const CAMERAmanager *manager, int id)
{
    if (id == -1)
        return 0;

    mmlConstListItr<CAMERA *> camera;

    for (camera = manager->cameras.RS_begin(); camera != manager->cameras.RS_end(); ++camera) {
        if ((*camera)->id == id)
            return 1;
    }
    return 0;
}

// Deletes all cameras.
void RS_cameraManagerRemoveAllCameras(CAMERAmanager *manager)
{
    mmlListItr<CAMERA *> place;
    mmlListItr<CAMERA *> next;

    for (place = manager->cameras.RS_begin(); place != manager->cameras.RS_end(); place = next) {
        CAMERA *camera = *place;

        next = place;
        ++next;
        manager->RS_removeFromViewports(camera);
        manager->cameras.RS_removeAt(place);
        RS_cameraRemove(camera);
    }
}

// Deletes the cameras of one viewport. They also leave the other viewports and the manager's list.
void RS_cameraManagerRemoveCamerasOfViewport(CAMERAmanager *manager, int viewport)
{
    mmlListItr<CAMERA *> place;
    CAMERA *camera = 0;

    for (place = manager->viewports[viewport]->cameras.RS_begin(); place != manager->viewports[viewport]->cameras.RS_end();) {
        camera = *place;
        ++place;
        manager->cameras.RS_removeAll(camera);
        manager->RS_removeFromViewports(camera);
        RS_cameraRemove(camera);
    }
}

// Deletes the cameras that were to be removed while they were locked (CAMERA_REMOVE_LATER). Their destructor takes them out of the viewports.
void RS_cameraManagerRemoveWaitingCameras(CAMERAmanager *manager)
{
    mmlListItr<CAMERA *> place;
    mmlListItr<CAMERA *> next;

    for (place = manager->cameras.RS_begin(); place != manager->cameras.RS_end(); place = next) {
        CAMERA *camera = *place;

        next = place;
        ++next;
        if (camera->flags & CAMERA_REMOVE_LATER) {
            camera->flags |= CAMERA_REMOVED;
            manager->cameras.RS_removeAt(place);
            RS_cameraRemove(camera);
        }
    }
}

// Deletes the cameras that are only there for one use (CAMERA_REMOVE_AFTER_USE), once their priority is 0, no viewport shows them and no blend needs them.
void RS_cameraManagerRemoveUsedCameras(CAMERAmanager *manager)
{
    mmlListItr<CAMERA *> place;
    mmlListItr<CAMERA *> next;

    for (place = manager->cameras.RS_begin(); place != manager->cameras.RS_end(); place = next) {
        int is_unused = 0;
        CAMERA *camera = *place;

        next = place;
        ++next;
        if (!camera->RS_getPriority() && !camera->RS_isBlending() && camera->flags & CAMERA_REMOVE_AFTER_USE) {
            is_unused = 1;
            for (int i = 0; i < manager->viewports.RS_getCount(); i++) {
                if (manager->viewports[i]->RS_getActiveCamera() && camera->RS_getId() == manager->viewports[i]->RS_getActiveCamera()->RS_getId()) {
                    is_unused = 0;
                    break;
                }
            }
        }
        if (is_unused) {
            manager->RS_removeFromViewports(camera);
            manager->cameras.RS_removeAt(place);
            RS_cameraRemove(camera);
        }
    }
}

// Moves all enabled cameras, for one frame. Those that depend on others come last (CAMERA_UPDATE_LAST). A camera is locked during its own update, so if
// it is removed there, it is only deleted at the end.
void RS_cameraManagerUpdateCameras(CAMERAmanager *manager, float seconds)
{
    mmlListItr<CAMERA *> place;

    for (place = manager->cameras.RS_begin(); place != manager->cameras.RS_end(); ++place) {
        CAMERA *camera = *place;

        if (camera->RS_isEnabled() && !(camera->flags & CAMERA_UPDATE_LAST)) {
            camera->flags |= CAMERA_LOCKED;
            camera->RS_update(seconds);
            camera->flags &= ~CAMERA_LOCKED;
        }
    }
    for (place = manager->cameras.RS_begin(); place != manager->cameras.RS_end(); ++place) {
        CAMERA *camera = *place;

        if (camera->RS_isEnabled() && camera->flags & CAMERA_UPDATE_LAST) {
            camera->flags |= CAMERA_LOCKED;
            camera->RS_update(seconds);
            camera->flags &= ~CAMERA_LOCKED;
        }
    }
    RS_cameraManagerRemoveWaitingCameras(manager);
}

// The work of all viewports for one frame. If there is only one, the picture changes to another display mode while its active camera is letterboxed
// (CameraLens::is_letterboxed), and back after that. If there are more, such a camera only gets bars at the edges of its own view.
void RS_cameraManagerUpdateViewports(CAMERAmanager *manager, float seconds)
{
    Renderer *renderer = main_renderer;

    for (int i = 0; i < manager->viewports.RS_getCount(); i++) {
        if (i >= RS_viewGetCount())
            continue;

        RS_cameraViewportUpdate(manager->viewports[i], seconds);
        if (seconds == 0.0f || !manager->viewports[i]->is_active
            || (manager->viewports[i]->is_view_held && !manager->viewports[i]->updates_letterbox))
            continue;

        if (manager->viewports.RS_getCount() == 1) {
            int is_mode_on = fn_8003D4C8(renderer->RS_getDisplayModeName(), letterbox_display_mode) == 0;

            if (manager->viewports[0]->is_letterboxed && !is_mode_on) {
                if (RS_renderCanChangeDisplayMode(renderer, "mike"))
                    RS_renderPushDisplayMode(renderer, letterbox_display_mode, -1.0f, -1.0f, 0, 0);
            } else if (!manager->viewports[0]->is_letterboxed && is_mode_on) {
                if (RS_renderCanChangeDisplayMode(renderer, "mike"))
                    RS_renderPopDisplayMode(renderer);
            }
        } else {
            RS_renderSetViewEdges(renderer, i, manager->viewports[i]->is_letterboxed);
        }
    }
}

// The work of the cameras for one frame. While the game stands still (GAME_FLAGS_STOPPED), only the viewports go on.
void RS_cameraManagerUpdate(CAMERAmanager *manager, float seconds)
{
    if (!manager->RS_hasActiveViewport())
        return;

    if (RS_gameFlagsTest(GAME_FLAGS_STOPPED)) {
        RS_cameraManagerUpdateViewports(manager, seconds);
    } else {
        if (!RS_isNearZero(seconds))
            RS_cameraManagerUpdateCameras(manager, seconds);
        RS_cameraManagerUpdateViewports(manager, seconds);
        RS_cameraManagerRemoveUsedCameras(manager);
        RS_cameraZonesUpdate(&manager->zones, seconds);
    }
}

// Makes the manager of all cameras when a level starts. The new cameras are numbered from 0 on.
void RS_cameraManagerCreate()
{
    current_camera_manager = new CAMERAmanager;
    next_camera_id = 0;
}

// Frees the manager of all cameras when a level ends.
void RS_cameraManagerFree()
{
    delete current_camera_manager;
    current_camera_manager = 0;
    next_camera_id = 0;
}

CAMERAmanager::CAMERAmanager() : viewports(0)
{
    RS_cameraManagerInit(this);
}

// Deletes the viewports, cameras and zones that are left.
CAMERAmanager::~CAMERAmanager()
{
    RS_cameraManagerRemoveAll(this);
}

// Forgets all viewports and cameras, without deleting them. After that, RS_cameraManagerRemoveViewportsAndCameras has nothing to delete and only resets the
// view angles that new cameras get. The zones stay.
int RS_cameraManagerInit(CAMERAmanager *manager)
{
    manager->viewports.RS_clear();
    manager->cameras.RS_clear();
    RS_cameraManagerRemoveViewportsAndCameras(manager);
    return 1;
}

// Deletes all viewports, cameras and zones.
void RS_cameraManagerRemoveAll(CAMERAmanager *manager)
{
    RS_cameraManagerRemoveViewportsAndCameras(manager);
    RS_cameraManagerFreeZones(manager);
}

// Deletes all viewports and cameras, and resets the view angles that new cameras get.
void RS_cameraManagerRemoveViewportsAndCameras(CAMERAmanager *manager)
{
    RS_cameraManagerFreeViewports(manager);
    RS_cameraManagerRemoveAllCameras(manager);
    default_camera_fov = first_camera_fov;
    default_cockpit_fov = first_cockpit_fov;
}

// Deletes all viewports. If the picture is in the display mode for letterboxed cameras because of one of them, it goes back to the mode before.
void RS_cameraManagerFreeViewports(CAMERAmanager *manager)
{
    int has_own_mode = 0;

    for (int i = 0; i < manager->viewports.RS_getCount(); i++) {
        CAMERAviewport *viewport = manager->viewports[i];

        if (viewport->is_letterboxed)
            has_own_mode = 1;
        delete viewport;
    }

    int is_mode_on = fn_8003D4C8(main_renderer->RS_getDisplayModeName(), letterbox_display_mode) == 0;
    if (has_own_mode && is_mode_on)
        RS_renderPopDisplayMode(main_renderer);
    manager->viewports.RS_clear();
}

// Makes the camera zones of the level.
void RS_cameraManagerCreateZones(CAMERAmanager *manager)
{
    CAMERAzoneManager *zones = &manager->zones;

    zones->RS_createZones();
}

// Deletes the camera zones.
void RS_cameraManagerFreeZones(CAMERAmanager *manager)
{
    CAMERAzoneManager *zones = &manager->zones;

    zones->RS_freeZones();
}

// Sets whether the active cameras of all viewports leave the view alone (see CAMERAviewport::is_view_held).
void RS_cameraManagerSetViewsHeld(CAMERAmanager *manager, int is_held)
{
    for (int i = 0; i < manager->viewports.RS_getCount(); i++)
        RS_cameraManagerSetViewHeld(manager, i, is_held);
}

// Sets whether the active camera of a viewport leaves the view alone (see CAMERAviewport::is_view_held).
void RS_cameraManagerSetViewHeld(CAMERAmanager *manager, int viewport, int is_held)
{
    CAMERAviewport *changed = manager->viewports[viewport];

    changed->is_view_held = is_held;
    RS_cameraViewportSetUpdatesLetterbox(changed, 0);
}

// Forgets all viewports of the camera manager. It does not free them.
void RS_cameraManagerForgetViewports(CAMERAmanager *manager)
{
    manager->viewports.RS_clear();
}

// Adds a viewport for one of the renderer's cameras.
void RS_cameraManagerAddViewport(CAMERAmanager *manager, ViewCamera *view_camera)
{
    CAMERAviewport *viewport = new CAMERAviewport;

    viewport->view_camera = view_camera;
    manager->RS_addViewport(viewport);
}

// Adds a camera to the manager's list.
int RS_cameraManagerAddCamera(CAMERAmanager *manager, CAMERA *camera)
{
    manager->cameras.RS_addLast(camera);
    return 1;
}

// Adds a camera to one of the viewports.
int RS_cameraManagerAddCameraToViewport(CAMERAmanager *manager, int viewport, CAMERA *camera)
{
    return RS_cameraViewportAddCamera(manager->viewports[viewport], camera);
}

// Takes a camera out of all viewports and out of the manager's list, without deleting it.
void RS_cameraManagerForgetCamera(CAMERAmanager *manager, CAMERA *camera)
{
    manager->RS_removeFromViewports(camera);
    manager->cameras.RS_remove(camera);
}

