// The skies of the levels. RS_skyDomeLoadParams reads the settings of a SKYobject.
#ifndef SKY_H
#define SKY_H

#include "animation/curve.h"
#include "graphics/image.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object.h"
#include "shading/texture_priority.h"

struct Registry;
struct SimpleShape;
struct PlaceList;

// Makes a matrix that only changes the size, by another factor for each axis.
inline void RS_makeScaleMatrix(Matrix34 result, const Vec3 &scale)
{
    result[0][0] = result[1][0] = result[2][0] = 0.0f;
    result[0][1] = result[1][1] = result[2][1] = 0.0f;
    result[0][2] = result[1][2] = result[2][2] = 0.0f;
    result[0][3] = result[1][3] = result[2][3] = 0.0f;
    result[0][0] = scale.u.values[0];
    result[1][1] = scale.u.values[1];
    result[2][2] = scale.u.values[2];
}

// Copies a matrix, two numbers at a time.
inline void RS_copyMatrix(Matrix34 result, const Matrix34 matrix)
{
    *(Pair *)&result[0][0] = *(const Pair *)&matrix[0][0];
    *(Pair *)&result[0][2] = *(const Pair *)&matrix[0][2];
    *(Pair *)&result[1][0] = *(const Pair *)&matrix[1][0];
    *(Pair *)&result[1][2] = *(const Pair *)&matrix[1][2];
    *(Pair *)&result[2][0] = *(const Pair *)&matrix[2][0];
    *(Pair *)&result[2][2] = *(const Pair *)&matrix[2][2];
}

// Moves the position of a matrix.
inline void RS_moveMatrix(Matrix34 matrix, float x, float y, float z)
{
    matrix[0][3] += x;
    matrix[1][3] += y;
    matrix[2][3] += z;
}

// Makes the matrix that changes nothing.
inline void RS_makeIdentity(Matrix34 result)
{
    result[0][0] = result[1][0] = result[2][0] = 0.0f;
    result[0][1] = result[1][1] = result[2][1] = 0.0f;
    result[0][2] = result[1][2] = result[2][2] = 0.0f;
    result[0][3] = result[1][3] = result[2][3] = 0.0f;
    result[0][0] = result[1][1] = result[2][2] = 1.0f;
}

enum { SKY_VIEWS = 2 };

// How long the names of lights and parts can be.
enum { MAX_SKY_LIGHT_NAME = 64, MAX_SKY_PART_NAME = 64 };

// Kinds of SKYobjects.
enum {
    SKY_OBJECT_DOME = 0, // also the stars; not in the list
    SKY_OBJECT_CLOUD = 1,
    SKY_OBJECT_PLANET = 2,
    SKY_OBJECT_PLANETCLOUDS = 3,
    SKY_OBJECT_MOON = 4, // not in the list
    SKY_OBJECT_SUN = 5, // not in the list
    SKY_OBJECT_NEBULA = 6,
    SKY_OBJECT_DEATHSTAR = 7,
    SKY_OBJECT_BESPINCITYVISTA = 8,
    SKY_OBJECT_SPACESHIPS = 9,
    SKY_OBJECT_ASTEROIDBELT = 10,
    SKY_OBJECT_BLACKHOLE = 11,
    SKY_OBJECT_GASTUNNEL = 12,
    SKY_OBJECT_ATMOSPHERE = 13
};

// A model around the camera (0x98 bytes).
struct SKYobject {
    int model;
    ModelNameEntry *model_names; // names for its model's materials, or 0; see RS_modelInstanceCreate
    Vec3 offset;
    Vec3 rotation_1; // in degrees
    Vec3 rotation_2;
    Vec3 scale;
    Vec3 position_scale; // it moves this much of the way that the camera moves: 1 is as far away as it can be
    float y_offset_scale; // and so much of the sky's parallax, see RS_skyGetParallaxYOffset
    unsigned char transform_changed; // its matrix has to be made again from the rotations and the scale
    unsigned char has_own_matrix; // somebody else has set its matrix
    unsigned char is_behind_layers; // drawn before the layers of clouds, which cover it
    unsigned char type; // SKY_OBJECT_...
    int use_extra_light; // it has the light set light_set
    unsigned char extra_light_index; // which of SKYgeneric::own_lights that is
    unsigned char unk_51[0x54 - 0x51];
    int disable; // it is not drawn
    float auto_rotate; // degrees per second around the y axis
    Matrix34 matrix;
    unsigned char light_set; // its own if use_extra_light is set; LIGHT_SET_FIRST: the usual one
    Color tint;
    unsigned char unk_91[0x94 - 0x91];

