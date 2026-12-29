// The class SKYhoth.

class type_info;
#pragma implementation "SKYhoth"

#include "audio/atmosphere.h"
#include "globals.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "objects/scroller.h"
#include "sky/sky.h"

#define LOWER_CLOUD_HEIGHT 1150.0f // in the air: of the lowest clouds
#define LOWER_CLOUD_REACH 160.0f // so far above and below that height a view is still inside of them

// Sets up the sky of Hoth: three rings of clouds at the horizon and a band around it. On the ground there is also one layer of clouds. In the air there are two,
// and two layers that are only seen from above them: one stands for the landscape, and a dark one just above it is probably the shadow of the clouds.
void RS_skyHothInit(SKYhoth *sky, int is_flying)
{
    RS_skyInitMainDome(sky, "HothSky");
    sky->is_flying = is_flying;
    for (unsigned int i = 0; i < SKY_VIEWS; i++) {
        sky->is_above_clouds[i] = 0;
        sky->cloud_density[i] = 0.0f;
    }

    RS_skyAddDomeObject(sky, &sky->outer_clouds, "HothCloudsOuter", SKY_OBJECT_CLOUD, 1);
    RS_skyAddDomeObject(sky, &sky->middle_clouds, "HothCloudsMiddle", SKY_OBJECT_CLOUD, 1);
    RS_skyAddDomeObject(sky, &sky->inner_clouds, "HothCloudsInner", SKY_OBJECT_CLOUD, 1);
    RS_skySetHorizonBand(sky, 1, "HothSky_horizonband", -1.842f, 0.472f);

    if (sky->is_flying) {
        SkyLayer *lower_clouds = &sky->lower_clouds;

        RS_skySetParallax(sky, 1, -4.0f, -115.0f, 0.0f, 8400.0f);

        Color tint;
        tint.r = 30;
        tint.g = 30;
        tint.b = 40;
        tint.a = 60;
        RS_skyAddLayer(sky, &sky->upper_clouds, "HothUpperClouds", 9000.0f, 3.65f, 0.1f, 0.5f, 15000.0f, 130, 0, 0, 0);
        RS_skyAddLayer(sky, lower_clouds, "HothLowerClouds", LOWER_CLOUD_HEIGHT, 3.75f, 1.0f, 0.6f, 15000.0f, 120, 0, 0, 0);
        RS_skyAddLayer(sky, &sky->lower_clouds_2, "HothLowerClouds", 5.0f, 3.75f, 1.0f, 0.6f, 15000.0f, 160, 0, &tint, 1);
        RS_skyAddLayer(sky, &sky->ground, "HothUpperGround", 0.0f, 3.75f, 1.0f, 0.0f, 15000.0f, 0, 0, 0, 0);

        sky->outer_clouds.RS_setScale(2.0f, 1.0f, 2.0f);
        sky->middle_clouds.RS_setScale(2.0f, 1.0f, 2.0f);
        sky->inner_clouds.RS_setScale(2.0f, 1.0f, 2.0f);
        lower_clouds->in_alpha_draw = 1;
    } else {
        SkyLayer *lower_clouds = &sky->lower_clouds;

        RS_skySetParallax(sky, 1, -50.0f, -27.0f, 1500.0f, 0.0f);
        RS_skyAddLayer(sky, lower_clouds, "HothLowerClouds", 500.0f, 3.75f, 1.0f, 0.6f, 10000.0f, 170, 0, 0, 0);
        lower_clouds->near_ratio = 0.7f;
        lower_clouds->far_ratio = 0.8f;
        sky->time = 0.0f;
    }
}

