// The class OLEMAboneShadow.

class type_info;
#pragma implementation "OLEMAboneShadow"
#pragma implementation "OLEMAsimpleShadow"

#include "models/volumetric_shadow.h"
#include "objects/cloth.h"
#include "shading/shadow.h"

// Makes the four matrices of the shadow of a bone. The tube is thicker and longer farther away from a light that has a position.
void RS_boneShadowMakeMatrices(Matrix34 *results, const Vec3 *start, const Vec3 *end, const ShadowLight *light, Matrix34 matrix, float start_radius,
                               float end_radius, float length, float far_length, float near_length)
{
    float light_distance = 0.001f;
    Matrix34 turn;
    Vec3 direction; // to the light
    Vec3 near_start;
    Vec3 near_end;
    Vec3 far_start;
    Vec3 far_end;
    Vec3 axis;
    Vec3 side;
    Vec3 middle;
    Vec3 up;

    middle.RS_setScaledSum(*start, *end, 0.5f);
    if (light->kind == SHADOW_LIGHT_POSITION) {
        direction.RS_setDifference(light->vector, middle);
        light_distance = RS_vec3Normalize(&direction);
        if (light_distance < 0.001f)
            light_distance = 0.001f;
    } else {
        direction.RS_setNegative(light->vector);
    }

    axis.RS_setDifference(*end, *start);
    float near_size = RS_vec3Normalize(&axis);
    RS_vec3Cross(&side, &direction, &axis);
    if (RS_vec3Normalize(&side) > 0.0001f) {
        RS_vec3Cross(&up, &axis, &side);
        RS_mtxFromAxes(turn, &axis, &side, &up);
    } else { // the light comes along the bone
        side.RS_setPerpendicular(direction);
        RS_vec3Cross(&up, &side, &direction);
        RS_mtxFromAxes(turn, &up, &side, &direction);
    }

    float far_size;
    float far_start_radius;
    float far_end_radius;
    if (light->kind == SHADOW_LIGHT_DIRECTION) {
        far_size = near_size;
        far_start_radius = start_radius;
        far_end_radius = end_radius;
    } else {
        near_size = near_size / light_distance * (near_length + light_distance);

        // How much they grow with each unit of the distance from the light.
        float start_growth = start_radius / light_distance;
        float end_growth = end_radius / light_distance;
        float size_growth = near_size / light_distance;
        far_size = size_growth * (far_length + light_distance);
        far_start_radius = start_growth * (far_length + light_distance);
        far_end_radius = end_growth * (far_length + light_distance);
    }
    float near_half = near_size * 0.5f;
    float far_half = far_size * 0.5f;
    near_start.RS_setBehind(middle, direction, near_length);
    near_end.RS_setAlong(near_start, axis, near_half);
    near_start.RS_setBehind(near_start, axis, near_half);
    far_start.RS_setBehind(middle, direction, far_length);
    far_end.RS_setAlong(far_start, axis, far_half);
    far_start.RS_setBehind(far_start, axis, far_half);
    RS_mtxFromScaleFactors(results[0], start_radius, start_radius, 1.0f);
    PSMTXConcat(results[0], turn, results[0]);
    RS_mtxTranslate(results[0], &near_start);
    PSMTXConcat(results[0], matrix, results[0]);
    RS_mtxFromScaleFactors(results[1], end_radius, end_radius, 1.0f);
    PSMTXConcat(results[1], turn, results[1]);
    RS_mtxTranslate(results[1], &near_end);
    PSMTXConcat(results[1], matrix, results[1]);
    RS_mtxFromScaleFactors(results[2], far_start_radius, far_start_radius, 1.0f);
    PSMTXConcat(results[2], turn, results[2]);
    RS_mtxTranslate(results[2], &far_start);
    PSMTXConcat(results[2], matrix, results[2]);
    RS_mtxFromScaleFactors(results[3], far_end_radius, far_end_radius, 1.0f);
    PSMTXConcat(results[3], turn, results[3]);
    RS_mtxTranslate(results[3], &far_end);
    PSMTXConcat(results[3], matrix, results[3]);
}

