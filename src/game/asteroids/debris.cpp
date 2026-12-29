// The dust of an asteroid level: the many small asteroids around each camera.

#include "ai/homing.h"
#include "asteroids/asteroids.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "tiles/tile_map.h"

enum {
    MAX_DUST_POINTS = 3800
};

// What is in the locked cache meanwhile.
struct DustCache {
    short points[MAX_DUST_POINTS]; // which asteroids are drawn as points
    unsigned char alphas[MAX_DUST_POINTS];
};

#define DUST_CACHE ((DustCache *)0xe0000000) // in the locked cache

// Of a place in the view of the camera: moves the coordinate towards the middle of the picture, but not over it.
#define MOVE_INWARDS(value, distance) \
    if (value > 0.0f) { \
        value -= distance; \
        if (value < 0.0f) \
            value = 0.0f; \
    } else { \
        value += distance; \
        if (value > 0.0f) \
            value = 0.0f; \
    }

// The next layer of cells along an axis, and the one before. The layers go around: the first one comes after the last one.
#define LAYER_AHEAD(result, layer) \
    result = layer + 1; \
    if (result == DUST_SIDE_CELLS) \
        result = 0;

#define LAYER_BACK(result, layer) \
    result = layer - 1; \
    if (result < 0) \
        result = DUST_SIDE_CELLS - 1;

// Constructor of the dust of an asteroid level: takes the models and the zones from the level data. A level without them has no dust, and then the object
// deletes itself.
AsteroidDust::AsteroidDust()
{
    int handle;
    int i;
    L3DasteroidBox *box;
    L3DasteroidBall *ball;

    models = 0;
    zones = 0;
    views = 0;
    model_count = 0;
    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_MODEL)
        if (((L3DasteroidModel *)RS_l3dFromHandle(handle))->use == ASTEROID_USE_DUST)
            model_count++;
    if (model_count) {
        asteroid_dust = this;
        models = (DustModel *)RS_memAlloc(model_count * sizeof(DustModel), 0);
        if (models) {
            i = 0;
            FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_MODEL) {
                L3DasteroidModel *l3d_obj = (L3DasteroidModel *)RS_l3dFromHandle(handle);

                if (l3d_obj->use == ASTEROID_USE_DUST) {
                    Sphere sphere;

                    models[i].model = (int)RS_miniInstanceCreate(l3d_obj->model_name, 0);
                    RS_modelInstanceGetLocalSphere(models[i].model, &sphere);
                    models[i].radius = sphere.radius;

                    float distance = RS_abs(sphere.center.u.values[0]);

                    if (RS_abs(sphere.center.u.values[1]) > distance)
                        distance = RS_abs(sphere.center.u.values[1]);
                    if (RS_abs(sphere.center.u.values[2]) > distance)
                        distance = RS_abs(sphere.center.u.values[2]);
                    models[i].radius += distance;
                    i++;
                }
            }

            zone_count = 0;
            FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_BALL) {
                ball = (L3DasteroidBall *)RS_l3dFromHandle(handle);

                if (ball && ball->use == ASTEROID_ZONE_DUST)
                    zone_count++;
            }
            FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_BOX) {
                box = (L3DasteroidBox *)RS_l3dFromHandle(handle);

                if (box && box->use == ASTEROID_ZONE_DUST)
                    zone_count++;
            }
            asteroid_count = 0;
            if (zone_count) {
                zones = (DustZone *)RS_memAlloc(zone_count * sizeof(DustZone), 0);
                if (zones) {
                    i = 0;
                    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_BALL) {
                        ball = (L3DasteroidBall *)RS_l3dFromHandle(handle);

                        if (ball->use == ASTEROID_ZONE_DUST) {
                            zones[i].half_size.u.values[0] = ball->radius;
                            zones[i].half_size.u.values[1] = ball->radius;
                            zones[i].half_size.u.values[2] = ball->radius;
                            zones[i].count = ball->count;
                            zones[i].center.u.values[0] = ball->position.u.values[0];
                            zones[i].center.u.values[1] = ball->position.u.values[1];
                            zones[i].center.u.values[2] = ball->position.u.values[2];
                            asteroid_count += zones[i].count;
                            zones[i].shape = DUST_ZONE_BALL;
                            zones[i].min_speed = ball->min_speed;
                            zones[i].max_speed = ball->max_speed;
                            zones[i].min_turn_speed = ball->min_turn_speed;
                            zones[i].max_turn_speed = ball->max_turn_speed;
                            zones[i].min_scale = ball->min_scale;
                            zones[i].max_scale = ball->max_scale;
                            zones[i].flag = RS_getFlagNumber(ball->flag);
                            i++;
                        }
                    }
                    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_BOX) {
                        box = (L3DasteroidBox *)RS_l3dFromHandle(handle);

                        if (box->use == ASTEROID_ZONE_DUST) {
                            zones[i].half_size = box->size;
                            zones[i].count = box->count;
                            zones[i].center.u.values[0] = box->position.u.values[0];
                            zones[i].center.u.values[1] = box->position.u.values[1];
                            zones[i].center.u.values[2] = box->position.u.values[2];
                            asteroid_count += zones[i].count;
                            zones[i].shape = DUST_ZONE_BOX;
                            zones[i].min_speed = box->min_speed;
                            zones[i].max_speed = box->max_speed;
                            zones[i].min_turn_speed = box->min_turn_speed;
                            zones[i].max_turn_speed = box->max_turn_speed;
                            zones[i].min_scale = box->min_scale;
                            zones[i].max_scale = box->max_scale;
                            zones[i].flag = RS_getFlagNumber(box->flag);
                            i++;
                        }
                    }
                } else {
                    delete this;
                    return;
                }
            } else {
                delete this;
                return;
            }
        } else {
            delete this;
            return;
        }
    } else {
        delete this;
        return;
    }
    RS_makeViews();
}

