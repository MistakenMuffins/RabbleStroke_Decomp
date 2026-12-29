#include "globals.h"
#include "level_data/area.h"
#include "level_data/level_objects.h"
#include "math_asm.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "scripts/script.h"

// The level data of the object that an area moves with, or 0.
L3Dobject *RS_areaGetCarrier(L3Dobject *area)
{
    // What RS_getHintPart does; the offset is used once more below.
    int offset = l3d_part_offsets[area->object_class].offsets[L3D_PART_HINT];
    L3DhintPart *part;

    if (!offset)
        part = 0;
    else
        part = (L3DhintPart *)&area->bytes[offset];
    if (offset >> 16)
        part = 0;

    if (part)
        return RS_l3dFromHandle(part->carrier);
    if (area->object_class == L3D_CLASS_CAMERA_ZONE)
        return RS_l3dFromHandle(static_cast<L3DcameraZone *>(area)->carrier);
    return 0;
}

// Makes the areas of a level from its data: first the boxes, then the round ones. For the objects that some of them move with it notes where they stand.
void RS_areasInit()
{
    Matrix34 matrix;
    int carrier_count = 0;
    static Vec3 middle = VEC3(0.5f, 0.5f, 0.5f); // of a box, as a part of its size
    unsigned int i;
    unsigned int number = 0;
    Area *area;
    int is_flat;

    level_areas = new Area[level_data.table->box_area_count + level_data.table->round_area_count];
    areas_by_number = new Area *[level_data.table->object_count + 1];
    RS_memClear(areas_by_number, (level_data.table->object_count + 1) * sizeof(Area *));

    for (i = 0; i < level_data.table->box_area_count; i++, number++) {
        area = &level_areas[number];
        L3Dobject *l3d_obj = level_data.table->box_areas[i];
        L3DhintPart *part = l3d_obj->RS_getHintPart();
        areas_by_number[l3d_obj->number] = area;

        if (part)
            is_flat = part->is_flat != 0;
        else
            is_flat = 1;
        if (l3d_obj->object_class == L3D_CLASS_CAMERA_ZONE)
            is_flat = 0;
        area->carrier = RS_areaGetCarrier(l3d_obj) ? carrier_count++ : AREA_CARRIER_NONE;

        RS_mtxFromScaleXyz(matrix, &l3d_obj->size);
        RS_mtxRotX(matrix, l3d_obj->rotation[0]);
        RS_mtxRotY(matrix, l3d_obj->rotation[1]);
        RS_mtxRotZ(matrix, l3d_obj->rotation[2]);
        if (l3d_obj->rotation[0] == 0.0f && l3d_obj->rotation[1] == 0.0f && l3d_obj->rotation[2] == 0.0f) {
            area->kind = is_flat ? AREA_RECTANGLE : AREA_BOX;
            area->u.box.low = l3d_obj->position;
            area->u.box.size = l3d_obj->size;
        } else {
            area->kind = is_flat ? AREA_TURNED_RECTANGLE : AREA_TURNED_BOX;
            RS_mtxGetColumn(&area->u.turned.axes[0], 0, matrix);
            area->u.turned.size[0] = RS_vec3Normalize(&area->u.turned.axes[0]);
            RS_mtxGetColumn(&area->u.turned.axes[1], 1, matrix);
            area->u.turned.size[1] = RS_vec3Normalize(&area->u.turned.axes[1]);
            RS_mtxGetColumn(&area->u.turned.axes[2], 2, matrix);
            area->u.turned.size[2] = RS_vec3Normalize(&area->u.turned.axes[2]);
            area->u.turned.low[0] = area->u.turned.axes[0].RS_dot(l3d_obj->position);
            area->u.turned.low[1] = area->u.turned.axes[1].RS_dot(l3d_obj->position);
            area->u.turned.low[2] = area->u.turned.axes[2].RS_dot(l3d_obj->position);
            area->u.turned.high[0] = area->u.turned.low[0] + area->u.turned.size[0];
            area->u.turned.high[1] = area->u.turned.low[1] + area->u.turned.size[1];
            area->u.turned.high[2] = area->u.turned.low[2] + area->u.turned.size[2];
        }
        RS_mtxTranslate(matrix, &l3d_obj->position);
        PSMTXMultVec(&area->center, matrix, &middle);
    }

    for (i = 0; i < level_data.table->round_area_count; i++, number++) {
        area = &level_areas[number];
        L3Dobject *l3d_obj = level_data.table->round_areas[i];
        L3DhintPart *part = l3d_obj->RS_getHintPart();
        areas_by_number[l3d_obj->number] = area;

        if (part)
            is_flat = part->is_flat != 0;
        else
            is_flat = 0;
        if (is_flat)
            area->kind = AREA_CIRCLE;
        else
            area->kind = AREA_BALL;
        area->center = l3d_obj->position;
        area->u.round.center = area->center;
        area->u.round.radius = l3d_obj->radius;
        area->u.round.radius_squared = l3d_obj->radius * l3d_obj->radius;
        area->carrier = RS_areaGetCarrier(l3d_obj) ? carrier_count++ : AREA_CARRIER_NONE;
    }

    if (!carrier_count) {
        area_carriers = 0;
        return;
    }
    area_carriers = new AreaCarrier[carrier_count];
    for (i = 0; i < level_data.table->object_count; i++) {
        area = areas_by_number[i + 1];
        if (area && area->carrier != AREA_CARRIER_NONE) {
            AreaCarrier *carrier = &area_carriers[area->carrier];
            carrier->frame = -1;
            carrier->l3d_obj = RS_areaGetCarrier(level_data.table->objects[i]);
            RS_l3dGetMatrix(carrier->place, carrier->l3d_obj);
            RS_mtxInverse(carrier->place, carrier->place);
            RS_mtxIdentity(carrier->to_area);
        }
    }
}

