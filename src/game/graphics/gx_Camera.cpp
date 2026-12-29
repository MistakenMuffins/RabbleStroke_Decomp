#include "graphics/view.h"
#include "models/model.h"
#include "objects/object_table.h"

// From an angle in degrees to half of it in radians, and from half an angle in radians to all of it in degrees.
#define HALF_DEGREES_TO_RADIANS 0.00872664619f
#define RADIANS_TO_TWICE_DEGREES 114.59156f

// Nothing nearer than this can be drawn.
#define NEAREST_DISTANCE 0.15f

// Clears the camera of a view: it sees 45 degrees, looks along the z axis and stands at 0.
void RS_cameraReset(ViewCamera *camera)
{
    RS_memClear(camera, sizeof(ViewCamera));

    camera->aspect_scale = 1.0f;
    camera->view_angle = 45.0f;
    camera->near_distance = NEAREST_DISTANCE;
    camera->far_distance = 5000.0f;
    camera->unk_9c = 0.2f;
    camera->unk_a0 = 5.5f;
    camera->has_fixed_sides = 0;
    camera->corner_count = 5;
    camera->top = 1.0f;
    camera->bottom = -1.0f;
    camera->left = -1.0f;
    camera->right = 1.0f;

    for (unsigned int i = 0; i < 2; i++) {
        camera->side[i] = x_vector;
        camera->up[i] = y_vector;
        camera->forward[i] = z_vector;
    }
}

// Puts four vectors into the columns of a matrix.
inline void RS_setColumns(Matrix34 matrix, const Vec3 &x, const Vec3 &y, const Vec3 &z, const Vec3 &position)
{
    float *row_0 = matrix[0];
    float *row_1 = matrix[1];
    float *row_2 = matrix[2];

    row_0[0] = x.u.values[0];
    row_1[0] = x.u.values[1];
    row_2[0] = x.u.values[2];
    row_0[1] = y.u.values[0];
    row_1[1] = y.u.values[1];
    row_2[1] = y.u.values[2];
    row_0[2] = z.u.values[0];
    row_1[2] = z.u.values[1];
    row_2[2] = z.u.values[2];
    row_0[3] = position.u.values[0];
    row_1[3] = position.u.values[1];
    row_2[3] = position.u.values[2];
}

// Works out everything that depends on where a camera is, how wide it sees and how large its viewport is.
void RS_cameraUpdate(ViewCamera *camera, Viewport *viewport)
{
    camera->aspect = RS_viewportAspect(viewport) * camera->aspect_scale;
    if (camera->has_height_angle) {
        camera->up_slope = tanf(camera->height_angle * HALF_DEGREES_TO_RADIANS);
        camera->side_slope = camera->up_slope * camera->aspect;
        camera->view_angle = atanf(camera->side_slope) * RADIANS_TO_TWICE_DEGREES;
    } else {
        camera->side_slope = tanf(camera->view_angle * HALF_DEGREES_TO_RADIANS);
        camera->up_slope = camera->side_slope / camera->aspect;
        camera->height_angle = atanf(camera->up_slope) * RADIANS_TO_TWICE_DEGREES;
    }

    // 1 if it sees 40 degrees from the lower to the upper edge in a picture of 512 x 448 pixels; more pixels only count by half.
    float size = viewport->RS_getWidth() * viewport->RS_getHeight() / (512.0f * 448.0f) - 1.0f;

    size = size * 0.5f + 1.0f;
    camera->distance_factor = camera->up_slope * 2.74747753f / size; // 1 / tan(20 degrees)
    camera->distance_factor_squared = camera->distance_factor * camera->distance_factor;

    if (camera->near_distance < NEAREST_DISTANCE)
        camera->near_distance = NEAREST_DISTANCE;
    if (!camera->has_fixed_sides)
        RS_mtx44Perspective(camera->projection, camera->up_slope, camera->aspect, camera->near_distance, camera->far_distance);
    else
        RS_mtx44Ortho(camera->projection, camera->top, camera->bottom, camera->left, camera->right, camera->near_distance, camera->far_distance);
    RS_mtx44Inverse(camera->inverse_projection, camera->projection);

    // The camera sees along its own z axis, but backwards: what is in front of it has a negative z.
    Vec3 side;
    Vec3 back;

    side.RS_setNegative(camera->side[0]);
    back.RS_setNegative(camera->forward[0]);
    RS_setColumns(camera->facing_matrix[0], side, camera->up[0], back, camera->draw_position);
    RS_mtxInverseNoScale(camera->view_matrix[0], camera->facing_matrix[0]);

    if (!camera->keeps_volume) {
        camera->position = camera->draw_position;
        camera->forward[1] = camera->forward[0];
        camera->up[1] = camera->up[0];
        camera->side[1] = camera->side[0];
        __builtin_memcpy(camera->facing_matrix[1], camera->facing_matrix[0], sizeof(Matrix34));
        __builtin_memcpy(camera->view_matrix[1], camera->view_matrix[0], sizeof(Matrix34));
    }
    if (!camera->has_fixed_sides) {
        RS_cullingVolume(camera);
        RS_cameraCalcPixelScale(camera, viewport);
    } else {
        RS_cullingVolumeFixedSides(camera);
    }
}

