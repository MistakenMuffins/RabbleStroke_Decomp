#ifndef ASTEROIDS_H
#define ASTEROIDS_H

// The small rocks of the asteroid levels, which are only there for the picture. (The large ones that the player can shoot are objects of their own:
// OBJasteroidTracker.) Both take their models from the same kind of level data.

#include "level_data/level_data.h"
#include "models/model.h"
#include "math/vector.h"

// Goes through all objects of a class in the level data. handle: a variable for it.
#define FOR_EACH_L3D(handle, object_class) \
    for (handle = RS_l3dFindByClass(object_class, 0); handle != 0xffff; handle = RS_l3dFindByClass(object_class, handle))

// In L3DasteroidModel::use.
enum {
    ASTEROID_USE_DUST = 0, // AsteroidDust
    ASTEROID_USE_LARGE = 1, // the large ones
    ASTEROID_USE_STREAM = 2 // AsteroidStreams
};

struct L3DasteroidModel : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    int use;
    int health[3]; // of a whole one, and of the parts that it breaks into. From here on only for the large ones
    int is_homing; // ASTEROID_MODEL_IS_HOMING
    float fragment_speed; // how fast the parts fly apart
    int is_mine; // the mines look like this; model_name is not used then
    int destroyed_script; // runs when one is destroyed; in bytes from the start of the L3Dobject, 0: none
};

// More about the mines (see asteroid_field.h).
struct L3DasteroidMine : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    int kind; // which one of AsteroidField::extra_models; 0: the mines also get a simpler model for further away
    // Of these two, those of the last such object in the level data count, whatever its kind is.
    float distance; // how close a player can come before it explodes
    int damage;
};

// In L3DasteroidBall::use and L3DasteroidBox::use.
enum {
    ASTEROID_ZONE_DUST = 0 // or else for the large ones
};

// Where asteroids are, as a ball. It is shorter than an L3Dobject, and different from the radius on. The members without a
// name have no effect.
struct L3DasteroidBall {
    unsigned char unk_0[0x10];
    Vec3 position;
    float radius;
    int unk_20;
    int count;
    float min_speed; // along each axis
    float max_speed;
    float min_turn_speed; // in degrees per second
    float max_turn_speed;
    int use;
    float homing_turn_speed; // in degrees per second. From here on mostly for the large ones: see AsteroidZone
    float min_scale;
    float max_scale;
    int is_mines;
    int flag; // a handle
    float homing_distance;
    float drift; // along the z axis
    float unk_58;
    float unk_5c;
    float start_speed_scale;
    float start_share;
    float end_speed_scale;
    float end_share;
    int unk_70;
    int unk_74;
    int is_refilled;
};

// The same as a box. For the large ones position is a corner and size goes from there to the opposite one; for the dust position is the middle, and
// size is only half of it.
struct L3DasteroidBox {
    unsigned char unk_0[0x10];
    Vec3 position;
    unsigned char unk_1c[0x28 - 0x1c];
    Vec3 size;
    int unk_34;
    int count;
    float min_speed;
    float max_speed;
    float min_turn_speed;
    float max_turn_speed;
    int use;
    float homing_turn_speed; // as in L3DasteroidBall
    float min_scale;
    float max_scale;
    int is_mines;
    int flag; // a handle
    float homing_distance;
    float drift; // along the longest side of the box, then turned by these two angles, in degrees
    float drift_x_angle;
    float drift_y_angle;
    float start_speed_scale;
    float start_share;
    float end_speed_scale;
    float end_share;
    int unk_84;
    int unk_88;
    int is_refilled;
};

struct L3DasteroidStream : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int end; // a handle: where they fly to
    int count; // how many fit on the way
    float speed; // per second
    float start_radius;
    float end_radius;
};

// The dust: small asteroids around each camera. Space is divided into cells, and each view has 5 x 5 x 5 of them with its camera in the middle one. When the
// camera leaves that, the layer of cells that is farthest behind it is filled anew in front of it.
enum {
    DUST_SIDE_CELLS = 5,
    DUST_CELL_COUNT = DUST_SIDE_CELLS * DUST_SIDE_CELLS * DUST_SIDE_CELLS,
    DUST_MAX_CELL_ASTEROIDS = 216
};

