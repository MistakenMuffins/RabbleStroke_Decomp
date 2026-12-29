#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math/vector.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "graphics_numbers.h"

// Before a view is drawn: puts all lights that this view sees into an array for the graphics chip, as the view sees them, and sorts their numbers by the
// distance. Which of them are used is chosen for each thing that is drawn (RS_lightsUseForSphere).
void RS_lightsLoadForView(int view)
{
    Vec3 vector;
    int distance_index = 0;
    unsigned int i;

    if (RS_viewGet(view)->is_main)
        distance_index = view;

    unsigned int view_bit = 1 << view;
    LightObject *object;
    view_light_count = 0;
    if (frame_light_count) {
        object = &light_buffers[light_buffer_index][used_buffer_lights];
        FrameLight *light = frame_lights;
        Matrix34 &view_matrix = RS_viewGet(view)->camera->view_matrix[0];

        for (i = 0; i < frame_light_count; i++, light++) {
            if (!(light->views & view_bit))
                continue;

            light->chip_number = view_light_count;
            view_light_numbers[view_light_count++] = i;

            unsigned char brightness = light->brightness[distance_index];
            if (brightness < 255) {
                Color color;

                color.r = light->color.r * brightness >> 8;
                color.g = light->color.g * brightness >> 8;
                color.b = light->color.b * brightness >> 8;
                color.a = brightness;
                fn_7F639370(object, color);
            } else {
                light->color.a = 255;
                fn_7F639370(object, light->color);
            }

            switch (light->kind) {
            case FRAME_LIGHT_DIRECTION:
                fn_8003E8E0(&vector, view_matrix, &light->direction);
                vector.RS_scale(-1e10f); // the chip only knows lights with a place: this one is very far away, where the light comes from
                fn_7F639344(object, vector.u.values[0], vector.u.values[1], vector.u.values[2]);
                fn_7F6390E4(object, 0.0f, SPOT_OFF);
                fn_7F639274(object, 0.0f, 0.0f, DISTANCE_OFF);
                break;
            case FRAME_LIGHT_POINT:
                PSMTXMultVec(&vector, view_matrix, &light->position);
                fn_7F639344(object, vector.u.values[0], vector.u.values[1], vector.u.values[2]);
                fn_7F6390E4(object, 0.0f, SPOT_OFF);
                RS_lightObjectSetRadius(object, light->radius);
                break;
            case FRAME_LIGHT_SPOT:
                PSMTXMultVec(&vector, view_matrix, &light->position);
                fn_7F639344(object, vector.u.values[0], vector.u.values[1], vector.u.values[2]);
                fn_8003E8E0(&vector, view_matrix, &light->direction);
                fn_7F639354(object, vector.u.values[0], vector.u.values[1], vector.u.values[2]);
                fn_7F6390E4(object, light->angle, SPOT_COSINE);
                RS_lightObjectSetRadius(object, light->radius);
                break;
            }
            object++;
        }
    }

    if (view_light_count) {
        object = &light_buffers[light_buffer_index][used_buffer_lights];

        DCFlushRange(object, view_light_count * sizeof(LightObject));
        fn_7F637410(ARRAY_LIGHTS, object, sizeof(LightObject));
        RS_forgetChipLights();
        used_buffer_lights += view_light_count;
    }

    for (i = 0; i < view_light_count; i++) {
        for (unsigned int j = i + 1; j < view_light_count; j++) {
            unsigned char first = view_light_numbers[i];
            unsigned char second = view_light_numbers[j];

            if (frame_lights[first].distances[distance_index] > frame_lights[second].distances[distance_index]) {
                view_light_numbers[i] = second;
                view_light_numbers[j] = first;
            }
        }
    }
}