// Works out how many asteroids one cell of the dust can have at most, and makes the cells for each view.
void AsteroidDust::RS_makeViews()
{
    Vec3 low;
    Vec3 high;
    int i;
    int has_bounds; // whether low and high have something in them

    max_cell_count = 0;
    has_bounds = 0;
    for (i = 0; i < zone_count; i++) {
        if (!has_bounds) {
            low.RS_setDifference(zones[i].center, zones[i].half_size);
            high.RS_setSum(zones[i].center, zones[i].half_size);
            has_bounds = 1;
        } else {
            if (zones[i].center.u.values[0] - zones[i].half_size.u.values[0] < low.u.values[0])
                low.u.values[0] = zones[i].center.u.values[0] - zones[i].half_size.u.values[0];
            if (zones[i].center.u.values[1] - zones[i].half_size.u.values[1] < low.u.values[1])
                low.u.values[1] = zones[i].center.u.values[1] - zones[i].half_size.u.values[1];
            if (zones[i].center.u.values[2] - zones[i].half_size.u.values[2] < low.u.values[2])
                low.u.values[2] = zones[i].center.u.values[2] - zones[i].half_size.u.values[2];
            if (zones[i].center.u.values[0] + zones[i].half_size.u.values[0] > high.u.values[0])
                high.u.values[0] = zones[i].center.u.values[0] + zones[i].half_size.u.values[0];
            if (zones[i].center.u.values[1] + zones[i].half_size.u.values[1] > high.u.values[1])
                high.u.values[1] = zones[i].center.u.values[1] + zones[i].half_size.u.values[1];
            if (zones[i].center.u.values[2] + zones[i].half_size.u.values[2] > high.u.values[2])
                high.u.values[2] = zones[i].center.u.values[2] + zones[i].half_size.u.values[2];
        }
    }

    low.u.values[0] = RS_snapToCell(low.u.values[0]);
    low.u.values[1] = RS_snapToCell(low.u.values[1]);
    low.u.values[2] = RS_snapToCell(low.u.values[2]);
    high.u.values[0] = RS_snapToCell(high.u.values[0]);
    high.u.values[1] = RS_snapToCell(high.u.values[1]);
    high.u.values[2] = RS_snapToCell(high.u.values[2]);

    // Goes through all cells that a zone can be in, and looks for the one with the most asteroids.
    for (float x = low.u.values[0]; x <= high.u.values[0]; x += DUST_CELL_SIZE) {
        for (float y = low.u.values[1]; y <= high.u.values[1]; y += DUST_CELL_SIZE) {
            for (float z = low.u.values[2]; z <= high.u.values[2]; z += DUST_CELL_SIZE) {
                int count = 0;

                for (i = 0; i < zone_count; i++) {
                    if (DUST_ZONE_TOUCHES(zones[i], x, y, z)) {
                        int cell_count = zones[i].RS_getCellCount();

                        if (cell_count > zones[i].count)
                            cell_count = zones[i].count;
                        count += cell_count;
                    }
                }
                if (count > max_cell_count) {
                    if (count > DUST_MAX_CELL_ASTEROIDS)
                        count = DUST_MAX_CELL_ASTEROIDS;
                    max_cell_count = count;
                }
            }
        }
    }

    asteroid_count = max_cell_count * DUST_CELL_COUNT;
    view_count = RS_viewGetCount();
    views = (DustView *)RS_memAlloc(view_count * sizeof(DustView), 0);
    for (int i = 0; i < view_count; i++) {
        views[i].asteroids = 0;
        views[i].motions = 0;
        views[i].cells = 0;
        views[i].asteroids = (DustAsteroid *)RS_memAlloc(asteroid_count * sizeof(DustAsteroid), 0);
        if (!views[i].asteroids) {
            delete this;
            return;
        }
        views[i].motions = (DustMotion *)RS_memAlloc(asteroid_count * sizeof(DustMotion), 0);
        if (!views[i].motions) {
            delete this;
            return;
        }
        views[i].cells = (DustCell *)RS_memAlloc(DUST_CELL_COUNT * sizeof(DustCell), 0);
        if (!views[i].cells) {
            delete this;
            return;
        }

        // Somewhere: RS_follow fills them again when the camera is elsewhere.
        Vec3 place;

        place.u.values[0] = 10.0f;
        place.u.values[1] = 10.0f;
        place.u.values[2] = 10.0f;
        RS_fillView(&place, i);
    }
}