// Whether a place is in an area. With a scale above 1 it counts as larger than it is, which makes an area hard to leave again.
int RS_areaContainsPoint(const Vec3 *place, const L3Dobject *l3d_obj, float scale)
{
    const Area *area = areas_by_number[l3d_obj->number];
    float extra = scale - 1.0f;
    Vec3 way; // from the corner of a box
    Vec3 moved;
    float distance;

    if (area->carrier != AREA_CARRIER_NONE) {
        AreaCarrier *carrier = &area_carriers[area->carrier];
        if (carrier->frame != RS_gamehubGetFrame()) {
            R3Object *object = RS_handleToObject(RS_recordObjectIterFirst(carrier->l3d_obj, 0));
            if (object) {
                Matrix34 matrix;
                PSMTXConcat(matrix, object->matrix, carrier->place);
                RS_mtxInverse(carrier->to_area, matrix);
                carrier->frame = RS_gamehubGetFrame();
            }
        }
        PSMTXMultVec(&moved, carrier->to_area, place);
        place = &moved;
    }

    switch (area->kind) {
    case AREA_RECTANGLE:
        way.RS_setDifference(*place, area->u.box.low);
        if (extra == 0.0f) {
            if (way.u.values[0] < 0.0f || way.u.values[0] > area->u.box.size.u.values[0])
                return 0;
            if (way.u.values[2] < 0.0f || way.u.values[2] > area->u.box.size.u.values[2])
                return 0;
            return 1;
        } else {
            if (way.u.values[0] < -area->u.box.size.u.values[0] * extra || way.u.values[0] > area->u.box.size.u.values[0] * (extra + 1.0f))
                return 0;
            if (way.u.values[2] < -area->u.box.size.u.values[2] * extra || way.u.values[2] > area->u.box.size.u.values[2] * (extra + 1.0f))
                return 0;
            return 1;
        }
    case AREA_BOX:
        way.RS_setDifference(*place, area->u.box.low);
        if (extra == 0.0f) {
            if (way.u.values[0] < 0.0f || way.u.values[0] > area->u.box.size.u.values[0])
                return 0;
            if (way.u.values[1] < 0.0f || way.u.values[1] > area->u.box.size.u.values[1])
                return 0;
            if (way.u.values[2] < 0.0f || way.u.values[2] > area->u.box.size.u.values[2])
                return 0;
            return 1;
        } else {
            if (way.u.values[0] < -area->u.box.size.u.values[0] * extra || way.u.values[0] > area->u.box.size.u.values[0] * (extra + 1.0f))
                return 0;
            if (way.u.values[1] < -area->u.box.size.u.values[1] * extra || way.u.values[1] > area->u.box.size.u.values[1] * (extra + 1.0f))
                return 0;
            if (way.u.values[2] < -area->u.box.size.u.values[2] * extra || way.u.values[2] > area->u.box.size.u.values[2] * (extra + 1.0f))
                return 0;
            return 1;
        }
    case AREA_TURNED_RECTANGLE:
        distance = place->RS_dot(area->u.turned.axes[0]);
        if (extra == 0.0f) {
            if (distance < area->u.turned.low[0] || distance > area->u.turned.high[0])
                return 0;
            distance = place->RS_dot(area->u.turned.axes[2]);
            if (distance < area->u.turned.low[2] || distance > area->u.turned.high[2])
                return 0;
            return 1;
        } else {
            if (distance < area->u.turned.low[0] - area->u.turned.size[0] * extra || distance > area->u.turned.high[0]
                + area->u.turned.size[0] * extra)
                return 0;
            distance = place->RS_dot(area->u.turned.axes[2]);
            if (distance < area->u.turned.low[2] - area->u.turned.size[2] * extra || distance > area->u.turned.high[2]
                + area->u.turned.size[2] * extra)
                return 0;
            return 1;
        }
    case AREA_TURNED_BOX:
        distance = place->RS_dot(area->u.turned.axes[0]);
        if (extra == 0.0f) {
            if (distance < area->u.turned.low[0] || distance > area->u.turned.high[0])
                return 0;
            distance = place->RS_dot(area->u.turned.axes[1]);
            if (distance < area->u.turned.low[1] || distance > area->u.turned.high[1])
                return 0;
            distance = place->RS_dot(area->u.turned.axes[2]);
            if (distance < area->u.turned.low[2] || distance > area->u.turned.high[2])
                return 0;
            return 1;
        } else {
            if (distance < area->u.turned.low[0] - area->u.turned.size[0] * extra || distance > area->u.turned.high[0]
                + area->u.turned.size[0] * extra)
                return 0;
            distance = place->RS_dot(area->u.turned.axes[1]);
            if (distance < area->u.turned.low[1] - area->u.turned.size[1] * extra || distance > area->u.turned.high[1]
                + area->u.turned.size[1] * extra)
                return 0;
            distance = place->RS_dot(area->u.turned.axes[2]);
            if (distance < area->u.turned.low[2] - area->u.turned.size[2] * extra || distance > area->u.turned.high[2]
                + area->u.turned.size[2] * extra)
                return 0;
            return 1;
        }
    case AREA_CIRCLE: {
        distance = place->u.values[0] - area->u.round.center.u.values[0];
        float z = place->u.values[2] - area->u.round.center.u.values[2];
        distance = distance * distance + z * z; // from here on it is the square, like that of a ball
        if (extra == 0.0f)
            return distance <= area->u.round.radius_squared;
        return RS_estimateSqrt(distance) <= area->u.round.radius * (extra + 1.0f);
    }
    case AREA_BALL:
        distance = RS_distanceSquared(*place, area->u.round.center);
        if (extra == 0.0f)
            return distance <= area->u.round.radius_squared;
        return RS_estimateSqrt(distance) <= area->u.round.radius * (extra + 1.0f);
    }
    return 0;
}

