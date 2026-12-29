#ifndef PROJECTED_LIGHT_H
#define PROJECTED_LIGHT_H

// Lights that throw a picture on what they shine on, like a slide projector (shading/). A model remembers up to three of them.

#include "shading/chip_lights.h"
#include "graphics/image.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

enum { PROJECTED_LIGHT_COUNT = 512, PROJECTED_LIGHT_NONE = 0xffff };

// Bits of ProjectedLight::flags.
enum {
    PROJECTED_LIGHT_MODULATES_AMBIENT = 0x1, // it also colors the light that comes from everywhere
    PROJECTED_LIGHT_USES_NORMALS = 0x2, // its picture is read by which way a surface faces, not by its place
    PROJECTED_LIGHT_HAS_TEXTURE_2 = 0x4,
    PROJECTED_LIGHT_USES_TEXTURE_2 = 0x8,
    PROJECTED_LIGHT_DIRECTIONAL = 0x10, // at most one of these two
    PROJECTED_LIGHT_SPOT = 0x20,
    PROJECTED_LIGHT_INVERTED = 0x40, // the brighter its picture, the darker it is
    PROJECTED_LIGHT_ADDITIVE = 0x100, // it is added to the color, not multiplied with it
    PROJECTED_LIGHT_HAS_DISTANCE_MATRIX = 0x200
};

struct ProjectedLight {
    unsigned short flags; // PROJECTED_LIGHT_...
    unsigned char unk_2[0x4 - 0x2];
    Matrix34 view_matrix; // the same as matrix, but from what the view sees: see RS_projectedLightLoadMatrix
    Matrix34 distance_matrix; // to a place in a ramp from bright to dark (shadow_textures->ramp): how it gets darker with the distance
    Matrix34 matrix; // to a place in the picture
    TextureObject texture;
    TextureObject texture_2; // instead of texture, with PROJECTED_LIGHT_USES_TEXTURE_2
    TextureObject *other_texture; // instead of texture, or 0
    Vec3 direction;
    Vec3 position;
    float distance; // these two are for PROJECTED_LIGHT_SPOT: how far it reaches
    float angle; // of its cone, in degrees
    LightObject light;
    unsigned char ambient; // how bright its picture still is on what faces away from it
    unsigned char brightness;
    unsigned short number; // its place in ProjectedLights::all_lights
    unsigned char matrix_view; // these are the views and the frames (ShadingState::frame_count) that view_matrix and light are right for
    unsigned char light_view;
    int matrix_frame;
    int light_frame;

    ProjectedLight() NAMED(ProjectedLight__ctor);
    ProjectedLight(TextureObject *texture) NAMED(ProjectedLight__ctorWithTexture);
    ProjectedLight(TextureFile *file, TextureFile *file_2) NAMED(ProjectedLight__ctorWithFiles); // both can be 0
    ~ProjectedLight();
};

// Up to three lights in one word: ten bits for the number of each, all of them set for none.
enum { LIGHT_LIST_SIZE = 3, LIGHT_LIST_BITS = 10, LIGHT_LIST_NONE = 0x3ff };

struct LightList {
    unsigned int numbers;
    unsigned char count;
    unsigned char modulates_ambient; // PROJECTED_LIGHT_MODULATES_AMBIENT of the first one
    unsigned char is_off; // while a cutscene hides the level: none of them counts then

    int RS_getCount() const { return is_off ? 0 : count; }
    int RS_modulatesAmbient() const { return modulates_ambient != 0; }
};

struct LightTextureSettings; // level.h

enum { LIGHT_NUMBERS_MASK = 0x3fffffff, LIGHT_NUMBERS_MODULATE_AMBIENT = 0x40000000 }; // RS_lightListPack: the three numbers, and modulates_ambient
enum { LIGHT_NUMBERS_NONE = 0x7fffffff }; // LightList::numbers where there are no lights (RenderState::light_numbers).