// Makes the tube of the bones' shadows: a circle, and the commands that draw its two ends and its sides. Each end is half of a ball: one half of the circle
// belongs to the start of the bone and the other to its end.
void RS_boneShadowCreateTube(OLEMAboneShadow *shadow, unsigned int sides)
{
    shadow->circle = (short (*)[2])RS_memAlloc(sides * sizeof(*shadow->circle), 6);

    float step = 6.2831855f / sides;
    float angle = 0.0f;
    for (unsigned int i = 0; i < sides; i++) {
        float cosine;
        float sine = fn_8003DD68(&cosine, angle);

        angle += step;
        shadow->circle[i][0] = (short)(sine * -16384.0f);
        shadow->circle[i][1] = (short)(cosine * 16384.0f);
    }
    DCFlushRange(shadow->circle, sides * sizeof(*shadow->circle));

    shadow->commands_size = (2 * (3 + (sides + 2) * 3) + 3 + (sides + 3) * 6 + 31) & ~31;
    shadow->commands = RS_memAlloc(shadow->commands_size, 6);
    RS_memClear(shadow->commands, shadow->commands_size);

    u8 *command = (u8 *)shadow->commands;
    RS_WRITE_DRAWING(command, DISPLAY_LIST_TRIANGLE_FAN, sides + 2);
    for (unsigned int i = 0; i <= sides / 2; i++)
        RS_WRITE_CORNER(command, BONE_MATRIX_NEAR_START, i);
    for (unsigned int i = sides / 2; i <= sides; i++)
        RS_WRITE_CORNER(command, BONE_MATRIX_NEAR_END, i % sides);
    RS_WRITE_DRAWING(command, DISPLAY_LIST_TRIANGLE_FAN, sides + 2);
    for (unsigned int i = 0; i <= sides / 2; i++)
        RS_WRITE_CORNER(command, BONE_MATRIX_FAR_END, (sides - i) % sides);
    for (unsigned int i = sides / 2; i <= sides; i++)
        RS_WRITE_CORNER(command, BONE_MATRIX_FAR_START, sides - i);
    RS_WRITE_DRAWING(command, DISPLAY_LIST_TRIANGLE_STRIP, (sides + 3) * 2);
    for (unsigned int i = 0; i <= sides / 2; i++) {
        RS_WRITE_CORNER(command, BONE_MATRIX_NEAR_START, i);
        RS_WRITE_CORNER(command, BONE_MATRIX_FAR_START, i);
    }
    for (unsigned int i = sides / 2; i <= sides; i++) {
        RS_WRITE_CORNER(command, BONE_MATRIX_NEAR_END, i % sides);
        RS_WRITE_CORNER(command, BONE_MATRIX_FAR_END, i % sides);
    }
    RS_WRITE_CORNER(command, BONE_MATRIX_NEAR_START, 0);
    RS_WRITE_CORNER(command, BONE_MATRIX_FAR_START, 0);
    DCFlushRange(shadow->commands, shadow->commands_size);
}

// Adds an object's volumetric shadow to the list of the current view, unless the shadow is not visible or the list is full. Without a light of its own
// it gets that of the level. Both kinds of shadows do this in their RS_add.
bool OLEMAboneShadow::RS_add(const Sphere *sphere, Matrix34 *node_matrices, Matrix34 matrix, ShadowCaster *caster, const void *model_data)
{
    int view = current_view_number;

    if (counts[view] < capacity) {
        float near_length;
        float far_length;
        bool is_near_camera;

        if (current_game->frame != caster->frame) {
            caster->light.vector = *RS_shadowsGetLightDirection();
            caster->light.kind = SHADOW_LIGHT_DIRECTION;
        }
        if (!RS_volumetricShadowIsInView(this, sphere, matrix, caster)
            || !RS_volumetricShadowGetReach(this, matrix, sphere, caster, &near_length, &far_length, &is_near_camera))
            return 0;

        if (current_game->frame != caster->frame) {
            Matrix34 inverse;

            caster->frame = current_game->frame;
            RS_mtxInverseNoScale(inverse, matrix);
            caster->local_light.kind = caster->light.kind;
            switch (caster->light.kind) {
            case SHADOW_LIGHT_DIRECTION:
                fn_8003E8E0(&caster->local_light.vector, inverse, &caster->light.vector);
                break;
            case SHADOW_LIGHT_POSITION:
                PSMTXMultVec(&caster->local_light.vector, inverse, &caster->light.vector);
                break;
            }
        }

        PSMTXConcat(entries[view][counts[view]].view_matrix, current_view->camera->view_matrix[0], matrix);
        entries[view][counts[view]].node_matrices = node_matrices;
        entries[view][counts[view]].shadow = this;
        entries[view][counts[view]].caster = caster;
        entries[view][counts[view]].model_data = model_data;
        entries[view][counts[view]].near_length = near_length;
        entries[view][counts[view]].far_length = far_length;
        entries[view][counts[view]].frame = mesh_frame;
        entries[view][counts[view]++].flags = is_near_camera ? SHADOW_NEAR_CAMERA : 0;
    }
    return 1;
}

