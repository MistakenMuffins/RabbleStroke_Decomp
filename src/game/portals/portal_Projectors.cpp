#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_objects.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "portals/portals.h"
#include "shading/material_textures.h"
#include "shading/projected_light.h"

// Makes the projectors of a level and finds out which rooms each of them reaches.
PORTALprojectorSet *RS_portalProjectorsStartup(Portals *portals)
{
    if (!level_data.table->projector_count)
        return 0;

    PORTALprojectorSet *set = new PORTALprojectorSet(level_data.table->projector_count, portals->num_sectors);

    for (unsigned int i = 0; i < level_data.table->projector_count; i++) {
        L3Dprojector *l3d_obj = level_data.table->projectors[i];
        unsigned short rooms[64];
        Vec3 center;
        MatrixValue matrix;
        PortalBox box;
        PortalBox room_box;
        float radius;

        RS_portalProjectorCalcBox(l3d_obj, matrix.matrix, &center, &radius, &box);

        unsigned short found = RS_portalsFindRooms(portals, rooms, 64, &center, radius, 0);
        unsigned short room_count = found; // those that the box touches, too

        if (found) {
            for (int j = 0; j < room_count; j++) {
                RS_roomGetBox(&room_box, &portals->rooms[rooms[j]]);
                if (!RS_boxesOverlap(&box, &room_box)) {
                    room_count--;
                    if (j != room_count)
                        rooms[j] = rooms[room_count];
                    j--;
                }
            }
        }
        if (room_count)
            set->RS_add(new PORTALprojector(l3d_obj, matrix, center, box, radius), rooms, room_count);
    }
    return set;
}

// Works out where a projector is, how it stands and the box that its light can reach.
void RS_portalProjectorCalcBox(L3Dprojector *l3d_obj, Matrix34 matrix, Vec3 *center, float *radius, PortalBox *box)
{
    RS_l3dGetMatrix(matrix, l3d_obj);

    float length = l3d_obj->length;
    Vec3 direction;

    RS_mtxGetColumn(center, 3, matrix);
    RS_mtxGetColumn(&direction, 2, matrix);
    center->RS_addScaled(direction, length * 0.5f);

    float half_width = l3d_obj->width * 0.5f;
    float half_height = l3d_obj->height * 0.5f;

    for (unsigned int i = 0; i < 3; i++)
        RS_mtxGetColumn(&box->axes[i], i, matrix);
    box->center = *center;
    if (l3d_obj->is_parallel == 1) {
        *radius = RS_sqrt(half_width * half_width + half_height * half_height);
        box->half_size.u.values[0] = half_width;
        box->half_size.u.values[1] = half_height;
    } else {
        box->half_size.u.values[0] = length * tanf(half_width * 0.0174532924f);
        box->half_size.u.values[1] = length * tanf(half_height * 0.0174532924f);
        *radius = RS_maxPlain(box->half_size.u.values[1], box->half_size.u.values[0]);
    }
    box->half_size.u.values[2] = length * 0.5f;
}

// Makes a projector from its level data.
PORTALprojector::PORTALprojector(const L3Dprojector *new_l3d_obj, const MatrixValue &new_matrix, const Vec3 &new_center, const PortalBox &new_box,
                                 float new_radius)
{
    RS_memClear(this, sizeof(*this));
    light = new ProjectedLight;
    RS_materialTextureInit(&new_l3d_obj->texture, &light->texture, 0, new_l3d_obj->texture_width, new_l3d_obj->texture_height,
                           new_l3d_obj->texture_format, new_l3d_obj->texture_levels, 1, 0, 0, new_l3d_obj->shine.name);
    RS_projectedLightSetModulatesAmbient(light, 1);
    RS_projectedLightSetAdditive(light, new_l3d_obj->shine.unk_18 == 0);
    RS_projectedLightSetClamped(light, new_l3d_obj->shine.repeats == 0);
    matrix = new_matrix;
    center = new_center;
    radius = new_radius;
    box = new_box;
    if (new_l3d_obj->is_parallel == 0)
        aspect = new_l3d_obj->width / new_l3d_obj->height;
    l3d_obj = new_l3d_obj;
    // So that they don't all flicker at the same time.
    brightness_time = -RS_randFloat() * 3.0f;
    size_time = -RS_randFloat() * 3.0f;
    brightness = 1.0f;
}

