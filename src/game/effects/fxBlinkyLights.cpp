#include "cutscene/cutscene.h"
#include "effects/blinking_lights.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "math_asm.h"
#include "models/model_file.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "stdlib.h"
#include "weapons/laser.h"
#include "weapons/laser_draw.h"

// The textures of blinking lights and of their beams, not loaded yet.
LoadedTexture blinking_light_textures[BLINKING_LIGHT_COLOR_COUNT];

LoadedTexture blinking_light_beam_texture;

// Makes the blinking lights of a model, if their file has some for it in this level: finds the bone and the place of each light.
void *RS_blinkingLightsCreateModelData(Model *model)
{
    if (!model->named_nodes)
        return 0;

    char level_name[256];

    sprintf(level_name, "lvl_%s_%02ld", current_level->folder, RS_levelGetPart(current_level));

    for (unsigned int i = 0; i < blinking_light_file->count; i++) {
        if (RS_stringCompareNoCase(model->name, blinking_light_file->models[i]->model_name) != 0)
            continue;

        const char *only_level = blinking_light_file->models[i]->level_name;

        if (only_level && RS_gsysStrncmpNoCase(only_level, level_name, RS_gsysStrlen(only_level)) != 0)
            continue;

        unsigned int light_count = 0;
        unsigned int group;

        for (group = 0; group < blinking_light_file->models[i]->count; group++)
            light_count += blinking_light_file->models[i]->groups[group]->light_count;

        // Everything is in one piece: the groups, then the bones of all lights, then their matrices.
        BlinkingLightModel *lights = (BlinkingLightModel *)RS_memAlloc(blinking_light_file->models[i]->count * sizeof(BlinkingLightPlaces)
            + sizeof(BlinkingLightGroups *) + light_count * sizeof(int) + light_count * sizeof(Matrix34 *), 0);
        int *bones = (int *)&lights->places[blinking_light_file->models[i]->count];
        Matrix34 **matrices = (Matrix34 **)&bones[light_count];
        unsigned int light = 0;

        for (group = 0; group < blinking_light_file->models[i]->count; group++) {
            lights->places[group].bones = &bones[light];
            lights->places[group].matrices = &matrices[light];
            light += blinking_light_file->models[i]->groups[group]->light_count;
        }

        lights->groups = blinking_light_file->models[i];
        for (group = 0; group < blinking_light_file->models[i]->count; group++) {
            for (light = 0; light < blinking_light_file->models[i]->groups[group]->light_count; light++) {
                NamedNode node;

                if (RS_modelFindNamedNode(&node, model->named_nodes, "locatormatrix",
                                          blinking_light_file->models[i]->groups[group]->locator_names[light])) {
                    lights->places[group].matrices[light] = RS_modelNodesGetMatrix(&model->nodes, node.index, &lights->places[group].bones[light]);
                } else {
                    RS_debugPrint("*** Blinkylights: Expected locator '%s' not found on package '%s'.\n",
                        blinking_light_file->models[i]->groups[group]->locator_names[light], model->name);
                    lights->places[group].bones[light] = -1;
                }
            }
        }
        return lights;
    }
    return 0;
}

// Adds the beams of a model's blinking lights to those of this frame. Nothing happens if it is more than 5000 away from every camera.
bool RS_blinkingLightsAddBeams(void *model_data, void *instance_data, ModelInstance *instance, Matrix34 matrix, int unk_r7, void *unk_r8)
{
    BlinkingLightModel *model = (BlinkingLightModel *)model_data;
    BlinkingLightLengths *lengths = (BlinkingLightLengths *)instance_data;

    if (lengths && !unk_r7 && (unsigned int)unk_r8 <= 1) {
        Vec3 position;

        position.RS_set(matrix[0][3], matrix[1][3], matrix[2][3]);
        if (RS_camerasGetNearestZoomedDistanceSquared(&position) <= 5000.0f * 5000.0f) {
            for (unsigned int i = 0; i < model->groups->count; i++) {
                BlinkingLightKind *kind = model->groups->groups[i]->kind;

                if (kind->beam_length != 0.0f && blinking_light_beam_count < max_blinking_light_beams) {
                    BlinkingLightBeam *beam = &blinking_light_beams[blinking_light_beam_count++];

                    __builtin_memcpy(beam->matrix, matrix, sizeof(Matrix34));
                    beam->model = model;
                    beam->bones = instance->node_matrices;
                    beam->length = kind->beam_length * lengths->lengths[i];
                    beam->width = kind->size * 0.18f;
                    beam->widening = kind->beam_widening;
                    beam->group = i;
                    beam->brightness = 255;
                }
            }
        }
    }
    return true;
}