// Fills all 125 cells of the dust that a view has. The place comes to be in the middle one.
void AsteroidDust::RS_fillView(const Vec3 *place, int view)
{
    Vec3 center;
    Vec3 middle;
    int cell = 0;

    middle.u.values[0] = RS_snapToCell(place->u.values[0]);
    middle.u.values[1] = RS_snapToCell(place->u.values[1]);
    middle.u.values[2] = RS_snapToCell(place->u.values[2]);
    center.u.values[0] = middle.u.values[0] - 2 * DUST_CELL_SIZE;
    for (int x = 0; x < DUST_SIDE_CELLS; x++) {
        center.u.values[1] = middle.u.values[1] - 2 * DUST_CELL_SIZE;
        for (int y = 0; y < DUST_SIDE_CELLS; y++) {
            center.u.values[2] = middle.u.values[2] - 2 * DUST_CELL_SIZE;
            for (int z = 0; z < DUST_SIDE_CELLS; z++) {
                RS_fillCell(cell, &center, view);
                cell++;
                center.u.values[2] += DUST_CELL_SIZE;
            }
            center.u.values[1] += DUST_CELL_SIZE;
        }
        center.u.values[0] += DUST_CELL_SIZE;
    }
    views[view].middle.x = DUST_SIDE_CELLS / 2;
    views[view].middle.y = DUST_SIDE_CELLS / 2;
    views[view].middle.z = DUST_SIDE_CELLS / 2;
    views[view].middle_index = RS_getCellIndex(views[view].middle);
}

// The sign of about half of them changes.
inline void RS_negateHalf(float &value)
{
    if ((RS_randInt() & 0xff) <= 127)
        value = -value;
}