#define DUST_CELL_SIZE 240.0f

// Rounds a coordinate to the size of the cells, towards 0.
inline float RS_snapToCell(float place) { return (float)(int)(place * (1.0f / DUST_CELL_SIZE)) * DUST_CELL_SIZE; }

struct DustModel {
    int unk_0;
    int model; // a mini instance
    float radius; // around the place of the asteroid, not around the middle of the model
};

// In DustZone::shape.
enum {
    DUST_ZONE_BALL = 0,
    DUST_ZONE_BOX = 1
};

// Where there is dust, from the level data.
struct DustZone {
    Vec3 center;
    Vec3 half_size; // the radius three times for a ball
    int count; // how many there are in the whole zone
    float min_speed; // along each axis
    float max_speed;
    float min_turn_speed; // in degrees per second
    float max_turn_speed;
    float min_scale; // UNUSED: these two and flag; the models are drawn in their own size
    float max_scale;
    int flag; // a flag of the level, or 0
    unsigned char shape; // DUST_ZONE_...

    // How many of them belong into one cell, if there are enough of them.
    int RS_getCellCount() const
    {
        if (shape == DUST_ZONE_BALL) {
            float ratio = DUST_CELL_SIZE / half_size.u.values[0];

            return (int)(count * ratio * ratio * ratio * 0.75f);
        }
        if (shape == DUST_ZONE_BOX)
            return (int)(count * (DUST_CELL_SIZE / half_size.u.values[0]) * (DUST_CELL_SIZE / half_size.u.values[1])
                * (DUST_CELL_SIZE / half_size.u.values[2]));
        return 0;
    }
};

// In DustAsteroid::state.
enum {
    DUST_UNUSED = 0,
    DUST_FAR = 1, // drawn only as a point: it doesn't turn and flies through everything
    DUST_NEAR = 2 // drawn as a model
};

struct DustAsteroid {
    Vec3 position;
    unsigned char state;
    unsigned char model; // which one of AsteroidDust::models
    unsigned char is_seen; // by the camera: only then it moves
    unsigned char unk_f; // always 0, never read
};

struct DustMotion {
    Vec3 velocity;
    Quaternion rotation;
    Vec3 axis; // it turns around this one
    float turn_speed; // in degrees for each picture
};

struct DustCell {
    Vec3 center;
    short count; // how many of its asteroids are used
    unsigned char is_seen; // by the camera
};

// Which cell it is, from 0 to 4 along each axis. The cells go around: next to layer 4 is layer 0.
struct DustCellPlace {
    signed char x;
    signed char y;
    signed char z;

    short RS_getIndex() const { return z + y * DUST_SIDE_CELLS + x * (DUST_SIDE_CELLS * DUST_SIDE_CELLS); }
};

// Whether a part of a zone is in the cell around x, y and z.
#define DUST_ZONE_TOUCHES(zone, x, y, z) \
    (!((zone).center.u.values[0] - (zone).half_size.u.values[0] > (x) + DUST_CELL_SIZE / 2) \
        && !((zone).center.u.values[0] + (zone).half_size.u.values[0] < (x) - DUST_CELL_SIZE / 2) \
        && !((zone).center.u.values[1] - (zone).half_size.u.values[1] > (y) + DUST_CELL_SIZE / 2) \
        && !((zone).center.u.values[1] + (zone).half_size.u.values[1] < (y) - DUST_CELL_SIZE / 2) \
        && !((zone).center.u.values[2] - (zone).half_size.u.values[2] > (z) + DUST_CELL_SIZE / 2) \
        && !((zone).center.u.values[2] + (zone).half_size.u.values[2] < (z) - DUST_CELL_SIZE / 2))

// What one camera has around it.
struct DustView {
    DustAsteroid *asteroids; // max_cell_count for each cell
    DustMotion *motions; // the same
    DustCell *cells;
    DustCellPlace middle; // the cell that the camera is in
    short middle_index;
};

