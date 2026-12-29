#ifndef IMPACT_H
#define IMPACT_H

// What happens where a shot hits something.

#include "animation/curve.h"
#include "effects/effect.h"
#include "effects/fx_settings.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "player/player.h"

struct FXPARAM_SurfacePointSplash; // the settings of dirt that is thrown up
struct FXPARAM_Smoke; // the settings of an FXPDLSmoke

// The impacts of a moment ago, so that there are not too many effects in one place.
struct ImpactHistory {
    float last_mark_time; // in RS_worldHitGroundLarge and the like
    float last_dirt_time;
    struct {
        Vec3 position;
        float time;
    } places[16];
    short count;
    short next;
    int has_building_debris; // whether level_number is 17
    int level_number;
    int level_part;
    int play_mode; // IMPACTS_...; chooses the settings of the effects
    int player_count;
};

// How the level is played.
enum { IMPACTS_FLYING = 0, IMPACTS_ON_FOOT = 1, IMPACTS_BIKE = 2 };

// Lists of colors for a light, instead of an address in LightEffect.
enum { LIGHT_PALETTE_RED_YELLOW = 1 };

// A light that goes out after a while.
struct LightEffect {
    const Vec3 *position;
    float radius;
    int palette; // 1 to 3, or the address of a list of colors, or of one color
    const Color *second_color;
    int num_colors;
    int mod_palette; // a second list, which it is multiplied by; 0: none
    int num_mod_colors;
    float modulation_speed;
    float modulation_start;
    float total_time;
    float fade_before_end;
    float colors_per_second; // below 0: goes through the list once
    unsigned int attached_to; // handle of an object or an effect
    signed char attachment; // 0: none, 1: an object, 2: an effect
    unsigned char is_offset; // position belongs to what it is attached to
    unsigned char is_timed; // with colors_per_second: its time only runs once what it is attached to is gone

    LightEffect()
    {
        second_color = 0;
        palette = 0;
        num_colors = 0;
        mod_palette = 0;
        attachment = 0;
        colors_per_second = -1.0f;
        is_timed = 0;
    }

    LightEffect(const Vec3 *light_position, float light_radius, const Color *color, float time, float fade_time)
    {
        position = light_position;
        radius = light_radius;
        palette = (int)color;
        total_time = time;
        fade_before_end = fade_time;
        second_color = 0;
        num_colors = 0;
        mod_palette = 0;
        attachment = 0;
        colors_per_second = -1.0f;
        is_timed = 0;
    }

    void RS_set(const Vec3 *light_position, float light_radius, int light_palette, float time, float fade_time)
    {
        position = light_position;
        radius = light_radius;
        palette = light_palette;
        total_time = time;
        fade_before_end = fade_time;
    }

    void RS_setColor(const Vec3 *light_position, float light_radius, int light_palette)
    {
        position = light_position;
        radius = light_radius;
        palette = light_palette;
    }

    void RS_setRadius(float light_radius) { radius = light_radius; }
    void RS_setPalette(int new_palette) { palette = new_palette; }

    void RS_setTwoColors(const Color *color, const Color *new_second_color)
    {
        palette = (int)color;
        second_color = new_second_color;
    }

    void RS_setColorList(const Color *colors, int count)
    {
        num_colors = count;
        palette = (int)colors;
    }

    // Makes it flicker with a second palette.
    void RS_setModulation(int new_palette, float speed, float start)
    {
        mod_palette = new_palette;
        modulation_speed = speed;
        modulation_start = start;
    }

    void RS_setTime(float time, float fade_time)
    {
        total_time = time;
        fade_before_end = fade_time;
    }

    void RS_setColorSpeed(float speed)
    {
        colors_per_second = speed;
        is_timed = 1;
    }

    void RS_attachToObject(int handle)
    {
        attached_to = handle;
        attachment = 1;
    }

    void RS_setPlace(const Vec3 *light_position, float light_radius)
    {
        position = light_position;
        radius = light_radius;
    }

    void RS_attachToEffect(int handle)
    {
        attached_to = handle;
        attachment = 2;
        is_offset = 0;
    }
};

// One piece of debris. All but position and velocity get a random value from a range.
struct DebrisPiece {
    unsigned short first_model;
    unsigned short last_model;
    Vec3 position;
    Vec3 velocity;
    float speed_min;
    float speed_max;
    float life_time_min;
    float life_time_max;
    float size_min;
    float size_max;
    int bounces;
    int has_trail;
    const Color *color; // 0: its own

    DebrisPiece(const Vec3 &piece_position, const Vec3 &piece_velocity, float speed, float life_time, float size)
    {
        first_model = 2;
        last_model = 3;
        bounces = 0;
        has_trail = 0;
        color = 0;
        position = piece_position;
        velocity = piece_velocity;
        speed_min = speed_max = speed;
        life_time_min = life_time_max = life_time;
        size_min = size_max = size;
    }

    void RS_setModels(int first, int last)
    {
        first_model = first;
        last_model = last;
    }
};

struct PlaceList;

