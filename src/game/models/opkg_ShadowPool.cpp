#include "effects/marks.h"
#include "graphics/view.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "shading/layered_fog.h"
#include "shading/shadow.h"
#include "weapons/laser.h"

extern "C" {

// Remembers that a model instance is drawn with a ModelShade in the view that is drawn now. An instance has one
// ModelShadeUser for all views.
void RS_modelShadeUse(ModelInstance *instance, Matrix34 matrix, int flags, Sphere *sphere, float distance, float radius,
    const Vec3 *ground, float ground_size, int ground_alpha, int alpha, int has_back, int is_blurred)
{
    ModelShades *shades = model_manager.shades;
    int view = current_view->is_main ? current_view->index : 0;
    ModelShadeUser *user = shades->users;
    unsigned int i;

    for (i = 0; i < shades->user_count && user->instance != instance; i++)
        user++;
    if (i == shades->user_count) {
        if (i < 255) {
            user = &model_manager.shades->users[model_manager.shades->user_count++];
            for (i = 0; i < 2; i++) {
                user->alpha[i] = user->ground_alpha[i] = 0;
            }
            user->instance = instance;
            __builtin_memcpy(user->matrix, matrix, sizeof(Matrix34));
            user->flags = flags;
            user->sphere = sphere;
            user->radius = radius;
            user->alpha[view] = alpha;
            user->distance = distance;
            user->views_with_back = has_back ? 1 << view : 0;
            user->views_with_blur = is_blurred ? 1 << view : 0;
            if (ground_alpha) {
                user->ground.center = *ground;
                user->ground.radius = ground_size;
                user->ground_alpha[view] = ground_alpha;
            } else {
                user->ground.radius = 0.0f;
            }
        }
    } else {
        user->alpha[view] = alpha;
        user->ground_alpha[view] = ground_alpha;
        user->views_with_back |= has_back ? 1 << view : 0;
        user->views_with_blur |= is_blurred ? 1 << view : 0;
        if (ground_alpha && user->ground.radius == 0.0f) {
            user->ground.center = *ground;
            user->ground.radius = ground_size;
        }
        if ((user->flags & SHADE_IS_SMALL) != (flags & SHADE_IS_SMALL))
            user->flags &= ~SHADE_IS_SMALL;
        if (distance < user->distance)
            user->distance = distance;
    }
}

// Takes the next free shadow: of the first kind if the model is not SHADE_IS_SMALL, else of the second one. When none are left of that, any model gets one of the first
// kind. 0: all are taken.
static inline ModelShade *RS_takeShade(ModelShades *shades, int flags, ModelInstance *instance)
{
    ModelShade *shade = 0;

    if (!(flags & SHADE_IS_SMALL) && shades->first_used < shades->first_count)
        shade = shades->first[shades->first_used++];
    if (!shade && shades->second_used < shades->second_count)
        shade = shades->second[shades->second_used++];
    if (!shade && shades->first_used < shades->first_count)
        shade = shades->first[shades->first_used++];
    if (shade)
        RS_modelShadeSetModel(shade, &instance->animation);
    return shade;
}

// Draws the shadows of this frame into their textures. There are not enough for all models (RS_modelInstanceCastShadow collects them), so the nearest ones are first.
void RS_modelShadesDrawTextures()
{
    ModelShades *shades = model_manager.shades;
    unsigned char order[256];
    unsigned int i;

    for (i = 0; i < shades->user_count; i++)
        order[i] = i;

    ModelShadeUser *user = shades->users; // all of them here, one of them in the last loop
    for (i = 0; i < shades->user_count; i++) {
        for (unsigned int j = i + 1; j < shades->user_count; j++) {
            unsigned char other = order[i];

            if (user[order[i]].distance > user[order[j]].distance) {
                order[i] = order[j];
                order[j] = other;
            }
        }
    }

    for (i = 0; i < shades->user_count; i++) {
        user = &shades->users[order[i]];
        ModelShade *shade = RS_takeShade(shades, user->flags, user->instance);

        if (shade) {
            unsigned short bits = user->instance->shadow_flags;
            int interval = bits & SHADOW_SELDOM_REDRAWN ? 2 : 1;
            int detail = 0;
            if (bits & SHADOW_FAR_DETAIL)
                detail = 1;

            RS_modelShadeDrawTextures(shade, user->matrix, &user->sphere->center, user->radius, interval, detail, bits >> 8 & 1, bits >> 9 & 1);
            shade->RS_setViews(user->views_with_back, user->views_with_blur);

            int is_on_ground = 0;
            for (unsigned int view = 0; view < 2; view++) {
                shade->RS_setAlpha(view, user->alpha[view], user->ground_alpha[view]);
                if (user->ground_alpha[view] > 0.0f)
                    is_on_ground = 1;
            }
            user->instance->shade = (int)shade;
            if (is_on_ground)
                RS_shadingCallShadowCallbacks(shading_state, &user->ground.center, user->ground.radius, shade);
        } else {
            user->instance->shade = 0;
        }
    }
}

// Draws the shadows of this frame on the objects that shadows fall on (GRP_FX_SHADOW_RECEIVER), one shadow after the other.
void RS_modelShadesDrawOnObjects(int view)
{
    Material *material = &shadow_textures->material;
    ModelShades *shades = model_manager.shades;

    RS_materialPrepareDraw(0);
    RS_shadowLightBegin();
    RS_viewportSetDepthOffset(current_view->viewport, 0.05f);
    for (unsigned int i = 0; i < shades->user_count; i++) {
        ModelShadeUser *user = &shades->users[i];
        ModelShade *shade = (ModelShade *)user->instance->shade;

        if (shade && shade->is_on_objects && shade->ground_alpha[view]) {
            int mask = RS_layeredFogObjectMask(0, user->ground.center.u.values[1], user->ground.radius);

            RS_materialSetupDraw(material, &material->color, 0, shade, 0, 0, 0.0f, mask);
            RS_modelShadeSetCurrent(&user->ground, shade);
            RS_objectDrawAllOfType(GRP_FX_SHADOW_RECEIVER, 9);
            RS_modelShadeSetCurrent(0, 0);
        }
    }
    RS_viewportSetDepthOffset(current_view->viewport, 0.0f);
    RS_shadowLightEnd();
}

// Makes the ModelShades of a level: how many of the first set and their size, then the second set.
ModelShades *RS_modelShadesCreate(unsigned int first_count, unsigned short first_size, unsigned int second_count, unsigned short second_size,
                                  bool falls_behind_middle)
{
    ModelShades *shades = (ModelShades *)RS_memAlloc(sizeof(ModelShades), 0);

    for (unsigned int i = 0; i < first_count; i++)
        shades->first[i] = RS_modelShadeCreate(first_size, 0, falls_behind_middle);
    for (unsigned int i = 0; i < second_count; i++)
        shades->second[i] = RS_modelShadeCreate(second_size, 0, falls_behind_middle);
    shades->first_count = first_count;
    shades->second_count = second_count;
    shades->first_used = 0;
    shades->second_used = 0;
    return shades;
}

// Frees the ModelShades of a level.
void RS_modelShadesDestroy(ModelShades *shades)
{
    unsigned int i;

    if (shades) {
        for (i = 0; i < shades->first_count; i++)
            RS_modelShadeFree(shades->first[i]);
        for (i = 0; i < shades->second_count; i++)
            RS_modelShadeFree(shades->second[i]);
        RS_memFree(shades);
    }
}

// Starts a frame for the ModelShades: nothing is in use.
void RS_modelShadesStartFrame(void)
{
    ModelShades *shades = model_manager.shades;

    shades->user_count = 0;
    shades->second_used = 0;
    shades->first_used = 0;
}

}