// Works out what a camera sees: the corners far away, the planes at its sides, and the same planes in the order that RS_sphereInView wants them in.
void RS_cullingVolume(ViewCamera *camera)
{
    Vec3 corner;
    Vec3 side_1;
    Vec3 side_2;

    camera->corners[0] = camera->position;

    // Towards the upper left corner of the picture, and along the edges beside it
    corner.RS_set(-camera->side_slope, camera->up_slope, -1.0f);
    side_1.RS_set(0.0f, corner.u.values[1], corner.u.values[2]);
    side_2.RS_set(corner.u.values[0], 0.0f, corner.u.values[2]);
    RS_vec3Normalize(&side_1);
    RS_vec3Normalize(&side_2);

    float far_distance = camera->far_distance;

    camera->seen_far_distance = -far_distance;
    // A normal is at right angles to its edge, so its x or y comes from the z of the edge, and the other way round
    camera->seen_x_plane_x = -side_2.u.values[2];
    camera->seen_y_plane_y = -side_1.u.values[2];
    camera->seen_x_plane_z = -side_2.u.values[0];
    camera->seen_y_plane_z = side_1.u.values[1];
    corner.RS_scale(far_distance);

    // The four corners far away: upper left, upper right, lower right, lower left
    PSMTXMultVec(&camera->corners[1], camera->facing_matrix[1], &corner);
    corner.u.values[0] = -corner.u.values[0];
    PSMTXMultVec(&camera->corners[2], camera->facing_matrix[1], &corner);
    corner.u.values[1] = -corner.u.values[1];
    PSMTXMultVec(&camera->corners[3], camera->facing_matrix[1], &corner);
    corner.u.values[0] = -corner.u.values[0];
    PSMTXMultVec(&camera->corners[4], camera->facing_matrix[1], &corner);

    // The planes: 0 far away, then the upper, right, lower and left side, each through the camera and two of these corners
    corner.RS_setDifference(camera->corners[2], camera->corners[1]);
    side_1.RS_setDifference(camera->corners[4], camera->corners[1]);
    RS_vec3CrossNormalized(&camera->plane_normals[0], &corner, &side_1);
    camera->plane_distances[0] = camera->plane_normals[0].RS_dot(camera->corners[1]);

    for (int i = 1; i <= 4; i++) {
        corner.RS_setDifference(camera->corners[(i & 3) + 1], camera->corners[0]);
        side_1.RS_setDifference(camera->corners[i], camera->corners[0]);
        RS_vec3CrossNormalized(&camera->plane_normals[i], &corner, &side_1);
        camera->plane_distances[i] = camera->plane_normals[i].RS_dot(camera->corners[0]);
    }

    // First the right and the left one, then the upper and the lower one
    camera->planes.sides[0].distances[0] = -camera->plane_distances[2];
    camera->planes.sides[0].distances[1] = -camera->plane_distances[4];
    camera->planes.sides[0].z[0] = camera->plane_normals[2].u.values[2];
    camera->planes.sides[0].z[1] = camera->plane_normals[4].u.values[2];
    camera->planes.sides[0].y[0] = camera->plane_normals[2].u.values[1];
    camera->planes.sides[0].y[1] = camera->plane_normals[4].u.values[1];
    camera->planes.sides[0].x[0] = camera->plane_normals[2].u.values[0];
    camera->planes.sides[0].x[1] = camera->plane_normals[4].u.values[0];
    camera->planes.sides[1].distances[0] = -camera->plane_distances[1];
    camera->planes.sides[1].distances[1] = -camera->plane_distances[3];
    camera->planes.sides[1].z[0] = camera->plane_normals[1].u.values[2];
    camera->planes.sides[1].z[1] = camera->plane_normals[3].u.values[2];
    camera->planes.sides[1].y[0] = camera->plane_normals[1].u.values[1];
    camera->planes.sides[1].y[1] = camera->plane_normals[3].u.values[1];
    camera->planes.sides[1].x[0] = camera->plane_normals[1].u.values[0];
    camera->planes.sides[1].x[1] = camera->plane_normals[3].u.values[0];
    camera->planes.far_normal.u.values[0] = camera->plane_normals[0].u.values[0];
    camera->planes.far_normal.u.values[1] = camera->plane_normals[0].u.values[1];
    camera->planes.far_normal.u.values[2] = camera->plane_normals[0].u.values[2];
    camera->planes.far_distance = -camera->plane_distances[0];
}