// Adds the blinking lights of a model that are on now to those of this frame. Nothing happens if it is more than 5000 away from every camera.
void RS_blinkingLightsAddLights(void *model_data, void *instance_data, ModelInstance *instance, Matrix34 matrix, int unk_r7, void *unk_r8)
{
    BlinkingLightModel *model = (BlinkingLightModel *)model_data;
    BlinkingLightLengths *lengths = (BlinkingLightLengths *)instance_data;

    if (unk_r7 || (unsigned int)unk_r8 > 1)
        return;

    Vec3 position;

    position.RS_set(matrix[0][3], matrix[1][3], matrix[2][3]);
    if (RS_camerasGetNearestZoomedDistanceSquared(&position) > 5000.0f * 5000.0f)
        return;

    // So that the lights of two models of the same kind don't blink together.
    unsigned char model_phase = (unsigned int)instance >> 8 ^ (unsigned int)instance >> 11;

    for (unsigned int i = 0; i < model->groups->count; i++) {
        BlinkingLightKind *kind = model->groups->groups[i]->kind;
        int color = kind->color;

        if (blinking_light_counts[color] < current_game->max_blinking_lights) {
            float period = kind->fade_in_time + kind->on_time + kind->fade_out_time + kind->off_time;
            float phase = (float)model_phase * (1.0f / 256.0f);
            float time = RS_remainder(phase * period + blinking_light_seconds + kind->phase, period);
            unsigned char alpha;

            if (time < kind->fade_in_time) {
                alpha = (unsigned char)(time / kind->fade_in_time * 255.0f * kind->brightness);
            } else {
                time -= kind->fade_in_time;
                if (time < kind->on_time) {
                    alpha = (unsigned char)(kind->brightness * 255.0f);
                } else {
                    time -= kind->on_time;
                    if (time < kind->fade_out_time)
                        alpha = (unsigned char)((255.0f - time / kind->fade_out_time * 255.0f) * kind->brightness);
                    else
                        continue;
                }
            }

            // BUG: this should be lengths. But a model without lengths has no beams, so nothing goes wrong.
            if (lengths->lengths && kind->beam_length != 0.0f && lengths->lengths[i] == 0.0f)
                continue;

            unsigned int light = blinking_light_counts[color]++;

            __builtin_memcpy(blinking_lights[color][light].matrix, matrix, sizeof(Matrix34));
            blinking_lights[color][light].model = model;
            blinking_lights[color][light].bones = instance->node_matrices;
            blinking_lights[color][light].group = i;
            blinking_lights[color][light].alpha = alpha;
        }
    }
}

// Turns the offsets in the file of the blinking lights into addresses. Several groups can share their kind: that one is only done once.
void RS_blinkingLightsFixOffsets()
{
    for (unsigned int i = 0; i < blinking_light_file->count; i++) {
        blinking_light_file->models[i] = RS_offsetToAddress(blinking_light_file->models[i], blinking_light_file);
        blinking_light_file->models[i]->model_name = RS_offsetToAddress(blinking_light_file->models[i]->model_name, blinking_light_file);
        RS_FIX_OFFSET(blinking_light_file->models[i]->level_name, blinking_light_file);
        for (unsigned int group = 0; group < blinking_light_file->models[i]->count; group++) {
            blinking_light_file->models[i]->groups[group] = RS_offsetToAddress(blinking_light_file->models[i]->groups[group], blinking_light_file);
            if (!((int)blinking_light_file->models[i]->groups[group]->kind & 0xf0000000)) // not an address yet
                blinking_light_file->models[i]->groups[group]->kind = RS_offsetToAddress(blinking_light_file->models[i]->groups[group]->kind,
                    blinking_light_file);
            if (!((int)blinking_light_file->models[i]->groups[group]->kind->unk_30 & 0xf0000000))
                blinking_light_file->models[i]->groups[group]->kind->unk_30 = RS_offsetToAddress(blinking_light_file->models[i]->groups[group]->kind->unk_30, blinking_light_file);
            for (unsigned int light = 0; light < blinking_light_file->models[i]->groups[group]->light_count; light++)
                blinking_light_file->models[i]->groups[group]->locator_names[light]
                    = RS_offsetToAddress(blinking_light_file->models[i]->groups[group]->locator_names[light], blinking_light_file);
        }
    }
}