    SKYobject(ModelNameEntry *model_names) : model(0), model_names(model_names), is_behind_layers(0), type(0), extra_light_index(0) {}
    SKYobject() : model(0), model_names(0), is_behind_layers(0), type(0), extra_light_index(0) {}
    virtual void RS_init(const char *name, unsigned char is_behind_layers, unsigned char type) NAMED(SKYobject__RS_init);
    virtual void RS_loadParams() NAMED(RS_skyDomeLoadParams);
    virtual void RS_release() NAMED(SKYobject__RS_release);
    virtual void RS_draw(int mode, const Vec3 *camera_position, float y_offset) NAMED(RS_skyDomeDraw);
    virtual void RS_update(float seconds) NAMED(SKYobject__RS_update);

    void RS_setOffset(float x, float y, float z)
    {
        offset.u.values[0] = x;
        offset.u.values[1] = y;
        offset.u.values[2] = z;
        transform_changed = 1;
    }

    void RS_setRotation(float x, float y, float z)
    {
        rotation_1.u.values[0] = x;
        rotation_1.u.values[1] = y;
        rotation_1.u.values[2] = z;
        transform_changed = 1;
    }

    void RS_setRotation2(float x, float y, float z)
    {
        rotation_2.u.values[0] = x;
        rotation_2.u.values[1] = y;
        rotation_2.u.values[2] = z;
        transform_changed = 1;
    }

    void RS_setScale(float x, float y, float z)
    {
        scale.u.values[0] = x;
        scale.u.values[1] = y;
        scale.u.values[2] = z;
        transform_changed = 1;
    }

    void RS_setPositionScale(float x, float y, float z)
    {
        position_scale.u.values[0] = x;
        position_scale.u.values[1] = y;
        position_scale.u.values[2] = z;
    }

    // From now on it is drawn with this matrix; its offset is the position.
    void RS_setMatrix(const Matrix34 new_matrix)
    {
        RS_copyMatrix(matrix, new_matrix);
        transform_changed = 0;
        has_own_matrix = 1;
    }

    void RS_setAlpha(unsigned char alpha) { tint.a = alpha; }

    bool RS_isBehindLayers() const { return is_behind_layers != 0; }

    // Whether its rotation has to be set, because it does not turn by itself.
    bool RS_isTurnedByHand() const { return auto_rotate == 0.0f; }

    void RS_setLightSet(unsigned char new_light_set)
    {
        light_set = new_light_set;
        use_extra_light = 1;
    }
};

// It has an animation, whose name is the model's with "_an" behind it.
struct SKYanimatedObject : SKYobject {
    AnimClip *animation;
    float animation_time;
    int is_new; // its pose has to be worked out again

    SKYanimatedObject(ModelNameEntry *model_names) : SKYobject(model_names) {}
    virtual void RS_init(const char *name, unsigned char is_behind_layers, unsigned char type) NAMED(SKYanimatedObject__RS_init);
    virtual void RS_release() NAMED(SKYanimatedObject__RS_release);
    virtual void RS_draw(int mode, const Vec3 *camera_position, float y_offset) NAMED(SKYanimatedObject__RS_draw);
};

// A flat layer of clouds, or something else that is flat and reaches to the horizon. The settings have the names that
// RS_skyLayerLoadParams reads.
struct SkyLayer {
    TextureObject *texture; // own_texture, or that of a model's material
    TextureObject own_texture;
    float height;
    float far_distance; // how far it reaches; 0: as far as the camera sees, and a little more
    float repeats; // of the texture
    float parallax; // how much of the camera's movement shows
    float speed_scale; // with the wind
    float near_ratio; // it fades out between these two; 1 is as far as the camera sees
    float far_ratio;
    Color tint;
    Color add_color; // lightning lights the layer up with it; not with cloud_scatter
    unsigned char bias; // the texture's alpha less this, times 4, is its opacity: where the texture has less, there is no cloud
    unsigned char unk_49[0x4c - 0x49];
    int is_visible;
    int alpha_is_red; // with is_doubled: the texture's alpha is its red, else its green
    int cloud_scatter; // its haze is the one for clouds, whose edges shine before the sun (RS_skyLayerAddScatterStages), not the one of the level
    int alpha6; // the texture's alpha is the opacity as it is, without bias
    unsigned char number; // for its settings, if there are several with the same texture; or 0
    unsigned char is_doubled; // the texture is used twice; the second one moves double_speed times as fast
    float double_speed;
    char name[MAX_SKY_PART_NAME];
    float fluff_density[SKY_VIEWS]; // for each view: of the wisps of cloud, 0 to 1
    int make_fluff; // see RS_skyLayerMakeFluff: wisps of cloud come towards a camera that is near it
    int in_alpha_draw; // it is drawn with SKY_DRAW_IN_FRONT, over the level
};

