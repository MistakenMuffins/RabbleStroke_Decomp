// The large asteroids of a level with the searches among them, and the objects that follow them: the classes AsteroidField, AsteroidTrackers, OBJtracker and
// OBJasteroidTracker.

class type_info;
#pragma implementation "OBJtracker"
#pragma implementation "OBJasteroidTracker"

#include "ai/homing.h"
#include "asteroids/asteroid_field.h"
#include "audio/events.h"
#include "collision/model_ray.h"
#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "console.h"
#include "math_asm.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "scripts/script.h"
#include "shading/tev.h"
#include "stdlib.h"
#include "tiles/tile_map.h"

#define MAX_ZONE_PLACE OCTREE_HALF_SIZE // a zone does not reach further than this from the middle of the level: the octree ends there
#define MAX_ASTEROID_TURN_SPEED 3.0f // in degrees for each frame, for one that has bumped into another one, and for the parts of a broken one

// Along one axis: an asteroid that has left the area comes in again on the other side. One that the camera sees fades out before that.
#define KEEP_IN_AREA(axis) \
    { \
        low = area_center.u.values[axis] - area_half_size.u.values[axis]; \
        high = area_center.u.values[axis] + area_half_size.u.values[axis]; \
\
        if (asteroid_field->asteroids[asteroid].position.u.values[axis] > high) { \
            if (!asteroid_field->asteroids[asteroid].is_seen || !asteroid_field->asteroids[asteroid].opacity) { \
                asteroid_field->asteroids[asteroid].position.u.values[axis] = asteroid_field->asteroids[asteroid].position.u.values[axis] - high + low; \
                asteroid_field->asteroids[asteroid].opacity = 0; \
                asteroid_field->asteroids[asteroid].state = ASTEROID_THERE; \
            } else \
                asteroid_field->asteroids[asteroid].state = ASTEROID_LEAVING; \
        } else if (asteroid_field->asteroids[asteroid].position.u.values[axis] < low) { \
            if (!asteroid_field->asteroids[asteroid].is_seen || !asteroid_field->asteroids[asteroid].opacity) { \
                asteroid_field->asteroids[asteroid].position.u.values[axis] = asteroid_field->asteroids[asteroid].position.u.values[axis] - low + high; \
                asteroid_field->asteroids[asteroid].opacity = 0; \
                asteroid_field->asteroids[asteroid].state = ASTEROID_THERE; \
            } else \
                asteroid_field->asteroids[asteroid].state = ASTEROID_LEAVING; \
        } \
    }

enum {
    CACHED_ASTEROIDS = 40, // how many are copied into the locked cache at a time
    MAX_ASTEROID_POINTS = 2000
};

// How their models are drawn. RS_draw has found out already whether they are in view.
enum { ASTEROID_DRAW_FLAGS = MODEL_DRAW_BEST | INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE };

// What is in the locked cache meanwhile. While one half is used, the next asteroids are copied into the other one.
struct AsteroidCache {
    Asteroid halves[2][CACHED_ASTEROIDS];
    unsigned short points[MAX_ASTEROID_POINTS]; // which asteroids are drawn as points: only mines
    unsigned char alphas[MAX_ASTEROID_POINTS];
};

#define ASTEROID_CACHE ((AsteroidCache *)0xe0000000) // in the locked cache
#define ASTEROID RS_getAsteroids()[asteroid]
#define PART RS_getAsteroids()[i] // in AsteroidField::RS_damage: what takes a free place, a part or a whole new one

// Constructor of the large asteroids of a level: loads their models, then makes the zones with the asteroids. A level without them has none, and then the
// object deletes itself.
AsteroidField::AsteroidField()
{
    int handle;
    int i;
    L3DasteroidModel *model;
    L3DasteroidMine *mine;

    asteroid_field = this;
    asteroids = 0;
    is_solid = 0;
    models = 0;
    zones = 0;
    model_count = 0;
    extra_models[0] = 0;
    extra_models[1] = 0;
    extra_models[2] = 0;
    is_reset = 0;
    group = 0;
    mine_model = ASTEROID_NO_MODEL;
    searching_asteroid = -1;
    RS_octreeClear();
    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_MODEL)
        if (((L3DasteroidModel *)RS_l3dFromHandle(handle))->use == ASTEROID_USE_LARGE)
            model_count++;
    if (!model_count || !(models = (AsteroidModel *)RS_memAlloc(model_count * sizeof(AsteroidModel), 0))) {
        RS_asteroidsFree();
        return;
    }
    i = 0;
    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_MODEL) {
        model = (L3DasteroidModel *)RS_l3dFromHandle(handle);
        if (model->use == ASTEROID_USE_LARGE) {
            Sphere sphere;
            char name[256];

            if (!model->is_mine)
                models[i].details[0] = (int)RS_miniInstanceCreate(model->model_name, 0);
            else
                models[i].details[0] = (int)RS_miniInstanceCreate("fltMawMineSharedMed", 0);
            models[i].data = model;
            RS_modelInstanceGetLocalSphere(models[i].details[0], &sphere);
            models[i].radius = sphere.radius;

            float distance = RS_abs(sphere.center.u.values[0]); // from the place of the asteroid to the middle of the model, along the longest axis

            if (RS_abs(sphere.center.u.values[1]) > distance)
                distance = RS_abs(sphere.center.u.values[1]);
            if (RS_abs(sphere.center.u.values[2]) > distance)
                distance = RS_abs(sphere.center.u.values[2]);
            models[i].radius += distance;

            // The simpler models have the same name with _1 to _4 behind it.
            RS_gsysStrcpy(name, model->model_name);
            RS_gsysStrcpy(name + RS_gsysStrlen(name), "_");

            int length = RS_gsysStrlen(name);

            models[i].detail_count = 1;
            if (!model->is_mine) {
                for (int j = 1; j < ASTEROID_DETAIL_COUNT; j++) {
                    sprintf(name + length, "%d", j);
                    if (RS_modelIsLoaded(name)) {
                        models[i].details[j] = (int)RS_miniInstanceCreate(name, 0);
                        models[i].detail_count++;
                    } else {
                        models[i].details[j] = 0;
                        break;
                    }
                }
            } else
                models[i].details[1] = 0;
            models[i].health[0] = (unsigned short)model->health[0];
            models[i].health[1] = (unsigned short)model->health[1];
            models[i].health[2] = (unsigned short)model->health[2];
            models[i].flags = 0;
            if (model->is_homing)
                models[i].flags |= ASTEROID_MODEL_IS_HOMING;
            if (model->is_mine)
                mine_model = i;
            models[i].fragment_speed = model->fragment_speed;
            i++;
        }
    }
    handle = RS_l3dFindByClass(L3D_CLASS_ASTEROID_MINE, 0);
    while (handle != 0xffff) {
        mine = (L3DasteroidMine *)RS_l3dFromHandle(handle);
        extra_models[mine->kind] = (int)RS_miniInstanceCreate(mine->model_name, 0);
        handle = RS_l3dFindByClass(L3D_CLASS_ASTEROID_MINE, handle);
        mine_distance_squared = mine->distance * mine->distance;
        mine_damage = (short)mine->damage;
        if (mine->kind == 0) {
            models[mine_model].details[1] = (int)RS_miniInstanceCreate("fltMawMineSharedLow", 0);
            models[mine_model].detail_count = 2;
            models[mine_model].details[2] = 0;
        }
    }
    RS_makeZones();
}