// Fills one cell of the dust with asteroids: as many as the zones that it touches ask for, at random places and with random ways.
void AsteroidDust::RS_fillCell(int cell, const Vec3 *center, int view)
{
    int end;
    DustAsteroid *asteroids = views[view].asteroids;
    DustMotion *motions = views[view].motions;
    DustCell *cells = views[view].cells;

    cells[cell].center = *center;

    end = cell * max_cell_count + max_cell_count;
    int index = cell * max_cell_count;

    views[view].cells[cell].count = 0;

    int room = max_cell_count; // how many more fit into the cell

    for (int i = 0; i < zone_count; i++) {
        if (DUST_ZONE_TOUCHES(zones[i], cells[cell].center.u.values[0], cells[cell].center.u.values[1], cells[cell].center.u.values[2])) {
            int count = zones[i].RS_getCellCount();

            if (count > zones[i].count)
                count = zones[i].count;
            if (count > room)
                count = room;
            room -= count;
            cells[cell].count += count;

            int zone_end = index + count;

            for (; index < zone_end; index++) {
                asteroids[index].position.u.values[0] = RS_randRange(-DUST_CELL_SIZE / 2, DUST_CELL_SIZE / 2) + center->u.values[0];
                asteroids[index].position.u.values[1] = RS_randRange(-DUST_CELL_SIZE / 2, DUST_CELL_SIZE / 2) + center->u.values[1];
                asteroids[index].position.u.values[2] = RS_randRange(-DUST_CELL_SIZE / 2, DUST_CELL_SIZE / 2) + center->u.values[2];

                motions[index].velocity.u.values[0] = RS_randRange(zones[i].min_speed, zones[i].max_speed);
                RS_negateHalf(motions[index].velocity.u.values[0]);
                motions[index].velocity.u.values[1] = RS_randRange(zones[i].min_speed, zones[i].max_speed);
                RS_negateHalf(motions[index].velocity.u.values[1]);
                motions[index].velocity.u.values[2] = RS_randRange(zones[i].min_speed, zones[i].max_speed);
                RS_negateHalf(motions[index].velocity.u.values[2]);

                motions[index].axis.u.values[0] = RS_randRange(0.0f, 1.0f);
                motions[index].axis.u.values[1] = (1.0f
                                                   - motions[index].axis.u.values[0] * motions[index].axis.u.values[0]) * RS_randRange(0.0f, 1.0f);
                motions[index].axis.u.values[2] = 1.0f - motions[index].axis.u.values[0] * motions[index].axis.u.values[0]
                    - motions[index].axis.u.values[1] * motions[index].axis.u.values[1];
                RS_negateHalf(motions[index].axis.u.values[0]);
                RS_negateHalf(motions[index].axis.u.values[1]);
                RS_negateHalf(motions[index].axis.u.values[2]);

                motions[index].rotation.x = 0.0f;
                motions[index].rotation.y = 0.0f;
                motions[index].rotation.z = 1.0f;
                motions[index].rotation.w = 0.0f;
                motions[index].turn_speed = RS_randRange(zones[i].min_turn_speed / game_frame_rate, zones[i].max_turn_speed / game_frame_rate);

                asteroids[index].state = DUST_NEAR;
                asteroids[index].model = RS_randIntMax(model_count - 1);
                asteroids[index].unk_f = 0;
            }
        }
    }
    for (; index < end; index++)
        asteroids[index].state = DUST_UNUSED;
}

// Moves the dust of an asteroid level for one frame: only what a camera sees, and only the near ones turn. Those in the cell of the camera can bounce off
// players and objects of the type GRP_AI.
void AsteroidDust::RS_update(float seconds)
{
    int counts[10]; // UNUSED: how many there are of several kinds; nothing reads it

    for (int i = 9; i >= 0; i--)
        counts[i] = 0;

    for (int view = 0; view < RS_viewGetCount(); view++) {
        DustAsteroid *asteroids = views[view].asteroids;
        DustMotion *motions = views[view].motions;
        DustCell *cells = views[view].cells;

        for (int cell = 0; cell < DUST_CELL_COUNT; cell++) {
            if (!cells[cell].is_seen)
                continue;
            for (int i = cell * max_cell_count; i < cell * max_cell_count + cells[cell].count; i++) {
                counts[0]++;
                if (asteroids[i].state != DUST_UNUSED) {
                    counts[1]++;
                    if (asteroids[i].is_seen) {
                        counts[2]++;
                        if (asteroids[i].state == DUST_NEAR) {
                            Quaternion turn;

                            counts[3]++;
                            RS_quatFromAxisDeg(&turn, &motions[i].axis, motions[i].turn_speed * seconds * game_frame_rate);
                            RS_quatMult(&motions[i].rotation, &motions[i].rotation, &turn);
                            if (cell == views[view].middle_index)
                                RS_bounce(i, view, seconds);
                        }
                        asteroids[i].position.RS_addScaled(motions[i].velocity, seconds);
                    }
                }
            }
        }
    }
}