// A light of a sky (0x7c bytes), with a light set of its own. RS_skyLightLoadParams reads the settings.
struct SkyLight {
    unsigned char light_set;
    Color ambient_color;
    Color directional_color;
    LightAngles directional_angles; // "directional pitch" and "directional yaw", in degrees
    Color directional2_color;
    LightAngles directional2_angles;
    Vec3 direction; // these two from the angles
    Vec3 direction2;
    int overbright;
    char name[MAX_SKY_LIGHT_NAME];
};

struct FeedbackTexture;
struct Lightning;
struct SKYbasic;
struct SKYrotatingStars;
struct SKYstars;
struct SKYbespin;
struct SKYbespinClouds;
struct SKYison;
struct SKYison02;
struct SKYkothlis;
struct SKYkothlisSurface;
struct SKYprefsbeltNight;
struct SKYralltiirSurface;
struct SKYbakuraSpace;
struct SKYendor;
struct SKYendorSpace;
struct SKYgas;
struct SKYgeneric;
struct SKYhoth;
struct SKYmaw;
struct SKYmawSurface;
struct SKYprefsbeltDay;
struct SKYyavin;
struct SKYyavinSurface;
struct L3Dobject;

// Where the level is in the sky of Bespin. In both there is a layer of clouds above it and one below: 1500 units up and down, or, far below the city,
// at 2000 and -13500.
enum { BESPIN_BETWEEN_CLOUDS = 0, BESPIN_UNDER_CITY = 1 };

extern "C" {

// These load the models of a sky and set it up.
void RS_skyInitMainDome(SKYbasic *sky, const char *name); // what they all share; the name of the model for main_dome, or 0
void RS_skyStarsInit(SKYbasic *sky); // SKYstars: only that
void RS_skyRotatingStarsInit(SKYrotatingStars *sky);
void RS_skyBespinInit(SKYbespin *sky);
void RS_skyBespinCloudsInit(SKYbespinClouds *sky, int height, int has_city); // height: one of BESPIN_...
void RS_skyEndorInit(SKYbasic *sky);
void RS_skyIsonInit(SKYison *sky);
void RS_skyIson02Init(SKYison02 *sky);
void RS_skyKothlisInit(SKYkothlis *sky);
void RS_skyKothlisSurfaceInit(SKYkothlisSurface *sky);
void RS_skyPrefsbeltNightInit(SKYprefsbeltNight *sky);
void RS_skyRalltiirSurfaceInit(SKYbasic *sky);
void RS_skyBakuraSpaceInit(SKYbakuraSpace *sky);
void RS_skyMawInit(SKYmaw *sky);
void RS_skyMawSurfaceInit(SKYmawSurface *sky);
void RS_skyEndorSpaceInit(SKYendorSpace *sky, int has_rebels);
void RS_skyYavinSurfaceInit(SKYyavinSurface *sky, int has_clouds);
// These four write the name of a model and return whether it is loaded.
int RS_skyGenericFindDomeModel(SKYgeneric *sky, char *result, int index, int *is_animated); // main_dome (0) or one of domes; is_animated can be 0
int RS_skyGenericFindLayerModel(SKYgeneric *sky, char *result, int index); // for a layer
int RS_skyGenericFindHorizonBandModel(SKYgeneric *sky, char *result); // for the horizon band
int RS_skyGenericFindZoneModel(SKYgeneric *sky, char *result, int index); // for a zone
void RS_skyGenericInit(SKYgeneric *sky, L3Dobject *l3d_obj);
void RS_skyHothInit(SKYhoth *sky, int is_flying);
void RS_skyPrefsbeltDayInit(SKYprefsbeltDay *sky, float cloud_height); // -1: the usual one
void RS_skyYavinInit(SKYyavin *sky, float moon_start_time);
void RS_skySetRegistryFolder(SKYbasic *sky, const char *name); // copies the name into sky_registry_folder

SKYstars *RS_skyStarsCreate(int type);
SKYhoth *RS_skyHothCreate(int type, int is_flying); // these make the others
SKYkothlisSurface *RS_skyKothlisSurfaceCreate(int type);
SKYmawSurface *RS_skyMawSurfaceCreate(int type);
SKYyavin *RS_skyYavinCreate(int type, float moon_start_time);
SKYrotatingStars *RS_skyRotatingStarsCreate(int type);
SKYkothlis *RS_skyKothlisCreate(int type);
SKYison *RS_skyIsonCreate(int type);
SKYison02 *RS_skyIson02Create(int type);
SKYmaw *RS_skyMawCreate(int type);
SKYbespin *RS_skyBespinCreate(int type);
SKYbakuraSpace *RS_skyBakuraSpaceCreate(int type);
SKYprefsbeltNight *RS_skyPrefsbeltNightCreate(int type);
SKYbespinClouds *RS_skyBespinCloudsCreate(int type, int height, int has_city);
SKYendorSpace *RS_skyEndorSpaceCreate(int type, int has_rebels);
SKYyavinSurface *RS_skyYavinSurfaceCreate(int type, int has_clouds);
SKYprefsbeltDay *RS_skyPrefsbeltDayCreate(int type, float cloud_height);
SKYralltiirSurface *RS_skyRalltiirSurfaceCreate(int type);
SKYendor *RS_skyEndorCreate(int type);
SKYgas *RS_skyGasCreate(int type, int has_effects);

extern char sky_registry_folder[]; // the folder of the sky's settings in the registry: "Sky" or another name
extern ModelNameEntry yavin_model_names[]; // the names for the models of Yavin's skies
extern ModelNameEntry rebel_moon_model_names[];
extern ModelNameEntry yavin_planet_model_names[];

}

