#include "effects/marks.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "portals/portals.h"
#include "shading/layered_fog.h"
#include "shading/tev.h"

// Draws the round shadows that fell on the floors of rooms: each on all the rooms that it reaches, or as a flat square.
void RS_portalProjectedShadowsDraw(Portals *portals, int view)
{
    Material *material = &shadow_textures->material;
    PortalShadow *shadow = portals->data->shadows;
    unsigned int i;

    RS_materialPrepareDraw(0);
    RS_shadowLightBegin();

    int unk_100 = (portals->data->flags & PORTALS_UNK_100) != 0;

    for (i = 0; i < portals->data->num_shadows; i++, shadow++) {
        if (!shadow->shade->ground_alpha[view])
            continue;

        unsigned short rooms[16];
        unsigned int room_count = RS_portalsFindRooms(portals, rooms, 16, &shadow->sphere.center, shadow->sphere.radius, 1);

        if (!room_count)
            continue;

        int fog_mask = current_layered_fog->flags ? RS_layeredFogObjectMask(0, shadow->sphere.center.u.values[1], shadow->sphere.radius) : 0;

        RS_materialSetupDraw(material, &material->color, 0, shadow->shade, 0, 0, 0.0f, fog_mask);
        if ((portals->data->flags & PORTALS_FLAT_SHADOWS) && !shadow->shade->is_never_flat) {
            RS_viewportSetDepthOffset(current_view->viewport, 1.5f);
            GXSetCurrentMtx(0);
            GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
            GXLoadNrmMtxImm(current_view->camera->view_matrix[0], 0);
            GXClearVtxDesc();
            GXSetVtxDesc(9, 1);
            GXSetVtxDesc(10, 1);
            GXSetVtxAttrFmt(0, 9, 1, 4, 0);
            GXSetVtxAttrFmt(0, 10, 0, 1, 6);
            GXBegin(0x80, 0, 4);
            RS_writePosition(shadow->sphere.center.u.values[0] - shadow->sphere.radius, shadow->sphere.center.u.values[1],
                shadow->sphere.center.u.values[2] - shadow->sphere.radius);
            RS_writeNormal(0, 64, 0);
            RS_writePosition(shadow->sphere.center.u.values[0] + shadow->sphere.radius, shadow->sphere.center.u.values[1],
                shadow->sphere.center.u.values[2] - shadow->sphere.radius);
            RS_writeNormal(0, 64, 0);
            RS_writePosition(shadow->sphere.center.u.values[0] + shadow->sphere.radius, shadow->sphere.center.u.values[1],
                shadow->sphere.center.u.values[2] + shadow->sphere.radius);
            RS_writeNormal(0, 64, 0);
            RS_writePosition(shadow->sphere.center.u.values[0] - shadow->sphere.radius, shadow->sphere.center.u.values[1],
                shadow->sphere.center.u.values[2] + shadow->sphere.radius);
            RS_writeNormal(0, 64, 0);
            RS_viewportSetDepthOffset(current_view->viewport, 0.0f);
        } else {
            for (unsigned int j = 0; j < room_count; j++) {
                Room *room = &portals->rooms[rooms[j]];

                if (RS_isRoomHidden(room->index))
                    continue;

                Matrix34 matrix;

                RS_mtxFromScale(matrix, portals->data->scale);
                PSMTXConcat(matrix, room->matrix, matrix);

                // Flags like those of RS_modelInstanceDraw.
                int flags = 1024;

                if (portals->data->flags & PORTALS_UNK_80)
                    flags |= 8;
                if (portals->data->flags & PORTALS_UNK_1000)
                    flags |= 8192;
                RS_modelInstanceDrawShadowOn(portals->models[room->model].model, matrix, &shadow->sphere, flags, 0, unk_100);
            }
        }
    }
    RS_shadowLightEnd();
}

// Notes a round shadow that is to be drawn on the floors of the rooms, if there is space for it.
void RS_portalProjectedShadowsAdd(const Vec3 *place, float radius, ModelShade *shade)
{
    PortalsData *data = current_portals->data;

    if (!(data->flags & PORTALS_NO_SHADOWS) && data->num_shadows < MAX_PORTAL_SHADOWS) {
        PortalShadow *shadow = &data->shadows[data->num_shadows++];

        shadow->shade = shade;
        shadow->sphere.center = *place;
        shadow->sphere.radius = radius;
    }
}
