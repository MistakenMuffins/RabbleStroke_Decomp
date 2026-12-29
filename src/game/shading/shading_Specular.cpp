#include "graphics/image.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/shadow.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"

extern "C" {

// Looks for the ground that the shadow of something falls on, in the direction of the light. size: how large the shadow is there. alpha: 0 if there
// is none, or if it is too far away; it gets less when the ground is far away from the thing or the thing from the camera. Returns how far away it is,
// from 0 to 1 at the distance where it can't be seen any more; larger things can be seen from further away.
float RS_shadowFindGround(const Sphere *sphere, float radius, GroundHit *ground, float *size, unsigned char *alpha)
{
    ShadowTextures *shadows = shadow_textures;

    *size = radius * shadows->length_factor;

    // From half the camera distance for a size of 5 to 4 times that for 100.
    float farthest = RS_clamp(*size, 5.0f, 100.0f) - 5.0f;

    farthest = farthest * (3.5f / 95.0f) + 0.5f;
    farthest *= shadows->camera_distance;

    float distance = RS_vec3Distance(&sphere->center, &current_view->camera->position);

    if (distance < farthest) {
        const Vec3 *direction = RS_shadowsGetLightDirection();
        Vec3 start;

        start.RS_setAlong(sphere->center, *direction, -radius * 0.5f);
        if (RS_collideLine(&start, direction, radius * 0.5f + shadows->distance, RAY_LANDSCAPE | RAY_TILES, ground, 0, 0, 0, 0)
            && RS_sphereInView(&ground->position, *size, &current_view->camera->planes)) {
            // From here on farthest is how far away it is, 0 to 1, and distance how much of the shadow is left there.
            farthest = distance / farthest;
            distance = farthest - 0.9f; // it gets less over the last tenth
            distance = 1.0f - RS_clamp(distance * 10.0f, 0.0f, 1.0f);

            // How much is left there by how high above the ground the thing is: it gets less over the last fifth.
            float height = RS_vec3Distance(&sphere->center, &ground->position) / shadows->distance;
            height = 1.0f - RS_clamp(height - 0.8f, 0.0f, 0.2f) * 5.0f;

            *alpha = (unsigned char)(shadow_textures->alpha * height * distance);
            return farthest;
        }
    }
    *alpha = 0;
    return 1.0f;
}

// Loads the two pictures of a bright spot that materials shine with.
ShineTextures *RS_shineTexturesLoad()
{
    ShineTextures *shine = (ShineTextures *)RS_memAlloc(sizeof(ShineTextures), 0);
    TextureFile *file = RS_packagesFindFile("highLight_phong", 0);

    RS_textureInitFromFile(&shine->textures[0], 0, file, 0, 0, 0.0f);
    file = RS_packagesFindFile("highLight_blinn", 0);
    RS_textureInitFromFile(&shine->textures[1], 0, file, 0, 0, 0.0f);
    shine->size = file->width; // that of the second one stands for both
    return shine;
}

// Frees the pictures of a bright spot.
void RS_shineTexturesFree(ShineTextures *shine)
{
    if (shine)
        RS_memFree(shine);
}

}