// Makes the zones of the large asteroids from the level data, and the asteroids in them.
void AsteroidField::RS_makeZones()
{
    int handle;
    int i;
    L3DasteroidBall *ball;
    L3DasteroidBox *box;

    zone_count = 0;
    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_BALL) {
        ball = (L3DasteroidBall *)RS_l3dFromHandle(handle);

        if (ball && ball->use != ASTEROID_ZONE_DUST)
            zone_count++;
    }
    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_BOX) {
        box = (L3DasteroidBox *)RS_l3dFromHandle(handle);

        if (box && box->use != ASTEROID_ZONE_DUST)
            zone_count++;
    }
    asteroid_count = 0;
    if (!zone_count || !(zones = (AsteroidZone *)RS_memAlloc(zone_count * sizeof(AsteroidZone), 0))) {
        RS_asteroidsFree();
        return;
    }
    i = 0;
    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_BALL) {
        ball = (L3DasteroidBall *)RS_l3dFromHandle(handle);

        if (ball->use != ASTEROID_ZONE_DUST) {
            zones[i].half_size.u.values[0] = ball->radius;
            zones[i].half_size.u.values[1] = ball->radius;
            zones[i].half_size.u.values[2] = ball->radius;
            zones[i].count = ball->count;
            zones[i].present_count = 0;
            zones[i].center.u.values[0] = ball->position.u.values[0];
            zones[i].center.u.values[1] = ball->position.u.values[1];
            zones[i].center.u.values[2] = ball->position.u.values[2];
            if (RS_abs(zones[i].center.u.values[0]) + zones[i].half_size.u.values[0] >= MAX_ZONE_PLACE)
                zones[i].half_size.u.values[0] = MAX_ZONE_PLACE - RS_abs(zones[i].center.u.values[0]);
            if (RS_abs(zones[i].center.u.values[1]) + zones[i].half_size.u.values[1] >= MAX_ZONE_PLACE)
                zones[i].half_size.u.values[1] = MAX_ZONE_PLACE - RS_abs(zones[i].center.u.values[1]);
            if (RS_abs(zones[i].center.u.values[2]) + zones[i].half_size.u.values[2] >= MAX_ZONE_PLACE)
                zones[i].half_size.u.values[2] = MAX_ZONE_PLACE - RS_abs(zones[i].center.u.values[2]);
            zones[i].is_box = 0;
            asteroid_count += zones[i].count;
            zones[i].min_speed = ball->min_speed;
            zones[i].max_speed = ball->max_speed;
            zones[i].min_turn_speed = ball->min_turn_speed;
            zones[i].max_turn_speed = ball->max_turn_speed;
            zones[i].min_scale = ball->min_scale;
            zones[i].max_scale = ball->max_scale;
            zones[i].is_mines = (unsigned char)ball->is_mines;
            zones[i].flag = RS_getFlagNumber(ball->flag);
            zones[i].homing_turn_speed = ball->homing_turn_speed * 0.017453292f; // to radians
            zones[i].homing_distance_squared = ball->homing_distance * ball->homing_distance;
            zones[i].drift.u.values[2] = ball->drift;
            zones[i].drift.u.values[0] = 0.0f;
            zones[i].drift.u.values[1] = 0.0f;
            zones[i].start_speed_scale = ball->start_speed_scale;
            zones[i].end_speed_scale = ball->end_speed_scale;
            zones[i].start_share = ball->start_share;
            zones[i].end_share = ball->end_share;
            zones[i].unk_62 = (unsigned char)ball->unk_70;
            zones[i].unk_64 = (unsigned short)ball->unk_74;
            zones[i].is_refilled = (unsigned char)ball->is_refilled;
            if (!zones[i].is_mines) {
                area_center = zones[i].center;
                area_half_size = zones[i].half_size;
            }
            i++;
        }
    }
    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_BOX) {
        box = (L3DasteroidBox *)RS_l3dFromHandle(handle);

        if (box->use != ASTEROID_ZONE_DUST) {
            zones[i].half_size.RS_setScaled(box->size, 0.5f);
            zones[i].count = box->count;
            zones[i].present_count = 0;
            zones[i].center.u.values[0] = box->position.u.values[0] + zones[i].half_size.u.values[0];
            zones[i].center.u.values[1] = box->position.u.values[1] + zones[i].half_size.u.values[1];
            zones[i].center.u.values[2] = box->position.u.values[2] + zones[i].half_size.u.values[2];
            if (RS_abs(zones[i].center.u.values[0]) + zones[i].half_size.u.values[0] >= MAX_ZONE_PLACE)
                zones[i].half_size.u.values[0] = MAX_ZONE_PLACE - RS_abs(zones[i].center.u.values[0]);
            if (RS_abs(zones[i].center.u.values[1]) + zones[i].half_size.u.values[1] >= MAX_ZONE_PLACE)
                zones[i].half_size.u.values[1] = MAX_ZONE_PLACE - RS_abs(zones[i].center.u.values[1]);
            if (RS_abs(zones[i].center.u.values[2]) + zones[i].half_size.u.values[2] >= MAX_ZONE_PLACE)
                zones[i].half_size.u.values[2] = MAX_ZONE_PLACE - RS_abs(zones[i].center.u.values[2]);
            zones[i].is_box = 1;
            asteroid_count += zones[i].count;
            zones[i].min_speed = box->min_speed;
            zones[i].max_speed = box->max_speed;
            zones[i].min_turn_speed = box->min_turn_speed;
            zones[i].max_turn_speed = box->max_turn_speed;
            zones[i].min_scale = box->min_scale;
            zones[i].max_scale = box->max_scale;
            zones[i].is_mines = (unsigned char)box->is_mines;
            zones[i].flag = RS_getFlagNumber(box->flag);
            zones[i].homing_turn_speed = box->homing_turn_speed * 0.017453292f; // to radians
            zones[i].homing_distance_squared = box->homing_distance * box->homing_distance;
            zones[i].drift.u.values[0] = 0.0f;
            zones[i].drift.u.values[1] = 0.0f;
            zones[i].drift.u.values[2] = 0.0f;
            if (zones[i].half_size.u.values[0] > zones[i].half_size.u.values[1]) {
                if (zones[i].half_size.u.values[0] > zones[i].half_size.u.values[2])
                    zones[i].drift.u.values[0] = box->drift;
                else
                    zones[i].drift.u.values[2] = box->drift;
            } else if (zones[i].half_size.u.values[1] > zones[i].half_size.u.values[2])
                zones[i].drift.u.values[1] = box->drift;
            else
                zones[i].drift.u.values[2] = box->drift;
            RS_rotateAroundAxisDeg(zones[i].drift, zones[i].drift, x_vector, box->drift_x_angle);
            RS_rotateAroundAxisDeg(zones[i].drift, zones[i].drift, y_vector, box->drift_y_angle);
            zones[i].start_speed_scale = box->start_speed_scale;
            zones[i].end_speed_scale = box->end_speed_scale;
            zones[i].start_share = box->start_share;
            zones[i].end_share = box->end_share;
            zones[i].unk_62 = (unsigned char)box->unk_84;
            zones[i].unk_64 = (unsigned short)box->unk_88;
            zones[i].is_refilled = (unsigned char)box->is_refilled;
            if (!zones[i].is_mines) {
                area_center = zones[i].center;
                area_half_size = zones[i].half_size;
            }
            i++;
        }
    }
    if (asteroid_count) {
        asteroid_count += ASTEROID_SPARE_COUNT;
        RS_makeAsteroids();
        RS_collideAddTest(RS_rayHitsAsteroids, RS_sweepHitsAsteroids);
        RS_asteroidsListenForHits();
        is_solid = 1;
    }
}