// Moves the picture of a projector: turns and scrolls it, follows the objects that it belongs to, and works out how bright it is.
void PORTALprojector::RS_update(float seconds)
{
    const L3DprojectorLight *shine = &l3d_obj->shine;
    const L3DprojectorMotion *motion = &l3d_obj->motion;
    Vec3 position;
    Vec3 direction;
    Matrix34 result;
    Matrix34 inverse;
    MatrixValue matrix = this->matrix;

    if (fade_part > 0.0f) {
        fade_part += seconds * fade_speed;
        if (fade_part > 1.0f) {
            fade_part = 0.0f;
            brightness = fade_to;
        } else {
            brightness = fade_part * (fade_to - fade_from) + fade_from;
        }
    }

    const Vec3 *from = RS_findObjectPosition(l3d_obj->from);
    const Vec3 *to = RS_findObjectPosition(l3d_obj->to);

    if (from || to) {
        Vec3 own_from;
        Vec3 own_to;

        if (!from) {
            RS_mtxGetColumn(&own_from, 3, this->matrix.matrix);
            from = &own_from;
        }
        if (!to) {
            RS_mtxGetColumn(&position, 3, this->matrix.matrix);
            RS_mtxGetColumn(&direction, 2, this->matrix.matrix);
            own_to.RS_setAlong(position, direction, l3d_obj->length);
            to = &own_to;
        }
        RS_mtxLookAt(inverse, from, &y_vector, to, 1);
        RS_mtxInverse(matrix.matrix, inverse);
    }

    if (motion->turns) {
        float angle = shading_state->time * motion->turn_speed;

        if (!motion->turns_on)
            angle = fn_8003E108(angle * 0.0174532924f) * motion->turn_angle;
        RS_mtxRotLocalZ(matrix.matrix, angle);
    }

    float offset_x = l3d_obj->shine.repeat_x * 0.5f;
    float offset_y = l3d_obj->shine.repeat_y * 0.5f;
    float half_x = offset_x;
    float half_y = offset_y;
    float scale_x = offset_x;
    float scale_y = offset_y;

    if (motion->scrolls) {
        offset_x += shading_state->time * motion->scroll_x;
        offset_y += shading_state->time * motion->scroll_y;
    }
    if (motion->size.kind) {
        float size = RS_flicker(&size_time, motion->size.kind, seconds, motion->size.length, motion->size.pause, motion->size.strength);

        scale_x = half_x * size;
        scale_y = half_y * size;
    }

    if (l3d_obj->is_parallel == 1) {
        float half_width = l3d_obj->width * 0.5f;
        float half_height = l3d_obj->height * 0.5f;

        RS_mtxLightOrtho(projection, -half_height, half_height, -half_width, half_width, scale_x, -scale_y, offset_x, offset_y);
    } else {
        RS_mtxLightPerspective(projection, tanf(l3d_obj->height * 0.00872664619f), aspect, scale_x, -scale_y, offset_x, offset_y);
    }
    RS_mtxInverse(inverse, matrix.matrix);
    PSMTXConcat(result, projection, inverse);
    RS_projectedLightSetMatrix(light, result);

    if (!shine->is_picture_only) {
        RS_mtxGetColumn(&position, 3, matrix.matrix);
        RS_mtxGetColumn(&direction, 2, matrix.matrix);

        float flicker = RS_flicker(&brightness_time, motion->brightness.kind, seconds, motion->brightness.length, motion->brightness.pause,
                                   motion->brightness.strength);

        RS_projectedLightSetBrightness(light, (unsigned char)(brightness * flicker * 255.0f));
        distance_brightness = (unsigned char)(shine->distance_brightness * brightness);
        if (l3d_obj->is_parallel == 0) {
            float angle = l3d_obj->height;

            if (angle > l3d_obj->width)
                angle = l3d_obj->width;
            if (angle < 30.0f)
                angle = 30.0f;
            float distance = shine->has_distance ? shine->distance : 100000.0f;

            RS_projectedLightSetSpot(light, &position, &direction, distance_brightness, distance, angle);
        } else {
            RS_projectedLightSetDirectional(light, &direction, distance_brightness);
            if (shine->has_distance && shine->distance > 0.0f) {
                Matrix34 darkening;

                RS_memClear(darkening, sizeof(darkening));
                darkening[0][2] = 1.0f / shine->distance;
                darkening[2][3] = 1.0f;
                PSMTXConcat(darkening, darkening, inverse);
                RS_projectedLightSetDistanceMatrix(light, darkening);
            } else {
                RS_projectedLightSetDistanceMatrix(light, 0);
            }
        }
    } else {
        RS_projectedLightSetDirectionalFlag(light, 0);
        RS_projectedLightSetSpotFlag(light, 0);
    }
}

// Frees the projectors of a level.
void RS_portalProjectorsShutdown(PORTALprojectorSet *projectors)
{
    delete projectors;
}

// Finds the object that a projector moves with. The projector itself is not used.
Vec3 *PORTALprojector::RS_findObjectPosition(unsigned int l3d_handle)
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(l3d_handle);

    if (l3d_obj) {
        int handle = RS_recordObjectIterFirst(l3d_obj, 0);

        if (handle != -1) {
            R3Object *object = RS_handleToObject(handle);

            if (object)
                return &object->transform.position;
        }
    }
    return 0;
}

