// The class SKYgas.

class type_info;
#pragma implementation "SKYgas"

#include "effects/marks.h"
#include "globals.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "portals/portals.h"
#include "shading/feedback_texture.h"
#include "shading/layered_fog.h"
#include "shading/tev.h"
#include "shading/texture_projection.h"
#include "sky/sky.h"

// Loads the sky of a gas planet and sets it up. has_effects: makes the textures that move and finds the beads, which are rooms of the level.
void SKYgas::RS_init(int has_effects)
{
    RS_skyInitMainDome(this, "GasSkySphere");
    RS_skyObjectSetModelFlags(&main_dome, MODEL_REDO_SPHERE);
    RS_skyAddDomeObject(this, &stars, "gfxSkyStars", SKY_OBJECT_DOME, 0);
    gas.RS_init("GasSky", 0, SKY_OBJECT_GASTUNNEL); // RS_draw draws it, not SKYbasic::RS_draw

    this->has_effects = has_effects;
    if (this->has_effects) {
        sky_material = RS_modelInstanceGetMaterials(main_dome.model)->materials;
        gas_material = RS_modelInstanceGetMaterials(gas.model)->materials;
        RS_materialUnlinkTexture(RS_modelInstanceGetMaterials(main_dome.model), sky_material, 0);

        clouds = new FeedbackTexture(256, 256, GX_TF_RGBA8);
        clouds->RS_setSource(0, "GasPlanetClouds2");
        clouds->RS_setKind(3);
        near_clouds = new FeedbackTexture(256, 256, GX_TF_RGBA8);
        near_clouds->RS_setSource(0, "GasPlanetClouds2");
        near_clouds->RS_setKind(1);
        distortion = new FeedbackTexture(128, 128, GX_TF_I8);
        distortion->RS_setSource(0, "indMawShield");
        distortion->RS_setKind(2);

        RS_materialSetTexture(sky_material, MATERIAL_USE_COLOR, 0, &clouds->texture);
        RS_materialSetCoordMatrix(gas_material, 0, TEXTURE_MATRIX_1);
        RS_materialAddTexture(gas_material, MATERIAL_USE_ALPHA, 1, &distortion->texture);
        gas_material->flags |= MATERIAL_WITHOUT_GLOW | MATERIAL_BLENDED;

        Portals *portals = current_portals;
        bead_count = 0;
        for (unsigned int i = 0; i < portals->num_sectors; i++) {
            Room *room = &portals->rooms[i];

            if (!RS_gsysStrncmpNoCase(portals->models[room->model].name, "fltgasplanetplsrbead", 20)) {
                bead_places[bead_count] = room->bounds.sphere.center;
                bead_radii[bead_count++] = room->bounds.sphere.radius;
            }
        }

        RS_objectAddType(this, GRP_PRE_RENDER);
        path_direction_count = 0;
        path_direction.RS_clear();
        added_alpha = 0;
        scroll = 0.0f;
    }
}