// Loads the textures of the blinking lights and the file with the lights of all models, and adds the lights to the drawing of models.
void RS_blinkingLightsLoad()
{
    unsigned int i;

    for (i = 0; i < BLINKING_LIGHT_COLOR_COUNT; i++) {
        TextureFile *file = RS_packagesFindFile(blinking_light_texture_names[i], 0);

        RS_textureInit(&blinking_light_textures[i], file, 1);
    }
    RS_textureInit(&blinking_light_beam_texture, RS_packagesFindFile("blgSpot", 0), 1);
    blinking_light_file = (BlinkingLightFile *)RS_packagesFindFile("blgInfo", 0);
    RS_blinkingLightsFixOffsets();
    for (i = 0; i < BLINKING_LIGHT_COLOR_COUNT; i++)
        blinking_light_counts[i] = 0;
    blinking_light_beam_count = 0;
    blinking_light_lengths = 0;
    blinking_light_extension = RS_modelExtensionAdd(RS_blinkingLightsCreateModelData, RS_blinkingLightsFreeModelData,
                                                    RS_blinkingLightsCreateInstanceData, RS_blinkingLightsFreeInstanceData, RS_blinkingLightsAddBeams, RS_blinkingLightsAddLights);
}

// Sets the graphics chip up for blinking lights: their texture, multiplied with a color register.
void RS_blinkingLightsSetupDraw()
{
    RS_setLaserStage(3);
    fn_7F63B978(0, 0, 0, 255);
    RS_setLaserBlending();
    RS_setLaserVertex(0, 0, 0);
    GXSetCurrentMtx(60);
}

// Sets the graphics chip up for the beams of blinking lights: their texture, multiplied with the color of each corner.
void RS_blinkingLightsSetupBeamDraw()
{
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 7, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 0, 0, 4);
    RS_setLaserBlending();
    GXSetChanMatColor(0, blinking_light_beam_color);
    fn_7F63965C(0, 1, 1, 0, 0, 2, 1);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 0, 0, 0);
    GXSetVtxAttrFmt(0, 13, 1, 3, 8);
    GXSetCurrentMtx(60);
    fn_7F63A210(&blinking_light_beam_texture, 0);
    GXSetClipMode(0);
}

inline void RS_getColumn(Vec3 *result, const Matrix34 matrix, int column)
{
    result->RS_set(matrix[0][column], matrix[1][column], matrix[2][column]);
}

inline void RS_getColumnBackwards(Vec3 *result, const Matrix34 matrix, int column)
{
    result->RS_set(-matrix[0][column], -matrix[1][column], -matrix[2][column]);
}

inline void RS_getPlaceAndAxis(Vec3 *place, Vec3 *axis, const Matrix34 matrix)
{
    place->RS_set(matrix[0][3], matrix[1][3], matrix[2][3]);
    axis->RS_set(matrix[0][2], matrix[1][2], matrix[2][2]);
}

inline void RS_writeColor(unsigned short color)
{
    GXWGFifo[0].as_u16 = color;
}

