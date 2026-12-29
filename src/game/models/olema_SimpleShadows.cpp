// The class OLEMAprimShadow.

class type_info;
#pragma implementation "OLEMAprimShadow"
#pragma implementation "OLEMAsimpleShadow"

#include "audio/level_audio.h"
#include "models/model.h"
#include "models/volumetric_shadow.h"
#include "shading/shadow.h"

// Adds an object's volumetric shadow to the list of the current view, unless the shadow is not visible or the list is full. Without a light of its own it gets that of
// the level.
bool OLEMAprimShadow::RS_add(const Sphere *sphere, Matrix34 *node_matrices, Matrix34 matrix, ShadowCaster *caster, const void *model_data)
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

// Draws the shadow of a model with boxes and balls: the edge of each as seen from the light, near it and moved away from it.
void OLEMAprimShadow::RS_draw(const void *model_data, ShadowCaster *caster, ShadowEntry *entry, int is_stencil)
{
    const PrimShadowModel *model = static_cast<const PrimShadowModel *>(model_data);

    for (unsigned int i = 0; i < model->count; i++) {
        ShadowPrim *prim = &model->prims[i];
        MatrixValue in_model;
        MatrixValue near_matrix;
        float (*local)[4];

        if (prim->node == 0) {
            PSMTXConcat(near_matrix.matrix, entry->view_matrix, prim->matrix);
            local = prim->matrix;
        } else {
            PSMTXConcat(in_model.matrix, entry->node_matrices[prim->node - 1], prim->matrix);
            PSMTXConcat(near_matrix.matrix, entry->view_matrix, in_model.matrix);
            local = in_model.matrix;
        }

        MatrixValue far_matrix;
        Vec3 direction; // of the light, as the camera sees it
        void *commands;
        unsigned int size;
        const Vec3 *corners;

        fn_8003E8E0(&direction, entry->view_matrix, &caster->local_light.vector);
        switch (prim->kind) {
        case SHADOW_PRIM_BOX: {
            Vec3 x_axis;
            Vec3 y_axis;
            Vec3 z_axis;
            const Vec3 &light = caster->local_light.vector;

            RS_mtxGetAxes(local, &x_axis, &y_axis, &z_axis);
            float x = x_axis.RS_dot(light);
            float y = y_axis.RS_dot(light);
            float z = z_axis.RS_dot(light);
            unsigned char first = x < 0.0f ? 4 * SHADOW_BOX_CORNERS : 0;
            first = y < 0.0f ? first | 2 * SHADOW_BOX_CORNERS : first;
            first = z < 0.0f ? first | SHADOW_BOX_CORNERS : first;
            commands = box_commands;
            size = box_commands_size;
            corners = &box_corners[first];
            break;
        }
        case SHADOW_PRIM_BALL: {
            float radius = prim->matrix[0][0];
            Vec3 x_axis;
            Vec3 y_axis;

            x_axis.RS_setPerpendicular(direction);
            RS_vec3Cross(&y_axis, &x_axis, &direction);
            near_matrix.matrix[0][0] = x_axis.u.values[0] * radius;
            near_matrix.matrix[1][0] = x_axis.u.values[1] * radius;
            near_matrix.matrix[2][0] = x_axis.u.values[2] * radius;
            near_matrix.matrix[0][1] = y_axis.u.values[0] * radius;
            near_matrix.matrix[1][1] = y_axis.u.values[1] * radius;
            near_matrix.matrix[2][1] = y_axis.u.values[2] * radius;
            near_matrix.matrix[0][2] = direction.u.values[0];
            near_matrix.matrix[1][2] = direction.u.values[1];
            near_matrix.matrix[2][2] = direction.u.values[2];
            commands = ball_commands;
            size = ball_commands_size;
            corners = ball_corners;
            break;
        }
        default:
            commands = 0;
            size = 0;
            corners = 0;
            break;
        }

        far_matrix = near_matrix;
        near_matrix.matrix[0][3] += direction.u.values[0] * entry->near_length;
        near_matrix.matrix[1][3] += direction.u.values[1] * entry->near_length;
        near_matrix.matrix[2][3] += direction.u.values[2] * entry->near_length;
        far_matrix.matrix[0][3] += direction.u.values[0] * entry->far_length;
        far_matrix.matrix[1][3] += direction.u.values[1] * entry->far_length;
        far_matrix.matrix[2][3] += direction.u.values[2] * entry->far_length;
        fn_7F637410(ATTRIBUTE_POSITION, corners, sizeof(Vec3));
        fn_7F637410(ATTRIBUTE_COLOR_0, corners, 2);
        GXLoadPosMtxImm(near_matrix.matrix, SHADOW_MATRIX_NEAR);
        GXLoadPosMtxImm(far_matrix.matrix, SHADOW_MATRIX_FAR);
        if (!is_stencil) {
            GXSetCullMode(2);
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, LOGIC_OLD);
            GXCallDisplayList(commands, size);
            GXSetCullMode(1);
            GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_INVSRCALPHA, 0);
            GXCallDisplayList(commands, size);
        } else {
            GXCallDisplayList(commands, size);
        }
    }
}