// Lets a small asteroid bounce off a player or an object of the type GRP_AI that it flies into. If that is faster, the asteroid gets faster, too, and it always
// turns around another axis.
void AsteroidDust::RS_bounce(int asteroid, int view, float seconds)
{
    DustView &dust_view = views[view];
    DustAsteroid *asteroids = dust_view.asteroids;
    DustMotion *motions = dust_view.motions;
    const int types[2] = {GRP_PLAYER, GRP_AI};
    GroundHit hit;
    Vec3 direction;
    Vec3 new_direction;
    float speed = VecNormalize(&direction, &motions[asteroid].velocity);

    if (speed < 0.001f) {
        speed = 0.001f;
        direction.u.values[0] = 0.0f;
        direction.u.values[1] = 0.0f;
        direction.u.values[2] = 1.0f;
    }
    if (RS_collideSweep(&asteroids[asteroid].position, &direction, speed * seconds,
                        models[asteroids[asteroid].model].radius, RAY_USUAL, &hit, types, 2, 0, 0)) {
        RS_getGlanceDirection(&asteroids[asteroid].position, &direction, &hit, &new_direction);
        if (hit.object_handle != NO_HANDLE) {
            WObject *object = RS_handleResolve(hit.object_handle);
            float strength = RS_abs(direction.RS_dot(new_direction)); // how hard the hit is; below: most if the new way is at a right angle to the old one

            strength = 1.0f - strength;

            if (strength < 0.0f)
                strength = 0.0f;
            else if (strength > 1.0f)
                strength = 1.0f;

            const Transform &transform = object->transform;

            if (speed != 0.0f) {
                float ratio = transform.speed;

                ratio /= speed;

                if (ratio > 1.0f) {
                    if (ratio < 2.0f)
                        ratio = 2.0f;
                    motions[asteroid].turn_speed += (ratio - 1.0f) * strength * motions[asteroid].turn_speed;
                }
                // 300 and 500 degrees in radians, but this is in degrees for each frame.
                if (motions[asteroid].turn_speed < 5.2359877f)
                    motions[asteroid].turn_speed = 5.2359877f;
                else if (motions[asteroid].turn_speed > 8.7266464f)
                    motions[asteroid].turn_speed = 8.7266464f;
            }
            if (transform.speed > speed)
                speed += (transform.speed - speed) * strength * 0.2f;
        }
        motions[asteroid].velocity.RS_setScaled(new_direction, speed);

        if ((RS_randInt() & 0xff) <= 84)
            motions[asteroid].axis.u.values[0] = -motions[asteroid].axis.u.values[0];
        else if ((RS_randInt() & 0xff) <= 126)
            motions[asteroid].axis.u.values[1] = -motions[asteroid].axis.u.values[1];
        else
            motions[asteroid].axis.u.values[2] = -motions[asteroid].axis.u.values[2];
    }
}

