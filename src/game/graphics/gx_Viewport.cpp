#include "effects/effect.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "objects/object_table.h"
#include "weapons/laser.h"

// Makes the cameras and viewports of all views: the two of the game, and four for other pictures, such as those of the targeting displays.
void RS_viewTableInit()
{
    static const char *names[] = { "1st", "2nd", "3rd" }; // by ANIM_VIEW_...

    RS_memClear(&view_table, sizeof(view_table));

    View *view = view_table.views;
    unsigned int i;
    for (i = 0; i < VIEW_COUNT; i++, view++) {
        view->viewport = new Viewport;
        view->camera = new ViewCamera;
        view->index = i;
        view->is_main = true;
        view->has_own_anim_views = true;
        view->hide_count = 0;
        for (unsigned int j = 0; j < ANIM_VIEW_COUNT; j++)
            view->anim_views[j] = RS_animViewAllocate(names[j]);
    }
    for (i = 0; i < SECONDARY_VIEW_COUNT; i++, view++) {
        view->viewport = new Viewport;
        view->camera = new ViewCamera;
        view->index = i + VIEW_COUNT;
        view->is_main = false;
        view->has_own_anim_views = false;
        view->hide_count = 0;
    }
    view_table.unk_60 = 1;
    RS_viewClearCurrent();
}

// Returns how many views the game has now: 2 for a split screen, else 1.
unsigned int RS_viewGetCount()
{
    return view_table.count;
}

// Returns a view by its number.
View *RS_viewGet(int view)
{
    return &view_table.views[view];
}

// Sets how many views the game has.
void RS_viewSetCount(int count)
{
    view_table.count = count;
}

// From now on this view is drawn.
void RS_viewSetCurrent(int view)
{
    current_view_number = view;
    current_view = &view_table.views[view];
}

// No view is drawn any more.
void RS_viewClearCurrent()
{
    current_view = 0;
    current_view_number = -1;
}

// Hides a view or shows it again. It is only shown when it was shown as often as it was hidden.
void RS_viewHide(int view, int is_shown)
{
    if (is_shown)
        view_table.views[view].hide_count--;
    else
        view_table.views[view].hide_count++;
}

// Returns whether a view is drawn at all.
int RS_viewIsShown(int view)
{
    return view_table.views[view].hide_count == 0;
}

// Takes a view that isn't one of the game's, for another picture. It shares the numbers for animated models with one of the game's views, or gets one of its own if view
// is below 0.
View *RS_viewAllocSecondary(int view)
{
    View *secondary = &view_table.views[VIEW_COUNT + view_table.secondary_count++];

    RS_cameraReset(secondary->camera);
    RS_viewportReset(secondary->viewport);
    unsigned int i;
    if (view < 0) {
        secondary->anim_views[0] = RS_animViewAllocate("secondary viewport");
        for (i = 1; i < ANIM_VIEW_COUNT; i++)
            secondary->anim_views[i] = secondary->anim_views[0];
        secondary->has_own_anim_views = true;
    } else {
        for (i = 0; i < ANIM_VIEW_COUNT; i++)
            secondary->anim_views[i] = view_table.views[view].anim_views[i];
    }
    return secondary;
}

// Gives a view back. The last one that was taken is free then, so they have to be given back in the opposite order.
void RS_viewFreeSecondary(View *view)
{
    view_table.secondary_count--;
    if (view->has_own_anim_views) {
        RS_animViewFree(view->anim_views[0]);
        view->has_own_anim_views = false;
    }
}

// Returns the square of the distance to the nearest camera.
float RS_camerasGetNearestDistanceSquared(const Vec3 *place)
{
    float nearest = 1e37f;
    for (int i = view_table.count - 1; i >= 0; i--) {
        float distance = RS_vec3DistanceSquared(place, &view_table.views[i].camera->draw_position);
        if (distance < nearest)
            nearest = distance;
    }
    return nearest;
}

// Returns the square of the distance to the nearest camera, as it looks with the camera's zoom.
float RS_camerasGetNearestZoomedDistanceSquared(const Vec3 *place)
{
    float nearest = 1e37f;
    for (int i = view_table.count - 1; i >= 0; i--) {
        ViewCamera *camera = view_table.views[i].camera;
        float distance = RS_vec3DistanceSquared(place, &camera->draw_position) * camera->distance_factor_squared;
        if (distance < nearest)
            nearest = distance;
    }
    return nearest;
}

// Returns the distance to the nearest camera.
float RS_camerasGetNearestDistance(const Vec3 *place)
{
    float nearest = 1e37f;
    for (int i = view_table.count - 1; i >= 0; i--) {
        float distance = RS_vec3DistanceSquared(place, &view_table.views[i].camera->draw_position);
        if (distance < nearest)
            nearest = distance;
    }
    return RS_sqrt(nearest);
}

// Returns the distance to the nearest camera, as it looks with the camera's zoom.
float RS_camerasGetNearestZoomedDistance(const Vec3 *position)
{
    float nearest = 1e37f;
    for (int i = view_table.count - 1; i >= 0; i--) {
        ViewCamera *camera = view_table.views[i].camera;
        float distance = RS_vec3DistanceSquared(position, &camera->draw_position) * camera->distance_factor_squared;
        if (distance < nearest)
            nearest = distance;
    }
    return RS_sqrt(nearest);
}