// Fills the zones of the large asteroids: mines stand in rows, the asteroids are somewhere. Each gets its velocity, how it turns, and its size by chance.
void AsteroidField::RS_fillZones()
{
    int zone;
    int i;
    int next_model_at = 0;
    int model;
    // Only for mines.
    float spacing = 0.0f; // how far apart they are
    float x = 0.0f; // where in the rows the next one stands
    float y = 0.0f;
    float z = 0.0f;
    float side_x = 0.0f; // how many fit into the zone along these two axes
    float side_y = 0.0f;

    for (i = 0; i < asteroid_count; i++)
        asteroid_field->asteroids[i].state = ASTEROID_GONE;
    RS_octreeInit(asteroid_count);

    int first = 0; // the number of the zone's first one
    unsigned char next_group = 0;

    for (zone = 0; zone < zone_count; zone++) {
        if (!zones[zone].is_mines) {
            model = mine_model == 0;
            next_model_at = zones[zone].count / model_count;
            if (model >= model_count)
                model = 0;
        } else {
            model = mine_model;

            // The cube root of the room for one of them, by Newton's method. With half of each side it gives half of the way from one to the next.
            spacing = zones[zone].half_size.u.values[0] * zones[zone].half_size.u.values[1] * zones[zone].half_size.u.values[2] / zones[zone].count;
            float root = RS_sqrt(spacing) * 0.4f;

            for (int step = 0; step < 10; step++)
                root -= (root * root * root - spacing) / (3.0f * root * root);
            spacing = root;
            y = 0.0f;
            x = 0.0f;
            z = -zones[zone].half_size.u.values[2] / spacing; // BUG: twice as far back as the zone goes, so that the rows end near its middle
            side_x = zones[zone].half_size.u.values[0] / spacing;
            side_y = zones[zone].half_size.u.values[1] / spacing;
            spacing += spacing;
        }
        for (i = 0; i < zones[zone].count; i++) {
            int number = i + first;
            zones[zone].present_count++;
            if (!zones[zone].is_mines) {
                RS_getAsteroids()[number].position.u.values[0] = RS_randRange(-zones[zone].half_size.u.values[0], zones[zone].half_size.u.values[0])
                    + zones[zone].center.u.values[0];
                RS_getAsteroids()[number].position.u.values[1] = RS_randRange(-zones[zone].half_size.u.values[1], zones[zone].half_size.u.values[1])
                    + zones[zone].center.u.values[1];
                RS_getAsteroids()[number].position.u.values[2] = RS_randRange(-zones[zone].half_size.u.values[2], zones[zone].half_size.u.values[2])
                    + zones[zone].center.u.values[2];
            } else {
                RS_getAsteroids()[number].position.u.values[0] = (x - side_x * 0.5f) * spacing + zones[zone].center.u.values[0];
                RS_getAsteroids()[number].position.u.values[1] = (y - side_y * 0.5f) * spacing + zones[zone].center.u.values[1];
                RS_getAsteroids()[number].position.u.values[2] = z * spacing + zones[zone].center.u.values[2];
                y += 1.0f;
                if (y >= side_y) {
                    x += 1.0f;
                    y = 0.0f;
                    if (x >= side_x) {
                        x = 0.0f;
                        z += 1.0f;
                    }
                }
            }
            RS_getAsteroids()[number].velocity.u.values[0] = RS_randRange(zones[zone].min_speed, zones[zone].max_speed);
            if ((RS_randInt() & 0xff) < 128)
                RS_getAsteroids()[number].velocity.u.values[0] = -RS_getAsteroids()[number].velocity.u.values[0];
            RS_getAsteroids()[number].velocity.u.values[1] = RS_randRange(zones[zone].min_speed, zones[zone].max_speed);
            if ((RS_randInt() & 0xff) < 128)
                RS_getAsteroids()[number].velocity.u.values[1] = -RS_getAsteroids()[number].velocity.u.values[1];
            RS_getAsteroids()[number].velocity.u.values[2] = RS_randRange(zones[zone].min_speed, zones[zone].max_speed);
            if ((RS_randInt() & 0xff) < 128)
                RS_getAsteroids()[number].velocity.u.values[2] = -RS_getAsteroids()[number].velocity.u.values[2];
            RS_getAsteroids()[number].velocity.RS_setSum(RS_getAsteroids()[number].velocity, zones[zone].drift);
            RS_getAsteroids()[number].is_seen = 0;
            RS_getAsteroids()[number].speed = RS_vec3Length(&RS_getAsteroids()[number].velocity);
            RS_getAsteroids()[number].axis.u.values[0] = RS_randRange(0.0f, 1.0f);
            RS_getAsteroids()[number].axis.u.values[1] = (1.0f - RS_getAsteroids()[number].axis.u.values[0] * RS_getAsteroids()[number].axis.u.values[0])
                * RS_randRange(0.0f, 1.0f);
            RS_getAsteroids()[number].axis.u.values[2] = 1.0f - RS_getAsteroids()[number].axis.u.values[0] * RS_getAsteroids()[number].axis.u.values[0]
                - RS_getAsteroids()[number].axis.u.values[1] * RS_getAsteroids()[number].axis.u.values[1];
            if ((RS_randInt() & 0xff) < 128)
                RS_getAsteroids()[number].axis.u.values[0] = -RS_getAsteroids()[number].axis.u.values[0];
            if ((RS_randInt() & 0xff) < 128)
                RS_getAsteroids()[number].axis.u.values[1] = -RS_getAsteroids()[number].axis.u.values[1];
            if ((RS_randInt() & 0xff) < 128)
                RS_getAsteroids()[number].axis.u.values[2] = -RS_getAsteroids()[number].axis.u.values[2];
            RS_getAsteroids()[number].rotation[2].u.values[0] = 0.0f;
            RS_getAsteroids()[number].rotation[2].u.values[1] = 0.0f;
            RS_getAsteroids()[number].rotation[2].u.values[2] = 1.0f;
            RS_getAsteroids()[number].rotation[1].u.values[0] = 0.0f;
            RS_getAsteroids()[number].rotation[1].u.values[1] = 1.0f;
            RS_getAsteroids()[number].rotation[1].u.values[2] = 0.0f;
            RS_getAsteroids()[number].rotation[0].u.values[0] = 1.0f;
            RS_getAsteroids()[number].rotation[0].u.values[1] = 0.0f;
            RS_getAsteroids()[number].rotation[0].u.values[2] = 0.0f;
            RS_getAsteroids()[number].turn_speed = RS_randRange(zones[zone].min_turn_speed / game_frame_rate,
                                                                zones[zone].max_turn_speed / game_frame_rate);
            RS_getAsteroids()[number].state = ASTEROID_THERE;
            if (!zones[zone].is_mines)
                RS_getAsteroids()[number].model = model;
            else
                RS_getAsteroids()[number].model = mine_model;
            RS_getAsteroids()[number].opacity = 255;
            RS_getAsteroids()[number].scale = RS_randRange(zones[zone].min_scale, zones[zone].max_scale);
            RS_getAsteroids()[number].health = models[RS_getAsteroids()[number].model].health[0];
            if (!zones[zone].is_mines)
                RS_getAsteroids()[number].generation = 0;
            else
                RS_getAsteroids()[number].generation = 2; // mines don't break into parts
            RS_getAsteroids()[number].group = next_group;
            RS_getAsteroids()[number].zone = zone;
            RS_getAsteroids()[number].distance = 0.0f;
            if (next_group == ASTEROID_GROUP_COUNT - 1)
                next_group = 0;
            else
                next_group++;
            RS_octreeAdd(number, &RS_getAsteroids()[number], models[RS_getAsteroids()[number].model].radius * RS_getAsteroids()[number].scale);
            if (!zones[zone].is_mines && i >= next_model_at) { // the models take turns, each one for a part of the asteroids
                model++;
                next_model_at += zones[zone].count / model_count;
                if (model >= model_count)
                    model = 0;
                if (model == mine_model)
                    model++;
                if (model >= model_count)
                    model = 0;
            }
        }
        first += i;
    }
    RS_octreePack();
}