// Draws the blinking lights that were collected for this frame: first the lights, each a flat picture that hardly gets smaller
// further away, and then the beams, which are only seen from the side. A beam that points at the camera makes a glare instead.
void RS_blinkingLightsDraw()
{
    Matrix34 matrix;
    Matrix34 &view_matrix = current_view->camera->view_matrix[0];
    float pixel_size = 245760.0f / (current_view->viewport->RS_getWidth() * current_view->viewport->RS_getHeight());

    unsigned int color_index;
    unsigned int beam_index;

    RS_blinkingLightsSetupDraw();
    for (color_index = 0; color_index < BLINKING_LIGHT_COLOR_COUNT; color_index++) {
        if (!blinking_light_counts[color_index])
            continue;

        fn_7F63A210(&blinking_light_textures[color_index].texture, 0);

        BlinkingLight *light = blinking_lights[color_index];
        unsigned int count = blinking_light_counts[color_index];

        for (; count; count--, light++) {
            BlinkingLightGroup *group = light->model->groups->groups[light->group];
            int *bones = light->model->places[light->group].bones;
            Matrix34 **matrices = light->model->places[light->group].matrices;
            Matrix34 *bone_matrices = light->bones;
            Color color;

            PSMTXConcat(matrix, view_matrix, light->matrix);
            color.a = light->alpha;
            GXSetTevColor(1, color);

            for (unsigned int i = 0; i < group->light_count; i++) {
                Vec3 direction;
                Vec3 position;
                int bone = bones[i];

                if (bone == -1)
                    continue;

                Matrix34 *place = matrices[i];

                if (!place) {
                    if (bone) {
                        RS_getColumn(&position, bone_matrices[bone - 1], 3);
                        PSMTXMultVec(&position, matrix, &position);
                    } else {
                        RS_getColumn(&position, matrix, 3);
                    }
                } else {
                    RS_getColumn(&position, *place, 3);
                    if (bone)
                        fn_8003E710(&position, matrix, bone_matrices[bone - 1], &position);
                    else
                        PSMTXMultVec(&position, matrix, &position);
                }

                float distance = VecNormalize(&direction, &position);

                if (distance > 5000.0f)
                    continue;

                float direction_cosine = group->kind->direction_cosine;

                if (direction_cosine != -1.0f) {
                    Vec3 backwards;

                    if (bone) {
                        RS_getColumnBackwards(&backwards, bone_matrices[bone - 1], 2);
                        fn_8003E8E0(&backwards, matrix, &backwards);
                    } else {
                        backwards.RS_set(-matrix[0][2], -matrix[1][2], -matrix[2][2]);
                    }

                    float cosine = direction.RS_dot(backwards);
                    int alpha;

                    if (cosine >= direction_cosine)
                        alpha = (unsigned char)((float)light->alpha * RS_min((cosine - direction_cosine) * 5.0f, 1.0f));
                    else
                        alpha = 0;
                    if (alpha != color.a) {
                        color.a = alpha;
                        GXSetTevColor(1, color);
                    }
                }

                float scale = (RS_clamp((distance - 100.0f) * 0.001f, 0.0f, 4.0f) + 1.0f) * 0.5f;

                position.RS_setBehind(position, direction, group->kind->offset);

                float size = pixel_size * group->kind->size * scale;

                GXBegin(128, 0, 4);
                RS_writePosition(position.u.values[0], position.u.values[1] + size, position.u.values[2]);
                RS_writeTexCoord(0, 0);
                RS_writePosition(position.u.values[0] + size, position.u.values[1], position.u.values[2]);
                RS_writeTexCoord(1, 0);
                RS_writePosition(position.u.values[0], position.u.values[1] - size, position.u.values[2]);
                RS_writeTexCoord(1, 1);
                RS_writePosition(position.u.values[0] - size, position.u.values[1], position.u.values[2]);
                RS_writeTexCoord(0, 1);
            }
        }

        if (main_renderer->RS_isLastView())
            blinking_light_counts[color_index] = 0;
    }

    if (blinking_light_beam_count) {
        RS_blinkingLightsSetupBeamDraw();
        for (beam_index = 0; beam_index < blinking_light_beam_count; beam_index++) {
            BlinkingLightBeam *beam = &blinking_light_beams[beam_index];
            BlinkingLightGroup *group = beam->model->groups->groups[beam->group];
            int *bones = beam->model->places[beam->group].bones;
            Matrix34 **matrices = beam->model->places[beam->group].matrices;
            Matrix34 *bone_matrices = beam->bones;

            PSMTXConcat(matrix, view_matrix, beam->matrix);

            for (unsigned int i = 0; i < group->light_count; i++) {
                Vec3 direction;
                Vec3 position;
                Vec3 axis;
                Vec3 end;
                Vec3 side;
                Vec3 end_side;
                int bone = bones[i];

                if (bone == -1)
                    continue;

                Matrix34 *place = matrices[i];

                if (!place) {
                    if (bone) {
                        RS_getPlaceAndAxis(&position, &axis, bone_matrices[bone - 1]);
                        fn_8003E978(&position, &axis, matrix, &position, &axis);
                    } else {
                        RS_getColumn(&position, matrix, 3);
                        axis.RS_set(matrix[0][2], matrix[1][2], matrix[2][2]);
                    }
                } else {
                    RS_getPlaceAndAxis(&position, &axis, *place);
                    if (bone) {
                        fn_8003E710(&position, matrix, bone_matrices[bone - 1], &position);
                        fn_8003E8E0(&axis, bone_matrices[bone - 1], &axis);
                        fn_8003E8E0(&axis, matrix, &axis);
                    } else {
                        fn_8003E978(&position, &axis, matrix, &position, &axis);
                    }
                }

                float distance = VecNormalize(&direction, &position);

                fn_8003EEF8(&axis);

                float facing = -direction.RS_dot(axis);

                if (facing > 0.92f && distance < beam->length * 0.87f)
                    RS_screenFlashRequest(current_view_number, 0.25f);

                facing = 1.0f - RS_clamp((RS_abs(facing) - 0.9f) * 10.0f, 0.0f, 1.0f);

                if (facing == 0.0f)
                    continue;

                float brightness = (float)beam->brightness * facing * (1.0f / 255.0f);

                end.RS_setAlong(position, axis, beam->length);
                RS_vec3Cross(&side, &axis, &position);
                side.u.values[2] = 0.0f;
                fn_8003EEF8(&side);
                side.u.values[0] *= beam->width;
                end_side.u.values[0] = side.u.values[0] * (beam->length * beam->widening + 1.0f);
                side.u.values[1] *= beam->width;
                end_side.u.values[1] = side.u.values[1] * (beam->length * beam->widening + 1.0f);

                // A gray in 16 bits.
                unsigned short gray = (unsigned short)(brightness * 63.0f);
                unsigned short color = ((gray & 0x3e) << 10) | (gray << 5) | (gray >> 1);

                GXBegin(152, 0, 5);
                RS_writePosition(end.u.values[0] - end_side.u.values[0], end.u.values[1] - end_side.u.values[1], end.u.values[2]);
                RS_writeColor((unsigned short)0);
                RS_writePosition((short)4, (short)256);
                RS_writePosition(position.u.values[0] - side.u.values[0], position.u.values[1] - side.u.values[1],
                    position.u.values[2]);
                RS_writeColor(color);
                RS_writePosition((short)4, (short)0);
                RS_writePosition(end.u.values[0], end.u.values[1], end.u.values[2]);
                RS_writeColor((unsigned short)0);
                RS_writePosition((short)128, (short)256);
                RS_writePosition(position.u.values[0] + side.u.values[0], position.u.values[1] + side.u.values[1],
                    position.u.values[2]);
                RS_writeColor(color);
                RS_writePosition((short)252, (short)0);
                RS_writePosition(end.u.values[0] + end_side.u.values[0], end.u.values[1] + end_side.u.values[1], end.u.values[2]);
                RS_writeColor((unsigned short)0);
                RS_writePosition((short)252, (short)256);
            }
        }

        if (main_renderer->RS_isLastView())
            blinking_light_beam_count = 0;
    }
}

