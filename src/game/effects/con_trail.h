#ifndef CON_TRAIL_H
#define CON_TRAIL_H

#include "effects/effect.h"
#include "effects/effect_params.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object.h"
#include "shading/texture_priority.h"
#include "graphics/view.h"

struct ConTrail;
struct MissileTrail;
struct TorpedoTrail;

extern "C" void RS_conTrailSetPoint(ConTrail *trail, int index, R3Object *object); // puts one of its points where the object is
extern "C" void RS_torpedoTrailStartGlow(TorpedoTrail *trail, int index); // starts one of its glows
extern "C" void RS_missileTrailStartGlow(MissileTrail *trail, int index); // the same

// The con trails behind ships, and what else RS_fxTrailsInit sets up with them.

struct ConTrailPoint {
    Vec3 position;
    Vec3 side; // which way the trail is wide; the settings flipLocHdg and rotLoc90 turn it
    Vec3 up;
    float life; // from 1 to 0
    unsigned char is_torn; // by chance, for a flat trail: it has a gap here
};

struct ConTrail {
    int priority; // one with a higher number can take the place of this one
    const FXPARAM_ConTrail *params;
    int owner; // handle of the object that it is behind
    int node; // part of the object's model that it is behind, or -1: the object itself
    float sample_time; // time until it gets a new point
    unsigned char is_active;
    unsigned char is_stopping;
    short odds_for_tear;
    ConTrailPoint *points;
    signed char num_used;
    signed char num_points;
    signed char newest; // index of the newest point
    signed char previous; // and of the one before it
    signed char tessel_level; // how many corners its cross section has: 2 for a flat trail, 3 to 16 for a round one
    unsigned char is_textured;
    unsigned char flip_loc_hdg;
    unsigned char rot_loc_90;
    float texture_matrix[2][4];
    float fade; // 1 while its owner exists, then down to 0
    float strength; // how strong it is, 0 to 1: a ship changes it (RS_contrailUpdate)

    void RS_start(const FXPARAM_ConTrail *new_params, R3Object *object, int new_node, int new_priority = 0)
    {
        priority = new_priority;
        is_active = 1;
        is_stopping = 0;
        params = new_params;
        num_points = params->numPoints;
        points = (ConTrailPoint *)RS_memAlloc(num_points * sizeof(ConTrailPoint), 256);
        texture_matrix[0][0] = texture_matrix[1][1] = 0.00390625f;
        texture_matrix[0][1] = texture_matrix[0][2] = texture_matrix[0][3] = texture_matrix[1][0] = texture_matrix[1][2] = texture_matrix[1][3] = 0.0f;
        tessel_level = params->tesselLevel;
        is_textured = params->textured;
        flip_loc_hdg = params->flipLocHdg;
        rot_loc_90 = params->rotLoc90;
        odds_for_tear = params->oddsForTear;
        owner = object->handle;
        node = new_node;
        num_used = 2;
        newest = 1;
        previous = 0;
        sample_time = params->sampleTime;
        strength = fade = 1.0f;
        RS_conTrailSetPoint(this, 0, object);
    }

    // Frees its points.
    void RS_stop()
    {
        RS_memFree(points);
        points = 0;
        is_active = 0;
    }
};

inline void RS_toWorld(Vec3 &result, const Transform &transform, const Vec3 &place)
{
    result.u.values[0] = place.u.values[0] * transform.rotation[0].u.values[0] + transform.position.u.values[0]
        + place.u.values[1] * transform.rotation[1].u.values[0] + place.u.values[2] * transform.rotation[2].u.values[0];
    result.u.values[1] = place.u.values[0] * transform.rotation[0].u.values[1] + transform.position.u.values[1]
        + place.u.values[1] * transform.rotation[1].u.values[1] + place.u.values[2] * transform.rotation[2].u.values[1];
    result.u.values[2] = place.u.values[0] * transform.rotation[0].u.values[2] + transform.position.u.values[2]
        + place.u.values[1] * transform.rotation[1].u.values[2] + place.u.values[2] * transform.rotation[2].u.values[2];
}

// One of the glows of a torpedo's or a missile's trail: a flat strip with its place at one end. It starts again somewhere else when its time is over.
struct TrailGlow {
    Vec3 place; // along the axes of the trail
    float length;
    float width;
    float time; // how long it still stays
};

// The glow behind a proton torpedo. It outlives the torpedo: then it gets shorter and fades out.
struct TorpedoTrail {
    enum { MAX_GLOWS = 8 };

    int owner; // handle of the torpedo, or -1 when it is gone
    Transform transform;
    TrailGlow glows[MAX_GLOWS];
    int num_glows; // one more with each update, up to MAX_GLOWS
    float length_scale;
    float age; // up to 1; a young one is wider
    float alpha; // up to 255

    void RS_start(const R3Object *object)
    {
        owner = object->handle;
        transform = object->transform;
        num_glows = 0;
        age = length_scale = 0.5f;
        alpha = 255.0f;
        RS_memClear(glows, sizeof(glows));
        for (int i = 0; i < MAX_GLOWS; i++)
            RS_torpedoTrailStartGlow(this, i);
    }