// Moves the large asteroids of a level, once per frame. Mines explode when a player comes close. Those that a camera sees break when they fly into
// another one or into an object of the type GRP_AI. The others are moved in groups, one group in each frame.
void AsteroidField::RS_update(float seconds)
{
    if (is_reset) {
        is_reset = 0;
        RS_octreeFree();
        RS_fillZones();
    }

    int seen_group = group & (ASTEROID_GROUP_COUNT / 4 - 1); // four of the groups
    const float group_frames = ASTEROID_GROUP_COUNT; // that is how long it takes until each group that is out of view had its turn

    for (int i = 0; i < asteroid_count; i++) {
        unsigned int player;

        if (RS_getAsteroids()[i].state == ASTEROID_THERE || RS_getAsteroids()[i].state == ASTEROID_LEAVING) {
            if (RS_getAsteroids()[i].is_seen) {
                if (RS_getAsteroids()[i].model != mine_model) {
                    Quaternion rotation;

                    RS_quatFromAxisDeg(&rotation, &RS_getAsteroids()[i].axis, RS_getAsteroids()[i].turn_speed * seconds * game_frame_rate);
                    RS_vec3RotateByQuat(&RS_getAsteroids()[i].rotation[2], &RS_getAsteroids()[i].rotation[2], &rotation);
                    RS_vec3RotateByQuat(&RS_getAsteroids()[i].rotation[1], &RS_getAsteroids()[i].rotation[1], &rotation);
                    RS_vec3Cross(&RS_getAsteroids()[i].rotation[0], &RS_getAsteroids()[i].rotation[1], &RS_getAsteroids()[i].rotation[2]);
                }

                Vec3 way; // to the nearest player
                float nearest = 1e10f; // its distance squared
                R3Object *nearest_object = 0;

                for (player = 0; player < player_manager->RS_getCount(); player++) {
                    R3Object *object = player_manager->RS_getObject(player);

                    if (object) {
                        Vec3 difference;

                        difference.RS_setDifference(object->transform.position, RS_getAsteroids()[i].position);

                        float distance = difference.RS_lengthSquared();

                        if (distance < nearest) {
                            nearest_object = object;
                            nearest = distance;
                            way = difference;
                        }
                    }
                }
                if (RS_getAsteroids()[i].model == mine_model && nearest < mine_distance_squared) {
                    Vec3 direction;
                    Transform transform;
                    Message message;

                    RS_fxSpawnExplo(NO_HANDLE, &RS_getAsteroids()[i].position,
                        models[RS_getAsteroids()[i].model].radius * RS_getAsteroids()[i].scale,
                        models[RS_getAsteroids()[i].model].radius * RS_getAsteroids()[i].scale, RS_randFloatMax(0.5f) + 2.0f, 0.0f, 0.0f, true, true);
                    transform.position = RS_getAsteroids()[i].position;
                    transform.rotation[2] = RS_getAsteroids()[i].rotation[2];
                    transform.speed = RS_getAsteroids()[i].speed;
                    RS_eventPlayAtPlace(&transform, "asteroid_xplo");
                    RS_octreeRemove(i);
                    RS_getAsteroids()[i].state = ASTEROID_GONE;
                    if (VecNormalize(&direction, &way) < 0.9f) {
                        direction.u.values[0] = 0.0f;
                        direction.u.values[1] = 0.0f;
                        direction.u.values[2] = 1.0f;
                    }
                    message.RS_setHit(NO_HANDLE, 0, NO_HANDLE, 0, mine_damage, &direction, 0);
                    RS_objectSendMessage(&message, nearest_object);
                    continue;
                }
                if (seen_group == RS_getAsteroids()[i].group >> 2) {
                    Vec3 direction;
                    GroundHit hit;
                    float speed = VecNormalize(&direction, &RS_getAsteroids()[i].velocity);

                    if (speed < 0.9f) {
                        direction.u.values[0] = 0.0f;
                        direction.u.values[1] = 0.0f;
                        direction.u.values[2] = 1.0f;
                        speed = 1.0f;
                    }
                    searching_asteroid = i;
                    if (RS_sweepHitsAsteroids(&RS_getAsteroids()[i].position, &direction, speed * seconds,
                            models[RS_getAsteroids()[i].model].radius * RS_getAsteroids()[i].scale * 0.9f, RAY_WATER, &hit)) {
                        // Works out how fast two balls that lose no energy would be then, along the line between them. They only get half of that change, so
                        // that afterwards both are equally fast along this line. At the end the one whose turn it is breaks.
                        Vec3 normal;
                        int numbers[2];
                        float masses[2];
                        float speeds[2]; // along the line
                        float new_speeds[2];
                        int j;

                        numbers[0] = i;
                        numbers[1] = hit.hit_id;
                        normal.RS_setDifference(RS_getAsteroids()[hit.hit_id].position, RS_getAsteroids()[i].position);
                        RS_vec3Normalize(&normal);
                        for (j = 0; j < 2; j++) {
                            masses[j] = models[RS_getAsteroids()[numbers[j]].model].radius * RS_getAsteroids()[numbers[j]].scale;

                            masses[j] = masses[j] * masses[j] * masses[j];

                            float share = RS_getAsteroids()[numbers[j]].velocity.RS_dot(normal);
                            float length = RS_vec3Length(&RS_getAsteroids()[numbers[j]].velocity);

                            if (length > 0.01f)
                                share /= length;
                            speeds[j] = RS_vec3Length(&RS_getAsteroids()[numbers[j]].velocity) * share;
                        }

                        int is_leaving = 0; // whether they fly away from each other already

                        if (speeds[0] > 0.0f && speeds[1] > 0.0f)
                            is_leaving = speeds[0] < speeds[1];
                        if (speeds[0] < 0.0f && speeds[1] < 0.0f && speeds[0] < speeds[1])
                            is_leaving = 1;
                        if (speeds[0] < 0.0f && speeds[1] > 0.0f)
                            is_leaving = 1;
                        if (!is_leaving) {
                            Vec3 pushes[2];
                            Vec3 axis;
                            Quaternion rotation;
                            Quaternion old_rotation;

                            new_speeds[0] = speeds[0] * (masses[0] - masses[1]) / (masses[0] + masses[1])
                                + speeds[1] * (2.0f * masses[1]) / (masses[0] + masses[1]);
                            new_speeds[1] = speeds[1] * (masses[1] - masses[0]) / (masses[0] + masses[1])
                                + speeds[0] * (2.0f * masses[0]) / (masses[0] + masses[1]);
                            pushes[0].RS_setScaled(normal, (new_speeds[0] - speeds[0]) * 0.5f);
                            pushes[1].RS_setScaled(normal, (new_speeds[1] - speeds[1]) * 0.5f);
                            RS_getAsteroids()[numbers[0]].velocity.RS_setSum(RS_getAsteroids()[numbers[0]].velocity, pushes[0]);
                            RS_getAsteroids()[numbers[1]].velocity.RS_setSum(RS_getAsteroids()[numbers[1]].velocity, pushes[1]);
                            RS_getAsteroids()[numbers[0]].speed = RS_vec3Length(&RS_getAsteroids()[numbers[0]].velocity);
                            RS_getAsteroids()[numbers[1]].speed = RS_vec3Length(&RS_getAsteroids()[numbers[1]].velocity);
                            // UNUSED: this sound is switched off.
                            if (0) {
                                Transform transform;

                                transform.position = RS_getAsteroids()[i].position;
                                transform.rotation[2] = RS_getAsteroids()[i].rotation[2];
                                transform.speed = RS_getAsteroids()[i].speed;
                                RS_eventPlayAtPlace(&transform, "asteroid_bump");
                            }
                            for (j = 0; j < 2; j++) {
                                RS_vec3Cross(&axis, &normal, &RS_getAsteroids()[numbers[j ^ 1]].velocity);

                                float angle = masses[j ^ 1] * 0.01f / masses[j] * RS_vec3Length(&axis);

                                if (angle > 2.0f)
                                    angle = 2.0f;
                                RS_quatFromAxisDeg(&rotation, &axis, angle);
                                RS_quatFromAxisDeg(&old_rotation, &RS_getAsteroids()[numbers[j]].axis, RS_getAsteroids()[numbers[j]].turn_speed);
                                RS_quatMult(&rotation, &rotation, &old_rotation);
                                RS_getAsteroids()[numbers[j]].turn_speed = RS_toDegrees(RS_quatToAxisRad(&RS_getAsteroids()[numbers[j]].axis,
                                    &rotation));
                                if (RS_getAsteroids()[numbers[j]].turn_speed > MAX_ASTEROID_TURN_SPEED)
                                    RS_getAsteroids()[numbers[j]].turn_speed = MAX_ASTEROID_TURN_SPEED;
                                normal.RS_setNegative(normal);
                            }
                            RS_damage(i, RS_getAsteroids()[i].health, NO_HANDLE, NO_HANDLE, 0);
                            continue;
                        }
                    }

                    Vec3 ahead;
                    GroundHit ground_hit;

                    ahead = RS_getAsteroids()[i].rotation[2];
                    RS_vec3Normalize(&ahead);
                    if (RS_collideSweep(&RS_getAsteroids()[i].position, &ahead, 0.1f,
                            models[RS_getAsteroids()[i].model].radius * RS_getAsteroids()[i].scale, RAY_OBJECTS, &ground_hit, asteroid_target_types, 1, 0, 0)) {
                        RS_damage(i, RS_getAsteroids()[i].health, NO_HANDLE, NO_HANDLE, 0);
                        continue;
                    }
                }
                RS_move(i, nearest, &way, seconds);
                if (RS_getAsteroids()[i].state != ASTEROID_LEAVING) {
                    if (RS_getAsteroids()[i].opacity != 255) {
                        int opacity = RS_getAsteroids()[i].opacity + (int)(seconds * 255.0f);

                        if (opacity > 255)
                            opacity = 255;
                        RS_getAsteroids()[i].opacity = opacity;
                    }
                } else if (RS_getAsteroids()[i].opacity) {
                    int opacity = RS_getAsteroids()[i].opacity - (int)(seconds * 255.0f);

                    if (opacity < 0)
                        opacity = 0;
                    RS_getAsteroids()[i].opacity = opacity;
                }
            } else if (group == RS_getAsteroids()[i].group) {
                Vec3 way;
                float nearest = 1e10f;

                for (player = 0; player < player_manager->RS_getCount(); player++) {
                    R3Object *object = player_manager->RS_getObject(0); // BUG: always the first player

                    if (object) {
                        Vec3 difference;

                        difference.RS_setDifference(object->transform.position, RS_getAsteroids()[i].position);

                        float distance = difference.RS_lengthSquared();

                        if (distance < nearest) {
                            nearest = distance;
                            way = difference;
                        }
                    }
                }
                RS_move(i, nearest, &way, seconds * group_frames);
                if (RS_getAsteroids()[i].state != ASTEROID_LEAVING)
                    RS_getAsteroids()[i].opacity = 255;
                else
                    RS_getAsteroids()[i].opacity = 0;
            }
        } else if (RS_getAsteroids()[i].state == ASTEROID_WAITING) {
            if (zones[RS_getAsteroids()[i].zone].flag > 0 && RS_isFlagSet(zones[RS_getAsteroids()[i].zone].flag))
                RS_getAsteroids()[i].state = ASTEROID_THERE;
        }
    }
    searching_asteroid = -1;
    if (group == ASTEROID_GROUP_COUNT - 1)
        group = 0;
    else
        group++;
}

// Moves a large asteroid for some time. If a player is near, one with a homing model turns towards him. Mines only move while a player is that near. The others
// get faster or slower on their way through the zone, and one that has left the area fades out and comes in again on the other side.
void AsteroidField::RS_move(int asteroid, float distance_squared, Vec3 *way_to_player, float seconds)
{
    if (zones[asteroid_field->asteroids[asteroid].zone].homing_turn_speed != 0.0f
        && distance_squared < zones[asteroid_field->asteroids[asteroid].zone].homing_distance_squared
        && models[asteroid_field->asteroids[asteroid].model].flags & ASTEROID_MODEL_IS_HOMING) {
        Vec3 axis;
        Vec3 direction;
        float speed = VecNormalize(&direction, &asteroid_field->asteroids[asteroid].velocity);

        if (speed != 0.0f && RS_vec3Normalize(way_to_player) > 0.0f) {
            Quaternion rotation;

            RS_vec3Cross(&axis, &direction, way_to_player);

            float angle = RS_acos(direction.RS_dot(*way_to_player));
            float max_angle = zones[asteroid_field->asteroids[asteroid].zone].homing_turn_speed * seconds;

            angle = RS_abs(angle) < max_angle ? angle : angle >= 0.0f ? max_angle : -max_angle;
            RS_quatFromAxisRad(&rotation, &axis, angle);
            RS_vec3RotateByQuat(&direction, &direction, &rotation);
            asteroid_field->asteroids[asteroid].velocity.RS_setScaled(direction, speed);
        }
    }

    float step; // how far it is on its way through the zone, from 0 to 1; then for how many seconds it moves
    float low; // these two are for KEEP_IN_AREA
    float high;

    if (asteroid_field->asteroids[asteroid].model == mine_model
        && distance_squared >= zones[asteroid_field->asteroids[asteroid].zone].homing_distance_squared)
        return;
    if (asteroid_field->asteroids[asteroid].model != mine_model) {
        const AsteroidZone &zone = zones[asteroid_field->asteroids[asteroid].zone];

        step = (asteroid_field->asteroids[asteroid].position.u.values[2] - zone.center.u.values[2] + zone.half_size.u.values[2])
            / (zone.half_size.u.values[2] + zone.half_size.u.values[2]);
        if (step < zone.start_share)
            step = zone.start_speed_scale;
        // BUG: there is no else, so before start_share the scale that step has now is taken for a share of the way.
        if (step > zone.end_share)
            step = zone.end_speed_scale;
        else
            step = (step - zone.start_share) / (zone.end_share - zone.start_share) * (zone.end_speed_scale
                - zone.start_speed_scale) + zone.start_speed_scale;
        step *= seconds;
    } else
        step = seconds;
    RS_getAsteroids()[asteroid].position.RS_setAlong(RS_getAsteroids()[asteroid].position, RS_getAsteroids()[asteroid].velocity, step);
    if (asteroid_field->asteroids[asteroid].model != mine_model) {
        KEEP_IN_AREA(0)
        KEEP_IN_AREA(1)
        KEEP_IN_AREA(2)
    }
    RS_octreeMove(asteroid);
}