// Draws the dust of an asteroid level: the near asteroids as models, which fade out from 240 to 300, and those from 240 on as points, which fade out from
// 400 to 600.
void AsteroidDust::RS_draw()
{
    int counts[10]; // UNUSED, as in RS_update
    Vec3 place;
    ViewCamera *camera = current_view->camera;
    DustAsteroid *asteroids = views[current_view_number].asteroids;
    DustMotion *motions = views[current_view_number].motions;
    DustCell *cells = views[current_view_number].cells;
    int i;
    short *points = DUST_CACHE->points;
    unsigned char *alphas = DUST_CACHE->alphas;

    RS_follow(&camera->draw_position, current_view_number);
    for (i = 0; i < 10; i++)
        counts[i] = 0;

    StreamRotation &view_matrix = *(StreamRotation *)&camera->view_matrix[0];
    float up_slope = camera->up_slope;
    float side_slope = camera->side_slope;
    float margin = 0.0f;
    int point_count = 0;

    for (int cell = 0; cell < DUST_CELL_COUNT; cell++) {
        PSMTXMultVec(&place, view_matrix.matrix, &cells[cell].center);
        cells[cell].is_seen = 0;
        if (place.u.values[2] >= DUST_CELL_SIZE)
            continue;
        if (place.u.values[2] < -0.01f) {
            MOVE_INWARDS(place.u.values[0], DUST_CELL_SIZE)
            if (RS_abs(place.u.values[0] / place.u.values[2]) > side_slope)
                continue;
            MOVE_INWARDS(place.u.values[1], DUST_CELL_SIZE)
            if (RS_abs(place.u.values[1] / place.u.values[2]) > up_slope)
                continue;
        }
        cells[cell].is_seen = 1;
        counts[4]++;
        for (i = cell * max_cell_count; i < cell * max_cell_count + cells[cell].count; i++) {
            Matrix34 rotation;
            Matrix34 matrix; // from the asteroid to the camera

            if (asteroids[i].state == DUST_UNUSED)
                continue;
            counts[0]++;
            asteroids[i].is_seen = 0;
            rotation[0][3] = asteroids[i].position.u.values[0];
            rotation[1][3] = asteroids[i].position.u.values[1];
            rotation[2][3] = asteroids[i].position.u.values[2];

            float depth = matrix[2][3] = view_matrix.matrix[2][0] * rotation[0][3] + view_matrix.matrix[2][1] * rotation[1][3]
                + view_matrix.matrix[2][2] * rotation[2][3] + view_matrix.matrix[2][3];

            if (depth >= models[asteroids[i].model].radius + margin)
                continue;
            counts[1]++;

            float x = matrix[0][3] = view_matrix.matrix[0][0] * rotation[0][3] + view_matrix.matrix[0][1] * rotation[1][3]
                + view_matrix.matrix[0][2] * rotation[2][3] + view_matrix.matrix[0][3];

            MOVE_INWARDS(x, models[asteroids[i].model].radius)

            int is_away = RS_abs(depth) > 0.01f; // from the place of the camera

            if (is_away && RS_abs(x / depth) > side_slope)
                continue;
            counts[2]++;

            float y = matrix[1][3] = view_matrix.matrix[1][0] * rotation[0][3] + view_matrix.matrix[1][1] * rotation[1][3]
                + view_matrix.matrix[1][2] * rotation[2][3] + view_matrix.matrix[1][3];

            MOVE_INWARDS(y, models[asteroids[i].model].radius)
            if (is_away && RS_abs(y / depth) > up_slope)
                continue;
            asteroids[i].is_seen = 1;

            unsigned char alpha;

            if (depth >= -300.0f) {
                counts[3]++;
                if (depth < -240.0f)
                    alpha = (unsigned char)((depth - -300.0f) * 4.25f);
                else
                    alpha = 255;
                PSMTXQuat(rotation, &motions[i].rotation);
                for (int row = 0; row < 3; row++)
                    for (int column = 0; column < 3; column++)
                        matrix[row][column] = view_matrix.matrix[row][0] * rotation[0][column] + view_matrix.matrix[row][1] * rotation[1][column]
                            + view_matrix.matrix[row][2] * rotation[2][column];
                RS_modelInstanceSetOpacity(models[asteroids[i].model].model, alpha);
                RS_modelInstanceDraw(models[asteroids[i].model].model, 0, 0, matrix, MODEL_IN_VIEW_SPACE | INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE, 0.0f, 0);
                if (asteroids[i].state == DUST_FAR)
                    asteroids[i].state = DUST_NEAR;
            } else if (asteroids[i].state == DUST_NEAR)
                asteroids[i].state = DUST_FAR;

            if (depth < -240.0f) {
                counts[5]++;
                if (point_count < MAX_DUST_POINTS) {
                    points[point_count] = i;
                    if (depth >= -600.0f) {
                        if (depth < -400.0f)
                            alpha = (unsigned char)((depth - -600.0f) * 1.275f);
                        else
                            alpha = 255;
                    } else
                        alpha = 0;
                    alphas[point_count] = alpha;
                    point_count++;
                }
            }
        }
    }

    if (point_count) {
        Material material;

        RS_memClear(&material, sizeof(material));
        material.kind = MATERIAL_KIND_PLAIN;
        material.flags = MATERIAL_BLENDED | MATERIAL_HAS_VERTEX_ALPHA;
        material.color.r = 255;
        material.color.g = 255;
        material.color.b = 255;
        material.color.a = 255;
        RS_materialPrepareDraw(0);
        RS_lightsUseGlobal();
        RS_materialSetupDraw(&material, &material.color, 1, 0, 0, 0, 0.0f, 0);
        GXSetCurrentMtx(POSITION_MATRIX_0);
        GXLoadPosMtxImm(view_matrix.matrix, POSITION_MATRIX_0);
        GXLoadNrmMtxImm(view_matrix.matrix, POSITION_MATRIX_0);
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
            RS_writePosition(asteroids[points[i]].position.u.values[0], asteroids[points[i]].position.u.values[1],
                asteroids[points[i]].position.u.values[2]);
            RS_writeNormal(0, 1, 0);
            RS_writeColor(255, 255, 255, alphas[i]);
        }
        fn_7F63965C(CHANNEL_ALPHA_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE); // no longer the alpha of the vertices
    }
}

// Which layer of cells is two away from another one, in one direction or the other.
inline void RS_setTwoAhead(signed char &result, unsigned char layer)
{
    result = layer + 2;
    if (result > DUST_SIDE_CELLS - 1)
        result = layer + 2 - DUST_SIDE_CELLS;
}

inline void RS_setTwoBack(signed char &result, unsigned char layer)
{
    result = layer - 2;
    if (result < 0)
        result = layer - 2 + DUST_SIDE_CELLS;
}

