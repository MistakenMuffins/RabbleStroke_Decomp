#include "effects/marks.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "landscape/landscape.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/layered_fog.h"
#include "shading/tev.h"
#include "weapons/laser.h"

extern "C" {

// Makes room for so many marks at the start of a level, and gets the material for each kind ready.
void RS_fxMarksInit(int count)
{
    Marks *marks = (Marks *)RS_memAlloc(sizeof(Marks) + (count - 1) * sizeof(Mark), 256);
    marks->count = count;
    level_marks = marks;
    RS_marksRemoveAll();

    for (unsigned int i = 0; i < MARK_KIND_COUNT; i++)
        RS_textureInitFromFile(&marks->textures[i], 0, RS_packagesFindFile(mark_texture_names[i], 0), 0, 0, 0.0f);

    Material *material;

    material = &marks->material_0;
    material->kind = 40;
    material->flags = 0x10008;
    material->bump_scale = 1.5f;
    RS_materialAddTexture(material, 0, 0, &marks->textures[0]);

    material = &marks->material_1;
    material->kind = 2;
    material->flags = 0x10008;
    RS_materialAddTexture(material, 0, 0, &marks->textures[1]);

    material = &marks->material_2;
    material->kind = 40;
    material->flags = 0x10008;
    material->bump_scale = 1.5f;
    RS_materialAddTexture(material, 0, 0, &marks->textures[2]);

    material = &marks->material_3;
    material->kind = 40;
    material->flags = 0x10008;
    material->bump_scale = 1.5f;
    RS_materialAddTexture(material, 0, 0, &marks->textures[3]);

    material = &marks->material_4;
    material->kind = 40;
    material->flags = 0x10008;
    material->bump_scale = 1.5f;
    RS_materialAddTexture(material, 0, 0, &marks->textures[4]);

    material = &marks->material_5;
    material->kind = 41;
    material->flags = 0x10008;
    RS_materialAddTexture(material, 0, 0, &marks->textures[5]);
}

// Lets the marks grow older and takes away those whose time is over. A mark that does not fade out stays as long as
// a view shows it.
void RS_marksUpdate(float seconds)
{
    unsigned int kind;
    Marks *marks = level_marks;

    for (kind = 0; kind < MARK_KIND_COUNT; kind++) {
        while (marks->first[kind] && marks->first[kind]->time_left <= 0.0f) {
            Mark *mark = marks->first[kind];

            marks->first[kind] = mark->next;
            mark->next = marks->free;
            marks->free = mark;
            if (!marks->first[kind])
                marks->last[kind] = 0;
        }
    }

    for (kind = 0; kind < MARK_KIND_COUNT; kind++) {
        for (Mark *mark = marks->first[kind]; mark; mark = mark->next) {
            if (!mark->visible_views || (mark->flags & MARK_FADES_OUT)) {
                mark->time_left -= seconds;
                if (mark->time_left < 0.0f)
                    mark->time_left = 0.0f;
            }
            if (mark->flags & MARK_FADES_IN)
                mark->age += seconds;
        }
    }
}

// Makes a mark: puts it at the end of the list for its kind and works out its corners.
void RS_markAdd(int kind, unsigned char flags, const Transform *place, float width, float height, float duration,
                 const Color *color, const Color *colors, unsigned char color_count)
{
    Marks *marks = level_marks;

    if (mark_is_on_landscape[kind] && (!current_landscape || !current_landscape->visible_views))
        return;

    if (kind == 0) {
        unsigned int i = 0;
        bool is_visible = false;
        float nearest = 1e9f;

        for (; i < RS_viewGetCount(); i++) {
            ViewCamera *camera = RS_viewGet(i)->camera;
            float distance = RS_vec3Distance(&place->position, &camera->position);

            if (distance < nearest)
                nearest = distance;
            if (RS_sphereInView(&place->position, width + height, &camera->planes))
                is_visible = true;
        }
        if (nearest > current_game->far_distance * 0.125f || !is_visible)
            return;
    }

    Mark *mark = RS_marksTakeFree(marks);

    if (marks->last[kind])
        marks->last[kind]->next = mark;
    marks->last[kind] = mark;
    if (!marks->first[kind])
        marks->first[kind] = mark;

    mark->time_left = mark->duration = duration;
    mark->color = color ? *color : render_state->white;
    mark->age = 0.0f;
    mark->flags = flags;
    mark->color_count = color_count;
    mark->colors = colors;
    mark->width = width;
    mark->height = height;

    Vec3 corners[4];

    corners[0].RS_setAlong(place->position, place->rotation[2], width);
    corners[0].RS_addScaled(place->rotation[0], height);
    corners[1].RS_setAlong(corners[0], place->rotation[0], height * -2.0f);
    corners[2].RS_setAlong(corners[1], place->rotation[2], width * -2.0f);
    corners[3].RS_setAlong(corners[0], place->rotation[2], width * -2.0f);

    mark->normal[0] = (signed char)(place->rotation[1].u.values[0] * 127.0f);
    mark->normal[1] = (signed char)(place->rotation[1].u.values[1] * 127.0f);
    mark->normal[2] = (signed char)(place->rotation[1].u.values[2] * 127.0f);

    if (mark_is_on_landscape[kind]) {
        mark->ground.position = place->position;
        RS_landscapeAreaSetFromCorners(&mark->ground.area, corners);
        RS_landscapeAreaGetHeights(&mark->ground.middle_height, &mark->ground.half_height, &mark->ground.area);
    } else {
        mark->corners[0] = corners[0];
        mark->corners[1] = corners[1];
        mark->corners[2] = corners[2];
        mark->corners[3] = corners[3];
    }
}

// Draws all marks for the current view, except those on the landscape if it is not in view.
void RS_marksDraw()
{
    unsigned char view_bit = 1 << current_view_number;
    ViewCamera *camera = current_view->camera;
    Marks *marks = level_marks;
    Viewport *viewport = current_view->viewport;
    int is_ready = 0;
    int fog = RS_layeredFogObjectMask(0, 0.0f, 1e37f);
    const Vec3 *position = &camera->position;
    const Vec3 *forward = &camera->forward[1];

    for (int kind = 0; kind < MARK_KIND_COUNT; kind++) {
        Mark *mark = marks->first[kind];

        if (!mark)
            continue;

        int is_on_landscape = mark_is_on_landscape[kind] != 0;

        if (is_on_landscape && (!current_landscape || !current_landscape->visible_views))
            continue;
        if (!is_ready) {
            RS_marksSetupDraw(camera);
            is_ready = 1;
        }
        RS_marksDrawKind(kind, mark, viewport, position, forward, view_bit, is_on_landscape, fog);
    }
    RS_viewportSetDepthOffset(viewport, 0.0f);
}

inline Material *RS_marksGetMaterial(Marks *marks, int kind)
{
    switch (kind) {
    case 1:
        return &marks->material_1;
    case 4:
        return &marks->material_4;
    case 3:
        return &marks->material_3;
    case 2:
        return &marks->material_2;
    case 0:
        return &marks->material_0;
    default:
        return &marks->material_5;
    }
}

// Draws all marks of a kind for one view.
void RS_marksDrawKind(int kind, Mark *mark, Viewport *viewport, const Vec3 *camera_position, const Vec3 *camera_direction,
                 unsigned char view_bit, int is_on_landscape, int fog)
{
    Marks *marks = level_marks;
    bool is_set_up = false;
    int unk_1c = 0;

    for (; mark; mark = mark->next) {
        Vec3 to_mark;
        bool is_visible = false;

        to_mark.RS_setDifference(mark->corners[0], *camera_position);
        float distance = to_mark.RS_lengthSquared();
        float in_front = camera_direction->RS_dot(to_mark);

        if ((in_front > 0.0f || distance <= 2000.0f) && distance <= mark_squared_view_distances[kind])
            is_visible = true;

        if (is_visible)
            mark->visible_views |= view_bit;
        else
            mark->visible_views &= ~view_bit;

        if (!is_visible)
            continue;

        if (!is_set_up) {
            RS_materialSetupDraw(RS_marksGetMaterial(marks, kind), &render_state->white, 0, 0, 0, 0, 0.0f, fog);
            if (is_on_landscape) {
                RS_landscapeSetupDraw(LANDSCAPE_DRAW_MARKS);
                RS_viewportSetDepthOffset(viewport, 0.0f);
                RS_gfxSetDepth(PASSES_IF_EQUAL, 0);
            } else if (kind == 1) {
                RS_viewportSetDepthOffset(viewport, 3.0f);
            } else {
                RS_viewportSetDepthOffset(viewport, 60.0f);
            }
            is_set_up = true;
        }

        float opacity;

        if (mark->flags & MARK_FADES_OUT)
            opacity = RS_clamp(mark->time_left, 0.0f, 1.0f);
        else
            opacity = 1.0f;
        if (mark->flags & MARK_FADES_IN)
            opacity *= RS_min(mark->age, 1.0f);

        Color color;

        if (mark->colors)
            RS_colorLerpList(&color, mark->colors, mark->color_count, (mark->duration - mark->time_left) / mark->duration);
        else
            color = mark->color;
        color.a = (u8)(color.a * opacity);
        RS_constantColorSet(0, &color);

        if (is_on_landscape)
            RS_markDrawOnLandscape(mark, &unk_1c);
        else
            RS_markDrawFlat(mark->corners, mark->normal[0], mark->normal[1], mark->normal[2]);
    }
}

// Prepares the graphics chip for drawing marks. Marks have one normal each, but nothing for the other two directions that a bump map needs; so it draws a
// triangle without a size first that has them: the chip goes on using the last ones that it got.
void RS_marksSetupDraw(ViewCamera *camera)
{
    RS_materialPrepareDraw(0);
    RS_lightsUseGlobal();
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 10, 0, 1, 7);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(camera->view_matrix[0], 0);
    GXSetVtxAttrFmt(1, 9, 1, 3, 0);
    GXSetVtxAttrFmt(1, 25, 1, 1, 7);

    MatrixValue normals = *(const MatrixValue *)camera->view_matrix[0];

    fn_8003ED14(normals.matrix, 0.01f);
    GXLoadNrmMtxImm(normals.matrix, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(25, 1);
    RS_gfxSetCullMode(3);
    GXBegin(0x90, 1, 3);
    RS_writePosition((short)0, (short)0, (short)0);
    RS_writeNormal(0, 127, 0);
    RS_writeNormal(127, 0, 0);
    RS_writeNormal(0, 0, 127);
    RS_writePosition((short)0, (short)10, (short)0);
    RS_writeNormal(0, 127, 0);
    RS_writeNormal(127, 0, 0);
    RS_writeNormal(0, 0, 127);
    RS_writePosition((short)10, (short)10, (short)0);
    RS_writeNormal(0, 127, 0);
    RS_writeNormal(127, 0, 0);
    RS_writeNormal(0, 0, 127);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(10, 1);
    GXSetVtxDesc(13, 1);
}

// Draws a mark that is a flat rectangle.
void RS_markDrawFlat(const Vec3 *corners, signed char normal_x, signed char normal_y, signed char normal_z)
{
    GXBegin(DISPLAY_LIST_QUADS, 0, 4);
    RS_writePosition(corners[0].u.values[0], corners[0].u.values[1], corners[0].u.values[2]);
    RS_writeNormal(normal_x, normal_y, normal_z);
    RS_writeTexCoord(0, 0);
    RS_writePosition(corners[1].u.values[0], corners[1].u.values[1], corners[1].u.values[2]);
    RS_writeNormal(normal_x, normal_y, normal_z);
    RS_writeTexCoord(1, 0);
    RS_writePosition(corners[2].u.values[0], corners[2].u.values[1], corners[2].u.values[2]);
    RS_writeNormal(normal_x, normal_y, normal_z);
    RS_writeTexCoord(1, 1);
    RS_writePosition(corners[3].u.values[0], corners[3].u.values[1], corners[3].u.values[2]);
    RS_writeNormal(normal_x, normal_y, normal_z);
    RS_writeTexCoord(0, 1);
}

// Frees the marks at the end of a level.
void RS_fxMarksFree()
{
    RS_memFree(level_marks);
    level_marks = 0;
}

}

