// The classes SKYyavin and SKYyavinSurface.

class type_info;
#pragma implementation "SKYyavin"
#pragma implementation "SKYyavinSurface"

#include "globals.h"
#include "models/model_queue.h"
#include "sky/sky.h"

SKYyavin *RS_skyYavinCreate(int type, float moon_start_time)
{
    SKYyavin *sky = new SKYyavin(type);
    RS_skyYavinInit(sky, moon_start_time);
    return sky;
}

// Sets up the sky of Yavin in space: the planet and the rebels' moon, which each have an animation, and the light on the planet. moon_start_time: how many
// seconds the moon is ahead: at 0 its animation starts in the middle.
void RS_skyYavinInit(SKYyavin *sky, float moon_start_time)
{
    sky->time = 0.0f;
    sky->yavin_speed = 1.0f / 660.0f;
    sky->moon_speed = 1.0f / 300.0f;
    sky->moon_start_time = moon_start_time;
    sky->fall_speed = 1.0f / 240.0f;

    RS_skyInitMainDome(sky, "YavinSky");
    RS_skyAddDomeObject(sky, &sky->rebel_moon, "YavinRebelMoon", SKY_OBJECT_MOON, 0);
    RS_skyAddDomeObject(sky, &sky->stratosphere, "YavinStrat", SKY_OBJECT_PLANET, 0);
    RS_skyAddDomeObject(sky, &sky->yavin, "Yavin", SKY_OBJECT_PLANET, 0);
    RS_skyAddLight(sky, &sky->light, &yavin_ambient_color, &yavin_directional_color, "light", 345.0f, 357.0f, 0, 0, 0.0f, 0.0f);
    sky->yavin.RS_setLightSet(sky->light.light_set);
}

// Updates the sky of Yavin for one frame: the planet turns and slowly comes down, and the rebels' moon flies past it.
void SKYyavin::RS_update()
{
    time += frame_seconds;

    // The planet comes down from -15 to -25 in four minutes.
    float value = time * fall_speed;
    if (value > 1.0f)
        value = 1.0f;
    value = -15.0f - value * 10.0f;
    yavin.RS_setOffset(0.0f, value, 0.0f);
    RS_skyAnimatedObjectSetPart(&yavin, 0, RS_remainder(time * yavin_speed, 1.0f));

    // The haze around the planet comes down with it, a little faster. The moon has the same place as the planet: its animation moves it.
    const Vec3 *place = &yavin.offset;
    stratosphere.RS_setOffset(place->u.values[0], value - 11.0f - (-value - 10.0f) * (1.0f / 15.0f), place->u.values[2]);
    rebel_moon.RS_setOffset(place->u.values[0], place->u.values[1], place->u.values[2]);

    value = (moon_start_time + time) * moon_speed + 0.5f;
    if (value > 1.0f)
        value = 1.0f;
    RS_skyAnimatedObjectSetPart(&rebel_moon, 0, value);

    RS_skyUpdate(this);
}