// Draws the large asteroids as models, which get simpler with the distance. Only mines become points further away. The list goes through the locked cache in
// blocks. BUG: the last block is not copied back, so is_seen and distance of the asteroids in it stay as they were.
void AsteroidField::RS_draw()
{
    Matrix34 matrix;
    Transform unused;
    unsigned short *points = ASTEROID_CACHE->points;
    unsigned char *alphas = ASTEROID_CACHE->alphas;
    int point_count = 0;
    int i = 0;
    int half = 0;

    DCFlushRange(asteroids, asteroid_count * sizeof(Asteroid));
    LCQueueWait(0);
    fn_80021BA0(ASTEROID_CACHE->halves[0], asteroids, sizeof(ASTEROID_CACHE->halves[0]));

    ViewCamera *camera = current_view->camera;
    Matrix34 &view_matrix = camera->view_matrix[0];
    float model_end = RS_viewGetCount() == 1 ? -5000.0f : -2000.0f; // from there on mines are points

    while (i < asteroid_count) {
        int end = i + CACHED_ASTEROIDS;
        int next = end;
        Asteroid *current;

        half ^= 1;
        if (end > asteroid_count)
            end = asteroid_count;
        LCQueueWait(0);
        if (half) {
            if (i)
                fn_80021C4C(&asteroids[i - CACHED_ASTEROIDS], ASTEROID_CACHE->halves[1], sizeof(ASTEROID_CACHE->halves[1]));
            if (end < asteroid_count)
                fn_80021BA0(ASTEROID_CACHE->halves[1], &asteroids[next], sizeof(ASTEROID_CACHE->halves[1]));
        } else {
            fn_80021C4C(&asteroids[i - CACHED_ASTEROIDS], ASTEROID_CACHE->halves[0], sizeof(ASTEROID_CACHE->halves[0]));
            if (end < asteroid_count)
                fn_80021BA0(ASTEROID_CACHE->halves[0], &asteroids[next], sizeof(ASTEROID_CACHE->halves[0]));
        }
        current = half ? ASTEROID_CACHE->halves[0] : ASTEROID_CACHE->halves[1];
        for (int j = 0; i < end; i++, j++) {
            Asteroid *asteroid = &current[j];

            if (asteroid->state == ASTEROID_GONE)
                continue;
            if (is_new_picture) {
                asteroid->is_seen = 0;
                asteroid->distance = -9000.0f;
            }

            float depth = view_matrix[2][0] * asteroid->position.u.values[0] + view_matrix[2][1] * asteroid->position.u.values[1]
                + view_matrix[2][2] * asteroid->position.u.values[2] + view_matrix[2][3];
            float scale = asteroid->scale;
            float radius = models[asteroid->model].radius * scale;
            float reach = asteroid->speed * frame_seconds * ASTEROID_GROUP_COUNT + radius; // how far it can get until all groups had their turn

            if (depth >= reach || depth < -(camera->far_distance + reach) || !RS_sphereInView(&asteroid->position, reach, &camera->planes))
                continue;
            asteroid->is_seen = 1;
            if (depth >= radius || depth < -(camera->far_distance + radius) || !RS_sphereInView(&asteroid->position, radius, &camera->planes))
                continue;
            if (is_new_picture || depth > asteroid->distance)
                asteroid->distance = depth;
            matrix[0][0] = asteroid->rotation[0].u.values[0] * scale;
            matrix[1][0] = asteroid->rotation[0].u.values[1] * scale;
            matrix[2][0] = asteroid->rotation[0].u.values[2] * scale;
            matrix[0][1] = asteroid->rotation[1].u.values[0] * scale;
            matrix[1][1] = asteroid->rotation[1].u.values[1] * scale;
            matrix[2][1] = asteroid->rotation[1].u.values[2] * scale;
            matrix[0][2] = asteroid->rotation[2].u.values[0] * scale;
            matrix[1][2] = asteroid->rotation[2].u.values[1] * scale;
            matrix[2][2] = asteroid->rotation[2].u.values[2] * scale;
            matrix[0][3] = asteroid->position.u.values[0];
            matrix[1][3] = asteroid->position.u.values[1];
            matrix[2][3] = asteroid->position.u.values[2];

            // Far away it fades in, over the last 160 that the camera sees.
            float fade_start = radius - camera->far_distance;
            float fade_end = fade_start + 160.0f;

            if (depth < fade_start)
                continue;
            if (asteroid->model != mine_model) {
                unsigned char full_opacity = asteroid->opacity;
                unsigned char opacity;

                if (depth < fade_end)
                    opacity = (unsigned char)(full_opacity * (depth - fade_start) / (fade_end - fade_start));
                else
                    opacity = full_opacity;

                int detail = (int)(depth * -0.001f);

                if (detail < 0)
                    detail = 0;
                else if (detail > models[asteroid->model].detail_count - 1)
                    detail = models[asteroid->model].detail_count - 1;

                // Where a simpler model begins, it fades in over a distance of 200, and then the better one before it fades out over another 200.
                float missing_share; // how much of the model is not there yet
                float better_share = 0.0f; // how much of the better one is still there

                if (detail != 0 && depth > detail * -1000.0f - 200.0f)
                    missing_share = (depth - (detail * -1000.0f - 200.0f)) * 0.005f;
                else
                    missing_share = 0.0f;
                if (detail > 0) {
                    if (depth > detail * -1000.0f - 400.0f) {
                        better_share = (depth - (detail * -1000.0f - 400.0f)) * 0.005f;
                        if (better_share > 1.0f)
                            better_share = 1.0f;
                    } else {
                        better_share = 0.0f;
                    }
                }
                if (missing_share == 0.0f) {
                    RS_modelInstanceSetOpacity(models[asteroid->model].details[detail], (unsigned char)(opacity * (1.0f - missing_share)));
                    RS_modelInstanceDraw(models[asteroid->model].details[detail], 0, 0, matrix, ASTEROID_DRAW_FLAGS, 0.0f, 0);
                    if (detail > 0 && better_share != 0.0f) {
                        RS_modelInstanceSetOpacity(models[asteroid->model].details[detail - 1], (unsigned char)(opacity * better_share));
                        RS_modelInstanceDraw(models[asteroid->model].details[detail - 1], 0, 0, matrix, ASTEROID_DRAW_FLAGS, 0.0f, 0);
                    }
                } else {
                    if (detail > 0 && better_share != 0.0f) {
                        RS_modelInstanceSetOpacity(models[asteroid->model].details[detail - 1], (unsigned char)(opacity * better_share));
                        RS_modelInstanceDraw(models[asteroid->model].details[detail - 1], 0, 0, matrix, ASTEROID_DRAW_FLAGS, 0.0f, 0);
                    }
                    RS_modelInstanceSetOpacity(models[asteroid->model].details[detail], (unsigned char)(opacity * (1.0f - missing_share)));
                    RS_modelInstanceDraw(models[asteroid->model].details[detail], 0, 0, matrix, ASTEROID_DRAW_FLAGS, 0.0f, 0);
                }
            } else if (depth < model_end) {
                if (point_count < MAX_ASTEROID_POINTS && depth >= -9000.0f) {
                    unsigned char alpha;

                    if (depth < -8000.0f)
                        alpha = (unsigned char)((depth + 9000.0f) * 0.05f);
                    else {
                        float share = (depth + 8000.0f) * 205.0f;

                        alpha = (unsigned char)(1.0f / (model_end + 8000.0f) * share) + 50;
                    }
                    points[point_count] = i;
                    alphas[point_count] = alpha;
                    point_count++;
                }
            } else {
                int detail = depth <= -200.0f ? 1 : 0;

                RS_modelInstanceSetOpacity(models[asteroid->model].details[detail], 255);
                RS_modelInstanceDraw(models[asteroid->model].details[detail], 0, 0, matrix, ASTEROID_DRAW_FLAGS, 0.0f, 0);
            }
        }
    }

    if (point_count) {
        Material material;

        RS_memClear(&material, sizeof(material));
        material.kind = MATERIAL_KIND_PLAIN;
        material.flags = MATERIAL_BLENDED | MATERIAL_HAS_VERTEX_ALPHA;
        material.color.r = 240;
        material.color.g = 240;
        material.color.b = 240;
        material.color.a = 255;
        RS_materialPrepareDraw(0);
        RS_lightsUseGlobal();
        RS_materialSetupDraw(&material, &material.color, 1, 0, 0, 0, 0.0f, 0);
        GXSetCurrentMtx(POSITION_MATRIX_0);
        GXLoadPosMtxImm(view_matrix, POSITION_MATRIX_0);
        GXLoadNrmMtxImm(view_matrix, POSITION_MATRIX_0);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_DIRECTLY);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_NORMAL, NORMAL_ALONE, NUMBER_S8, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA8, 0);
        GXSetPointSize(6, LINE_TEXTURE_SAME); // in sixths of a pixel
        GXSetClipMode(CLIPPING_ON);
        GXBegin(PRIMITIVE_POINTS, 0, (u16)point_count);
        for (i = 0; i < point_count; i++) {
            RS_writePosition(asteroid_field->asteroids[points[i]].position.u.values[0], asteroid_field->asteroids[points[i]].position.u.values[1],
                asteroid_field->asteroids[points[i]].position.u.values[2]);
            RS_writeNormal(0, 1, 0);
            RS_writeColor(0, 0, 0, alphas[i]);
        }
        fn_7F63965C(CHANNEL_ALPHA_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE); // no longer the alpha of the vertices
    }
    is_new_picture = 0;
}