// Finds out where the center of an area is now, for one that moves with an object too.
void RS_areaGetCenter(Vec3 *result, const L3Dobject *area)
{
    const Area *data = areas_by_number[area->number];

    switch (data->kind) {
    case AREA_CIRCLE:
    case AREA_RECTANGLE:
    case AREA_TURNED_RECTANGLE:
        result->RS_set(data->center.u.values[0], 0.0f, data->center.u.values[2]);
        break;
    case AREA_BALL:
    case AREA_BOX:
    case AREA_TURNED_BOX:
        result->RS_set(data->center.u.values[0], data->center.u.values[1], data->center.u.values[2]);
        break;
    }
    if (data->carrier != AREA_CARRIER_NONE) {
        Matrix34 matrix;
        AreaCarrier *carrier = &area_carriers[data->carrier];
        R3Object *object = RS_handleToObject(RS_recordObjectIterFirst(carrier->l3d_obj, 0));

        if (object)
            PSMTXConcat(matrix, object->matrix, carrier->place);
        else
            RS_mtxInverse(matrix, carrier->to_area);
        PSMTXMultVec(result, matrix, result);
    }
}

// Whether a flag of the level's script is set, like RS_isFlagSet.
static inline int RS_isAreaFlagSet(unsigned int number)
{
    if (number - 1 <= 126) {
        int word = level_script_flags.words[number >> 5 & 3];
        int mask = 1 << (number & 31);
        return (word & mask) != 0;
    }
    return 0;
}

