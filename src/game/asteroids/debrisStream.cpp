// The streams of small asteroids that fly from one place to another.

#include "ai/homing.h"
#include "asteroids/asteroids.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "console.h"
#include "objects/object_table.h"
#include "shading/tev.h"

// One that is near enough for a model.
struct NearAsteroid {
    Vec3 position;
    float distance_squared;
    unsigned short number;
};

enum {
    MAX_NEAR_ASTEROIDS = CACHE_SIZE / sizeof(NearAsteroid)
};

// What is in the locked cache meanwhile.
struct StreamCache {
    NearAsteroid near_asteroids[MAX_NEAR_ASTEROIDS];
};

#define STREAM_CACHE ((StreamCache *)0xe0000000) // in the locked cache

// Makes the streams of an asteroid level from the level data, and the models for them. There have to be 1, 2, 4 and so on models: with another number
// the first ones are used again.
void RS_asteroidStreamsLoad()
{
    int handle;

    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_STREAM) {
        L3DasteroidStream *stream = (L3DasteroidStream *)RS_l3dFromHandle(handle);

        RS_asteroidStreamsAdd(&stream->position, &RS_l3dFromHandle(stream->end)->position, stream->start_radius, stream->end_radius, stream->speed,
                              stream->count);
    }
    if (!asteroid_streams)
        return;

    asteroid_streams->model_count = 0;
    FOR_EACH_L3D(handle, L3D_CLASS_ASTEROID_MODEL)
        if (((L3DasteroidModel *)RS_l3dFromHandle(handle))->use == ASTEROID_USE_STREAM)
            asteroid_streams->model_count++;

    asteroid_streams->model_shift = 0;
    while (1 << asteroid_streams->model_shift < asteroid_streams->model_count)
        asteroid_streams->model_shift++;

    int found_count = asteroid_streams->model_count;

    asteroid_streams->model_count = 1 << asteroid_streams->model_shift;
    if (asteroid_streams->model_count != found_count)
        asteroid_streams->model_shift--;
    asteroid_streams->models = (StreamModel *)RS_memAlloc(asteroid_streams->model_count * sizeof(StreamModel), 0);

    int i = 0;

    handle = RS_l3dFindByClass(L3D_CLASS_ASTEROID_MODEL, 0);
    while (handle != 0xffff) {
        int starts_again = 0;
        L3DasteroidModel *l3d_obj = (L3DasteroidModel *)RS_l3dFromHandle(handle);

        if (l3d_obj->use == ASTEROID_USE_STREAM) {
            Sphere sphere;

            asteroid_streams->models[i].model = (int)RS_miniInstanceCreate(l3d_obj->model_name, 0);
            RS_modelInstanceGetLocalSphere(asteroid_streams->models[i].model, &sphere);
            asteroid_streams->models[i].radius = sphere.radius;
            i++;
            if (i == asteroid_streams->model_count)
                break;
            if (i == found_count) {
                handle = RS_l3dFindByClass(L3D_CLASS_ASTEROID_MODEL, 0);
                starts_again = 1;
            }
        }
        if (!starts_again)
            handle = RS_l3dFindByClass(L3D_CLASS_ASTEROID_MODEL, handle);
    }
    for (i = 0; i < STREAM_ROTATION_COUNT; i++)
        RS_mtxIdentity(asteroid_streams->rotations[i].matrix);
}

// How far something that gets faster comes in some time.
inline float RS_getWay(float time, float speed, float acceleration)
{
    float half = time * 0.5f;

    return speed * time + acceleration * half * time;
}

// Whether the camera sees a ball.
inline int RS_isInView(const ViewCamera *camera, const Vec3 &place, float radius) { return RS_sphereInView(&place, radius, &camera->planes); }

