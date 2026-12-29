// The classes SKYmaw and SKYmawSurface.

class type_info;
#pragma implementation "SKYmaw"
#pragma implementation "SKYmawSurface"

#include "globals.h"
#include "sky/sky.h"

// Sets up the sky of the Maw: the black hole in two parts, a planet and two belts of asteroids.
void RS_skyMawInit(SKYmaw *sky)
{
    RS_skyInitMainDome(sky, "MawSky");
    RS_skyAddDomeObject(sky, &sky->hole_outer, "MawHoleOuter", SKY_OBJECT_BLACKHOLE, 0);
    RS_skyAddDomeObject(sky, &sky->hole_inner, "MawHoleInner", SKY_OBJECT_BLACKHOLE, 0);
    RS_skyAddDomeObject(sky, &sky->planet, "MawPlanet", SKY_OBJECT_PLANET, 0);
    sky->planet.RS_setRotation(0.0f, 175.0f, 0.0f);
    sky->planet.RS_setRotation2(-5.0f, 0.0f, 0.0f);
    RS_skyAddDomeObject(sky, &sky->asteroid_belt_1, "AsteroidBelt01", SKY_OBJECT_ASTEROIDBELT, 0);
    RS_skyAddDomeObject(sky, &sky->asteroid_belt_2, "AsteroidBelt02", SKY_OBJECT_ASTEROIDBELT, 0);
    sky->hole_angle = 0.0f;
}

inline void RS_makeTurnZ(Matrix34 result, float degrees)
{
    RS_mtxFromRotZ(result, degrees);
}

inline void RS_turnX(Matrix34 matrix, float degrees)
{
    RS_mtxRotX(matrix, degrees);
}

inline void RS_turnY(Matrix34 matrix, float degrees)
{
    RS_mtxRotY(matrix, degrees);
}

// Draws the sky of the Maw. Both parts of the black hole turn around themselves and lean by 15 degrees. They are 140 away from the camera, along -z at
// first; then all of that is turned by 31 degrees around the x axis, and the outer part a little around the y axis, too.
void SKYmaw::RS_draw(int mode)
{
    Matrix34 matrix;

    RS_makeTurnZ(matrix, hole_angle);
    RS_turnX(matrix, -15.0f);
    RS_moveMatrix(matrix, 0.0f, 0.0f, -140.0f);
    RS_turnX(matrix, 31.0f);
    RS_turnY(matrix, -5.0f);
    hole_outer.RS_setOffset(matrix[0][3], matrix[1][3], matrix[2][3]);
    hole_outer.RS_setMatrix(matrix);

    RS_makeTurnZ(matrix, hole_angle * 0.5f);
    RS_turnX(matrix, -15.0f);
    RS_moveMatrix(matrix, 0.0f, 0.0f, -140.0f);
    RS_turnX(matrix, 31.0f);
    RS_turnY(matrix, 0.0f);
    hole_inner.RS_setOffset(matrix[0][3], matrix[1][3], matrix[2][3]);
    hole_inner.RS_setMatrix(matrix);

    SKYbasic::RS_draw(mode);
}

// Sets up the sky of the Maw above the ground of an asteroid: like SKYmaw, but with an atmosphere instead of the planet.
void RS_skyMawSurfaceInit(SKYmawSurface *sky)
{
    RS_skyInitMainDome(sky, "MawSky2");
    RS_skyAddDomeObject(sky, &sky->hole_outer, "Maw2HoleOuter", SKY_OBJECT_BLACKHOLE, 0);
    RS_skyAddDomeObject(sky, &sky->hole_inner, "Maw2HoleInner", SKY_OBJECT_BLACKHOLE, 0);
    RS_skyAddDomeObject(sky, &sky->atmosphere, "Maw2Atmosphere", SKY_OBJECT_ATMOSPHERE, 0);
    sky->atmosphere.RS_setRotation(0.0f, 180.0f, 0.0f);
    sky->atmosphere.RS_setPositionScale(1.0f, 0.99f, 1.0f);
    RS_skyAddDomeObject(sky, &sky->asteroid_belt_1, "AsteroidBelt01", SKY_OBJECT_ASTEROIDBELT, 0);
    RS_skyAddDomeObject(sky, &sky->asteroid_belt_2, "AsteroidBelt02", SKY_OBJECT_ASTEROIDBELT, 0);
    RS_skySetParallax(sky, 1, -11.0f, 20.0f, 1500.0f, 0.0f);
    sky->hole_angle = 0.0f;
}

// Draws the sky of the Maw above the ground, with the black hole at the same place as in SKYmaw::RS_draw.
void SKYmawSurface::RS_draw(int mode)
{
    Matrix34 matrix;

    RS_makeTurnZ(matrix, hole_angle);
    RS_turnX(matrix, -15.0f);
    RS_moveMatrix(matrix, 0.0f, 0.0f, -140.0f);
    RS_turnX(matrix, 31.0f);
    RS_turnY(matrix, -5.0f);
    hole_outer.RS_setOffset(matrix[0][3], matrix[1][3], matrix[2][3]);
    hole_outer.RS_setMatrix(matrix);

    RS_makeTurnZ(matrix, hole_angle * 0.5f);
    RS_turnX(matrix, -15.0f);
    RS_moveMatrix(matrix, 0.0f, 0.0f, -140.0f);
    RS_turnX(matrix, 31.0f);
    RS_turnY(matrix, 0.0f);
    hole_inner.RS_setOffset(matrix[0][3], matrix[1][3], matrix[2][3]);
    hole_inner.RS_setMatrix(matrix);

    SKYbasic::RS_draw(mode);
}

SKYmaw::SKYmaw(int type) : SKYbasic(type)
{
}

SKYmawSurface::SKYmawSurface(int type) : SKYbasic(type)
{
}

SKYmaw *RS_skyMawCreate(int type)
{
    SKYmaw *sky = new SKYmaw(type);
    RS_skyMawInit(sky);
    return sky;
}

void SKYmaw::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Updates the sky of the Maw for one frame: the black hole turns. After 1440 degrees its inner part, at half the speed, has made two turns.
void SKYmaw::RS_update()
{
    RS_skyUpdate(this);
    hole_angle = RS_remainder(hole_angle + frame_seconds * 2.0f, 1440.0f);
}

SKYmawSurface *RS_skyMawSurfaceCreate(int type)
{
    SKYmawSurface *sky = new SKYmawSurface(type);
    RS_skyMawSurfaceInit(sky);
    return sky;
}

void SKYmawSurface::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Updates the sky of the Maw for one frame: the black hole turns. After 1440 degrees its inner part, at half the speed, has made two turns.
void SKYmawSurface::RS_update()
{
    RS_skyUpdate(this);
    hole_angle = RS_remainder(hole_angle + frame_seconds * 2.0f, 1440.0f);
}