// One that is running.
struct RunningLightEffect {
    Color color; // now
    Color first_color; // without a list of colors
    Color second_color;
    const Color *colors; // a list, or 0
    const Color *mod_colors; // a second list, which the color is multiplied by, or 0
    short num_colors; // without a list: whether there is a second color
    short num_mod_colors;
    float color_place; // in the list, or 0 to 1 if it is only gone through once
    float colors_per_second;
    float modulation_speed;
    float modulation_place;
    Vec3 position; // in the world
    Vec3 offset; // the same from what it is attached to, with is_offset
    float radius;
    Curve brightness; // 0 to 1
    float time_left;
    float total_time;
    float fade_before_end; // how long it takes to go out; 0 once that has begun
    unsigned char light_set;
    unsigned int attached_to; // these are as in LightEffect
    signed char attachment;
    unsigned char is_offset;
    unsigned char is_ring; // it begins with the first color again after the last one
    unsigned char is_timed;
    unsigned char is_running_out; // time_left goes down
};

struct RunningLightEffects {
    RunningLightEffect *lights; // as many as there are places
    PlaceList *places;
};

// The model of a room that was hit (PropModel in portals.h), and where the room is.
struct HitNode {
    int model; // a model or a model instance
    Matrix34 inverse_matrix;
    Matrix34 matrix;
    int flags;
    const char *name;
};

// Turns the result to the way from which something flies away from a hit: between the ground's normal and the way back. Without a hit it stays as it is.
inline void RS_getHitTransform(Transform &result, const Message *message)
{
    if (message && message->hit) {
        if (message->direction) {
            Vec3 way;

            way.RS_setDifference(message->hit->normal_2, *message->direction);
            if (RS_vec3Normalize(&way) >= 0.000001f)
                RS_transformFromUp(&result, &message->hit->position, &way);
            else
                RS_transformFromUp(&result, &message->hit->position, &message->hit->normal_2);
        } else {
            RS_transformFromUp(&result, &message->hit->position, &message->hit->normal_2);
        }
    }
}

extern const char *const gas_conduit_names[]; // the names of the conduits on the gas planet, with 0 at the end

extern "C" {

extern ImpactHistory world_hit_history;

float RS_fxGetTime(); // the time in seconds
int RS_worldHitIsRepeated(const Vec3 *position); // whether something hit here a moment ago; if not, it remembers the place
// Where to put something flat on what was hit. impact_dir_vs_normal: which way it points, from 0, along the normal of what was hit, to 1, the way
// that the shot would bounce. Below 0 it is between the normal and, at -1, the way back to where the shot came from. is_turned: turns it by a random
// angle.
Transform *RS_fxGetHitTransform(Transform *result, const Message *message, float impact_dir_vs_normal, int is_turned);
Vec3 *RS_randDirectionNear(Vec3 *result, const Vec3 *direction, float degrees); // a random direction, at most this far from another
extern RunningLightEffects light_effects;

void RS_lightEffectStart(const LightEffect *light); // starts it
void RS_lightEffectsUpdate(float seconds); // moves all of them on and lights up what is near them

// The game's own lists of colors.
enum { LIGHT_PALETTE_COLOR_COUNT = 16 };
extern const Color red_yellow_light_palette[LIGHT_PALETTE_COLOR_COUNT]; // LightEffect::palette 1
extern const Color white_to_black_light_palette[LIGHT_PALETTE_COLOR_COUNT];
extern const Color fire_light_palette[LIGHT_PALETTE_COLOR_COUNT];
extern const Color strong_flicker_palette[LIGHT_PALETTE_COLOR_COUNT]; // LightEffect::mod_palette 1
extern const Color weak_flicker_palette[LIGHT_PALETTE_COLOR_COUNT];
void RS_dirtSplashThrow(const Message *message, const FXPARAM_SurfacePointSplash *params, int color_source); // throws up dirt
void RS_debrisAddPiece(const DebrisPiece *piece); // throws it
int RS_fxSpawnSmoke(R3Object *object, const EffectPlace &place, const FXPARAM_Smoke *params, int unk_r6); // starts smoke

int RS_hitGetRoomModel(HitNode *result, const GroundHit *hit); // which model of a room a hit is on; returns 0 if it is not on one
extern float world_hit_repeat_time; // how long an impact is remembered, in seconds
extern float world_hit_repeat_distance; // and how near another one has to be

void RS_worldHitsUpdateFernLeaves(); // lets leaves fly where players are near trees
// These make the effects of a hit on something of the world. message->hit is not 0.
void RS_worldHitGroundLarge(const Message *message); // a large shot on hard ground, or on what has no other effect
void RS_worldHitGroundMedium(const Message *message); // smaller
void RS_worldHitGroundSmall(const Message *message); // the smallest
void RS_worldHitWaterBombFlying(const Message *message); // a bomb falls into water
void RS_worldHitWaterBombOnFoot(const Message *message); // the same with other settings
void RS_worldHitIndoors(const Message *message); // a shot on a part of a tile, indoors
void RS_worldHitBuildingOnPlanet(const Message *message); // on a building, on a planet
void RS_worldHitBuildingInSpace(const Message *message); // the same in space
void RS_worldHitExplosionLarge(const Message *message);
void RS_worldHitExplosionSmall(const Message *message);
void RS_worldHitsUpdate(float seconds); // for each frame; it does not use the time

}

#endif