// Draws a stream of asteroids: all of them as points, and up to 819 of those that are nearer to the camera than 200 as models as well, which fade out with the
// distance.
void AsteroidStream::RS_draw()
{
    Vec3 origin;
    Vec3 step;
    Vec3 first_step;
    Material material;
    Vec3 position;
    int near_count = 0;
    float acceleration = 0.0f; // of the asteroids along the stream: they don't have any
    int i;
    NearAsteroid *near_asteroids = STREAM_CACHE->near_asteroids;
    int point_count = count;
    AsteroidStreams *streams = asteroid_streams;
    Vec3 *offsets = streams->offsets;

    origin = start;
    step.RS_setDifference(end, start);
    step.RS_scale(1.0f / point_count);
    first_step = step;

    ViewCamera *camera = current_view->camera;

    RS_memClear(&material, sizeof(material));
    material.kind = MATERIAL_KIND_PLAIN;
    material.flags = MATERIAL_BLENDED | MATERIAL_HAS_VERTEX_ALPHA;
    material.color.r = 255;
    material.color.g = 255;
    material.color.b = 255;
    material.color.a = 255;

    Matrix34 &view_matrix = camera->view_matrix[0];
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
    LCQueueWait(0);

    float along; // how far one has come, counted in the distance between two of them
    int model_mask = streams->model_count - 1;
    float max_distance = 200.0f;
    max_distance *= max_distance;
    int offset = 0;

    for (i = 0; i < point_count; i++) {
        along = RS_getWay(i + place, 1.0f, acceleration);

        if (along < count) {
            position.RS_setAlong(origin, step, along);
            position.RS_addScaled(side, offsets[offset].u.values[1]);
            position.RS_addScaled(up, offsets[offset].u.values[0]);
            position.RS_addScaled(direction, offsets[offset].u.values[2]);
            position.RS_addScaled(side_growth, along * offsets[offset].u.values[1]);
            position.RS_addScaled(up_growth, along * offsets[offset].u.values[0]);
            RS_writePosition(position.u.values[0], position.u.values[1], position.u.values[2]);
            RS_writeNormal(0, 1, 0);
            RS_writeColor(255, 255, 255, 255);

            if (near_count < MAX_NEAR_ASTEROIDS && RS_isInView(camera, position, 4.0f)) {
                float distance_squared = RS_distanceSquared(camera->draw_position, position);

                if (distance_squared < max_distance) {
                    near_asteroids[near_count].position = position;
                    near_asteroids[near_count].distance_squared = distance_squared;
                    near_asteroids[near_count].number = i;
                    near_count++;
                }
            }
        } else {
            // It has come to the end since the last picture. UNUSED: nothing is done with the place.
            if (RS_getWay(i + last_place, 1.0f, acceleration) < count) {
                position.RS_setAlong(origin, step, along);
                position.RS_addScaled(side, offsets[offset].u.values[1]);
                position.RS_addScaled(up, offsets[offset].u.values[0]);
                position.RS_addScaled(direction, offsets[offset].u.values[2]);
                position.RS_addScaled(side_growth, along * offsets[offset].u.values[1]);
                position.RS_addScaled(up_growth, along * offsets[offset].u.values[0]);
            }
            // Out of sight.
            RS_writePosition(0.0f, -32000.0f, 0.0f);
            RS_writeNormal(0, 1, 0);
            RS_writeColor(255, 255, 255, 0);
        }
        if (offset == STREAM_OFFSET_COUNT - 1)
            offset = 0;
        else
            offset++;
    }
    fn_7F63965C(CHANNEL_ALPHA_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE); // no longer the alpha of the vertices

    float fade = 255.0f / max_distance;

    for (i = 0; i < near_count; i++) {
        unsigned char model = near_asteroids[i].number & model_mask;
        StreamRotation rotation = streams->rotations[near_asteroids[i].number >> streams->model_shift & (STREAM_ROTATION_COUNT - 1)];
        NearAsteroid &near_asteroid = near_asteroids[i];

        RS_mtxTranslate(rotation.matrix, &near_asteroid.position);
        RS_modelInstanceSetOpacity(streams->models[model].model, 255 - (unsigned char)(near_asteroid.distance_squared * fade));
        RS_modelInstanceDraw(streams->models[model].model, 0, 0, rotation.matrix, INSTANCE_FLAG_AT_ONCE, 0.0f, 0);
    }
}

// Adds a stream of asteroids.
void RS_asteroidStreamsAdd(const Vec3 *start, const Vec3 *end, float start_radius, float end_radius, float speed, int count)
{
    RS_asteroidStreamsCreate();

    AsteroidStream *stream = new AsteroidStream(asteroid_streams->first, start, end, start_radius, end_radius, speed, count);

    asteroid_streams->first = stream;
}

