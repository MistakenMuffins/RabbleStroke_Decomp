#ifndef LASER_H
#define LASER_H

// The laser bolts that fly through the level. RS_laserShotsUpdate moves them, and makes the points that are drawn, in the locked cache.

#include "arcade/arcade.h"
#include "characters/character.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"
#include "shading/texture_priority.h"
#include "math/vector.h"
#include "graphics/view.h"

// Flags of a laser.
enum {
    LASER_HAS_LIGHT = 1,
    LASER_HAS_HIT = 2, // it only gets shorter now
    LASER_IS_RESERVED = 4 // it could use the first 64 places; it looks for what it hits more often
};

// One shot.
struct Laser {
    short damage; // 0: it does not hit anything
    unsigned char flags; // LASER_...
    unsigned char color; // see LaserShot
    int number; // each new one gets the next
    unsigned char alpha;
    signed char hidden_count;
    unsigned char weapon; // which one it was, see WPNCtrlBase::weapon_type
    int hidden_handles[4]; // objects that it flies through. The first one is who fired it
    float ground_distance; // how far it has come when it hits what does not move; 0: not known yet
    Vec3 position;
    Vec3 direction;
    float speed;
    float hidden_share; // these two: which part of it is shown, from 0 to 1
    float shown_share;
    float width;
    float shown_length;
    float nearest_distance; // from a camera
    float range;
    float length;
    float owner_speed; // when it was fired
    float acceleration;
    float acceleration_start; // only after so much of its way
    float distance; // that it has come
    float age; // in seconds
    float free_distance; // so much of its way is free, it does not have to look
    float hidden_length; // what is behind the place that it has hit
    float frames_ahead; // the first time it moves for so many more frames
};

enum { LASER_GROUP_COUNT = 10, LASERS_IN_GROUP = 32, LASER_COLOR_COUNT = 6, LASER_VIEW_COUNT = 2 };

struct LaserGroup {
    Laser lasers[LASERS_IN_GROUP];
};

// A laser that has hit something, until RS_laserHitsSendMessages tells the object.
struct LaserHit {
    GroundHit hit;
    int owner_handle;
    Vec3 direction;
    int damage;
    int message_type;
    int weapon;
    int number; // of the laser
};

enum { LASER_HIT_COUNT = 64 };

// What an object can ask for about the laser that has hit it.
struct LaserInfo {
    int number;
    float distance; // that it had come
    LaserShot shot;
};

// The last shots, so that not every one of a salvo gets a light.
enum { RECENT_SHOT_COUNT = 32 };

struct RecentShot {
    double time;
    int color;
    Vec3 position;
    Vec3 direction;
    float speed;
};

struct RecentShots;
extern "C" void RS_recentShotsClear(RecentShots *recent); // forgets them

struct RecentShots {
    unsigned char first;
    unsigned char next;
    RecentShot shots[RECENT_SHOT_COUNT];
    double time; // in seconds

    RecentShots() { RS_recentShotsClear(this); }

    void RS_clear()
    {
        next = 0;
        time = 0.0;
        first = 0;
    }
};

// The lasers that are nearest to a place, sorted by their distance. UNUSED: nothing asks for them.
struct NearLaser {
    Vec3 position;
    Vec3 velocity;
    float distance; // squared
};

struct NearLasers {
    struct Link {
        u16 next;
        u16 previous;
    };

    NearLaser *lasers; // 0: nobody wants to know
    Link *links; // one for each of them
    u16 count;
    u16 first; // the nearest one, or 0xffff
    u16 last;
    u16 max_count;
    float max_distance; // squared
    const Vec3 *place;

    // Finds a place for one that is so far away, and returns it. -1: all others are nearer, and there is no room.
    int RS_add(float distance)
    {
        u16 index;

        if (first == 0xffff) {
            index = 0;
            links[0].next = 0xffff;
            links[0].previous = 0xffff;
            count = 1;
            first = 0;
            last = 0;
            return index;
        }
        if (count == max_count && lasers[last].distance < distance)
            return -1;

        u16 next = first;
        u16 previous = 0xffff;

        while (next != 0xffff && lasers[next].distance < distance) {
            previous = next;
            next = links[previous].next;
        }
        if (count == max_count) {
            index = last;
            if (links[index].previous != 0xffff)
                links[links[index].previous].next = 0xffff;
            else
                first = 0xffff;
        } else {
            index = count++;
        }
        links[index].next = next;
        if (next == 0xffff)
            last = index;
        else
            links[next].previous = index;
        links[index].previous = previous;
        if (previous != 0xffff)
            links[previous].next = index;
        else
            first = index;
        return index;
    }
};

enum { LASER_CORNERS_SIZE = 84 }; // of what is drawn for one laser, in bytes

// What is in the locked cache while they move.
struct LaserCache {
    unsigned char unk_0[0xc];
    GroundHit first_hit; // of RS_laserShotUpdate
    GroundHit second_hit;
    GroundHit ground_hit; // of RS_laserShotFindGroundHit
    GroundHit object_hit; // the same
    unsigned char unk_cc[0x600 - 0xc - 4 * sizeof(GroundHit)];
    LaserGroup groups[2]; // used in turn: the processor changes the lasers of one, and meanwhile the other is filled from main memory
    unsigned char lists[2][0xe00]; // parts of a display list: one is made while the last one is stored
};