// Draws the sides of all shadows of boxes and balls in the current view, and forgets them. Returns whether there were any.
int OLEMAprimShadow::RS_drawAll(int is_hidden)
{
    int view = current_view_number;

    if (!is_hidden) {
        RS_volumetricShadowsSetupDraw(this);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_MATRIX_NUMBER, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_AS_INDEX_8);
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_AS_INDEX_8);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA4, 0);
        for (unsigned int i = 0; i < counts[view]; i++)
            RS_volumetricShadowDraw(&entries[view][i], 0);

        int has_any = counts[view] != 0;
        counts[view] = 0;
        if (view == RS_viewGetCount() - 1)
            caster_count = 0;
        RS_volumetricShadowsEndDraw(this);
        return has_any;
    }
    counts[view] = 0;
    if (view == RS_viewGetCount() - 1)
        caster_count = 0;
    return 0;
}

// Makes the shadow's shapes from those of a node, and of all nodes below it. model_node: what they move with.
void RS_primShadowCollectNode(const ModelShapeNode *node, ShadowPrim **next, unsigned short model_node)
{
    const ModelVolume *volume = node->volumes.volumes;
    unsigned int i;

    for (i = 0; i < node->volumes.count; i++) {
        switch (volume->type) {
        case VOLUME_BOX: {
            Matrix34 axes;

            RS_mtxFromAxes(axes, &volume->box.axes[0], &volume->box.axes[1], &volume->box.axes[2]);
            RS_mtxFromScaleXyz((*next)->matrix, &volume->box.half_size);
            PSMTXConcat((*next)->matrix, axes, (*next)->matrix);
            RS_mtxTranslate((*next)->matrix, &volume->box.center);
            (*next)->node = model_node;
            (*next)->kind = SHADOW_PRIM_BOX;
            (*next)++;
            volume = volume->RS_getAfterBox();
            break;
        }
        case VOLUME_SPHERE:
            RS_mtxFromScale((*next)->matrix, volume->sphere.radius);
            RS_mtxTranslate((*next)->matrix, &volume->sphere.center);
            (*next)->node = model_node;
            (*next)->kind = SHADOW_PRIM_BALL;
            (*next)++;
            volume = volume->RS_getAfterSphere();
            break;
        }
    }
    for (i = 0; i < 8; i++) {
        if (node->children[i])
            RS_primShadowCollectNode(node->children[i], next, model_node);
    }
}

// Makes what a model needs to throw a volumetric shadow from the shapes that its file has for that. 0 if it has none.
void *RS_collectPrims(Model *model)
{
    NamedNode node;

    if (!model->shapes || !RS_modelFindNamedNode(&node, model->named_nodes, "collsubset", "shadowcaster"))
        return 0;

    const ModelShape *shape = model->shapes->shapes[node.index];
    unsigned int count = 0;
    for (unsigned int i = 0; i < shape->part_count; i++)
        RS_countShadowPrims(&shape->parts[i].tree->root, &count);
    if (count == 0)
        return 0;

    ShadowPrim *prims = new ShadowPrim[count];
    ShadowPrim *next = prims;
    for (unsigned int i = 0; i < shape->part_count; i++)
        RS_primShadowCollectNode(&shape->parts[i].tree->root, &next, shape->parts[i].node);

    PrimShadowModel *result = new PrimShadowModel;
    result->prims = prims;
    result->count = count;
    return result;
}