extern "C" {

// Updates the sky of Hoth for one frame: turns the three rings of clouds and, in the air, takes care of each view that comes near the lowest clouds. Above
// them the landscape is hidden, and something flat is drawn in its place; inside them the picture turns grey and wisps of cloud fly by.
void RS_skyHothUpdate(SKYhoth *sky)
{
    static const float cloud_speeds[3] = {0.63f, 0.41f, 0.24f}; // inner, middle and outer clouds, in degrees per second

    RS_skyUpdate(sky);
    sky->time += frame_seconds;

    SKYobject *clouds = &sky->outer_clouds;
    if (clouds->RS_isTurnedByHand())
        clouds->RS_setRotation(0.0f, -sky->time * cloud_speeds[2], 0.0f);

    clouds = &sky->middle_clouds;
    if (clouds->RS_isTurnedByHand())
        clouds->RS_setRotation(0.0f, -sky->time * cloud_speeds[1], 0.0f);

    clouds = &sky->inner_clouds;
    if (clouds->RS_isTurnedByHand())
        clouds->RS_setRotation(0.0f, -sky->time * cloud_speeds[0], 0.0f);

    if (sky->is_flying) {
        for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
            ViewCamera *camera = RS_viewGet(i)->camera;
            float density = 0.0f; // UNUSED: this first value is never read
            float ground_height; // UNUSED: nothing reads it
            Color color;

            sky->upper_cloud_height[i] = camera->draw_position.u.values[1] + 1450.0f;
            RS_landscapeSampleHeight(camera->draw_position.u.values[0], camera->draw_position.u.values[2], &ground_height, 0);

            if (camera->draw_position.u.values[1] > LOWER_CLOUD_HEIGHT) {
                if (!sky->is_above_clouds[i]) {
                    RS_cameraSetClip(RS_viewGet(i)->camera, -1.0f, 15000.0f);
                    RS_landscapeSetViewportVisible(i, false);
                }
                sky->is_above_clouds[i] = sky->shows_ground[i] = true;
            } else {
                if (sky->is_above_clouds[i]) {
                    RS_cameraSetClip(RS_viewGet(i)->camera, -1.0f, current_game->far_distance);
                    RS_landscapeSetViewportVisible(i, true);
                }
                sky->is_above_clouds[i] = sky->shows_ground[i] = false;
            }

            density = RS_abs(camera->draw_position.u.values[1] - LOWER_CLOUD_HEIGHT);
            density = RS_min(density, LOWER_CLOUD_REACH);
            density *= 1.0f / LOWER_CLOUD_REACH;
            density = 1.0f - RS_smoothStep(density);
            sky->cloud_density[i] = density;
            if (density > 0.0f) {
                color.r = 205;
                color.g = 205;
                color.b = 210;
                color.a = (unsigned char)(density * 255.0f);
            } else {
                color.a = color.b = color.g = color.r = 0;
            }
            RS_screenTintSet(i, &color);

            if (sky->cloud_density[i] > RS_randFloat() * 1.5f)
                RS_fluffSpawn(i, &color, &sky->cloud_density[i]);
        }
    }
}

}

// Draws the sky of Hoth. On the ground the rings of clouds at the horizon are 50 higher and move up and down with the camera twice as much as the dome. In the
// air some of the layers depend on whether this view is above the lowest clouds, and the highest clouds are always the same distance above it.
void SKYhoth::RS_draw(int mode)
{
    float y = is_flying ? 0.0f : RS_skyGetParallaxYOffset(this) + 50.0f;
    outer_clouds.RS_setOffset(0.0f, y, 0.0f);
    middle_clouds.RS_setOffset(0.0f, y, 0.0f);
    inner_clouds.RS_setOffset(0.0f, y, 0.0f);

    ground.is_visible = is_above_clouds[current_view_number] ? 1 : 0;
    lower_clouds_2.is_visible = shows_ground[current_view_number] ? 1 : 0;
    upper_clouds.height = upper_cloud_height[current_view_number];
    SKYbasic::RS_draw(mode);
}

SKYhoth *RS_skyHothCreate(int type, int is_flying)
{
    SKYhoth *sky = new SKYhoth(type);
    RS_skyHothInit(sky, is_flying);
    return sky;
}

void SKYhoth::RS_delete()
{
    RS_skyFree(this);
    delete this;
}
