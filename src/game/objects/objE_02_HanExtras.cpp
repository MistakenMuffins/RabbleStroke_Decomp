
class type_info;
#pragma implementation "OBJstaticEndorGenerator"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "level_data/level_data.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "shading/layered_fog.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"

// The two edges of the band at one of its points.
struct BeamEdges {
    Vec3 left;
    Vec3 right;
};

extern const NodeNames endor_generator_parts;

// Updates a generator on Endor for one frame. It looks for the other one that has the same number; then one of the two has the beams between them, which go on
// and off.
void OBJstaticEndorGenerator::RS_update()
{
    OBJsimple::RS_update();

    if (other_handle == NO_HANDLE && !is_other) {
        ObjectIterator iterator;

        for (int handle = RS_objectIterFirst(GRP_HARMLESS, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            R3Object *object = RS_handleToObject(handle);
            if (object) {
                OBJstaticEndorGenerator *other = dynamic_cast<OBJstaticEndorGenerator *>(object);
                if (other && other != this && other->number == number) {
                    other->is_other = 1;
                    other_handle = handle;
                    break;
                }
            }
        }
    }

    if (other_handle != NO_HANDLE && !is_other) {
        for (unsigned int i = 0; i < 3; i++)
            RS_energyBeamUpdate(&beams[i], frame_seconds);

        time_left -= frame_seconds;
        if (time_left <= 0.0f) {
            is_off ^= 1;
            if (is_off) {
                time_left += cycle_time - on_time;
                RS_endorGeneratorSetSoundOn(this, 0);
            } else {
                time_left += on_time;
                RS_endorGeneratorSetSoundOn(this, 1);
            }
        }
        if (!is_off) {
            first_light = RS_randInt() & 7;
            second_light = RS_randInt() & 7;
        }
    }
}

// Lightning gets new random points, which it changes to from now on.
void RS_energyBeamChoosePoints(EnergyBeam *beam)
{
    beam->progress = 0.0f;
    beam->set ^= 1;
    beam->speed = RS_randRange(2.0f, 10.0f);
    for (unsigned int i = 0; i < ENERGY_BEAM_POINTS; i++) {
        if (i != 0 && i != ENERGY_BEAM_POINTS - 1) {
            beam->points[beam->set][i].u.values[0] = RS_randRange(-beam->look.spread_x, beam->look.spread_x);
            beam->points[beam->set][i].u.values[1] = RS_randRange(-beam->look.spread_x, beam->look.spread_x);
            beam->points[beam->set][i].u.values[2] = RS_randRange(-beam->look.spread_z, beam->look.spread_z);
        } else {
            beam->points[beam->set][i].RS_clear();
        }
    }
}

// Makes the picture of the lightning beams, if nothing uses it yet: 32 x 32 pixels that are brightest in the middle row.
void RS_energyBeamsInit()
{
    if (!energy_beam_user_count) {
        RS_memClear(&energy_beam_material, sizeof(Material));
        energy_beam_pixels = (unsigned char *)RS_memAlloc(32 * 32, 6);
        for (unsigned int y = 0; y < 32; y++) {
            unsigned char brightness = (unsigned char)(RS_sin(y * (3.1415927f / 32.0f)) * 255.0f);

            for (unsigned int x = 0; x < 32; x++) {
                unsigned int pixel = x % 8 + y % 4 * 8; // in its tile
                unsigned int tile = (x / 8 + y / 4 * 4) * 32; // tiles are 8 x 4 pixels

                energy_beam_pixels[pixel + tile] = brightness;
            }
        }
        DCFlushRange(energy_beam_pixels, 32 * 32);
        fn_7F63999C(RS_materialGetTexture(&energy_beam_material, 0), energy_beam_pixels, 32, 32, 1, 1, 0, 0);
        energy_beam_material.kind = 2;
        energy_beam_material.flags = 0x20003;
        energy_beam_material.color.r = 255;
        energy_beam_material.color.g = 255;
        energy_beam_material.color.b = 255;
        energy_beam_material.color.a = 255;
        energy_beam_material.textures.texture_count = 1;
        energy_beam_material.textures.uses[MATERIAL_USE_COLOR].texture = 0;
    }
    energy_beam_user_count++;
}

// Draws lightning between two places: a band of 15 rectangles along its points, which always shows its broad side to the camera.
void RS_energyBeamDraw(EnergyBeam *beam, const Vec3 *from, const Vec3 *to)
{
    Vec3 way;
    Vec3 direction;
    Vec3 side;
    Vec3 up;
    Vec3 edge;
    BeamEdges edges[2];
    Vec3 place;

    way.RS_setDifference(*to, *from);
    side.RS_setPerpendicular(way);
    RS_vec3Cross(&up, &side, &way);
    fn_8003EEF8(&up);

    float (*view)[4] = current_view->camera->view_matrix[0];
    fn_8003EF24(&direction, &way);
    fn_8003E8E0(&direction, view, &direction);
    PSMTXMultVec(&place, view, from);
    RS_vec3Cross(&edge, &direction, &place);
    edge.u.values[2] = 0.0f;
    RS_vec3Normalize(&edge);
    edge.u.values[0] *= beam->look.width;
    edge.u.values[1] *= beam->look.width;

    int now = 0;
    edges[now].left.u.values[0] = place.u.values[0] + edge.u.values[0];
    edges[now].left.u.values[1] = place.u.values[1] + edge.u.values[1];
    edges[now].left.u.values[2] = place.u.values[2];
    edges[now].right.u.values[0] = place.u.values[0] - edge.u.values[0];
    edges[now].right.u.values[1] = place.u.values[1] - edge.u.values[1];
    edges[now].right.u.values[2] = place.u.values[2];
    now ^= 1;

    // What follows goes to the graphics chip: four corners for each rectangle, and for each corner where it is in the picture (0 to 255).
    GXWGFifo[0].as_u8 = 0x80;
    GXWGFifo[0].as_u16 = (ENERGY_BEAM_POINTS - 1) * 4;
    float progress = RS_clamp(beam->progress + beam->jitter, 0.0f, 1.0f);
    float along = 0.0f; // how far this point is along the beam, 0 to 1
    float before = along;
    along += 1.0f / (ENERGY_BEAM_POINTS - 1);
    for (unsigned int i = 1; i < ENERGY_BEAM_POINTS; i++) {
        const Vec3 &old_point = beam->points[beam->set ^ 1][i];
        const Vec3 &new_point = beam->points[beam->set][i];
        place.RS_setAlong(*from, way, along + RS_lerp(old_point.u.values[2], new_point.u.values[2], progress));
        place.RS_addScaled(side, RS_lerp(old_point.u.values[0], new_point.u.values[0], progress));
        place.RS_addScaled(up, RS_lerp(old_point.u.values[1], new_point.u.values[1], progress));
        PSMTXMultVec(&place, view, &place);
        RS_vec3Cross(&edge, &direction, &place);
        edge.u.values[2] = 0.0f;
        RS_vec3Normalize(&edge);
        edge.u.values[0] *= beam->look.width;
        edge.u.values[1] *= beam->look.width;
        edges[now].left.u.values[0] = place.u.values[0] + edge.u.values[0];
        edges[now].left.u.values[1] = place.u.values[1] + edge.u.values[1];
        edges[now].left.u.values[2] = place.u.values[2];
        edges[now].right.u.values[0] = place.u.values[0] - edge.u.values[0];
        edges[now].right.u.values[1] = place.u.values[1] - edge.u.values[1];
        edges[now].right.u.values[2] = place.u.values[2];

        int last = now ^ 1;
        RS_writePosition(edges[last].left.u.values[0], edges[last].left.u.values[1], edges[last].left.u.values[2]);
        GXWGFifo[0].as_u8 = (u8)(before * 255.0f + 0.5f);
        GXWGFifo[0].as_u8 = 0;
        RS_writePosition(edges[now].left.u.values[0], edges[now].left.u.values[1], edges[now].left.u.values[2]);
        GXWGFifo[0].as_u8 = (u8)(along * 255.0f + 0.5f);
        GXWGFifo[0].as_u8 = 0;
        RS_writePosition(edges[now].right.u.values[0], edges[now].right.u.values[1], edges[now].right.u.values[2]);
        GXWGFifo[0].as_u8 = (u8)(along * 255.0f + 0.5f);
        GXWGFifo[0].as_u8 = 255;
        RS_writePosition(edges[last].right.u.values[0], edges[last].right.u.values[1], edges[last].right.u.values[2]);
        GXWGFifo[0].as_u8 = (u8)(before * 255.0f + 0.5f);
        GXWGFifo[0].as_u8 = 255;
        before = along;
        now = last;
        along += 1.0f / (ENERGY_BEAM_POINTS - 1);
    }
}

// Draws a generator on Endor. With mode 2 the three beams to the other one are drawn too, and with DRAW_LIGHTS there are two lights along them.
void OBJstaticEndorGenerator::RS_draw(int mode)
{
    static const Color light_colors[8] = {
        { 0xff, 0x80, 0x00, 0x00 }, { 0x80, 0x40, 0x00, 0x00 }, { 0x80, 0x40, 0x40, 0x00 }, { 0x40, 0x20, 0x00, 0x00 },
        { 0x40, 0x20, 0x20, 0x00 }, { 0x80, 0x80, 0x80, 0x00 }, { 0x80, 0x40, 0x40, 0x00 }, { 0x80, 0x00, 0x00, 0x00 },
    };
    static const int nodes[3] = { 0, 1, 2 }; // of both models; a beam goes from one to the same one of the other generator

    if (mode != DRAW_LIGHTS)
        RS_objectDrawModel(*this, mode, model_handle);

    switch (mode) {
    case DRAW_LIGHTS: {
        if (is_off)
            return;
        R3Object *other = RS_handleToObject(other_handle);
        if (!other)
            return;

        Transform from;
        Transform to;
        RS_modelInstanceGetPartTransform(&from, model_handle, matrix, 1);
        RS_modelGetNodeTransform(&to, other->model_handle, &other->transform, 1);

        Vec3 way;
        Vec3 place;
        way.RS_setDifference(to.position, from.position);
        float size = RS_vec3Length(&way) * 0.4f;
        place.RS_setAlong(from.position, way, 0.3f);
        RS_lightAddPoint(level_light_sets, 0, &light_colors[first_light], &place, size, 255);
        place.RS_setAlong(from.position, way, 0.7f);
        RS_lightAddPoint(level_light_sets, 0, &light_colors[second_light], &place, size, 255);
        break;
    }
    case 2: {
        if (other_handle == NO_HANDLE || is_off)
            return;
        R3Object *other = RS_handleToObject(other_handle);
        if (!other || !RS_modelInstanceGetVisibleViews(model_handle) && !RS_modelInstanceGetVisibleViews(other->model_handle))
            return;

        Transform from[3];
        Transform to[3];
        unsigned int i;
        for (i = 0; i < 3; i++) {
            int node = nodes[i];
            RS_modelInstanceGetPartTransform(&from[i], model_handle, matrix, node);
            RS_modelGetNodeTransform(&to[i], other->model_handle, &other->transform, node);
        }

        int fog_layers = RS_layeredFogObjectMask(0, 0.0f, 100000.0f);
        Color color;
        RS_setColor(color, 255, 80, 32, 255);
        RS_materialPrepareDraw(0);
        RS_materialSetupDraw(&energy_beam_material, &color, 0, 0, 0, 0, 0.0f, fog_layers);

        Matrix34 identity;
        RS_mtxIdentity(identity);
        GXLoadPosMtxImm(identity, 0);
        GXSetCurrentMtx(0);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(13, 1);
        GXSetVtxAttrFmt(0, 9, 1, 4, 0);
        GXSetVtxAttrFmt(0, 13, 1, 0, 8);
        fn_7F6377FC();
        GXSetClipMode(0);
        for (i = 0; i < 3; i++)
            RS_energyBeamDraw(&beams[i], &from[i].position, &to[i].position);
        break;
    }
    }
}

// Deletes a generator on Endor. If it had the beams, the other one is free again.
void OBJstaticEndorGenerator::RS_delete()
{
    if (!is_other) {
        R3Object *object = RS_handleToObject(other_handle);
        if (object) {
            OBJstaticEndorGenerator *other = dynamic_cast<OBJstaticEndorGenerator *>(object);
            if (other) {
                other->is_other = 0;
                other_handle = NO_HANDLE;
            }
        }
    }
    OBJsimpleIndestructibleGeneric::RS_delete();
}

// Makes the picture of the lightning beams for the generators on Endor.
int OBJstaticEndorGenerator::RS_load()
{
    if (!endor_generator_load_count)
        RS_energyBeamsInit();
    endor_generator_load_count++;
    return 1;
}

// The generators on Endor don't need the picture of the lightning beams any more.
int OBJstaticEndorGenerator::RS_unload()
{
    RS_energyBeamsFree();
    return 0;
}

// Sets up a generator on Endor: its types, which other one it works with, and how long the beams between them are on.
void OBJstaticEndorGenerator::RS_init(L3Dobject *l3d_obj)
{
    L3DendorGenerator *l3d_generator = static_cast<L3DendorGenerator *>(l3d_obj);

    node_names = &endor_generator_parts;
    OBJsimpleIndestructibleGeneric::RS_init(l3d_generator);
    RS_objectAddType(this, GRP_FX_POST_RENDER);
    RS_objectAddType(this, GRP_ADD_LIGHTS);
    number = l3d_generator->number;
    other_handle = NO_HANDLE;
    is_other = 0;
    time_left = l3d_generator->start_time;
    cycle_time = l3d_generator->cycle_time;
    on_time = l3d_generator->on_time;
    is_off = 1;
}

OBJstaticEndorGenerator *OBJstaticEndorGenerator::RS_create(int type)
{
    return new OBJstaticEndorGenerator(type);
}

// Starts or stops the sound of the energy between two generators on Endor, at both of them.
void RS_endorGeneratorSetSoundOn(OBJstaticEndorGenerator *generator, int is_on)
{
    R3Object *other = RS_handleToObject(generator->other_handle);

    if (other) {
        if (is_on) {
            RS_eventTurnOnAtObject(*generator, "endorhan_electric_lightning");
            RS_eventTurnOnAtObject(*other, "endorhan_electric_lightning");
        } else {
            RS_eventTurnOffAtObject(*generator, "endorhan_electric_lightning");
            RS_eventTurnOffAtObject(*other, "endorhan_electric_lightning");
        }
    }
}

// Updates lightning for one frame: it changes to its next points, and gets new ones when it is there.
void RS_energyBeamUpdate(EnergyBeam *beam, float seconds)
{
    if (!beam->is_started) {
        beam->set = 0;
        RS_energyBeamChoosePoints(beam);
        RS_energyBeamChoosePoints(beam);
        beam->is_started = 1;
    }
    beam->progress += beam->speed * seconds;
    beam->jitter = RS_randRange(-0.1f, 0.1f);
    if (beam->progress >= 1.0f)
        RS_energyBeamChoosePoints(beam);
}

// Something does not need the picture of the lightning beams any more. The last one frees it.
void RS_energyBeamsFree()
{
    if (--energy_beam_user_count == 0) {
        RS_memFreeLater(energy_beam_pixels, 4);
        RS_textureCacheRemoveTexture(RS_materialGetTexture(&energy_beam_material, 0));
    }
}

// Sets up the graphics chip for beams of energy: their material in orange, and vertices with a place (floats) and a texture place (bytes).
void RS_energyBeamsSetupDraw(int alpha)
{
    int fog_mask = RS_layeredFogObjectMask(0, 0.0f, 100000.0f);
    Color color;
    color.r = 255;
    color.g = 80;
    color.b = 32;
    color.a = alpha;

    RS_materialPrepareDraw(0);
    RS_materialSetupDraw(&energy_beam_material, &color, 0, 0, 0, 0, 0.0f, fog_mask);
    Matrix34 matrix;
    RS_mtxIdentity(matrix);
    GXLoadPosMtxImm(matrix, 0);
    GXSetCurrentMtx(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 8);
    fn_7F6377FC();
    GXSetClipMode(0);
}