// Takes away all marks.
void RS_marksRemoveAll()
{
    Marks *marks = level_marks;

    for (unsigned int i = 0; i < marks->count; i++)
        marks->marks[i].next = i == marks->count - 1 ? 0 : &marks->marks[i + 1];
    marks->free = marks->marks;

    for (int kind = 0; kind < MARK_KIND_COUNT; kind++) {
        marks->first[kind] = marks->last[kind] = 0;
    }
}

// Takes a mark that is free. If there is none it takes the oldest one of the first kind that has any.
Mark *RS_marksTakeFree(Marks *marks)
{
    Mark *mark = 0;

    if (marks->free) {
        mark = marks->free;
        marks->free = mark->next;
    } else {
        for (int kind = 0; kind < MARK_KIND_COUNT; kind++) {
            mark = marks->first[kind];
            if (mark) {
                marks->first[kind] = mark->next;
                if (!marks->first[kind])
                    marks->last[kind] = 0;
                break;
            }
        }
    }
    mark->next = 0;
    return mark;
}

// Draws a mark that lies on the landscape: the squares of the ground around it, with the picture of the mark laid over them.
void RS_markDrawOnLandscape(Mark *mark, int *has_matrices)
{
    RS_groundPictureLoadMatrix(&mark->ground.position, &mark->width);
    RS_landscapeDrawArea(&mark->ground.area, has_matrices, LANDSCAPE_TWO_INDICES | 4);
}