// Chooses the lights that shine on an object: those that shine everywhere, and those that reach the sphere around it. A light reaches 3.5 times as far as its
// radius. is_in_world: center is a place in the world, not one that the view sees.
void RS_lightsUseForSphere(const Vec3 *center, int is_in_world, float radius)
{
    Vec3 place;

    main_light_number = 0;
    used_point_light_mask = 0;
    used_light_mask = 0;
    if (is_in_world)
        place = *center;
    else
        PSMTXMultVec(&place, current_view->camera->facing_matrix[0], center);

    unsigned int light_count = 0;
    for (unsigned int i = 0; i < view_light_count; i++) {
        FrameLight *light = &frame_lights[view_light_numbers[i]];

        if (!(light->light_sets & current_light_set_bit))
            continue;
        switch (light->kind) {
        case FRAME_LIGHT_POINT:
        case FRAME_LIGHT_SPOT: {
            float distance_squared = RS_distanceSquared(place, light->position);
            float reach = light->radius * 3.5f + radius;

            if (distance_squared >= reach * reach)
                continue;
            used_point_light_mask |= 1 << light_count;
            break;
        }
        case FRAME_LIGHT_DIRECTION:
            break;
        default:
            continue;
        }

        if (light->flags & FRAME_LIGHT_MAIN)
            main_light_number = light_count;

        int chip_light = 1 << light_count;
        used_light_mask |= chip_light;
        if (chip_light_numbers[light_count] != light->chip_number) {
            fn_7F6393F8(light->chip_number, chip_light);
            chip_light_numbers[light_count] = light->chip_number;
        }
        if (++light_count >= first_reserved_light)
            break;
    }
    RS_shadingUpdateChanCtrl();
}

// Chooses the lights that shine on everything: they are the first ones, with a distance of 0.
void RS_lightsUseGlobal()
{
    main_light_number = 0;
    used_point_light_mask = 0;
    used_light_mask = 0;

    unsigned int light_count = 0;
    for (unsigned int i = 0; i < view_light_count; i++) {
        FrameLight *light = &frame_lights[view_light_numbers[i]];

        if (light->distances[0] > 0.0f)
            break;
        if (light->light_sets & current_light_set_bit) {
            int chip_light = 1 << light_count;

            used_light_mask |= chip_light;
            if (light->flags & FRAME_LIGHT_MAIN)
                main_light_number = light_count;
            if (chip_light_numbers[light_count] != light->chip_number) {
                fn_7F6393F8(light->chip_number, chip_light);
                chip_light_numbers[light_count] = light->chip_number;
            }
            if (++light_count >= first_reserved_light)
                break;
        }
    }
    RS_shadingUpdateChanCtrl();
}

// Chooses the lights that shine on everything for a view with a matrix of its own. They go to the graphics chip one by one.
void RS_lightsUseGlobalForMatrix(Matrix34 view_matrix, int view)
{
    Vec3 position;
    LightObject object;

    main_light_number = 0;
    used_point_light_mask = 0;
    used_light_mask = 0;
    RS_memClear(&object, sizeof(object));
    fn_7F6390E4(&object, 0.0f, SPOT_OFF);
    fn_7F639274(&object, 0.0f, 0.0f, DISTANCE_OFF);

    unsigned int light_count = 0;
    unsigned int view_bit = 1 << view;
    for (unsigned int i = 0; i < view_light_count; i++) {
        FrameLight *light = &frame_lights[view_light_numbers[i]];

        if (!(light->views & view_bit))
            continue;
        if (light->distances[0] > 0.0f)
            break;
        if (light->light_sets & current_light_set_bit) {
            int chip_light = 1 << light_count;

            used_light_mask |= chip_light;
            if (light->flags & FRAME_LIGHT_MAIN)
                main_light_number = light_count;
            light_count++;
            fn_8003E8E0(&position, view_matrix, &light->direction);
            position.RS_scale(-1e10f);
            fn_7F639344(&object, position.u.values[0], position.u.values[1], position.u.values[2]);
            fn_7F639370(&object, light->color);
            fn_7F63937C(&object, chip_light);
            if (light_count >= first_reserved_light)
                break;
        }
    }
    RS_forgetChipLights();
    RS_shadingUpdateChanCtrl();
}