struct SkyZoneSize {
    float width;
    float length;
};

// Flat clouds that lie around the camera and drift in one direction; one that has gone too far starts again on the other side.
struct SKYzone {
    TextureObject color_texture;
    TextureObject alpha_texture;
    unsigned int count;
    float height; // how high they are: from this on,
    float height_variance; // up to this much more
    float range; // how far from the camera they go
    float speed;
    int draw_behind_layers; // drawn before the layers of clouds
    Vec3 *positions; // from the camera
    float *speeds; // a factor for each
    SkyZoneSize *sizes;
    char name[MAX_SKY_PART_NAME];
};

enum { RAY_OF_GOD_BOTTOM = 0, RAY_OF_GOD_TOP = 1, RAY_OF_GOD_SPOT = 2, RAY_OF_GOD_TEXTURES };
enum { RAYS_OF_GOD_COUNT = 12 };

// In RayOfGod::state.
enum { RAY_OF_GOD_NEW = 0, RAY_OF_GOD_FADES_IN = 1, RAY_OF_GOD_SHINES = 2, RAY_OF_GOD_FADES_OUT = 3 };

// One beam of sunlight that falls through the clouds. "Ray of god" is what the game's textures and settings call it.
struct RayOfGod {
    float distance; // from the center of all rays
    float angle; // around it, in radians
    Vec3 drift; // how far the wind has moved it
    float upper_y;
    float lower_y;
    float upper_width;
    float lower_width;
    float lower_offset; // how far its lower end is from the upper one, sideways
    float fade; // 0 to 1
    float alpha;
    float time_left; // of its state
    float life_time;
    int state; // RAY_OF_GOD_...
};

// One of their textures. Its destructor releases it.
struct RayOfGodTexture : public LoadedTexture {
    ~RayOfGodTexture() { RS_textureFree(this); }
};

// The beams of sunlight of a sky. RS_raysOfGodLoadParams reads the settings.
struct RaysOfGod {
    RayOfGodTexture textures[RAY_OF_GOD_TEXTURES];
    Vec3 wind;
    Vec3 center;
    float min_distance;
    float max_distance;
    float upper_y_pos;
    float ground_y_pos;
    float min_lower_y_pos;
    float max_lower_y_pos;
    float upper_width;
    float min_lower_width;
    float max_lower_width;
    unsigned char unk_e4[0xf4 - 0xe4];
    float min_lower_offset;
    float max_lower_offset;
    float min_alpha;
    float max_alpha;
    float min_lifetime;
    float max_lifetime;
    float min_radian;
    float max_radian;
    float fade_in_time;
    float fade_out_time;
    float blur_x_scale;
    float blur_z_scale;
    float spot_x_scale;
    float spot_z_scale;
    Color tint;
    Color blur_tint;
    Color spot_tint;
    RayOfGod rays[RAYS_OF_GOD_COUNT];
};

enum { MAX_SKY_FLUFF = 80 };

// A wisp of cloud (60 bytes). Its place is seen from the camera of its view, which is at 0 and looks towards -z.
struct SkyFluffParticle {
    Vec3 position;
    Vec3 direction;
    float distance; // how far it has come
    float whole_distance;
    float width; // half of it
    float height; // half of it
    float angle; // in radians
    float fade; // 0 to 1
    unsigned char view;
    Color color;
    unsigned char unk_35[0x38 - 0x35];
    const float *density; // of the clouds that it belongs to

    bool RS_isIn(int other_view) const { return view == other_view; }
};

// The wisps of cloud that fly by when a view is inside of clouds.
struct SkyFluff {
    SkyFluffParticle particles[MAX_SKY_FLUFF];
    TextureObject texture;
    PlaceList *places; // which particles are in use; 0 if there is no texture
    float fade[SKY_VIEWS]; // UNUSED: 1, never read
};

// What SKYbasic::RS_draw draws: DRAW_NORMAL, DRAW_SEE_THROUGH and DRAW_LIGHTS of the other objects.
enum { SKY_DRAW_BEHIND = 1, SKY_DRAW_IN_FRONT = 2, SKY_DRAW_LIGHTS = 6 };