// Looks which of the areas in an object's list a place is in now, and runs what the level data says for each one that was just entered or left.
// inside: a bit for each area, in count numbers; if it is 0, the highest bit of the handle in the list keeps it.
void RS_areasRunTriggers(L3Dobject *l3d_obj, const Vec3 *place, unsigned long long *inside, unsigned int count)
{
    int *list = static_cast<L3DmodelObject *>(l3d_obj)->areas;
    unsigned long long *bits = inside; // the number that has the bit of the next area
    int is_inside = 0;
    unsigned long long mask = 1;
    unsigned int i;
    int handle;

    if (!list)
        return;
    for (i = 0; (handle = *list) != -1; i++, list++, mask <<= 1) {
        if (!(i & 63)) {
            unsigned int index = i >> 6;

            bits = inside + index;
            mask = 1;
            if (index > count) // BUG: it should be >=, this allows one number too many
                break;
        }
        L3Dobject *area = level_data.table->objects[(handle & 0xffff) - 1];
        L3DhintPart *part = area->RS_getHintPart();
        if (!part)
            continue;
        int number = RS_getFlagNumber(part->flag);
        if (number && !RS_isAreaFlagSet(number))
            continue;
        number = RS_getCounterNumber(part->counter);
        if (number && RS_getCounter(number) < part->minimum)
            continue;

        is_inside = RS_areaContainsPoint(place, area, 1.0f);
        if (bits) {
            if (is_inside) {
                if (*bits & mask)
                    continue;
            } else {
                if (!(*bits & mask))
                    continue;
            }
            *bits ^= mask;
        } else {
            if (is_inside) {
                if (handle < 0)
                    continue;
            } else {
                if (handle >= 0)
                    continue;
            }
            *list = handle ^ 0x80000000;
        }

        L3DareaAction *action = is_inside ? &part->enter : &part->leave;
        RS_changeFlag(action->flag, action->flag_change);
        RS_changeCounter(action->counter, action->amount);
        if (action->script)
            RS_scriptRun(area->RS_getAddress(action->script), 1, area, l3d_obj);
    }
    count = is_inside;
}

// Frees the areas of a level.
void RS_areasFree()
{
    delete level_areas;
    delete areas_by_number;
    if (area_carriers)
        delete area_carriers;
}