// Works out how bright or how large a flickering projector is now: it flickers for a while, then rests for a while. The projector itself is not used.
float PORTALprojector::RS_flicker(float *time, unsigned int flicker_kind, float seconds, float length, float pause, float strength)
{
    float value = 1.0f;

    if (flicker_kind) {
        *time += seconds;
        if (*time >= 0.0f) {
            if (*time < length) {
                switch (flicker_kind) {
                case FLICKER_RANDOM:
                case FLICKER_RANDOM_OPPOSITE:
                    value = RS_randFloat();
                    break;
                case FLICKER_WAVE:
                case FLICKER_WAVE_OPPOSITE:
                    value = fn_8003E108(*time / length * 3.14159274f);
                    break;
                }
                value = 1.0f - value * strength;
            } else {
                *time = -pause * (RS_randFloat() * 0.25f + value);
            }
        }
        if (flicker_kind == FLICKER_RANDOM_OPPOSITE || flicker_kind == FLICKER_WAVE_OPPOSITE)
            value = 1.0f - value;
    }
    return value;
}

// Makes a set of projectors, which is empty at first.
PORTALprojectorSet::PORTALprojectorSet(unsigned short new_max_count, unsigned short room_count)
{
    RS_memClear(this, sizeof(*this));
    projectors = (PORTALprojector **)RS_memAlloc(new_max_count * sizeof(PORTALprojector *), 0);
    max_count = new_max_count;
    rooms = (RoomProjectors *)RS_memAlloc(room_count * sizeof(RoomProjectors), 0);
    RS_memSet(rooms, 255, room_count * sizeof(RoomProjectors)); // NO_PROJECTOR
}

// Frees a set of projectors with everything in it.
PORTALprojectorSet::~PORTALprojectorSet()
{
    for (unsigned int i = 0; i < count; i++) {
        PORTALprojector *projector = projectors[i];

        if (projector) {
            RS_textureUnlink(&projector->light->texture);
            delete projector->light;
            delete projector;
        }
    }
    RS_memFree(projectors);
    RS_memFree(rooms);
}

// Adds a projector and notes it for each room that it reaches. A room can have three.
void PORTALprojectorSet::RS_add(PORTALprojector *projector, const unsigned short *room_numbers, unsigned short room_count)
{
    projectors[count] = projector;
    for (unsigned short i = 0; i < room_count; i++) {
        unsigned short *numbers = rooms[room_numbers[i]].numbers;

        for (unsigned short j = 0; j < MAX_ROOM_PROJECTORS; j++) {
            if (numbers[j] == NO_PROJECTOR) {
                numbers[j] = count;
                break;
            }
        }
    }
    count++;
}

// Moves all projectors of a level.
void PORTALprojectorSet::RS_update(float seconds)
{
    for (unsigned int i = 0; i < count; i++)
        this->projectors[i]->RS_update(seconds);
}

// Lets one projector get brighter or darker.
void PORTALprojectorSet::RS_fadeOne(const L3Dprojector *l3d_obj, float brightness, float seconds)
{
    if (!l3d_obj)
        return;
    for (unsigned int i = 0; i < count; i++) {
        PORTALprojector *projector = this->projectors[i];

        if (projector->l3d_obj == l3d_obj) {
            projector->RS_fade(brightness, seconds);
            return;
        }
    }
}

// Lets all projectors of a level get brighter or darker.
void PORTALprojectorSet::RS_fadeAll(float brightness, float seconds)
{
    for (unsigned int i = 0; i < count; i++)
        this->projectors[i]->RS_fade(brightness, seconds);
}

// Turns on the projectors that shine into a room, as far as there is room for more lights.
void PORTALprojectorSet::RS_addRoomLights(LightList *lights, int room)
{
    const RoomProjectors *room_projectors = &rooms[room];
    unsigned short max = MAX_ROOM_PROJECTORS - lights->RS_getCount();

    for (unsigned short i = 0; i < max; i++) {
        int number = room_projectors->numbers[i];

        if (number != NO_PROJECTOR) {
            ProjectedLight *light = this->projectors[number]->light;

            if (light->brightness)
                RS_lightListAdd(lights, light);
        }
    }
}

extern "C" {

// Finds the rooms that each view sees. Returns one bit for each view that sees what is outside; that is all of them if the level has no rooms.
int RS_portalRenderCullViews()
{
    Portals *portals = current_portals;

    if (!portals || !portals->is_enabled)
        return (unsigned char)((1 << RS_viewGetCount()) - 1);

    PortalsData *data = portals->data;

    data->views_outside = 0;
    data->num_shadows = 0;
    for (unsigned char i = 0; i < RS_viewGetCount(); i++) {
        if (RS_portalRenderCull(portals, i))
            portals->data->views_outside |= 1 << i;
    }
    return portals->data->views_outside;
}

}