// Moves all streams of asteroids for one frame, and turns the 16 rotations that they share.
void RS_asteroidStreamsUpdate(float seconds)
{
    Vec3 axis;
    Quaternion rotation;
    Matrix34 matrix;

    if (asteroid_streams) {
        for (AsteroidStream *stream = asteroid_streams->first; stream; stream = stream->next)
            stream->RS_update(seconds);

        for (int i = 0; i < STREAM_ROTATION_COUNT; i++) {
            axis = asteroid_streams->offsets[i];

            float turn = axis.u.values[2] * 360.0f;

            RS_quatFromAxisDeg(&rotation, &axis, seconds * turn);
            PSMTXQuat(matrix, &rotation);
            PSMTXConcat(asteroid_streams->rotations[i].matrix, matrix, asteroid_streams->rotations[i].matrix);
        }
    }
}

// Draws all streams of asteroids in the view that is drawn now.
void RS_asteroidStreamsDraw()
{
    if (asteroid_streams)
        for (AsteroidStream *stream = asteroid_streams->first; stream; stream = stream->next)
            stream->RS_draw();
}

// Frees all streams of asteroids at the end of a level.
void RS_asteroidStreamsFree()
{
    if (asteroid_streams) {
        delete asteroid_streams;
        asteroid_streams = 0;
    }
}

// Makes the list of asteroid streams if it is not there yet.
void RS_asteroidStreamsCreate()
{
    if (!asteroid_streams) {
        asteroid_streams = new AsteroidStreams;
        asteroid_streams->RS_makeOffsets();
    }
}

// Constructor of the list of asteroid streams: it is empty.
AsteroidStreams::AsteroidStreams()
{
    first = 0;
    offsets = 0;
    models = 0;
}

// Destructor of the list of asteroid streams: frees the streams, the table of places and the models.
AsteroidStreams::~AsteroidStreams()
{
    AsteroidStream *next;

    for (AsteroidStream *stream = first; stream; stream = next) {
        next = stream->next;
        delete stream;
    }
    if (offsets)
        RS_memFree(offsets);
    if (models) {
        for (int i = 0; i < model_count; i++)
            RS_modelInstanceRemove(models[i].model);
        RS_memFree(models);
    }
}

// Makes the 128 random places inside a stream that its asteroids take in turn.
void AsteroidStreams::RS_makeOffsets()
{
    offsets = (Vec3 *)RS_memAlloc(STREAM_OFFSET_COUNT * sizeof(Vec3), 0);

    for (int i = 0; i < STREAM_OFFSET_COUNT; i++) {
        float angle = RS_randFloatMax(6.2831855f);
        float radius = RS_randFloatMax(1.0f);

        offsets[i].u.values[0] = radius * RS_sin(angle);
        offsets[i].u.values[1] = radius * RS_cos(angle);
        offsets[i].u.values[2] = RS_randRange(-1.0f, 1.0f);
    }
}

// Constructor of a stream of asteroids: works out how it gets wider along its way.
AsteroidStream::AsteroidStream(AsteroidStream *next, const Vec3 *start, const Vec3 *end, float start_radius, float end_radius, float speed, int count)
{
    this->next = next;
    this->start = *start;
    this->end = *end;
    place = 0.0f;
    last_place = 0.0f;
    this->speed = speed;
    this->count = count;
    direction.RS_setDifference(this->end, this->start);
    length = RS_vec3Normalize(&direction);
    RS_vec3Cross(&up, &direction, &y_vector);
    RS_vec3Cross(&side, &direction, &up);

    float growth = (end_radius - start_radius) / this->count;

    up_growth.RS_setScaled(up, growth);
    side_growth.RS_setScaled(side, growth);
    up.RS_scale(start_radius);
    side.RS_scale(start_radius);
}

// Destructor of a stream of asteroids: nothing of its own to clean up. AsteroidStreams deletes the whole list.
AsteroidStream::~AsteroidStream()
{
}

// Moves a stream of asteroids for one frame. Each of them follows the one before, so one number for all is enough.
void AsteroidStream::RS_update(float seconds)
{
    Vec3 step;

    step.RS_setDifference(end, start);
    step.RS_scale(1.0f / count);

    float length = RS_vec3Length(&step); // from one asteroid to the next

    last_place = place;
    place = place + speed * seconds * (1.0f / length);
    if (place >= STREAM_OFFSET_COUNT)
        place -= STREAM_OFFSET_COUNT;
}