// Moves the cells of the dust along with the camera: when it has left the middle one, the layer of cells that is farthest behind it is filled anew in front of it.
// One call does that along one axis only.
void AsteroidDust::RS_follow(const Vec3 *place, int view)
{
    DustView &dust_view = views[view];
    DustCell *cells = dust_view.cells;
    Vec3 way;
    DustCellPlace cell;
    DustCellPlace first; // the old cell next to the first new one
    Vec3 center;
    int x;
    int y;
    int z;

    short middle_index = dust_view.middle.RS_getIndex();

    dust_view.middle_index = middle_index;
    way.RS_setDifference(*place, cells[middle_index].center);

    // Too far away for one step, for example after a cutscene.
    if (way.RS_lengthSquared() > 2.0f * DUST_CELL_SIZE * DUST_CELL_SIZE) {
        RS_fillView(place, view);
    } else if (place->u.values[0] > cells[middle_index].center.u.values[0] + DUST_CELL_SIZE / 2) {
        RS_setTwoAhead(first.x, dust_view.middle.x);
        LAYER_AHEAD(dust_view.middle.x, dust_view.middle.x)
        RS_setTwoBack(first.y, dust_view.middle.y);
        RS_setTwoBack(first.z, dust_view.middle.z);

        LAYER_AHEAD(cell.x, first.x)
        cell.y = first.y;
        cell.z = first.z;

        int index = first.RS_getIndex();

        center.u.values[0] = cells[index].center.u.values[0] + DUST_CELL_SIZE;
        center.u.values[1] = cells[index].center.u.values[1];
        for (y = 0; y < DUST_SIDE_CELLS; y++) {
            center.u.values[2] = cells[index].center.u.values[2];
            for (z = 0; z < DUST_SIDE_CELLS; z++) {
                RS_fillCell(cell.RS_getIndex(), &center, view);
                LAYER_AHEAD(cell.z, cell.z)
                center.u.values[2] += DUST_CELL_SIZE;
            }
            LAYER_AHEAD(cell.y, cell.y)
            center.u.values[1] += DUST_CELL_SIZE;
        }
    } else if (place->u.values[0] < cells[dust_view.middle_index].center.u.values[0] - DUST_CELL_SIZE / 2) {
        Vec3 center;

        RS_setTwoBack(first.x, dust_view.middle.x);
        LAYER_BACK(dust_view.middle.x, dust_view.middle.x)
        RS_setTwoBack(first.y, dust_view.middle.y);
        RS_setTwoBack(first.z, dust_view.middle.z);

        LAYER_BACK(cell.x, first.x)
        cell.y = first.y;
        cell.z = first.z;

        int index = first.RS_getIndex();

        center.u.values[0] = cells[index].center.u.values[0] - DUST_CELL_SIZE;
        center.u.values[1] = cells[index].center.u.values[1];
        for (y = 0; y < DUST_SIDE_CELLS; y++) {
            center.u.values[2] = cells[index].center.u.values[2];
            for (z = 0; z < DUST_SIDE_CELLS; z++) {
                RS_fillCell(cell.RS_getIndex(), &center, view);
                LAYER_AHEAD(cell.z, cell.z)
                center.u.values[2] += DUST_CELL_SIZE;
            }
            LAYER_AHEAD(cell.y, cell.y)
            center.u.values[1] += DUST_CELL_SIZE;
        }
    } else if (place->u.values[1] > cells[dust_view.middle_index].center.u.values[1] + DUST_CELL_SIZE / 2) {
        RS_setTwoAhead(first.y, dust_view.middle.y);
        LAYER_AHEAD(dust_view.middle.y, dust_view.middle.y)
        RS_setTwoBack(first.z, dust_view.middle.z);
        RS_setTwoBack(first.x, dust_view.middle.x);

        LAYER_AHEAD(cell.y, first.y)
        cell.z = first.z;
        cell.x = first.x;

        int index = first.RS_getIndex();

        center.u.values[1] = cells[index].center.u.values[1] + DUST_CELL_SIZE;
        center.u.values[0] = cells[index].center.u.values[0];
        for (x = 0; x < DUST_SIDE_CELLS; x++) {
            center.u.values[2] = cells[index].center.u.values[2];
            for (z = 0; z < DUST_SIDE_CELLS; z++) {
                RS_fillCell(cell.RS_getIndex(), &center, view);
                LAYER_AHEAD(cell.z, cell.z)
                center.u.values[2] += DUST_CELL_SIZE;
            }
            LAYER_AHEAD(cell.x, cell.x)
            center.u.values[0] += DUST_CELL_SIZE;
        }
    } else if (place->u.values[1] < cells[dust_view.middle_index].center.u.values[1] - DUST_CELL_SIZE / 2) {
        RS_setTwoBack(first.y, dust_view.middle.y);
        LAYER_BACK(dust_view.middle.y, dust_view.middle.y)
        RS_setTwoBack(first.z, dust_view.middle.z);
        RS_setTwoBack(first.x, dust_view.middle.x);

        LAYER_BACK(cell.y, first.y)
        cell.z = first.z;
        cell.x = first.x;

        int index = first.RS_getIndex();

        center.u.values[1] = cells[index].center.u.values[1] - DUST_CELL_SIZE;
        center.u.values[0] = cells[index].center.u.values[0];
        for (x = 0; x < DUST_SIDE_CELLS; x++) {
            center.u.values[2] = cells[index].center.u.values[2];
            for (z = 0; z < DUST_SIDE_CELLS; z++) {
                RS_fillCell(cell.RS_getIndex(), &center, view);
                LAYER_AHEAD(cell.z, cell.z)
                center.u.values[2] += DUST_CELL_SIZE;
            }
            LAYER_AHEAD(cell.x, cell.x)
            center.u.values[0] += DUST_CELL_SIZE;
        }
    } else if (place->u.values[2] > cells[dust_view.middle_index].center.u.values[2] + DUST_CELL_SIZE / 2) {
        RS_setTwoAhead(first.z, dust_view.middle.z);
        LAYER_AHEAD(dust_view.middle.z, dust_view.middle.z)
        RS_setTwoBack(first.y, dust_view.middle.y);
        RS_setTwoBack(first.x, dust_view.middle.x);

        LAYER_AHEAD(cell.z, first.z)
        cell.y = first.y;
        cell.x = first.x;

        int index = first.RS_getIndex();

        center.u.values[2] = cells[index].center.u.values[2] + DUST_CELL_SIZE;
        center.u.values[0] = cells[index].center.u.values[0];
        for (x = 0; x < DUST_SIDE_CELLS; x++) {
            center.u.values[1] = cells[index].center.u.values[1];
            for (y = 0; y < DUST_SIDE_CELLS; y++) {
                RS_fillCell(cell.RS_getIndex(), &center, view);
                LAYER_AHEAD(cell.y, cell.y)
                center.u.values[1] += DUST_CELL_SIZE;
            }
            LAYER_AHEAD(cell.x, cell.x)
            center.u.values[0] += DUST_CELL_SIZE;
        }
    } else if (place->u.values[2] < cells[dust_view.middle_index].center.u.values[2] - DUST_CELL_SIZE / 2) {
        RS_setTwoBack(first.z, dust_view.middle.z);
        LAYER_BACK(dust_view.middle.z, dust_view.middle.z)
        RS_setTwoBack(first.y, dust_view.middle.y);
        RS_setTwoBack(first.x, dust_view.middle.x);

        LAYER_BACK(cell.z, first.z)
        cell.y = first.y;
        cell.x = first.x;

        int index = first.RS_getIndex();

        center.u.values[2] = cells[index].center.u.values[2] - DUST_CELL_SIZE;
        center.u.values[0] = cells[index].center.u.values[0];
        for (x = 0; x < DUST_SIDE_CELLS; x++) {
            center.u.values[1] = cells[index].center.u.values[1];
            for (y = 0; y < DUST_SIDE_CELLS; y++) {
                RS_fillCell(cell.RS_getIndex(), &center, view);
                LAYER_AHEAD(cell.y, cell.y)
                center.u.values[1] += DUST_CELL_SIZE;
            }
            LAYER_AHEAD(cell.x, cell.x)
            center.u.values[0] += DUST_CELL_SIZE;
        }
    }
}

