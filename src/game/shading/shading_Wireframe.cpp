#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "main/saved_game.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/wireframe.h"
#include "graphics_numbers.h"

extern "C" {

// Draws the edges of a node's polygons as lines, or only counts how many bytes of commands that makes.
int RS_wireframeDrawPolygons(const ModelPolygons *polygons, const Vec3 *points, int counts_only)
{
    int size = 0;
    u8 texture_end = 0; // it changes from corner to corner, so that each line has the whole texture
    const ModelPolygon *polygon = polygons->polygons;
    unsigned int first_point = 0;

    for (int i = 0; i < (int)polygons->count; i++) {
        if (!counts_only) {
            GXBegin(PRIMITIVE_LINE_STRIP, 0, polygon->point_count + 1); // connected lines
            for (int corner = 0; corner < polygon->point_count; corner++) {
                unsigned int point;

                if (polygon->vertex_format == 1)
                    point = polygon->points[corner * 2];
                else
                    point = polygon->points[corner]; // BUG: this reads one index per corner, but formats 2 and 3 store several, as well
                if (corner == 0)
                    first_point = point;
                RS_writePosition(points[point].u.values[0], points[point].u.values[1], points[point].u.values[2]);
                RS_writeTexCoord(0, texture_end);
                texture_end ^= 1;
            }
            RS_writePosition(points[first_point].u.values[0], points[first_point].u.values[1], points[first_point].u.values[2]);
            RS_writeTexCoord(0, texture_end);
        } else {
            size += 3 + (polygon->point_count + 1) * (sizeof(Vec3) + 2); // 3 bytes from GXBegin, and a place and a texture coordinate for each point
        }
        polygon = polygon->RS_getNext(polygon->RS_getStride());
    }
    return size;
}

// Makes the material and the texture that wireframes are drawn with.
void RS_wireframesInit()
{
    WireframeLook *look = (WireframeLook *)RS_memAlloc(sizeof(WireframeLook), 256);
    Material *material = &look->material;

    material->kind = MATERIAL_KIND_TEXTURE;
    material->flags = MATERIAL_UNLIT | MATERIAL_NEVER_GLOWS | MATERIAL_UNK_40010000;
    material->color.r = 255;
    material->color.g = 255;
    material->color.b = 255;
    material->color.a = 255;
    RS_textureInitFromFile(&look->texture, 0, RS_textureGetBuiltIn(1), 0, 1, 0.0f);
    RS_materialAddTexture(material, MATERIAL_USE_COLOR, 0, &look->texture);
    wireframe_look = look;
}

// Makes the commands that draw a model's first shape as lines.
ModelDisplayList *RS_wireframeCreate(ModelShapes *shapes, Model *model)
{
    ModelDisplayList *display_list = (ModelDisplayList *)RS_memAlloc(sizeof(ModelDisplayList), 256);
    unsigned int size = (RS_wireframeDrawShape(shapes, 0, 1) + 95) & ~31; // a multiple of 32, and at least 64 bytes more than needed

    display_list->commands = RS_memAlloc(size, 14);
    fn_7F63C184(display_list->commands, size);
    fn_7F637858();
    RS_wireframeDrawShape(shapes, 0, 0);
    display_list->size = fn_7F63C24C();
    return display_list;
}

// Frees the commands that draw a model as lines, when the graphics chip is done with them.
void RS_wireframeFree(ModelDisplayList *display_list)
{
    RS_memFreeLater(display_list->commands, 5);
    RS_memFreeLater(display_list, 5);
}

// Draws a model as lines. in_view: the matrix is already that from the model to the view, not to the world.
void RS_wireframeDraw(ModelDisplayList *display_list, Matrix34 matrix, const Color *color, int line_width, int in_view)
{
    WireframeLook *look = wireframe_look;

    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_BLACK_AND_WHITE)) // the game is shown in black and white
        color = &black_and_white_line_color;
    RS_materialPrepareDraw(0);
    RS_materialSetupDraw(&look->material, color, 0, 0, DRAW_PLAIN & ~DRAW_WITHOUT_GLOW, 0, 0.0f, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U8, 0);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    if (!in_view) {
        Matrix34 view_matrix;

        PSMTXConcat(view_matrix, current_view->camera->view_matrix[0], matrix);
        GXLoadPosMtxImm(view_matrix, POSITION_MATRIX_0);
    } else {
        GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    }
    GXEnableTexOffsets(0, 1, 0);
    GXSetLineWidth((u8)line_width, LINE_TEXTURE_WHOLE);
    GXSetClipMode(CLIPPING_ON);
    GXCallDisplayList(display_list->commands, display_list->size);
}

// Draws the edges of all polygons of one of a model's shapes, or counts how many bytes of commands that makes.
unsigned int RS_wireframeDrawShape(ModelShapes *shapes, int shape_number, int counts_only)
{
    ModelShape *shape = shapes->shapes[shape_number];
    unsigned int size = 0;

    for (unsigned int i = 0; i < shape->part_count; i++)
        size += RS_wireframeDrawNode(shapes, &shape->parts[i].tree->root, counts_only);
    return size;
}

// Draws the edges of the polygons of a node and of everything below it, or counts how many bytes of commands that makes.
unsigned int RS_wireframeDrawNode(ModelShapes *shapes, ModelShapeNode *node, int counts_only)
{
    unsigned int size = 0;

    if (node->polygons.count)
        size = RS_wireframeDrawPolygons(&node->polygons, shapes->points, counts_only);
    for (int i = 0; i < 8; i++) {
        if (node->children[i])
            size += RS_wireframeDrawNode(shapes, node->children[i], counts_only);
    }
    return size;
}

}