// Makes the box of the shadows: the six corners that are at its edge as seen from the light, both near it and moved away from it, with one more corner in
// the middle. A light from another side sees other corners.
void RS_primShadowCreateBox(OLEMAprimShadow *shadow)
{
    static const Vec3 corners[SHADOW_BOX_CORNERS] = {
        {{values: {-1.0f, -1.0f, -1.0f}}}, {{values: {-1.0f, -1.0f, 1.0f}}}, {{values: {-1.0f, 1.0f, -1.0f}}}, {{values: {-1.0f, 1.0f, 1.0f}}},
        {{values: {1.0f, -1.0f, -1.0f}}}, {{values: {1.0f, -1.0f, 1.0f}}}, {{values: {1.0f, 1.0f, -1.0f}}}, {{values: {1.0f, 1.0f, 1.0f}}}
    };
    static const unsigned char order[8][SHADOW_BOX_CORNERS] = { // for each way that the light can come from
        {5, 4, 6, 2, 3, 1, 0, 7}, {7, 5, 4, 0, 2, 3, 1, 6}, {4, 6, 7, 3, 1, 0, 2, 5}, {0, 2, 6, 7, 5, 1, 3, 4},
        {2, 0, 1, 5, 7, 6, 4, 3}, {4, 0, 1, 3, 7, 6, 5, 2}, {5, 7, 3, 2, 0, 4, 6, 1}, {1, 3, 2, 6, 4, 5, 7, 0}
    };

    shadow->box_commands_size = (2 * (3 + 8 * 3) + 3 + 14 * 3 + 31) & ~31;
    shadow->box_commands = RS_memAlloc(shadow->box_commands_size, 6);
    RS_memClear(shadow->box_commands, shadow->box_commands_size);

    u8 *command = (u8 *)shadow->box_commands;
    RS_WRITE_DRAWING(command, DISPLAY_LIST_TRIANGLE_FAN, 8);
    RS_WRITE_CORNER(command, SHADOW_MATRIX_NEAR, 6);
    for (unsigned int i = 0; i <= 6; i++)
        RS_WRITE_CORNER(command, SHADOW_MATRIX_NEAR, (6 - i) % 6);
    RS_WRITE_DRAWING(command, DISPLAY_LIST_TRIANGLE_FAN, 8);
    RS_WRITE_CORNER(command, SHADOW_MATRIX_FAR, 6);
    for (unsigned int i = 0; i <= 6; i++)
        RS_WRITE_CORNER(command, SHADOW_MATRIX_FAR, i % 6);
    RS_WRITE_DRAWING(command, DISPLAY_LIST_TRIANGLE_STRIP, 14);
    for (unsigned int i = 0; i <= 6; i++) {
        RS_WRITE_CORNER(command, SHADOW_MATRIX_FAR, i % 6);
        RS_WRITE_CORNER(command, SHADOW_MATRIX_NEAR, i % 6);
    }
    DCFlushRange(shadow->box_commands, shadow->box_commands_size);

    Vec3 *corner = shadow->box_corners = (Vec3 *)RS_memAlloc(8 * SHADOW_BOX_CORNERS * sizeof(Vec3), 6);
    for (unsigned int i = 0; i < 8; i++) {
        for (unsigned int j = 0; j < SHADOW_BOX_CORNERS; j++)
            *corner++ = corners[order[i][j]];
    }
    DCFlushRange(shadow->box_corners, 8 * SHADOW_BOX_CORNERS * sizeof(Vec3));
}

// Makes the ball of the shadows: as seen from the light it is a circle, both near it and moved away from it.
void RS_primShadowCreateBall(OLEMAprimShadow *shadow)
{

    shadow->ball_commands_size = (2 * (3 + SHADOW_BALL_CORNERS * 3) + 3 + 2 * (SHADOW_BALL_CORNERS + 1) * 3 + 31) & ~31;
    shadow->ball_commands = RS_memAlloc(shadow->ball_commands_size, 6);
    RS_memClear(shadow->ball_commands, shadow->ball_commands_size);

    u8 *command = (u8 *)shadow->ball_commands;
    RS_WRITE_DRAWING(command, DISPLAY_LIST_TRIANGLE_FAN, SHADOW_BALL_CORNERS);
    for (unsigned int i = 0; i < SHADOW_BALL_CORNERS; i++)
        RS_WRITE_CORNER(command, SHADOW_MATRIX_NEAR, SHADOW_BALL_CORNERS - 1 - i);
    RS_WRITE_DRAWING(command, DISPLAY_LIST_TRIANGLE_FAN, SHADOW_BALL_CORNERS);
    for (unsigned int i = 0; i < SHADOW_BALL_CORNERS; i++)
        RS_WRITE_CORNER(command, SHADOW_MATRIX_FAR, i);
    RS_WRITE_DRAWING(command, DISPLAY_LIST_TRIANGLE_STRIP, 2 * (SHADOW_BALL_CORNERS + 1));
    for (unsigned int i = 0; i <= SHADOW_BALL_CORNERS; i++) {
        RS_WRITE_CORNER(command, SHADOW_MATRIX_FAR, i % SHADOW_BALL_CORNERS);
        RS_WRITE_CORNER(command, SHADOW_MATRIX_NEAR, i % SHADOW_BALL_CORNERS);
    }
    DCFlushRange(shadow->ball_commands, shadow->ball_commands_size);

    Vec3 *corner = shadow->ball_corners = (Vec3 *)RS_memAlloc(SHADOW_BALL_CORNERS * sizeof(Vec3), 6);
    for (unsigned int i = 0; i < SHADOW_BALL_CORNERS; i++) {
        corner->u.values[0] = fn_8003DD68(&corner->u.values[1], i * 0.5235988f);
        corner->u.values[2] = 0.0f;
        corner++;
    }
    DCFlushRange(shadow->ball_corners, SHADOW_BALL_CORNERS * sizeof(Vec3));
}