// Frees what the blinking lights keep for a model.
void RS_blinkingLightsFreeModelData(void *model_data)
{
    RS_memFree(model_data);
}

// Makes what the blinking lights keep for a model instance: how long its beams are. 0 if the model has no beams.
void *RS_blinkingLightsCreateInstanceData(void *model_data, ModelInstance *instance)
{
    BlinkingLightModel *model = (BlinkingLightModel *)model_data;

    for (unsigned int i = 0; i < model->groups->count; i++) {
        if (model->groups->groups[i]->kind->beam_length != 0.0f) {
            BlinkingLightLengths *lengths = (BlinkingLightLengths *)RS_memAlloc(model->groups->count * sizeof(float) + 16, 0);

            lengths->count = model->groups->count;
            lengths->instance = instance;
            for (unsigned int j = 0; j < lengths->count; j++)
                lengths->lengths[j] = 1.0f;
            lengths->next = blinking_light_lengths;
            lengths->previous = 0;
            if (blinking_light_lengths)
                blinking_light_lengths->previous = lengths;
            blinking_light_lengths = lengths;
            return lengths;
        }
    }
    return 0;
}

// Frees what the blinking lights keep for a model instance.
void RS_blinkingLightsFreeInstanceData(void *model_data, void *instance_data, ModelInstance *instance)
{
    BlinkingLightLengths *lengths = (BlinkingLightLengths *)instance_data;

    if (lengths) {
        if (!lengths->previous)
            blinking_light_lengths = lengths->next;
        else
            lengths->previous->next = lengths->next;
        if (lengths->next)
            lengths->next->previous = lengths->previous;
        RS_memFree(lengths);
    }
}

