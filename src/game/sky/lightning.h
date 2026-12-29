#ifndef LIGHTNING_H
#define LIGHTNING_H

#include "sky/sky.h"
#include "shading/tev.h"

// The lightning of a sky. The settings have the names that RS_lightningLoadParams reads from Sky/lightning in the registry.

struct LightningBolt {
    float time_left; // in seconds; below 0: so long until it starts
    float duration;
    float flicker_time; // until it changes its picture
    Vec3 position; // of its upper end
    short width; // half of it
    short height; // all of it
    short top_width; // half of it
    unsigned char texture;
    unsigned char top_texture; // where it comes out of the clouds
    float halo_size; // half the side of the square that is the halo in the clouds
    unsigned char halo_brightness; // 0 if it has none
    unsigned char unk_25;
    unsigned short halo_angle; // in degrees
};

enum { MAX_LIGHTNING_BOLTS = 64, MAX_LIGHTNING_TEXTURES = 4 };

struct Lightning {
    TextureObject textures[MAX_LIGHTNING_TEXTURES]; // the bolts
    TextureObject top_textures[MAX_LIGHTNING_TEXTURES]; // where they come out of the clouds, one for each of textures
    TextureObject halo_texture;
    char name[0x20]; // of the textures, and of the settings in the registry
    Material material;
    unsigned char texture_count;
    LightningBolt bolts[MAX_LIGHTNING_BOLTS];
    SkyLayer *layer; // the clouds that light up, or 0
    unsigned char num_bolts; // so many of bolts are used
    int height_above_cam; // bolt_height is counted from the camera, else from 0
    float bolt_height;
    float height_variance; // half of it up and half of it down at the most
    float pos_variance; // half of it is how far from the camera a bolt can be
    float respawn_time; // the longest time in seconds until a bolt starts
    float life_time; // the longest time that it takes
    float width; // half of the least width of a bolt
    float length; // the least height
    Color halo_color; // a: the brightness of the halos is less than this
    float halo_rate; // how probable a halo is, 0 to 1
    float light_size; // how far the light of a bolt reaches
    Color light_color;
    Color layer_add_color; // for the layer of clouds, while the first bolt is there
    float min_cam_dist; // the nearest that a bolt can be, as a part of the farthest
};

extern "C" {

void RS_lightningSpawnBolt(Lightning *lightning, LightningBolt *bolt); // gives it a new place and time
int RS_thunderPlay(Vec3 position, int); // only if it is near; returns whether it did. The second parameter is not used
void RS_lightningUpdate(Lightning *lightning, float seconds);
void RS_lightningDraw(Lightning *lightning, int pass); // SKY_DRAW_LIGHTS: only the light of the bolts, SKY_DRAW_BEHIND: the bolts and the halos
extern unsigned char is_lightning_on; // whether the lightning is drawn

}

#endif
