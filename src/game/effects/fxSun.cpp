#include "effects/sun_glare.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics/viewport_effects.h"
#include "hud/target_computer.h"
#include "math/angle.h"
#include "math_asm.h"
#include "shading/light_set.h"

// From 0 at the edge of a circle around the sun to 1 in its middle. The angle (in degrees) says how large the circle is, 0 for none.
static inline float RS_getSunPart(float cosine, float angle)
{
    if (angle > 0.0f) {
        float edge = -RS_cos(RS_toRadians(180.0f - angle));

        return RS_clamp((cosine - edge) / (1.0f - edge), 0.0f, 1.0f);
    }
    return 0.0f;
}

extern "C" {

// Works out for each view how far the player looks into the sun: that decides how much brighter the picture gets. It changes little by little,
// quicker up than down. When something hides the sun, or the player looks away from it, both go back to 0.
void RS_sunGlareUpdate(float seconds)
{
    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        View *view = RS_viewGet(i);
        const Vec3 &forward = view->camera->forward[0];
        const Vec3 &direction = current_light_set->direction; // of the light, away from the sun
        float shade;
        float glare;

        if (current_game->shade_angle > 0.0f || current_game->glare_angle > 0.0f) {
            float cosine = direction.RS_dot(forward);

            if (cosine < 0.0f) {
                Vec3 to_sun;
                GroundHit hit;

                to_sun.RS_setNegative(direction);
                if (!RS_collideRay(&view->camera->draw_position, &to_sun, current_game->far_distance, 30, &hit, sun_hit_types, 1, 0, 0)) {
                    cosine = -cosine;
                    shade = RS_getSunPart(cosine, current_game->shade_angle);
                    glare = RS_getSunPart(cosine, current_game->glare_angle);
                } else {
                    shade = glare = 0.0f;
                }
            } else {
                shade = glare = 0.0f;
            }
        } else {
            shade = glare = 0.0f;
        }

        float frames = seconds * 60.0f;
        float glare_down = -frames * 0.025f;
        float glare_up = seconds * 6.0f;
        float shade_down = -frames * 0.0125f;
        float shade_up = seconds * 1.5f;

        view_sun_glares.shade[i] += RS_clamp(shade - view_sun_glares.shade[i], shade_down, shade_up);
        view_sun_glares.glare[i] += RS_clamp(glare - view_sun_glares.glare[i], glare_down, glare_up);
    }
}

// Changes the picture of a view when the player looks into the sun: takes one color away from it, and adds another one.
void RS_sunGlareDraw(int index)
{
    View *view = RS_viewGet(index);
    Color color;

    color.a = 0;
    if (view_sun_glares.shade[index] != 0.0f) {
        color.r = (u8)(view_sun_glares.shade[index] * (float)current_game->shade_color.r);
        color.g = (u8)(view_sun_glares.shade[index] * (float)current_game->shade_color.g);
        color.b = (u8)(view_sun_glares.shade[index] * (float)current_game->shade_color.b);
        RS_viewportSubtractColor(view->viewport, &color);
    }
    if (view_sun_glares.glare[index] != 0.0f) {
        color.r = (u8)(view_sun_glares.glare[index] * (float)current_game->glare_color.r);
        color.g = (u8)(view_sun_glares.glare[index] * (float)current_game->glare_color.g);
        color.b = (u8)(view_sun_glares.glare[index] * (float)current_game->glare_color.b);
        RS_viewportAddColor(view->viewport, &color);
    }
}

// Sets both parts of the glare of the sun to 0 for all views.
void RS_fxSunGlareInit()
{
    for (unsigned int i = 0; i < 2; i++) {
        view_sun_glares.shade[i] = 0.0f;
        view_sun_glares.glare[i] = 0.0f;
    }
}

// Does nothing.
void fn_7F58BD4C()
{
}

}