// Adds the blinking lights of one mini instance, if its model has some.
void RS_blinkingLightsAddMiniInstance(MiniInstance *instance, Matrix34 matrix)
{
    void *lights = instance->model->extensions[blinking_light_extension];

    // RS_blinkingLightsAddLights only uses the address of the instance, as a number, so that not all of them blink together.
    if (lights)
        RS_blinkingLightsAddLights(lights, 0, (ModelInstance *)instance, matrix, 0, 0);
}

// Makes room for the blinking lights of a frame when a level starts: half as many beams as lights of one color.
void RS_blinkingLightsInit()
{
    blinking_light_seconds = 0.0f;
    max_blinking_light_beams = current_game->max_blinking_lights / 2;
    for (unsigned int i = 0; i < BLINKING_LIGHT_COLOR_COUNT; i++) {
        blinking_lights[i] = (BlinkingLight *)RS_memAlloc(current_game->max_blinking_lights * sizeof(BlinkingLight), 0);
        blinking_light_counts[i] = 0;
    }
    blinking_light_beams = (BlinkingLightBeam *)RS_memAlloc(max_blinking_light_beams * sizeof(BlinkingLightBeam), 0);
    blinking_light_beam_count = 0;
}

// Frees the blinking lights when a level ends.
void RS_blinkingLightsFree()
{
    for (unsigned int i = 0; i < BLINKING_LIGHT_COLOR_COUNT; i++) {
        RS_memFree(blinking_lights[i]);
        blinking_light_counts[i] = 0;
    }
    RS_memFree(blinking_light_beams);
    blinking_light_beam_count = 0;
}

// Lets the time of the blinking lights go on.
void RS_blinkingLightsUpdate(float seconds)
{
    blinking_light_seconds += seconds;
}

// Sets how long the beams of one group of a model instance's blinking lights are; 0 switches them off, 1 is normal. Returns whether it
// has such a group.
int RS_blinkingLightsSetBeamLength(unsigned int model_instance, unsigned int group, float length)
{
    // An even number that isn't 0 is no model instance.
    if (model_instance && (model_instance & 1) == 0)
        return 0;

    ModelInstance *instance = RS_modelInstance(model_instance);

    if (!instance)
        return 0;
    for (BlinkingLightLengths *lengths = blinking_light_lengths; lengths; lengths = lengths->next) {
        if (instance == lengths->instance) {
            if (lengths->count <= group)
                return 0;
            lengths->lengths[group] = length;
            return 1;
        }
    }
    return 0;
}
