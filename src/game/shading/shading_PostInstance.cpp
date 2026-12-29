#include "effects/marks.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/mesh_draw.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "console.h"
#include "shading/simple_shape.h"
#include "shading/tev.h"
#include "graphics_numbers.h"

extern "C" {

// Has a simple shape drawn in this view, at the end with all others, if it is in view. color: 0 for black.
void RS_postInstanceAdd(SimpleShape *shape, int opacity, const Color *color, Matrix34 matrix, int model)
{
    SimpleShapes *shapes = post_instances;
    int view = current_view_number;

    if (!opacity)
        return;

    int in_view = 1;
    ViewCamera *camera = RS_viewGet(view)->camera;
    Vec3 axis;
    Vec3 place;
    const Vec3 *center = &place;
    float radius = shape->sphere.radius;
    Sphere sphere;

    if (!(shape->kind & SIMPLE_SHAPE_ALWAYS)) {
        switch (shape->form) {
        case SIMPLE_SHAPE_WORLD_POINTS:
        case SIMPLE_SHAPE_BALL:
            center = &shape->sphere.center;
            in_view = RS_sphereInView(center, shape->sphere.radius, &camera->planes);
            break;
        case SIMPLE_SHAPE_POINTS:
            PSMTXMultVec(&place, matrix, &shape->sphere.center);
            RS_mtxGetColumn(&axis, 0, matrix);
            radius = RS_vec3Length(&axis) * shape->sphere.radius;
            in_view = RS_sphereInView(center, radius, &camera->planes);
            break;
        case SIMPLE_SHAPE_CIRCLE:
            RS_mtxGetColumn(&axis, 0, matrix);
            RS_mtxGetColumn(&place, 3, matrix);
            radius = RS_vec3Length(&axis);
            in_view = RS_sphereInView(center, radius, &camera->planes);
            break;
        case SIMPLE_SHAPE_MODEL:
            RS_modelInstanceGetLocalSphere(model, &sphere);
            PSMTXMultVec(&sphere.center, matrix, &sphere.center);
            in_view = RS_sphereInView(&sphere.center, sphere.radius, &camera->planes);
            shape->model = RS_modelInstanceGetAnimation(model);
            break;
        }
    }
    if (!in_view)
        return;
    if (shape->kind & SIMPLE_SHAPE_FADES) {
        float part;

        radius = RS_vec3Distance(center, &camera->draw_position) - radius - 500.0f; // how far away its edge is
        if (radius < 0.0f)
            radius = 0.0f;
        radius *= 0.01f;
        if (radius <= 1.0f)
            part = 1.0f - radius;
        else
            part = 0.0f;
        opacity = (unsigned char)(opacity * part);
    }
    if (!opacity)
        return;
    shape->color = color ? *color : render_state->black;
    shape->opacity[view] = opacity;
    if (shape->form == SIMPLE_SHAPE_POINTS || shape->form == SIMPLE_SHAPE_CIRCLE || shape->form == SIMPLE_SHAPE_MODEL)
        shape->matrix = *(MatrixValue *)matrix;
    shape->next[view] = shapes->first[view];
    shapes->first[view] = shape;
}

// Draws a simple shape in a view: its points as squares, the side of a cylinder, a ball as a square that faces the camera, or a model.
void RS_postInstanceDraw(SimpleShape *shape, int view)
{
    SimpleShapes *shapes = post_instances;
    int number = shape->material;
    Material *material = &shapes->materials[number];
    Vec3 place;
    int i;

    shape->color.a = shape->opacity[view];
    if (shape->form == SIMPLE_SHAPE_MODEL && shapes->settings[number].flags & BEND_ALPHA_IS_GREEN)
        shapes->settings[number].alpha = RS_materialGetTexture(&shape->model->materials->materials[0], 0);

    // These flicker.
    switch (number) {
    case 6: {
        int random = RS_randInt() & 15;
        int lowest = (shading_state->frame_count & 0x50) + 24;

        shapes->settings[6].color.a = random + lowest;
        break;
    }
    case 7:
        shapes->settings[7].color.a = (RS_randInt() & 15) + 80;
        break;
    case 8:
        shapes->settings[8].color.a = (RS_randInt() & 15) + 80;
        break;
    }

    RS_materialSetupDraw(material, &material->color, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
    RS_constantColorSet(0, &shape->color);

    ViewCamera *camera = current_view->camera;

    GXLoadPosMtxImm(camera->view_matrix[0], POSITION_MATRIX_0);
    if (shape->form != SIMPLE_SHAPE_MODEL) {
        GXSetCurrentMtx(POSITION_MATRIX_0);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
    }

    switch (shape->form) {
    case SIMPLE_SHAPE_WORLD_POINTS:
        GXBegin(PRIMITIVE_QUADS, 0, shape->point_count);
        for (i = 0; i < shape->point_count; i++) {
            RS_writePosition(shape->points[i].u.values[0], shape->points[i].u.values[1], shape->points[i].u.values[2]);
            RS_writeTexCoordFloat(shape->texture_places[i].u.values[0], shape->texture_places[i].u.values[2]);
        }
        break;
    case SIMPLE_SHAPE_POINTS:
        GXBegin(PRIMITIVE_QUADS, 0, shape->point_count);
        for (i = 0; i < shape->point_count; i++) {
            PSMTXMultVec(&place, shape->matrix.matrix, &shape->points[i]);
            RS_writePosition(place.u.values[0], place.u.values[1], place.u.values[2]);
            RS_writeTexCoordFloat(shape->texture_places[i].u.values[0], shape->texture_places[i].u.values[2]);
        }
        break;
    case SIMPLE_SHAPE_AROUND_CAMERA: {
        float radius = current_view->camera->far_distance * 0.36931819f;

        RS_postInstanceDrawCylinder(24, 0, shape->radius_scale * radius, 750.0f, -200.0f);
        break;
    }
    case SIMPLE_SHAPE_CIRCLE:
        RS_postInstanceDrawCylinder(12, shape->matrix.matrix, 1.0f, 1.0f, 0.0f);
        break;
    case SIMPLE_SHAPE_BALL: {
        Vec3 side;
        Vec3 up;

        camera = current_view->camera;

        RS_mtxGetColumn(&side, 0, camera->facing_matrix[1]);
        RS_mtxGetColumn(&up, 1, camera->facing_matrix[1]);
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        for (i = 0; i < 4; i++) {
            place = shape->sphere.center;

            float x = shape->sphere.radius;
            if (i == 0 || i == 3)
                x = -x;
            place.RS_addScaledBy(side, x);

            float y = shape->sphere.radius;
            if (i == 2 || i == 3)
                y = -y;
            place.RS_addScaledBy(up, y);
            RS_writePosition(place.u.values[0], place.u.values[1], place.u.values[2]);
            RS_writeTexCoordFloat(i == 1 || i == 2 ? 1.0f : 0.0f, i == 2 || i == 3 ? 1.0f : 0.0f);
        }
        break;
    }
    case SIMPLE_SHAPE_MODEL: {
        int flags = shape->kind & SIMPLE_SHAPE_UNK_8 ? MESH_ONE_NODE | INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE | INSTANCE_FLAG_NO_MATERIAL
                                                     : INSTANCE_FLAG_AT_ONCE | INSTANCE_FLAG_NO_MATERIAL;
        Matrix34 matrix;

        PSMTXConcat(matrix, camera->view_matrix[0], shape->matrix.matrix);
        // The bit 4 of kind is SIMPLE_SHAPE_SECOND_MESHES.
        if (shape->kind & SIMPLE_SHAPE_TWO_SIDES) {
            for (i = 0; i < 2; i++) {
                RS_gfxSetCullMode(i ? HIDE_BACK_SIDES : HIDE_FRONT_SIDES);
                RS_animDraw(shape->model, matrix, shape->kind >> 4 & 1, 0.0f, flags, 0, DRAW_PLAIN, 0.0f, RS_viewGet(view)->anim_views[2], 0, 0);
            }
            RS_gfxSetCullMode(HIDE_BACK_SIDES);
        } else {
            RS_animDraw(shape->model, matrix, shape->kind >> 4 & 1, 0.0f, flags, 0, DRAW_PLAIN, 0.0f, RS_viewGet(view)->anim_views[2], 0, 0);
        }
        break;
    }
    }
}

// Works out where each point of a simple shape is in its texture: the shape is laid flat, and the texture goes from one side of the points to the other.
void RS_postInstanceMakeTexCoords(SimpleShape *shape, const Vec3 *points, int point_count)
{
    Vec3 scale;
    Vec3 least;
    Vec3 most;
    Vec3 center;
    Vec3 normal;
    Vec3 first;
    Vec3 second;
    Vec3 axis;
    Quaternion turn;
    Matrix34 matrix; // that lays it flat
    float part;
    int i;

    shape->texture_places = (Vec3 *)RS_memAlloc(shape->point_count * sizeof(Vec3), 0);
    first.RS_setDifference(shape->points[1], shape->points[0]);
    second.RS_setDifference(shape->points[2], shape->points[0]);
    RS_vec3Normalize(&first);
    RS_vec3Normalize(&second);
    RS_vec3Cross(&normal, &first, &second);
    RS_vec3Normalize(&normal);

    float cosine = normal.RS_dot(y_vector);

    if (cosine > -0.999999f && cosine < 0.999999f) {
        RS_vec3Cross(&axis, &normal, &y_vector);

        float twice = RS_sqrt((cosine + 1.0f) * 2.0f);

        part = 1.0f / twice;
        turn.vector.RS_setScaled(axis, part);
        turn.w = twice * 0.5f;
        PSMTXQuat(matrix, &turn);
    } else {
        RS_mtxIdentity(matrix);
    }

    least.RS_set(1e+20f, 1e+20f, 1e+20f);
    most.RS_set(-1e+20f, -1e+20f, -1e+20f);
    for (i = 0; i < point_count; i++) {
        Vec3 place;

        PSMTXMultVec(&place, matrix, &points[i]);
        if (place.u.values[0] > most.u.values[0])
            most.u.values[0] = place.u.values[0];
        if (place.u.values[1] > most.u.values[1])
            most.u.values[1] = place.u.values[1];
        if (place.u.values[2] > most.u.values[2])
            most.u.values[2] = place.u.values[2];
        if (place.u.values[0] < least.u.values[0])
            least.u.values[0] = place.u.values[0];
        if (place.u.values[1] < least.u.values[1])
            least.u.values[1] = place.u.values[1];
        if (place.u.values[2] < least.u.values[2])
            least.u.values[2] = place.u.values[2];
    }

    center.RS_setScaledSum(least, most, 0.5f);

    float depth = RS_abs(most.u.values[2] - least.u.values[2]);
    float width = RS_abs(most.u.values[0] - least.u.values[0]);

    scale.RS_set(1.0f / width, 1.0f, 1.0f / depth);
    for (i = 0; i < shape->point_count; i++) {
        PSMTXMultVec(&shape->texture_places[i], matrix, &shape->points[i]);
        shape->texture_places[i].RS_setDifference(shape->texture_places[i], center);
        shape->texture_places[i].RS_multiply(scale);
        shape->texture_places[i].u.values[0] = RS_clamp(shape->texture_places[i].u.values[0] + 0.5f, 0.0f, 1.0f);
        shape->texture_places[i].u.values[2] = RS_clamp(shape->texture_places[i].u.values[2] + 0.5f, 0.0f, 1.0f);
    }
}

// Draws the side of a round thing, without its ends. matrix: 0 if it is around the camera, then the texture is upside down.
void RS_postInstanceDrawCylinder(int part_count, Matrix34 matrix, float radius, float bottom, float top)
{
    ViewCamera *camera = current_view->camera;
    float camera_x = camera->draw_position.u.values[0];
    float camera_z = camera->draw_position.u.values[2];

    GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, (unsigned short)((part_count + 1) * 2));
    for (int i = 0; i <= part_count; i++) {
        Vec3 upper;
        Vec3 lower;
        float x;
        float z = RS_sinCos(&x, i * 2.0f * 3.14159274f / part_count);
        float part = (float)i / part_count;

        if (matrix) {
            x *= radius;
            z *= radius;
            upper.RS_set(x, top, z);
            lower.RS_set(x, bottom, z);
            PSMTXMultVec(&upper, matrix, &upper);
            PSMTXMultVec(&lower, matrix, &lower);
            RS_writePosition(upper.u.values[0], upper.u.values[1], upper.u.values[2]);
            RS_writeTexCoordFloat(part, 1.0f);
            RS_writePosition(lower.u.values[0], lower.u.values[1], lower.u.values[2]);
            RS_writeTexCoordFloat(part, 0.0f);
        } else {
            x = x * radius + camera_x;
            z = z * radius + camera_z;
            RS_writePosition(x, top, z);
            RS_writeTexCoordFloat(part, 0.0f);
            RS_writePosition(x, bottom, z);
            RS_writeTexCoordFloat(part, 1.0f);
        }
    }
}

// Makes one of the materials for simple shapes: all of them bend what is behind them, like hot air (RS_materialStagesBend). They share some of the textures, so the
// first thing is that the texture manager forgets those.
// 0: nothing uses it, 1: the hot air of the sky, 2 and 5: the panels of the shield generators, 5 also the beam of the space station, 3: the glow of a level's
// lights, 4: a blast wave, 6: the shield over Ralltiir, 7: a shield of water, 8: the spheres in portals.
void RS_postInstanceInitMaterial(int material)
{
    SimpleShapes *shapes = post_instances;

    for (int i = 0; i < SIMPLE_SHAPE_MATERIAL_COUNT; i++)
        RS_textureCacheRemoveTexture(&shapes->textures[i]);

    Material *bending = &shapes->materials[material];
    BendSettings *settings = &shapes->settings[material];

    RS_materialSetBend(bending, settings);
    settings->first_scale = settings->second_scale = 1.0f;
    bending->kind = MATERIAL_KIND_BEND;
    bending->flags = MATERIAL_TWO_SIDED | MATERIAL_UNLIT | MATERIAL_BLENDED;
    bending->color.r = 255;
    bending->color.g = 255;
    bending->color.b = 255;
    bending->color.a = 255;
    switch (material) {
    case 0:
        settings->flags = BEND_TWICE | BEND_FLOATS;
        settings->x = settings->y = 0.3f;
        settings->exponent = -4;
        settings->offsets = &shapes->textures[0];
        settings->first_scale = 4.0f;
        settings->second_scale = 2.0f;
        RS_textureInitFromFile(&shapes->textures[0], 0, RS_textureFind("indMawShield", 0), 0, 1, 0.0f);
        break;
    case 1:
        settings->flags = BEND_TWICE | BEND_FLOATS;
        settings->x = settings->y = 0.3f;
        settings->exponent = -4;
        settings->offsets = &shapes->textures[1];
        settings->first_scale = 4.0f;
        settings->second_scale = 2.0f;
        RS_textureInitFromFile(&shapes->textures[1], 0, RS_textureFind("texIndHeat64", 0), 0, 1, 0.0f);
        break;
    case 2:
        settings->flags = BEND_TWICE | BEND_FLOATS;
        settings->x = settings->y = 0.5f;
        settings->exponent = -4;
        settings->offsets = &shapes->textures[0];
        settings->first_scale = 4.0f;
        settings->second_scale = 2.0f;
        RS_textureInitFromFile(&shapes->textures[0], 0, RS_textureFind("indMawShield", 0), 0, 1, 0.0f);
        break;
    case 4:
        settings->flags = BEND_ALPHA;
        settings->x = settings->y = 0.5f;
        settings->exponent = -1;
        settings->offsets = settings->alpha = &shapes->textures[5];
        RS_textureInitFromFile(&shapes->textures[5], 0, RS_textureFind("texIndConcusion", 0), 0, 1, 0.0f);
        break;
    case 5:
        settings->flags = BEND_GLINTS | BEND_FLOATS;
        settings->x = settings->y = 0.3f;
        settings->exponent = -2;
        settings->offsets = &shapes->textures[0];
        settings->first_scale = 4.0f;
        settings->second_scale = 2.0f;
        RS_textureInitFromFile(&shapes->textures[0], 0, RS_textureFind("indMawShield", 0), 0, 1, 0.0f);
        break;
    case 3:
        settings->flags = BEND_TWICE | BEND_ALPHA | BEND_FLOATS;
        settings->x = settings->y = 0.2f;
        settings->exponent = -1;
        settings->offsets = &shapes->textures[1];
        settings->alpha = &shapes->textures[6];
        settings->first_scale = 4.0f;
        settings->second_scale = 2.0f;
        RS_textureInitFromFile(&shapes->textures[1], 0, RS_textureFind("texIndHeat64", 0), 0, 1, 0.0f);
        RS_textureInitFromFile(&shapes->textures[6], 0, RS_textureFind("texIndLavaAlphaMask", 0), 0, 0, 0.0f);
        break;
    case 6:
        settings->flags = BEND_COLORS_PARTS | BEND_ALPHA_IS_GREEN | BEND_TURNS;
        settings->x = settings->y = 0.1f;
        settings->exponent = 0;
        settings->offsets = &shapes->textures[7];
        settings->alpha = 0;
        settings->first_scale = settings->second_scale = 6.0f;
        settings->color.r = 255;
        settings->color.g = 247;
        settings->color.b = 198;
        RS_textureInitFromFile(&shapes->textures[7], 0, RS_textureFind("texIndGrid", 0), 0, 1, 0.0f);
        break;
    case 7:
        settings->flags = BEND_TWICE | BEND_FLOATS;
        settings->x = settings->y = 0.1f;
        settings->exponent = -2;
        settings->offsets = &shapes->textures[0];
        settings->first_scale = 3.0f;
        settings->second_scale = 1.5f;
        RS_textureInitFromFile(&shapes->textures[0], 0, RS_textureFind("indMawShield", 0), 0, 1, 0.0f);
        break;
    case 8:
        settings->flags = BEND_COLORS_PARTS | BEND_ALPHA_IS_GREEN;
        settings->x = settings->y = 0.4f;
        settings->exponent = -1;
        settings->offsets = &shapes->textures[7];
        settings->alpha = 0;
        settings->first_scale = settings->second_scale = 2.0f;
        settings->color.r = 225;
        settings->color.g = 240;
        settings->color.b = 255;
        RS_textureInitFromFile(&shapes->textures[7], 0, RS_textureFind("texIndGrid", 0), 0, 1, 0.0f);
        break;
    }
}

// Makes the lists of simple shapes.
void RS_postInstancesInit()
{
    post_instances = (SimpleShapes *)RS_memAlloc(sizeof(SimpleShapes), 256);
}

// Starts with no simple shapes and none of their textures.
void RS_postInstancesClear()
{
    SimpleShapes *shapes = post_instances;

    RS_memClear(shapes->has_material, sizeof(shapes->has_material));
    RS_memClear(shapes->textures, sizeof(shapes->textures));
    shapes->views = 0;
    for (unsigned int i = 0; i < SIMPLE_SHAPE_VIEW_COUNT; i++)
        shapes->first[i] = 0;
}

// Frees the texture 3 of the simple shapes. Nothing makes that one, so nothing happens.
void RS_postInstancesFreeTexture()
{
    TextureObject *texture = &post_instances->textures[3];
    unsigned int pixels = GXGetTexObjData(texture);

    if (pixels) {
        RS_textureCacheRemoveTexture(texture);
        RS_memFree(OSPhysicalToCached(pixels));
    }
}

// Whether any view had simple shapes to draw.
int RS_postInstancesWereDrawn()
{
    return post_instances->views ? 1 : 0;
}

// Makes a simple shape.
SimpleShape *RS_postInstanceCreate(unsigned char kind, int form, int material, const Vec3 *points, int point_count, const Vec3 *drawn_points,
                                   int drawn_point_count)
{
    SimpleShapes *shapes = post_instances;
    SimpleShape *shape = (SimpleShape *)RS_memAlloc(sizeof(SimpleShape), 256);

    shape->radius_scale = 1.0f;
    shape->kind = kind;
    shape->form = form;
    shape->material = material;
    shape->points = points;
    shape->point_count = point_count;
    switch (form) {
    case SIMPLE_SHAPE_BALL:
        shape->sphere.center = points[0];
        shape->sphere.radius = points[1].u.values[0];
        break;
    case SIMPLE_SHAPE_WORLD_POINTS:
    case SIMPLE_SHAPE_POINTS:
        RS_postInstanceMakeTexCoords(shape, drawn_points ? drawn_points : points, drawn_point_count ? drawn_point_count : point_count);
        shape->sphere.radius = RS_sphereFromPoints(&shape->sphere.center, points, point_count);
        break;
    }
    if (!shapes->has_material[material]) {
        RS_postInstanceInitMaterial(material);
        shapes->has_material[material] = 1;
    }
    return shape;
}

// Frees a simple shape and takes it out of the lists.
void RS_postInstanceFree(SimpleShape *shape)
{
    SimpleShapes *shapes = post_instances;

    if (shape->texture_places)
        RS_memFree(shape->texture_places);
    for (unsigned int i = 0; i < SIMPLE_SHAPE_VIEW_COUNT; i++) {
        SimpleShape *previous = 0;

        for (SimpleShape *other = shapes->first[i]; other; previous = other, other = other->next[i]) {
            if (other == shape) {
                if (previous)
                    previous->next[i] = shape->next[i];
                else
                    shapes->first[i] = shape->next[i];
                break;
            }
        }
    }
    RS_memFree(shape);
}

// Sets how many times as wide the cylinder of SIMPLE_SHAPE_AROUND_CAMERA is.
void RS_postInstanceSetRadiusScale(SimpleShape *shape, float radius_scale)
{
    shape->radius_scale = radius_scale;
}

// Draws the simple shapes of a view and empties its list.
void RS_postInstanceRenderViewport(int view)
{
    SimpleShapes *shapes = post_instances;

    if (shapes->first[view])
        shapes->views |= 1 << view;
    else
        shapes->views &= ~(1 << view);
    if (shapes->first[view]) {
        RS_viewportCopyToTexture(current_view->viewport, &post_fx->picture_texture, 0, COPY_FORMAT_OF_TEXTURE, 0);
        RS_materialPrepareDraw(0);
        for (SimpleShape *shape = shapes->first[view]; shape; shape = shape->next[view])
            RS_postInstanceDraw(shape, view);
        shapes->first[view] = 0;
    }
}

}