// Sets what does not depend on the view.
inline void RS_setFrameLight(FrameLight *light, const Color *color, const Vec3 *position, float radius)
{
    light->radius = radius;
    light->position = *position;
    light->color = *color;
    if (are_point_lights_halved) {
        light->color.r >>= 1;
        light->color.g >>= 1;
        light->color.b >>= 1;
    }
}

// Adds a light with a place, for one view or for ALL_VIEWS. The caller sets its kind.
// Returns 0 if no view sees it, if there is no room for more lights, or if there is another light so near that both are put together.
// The distance by which it is sorted stays above 0: that is for the lights that shine everywhere.
FrameLight *RS_lightAddPlaced(unsigned char light_set, int flags, const Color *color, const Vec3 *position, float size, int view)
{
    ViewCamera *camera;

    if (view != ALL_VIEWS) {
        camera = RS_viewGet(view)->camera;

        if (!RS_sphereInView(position, size, &camera->planes))
            return 0;

        FrameLight *light = RS_newFrameLight();
        if (light) {
            light->light_sets = light_set;
            light->view = view;
            light->flags = flags;
            RS_setFrameLight(light, color, position, size);
            light->brightness[0] = 255;
            light->distances[0] = RS_vec3Distance(position, &camera->draw_position) + 1000.0f - size;
            if (flags & FRAME_LIGHT_IMPORTANT)
                light->distances[0] -= 500.0f;
            if (light->distances[0] <= 0.0f)
                light->distances[0] = 0.0001f;
            for (unsigned int i = 1; i < light_view_count; i++)
                light->distances[i] = light->distances[0];
            light->views = 1 << view;
        }
        return light;
    }

    float distances[MAX_LIGHT_VIEWS];
    unsigned char brightness[MAX_LIGHT_VIEWS]; // stays unset for a view that does not see the light, and is copied all the same
    unsigned short views = 0;
    unsigned int i;

    for (i = 0; i < RS_viewGetCount(); i++) {
        camera = RS_viewGet(i)->camera;

        distances[i] = 1e9f;
        if (!RS_sphereInView(position, size, &camera->planes))
            continue;

        float distance = RS_vec3Distance(position, &camera->draw_position);
        if (distance >= max_light_distance)
            continue;
        if (distance <= full_light_distance)
            brightness[i] = 255;
        else
            brightness[i] = (unsigned char)((1.0f - (distance - full_light_distance) * light_distance_scale) * 255.0f);
        views |= 1 << i;
        distances[i] = distance + 1000.0f - size;
        if (flags & FRAME_LIGHT_IMPORTANT)
            distances[i] -= 500.0f;
        if (distances[i] <= 0.0f)
            distances[i] = 0.0001f;
    }
    if (!views)
        return 0;

    if (!(flags & FRAME_LIGHT_IMPORTANT)) {
        // Is there one of the same kind that covers nearly the same place? Then it becomes one light for both.
        FrameLight *light = frame_lights;

        for (unsigned int i = 0; i < frame_light_count; i++, light++) {
            if (flags != light->flags || light_set != light->light_sets)
                continue;

            float reach = light->radius + size;
            if (RS_distanceSquared(light->position, *position) > reach * reach)
                continue;
            if (RS_spheresGetOverlap(&light->position, position, light->radius, size) <= 0.45f)
                continue;

            Vec3 middle;
            float part = light->radius / (light->radius + size);
            RS_colorLerp(&light->color, &light->color, color, part);
            RS_vec3Lerp(&middle, &light->position, position, part);

            float light_distance = RS_vec3Distance(&middle, &light->position);
            float distance = RS_vec3Distance(&middle, position);
            light->radius = light_distance > distance ? light_distance + light->radius : distance + size;
            light->position = middle;
            RS_shadingCallLightCallbacks(shading_state, &light->position, light->radius * 3.5f);
            return 0;
        }
    }

    FrameLight *light = RS_newFrameLight();
    if (light) {
        light->flags = flags;
        light->view = ALL_VIEWS;
        light->light_sets = light_set;
        RS_setFrameLight(light, color, position, size);
        for (i = 0; i < RS_viewGetCount(); i++) {
            light->distances[i] = distances[i];
            light->brightness[i] = brightness[i];
        }
        light->views = views;
        RS_shadingCallLightCallbacks(shading_state, position, size * 3.5f);
        return light;
    }
    return 0;
}

