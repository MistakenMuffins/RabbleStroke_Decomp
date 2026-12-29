#ifndef PICKUP_H
#define PICKUP_H

#include "objects/object.h"

// OBJcharacterPickup::kind: which weapon a player gets.
enum {
    PICKUP_NO_WEAPON = 0, // it has no model, and he gets nothing
    PICKUP_BLASTER = 1,
    PICKUP_RIFLE = 2,
    PICKUP_STUN_RIFLE = 3 // looks like PICKUP_RIFLE
};

// How something that a character can pick up jumps, bounces and comes to rest. RS_pickupLoadSettings reads it from the registry: a value with a MinMul and a
// MaxMul is taken times a whole number by chance between these two.
struct PickupSettings {
    float initial_dir_jitter; // so many degrees away from the way that it points it can start
    int initial_dir_jitter_min_mul;
    int initial_dir_jitter_max_mul;
    float initial_speed;
    int initial_speed_min_mul;
    int initial_speed_max_mul;
    float y_boost; // added to the speed upwards, which then stays between y_speed_min and y_speed_max
    int y_boost_min_mul;
    int y_boost_max_mul;
    float y_speed_min;
    float y_speed_max;
    float spin_axis_jitter; // so many degrees the axis that it spins around can be away from the way that it points
    int spin_axis_jitter_min_mul;
    int spin_axis_jitter_max_mul;
    float spin_speed; // degrees per second
    int spin_speed_min_mul;
    int spin_speed_max_mul;
    float rnd_impact_rotate; // so many degrees a bounce can turn its way to a side
    int rnd_impact_rotate_min_mul;
    int rnd_impact_rotate_max_mul;
    float friction; // times this its speed goes on after a bounce
    int friction_min_mul;
    int friction_max_mul;
    float y_bounce_add_scale; // this part of its speed is taken from the speed upwards after a bounce
    int y_bounce_add_scale_min_mul;
    int y_bounce_add_scale_max_mul;
    float gravity;
    int max_bounces; // after more of them it stops where it is
    float min_speed_threshold; // after a bounce it also stops when it is slower than this and
    float min_height_threshold; // nearer to the ground than this, measured from its middle
    float rot_cos_level_threshold; // after a bounce it turns until it lies flat: until the cosine of the angle that is left is this large
    float rot_level_speed; // how fast, in degrees per second
};

extern "C" {

extern PickupSettings pickup_settings;
extern const PickupSettings default_pickup_settings; // what they are without the registry
extern const char *const pickup_model_names[]; // the models by kind, or 0

int RS_pickupIsDropped(void); // 1 in one of five cases, by chance
int RS_pickupFindPlayer(OBJcharacterPickup *pickup, float *distance); // the handle of the nearest player, or -1; distance: gets how far he is away, may be 0
void RS_pickupCollect(OBJcharacterPickup *pickup, int player_handle); // he gets it

}

#endif