// Sets up the sky of the moon of Yavin: the planet with a crown of light, three rings of clouds at the horizon, two zones of drifting ones and, if
// has_clouds is not 0, a layer of clouds. The parts move up and down with the camera only then, too.
void RS_skyYavinSurfaceInit(SKYyavinSurface *sky, int has_clouds)
{
    RS_skyInitMainDome(sky, "YavinSurfaceSky");
    RS_skySetParallax(sky, has_clouds, 0.0f, -8.0f, 0.0f, 1400.0f);

    RS_skyAddDomeObject(sky, &sky->crown, "YavinSurfaceCrown", SKY_OBJECT_PLANET, 1);
    RS_skyAddDomeObject(sky, &sky->yavin, "YavinSurfaceYavin", SKY_OBJECT_PLANET, 1);
    sky->crown.RS_setRotation(-42.0f, 32.0f, 0.0f);
    sky->yavin.RS_setRotation(-42.0f, 32.0f, 0.0f);
    RS_skyAddDomeObject(sky, &sky->inner_clouds, "YavinSurfaceHorizonCloudsInner", SKY_OBJECT_CLOUD, 1);
    RS_skyAddDomeObject(sky, &sky->middle_clouds, "YavinSurfaceHorizonCloudsMiddle", SKY_OBJECT_CLOUD, 1);
    RS_skyAddDomeObject(sky, &sky->outer_clouds, "YavinSurfaceHorizonCloudsOuter", SKY_OBJECT_CLOUD, 1);
    sky->time = 0.0f;
    sky->yavin_speed = 1.0f / 660.0f;

    RS_skyAddZone(sky, &sky->zones_of_clouds[0], "cloud0", 900.0f, 200.0f, 1.0f, 16, 1);
    RS_skyAddZone(sky, &sky->zones_of_clouds[1], "cloud1", 1100.0f, 200.0f, 0.9f, 16, 1);
    if (has_clouds) {
        SkyLayer *clouds = &sky->clouds;

        RS_skyAddLayer(sky, clouds, "yavinCloudLayer", 1850.0f, 6.0f, 3.0f, 1.0f, 11000.0f, 170, 0, 0, 0);
        clouds->near_ratio = 0.8f;
        clouds->far_ratio = 0.9f;
    }

    RS_skyAddLight(sky, &sky->light, &yavin_surface_ambient_color, &yavin_surface_directional_color, "light", 190.0f, 327.5f, 0, 0, 0.0f, 0.0f);
    sky->yavin.RS_setLightSet(sky->light.light_set);
    sky->crown.RS_setLightSet(sky->light.light_set);
    RS_skySetHorizonBand(sky, 1, "YavinSurfaceSky_horizonband", -1.842f, 0.472f);
}

// Updates the sky of the moon of Yavin for one frame: the planet and the three rings of clouds turn. BUG: RS_skyUpdate is not called. All other skies but
// SKYprefsbeltDay do that here, and nothing else does it for them. So the two zones of drifting clouds stand still, wisps of cloud don't move, and a part whose
// settings say "autoRotate" does not turn at all.
void SKYyavinSurface::RS_update()
{
    time += frame_seconds;
    float place = RS_remainder(time * yavin_speed, 1.0f);
    RS_skyAnimatedObjectSetPart(&yavin, 0, place);

    SKYobject *clouds = &outer_clouds;
    if (clouds->RS_isTurnedByHand())
        clouds->RS_setRotation(0.0f, RS_remainder(outer_clouds.rotation_1.u.values[1] + frame_seconds * 1.01f, 360.0f), 0.0f);

    clouds = &middle_clouds;
    if (clouds->RS_isTurnedByHand())
        clouds->RS_setRotation(0.0f, RS_remainder(middle_clouds.rotation_1.u.values[1] + frame_seconds * 0.8f, 360.0f), 0.0f);

    clouds = &inner_clouds;
    if (clouds->RS_isTurnedByHand())
        clouds->RS_setRotation(0.0f, RS_remainder(inner_clouds.rotation_1.u.values[1] + frame_seconds * 0.78f, 360.0f), 0.0f);
}

SKYyavinSurface::SKYyavinSurface(int type) : SKYbasic(type), yavin(yavin_planet_model_names)
{
}

void SKYyavin::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Draws the sky: nothing more than what all skies do. Several kinds of skies have one like this.
void SKYyavin::RS_draw(int mode)
{
    SKYbasic::RS_draw(mode);
}

SKYyavinSurface *RS_skyYavinSurfaceCreate(int type, int has_clouds)
{
    SKYyavinSurface *sky = new SKYyavinSurface(type);
    RS_skyYavinSurfaceInit(sky, has_clouds);
    return sky;
}

void SKYyavinSurface::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Draws the sky: nothing more than what all skies do. Several kinds of skies have one like this.
void SKYyavinSurface::RS_draw(int mode)
{
    SKYbasic::RS_draw(mode);
}