// Makes room for the lights of a frame. From distance on they get darker, and from a little farther away they are not used.
void RS_lightsInit(int max_count, unsigned int buffer_count, unsigned int view_count, float distance)
{
    unsigned int i;

    first_reserved_light = CHIP_LIGHT_COUNT;
    max_frame_lights = max_count;
    reserved_chip_lights = light_buffer_index = frame_light_count = view_light_count = used_buffer_lights = 0;
    light_buffer_count = buffer_count;
    light_view_count = view_count;
    for (i = 0; i < light_buffer_count; i++) {
        unsigned int size = view_count * sizeof(LightObject);
        light_buffers[i] = (LightObject *)RS_memAlloc(max_frame_lights * size, 6);
    }
    frame_lights = (FrameLight *)RS_memAlloc(max_frame_lights * sizeof(FrameLight), 256);
    for (i = 0; i < max_frame_lights; i++)
        frame_lights[i].number = i;
    full_light_distance = distance;
    max_light_distance = distance * 1.3f;
    light_distance_scale = 1.0f / (max_light_distance - distance);
    RS_chipLightsForgetFrameLights();
}

// Frees the lights of the frame and the buffers for the graphics chip.
void RS_lightsFree()
{
    for (unsigned int i = 0; i < light_buffer_count; i++)
        RS_memFree(light_buffers[i]);
    RS_memFree(frame_lights);
}

// Sets how many of the graphics chip's lights RS_chipLightReserve leaves alone.
void RS_chipLightsSetFirstReserved(unsigned char first)
{
    first_reserved_light = first;
}

// Reserves one of the eight lights of the graphics chip and returns its bit, or 0 if there is none left.
int RS_chipLightReserve(const char *name)
{
    for (int i = CHIP_LIGHT_COUNT - 1; i >= first_reserved_light; i--) {
        if (!(reserved_chip_lights >> i & 1)) {
            int light = 1 << i;
            reserved_chip_lights |= light;
            return light;
        }
    }
    return 0;
}

// Gives a light of the graphics chip back.
void RS_chipLightRelease(int light)
{
    reserved_chip_lights &= ~light;
}

// Before a frame: there are no lights yet. With LIGHT_SET_OVERBRIGHT the first light set's colors are made brighter when they are drawn, so its point
// lights only get half their color.
void RS_lightsClear()
{
    frame_light_count = 0;
    are_point_lights_halved = (RS_lightSetGet(LIGHT_SET_FIRST)->flags & LIGHT_SET_OVERBRIGHT) != 0;
}

// The graphics chip has none of the lights of the frame any more.
void RS_chipLightsForgetFrameLights()
{
    RS_forgetChipLights();
}

// Begins a new frame: takes the next of the buffers for the lights in turn.
void RS_lightsNextBuffer()
{
    used_buffer_lights = 0;
    light_buffer_index = (light_buffer_index + 1) % light_buffer_count;
}

// Returns the lights of this frame, and how many there are.
FrameLight *RS_lightsGetAll(unsigned int *count)
{
    *count = frame_light_count;
    return frame_lights;
}

// Gives a color to the lights of this frame that are the sun of the haze (FRAME_LIGHT_SCATTERED).
void RS_lightsSetScatteringColor(const Color *color)
{
    FrameLight *light = frame_lights;

    for (unsigned int i = 0; i < frame_light_count; i++, light++) {
        if (light->flags & FRAME_LIGHT_SCATTERED)
            light->color = *color;
    }
}