#define LASER_CACHE ((LaserCache *)0xe0000000) // the processor's address, not an offset

// The part of a flash that is an object.
inline WObject &RS_asObject(WPNLaserImage &image) { return image; }

extern "C" {

extern LaserGroup *laser_groups; // all lasers
extern unsigned int flying_lasers[LASER_GROUP_COUNT]; // which of them fly: one bit for each
extern int next_laser_number; // the number of the next one
extern float laser_seconds; // for how many seconds they fly
extern int asked_laser_number; // the laser that RS_laserShotGetInfo is asked for, or -1
extern LaserInfo asked_laser_info; // its answer
extern RecentShots recent_laser_shots;
extern NearLasers near_lasers;
extern PlaceList *laser_hit_places; // which of the hits are in use
extern LaserHit *laser_hits; // LASER_HIT_COUNT of them
extern WPNLaserProximityNotify *first_laser_proximity_notify; // the first of all

extern unsigned char laser_view_count; // how many views there are
extern void *laser_display_lists[LASER_VIEW_COUNT]; // the display list of this frame for each view, or 0
extern u16 laser_display_list_sizes[LASER_VIEW_COUNT][LASER_GROUP_COUNT]; // how long its part for each group is
extern FrameMemoryMark laser_frame_memory_mark;
extern Color laser_ambient_color;

extern const char *const laser_texture_names[LASER_COLOR_COUNT]; // the names of the textures
extern const char *const laser_flash_texture_names[LASER_COLOR_COUNT]; // the same for the flashes at the muzzles
extern LoadedTexture laser_textures[LASER_COLOR_COUNT];
extern LoadedTexture laser_flash_textures[LASER_COLOR_COUNT];
extern TextureFile *laser_flash_texture_files[LASER_COLOR_COUNT]; // of the flashes
extern const Color *laser_light_colors; // of the lights: 16 for each color, which they go through
extern const unsigned char laser_light_color_starts[8]; // where those of each color begin

extern unsigned char laser_image_drawing_is_set_up; // the graphics chip is ready for RS_laserImageDraw
extern unsigned char laser_image_texture; // the texture that it uses now

// Objects that every laser is tested against by themselves. UNUSED: nothing adds any.
extern int laser_extra_targets[];
extern int laser_extra_target_count; // how many there are

extern const int laser_hit_types[1]; // the type of the objects that lasers hit
extern const int ion_rear_fx_hit_types[1]; // the same for the effect of an ion shot

// What the laser hits first on the rest of its way: the ground or one of these objects. Returns how far away it is, 1e37 if there is nothing. result may
// be 0.
float RS_laserShotFindGroundHit(const Laser *laser, GroundHit *result);
// Makes a laser and returns its number.
int RS_laserShotInit(unsigned int place, const Transform *start, float width, float length, int color, float speed, int damage, int owner_handle,
    float owner_speed, int has_light, float frames_ahead, float acceleration, float acceleration_start, int is_reserved, int hidden_handle,
    int weapon);
int RS_laserShotUpdate(Laser *laser, float seconds, ViewCamera *const *cameras, unsigned int camera_count); // moves it; returns 0 at its end
const LaserInfo *RS_laserShotGetInfo(int unk_r3); // about the laser asked_laser_number
int RS_recentShotsAdd(RecentShots *recent, const LaserShot *shot, const Transform *start); // returns 0 if one like it was made nearby just before
void RS_nearLasersFree(); // frees what near_lasers uses
void RS_recentShotsUpdate(RecentShots *recent, float seconds); // counts their time
void RS_ionRearFXSetupDraw(); // prepares the graphics chip for WPNIonRearFX
void RS_laserFlashesDraw();
int RS_ionRearFXInit(WPNIonRearFX *effect, const Transform *start, int owner_handle, float speed, float owner_speed); // sets it up

// Draws one flat picture that turns to the camera around its length.
void RS_laserImageDraw(WPNLaserImageServices *image, const Transform *transform);
int RS_laserFlashInit(WPNLaserNozzle *flash, int object_handle, int muzzle, int kind, float half_width, float length, float offset); // sets it up

int RS_laserShotPassesPlace(const Laser *laser, const Vec3 *place, float seconds); // whether it flies past a place in this time, near enough to be heard
int RS_viewContainsSphere(const Vec3 *center, const ViewPlanes *planes, float radius); // whether a sphere is in view, in the camera's own axes
float RS_vec3DistanceSquared(const Vec3 *a, const Vec3 *b); // the square of how far apart they are
void RS_laserShotsUpdate(float seconds); // moves all of them, and makes the display lists
// Makes the part of a display list that draws the lasers of a group in one view, and returns its length in bytes. used: one bit for each laser.
unsigned int RS_laserGroupMakeDisplayList(unsigned int used, const Laser *lasers, void *list, float far_distance, const Matrix34 *view_matrix,
    const ViewCamera *camera);
int RS_handleGetSide(int object_handle); // the side that an object is on, or 0
void RS_objectDrawAllOfType(int type, int mode); // draws all objects of a type
void RS_textureInit(LoadedTexture *result, TextureFile *file, int is_clamped);
TextureFile *RS_packagesFindFile(const char *name, unsigned int *size); // finds a file; size can be 0

}

#endif