// How many of everything a sky can have.
enum {
    MAX_SKY_OBJECTS = 8,
    MAX_SKY_LAYERS = 4,
    MAX_SKY_ZONES = 4,
    MAX_SKY_LIGHTNING = 2,
    MAX_SKY_LGRP = 2, // light groups
    MAX_SKY_SUNS = 2,
    MAX_SKY_RAYS = 1
};

// A sun that is a picture in the sky; nothing makes one. Where it is and how big is in GAME.
struct SkySun {
    ScreenImage glow;
    ScreenImage disc;
    ScreenImage unk_b8;
    int is_visible;
};

// Of all these arrays, the entry after the last one in use is 0. The settings have the names that RS_skyLoadParams reads.
struct SKYbasic : R3Object {
    SKYobject *objects[MAX_SKY_OBJECTS]; // its parts apart from main_dome
    SkyLayer *layers[MAX_SKY_LAYERS];
    SKYzone *zones[MAX_SKY_ZONES];
    Lightning *lightnings[MAX_SKY_LIGHTNING];
    SkyLight *lights[MAX_SKY_LGRP];
    SkySun *suns[MAX_SKY_SUNS];
    RaysOfGod *rays[MAX_SKY_RAYS];
    int fog_enable;
    int layered_fog_enable;
    int layers_at_far_z; // the layers are as far away as the rest of the sky, so that everything in the level covers them
    unsigned char heat_alpha; // 0: the air does not flicker from the heat
    float heat_distance; // how far around the camera it is drawn
    SimpleShape *heat; // what is drawn for it, made when it is needed
    float y_offset[2]; // of the parts, for a camera at the height y_cam_pos; between and beyond the two it changes evenly
    float y_cam_pos[2];
    unsigned char parallax; // else it is always y_offset[0]
    unsigned char has_horizon_band;
    float horizon_band_scale;
    float horizon_band_bias;
    float dome_radius; // these two from main_dome, for the horizon band
    float dome_center_height; // as a part of its diameter
    TextureObject horizon_band_texture;
    SKYobject main_dome;
    SkyFluff *fluff; // the wisps of cloud

    SKYbasic(int type) NAMED(SKYbasic__ctor);
    virtual void RS_draw(int mode) NAMED(SKYbasic__RS_draw);
};

struct SKYbespin : SKYbasic {
    SKYobject inner_clouds;
    SKYobject outer_clouds;
    SkyLayer upper_clouds;