// Finds the large asteroids near a line in a node of the octree and adds their numbers to a list, each one once.
void RS_octreeFindNearLine(const Vec3 *start, const Vec3 *direction, float length, float radius, int max, unsigned short *result, int *count,
    const AsteroidField *field, const OctreeNode *node, const Vec3 *center, float half_size)
{
    Vec3 low;
    Vec3 high;
    GroundHit hit;
    Vec3 child_center;
    BoxHit box_hit;

    if (!node)
        return;
    if (!node->has_children) {
        for (int i = 0; i < node->u.leaf.count; i++) {
            const int *asteroids = node->u.leaf.asteroids;

            float ball_radius = field->models[asteroid_field->asteroids[asteroids[i]].model].radius * asteroid_field->asteroids[asteroids[i]].scale * 0.8f;

            int is_hit;

            if (radius != 0.0f)
                is_hit = RS_sweepHitsSphere(&hit, start, direction, length, radius,
                                            &asteroid_field->asteroids[asteroids[i]].position, ball_radius, 0);
            else
                is_hit = RS_rayHitsSphere(&hit, start, direction, length, &asteroid_field->asteroids[asteroids[i]].position, ball_radius, 0);
            if (is_hit) {
                int j;

                for (j = 0; j < *count; j++) {
                    if (result[j] == asteroids[i])
                        break;
                }
                if (j == *count) {
                    result[j] = asteroids[i];
                    (*count)++;
                    if (*count >= max)
                        return;
                }
            }
        }
    } else {
        float child_size = half_size * 0.5f;

        for (int i = 0; i < OCTREE_CHILD_COUNT; i++) {
            OCTREE_CHILD_CENTER(child_center, *center, child_size, i)
            OCTREE_SET(low, child_center.u.values[0] - child_size, child_center.u.values[1] - child_size, child_center.u.values[2] - child_size)
            OCTREE_SET(high, child_center.u.values[0] + child_size, child_center.u.values[1] + child_size, child_center.u.values[2] + child_size)
            if (RS_lineHitsBox(start, direction, length, &low, &high, radius, &box_hit)) {
                RS_octreeFindNearLine(start, direction, length, radius, max, result, count, field, node->u.children[i], &child_center, child_size);
                if (*count >= max)
                    return;
            }
        }
    }
}

// Finds the large asteroids in a node of the octree that a ring touches and adds their numbers to a list, each one once.
void RS_octreeFindInRing(const Vec3 *start, const Vec3 *place, const Vec3 *direction, float half_height, float height, int max, float inner_radius,
    unsigned short *result, float outer_radius, int *count, const AsteroidField *field, const OctreeNode *node, float half_size, const Vec3 *center)
{
    static const Vec3 corners[OCTREE_CHILD_COUNT] = {
        {{values: {1.0f, 1.0f, 1.0f}}}, {{values: {1.0f, 1.0f, -1.0f}}}, {{values: {1.0f, -1.0f, 1.0f}}}, {{values: {1.0f, -1.0f, -1.0f}}},
        {{values: {-1.0f, 1.0f, 1.0f}}}, {{values: {-1.0f, 1.0f, -1.0f}}}, {{values: {-1.0f, -1.0f, 1.0f}}}, {{values: {-1.0f, -1.0f, -1.0f}}}
    };

    if (!node)
        return;
    if (!node->has_children) {
        for (int i = 0; i < node->u.leaf.count; i++) {
            const int *asteroids = node->u.leaf.asteroids;
            Vec3 difference;
            float radius = field->models[RS_getAsteroids()[asteroids[i]].model].radius * RS_getAsteroids()[asteroids[i]].scale * 0.8f;

            difference.RS_setDifference(RS_getAsteroids()[asteroids[i]].position, *place);

            float along = difference.RS_dot(*direction);

            if (RS_abs(along) - radius > half_height)
                continue;
            difference.RS_setBehind(*place, *direction, along);

            difference.RS_setDifference(RS_getAsteroids()[asteroids[i]].position, difference);

            float distance = RS_vec3Length(&difference);

            if (distance + radius < inner_radius || distance - radius > outer_radius)
                continue;

            int j;

            for (j = 0; j < *count; j++) {
                if (result[j] == asteroids[i])
                    break;
            }
            if (j == *count) {
                result[j] = asteroids[i];
                (*count)++;
                if (*count >= max)
                    return;
            }
        }
    } else {
        for (int i = 0; i < OCTREE_CHILD_COUNT; i++) {
            if (node->u.children[i]) {
                float child_size = half_size * 0.5f;
                Vec3 child_center;
                Vec3 low;
                Vec3 high;
                BoxHit hit;

                child_center.RS_setAlong(*center, corners[i], child_size);
                OCTREE_SET(low, child_center.u.values[0] - child_size, child_center.u.values[1] - child_size, child_center.u.values[2] - child_size)
                OCTREE_SET(high, child_center.u.values[0] + child_size, child_center.u.values[1] + child_size, child_center.u.values[2] + child_size)
                if (RS_lineHitsBox(start, direction, height, &low, &high, outer_radius, &hit))
                    RS_octreeFindInRing(start, place, direction, half_height, height, max, inner_radius, result, outer_radius, count, field,
                        node->u.children[i], child_size, &child_center);
            }
        }
    }
}

// Finds out whether something with a radius that moves along a line hits one of the large asteroids in a node of the octree, and where. length: gets
// shorter with each hit, so that the first one is found.
void RS_octreeSweepHits(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float *length, float radius, const AsteroidField *field,
    const OctreeNode *node, const Vec3 *center, float half_size, int *is_found)
{
    Vec3 low;
    Vec3 high;
    GroundHit new_hit;
    Vec3 child_center;
    BoxHit box_hit;

    if (!node)
        return;
    if (!node->has_children) {
        for (int i = 0; i < node->u.leaf.count; i++) {
            const int *asteroids = node->u.leaf.asteroids;

            if (asteroids[i] == field->searching_asteroid)
                continue;
            float ball_radius = field->models[asteroid_field->asteroids[asteroids[i]].model].radius * asteroid_field->asteroids[asteroids[i]].scale * 0.8f;

            int is_hit;

            if (radius != 0.0f)
                is_hit = RS_sweepHitsSphere(&new_hit, start, direction, *length, radius, &asteroid_field->asteroids[asteroids[i]].position,
                                            ball_radius, 0);
            else
                is_hit = RS_rayHitsSphere(&new_hit, start, direction, *length, &asteroid_field->asteroids[asteroids[i]].position, ball_radius, 0);
            if (is_hit) {
                new_hit.part_volume = 0.0f;
                new_hit.object_volume = 0.0f;
                new_hit.room_model = 0;
                new_hit.position_2 = new_hit.position;
                *hit = new_hit;
                *is_found = 1;
                hit->hit_id = asteroids[i];
                *length *= hit->fraction;
            }
        }
    } else {
        float child_size = half_size * 0.5f;

        for (int i = 0; i < OCTREE_CHILD_COUNT; i++) {
            OCTREE_CHILD_CENTER(child_center, *center, child_size, i)
            OCTREE_SET(low, child_center.u.values[0] - child_size, child_center.u.values[1] - child_size, child_center.u.values[2] - child_size)
            OCTREE_SET(high, child_center.u.values[0] + child_size, child_center.u.values[1] + child_size, child_center.u.values[2] + child_size)
            if (RS_lineHitsBox(start, direction, *length, &low, &high, radius, &box_hit))
                RS_octreeSweepHits(hit, start, direction, length, radius, field, node->u.children[i], &child_center, child_size, is_found);
        }
    }
}