struct AsteroidDust {
    DustModel *models;
    DustZone *zones;
    DustView *views;
    unsigned char model_count;
    unsigned char view_count;
    int zone_count;
    int asteroid_count; // in all cells of a view
    int max_cell_count;

    AsteroidDust() NAMED(AsteroidDust__ctor);
    ~AsteroidDust();
    void RS_makeViews() NAMED(AsteroidDust__RS_makeViews);
    void RS_fillView(const Vec3 *place, int view) NAMED(AsteroidDust__RS_fillView); // fills all cells around a place
    void RS_fillCell(int cell, const Vec3 *center, int view) NAMED(AsteroidDust__RS_fillCell);
    void RS_update(float seconds) NAMED(AsteroidDust__RS_update);
    void RS_bounce(int asteroid, int view, float seconds) NAMED(AsteroidDust__RS_bounce); // lets one fly away from what it flies into
    void RS_draw() NAMED(AsteroidDust__RS_draw);
    void RS_follow(const Vec3 *place, int view) NAMED(AsteroidDust__RS_follow); // moves the cells when the camera has left the middle one
    short RS_getCellIndex(const DustCellPlace &cell) NAMED(AsteroidDust__RS_getCellIndex);
};

extern "C" {

extern AsteroidDust *asteroid_dust;

void RS_asteroidDustCreate(); // makes the dust of a level, if it has some
void RS_asteroidDustUpdate(float seconds);
void RS_asteroidDustDraw(); // draws it in the view that is drawn now
void RS_asteroidDustFree();

}

// The streams: asteroids that fly from one place to another, one after the other and somewhere around the line between the two.
enum {
    STREAM_OFFSET_COUNT = 128,
    STREAM_ROTATION_COUNT = 16
};

struct StreamModel {
    int model; // a mini instance
    float radius;
};

struct AsteroidStream {
    Vec3 start;
    Vec3 end;
    Vec3 side; // two directions at right angles to the stream, as long as its radius at the start if it is level, and shorter if it is not
    Vec3 up;
    Vec3 direction;
    Vec3 side_growth; // how much longer they get from one asteroid to the next
    Vec3 up_growth;
    float place; // how far they have moved, counted in asteroids; starts again after 128
    float speed; // per second
    float length; // from start to end. UNUSED: nothing reads it
    float last_place; // at the picture before
    int count;
    AsteroidStream *next;

    AsteroidStream(AsteroidStream *next, const Vec3 *start, const Vec3 *end, float start_radius, float end_radius, float speed, int count)
        NAMED(AsteroidStream__ctor);
    ~AsteroidStream();
    void RS_update(float seconds) NAMED(AsteroidStream__RS_update);
    void RS_draw() NAMED(AsteroidStream__RS_draw);
};

struct StreamRotation {
    Matrix34 matrix;
};

struct AsteroidStreams {
    AsteroidStream *first;
    Vec3 *offsets; // where they fly in the stream: x and y are in a circle, and z is along it, all from -1 to 1
    StreamModel *models;
    StreamRotation rotations[STREAM_ROTATION_COUNT]; // they share these
    unsigned char model_count; // 1, 2, 4 and so on
    unsigned char model_shift; // the same as a number of bits, but one less if some of the models are there twice

    AsteroidStreams() NAMED(AsteroidStreams__ctor);
    ~AsteroidStreams();
    void RS_makeOffsets() NAMED(AsteroidStreams__RS_makeOffsets);
};

extern "C" {

extern AsteroidStreams *asteroid_streams;

void RS_asteroidStreamsLoad(); // makes the streams of a level, if it has some
void RS_asteroidStreamsAdd(const Vec3 *start, const Vec3 *end, float start_radius, float end_radius, float speed, int count); // adds a stream
void RS_asteroidStreamsUpdate(float seconds); // moves them all
void RS_asteroidStreamsDraw(); // draws them all in the view that is drawn now
void RS_asteroidStreamsFree();
void RS_asteroidStreamsCreate(); // makes asteroid_streams if it isn't there yet

}

#endif