// Draws the shadow of a model with bones: a tube for each bone, which starts at its two ends and leads away from the light.
void OLEMAboneShadow::RS_draw(const void *model_data, ShadowCaster *caster, ShadowEntry *entry, int is_stencil)
{
    const BoneShadowModel *model = static_cast<const BoneShadowModel *>(model_data);

    for (unsigned int i = 0; i < model->count; i++) {
        for (unsigned int j = 0; j < model->chains[i].link_count; j++) {
            const ClothLink *bone = &model->chains[i].links[j];
            const ClothVertex *start_joint = &bone->a;
            const ClothVertex *end_joint = &bone->b;
            const Matrix34 &start_matrix = entry->node_matrices[start_joint->node - 1];
            const Matrix34 &end_matrix = entry->node_matrices[end_joint->node - 1];
            Matrix34 matrices[4];
            Vec3 start;
            Vec3 end;

            RS_getMatrixPosition(start, start_matrix);
            RS_getMatrixPosition(end, end_matrix);
            RS_boneShadowMakeMatrices(matrices, &start, &end, &caster->local_light, entry->view_matrix, start_joint->hold, end_joint->hold,
                                      caster->length, entry->far_length, entry->near_length);
            GXLoadPosMtxImm(matrices[0], BONE_MATRIX_NEAR_START);
            GXLoadPosMtxImm(matrices[1], BONE_MATRIX_NEAR_END);
            GXLoadPosMtxImm(matrices[2], BONE_MATRIX_FAR_START);
            GXLoadPosMtxImm(matrices[3], BONE_MATRIX_FAR_END);
            if (!is_stencil) {
                GXSetCullMode(2);
                GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, LOGIC_OLD);
                GXCallDisplayList(commands, commands_size);
                GXSetCullMode(1);
                GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_INVSRCALPHA, 0);
                GXCallDisplayList(commands, commands_size);
            } else {
                GXCallDisplayList(commands, commands_size);
            }
        }
    }
}

// Draws the sides of all shadows of bones in the current view, and forgets them. Returns whether there were any.
int OLEMAboneShadow::RS_drawAll(int is_hidden)
{
    int view = current_view_number;

    if (!is_hidden) {
        RS_volumetricShadowsSetupDraw(this);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_MATRIX_NUMBER, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_AS_INDEX_8);
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_AS_INDEX_8);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_S16, 14);
        GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA4, 0);
        fn_7F637410(ATTRIBUTE_POSITION, circle, 4);
        fn_7F637410(ATTRIBUTE_COLOR_0, circle, 2);
        for (unsigned int i = 0; i < counts[view]; i++)
            RS_volumetricShadowDraw(&entries[view][i], 0);

        int has_any = counts[view] != 0;
        counts[view] = 0;
        RS_volumetricShadowsEndDraw(this);
        return has_any;
    }
    counts[view] = 0;
    return 0;
}

void OLEMAboneShadow::RS_start() {}

void OLEMAboneShadow::RS_end() {}

// Makes what a model with bones needs to throw a volumetric shadow. 0 if its file has no bones for that.
void *RS_boneShadowCreateModel(Model *model)
{
    if (model->nodes.data->joint_connections[1].count == 0)
        return 0;

    BoneShadowModel *result = new BoneShadowModel;
    result->count = model->nodes.data->joint_connections[1].count;
    result->chains = model->nodes.data->joint_connections[1].items;
    return result;
}

// Frees what RS_boneShadowCreateModel has made for a model.
void RS_boneShadowFreeModel(void *model_data)
{
    BoneShadowModel *model = (BoneShadowModel *)model_data;

    if (model)
        delete model;
}

// Before a model instance is drawn: adds the volumetric shadow of its bones. Returns whether that worked, so an instance whose shadow is not in view is not drawn.
bool RS_boneShadowAddInstance(void *model_data, void *caster, ModelInstance *instance, Matrix34 matrix, int mode, void *user)
{
    if (model_data && !mode && !user)
        return bone_shadows.OLEMAboneShadow::RS_add(RS_modelInstanceGetSphere(matrix, instance, 0), instance->node_matrices, matrix,
                                                    (ShadowCaster *)caster, model_data);
    return true;
}

// Makes the tube for the bones, and tells the models about these shadows.
void RS_boneShadowInit(OLEMAboneShadow *shadow)
{
    RS_boneShadowCreateTube(shadow, 8);
    shadow->extension = RS_modelExtensionAdd(RS_boneShadowCreateModel, RS_boneShadowFreeModel, RS_volumetricShadowCreateCaster,
                                             RS_volumetricShadowFreeCaster, RS_boneShadowAddInstance, 0);
}