// A large asteroid is hit. If that destroys it, whole ones and large parts break into two or three smaller ones, and in some zones another one comes for
// those that are gone.
void AsteroidField::RS_damage(int asteroid, int damage, int shot_handle, int sender_handle, const Message *message)
{
    if (ASTEROID.state != ASTEROID_GONE) {
        int health = ASTEROID.health - damage;

        if (health <= 0) {
            Transform transform;
            int zone;
            int i;

            RS_transformReset(&transform);
            transform.position = ASTEROID.position;
            transform.rotation[2] = ASTEROID.rotation[2];
            transform.rotation[1] = ASTEROID.rotation[1];
            transform.rotation[0] = ASTEROID.rotation[0];
            transform.speed = ASTEROID.speed;
            RS_eventPlayAtPlace(&transform, "asteroid_xplo");
            // The same in both cases.
            if (message && message->weapon == WEAPON_ID_SONIC_MINE) {
                switch (ASTEROID.generation) {
                case 0:
                    RS_eventPlayAtPlace(&transform, "VFX_asteroidBreakLarge");
                    break;
                case 1:
                    RS_eventPlayAtPlace(&transform, "VFX_asteroidBreakMedium");
                    break;
                default:
                    RS_eventPlayAtPlace(&transform, "VFX_asteroidBreakSmall");
                    break;
                }
            } else {
                switch (ASTEROID.generation) {
                case 0:
                    RS_eventPlayAtPlace(&transform, "VFX_asteroidBreakLarge");
                    break;
                case 1:
                    RS_eventPlayAtPlace(&transform, "VFX_asteroidBreakMedium");
                    break;
                default:
                    RS_eventPlayAtPlace(&transform, "VFX_asteroidBreakSmall");
                    break;
                }
            }
            if (models[ASTEROID.model].data->destroyed_script)
                RS_scriptRunByHandle(models[ASTEROID.model].data->RS_getAddress(models[ASTEROID.model].data->destroyed_script), 1, 0, sender_handle);
            zone = ASTEROID.zone;
            zones[zone].present_count--;
            if (ASTEROID.generation != ASTEROID_GENERATION_COUNT - 1) {
                WObject *shot = RS_handleResolve(shot_handle);
                const Vec3 *forward = shot ? &shot->transform.rotation[2] : &ASTEROID.rotation[2];
                Vec3 side; // where the next part flies
                float angle;
                Transform turned;

                const Vec3 *up = forward->u.values[1] > 0.8f ? &x_vector : &y_vector;

                RS_vec3Cross(&side, forward, up);
                RS_vec3Normalize(&side);

                int part_count = 3;

                if (ASTEROID.generation == 0)
                    part_count = 2;

                float distance = models[ASTEROID.model].radius * ASTEROID.scale * 0.3f;
                int next_group = group + 1;

                if (next_group == ASTEROID_GROUP_COUNT)
                    next_group = 0;

                turned.rotation[2] = ASTEROID.rotation[2];
                turned.rotation[1] = ASTEROID.rotation[1];
                turned.rotation[0] = ASTEROID.rotation[0];
                for (int part = 0; part < part_count; part++) {
                    for (i = 0; i < asteroid_count; i++) {
                        if (PART.state == ASTEROID_GONE) {
                            Vec3 direction;
                            Vec3 axis;
                            Quaternion rotation;
                            Quaternion old_rotation;

                            PART.state = ASTEROID_THERE;
                            PART.position = ASTEROID.position;
                            PART.position.u.values[0] += distance * side.u.values[0];
                            PART.position.u.values[1] += distance * side.u.values[1];
                            PART.position.u.values[2] += distance * side.u.values[2];
                            PART.model = ASTEROID.model;
                            PART.is_seen = ASTEROID.is_seen;
                            PART.opacity = ASTEROID.opacity;
                            PART.scale = ASTEROID.scale * 0.5f;
                            PART.velocity.RS_setAlong(ASTEROID.velocity, side, models[ASTEROID.model].fragment_speed);
                            PART.speed = RS_vec3Length(&PART.velocity);
                            VecNormalize(&direction, &PART.velocity);

                            const Vec3 *up = direction.u.values[1] > 0.8f ? &x_vector : &y_vector;

                            RS_vec3Cross(&axis, &direction, up);
                            RS_quatFromAxisDeg(&rotation, &axis, 2.0f);
                            RS_quatFromAxisDeg(&old_rotation, &ASTEROID.axis, ASTEROID.turn_speed);
                            RS_quatMult(&rotation, &rotation, &old_rotation);
                            PART.turn_speed = RS_toDegrees(RS_quatToAxisRad(&PART.axis, &rotation));
                            if (PART.turn_speed > MAX_ASTEROID_TURN_SPEED)
                                PART.turn_speed = MAX_ASTEROID_TURN_SPEED;
                            RS_mtxRotateLocalAxisDeg(&turned, 1, RS_randFloatMax(360.0f));
                            RS_mtxRotateLocalAxisDeg(&turned, 0, RS_randFloatMax(360.0f));
                            PART.rotation[0] = turned.rotation[0];
                            PART.rotation[1] = turned.rotation[1];
                            PART.rotation[2] = turned.rotation[2];
                            PART.generation = ASTEROID.generation + 1;
                            PART.health = models[PART.model].health[PART.generation];
                            PART.zone = ASTEROID.zone;
                            RS_octreeAdd(i, &PART, models[PART.model].radius * PART.scale);
                            PART.group = next_group;
                            PART.distance = 0.0f;

                            // The next part flies another way, turned by about this angle.
                            angle = 360.0f / part_count;

                            if ((RS_randInt() & 0xff) < 200) {
                                float change = RS_randRange(angle * -0.2f, angle * 0.2f);
                                if (change >= 0.0f)
                                    change += angle * 0.2f;
                                else
                                    change -= angle * 0.2f;
                                angle += change;
                            } else
                                angle += RS_randRange(angle * -0.4f, angle * 0.4f);
                            RS_rotateAroundAxisDeg(side, side, *forward, angle);
                            next_group += ASTEROID_GROUP_COUNT / part_count;
                            if (next_group > ASTEROID_GROUP_COUNT - 1)
                                next_group -= ASTEROID_GROUP_COUNT;
                            zones[ASTEROID.zone].present_count++;
                            break;
                        }
                    }
                }
            }
            RS_octreeRemove(asteroid);
            ASTEROID.state = ASTEROID_GONE;
            if (zones[zone].is_refilled && zones[zone].present_count < zones[zone].count) {
                for (i = 0; i < asteroid_count; i++) {
                    if (PART.state == ASTEROID_GONE) {
                        PART.state = ASTEROID_THERE;
                        // At a corner of the zone.
                        if ((RS_randInt() & 0xff) < 128)
                            PART.position.u.values[0] = zones[zone].center.u.values[0] - zones[zone].half_size.u.values[0];
                        else
                            PART.position.u.values[0] = zones[zone].center.u.values[0] + zones[zone].half_size.u.values[0];
                        if ((RS_randInt() & 0xff) < 128)
                            PART.position.u.values[1] = zones[zone].center.u.values[1] - zones[zone].half_size.u.values[1];
                        else
                            PART.position.u.values[1] = zones[zone].center.u.values[1] + zones[zone].half_size.u.values[1];
                        if ((RS_randInt() & 0xff) < 128)
                            PART.position.u.values[2] = zones[zone].center.u.values[2] - zones[zone].half_size.u.values[2];
                        else
                            PART.position.u.values[2] = zones[zone].center.u.values[2] + zones[zone].half_size.u.values[2];
                        PART.model = ASTEROID.model;
                        PART.is_seen = 0;
                        PART.opacity = 0;
                        PART.scale = RS_randRange(zones[zone].min_scale, zones[zone].max_scale);
                        PART.velocity.u.values[0] = RS_randRange(zones[zone].min_speed, zones[zone].max_speed);
                        if ((RS_randInt() & 0xff) < 128)
                            PART.velocity.u.values[0] = -PART.velocity.u.values[0];
                        PART.velocity.u.values[1] = RS_randRange(zones[zone].min_speed, zones[zone].max_speed);
                        if ((RS_randInt() & 0xff) < 128)
                            PART.velocity.u.values[1] = -PART.velocity.u.values[1];
                        PART.velocity.u.values[2] = RS_randRange(zones[zone].min_speed, zones[zone].max_speed);
                        if ((RS_randInt() & 0xff) < 128)
                            PART.velocity.u.values[2] = -PART.velocity.u.values[2];
                        PART.velocity.RS_setSum(PART.velocity, zones[zone].drift);
                        PART.speed = RS_vec3Length(&PART.velocity);
                        PART.axis = ASTEROID.axis;
                        PART.turn_speed = RS_randRange(zones[zone].min_turn_speed / game_frame_rate, zones[zone].max_turn_speed / game_frame_rate);
                        PART.rotation[2].u.values[0] = 0.0f;
                        PART.rotation[2].u.values[1] = 0.0f;
                        PART.rotation[2].u.values[2] = 1.0f;
                        PART.rotation[1].u.values[0] = 0.0f;
                        PART.rotation[1].u.values[1] = 1.0f;
                        PART.rotation[1].u.values[2] = 0.0f;
                        PART.rotation[0].u.values[0] = 1.0f;
                        PART.rotation[0].u.values[1] = 0.0f;
                        PART.rotation[0].u.values[2] = 0.0f;
                        PART.generation = 0;
                        PART.health = models[PART.model].health[0];
                        PART.zone = ASTEROID.zone;
                        RS_octreeAdd(i, &PART, models[PART.model].radius * PART.scale);
                        PART.group = group;
                        PART.distance = 0.0f;
                        zones[ASTEROID.zone].present_count++;
                        break;
                    }
                }
            }
        } else
            ASTEROID.health = health;
    }
}