    void RS_startGlow(int index)
    {
        glows[index].place.u.values[0] = RS_randRange(-0.4f, 0.4f);
        glows[index].place.u.values[1] = RS_randRange(-0.4f, 0.4f);
        glows[index].place.u.values[2] = 0.0f;
        glows[index].time += retrace_seconds;
        glows[index].length = RS_randRange(10.0f, 35.0f);
        glows[index].width = RS_randRange(0.2f, 0.5f);
    }
};

// The same for the missile of Ralltiir, but larger.
struct MissileTrail {
    enum { MAX_GLOWS = 12 };

    int owner;
    Transform transform;
    TrailGlow glows[MAX_GLOWS];
    int num_glows;
    float length_scale;
    float age;
    float alpha;

    void RS_start(const R3Object *object)
    {
        owner = object->handle;
        transform = object->transform;
        num_glows = 0;
        age = length_scale = 0.5f;
        alpha = 255.0f;
        RS_memClear(glows, sizeof(glows));
        for (int i = 0; i < MAX_GLOWS; i++)
            RS_missileTrailStartGlow(this, i);
    }

    void RS_startGlow(int index)
    {
        glows[index].place.u.values[0] = RS_randRange(-3.0f, 3.0f);
        glows[index].place.u.values[1] = RS_randRange(-3.0f, 3.0f);
        glows[index].place.u.values[2] = 0.0f;
        glows[index].time += retrace_seconds;
        glows[index].length = RS_randRange(20.0f, 150.0f);
        glows[index].width = RS_randRange(0.7f, 1.4f);
    }
};

// How far away a place looks, with the zoom.
inline float RS_getSeenDistance(const Vec3 &place)
{
    ViewCamera *camera = current_view->camera;

    return RS_vec3Distance(&place, &camera->draw_position) * camera->distance_factor;
}

struct TorpedoTrailPool {
    TorpedoTrail *elements;
    PlaceList *used; // which elements are in use
    TextureObject texture;
};

struct MissileTrailPool {
    MissileTrail *elements;
    PlaceList *used;
    TextureObject texture;
};

// What RS_fxTrailsInit clears and fills.
struct EffectPools {
    ConTrail *con_trails;
    PlaceList *con_trail_places;
    unsigned short *con_trail_uses; // counts how often each has been taken; never 0 then
    TextureObject con_trail_texture; // SFXAirstream
    TorpedoTrailPool pool_2c;        // texture SFXPrTorpEng
    MissileTrailPool pool_54;        // texture SFXPrTorpEngGr
};

extern "C" {

extern EffectPools effect_trails;

void RS_conTrailUpdatePoints(ConTrail *trail, int place, float seconds); // updates a con trail
void RS_conTrailSetupDraw(int is_textured); // prepares the graphics chip for drawing con trails
void RS_conTrailDraw(ConTrail *trail); // draws one
extern const Vec2 *const con_trail_polygons[14]; // the corners of regular polygons, from the triangle on
void RS_torpedoTrailUpdate(TorpedoTrail *trail, float seconds, int place); // updates it
void RS_torpedoTrailSetupDraw(); // prepares the graphics chip for drawing torpedo trails
void RS_torpedoTrailDraw(TorpedoTrail *trail); // draws one
void RS_missileTrailUpdate(MissileTrail *trail, float seconds, int place); // the same three for missiles
void RS_missileTrailSetupDraw();
void RS_missileTrailDraw(MissileTrail *trail);
void RS_trailsUpdate(float seconds); // updates all of them
void RS_trailsDraw(); // draws all of them
// Sets all up, for so many con trails and torpedo trails. The third says whether there are missiles.
void RS_fxTrailsInit(const int *num_con_trails, const int *num_torpedo_trails, const int *has_missiles);
// Gives an object a con trail; one with the same or a lower priority goes away for it, if there is no room. Returns a number for RS_conTrailStop, or 0.
unsigned int RS_conTrailAdd(int priority, R3Object *object, int node, const FXPARAM_ConTrail *params);
void RS_conTrailStop(unsigned int id); // stops such a trail
float RS_conTrailSetStrength(unsigned int id, float strength); // sets its strength and returns the old one, or no_trail_strength if it is gone
int RS_conTrailExists(unsigned int id); // whether it is still there
extern float no_trail_strength; // nothing sets it, so it is 0
void RS_fxTrailsFree(); // removes all of them and frees the memory

}

// The con trail that RS_conTrailAdd gave this number, or 0 if it is gone.
inline ConTrail *RS_conTrailGetById(unsigned int id)
{
    if (effect_trails.con_trail_places) {
        int place = id & 0xffff;

        if (effect_trails.con_trail_uses[place] == id >> 16)
            return &effect_trails.con_trails[place];
    }
    return 0;
}

// Ends the con trail that it has.
inline ContrailPart::~ContrailPart()
{
    RS_conTrailStop(id);
    id = 0;
    time = 0.0f;
}

#endif