// Destructor of the dust of an asteroid level: frees everything it has.
AsteroidDust::~AsteroidDust()
{
    unsigned int i;

    if (views) {
        for (i = 0; i < view_count; i++) {
            if (views[i].asteroids)
                RS_memFree(views[i].asteroids);
            if (views[i].motions)
                RS_memFree(views[i].motions);
            if (views[i].cells)
                RS_memFree(views[i].cells);
        }
        RS_memFree(views);
    }
    if (models) {
        for (i = 0; i < model_count; i++)
            if (models[i].model)
                RS_modelInstanceRemove(models[i].model);
        RS_memFree(models);
    }
    if (zones)
        RS_memFree(zones);
    asteroid_dust = 0;
}

// Makes the dust of an asteroid level.
void RS_asteroidDustCreate()
{
    new AsteroidDust;
}

// Moves the dust of an asteroid level for one frame.
void RS_asteroidDustUpdate(float seconds)
{
    if (asteroid_dust)
        asteroid_dust->RS_update(seconds);
}

// Draws the dust of an asteroid level in the view that is drawn now.
void RS_asteroidDustDraw()
{
    if (asteroid_dust)
        asteroid_dust->RS_draw();
}

// Which place a cell of the asteroid dust has in the list of cells.
short AsteroidDust::RS_getCellIndex(const DustCellPlace &cell)
{
    return cell.RS_getIndex();
}

// Frees the dust of an asteroid level at its end.
void RS_asteroidDustFree()
{
    delete asteroid_dust;
}
