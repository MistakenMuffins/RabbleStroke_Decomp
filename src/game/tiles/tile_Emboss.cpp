#include "ai/homing.h"
#include "math_asm.h"
#include "tiles/tile_map.h"

#define LOOK_DISTANCE 550.0f
#define LOOK_ANGLE 20.0f // in degrees
#define NEAR_DISTANCE 85.0f // up to here the relief is the weakest
#define FADE_LENGTH 450.0f // and from so much further away on it is the strongest

// Works out how strong the relief of the tiles of the ground is drawn (TileInfo::emboss_scale), from how far away the nearest thing in front
// of the camera is: looks 550 units ahead and a little down, straight on and 20 degrees to each side. RS_tileMapBeginDraw stores the result.
float RS_tilesGetEmbossScale(ViewCamera *camera)
{
    float nearest = 1e10f;

    for (int i = -1; i <= 1; i++) {
        Vec3 direction;
        Quaternion rotation;
        GroundHit hit;

        RS_quatFromAxisDeg(&rotation, &camera->up[0], i * LOOK_ANGLE);
        RS_vec3RotateByQuat(&direction, &camera->forward[0], &rotation);
        direction.u.values[0] *= 0.7f;
        direction.u.values[1] = direction.u.values[1] * 0.7f + -0.3f;
        direction.u.values[2] *= 0.7f;

        if (RS_groundRaycast(&camera->position, &direction, LOOK_DISTANCE, RAY_LANDSCAPE, &hit) && hit.distance < nearest)
            nearest = hit.distance;
    }

    float distance = RS_clamp(nearest - NEAR_DISTANCE, 0.0f, FADE_LENGTH) * (1.0f / FADE_LENGTH);
    TileSettings *settings = current_tiles->settings;

    return RS_max(distance * settings->emboss_depth_scale + settings->emboss_depth_scale_bias, 1e-7f);
}