// Moves the tracker of a large asteroid to where the asteroid is now, or removes it if the asteroid is gone.
void OBJasteroidTracker::RS_update()
{
    Transform &transform = RS_changeTransform();
    const Asteroid *followed = RS_getAsteroid(asteroid);

    if (frame_seconds <= 0.0f)
        return;
    if (!followed || followed->state != ASTEROID_THERE
        || !(RS_vec3Distance(&followed->position, &position) <= 100.0f)) { // too far for one frame: another one has its number now, or it came in on the other side
        RS_objectRemove(this);
        return;
    }
    position = followed->position;
    transform.position = followed->position;
    transform.rotation[0] = followed->rotation[0];
    transform.rotation[1] = followed->rotation[1];
    transform.rotation[2] = followed->rotation[2];
    transform.velocity.RS_setDifference(transform.position, position); // always 0: position is the new place already
    transform.velocity.RS_scale(1.0f / frame_seconds);
    transform.speed = RS_vec3Length(&transform.velocity);
}

// Looks for the large asteroids in front of a craft twice per second, gives new ones a tracker and removes the trackers of those that are no longer there.
void AsteroidTrackers::RS_update(const Vec3 *start, const Vec3 *direction, float seconds)
{
    if (!count)
        return;
    time_left -= seconds;
    if (time_left > 0.0f)
        return;
    time_left += 0.5f;

    unsigned int found_count = RS_findAsteroids(start, direction, length, count, radius, found);
    unsigned int i, j;

    for (i = 0; i < count; i++) {
        if (items[i].tracker == NO_HANDLE)
            continue;
        if (RS_handleToObject(items[i].tracker)) {
            const TrackedAsteroid *tracked = items;

            for (j = 0; j < found_count; j++) {
                if (found[j] == items[i].asteroid)
                    break;
            }
            if (j < found_count)
                continue;
            RS_objectRemoveByHandle(tracked[i].tracker);
        }
        items[i].tracker = NO_HANDLE;
    }
    for (i = 0; i < found_count; i++) {
        int free_item;

        for (j = 0, free_item = 0; j < count; j++) {
            if (items[j].tracker == NO_HANDLE)
                free_item = j;
            else if (items[j].asteroid == found[i])
                break;
        }
        if (j < count)
            continue;

        OBJasteroidTracker *tracker = new OBJasteroidTracker(GRP_AI);

        tracker->RS_follow(found[i]);
        RS_objectAddType(tracker, type);
        items[free_item].tracker = tracker->handle;
        items[free_item].asteroid = found[i];
    }
}

// Makes the large asteroids of a level.
void RS_asteroidsCreate()
{
    new AsteroidField;
}

// Lets the large asteroids of a level know when something hits them.
void RS_asteroidsListenForHits()
{
    if (asteroid_field && !asteroid_field->RS_isEmpty())
        RS_worldDummyAddHandler(RS_asteroidsTakeHit);
}

// Makes room for the large asteroids of a level and puts them into their zones.
void AsteroidField::RS_makeAsteroids()
{
    asteroids = (Asteroid *)RS_memAlloc(asteroid_count * sizeof(Asteroid), 6);
    if (!asteroids)
        RS_asteroidsFree();
    else
        RS_fillZones();
}

// Moves the large asteroids of a level.
void RS_asteroidsUpdate(float seconds)
{
    if (asteroid_field)
        asteroid_field->RS_update(seconds);
}

// Lets the large asteroids know that a new picture begins.
void RS_asteroidsStartPicture()
{
    if (asteroid_field && !asteroid_field->RS_isEmpty())
        asteroid_field->is_new_picture = 1;
}

// Draws the large asteroids in the view that is drawn now.
void RS_asteroidsDraw()
{
    if (asteroid_field && !asteroid_field->RS_isEmpty())
        asteroid_field->RS_draw();
}

// Frees the large asteroids of a level.
void RS_asteroidsFree()
{
    delete asteroid_field;
}

// Frees the large asteroids, their models and the octree.
AsteroidField::~AsteroidField()
{
    int i, j;

    RS_octreeFree();
    for (i = 0; i < model_count; i++) {
        for (j = 0; j < ASTEROID_DETAIL_COUNT; j++) {
            if (models[i].details[j])
                RS_modelInstanceRemove(models[i].details[j]);
            else
                break;
        }
    }
    for (i = 0; i < 3; i++) {
        if (extra_models[i])
            RS_modelInstanceRemove(extra_models[i]);
    }
    RS_freeZones();
    if (models) {
        RS_memFree(models);
        models = 0;
    }
    asteroid_field = 0;
}

// Frees the zones of the large asteroids and the asteroids in them.
void AsteroidField::RS_freeZones()
{
    if (is_solid) {
        is_solid = 0;
        RS_collideRemoveTest(RS_rayHitsAsteroids, RS_sweepHitsAsteroids);
    }
    RS_freeAsteroids();
    if (zones) {
        RS_memFree(zones);
        zones = 0;
        zone_count = 0;
    }
}

// Frees the large asteroids, but not their zones and models.
void AsteroidField::RS_freeAsteroids()
{
    RS_octreeFree();
    if (asteroids) {
        RS_memFree(asteroids);
        asteroids = 0;
    }
    asteroid_count = 0;
}

// Finds out whether a line hits one of the large asteroids. flags: they only count with RAY_WATER, here and in the next one.
int RS_rayHitsAsteroids(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit)
{
    return RS_sweepHitsAsteroids(start, direction, length, 0.0f, flags, hit);
}

// Finds out whether something with a radius that moves along a line hits one of the large asteroids, and where it hits the first one.
int RS_sweepHitsAsteroids(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    int is_found = 0;
    float whole_length;
    Vec3 center;

    if (!(flags & RAY_WATER))
        return 0;
    whole_length = length;
    center.u.values[0] = 0.0f;
    center.u.values[1] = 0.0f;
    center.u.values[2] = 0.0f;
    if (asteroid_field)
        RS_octreeSweepHits(hit, start, direction, &length, radius, asteroid_field, octree_root, &center, OCTREE_HALF_SIZE, &is_found);
    else
        is_found = 0;
    if (is_found) {
        hit->fraction = length / whole_length;
        hit->object_handle = hit_source.landscape_handle;
        hit->kind = 0;
    }
    return is_found;
}

// Finds the large asteroids near a line, and returns how many there are.
int RS_asteroidsFindNearLine(const Vec3 *start, const Vec3 *direction, float length, int max, float radius, unsigned short *result)
{
    return RS_findAsteroids(start, direction, length, max, radius, result);
}

// Finds the large asteroids that a ring touches, and returns how many there are. The ring lies around a place, at right angles to a direction. A
// sonic mine's blast is such a ring.
int RS_asteroidsFindInRing(unsigned short *result, int max, const Vec3 *place, float inner_radius, float outer_radius, float half_height,
                           const Vec3 *direction)
{
    int count = 0;
    Vec3 center;

    center.u.values[0] = 0.0f;
    center.u.values[1] = 0.0f;
    center.u.values[2] = 0.0f;
    if (asteroid_field) {
        Vec3 start;

        start.RS_setBehind(*place, *direction, half_height);
        RS_octreeFindInRing(&start, place, direction, half_height, half_height + half_height, max, inner_radius, result, outer_radius, &count,
            asteroid_field, octree_root, OCTREE_HALF_SIZE, &center);
    }
    return count;
}

// Returns a large asteroid of the level, or 0 if it is gone.
Asteroid *RS_asteroidsGetExisting(int asteroid)
{
    return asteroid_field ? asteroid_field->RS_getExisting(asteroid) : 0;
}

// The same for RS_asteroidsGetExisting.
Asteroid *AsteroidField::RS_getExisting(int asteroid)
{
    return asteroid_field->asteroids[asteroid].state != ASTEROID_GONE ? &asteroid_field->asteroids[asteroid] : 0;
}

// Damages the large asteroid that a message about a hit is about.
int RS_asteroidsTakeHit(const Message *message)
{
    if (asteroid_field)
        asteroid_field->RS_damage(message->hit->hit_id, message->damage, message->shot_handle, message->sender_handle, message);
    return 0;
}

void OBJtracker::RS_delete()
{
    delete this;
}

void OBJtracker::RS_update()
{
}

void OBJasteroidTracker::RS_delete()
{
    delete this;
}

// Lets an object follow a large asteroid, so that it can be aimed at.
void OBJasteroidTracker::RS_setAsteroid(unsigned short asteroid)
{
    RS_follow(asteroid);
}

// Removes the trackers of a craft for the large asteroids.
AsteroidTrackers::~AsteroidTrackers()
{
    if (items) {
        for (unsigned int i = 0; i < count; i++) {
            if (items[i].tracker != NO_HANDLE)
                RS_objectRemoveByHandle(items[i].tracker);
        }
        delete items;
    }
    if (found)
        delete found;
}

// Makes room for the trackers of a craft for the large asteroids.
void AsteroidTrackers::RS_make(int count, float length, float radius, int type)
{
    this->count = count;
    this->length = length;
    this->radius = radius;
    this->type = type;
    items = new TrackedAsteroid[count];
    found = new unsigned short[count];
    time_left = RS_randFloatMax(0.5f);
    for (unsigned int i = 0; i < this->count; i++)
        items[i].tracker = NO_HANDLE;
}