    SKYbespin(int type) : SKYbasic(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

// Bespin between the clouds, or far below the city.
struct SKYbespinClouds : SKYbasic {
    SKYobject inner_clouds;
    SKYobject outer_clouds;
    SKYobject city; // far away
    SkyLayer lower_clouds;
    SkyLayer upper_clouds;

    SKYbespinClouds(int type) : SKYbasic(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
};

struct SKYstars : SKYbasic {
    SKYstars(int type) : SKYbasic(type) {}
    virtual void RS_delete();
};

struct SKYrotatingStars : SKYstars {
    int is_rotating;
    Curve speed; // in degrees per second
    Curve direction_x; // -1 to 1
    Curve direction_y;
    LightAngles rotation; // of main_dome, in degrees
    float current_speed;
    float time_left; // until it chooses another direction and speed at random

    SKYrotatingStars(int type) : SKYstars(type) {}
    virtual void RS_delete();
    virtual void RS_update();
};

// The stars take so many seconds to get to another direction and speed.
inline void RS_starsTurnTowards(SKYrotatingStars *stars, float direction_x, float direction_y, float speed, float time)
{
    RS_curveMoveTo(&stars->direction_x, direction_x, time, CURVE_LINEAR);
    RS_curveMoveTo(&stars->direction_y, direction_y, time, CURVE_LINEAR);
    RS_curveMoveTo(&stars->speed, speed, time, CURVE_LINEAR);
}

struct SKYendor : SKYbasic {
    SKYendor(int type) : SKYbasic(type) {}
    virtual void RS_delete();
};

struct SKYralltiirSurface : SKYbasic {
    SKYralltiirSurface(int type) : SKYbasic(type) {}
    virtual void RS_delete();
};

struct SKYison : SKYbasic {
    SKYobject nebula;

    SKYison(int type) : SKYbasic(type) {}
    virtual void RS_delete();
};

struct SKYison02 : SKYbasic {
    SKYobject nebula;

    SKYison02(int type) : SKYbasic(type) {}
    virtual void RS_delete();
};

struct SKYordMantellSpace : SKYbasic {
    SKYordMantellSpace(int type) : SKYbasic(type) {}
    virtual void RS_delete();
};

struct SKYkothlis : SKYbasic {
    SKYobject planets;

    SKYkothlis(int type) : SKYbasic(type) {}
    virtual void RS_delete();
};

struct SKYprefsbeltNight : SKYbasic {
    SKYobject atmosphere;

    SKYprefsbeltNight(int type) : SKYbasic(type) {}
    virtual void RS_delete();
};

struct SKYkothlisSurface : SKYbasic {
    SKYobject clouds;
    SKYzone zones_of_clouds[2];
    float cloud_angle; // in degrees

    SKYkothlisSurface(int type) : SKYbasic(type) {}
    virtual void RS_delete();
    virtual void RS_update();
};

// Hoth, both in the air and on the ground.
struct SKYhoth : SKYbasic {
    unsigned char is_flying;
    float time;
    SKYobject middle_clouds; // three rings at the horizon
    SKYobject outer_clouds;
    SKYobject inner_clouds;
    SkyLayer lower_clouds; // the only one of these layers if is_flying is 0
    SkyLayer lower_clouds_2; // dark and just above ground, only seen from above the clouds: probably their shadow
    SkyLayer upper_clouds;
    SkyLayer ground; // stands for the landscape, for a view above the clouds
    unsigned char is_above_clouds[SKY_VIEWS]; // for each view
    unsigned char shows_ground[SKY_VIEWS]; // likewise; the same as is_above_clouds
    float cloud_density[SKY_VIEWS]; // of the clouds that the view flies through, 0 to 1
    float upper_cloud_height[SKY_VIEWS]; // of upper_clouds: always far above the camera

    SKYhoth(int type) : SKYbasic(type) {}
    virtual void RS_draw(int mode);
    virtual void RS_delete();
};

struct SKYbakuraSpace : SKYbasic {
    SKYobject planet;
    SKYobject moon;
    SKYobject ice_moon;

    SKYbakuraSpace(int type) : SKYbasic(type) {}
    virtual void RS_delete();
};

struct SKYendorSpace : SKYbasic {
    SKYobject deathstar;
    SKYobject stratosphere; // "EndorSpaceStrat"
    SKYobject endor;
    SKYobject clouds;
    SKYobject sun;
    SKYobject rebels; // their ships, far away
    float cloud_angle; // in degrees
    SkyLight light; // for Endor and its clouds

    SKYendorSpace(int type) NAMED(SKYendorSpace__ctor);
    virtual void RS_delete();
    virtual void RS_update();
};

enum { MAX_GAS_BEADS = 2 };

// The sky of a gas planet. With has_effects, for the level that flies through the gas, it has moving textures.
struct SKYgas : SKYbasic {
    FeedbackTexture *distortion;
    FeedbackTexture *clouds; // seen from far away
    FeedbackTexture *near_clouds; // and near the beads
    Material *sky_material;
    Material *gas_material;
    SKYobject gas;
    SKYobject stars;
    unsigned char has_effects;
    Vec3 path_direction; // the sum of the last ones: which way the path through the level goes
    unsigned int path_direction_count;
    unsigned char added_alpha;
    float scroll;
    Vec3 bead_places[MAX_GAS_BEADS]; // the rooms with the model fltgasplanetplsrbead
    float bead_radii[MAX_GAS_BEADS]; // never read
    unsigned char bead_count;
    unsigned char nearness; // to a bead: 255 is there

    SKYgas(int type) : SKYbasic(type) {}
    void RS_init(int has_effects) NAMED(SKYgas__RS_init);
    virtual void RS_draw(int mode) NAMED(SKYgas__RS_draw);
    virtual void RS_delete() NAMED(SKYgas__RS_delete); // removes it with all that it has made
};

enum { MAX_GENERIC_DOMES = 4 };

// The sky that the level's data describes.
struct SKYgeneric : SKYbasic {
    unsigned char dome_count; // apart from main_dome
    unsigned char layer_count;
    unsigned char zone_count;
    SKYobject *domes[MAX_GENERIC_DOMES];
    SkyLayer *own_layers; // arrays with so many of them
    SKYzone *own_zones;
    L3Dobject *l3d_obj; // its name is the first part of the names of all models and textures
    SkyLight own_lights[MAX_SKY_LGRP];
    Lightning *lightning; // or 0
    RaysOfGod *rays_of_god; // or 0
    float time;

    SKYgeneric(int type) : SKYbasic(type) {}
    virtual void RS_delete();
    virtual void RS_update();
    virtual void RS_draw(int mode);
    static int RS_load(L3Dobject *l3d_obj) NAMED(SKYgeneric__RS_load);
};

// The Maw, in the air and on the ground.
struct SKYmaw : SKYbasic {
    SKYobject asteroid_belt_1;
    SKYobject asteroid_belt_2;
    SKYobject hole_inner;
    SKYobject hole_outer;
    SKYobject planet;
    float hole_angle; // in degrees; the inner part turns at half the speed

    SKYmaw(int type) NAMED(SKYmaw__ctor);
    virtual void RS_draw(int mode);
    virtual void RS_delete();
    virtual void RS_update();
};

struct SKYmawSurface : SKYbasic {
    SKYobject asteroid_belt_1;
    SKYobject asteroid_belt_2;
    SKYobject hole_inner;
    SKYobject hole_outer;
    SKYobject atmosphere;
    float hole_angle; // in degrees; the inner part turns at half the speed

    SKYmawSurface(int type) NAMED(SKYmawSurface__ctor);
    virtual void RS_draw(int mode);
    virtual void RS_delete();
    virtual void RS_update();
};

struct SKYprefsbeltDay : SKYbasic {
    SKYobject inner_clouds;
    SKYobject middle_clouds;
    SKYobject outer_clouds;
    unsigned char unk_474[0x480 - 0x474];
    SkyLayer clouds;

    SKYprefsbeltDay(int type) : SKYbasic(type) {}
    virtual void RS_update();
    virtual void RS_delete();
};

struct SKYyavin : SKYbasic {
    SKYanimatedObject yavin;
    SKYanimatedObject rebel_moon; // it flies past Yavin
    SKYobject stratosphere; // "YavinStrat"
    SkyLight light; // for Yavin
    float time;
    float yavin_speed; // of its animation, which goes from 0 to 1: a full turn takes 11 minutes
    float moon_speed; // the same for the moon
    float moon_start_time;
    float fall_speed; // of Yavin's way down

    SKYyavin(int type) : SKYbasic(type), yavin(yavin_model_names), rebel_moon(rebel_moon_model_names) {}
    virtual void RS_update();
    virtual void RS_delete();
    virtual void RS_draw(int mode);
};

struct SKYyavinSurface : SKYbasic {
    SKYanimatedObject yavin;
    SKYobject crown;
    SKYobject inner_clouds;
    SKYobject middle_clouds;
    SKYobject outer_clouds;
    SKYzone zones_of_clouds[2];
    float time;
    float yavin_speed; // of its animation, which goes from 0 to 1
    SkyLayer clouds; // only in some levels
    SkyLight light; // for Yavin and its crown

    SKYyavinSurface(int type) NAMED(SKYyavinSurface__ctor);
    virtual void RS_update();
    virtual void RS_delete();
    virtual void RS_draw(int mode);
};

extern "C" {

// The parts of a sky, which all skies share.
void RS_skySetParallax(SKYbasic *sky, int parallax, float y_offset_0, float y_offset_1, float y_cam_pos_0, float y_cam_pos_1);
float RS_skyGetParallaxYOffset(const SKYbasic *sky); // how far the parts are moved up now
void RS_skyLoadParams(SKYbasic *sky); // all these take settings of the level's data from the registry, if there are any
void RS_skyLayerLoadParams(SkyLayer *layer);
void RS_skyZoneLoadParams(SKYzone *zone);
void RS_lightningLoadParams(Lightning *lightning);
void RS_skyLightLoadParams(SkyLight *light);
void RS_raysOfGodLoadParams(RaysOfGod *rays);
// Puts a texture with a gradient over main_dome, around the horizon. The scale and the bias say where it begins and ends.
void RS_skySetHorizonBand(SKYbasic *sky, int has_horizon_band, const char *texture_name, float scale, float bias);
void RS_skyAddDomeObject(SKYbasic *sky, SKYobject *object, const char *name, unsigned char type, unsigned char is_behind_layers); // sets it up and adds it
void RS_skyAddLayer(SKYbasic *sky, SkyLayer *layer, const char *name, float height, float repeats, float parallax, float speed_scale,
    float far_distance, int bias, int alpha_is_red, const Color *tint, int number); // so do these. tint: 0 for white
void RS_skyAddZone(SKYbasic *sky, SKYzone *zone, const char *name, float height, float height_variance, float speed, int count, int draw_behind_layers);
void RS_skyAddLightning(SKYbasic *sky, Lightning *lightning, const char *name, SkyLayer *layer);
void RS_skyAddRaysOfGod(SKYbasic *sky, RaysOfGod *rays, const char *name);
void RS_skyAddLight(SKYbasic *sky, SkyLight *light, const Color *ambient_color, const Color *directional_color, const char *name, float pitch, float yaw,
    int overbright, const Color *directional2_color, float pitch2, float yaw2);
void RS_skyLayerInit(SkyLayer *layer, const char *name, float height, float repeats, float parallax, float speed_scale, float far_distance,
    int bias, int alpha_is_red, const Color *tint, int number);
void RS_skyZoneInit(SKYzone *zone, const char *name, float height, float height_variance, float speed, int count, int draw_behind_layers);
void RS_lightningInit(Lightning *lightning, const char *name, SkyLayer *layer);
void RS_raysOfGodInit(RaysOfGod *rays, const char *name); // the name is not used
void RS_skyLightInit(SkyLight *light, const Color *ambient_color, const Color *directional_color, const char *name, float pitch, float yaw,
    int overbright, const Color *directional2_color, float pitch2, float yaw2);
void RS_fluffInit(SkyFluff *fluff, const char *texture_name);
// These free what a part has. The part itself stays.
void RS_skyLayerFree(SkyLayer *layer);
void RS_skyZoneFree(SKYzone *zone);
void RS_lightningFree(Lightning *lightning);
void RS_skyLightFree(SkyLight *light);
void RS_skySunFree(SkySun *sun);
void RS_raysOfGodFree(RaysOfGod *rays);
void RS_fluffFree(SkyFluff *fluff);
// These update a part for one frame.
void RS_skyLayerMakeFluff(SkyLayer *layer, float seconds);
void RS_skySunUpdate(SkySun *sun, float seconds);
void RS_raysOfGodUpdate(RaysOfGod *rays, float seconds);
void RS_fluffUpdate(SkyFluff *fluff, float seconds);
int RS_fluffUpdateParticle(SkyFluffParticle *particle, float seconds); // returns 0 when it is over
// These draw a part.
void RS_skyLayerDraw(SkyLayer *layer, int mode, const Vec3 *camera_position);
void RS_skyLightApply(SkyLight *light, int mode); // turns it on
void RS_skySunDraw(SkySun *sun, int is_glow); // is_glow: the glow and the disc behind the level, else only the disc over it
void RS_raysOfGodSetupDraw(const Color *tint); // sets up drawing them; it does not use the color
void RS_raysOfGodDraw(RaysOfGod *rays, int mode);
void RS_fluffDrawParticle(SkyFluffParticle *particle);
void RS_fluffDraw(SkyFluff *fluff, int view);
void RS_skyDrawLayers(SKYbasic *sky, int mode, const Vec3 *camera_position);

void RS_skyInitHeat(SKYbasic *sky, unsigned char heat_alpha); // makes what is drawn for the heat
float RS_skyLayerGetCameraDistance(const SkyLayer *layer); // how far above or below the camera it is
void RS_skyLightSetAngles(SkyLight *light, float pitch, float yaw); // sets the angles of the first light
void RS_skyLightSetSecondAngles(SkyLight *light, float pitch, float yaw); // and of the second one
void RS_raysOfGodRestart(RaysOfGod *rays); // all rays start again
void RS_skyObjectSetModelFlags(SKYobject *object, int flags); // sets flags of its model instance
void RS_skyAnimatedObjectSetPart(SKYanimatedObject *object, int part, float value); // sets the value of one part, if it has an animation
void RS_skyRotatingStarsTurn(SKYrotatingStars *sky);
void RS_skyRotatingStarsTurnTowards(SKYrotatingStars *stars, float direction_x, float direction_y, float speed, float time);
void RS_fluffInitParticle(SkyFluffParticle *particle, unsigned char view, const Color *color, const float *density);
void RS_lightningSetOn(unsigned char is_on); // sets is_lightning_on

// The colors of what no light reaches and of the light itself, for the parts of a sky that have their own light.
extern const Color endor_space_ambient_color; // Endor
extern const Color endor_space_directional_color;
extern const Color sky_generic_ambient_color; // SKYgeneric
extern const Color sky_generic_directional_color;
extern const char *sky_generic_light_names[MAX_SKY_LGRP]; // the names of the settings of its two lights
extern ModelNameEntry animated_sky_model_names[]; // the names for its animated models
extern const Color yavin_ambient_color; // Yavin from space
extern const Color yavin_directional_color;
extern const Color yavin_surface_ambient_color; // Yavin from its moon
extern const Color yavin_surface_directional_color;
extern SkyFluff *current_fluff; // that of the sky, for RS_fluffSpawn
extern float sky_cloud_least_speed; // these four: the lowest speed and size of the clouds of a SKYzone, and how much more they can be
extern float sky_cloud_speed_random;
extern float sky_cloud_least_size;
extern float sky_cloud_size_random;
extern const char *ray_of_god_texture_names[RAY_OF_GOD_TEXTURES]; // the names of the textures


void RS_fluffSpawn(int view, const Color *color, const float *density); // a wisp of cloud that comes towards the view
void RS_skyZoneDraw(SKYzone *zone, int mode, const Vec3 *camera_position);
void RS_skyZoneUpdate(SKYzone *zone, float seconds); // moves them
// Gives one a new height, speed and size at random, and a new place as well if moves is not 0.
void RS_skyZoneResetCloud(SKYzone *zone, int index, int moves);
void RS_skyUpdate(SKYbasic *sky);
void RS_skyFree(SKYbasic *sky); // frees everything that its parts have

}

#endif