// Draws the sky of a gas planet. With has_effects it is made of textures that move, and it lies along the path through the rooms of the level.
void SKYgas::RS_draw(int mode)
{
    if (has_effects) {
        if (mode == DRAW_PREPARE) {
            // The textures are made once for all views, and only those that are seen: nearness is still that of the last frame.
            if (current_view_number == 0) {
                if (nearness < 255) {
                    clouds->RS_update();
                    distortion->RS_update();
                }
                if (nearness)
                    near_clouds->RS_update();
                RS_textureCacheInvalidateTexture(RS_materialGetTexture(sky_material, 0));
                RS_textureCacheInvalidateTexture(RS_materialGetTexture(gas_material, 1));
            }
        } else if (mode == SKY_DRAW_BEHIND) {
            ViewCamera *camera = current_view->camera;
            Portals *portals = current_portals;
            Vec3 ahead;
            Vec3 way;
            Vec3 side;
            Vec3 up;
            Vec3 near_place;
            Vec3 far_place;
            Vec3 near_direction;
            Matrix34 matrix;
            Matrix34 part_matrix;

            // The nearest bead: 0 up to 2000 from the middle of it, 1 from 2800 on.
            float distance = 1e9f;
            for (unsigned int i = 0; i < bead_count; i++) {
                float part = RS_clamp((RS_vec3Distance(&bead_places[i], &camera->draw_position) - 2000.0f) * 0.00125f, 0.0f, 1.0f);

                if (distance > part)
                    distance = part;
            }
            nearness = (unsigned char)((1.0f - distance) * 255.0f);

            // The lower the z of the camera is, the thicker is the gas. The stars disappear behind it.
            float depth = RS_clamp(-camera->position.u.values[2] * 0.0008f - 0.25f, 0.1f, 1.0f);
            float brightness = depth * 255.0f;
            unsigned char gas_alpha = (unsigned char)brightness;
            unsigned char stars_alpha = 255 - gas_alpha + (nearness >> 5);
            unsigned short alpha = stars_alpha;
            alpha = (unsigned short)(alpha + distance * 63.0f);
            if (alpha > 255)
                alpha = 255;
            stars.RS_setAlpha(alpha);
            if (current_layered_fog) {
                float intensity = depth * 214.0f;
                current_layered_fog->settings[0].max_intensity = (unsigned char)(distance * intensity);
            }

            // Where the path goes, evened out over the last frames: path_direction is the sum of their directions. After more than 20 it is halved, so that the old
            // ones count less and less.
            ahead.RS_setAlong(camera->draw_position, camera->forward[0], 200.0f);
            RS_portalWorldTraceFindNearest(portals, portals->data->room_path, &ahead, &near_place, &near_direction);
            ahead.RS_setAlong(camera->draw_position, near_direction, 800.0f);
            RS_portalWorldTraceFindNearest(portals, portals->data->room_path, &ahead, &far_place, 0);
            way.RS_setDifference(far_place, near_place);
            RS_vec3Normalize(&way);
            path_direction.RS_add(way);
            path_direction_count++;
            if (path_direction_count > 20) {
                path_direction_count = 10;
                path_direction.RS_scale(0.5f);
            }
            way.RS_setScaled(path_direction, 1.0f / path_direction_count);
            RS_vec3Normalize(&way);

            // The more the camera looks across the path, the more alpha the gas gets: nothing along it, all from about 37 degrees on.
            float along = way.RS_dot(camera->forward[0]);
            added_alpha = (unsigned char)((1.0f - RS_clamp((RS_abs(way.RS_dot(camera->forward[0])) - 0.8f) * 5.0f, 0.0f, 1.0f)) * brightness);
            RS_vec3Perpendicular(&side, &way);
            RS_vec3Cross(&up, &side, &way);
            RS_setColumn(matrix, 0, up);
            RS_setColumn(matrix, 1, side);
            RS_setColumn(matrix, 2, way);
            RS_setPosition(matrix, zero_vector);
            RS_portalFxSetMatrix(matrix);

            if (nearness < 255) {
                // Away from the beads the dome is three times as long along the path.
                RS_materialSetTexture(sky_material, MATERIAL_USE_COLOR, 0, &clouds->texture);
                main_dome.RS_setAlpha(255 - nearness);
                RS_mtxFromScaleFactors(part_matrix, 1.0f, 1.0f, 3.0f);
                PSMTXConcat(part_matrix, matrix, part_matrix);
                main_dome.RS_setMatrix(part_matrix);
                SKYbasic::RS_draw(mode);
                main_dome.RS_setAlpha(255);
            }
            if (nearness) {
                // Near a bead it is drawn three times, and each one turns around another axis.
                RS_materialSetTexture(sky_material, MATERIAL_USE_COLOR, 0, &near_clouds->texture);
                RS_gfxSetDepth(PASSES_ALWAYS, 0);
                RS_gfxKeepStates(KEEPS_DEPTH);
                RS_mtxFromRotX(part_matrix, shading_state->time * 2.0f);
                main_dome.RS_setAlpha(nearness);
                main_dome.RS_setMatrix(part_matrix);
                SKYbasic::RS_draw(mode);
                RS_gfxSetBlending(BLENDING_ADD);
                RS_gfxKeepStates(KEEPS_BLENDING);
                RS_mtxFromRotY(part_matrix, shading_state->time * 2.1f + 90.0f);
                main_dome.RS_setMatrix(part_matrix);
                SKYbasic::RS_draw(mode);
                RS_mtxFromRotZ(part_matrix, shading_state->time * 1.9f + 90.0f);
                main_dome.RS_setMatrix(part_matrix);
                SKYbasic::RS_draw(mode);
                main_dome.RS_setAlpha(255);
                RS_gfxReleaseStates(255);
            }

            // The gas is a tunnel around the camera, 28 times as long along the path.
            RS_mtxFromScaleFactors(part_matrix, 1.0f, 1.0f, 28.0f);
            PSMTXConcat(part_matrix, matrix, part_matrix);
            gas.RS_setMatrix(part_matrix);

            // Its color texture drifts all the time in one direction, and in the other one as much as the camera looks along the path. The texture for its alpha is
            // projected from the camera in the direction of the path.
            RS_mtxLightPerspective(part_matrix, camera->up_slope, camera->aspect, 0.3f, -0.3f, 0.5f, 0.5f);
            RS_mtxInverseNoScale(matrix, matrix);
            PSMTXConcat(part_matrix, part_matrix, matrix);
            __builtin_memcpy(matrix, camera->facing_matrix[0], sizeof(matrix));
            RS_setPosition(matrix, zero_vector);
            PSMTXConcat(part_matrix, part_matrix, matrix);
            scroll += frame_seconds * along * 0.22f;
            RS_mtxFromTranslation(matrix, shading_state->time * -0.04f, scroll, 0.0f);

            TextureProjections *projections = texture_projections;
            projections->items[MATERIAL_USE_COLOR].RS_setSource(COORD_SOURCE_TEXTURE, 0);
            projections->items[MATERIAL_USE_COLOR].RS_setMatrixId(TEXTURE_MATRIX_1);
            projections->items[MATERIAL_USE_COLOR].RS_loadMatrix(matrix);
            projections->items[MATERIAL_USE_COLOR].RS_turnOn(1);
            projections->items[MATERIAL_USE_ALPHA].RS_setSource(COORD_SOURCE_VIEW_PLACE, 0);
            projections->items[MATERIAL_USE_ALPHA].RS_setPostMatrixId(SECOND_MATRIX_18, 0);
            projections->items[MATERIAL_USE_ALPHA].RS_loadPostMatrix(part_matrix);
            projections->items[MATERIAL_USE_ALPHA].RS_turnOn(1);
            render_state->added_alpha = added_alpha;
            RS_depthStateSetPlane(camera->far_distance * 0.985f);

            RS_gfxSetBlending(BLENDING_ADD);
            RS_gfxKeepStates(KEEPS_BLENDING);
            gas.RS_setAlpha((unsigned char)((int)gas_alpha * distance));
            gas.RS_draw(mode, &current_view->camera->draw_position, 0.0f);
            RS_gfxReleaseStates(KEEPS_BLENDING);
            RS_depthStateReset();
            render_state->added_alpha = 0;
            projections->items[MATERIAL_USE_ALPHA].RS_turnOn(0);
            projections->items[MATERIAL_USE_COLOR].RS_turnOn(0);
        }
    } else {
        SKYbasic::RS_draw(mode);
    }
}

SKYgas *RS_skyGasCreate(int type, int has_effects)
{
    SKYgas *sky = new SKYgas(type);
    sky->RS_init(has_effects);
    return sky;
}

// Removes the sky of a gas planet.
void SKYgas::RS_delete()
{
    gas.RS_release();
    if (has_effects) {
        delete clouds;
        delete near_clouds;
        delete distortion;
    }
    RS_skyFree(this);
    delete this;
}
