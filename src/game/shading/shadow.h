#ifndef SHADOW_H
#define SHADOW_H

// The shadows that objects throw on the ground and on each other.

#include "models/model.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "math/vector.h"
#include "graphics/viewport.h"

// The shadow of one model as seen from the light: three textures of 8 bit greys, two of them half as wide and high (made by RS_modelShadeCreate).
struct ModelShade {
    unsigned char has_other_model; // since its pictures were made
    unsigned char falls_behind_middle; // whether the shadow only falls on what is further from the light than about the middle of the model, see RS_materialStagesShadow
    unsigned short size; // of the first picture
    TextureObject textures[3]; // the last one is only used if views_with_back or views_with_blur is set
    void *pixels[3];
    AnimState *animation; // of the model that throws it
    float radius; // of what the pictures show
    Matrix34 light_matrix; // from the world to the light's view
    // Both for each view, from ModelShadeUser. 0: it is not there.
    unsigned char alpha[2]; // how strong it is on the model itself: it fades with the model's own distance (RS_modelInstanceCastShadow)
    unsigned char ground_alpha[2]; // on the ground and on the objects of GRP_FX_SHADOW_RECEIVER
    // One bit for each view: which of the pictures it needs. From bits 0x40 and 0x800 of ModelInstance::shadow_flags (RS_modelInstanceCastShadow).
    unsigned char views_with_back; // the third picture: where one part of the model stands behind another; RS_modelShadeAddStages adds its stage then
    unsigned char views_with_blur; // the third picture blurred
    // These two are set by RS_modelShadeDrawTextures: bits 0x100 and 0x200 of ModelInstance::shadow_flags
    unsigned char is_never_flat; // not 0: RS_portalProjectedShadowsDraw never draws it as a flat square
    unsigned char is_on_objects; // it is drawn on the objects of GRP_FX_SHADOW_RECEIVER (RS_modelShadesDrawOnObjects)
    Vec3 axes[3]; // the directions of the model's axes, kept from the last time
    Vec3 direction; // of the light when the pictures were made

    void RS_setAlpha(int view, unsigned char new_alpha, unsigned char new_ground_alpha)
    {
        alpha[view] = new_alpha;
        ground_alpha[view] = new_ground_alpha;
    }
    void RS_setViews(unsigned char new_views_with_back, unsigned char new_views_with_blur)
    {
        views_with_back = new_views_with_back;
        views_with_blur = new_views_with_blur;
    }
    // How many texture maps it needs in a view.
    int RS_getMapCount(int view) const
    {
        unsigned char strength = alpha[view];
        int count = 2;

        if (views_with_back >> view & 1 && strength >= 254)
            count = 3;
        return count;
    }
};

// Textures that all shadows need, and the material that shadows are drawn with. RS_shadowTexturesCreate makes them.
struct ShadowTextures {
    TextureObject ramp; // 256 x 4: its brightness and alpha go evenly from 0 at the left to 1 at the right
    TextureObject mirrored_ramp; // the same, but it goes back to 0 where it would start again
    void *ramp_pixels;
    TextureObject tent_ramp; // from 0 at both sides to 1 in the middle
    void *tent_ramp_pixels; // its pixels
    TextureObject edge_mask; // 128 x 4: 1, but 0 at the left and right edge
    void *edge_mask_pixels; // its pixels
    Material model_material; // the pictures of the models are drawn with it
    Material material;
    Viewport *viewport; // that the pictures are drawn in
    unsigned char anim_view; // from RS_animViewAllocate
    unsigned char change_bit; // the number of the bit in AnimState::changes for the shadows
    // From here on: how the level wants them (RS_shadowsSetSettings).
    float distance;
    float camera_distance;
    unsigned char alpha;
    unsigned char has_own_light;
    unsigned char unk_2de[0x2e0 - 0x2de];
    Vec3 own_direction; // of the light, if it is not that of the light set
    float length_factor; // 1 / how steep the light is
    Vec3 direction; // the light set's, made steeper if it is very flat
};

extern "C" {

void RS_modelShadeSetCurrent(const Sphere *ground, ModelShade *shade); // which shadow is drawn on the objects now; 0: none
extern const Sphere *current_shade_ground; // these two: what RS_modelShadeSetCurrent was told last
extern ModelShade *current_shade;
extern ShadowTextures *shadow_textures;
extern ModelShade *loaded_shade; // these two: what the texture matrices were last set up for by RS_shadowMatricesLoad
extern unsigned char loaded_shade_has_distance;
extern int shadow_light; // the light of the graphics chip that the shadows come from, while there is one

void RS_shadowLightBegin(); // sets up the light that the shadows come from, before shadows are drawn on something
void RS_shadowLightEnd(); // and after it
const Vec3 *RS_shadowsGetLightDirection(); // which way the light shines that they come from
void RS_shadowMatricesForget(); // forgets what the texture matrices were set up for
// Draws the pictures of a model's shadow, if they are not right any more. interval: how many frames they stay at least. detail: 1: MESH_FARTHEST_DETAIL, 2: MESH_NEAREST_DETAIL, 3: MESH_DETAIL_BY_BIAS;
// 0: by its real distance.
void RS_modelShadeDrawTextures(ModelShade *shade, Matrix34 matrix, const Vec3 *center, float radius, int interval, int detail, int is_never_flat, int is_on_objects);
int RS_modelShadeNeedsRedraw(ModelShade *shade, Matrix34 matrix, const Vec3 *direction, int interval); // whether they have to be drawn again
void RS_shadowMatricesLoad(ModelShade *shade, Matrix34 from_camera, int needs_distance); // sets up the texture matrices for its pictures

}

#endif