// Works out the corners of what a camera with fixed sides sees: it doesn't get wider with the distance. They are the four near corners first, then the
// far ones. The lower side is taken to be as far down as top is up. The planes stay those of a camera that sees further to the sides in the distance.
// UNUSED: no camera has fixed sides.
void RS_cullingVolumeFixedSides(ViewCamera *camera)
{
    Vec3 corner;

    RS_cullingVolume(camera);

    corner.RS_set(camera->left, camera->top, -camera->near_distance);
    PSMTXMultVec(&camera->corners[0], camera->facing_matrix[1], &corner);
    corner.RS_set(camera->right, camera->top, -camera->near_distance);
    PSMTXMultVec(&camera->corners[1], camera->facing_matrix[1], &corner);
    corner.RS_set(camera->right, -camera->top, -camera->near_distance);
    PSMTXMultVec(&camera->corners[2], camera->facing_matrix[1], &corner);
    corner.RS_set(camera->left, -camera->top, -camera->near_distance);
    PSMTXMultVec(&camera->corners[3], camera->facing_matrix[1], &corner);

    corner.RS_setScaled(camera->forward[1], camera->far_distance - camera->near_distance);
    camera->corners[4].RS_setSum(camera->corners[0], corner);
    camera->corners[5].RS_setSum(camera->corners[1], corner);
    camera->corners[6].RS_setSum(camera->corners[2], corner);
    camera->corners[7].RS_setSum(camera->corners[3], corner);
}

// Makes the camera of a view.
ViewCamera::ViewCamera()
{
    RS_cameraReset(this);
}

// Corrects a camera for a picture that is stretched afterwards.
void RS_cameraSetAspectScale(ViewCamera *camera, float scale)
{
    camera->aspect_scale = scale;
}

// Sets the angle that a camera sees from the lower to the upper edge of the picture. How much it sees to the sides follows from that.
void RS_cameraSetFov(ViewCamera *camera, float height_angle)
{
    camera->height_angle = height_angle;
    camera->has_height_angle = true;
}

// Sets between which distances a camera sees something; -1 keeps what it is.
void RS_cameraSetClip(ViewCamera *camera, float near_distance, float far_distance)
{
    if (near_distance != -1.0f)
        camera->near_distance = near_distance;
    if (far_distance != -1.0f)
        camera->far_distance = far_distance;
}

// Places a camera with a matrix: its x, y and z axis are the camera's side, up and forward. The matrix may be stretched: the directions are made 1 long
// and at right angles to each other.
void RS_cameraSetMatrix(ViewCamera *camera, Matrix34 matrix)
{
    Vec3 side;

    RS_mtxGetColumn(&camera->side[0], 0, matrix);
    RS_mtxGetColumn(&camera->up[0], 1, matrix);
    RS_mtxGetColumn(&camera->forward[0], 2, matrix);
    RS_mtxGetColumn(&camera->draw_position, 3, matrix);

    RS_vec3Normalize(&camera->forward[0]);
    RS_vec3Cross(&side, &camera->up[0], &camera->forward[0]);
    RS_vec3CrossNormalized(&camera->up[0], &camera->forward[0], &side);
    RS_vec3Cross(&camera->side[0], &camera->up[0], &camera->forward[0]);
}

// Works out where a place is on the screen: x and y go from -1 to 1, z from -1 (near_distance) to 0 (far_distance). Returns the z of the place as the camera
// sees it, which is below 0 in front of it, or 0 if it has no place on the screen.
float RS_cameraProject(ViewCamera *camera, Vec3 *result, const Vec3 *place, int is_seen, int copy)
{
    Vec4 seen_place;
    Vec4 projected;
    float depth;

    if (is_seen) {
        seen_place.x = place->u.values[0];
        seen_place.y = place->u.values[1];
        seen_place.z = place->u.values[2];
    } else {
        PSMTXMultVec(&seen_place.vector, camera->view_matrix[copy], place);
    }
    seen_place.w = 1.0f;
    RS_mtx44MultVec4(&projected, camera->projection, &seen_place);
    if (projected.w != 0.0f) {
        float scale = 1.0f / projected.w;

        result->u.values[0] = projected.x * scale;
        result->u.values[1] = projected.y * scale;
        result->u.values[2] = projected.z * scale;
        depth = seen_place.z;
    } else {
        result->RS_clear();
        depth = 0.0f;
    }
    return depth;
}

