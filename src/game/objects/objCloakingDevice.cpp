
class type_info;
#pragma implementation "OBJcloakingDeviceAI"

#include "audio/events.h"
#include "characters/character.h"
#include "common.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/cloaking_device.h"
#include "objects/object_table.h"
#include "stdlib.h"

// Gets the cloaking device's flashes of lightning ready: loads their pictures, sets the material up and gives each flash its
// first random values.
void RS_arcEffectInit(OBJcloakingDeviceAI *device)
{
    unsigned int i;

    for (i = 0; i < ARC_TEXTURE_COUNT; i++) {
        char name[64];

        sprintf(name, "lightning%ld", i);
        RS_textureInitFromFile(&device->textures[i], 0, RS_textureFind(name, 0), 0, 0, 0.0f);
    }

    device->texture_count = ARC_TEXTURE_COUNT;
    RS_memClear(&device->material, sizeof(Material));
    device->material.kind = 2;
    device->material.flags = 0x40030003;
    device->material.color.r = 255;
    device->material.color.g = 255;
    device->material.color.b = 255;
    device->material.color.a = 255;
    RS_materialAddTexture(&device->material, 0, 0, device->textures);
    RS_materialAddTexture(&device->material, 2, 1, device->textures);

    device->arc_count = ARC_COUNT;
    device->longest_pause = 1.5f;
    device->longest_duration = 0.9f;
    device->width = 15.0f;
    device->height = 75.0f;
    for (i = 0; i < ARC_COUNT; i++)
        RS_cloakingArcRandomize(device, &device->arcs[i]);

    RS_objectAddType(device, GRP_FX_POST_RENDER);
}

// Gives one of the cloaking device's flashes of lightning new random values: when it starts, how long it lasts, how it looks and
// where it is, somewhere around the device.
void RS_cloakingArcRandomize(OBJcloakingDeviceAI *device, Arc *arc)
{
    Vec3 direction;
    Matrix34 matrix;

    arc->time_left = RS_randFloat() * -device->longest_pause;
    arc->duration = RS_randFloat() * device->longest_duration + 0.05f;
    arc->flicker_time = RS_randFloat() * 0.02f;
    arc->texture = RS_randInt() % device->texture_count;
    arc->half_width = (short)(device->width * (RS_randFloat() * 0.8f + 1.0f));
    arc->height = (short)(device->height * (RS_randFloat() * 1.2f + 1.0f));

    RS_mtxFromRotY(matrix, RS_randFloat() * 360.0f);
    PSMTXMultVec(&direction, matrix, &x_vector);
    arc->position.RS_setAlong(device->transform.position, direction, 30.0f);
    arc->position.u.values[1] += 170.0f;
}

// Lets the cloaking device's flashes of lightning flicker, end and start again.
void RS_cloakingArcsUpdate(OBJcloakingDeviceAI *device, float seconds)
{
    Arc *arc = device->arcs;

    for (unsigned int i = 0; i < device->arc_count; i++, arc++) {
        if (arc->time_left > 0.0f) {
            arc->flicker_time -= seconds;
            if (arc->flicker_time <= 0.0f) {
                arc->flicker_time = RS_randFloat() * 0.03f + 0.015f;
                if ((RS_randInt() & 7) == 0)
                    arc->flicker_time += 0.2f;
                arc->texture++;
                if (arc->texture >= device->texture_count)
                    arc->texture = 0;
                if ((RS_randInt() & 3) == 0) {
                    arc->half_width = (short)(device->width * (RS_randFloat() * 0.3f + 1.0f));
                    arc->height = (short)(device->height * (RS_randFloat() * 0.6f + 1.0f));
                }
            }
            arc->time_left -= seconds;
            if (arc->time_left <= 0.0f)
                RS_cloakingArcRandomize(device, arc);
        } else {
            arc->time_left += seconds;
            if (arc->time_left > 0.0f)
                arc->time_left = arc->duration;
        }
    }
}