// Adds a light that shines from far away, for one view or for ALL_VIEWS. A black one is left out. flags: FRAME_LIGHT_... The main light of the first set is
// the sun of the haze, if that is on.
void RS_lightAddDirectional(int light_set, int flags, const LightColor *color, const Vec3 *direction, int view)
{
    if (color->red | color->green | color->blue) {
        FrameLight *light = RS_lightNew(light_set);

        if (light) {
            light->kind = FRAME_LIGHT_DIRECTION;
            light->view = view;
            light->flags = flags;
            light->light_sets = light_set;
            light->color = *(const Color *)color;
            light->direction = *direction;
            if (light_set & LIGHT_SET_FIRST && flags & FRAME_LIGHT_MAIN && RS_scatteringIsOn())
                light->flags |= FRAME_LIGHT_SCATTERED;
            for (unsigned int i = 0; i < light_view_count; i++) {
                light->distances[i] = 0.0f; // before all lights with a place
                light->brightness[i] = 255;
            }
            light->views = view == ALL_VIEWS ? -1 : 1 << view;
        }
    }
}

// Adds a light that shines in all directions, for this frame. Nothing happens if it is black. flags: FRAME_LIGHT_...
void RS_lightAddPoint(unsigned char light_set, int flags, const Color *color, const Vec3 *position, float size, int view)
{
    if (color->r | color->g | color->b) {
        FrameLight *light = RS_lightAddPlaced(light_set, flags, color, position, size, view);
        if (light)
            light->kind = FRAME_LIGHT_POINT;
    }
}

// Finds the lights of a light set for a view that shine from far away: which way they shine and their colors. only_main: only those with FRAME_LIGHT_MAIN.
// Returns how many there are.
int RS_lightsFindDirectional(int light_set, int view, int max_count, Vec3 *directions, Color *colors, int only_main)
{
    int view_bit = 1 << view;
    int count = 0;

    for (unsigned int i = 0; i < frame_light_count; i++) {
        FrameLight *light = &frame_lights[i];

        if (light->kind != FRAME_LIGHT_DIRECTION || !(light->light_sets & light_set) || !(light->views & view_bit))
            continue;
        if (only_main && !(light->flags & FRAME_LIGHT_MAIN))
            continue;
        *directions++ = light->direction;
        *colors++ = light->color;
        if (++count == max_count)
            break;
    }
    return count;
}

// Forgets which lights the materials use.
void RS_lightsUseNone()
{
    used_light_mask = 0;
    used_point_light_mask = 0;
    RS_shadingUpdateChanCtrl();
}

// What is drawn next gets its light from one or two lights only, which do not belong to the frame.
void RS_lightsUseOnly(const LightObject *light, const LightObject *second_light)
{
    unsigned int lights = second_light ? 3 : 1;
    used_light_mask = lights; // the chip's first two
    main_light_number = used_point_light_mask = 0;
    RS_shadingUpdateChanCtrl();
    fn_7F63937C(light, 1);
    if (second_light)
        fn_7F63937C(second_light, 2);
    RS_forgetChipLights();
}

// Which way a light shines that is given by two angles.
void RS_lightAnglesToDirection(Vec3 *direction, const LightAngles *angles)
{
    Matrix34 matrix;

    RS_mtxFromRotX(matrix, angles->x);
    RS_mtxRotY(matrix, angles->y);
    fn_8003E8E0(direction, matrix, &z_vector);
}

// Makes a matrix whose z axis is direction. The x axis is level.
void RS_mtxFromZAxis(Matrix34 result, const Vec3 *direction)
{
    Vec3 side;
    Vec3 up;

    if (RS_abs(direction->u.values[0]) >= 0.000001f || RS_abs(direction->u.values[2]) >= 0.000001f) {
        side.RS_set(direction->u.values[2], 0.0f, -direction->u.values[0]);
        fn_8003EEF8(&side);
    } else {
        side = x_vector;
    }
    RS_vec3Cross(&up, direction, &side);
    RS_mtxFromColumns(result, &side, &up, direction, &zero_vector);
}

// Returns the next free light of this frame, or 0 if there are too many.
//
// UNUSED: the light set, never read.
FrameLight *RS_lightNew(int)
{
    if (frame_light_count == max_frame_lights)
        return 0;
    return &frame_lights[frame_light_count++];
}