// Returns what the depth buffer has for something this far in front of a camera: 0 for near_distance and anything nearer, 1 for
// far_distance. Behind the camera, where the distance is negative, it goes from 0 down to about -1.
// BUG: what is further away than far_distance gives about -1 as well, because its depth is negative too at the test below.
// RS_postFxFillDepthOfFieldTexture gives up if only its second distance is that far.
float RS_cameraGetDepth(ViewCamera *camera, float distance)
{
    if (distance > -camera->near_distance && distance < camera->near_distance)
        return 0.0f;

    float depth =
        -(camera->near_distance * (distance - camera->far_distance)) / (distance * (camera->far_distance - camera->near_distance));
    return depth < 0.0f ? -(depth + 1.0f) : 1.0f - depth;
}

// Works out which place in the world, or which way from the camera, belongs to a place on the screen (as RS_cameraProject gives it).
// Returns how far in front of the camera that is, or 0 if there is no such place.
float RS_cameraUnproject(ViewCamera *camera, Vec3 *result, const Vec3 *screen_place, int is_direction, int copy)
{
    Vec3 seen_place;
    Vec4 unprojected;
    Vec4 place;

    place.x = screen_place->u.values[0];
    place.y = screen_place->u.values[1];
    place.z = screen_place->u.values[2];
    place.w = 1.0f;
    RS_mtx44MultVec4(&unprojected, camera->inverse_projection, &place);
    if (unprojected.w == 0.0f) {
        result->RS_clear();
        return 0.0f;
    }

    float scale = 1.0f / unprojected.w;

    seen_place.RS_setScaled(unprojected.vector, scale);
    if (!is_direction)
        PSMTXMultVec(result, camera->facing_matrix[copy], &seen_place);
    else
        fn_8003E8E0(result, camera->facing_matrix[copy], &seen_place);
    return scale;
}

// Works out how many pixels something 1 wide or high has on the screen at a distance of 1. They are negative, because what the camera
// sees has a negative z.
void RS_cameraCalcPixelScale(ViewCamera *camera, Viewport *viewport)
{
    camera->pixels_side = viewport->RS_getWidth() * -0.5f / camera->side_slope;
    camera->pixels_up = viewport->RS_getHeight() * -0.5f / camera->up_slope;
}

// Keeps the effects of a camera for RS_cameraRestoreEffects.
void RS_cameraSaveEffects(ViewCamera *camera)
{
    RS_memCopy(&camera->saved_effects, &camera->effects, sizeof(CameraEffects));
    camera->has_saved_effects = true;
}

// Gives a camera the effects of RS_cameraSaveEffects back.
void RS_cameraRestoreEffects(ViewCamera *camera)
{
    RS_memCopy(&camera->effects, &camera->saved_effects, sizeof(CameraEffects));
    camera->has_saved_effects = false;
}

// Keeps the effects of a camera as they are, or lets them change again.
void RS_cameraLockEffects(ViewCamera *camera, int are_effects_locked)
{
    camera->are_effects_locked = are_effects_locked;
}

// Sets the motion blur of a camera, unless its effects are locked, as in all of these.
void RS_cameraSetMotionBlur(ViewCamera *camera, u8 scale, u8 bias)
{
    if (!camera->are_effects_locked) {
        camera->effects.motion_blur_scale = scale;
        camera->effects.motion_blur_bias = bias;
    }
}

// Sets the extra motion blur of a camera.
void RS_cameraSetExtraMotionBlur(ViewCamera *camera, u8 scale, u8 bias)
{
    if (!camera->are_effects_locked) {
        camera->extra_motion_blur_scale = scale;
        camera->extra_motion_blur_bias = bias;
    }
}

// Sets the depth of field of a camera: what is further than width away from distance is out of focus.
void RS_cameraSetDepthOfField(ViewCamera *camera, u8 blurriness, float distance, float width)
{
    if (!camera->are_effects_locked) {
        camera->effects.depth_of_field_distance = distance;
        camera->effects.depth_of_field_width = width;
        camera->effects.depth_of_field_blurriness = blurriness;
    }
}

// Sets the overexposure of a camera.
void RS_cameraSetOverexposure(ViewCamera *camera, Color color)
{
    Color overexposure = color;
    if (!camera->are_effects_locked)
        camera->effects.overexposure = overexposure;
}

// Sets the color correction of a camera.
void RS_cameraSetColorCorrection(ViewCamera *camera, signed char r, signed char g, signed char b)
{
    if (!camera->are_effects_locked) {
        camera->effects.color_correction[0] = r;
        camera->effects.color_correction[1] = g;
        camera->effects.color_correction[2] = b;
    }
}