// Draws the flashes of lightning around the cloaking device.
void RS_cloakingArcsDraw(OBJcloakingDeviceAI *device, int mode)
{
    if (mode != 1 && mode != 2)
        return;

    ViewCamera *camera = current_view->camera;
    int last_alpha = -1;

    RS_materialPrepareDraw(0);
    RS_lightsUseNone();
    RS_materialSetupDraw(&device->material, &render_state->white, 0, 0, 6143, 0, 0.0f, 0);

    int texture_map = render_state->texture_map;
    int next_texture_map = texture_map + 1;

    GXSetCurrentMtx(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 0, 3, 0);
    GXSetVtxAttrFmt(0, 13, 1, 1, 0);

    Viewport *viewport = current_view->viewport;

    RS_viewportSetWritesColor(viewport, mode == 2);
    RS_viewportSetWritesAlpha(viewport, mode == 1);

    for (unsigned int i = 0; i < device->arc_count; i++) {
        Arc *arc = &device->arcs[i];

        if (arc->time_left <= 0.0f)
            continue;

        Vec3 to_camera;
        Vec3 side;
        Matrix34 matrix;
        Vec3 center;
        float height = arc->height;

        center.RS_setAlong(arc->position, minus_y_vector, height * 0.5f);
        if (!RS_sphereInView(&center, (height + 30.0f) * 0.5f, &camera->planes))
            continue;

        to_camera.RS_setDifference(camera->position, arc->position);
        to_camera.u.values[1] = 0.0f;
        if (RS_vec3Length(&to_camera) < 0.000001f)
            continue;

        int alpha = (u8)(RS_min(arc->time_left * 2.0f / arc->duration, 1.0f) * 255.0f);

        if (last_alpha != alpha) {
            RS_constantColorSetAlpha(0, alpha);
            last_alpha = alpha;
        }

        fn_8003EEF8(&to_camera);
        RS_vec3Cross(&side, &y_vector, &to_camera);
        RS_setColumn(matrix, 0, side);
        RS_setColumn(matrix, 1, y_vector);
        RS_setColumn(matrix, 2, to_camera);
        RS_setPosition(matrix, arc->position);
        PSMTXConcat(matrix, camera->view_matrix[0], matrix);
        GXLoadPosMtxImm(matrix, 0);

        fn_7F63A210(&device->textures[arc->texture], texture_map);
        fn_7F63A210(&device->textures[arc->texture], next_texture_map);

        GXBegin(0x80, 0, 4);
        RS_writePosition(-arc->half_width, 0);
        RS_writeTexCoord(0, 0);
        RS_writePosition(arc->half_width, 0);
        RS_writeTexCoord(1, 0);
        RS_writePosition(arc->half_width, -arc->height);
        RS_writeTexCoord(1, 1);
        RS_writePosition(-arc->half_width, -arc->height);
        RS_writeTexCoord(0, 1);
    }

    RS_viewportSetWritesColor(viewport, true);
    RS_viewportSetWritesAlpha(viewport, false);
}

// Constructor of the cloaking device.
OBJcloakingDeviceAI::OBJcloakingDeviceAI(int type) : OBJsimpleAI(type)
{
}

void OBJcloakingDeviceAI::RS_delete()
{
    RS_eventTurnOffAtObject(*this, "hoth_generator_hum");
    OBJsimple::RS_free();
    delete this;
}

// Sets up the generator of a cloaking device from the level data, with its electric arcs.
void OBJcloakingDeviceAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimpleAI::RS_init(l3d_obj);
    RS_objectAddDrawFlags(this, SHADOW_ON | SHADOW_HAS_BACK | SHADOW_NEARER, 0);
    RS_arcEffectInit(this);
    RS_eventTurnOnAtObject(*this, "hoth_generator_hum");
}

// The generator of a cloaking device is destroyed.
int OBJcloakingDeviceAI::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_cloakingDeviceXplo");
    RS_simpleObjectRemoveShadow(this);
    return 1;
}

// Updates the generator of a cloaking device and its electric arcs for one frame.
void OBJcloakingDeviceAI::RS_update()
{
    OBJsimpleAI::RS_update();
    RS_cloakingArcsUpdate(this, frame_seconds);
}

// Draws the generator of a cloaking device, and its electric arcs when the model can be seen in this view.
void OBJcloakingDeviceAI::RS_draw(int mode)
{
    RS_objectDrawModel(*this, mode, model_handle);
    if ((mode == 1 || mode == 2) && ((RS_modelInstanceGetVisibleViews(model_handle) >> current_view_number) & 1))
        RS_cloakingArcsDraw(this, mode);
}
