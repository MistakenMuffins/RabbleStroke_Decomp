// The sun as a picture in the sky: SkySun.

#include "graphics/image.h"
#include "graphics/view.h"
#include "levels/level.h"
#include "sky/sky.h"

// Draws a sun that is a picture, at the place that the settings of the level give for it. is_glow: the glow and the disc over it, both hidden by what is in
// front of them. Else only the disc, with a size and an alpha of its own, over everything.
void RS_skySunDraw(SkySun *sun, int is_glow)
{
    if (sun->is_visible) {
        ViewCamera *camera = current_view->camera;
        float (*view_matrix)[4] = camera->view_matrix[0];
        float (*projection)[4] = camera->projection;
        Vec3 position;
        Vec4 screen_position; // UNUSED: worked out, but never read
        Matrix34 matrix;
        Color color;
        Vec2 size;

        RS_mtxFromRotY(matrix, current_level->sun_yaw);
        RS_mtxRotX(matrix, current_level->sun_pitch);
        position.u.values[0] = matrix[0][2] * current_level->sun_distance;
        position.u.values[1] = matrix[1][2] * current_level->sun_distance;
        position.u.values[2] = matrix[2][2] * current_level->sun_distance;
        position.RS_add(current_view->camera->draw_position);
        PSMTXMultVec(&position, view_matrix, &position);
        RS_mtx44MultVec3(&screen_position, projection, &position);

        color.r = color.g = color.b = 255;
        if (is_glow) {
            size.values[0] = size.values[1] = current_level->sun_glow_size;
            color.a = current_level->sun_glow_alpha;
            RS_imageDrawInWorld(&sun->glow, &position, &size, &whole_image_low, &whole_image_high,
                                IMAGE_DRAW_CENTERED | IMAGE_DRAW_HIDDEN_BY_THINGS, &color);
            size.values[0] = size.values[1] = current_level->sun_disc_size;
            color.a = current_level->sun_disc_alpha;
            RS_imageDrawInWorld(&sun->disc, &position, &size, &whole_image_low, &whole_image_high,
                                IMAGE_DRAW_CENTERED | IMAGE_DRAW_HIDDEN_BY_THINGS, &color);
        } else {
            size.values[0] = size.values[1] = current_level->sun_size;
            color.a = current_level->sun_alpha;
            RS_imageDrawInWorld(&sun->disc, &position, &size, &whole_image_low, &whole_image_high, IMAGE_DRAW_CENTERED, &color);
        }
    }
}

// Would free what a sun has, like the functions for the other parts of the sky, but a sun has nothing to free.
void RS_skySunFree(SkySun *)
{
}

// Would update a sun for one frame, like the functions for the other parts of the sky, but nothing in a sun changes.
void RS_skySunUpdate(SkySun *, float)
{
}