// Counts the shapes of a node, and of all nodes below it.
void RS_primShadowCountNode(const ModelShapeNode *node, unsigned int *count)
{
    RS_countShadowPrims(node, count);
}

// Frees what RS_collectPrims has made for a model.
void RS_primShadowFreeModel(void *model_data)
{
    PrimShadowModel *model = (PrimShadowModel *)model_data;

    if (model) {
        delete[] model->prims;
        delete model;
    }
}

// Adds the volumetric shadow of a mini instance to the current view. Its light is that of the level.
void RS_primShadowAddMini(OLEMAprimShadow *shadow, MiniInstance *instance, Matrix34 matrix, float length)
{
    void *model_data = instance->model->extensions[shadow->extension];

    if (model_data && shadow->caster_count < shadow->caster_capacity) {
        Sphere sphere;

        RS_modelInstanceGetLocalSphere((int)instance, &sphere);
        PSMTXMultVec(&sphere.center, matrix, &sphere.center);

        ShadowCaster *caster = &shadow->casters[shadow->caster_count++];
        caster->frame = ~current_game->frame; // any but this one
        caster->light.kind = SHADOW_LIGHT_DIRECTION;
        caster->length = length;
        prim_shadows.OLEMAprimShadow::RS_add(&sphere, 0, matrix, caster, model_data);
    }
}

// Before a model instance is drawn: adds its volumetric shadow of boxes and balls. Returns whether that worked, so an instance whose shadow is not in view is not drawn.
bool RS_primShadowAddInstance(void *model_data, void *caster, ModelInstance *instance, Matrix34 matrix, int mode, void *user)
{
    if (model_data && !mode && !user)
        return prim_shadows.OLEMAprimShadow::RS_add(RS_modelInstanceGetSphere(matrix, instance, 0), instance->node_matrices, matrix,
                                                    (ShadowCaster *)caster, model_data);
    return true;
}

// Makes the box and the ball, and tells the models about these shadows.
void RS_primShadowInit(OLEMAprimShadow *shadow)
{
    shadow->extension = RS_modelExtensionAdd(RS_collectPrims, RS_primShadowFreeModel, RS_volumetricShadowCreateCaster, RS_volumetricShadowFreeCaster,
                                             RS_primShadowAddInstance, 0);
    RS_primShadowCreateBox(shadow);
    RS_primShadowCreateBall(shadow);
}

// Makes the casters for the mini instances of a level.
void OLEMAprimShadow::RS_start()
{
    caster_capacity = RS_getGame()->max_mini_shadow_casters;
    caster_count = 0;
    casters = new ShadowCaster[caster_capacity];
}

// Frees the casters after a level.
void OLEMAprimShadow::RS_end()
{
    delete[] casters;
}

// Finds a named node of a model by its group and its name. Returns whether it exists.
int RS_modelFindNamedNode(NamedNode *result, NamedNodes *nodes, const char *wanted_group, const char *wanted_name)
{
    for (unsigned int i = 0; i < nodes->group_count; i++) {
        NamedNodeGroup *group = nodes->RS_getGroup(nodes->group_offsets[i]);

        if (fn_8003D4C8(group->name, wanted_group) == 0) {
            const char *next = nodes->RS_getNodes(group);

            for (unsigned int j = 0; j < group->count; j++) {
                const NamedNodeEntry *entry = (const NamedNodeEntry *)next;
                const char *name = entry->name;
                const char *wanted = wanted_name;

                while (*name && *wanted == *name) {
                    name++;
                    wanted++;
                }
                if (!*name && !*wanted) {
                    result->unk_0 = entry->unk_0;
                    result->index = entry->index;
                    return 1;
                }
                while (*name)
                    name++;
                next = name + 1;
            }
            return 0;
        }
    }
    return 0;
}

// Starts a search for the named nodes of a model, in one group or (0) in all of them. Returns whether there is one.
int RS_modelStartNodeSearch(NamedNodeSearch *search, NamedNodes *nodes, const char *wanted_group)
{
    search->nodes = nodes;
    search->group = 0;
    search->wanted_group = wanted_group;

    NamedNodeGroup *group = nodes->RS_getGroup(nodes->group_offsets[0]);

    if (wanted_group) {
        for (; search->group < nodes->group_count; search->group++) {
            group = search->nodes->RS_getGroup(nodes->group_offsets[search->group]);
            if (fn_8003D4C8(group->name, search->wanted_group) == 0)
                break;
        }
        if (nodes->group_count == search->group)
            return 0;
    }

    search->next = search->nodes->RS_getNodes(group);
    search->next_in_group = 0;
    return RS_modelNextNamedNode(search);
}