// WorldLights::motions: how RS_worldLightsUpdate moves a picture.
enum { WORLD_LIGHT_SWAYS = 0, WORLD_LIGHT_MOVES_WITH_CLOUDS = 1, WORLD_LIGHT_FOLLOWS_CAMERA = 2 };

// The lights of a level that throw a picture on everything: what RS_worldLightsCreate makes from the level's LightTextureSettings.
struct WorldLights {
    const LightTextureSettings *settings;
    ProjectedLight *lights[2];
    unsigned char kinds[2]; // WORLD_LIGHT_TEXTURE or WORLD_LIGHT_GRADIENT
    unsigned char motions[2]; // WORLD_LIGHT_SWAYS and so on: LightTextureSettings::motion
    ColorRamp *gradient; // or 0
    LightList *list;
    float time;
};

extern "C" {

extern WorldLights *world_lights;
extern float following_light_picture_scale; // these two are for RS_worldLightFollowCamera; only it reads them
extern float following_light_slope;
extern const float world_light_gradient_places[4]; // the places of the four colors

unsigned short RS_projectedLightsTakeNumber(ProjectedLights *lights); // takes a free number, or PROJECTED_LIGHT_NONE
void RS_projectedLightInit(ProjectedLight *light); // for the constructors
ProjectedLight *RS_worldLightsGetLight(int number); // one of the lights that are on (RS_worldLightsGetList)
void RS_projectedLightUseSecondTexture(ProjectedLight *light, int uses_texture_2); // texture_2 instead of texture, if it has one
void RS_projectedLightSetMatrix(ProjectedLight *light, Matrix34 matrix);
void RS_projectedLightSetDistanceMatrix(ProjectedLight *light, Matrix34 matrix); // sets distance_matrix, for the texture of how the light gets darker; 0: none
void RS_projectedLightSetTexture(ProjectedLight *light, TextureObject *texture);
void RS_projectedLightSetDirectional(ProjectedLight *light, const Vec3 *direction, unsigned char ambient); // it shines from far away
// It shines from one place into a cone.
void RS_projectedLightSetSpot(ProjectedLight *light, const Vec3 *position, const Vec3 *direction, unsigned char ambient, float distance, float angle);
void RS_projectedLightSetBrightness(ProjectedLight *light, unsigned char brightness);
void RS_projectedLightSetModulatesAmbient(ProjectedLight *light, int is_on); // these set one flag each
void RS_projectedLightSetAdditive(ProjectedLight *light, int is_on);
void RS_projectedLightSetUsesNormals(ProjectedLight *light, int is_on);
void RS_projectedLightSetDirectionalFlag(ProjectedLight *light, int is_on);
void RS_projectedLightSetSpotFlag(ProjectedLight *light, int is_on);
void RS_projectedLightSetClamped(ProjectedLight *light, int clamps); // whether the picture is there once and not repeated
void RS_worldLightSetGradientMatrix(ProjectedLight *light);
void RS_worldLightFollowCamera(ProjectedLight *light, float offset, float camera_angle); // these two set the light's matrix
void RS_worldLightSetGroundMatrix(ProjectedLight *light, float scale, float offset_x, float offset_y, float slope_x, float slope_y);
void RS_projectedLightLoadMatrix(ProjectedLight *light, int i); // these two give the graphics chip what it needs to draw with a light: the matrix
void RS_projectedLightLoadChipLight(ProjectedLight *light); // and the light itself

void RS_lightListClear(LightList *list); // makes it empty
void RS_lightListAdd(LightList *list, const ProjectedLight *light);
void RS_lightListRemoveLast(LightList *list, const ProjectedLight *light); // removes the last one, which light should be: it is not looked at
ProjectedLight *RS_lightListGet(const LightList *list, int i);
unsigned int RS_lightListPack(const LightList *list); // the numbers, with modulates_ambient in the second highest bit

}

#endif
