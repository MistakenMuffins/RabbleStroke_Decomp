#include "arcade/arcade.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "system/memory_heap.h"
#include "shading/tev.h"
#include "graphics_numbers.h"

// Reads where the pictures of the three arcade games are on the screen, and how large. Without settings they are in the middle and fill it.
void RS_arcadeLoadDisplaySettings()
{
    arcade_screen.scales[ARCADE_STAR_WARS].values[0] = arcade_screen.scales[ARCADE_STAR_WARS].values[1] = arcade_screen.scales[ARCADE_EMPIRE].values[0] = arcade_screen.scales[ARCADE_EMPIRE].values[1]
        = arcade_screen.scales[ARCADE_JEDI].values[0] = arcade_screen.scales[ARCADE_JEDI].values[1] = 1.0f;
    if (!level_registry)
        return;

    RegistryKey *key = RS_regFind(level_registry, "Arcade_Display_Settings");

    if (!key)
        return;

    RS_regGetFloat(key, "Starwars/scale x", &arcade_screen.scales[ARCADE_STAR_WARS].values[0]);
    RS_regGetFloat(key, "Starwars/scale y", &arcade_screen.scales[ARCADE_STAR_WARS].values[1]);
    RS_regGetFloat(key, "Starwars/offset x", &arcade_screen.positions[ARCADE_STAR_WARS].values[0]);
    RS_regGetFloat(key, "Starwars/offset y", &arcade_screen.positions[ARCADE_STAR_WARS].values[1]);
    RS_regGetFloat(key, "Empire/scale x", &arcade_screen.scales[ARCADE_EMPIRE].values[0]);
    RS_regGetFloat(key, "Empire/scale y", &arcade_screen.scales[ARCADE_EMPIRE].values[1]);
    RS_regGetFloat(key, "Empire/offset x", &arcade_screen.positions[ARCADE_EMPIRE].values[0]);
    RS_regGetFloat(key, "Empire/offset y", &arcade_screen.positions[ARCADE_EMPIRE].values[1]);
    RS_regGetFloat(key, "Jedi/scale x", &arcade_screen.scales[ARCADE_JEDI].values[0]);
    RS_regGetFloat(key, "Jedi/scale y", &arcade_screen.scales[ARCADE_JEDI].values[1]);
    RS_regGetFloat(key, "Jedi/offset x", &arcade_screen.positions[ARCADE_JEDI].values[0]);
    RS_regGetFloat(key, "Jedi/offset y", &arcade_screen.positions[ARCADE_JEDI].values[1]);
}

// Makes what the pictures of the arcade games need: the textures of the third game, and the viewport for the glow of the lines, which is as large as the screen.
void RS_arcadeScreenInit()
{
    RS_memClear(&arcade_screen, sizeof(arcade_screen));
    RS_arcadeLoadDisplaySettings();

    for (int i = 0; i < ARCADE_BUFFER_COUNT; i++) {
        arcade_screen.pixels[i] = RS_memAlloc(ARCADE_PICTURE_SIZE, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_CLEAR);
        fn_7F63999C(&arcade_screen.textures[i], arcade_screen.pixels[i], ARCADE_WIDTH, ARCADE_HEIGHT, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
    }

    Color white = { 255, 255, 255, 255 };

    arcade_screen.has_glow = 1;
    arcade_screen.glow = new TextureViewport;
    arcade_screen.glow->RS_setFullSize(1);
    arcade_screen.glow->color = white;
    arcade_screen.glow->RS_setBlur(0.875f, 20);
    arcade_screen.glow->RS_setAlphas(70, 100);
}

// Turns the lines that an old arcade game draws on its screen into a display list. A line without a length is a point, and a black one is not drawn. The colors are
// multiplied with brightness, and offset is added to them. If there is no memory for it, the list is empty.
void RS_arcadeMakeLineCommands(DisplayList *list, const ArcadeMachine *picture, float brightness, int offset)
{
    list->data = 0;
    list->size = 0;
    if (!picture || !picture->corner_count)
        return;

    // The most that is needed: a line for each corner, with 3 bytes in front of it and two positions and colors.
    unsigned int frame;

    list->data = RS_frameMemoryAlloc(frame_memory, (picture->corner_count * 35 + 31) & ~31, &frame);
    if (!list->data)
        return;

    u8 *cursor = (u8 *)list->data;
    DisplayListWriter writer(cursor);
    Color color;
    Vec3 last;
    const ArcadeCorner *corner = picture->corners;

    color.a = 255;
    last.RS_set(corner->x, corner->y, 0.0f);
    corner++;
    for (unsigned int i = 1; i < picture->corner_count; i++, corner++) {
        color.r = corner->r;
        color.g = corner->g;
        color.b = corner->b;

        Color shown = color;

        if (shown.r == 0 && shown.g == 0 && shown.b == 0) {
            last.RS_set(corner->x, corner->y, 0.0f);
            continue;
        }
        color.r = (u8)RS_min(color.r * brightness + offset, 255.0f);
        color.g = (u8)RS_min(color.g * brightness + offset, 255.0f);
        color.b = (u8)RS_min(color.b * brightness + offset, 255.0f);

        Vec3 position;

        position.RS_set(corner->x, corner->y, 0.0f);
        if (position.u.values[0] == last.u.values[0] && position.u.values[1] == last.u.values[1]) {
            writer.RS_begin(PRIMITIVE_POINTS, 1);
            writer.RS_write(last.u.values[0], last.u.values[1], last.u.values[2]);
            writer.RS_write(color.r, color.g, color.b, color.a);
        } else {
            writer.RS_begin(PRIMITIVE_LINE_STRIP, 2);
            writer.RS_write(last.u.values[0], last.u.values[1], last.u.values[2]);
            writer.RS_write(color.r, color.g, color.b, color.a);
            writer.RS_write(position.u.values[0], position.u.values[1], position.u.values[2]);
            writer.RS_write(color.r, color.g, color.b, color.a);
        }
        last = position;
    }

    // The chip reads 32 bytes at a time. The zeros at the end are commands that do nothing.
    list->size = cursor - (u8 *)list->data;

    unsigned int rest = list->size % 32;

    if (rest) {
        rest = 32 - rest;
        RS_memClear(cursor, rest);
        list->size += rest;
    }
    DCFlushRange(list->data, list->size);
}

// Draws the picture of an old arcade game whose screen draws lines. Its corners go from 0 to 1, and y goes down.
void RS_arcadeDrawLines(const DisplayList *list, const Vec2 *scale, const Vec2 *position, int is_solid)
{
    if (!list->data)
        return;

    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(1);
    if (!is_solid) {
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    } else {
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, LOGIC_BLACK);
    }
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 0);
    GXSetZCompLoc(1);
    GXSetNumChans(1);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_VERTEX, COLOR_OF_VERTEX, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA8, 0);

    Matrix34 matrix;

    RS_mtxFromTranslation(matrix, position->values[0] + -0.5f, position->values[1] + -0.5f, 0.0f);
    if (!scale)
        RS_mtxScaleAxes(matrix, 2.0f, -2.0f, 1.0f);
    else
        RS_mtxScaleAxes(matrix, scale->values[0] * 2.0f, scale->values[1] * -2.0f, 1.0f);
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXSetClipMode(CLIPPING_ON);
    GXSetLineWidth(6, LINE_TEXTURE_WHOLE);
    GXSetPointSize(6, LINE_TEXTURE_WHOLE);
    GXCallDisplayList(list->data, list->size);
}

// Draws the picture of the old arcade game that has pixels, on a flat square. If the game has begun another picture since the last time, the next one is shown from
// the next frame on.
void RS_arcadeDrawPixels(const Vec2 *scale, const Vec2 *position)
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, CHANNEL_BOTH_0);
    setTevColor(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetNumChans(1);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_VERTEX, COLOR_OF_VERTEX, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA8, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U8, 0);
    fn_7F63A210(&arcade_screen.textures[arcade_screen.shown_buffer], 0);

    // With the picture in two halves both show the same: only the whole or the lower one goes on.
    if (arcade_screen.has_new_pixels
        && (RS_viewGet(0)->viewport->last_strip == 0 || RS_viewGet(0)->viewport->last_strip == 2)) {
        arcade_screen.has_new_pixels = 0;
        arcade_screen.shown_buffer = (arcade_screen.shown_buffer + 1) & (ARCADE_BUFFER_COUNT - 1);
    }

    Matrix34 matrix;

    RS_mtxFromTranslation(matrix, position->values[0] + -0.5f, position->values[1] + -0.5f, 0.0f);
    if (!scale)
        RS_mtxScaleAxes(matrix, 2.0f, -2.0f, 1.0f);
    else
        RS_mtxScaleAxes(matrix, scale->values[0] * 2.0f, scale->values[1] * -2.0f, 1.0f);
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXSetClipMode(CLIPPING_ON);

    // The first pictures are not ready yet.
    if (arcade_screen.frame_count > 14) {
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition(0.0f, 0.0f, 0.0f);
        RS_writeColor(255, 255, 255, 255);
        RS_writeTexCoord(0, 0);
        RS_writePosition(1.0f, 0.0f, 0.0f);
        RS_writeColor(255, 255, 255, 255);
        RS_writeTexCoord(1, 0);
        RS_writePosition(1.0f, 1.0f, 0.0f);
        RS_writeColor(255, 255, 255, 255);
        RS_writeTexCoord(1, 1);
        RS_writePosition(0.0f, 1.0f, 0.0f);
        RS_writeColor(255, 255, 255, 255);
        RS_writeTexCoord(0, 1);
    }
}

// The size of the picture of one of the first two games.
inline const Vec2 *RS_getArcadeScale(int game)
{
    if (game == ARCADE_STAR_WARS)
        return &arcade_screen.scales[ARCADE_STAR_WARS];
    return &arcade_screen.scales[ARCADE_EMPIRE];
}

// Its place.
inline const Vec2 *RS_getArcadePosition(int game)
{
    if (game == ARCADE_STAR_WARS)
        return &arcade_screen.positions[ARCADE_STAR_WARS];
    return &arcade_screen.positions[ARCADE_EMPIRE];
}

// Draws the picture of an old arcade game. For the two games that draw lines it is called twice: with is_glow the lines go into a texture and are blurred. The second time
// this is drawn first and the lines over it, so that they glow.
void RS_arcadeDrawGame(int game, Viewport *viewport, int is_glow)
{
    if (viewport) {
        viewport->is_for_texture = 0;
        RS_viewportSetProjection(viewport);
    }

    if (is_glow) {
        if (!arcade_screen.has_glow)
            return;

        switch (game) {
        case ARCADE_STAR_WARS:
        case ARCADE_EMPIRE: {
            TextureViewport *glow = arcade_screen.glow;

            glow->is_for_texture = 1;
            RS_viewportPush(glow, 0, 0);
            RS_arcadeDrawLines(game == ARCADE_STAR_WARS ? &arcade_screen.lines[ARCADE_STAR_WARS] : &arcade_screen.lines[ARCADE_EMPIRE],
                RS_getArcadeScale(game), RS_getArcadePosition(game), 0);
            RS_textureViewportStorePicture(arcade_screen.glow, 0);
            break;
        }
        }
    } else {
        switch (game) {
        case ARCADE_STAR_WARS:
        case ARCADE_EMPIRE:
            if (arcade_screen.has_glow)
                RS_textureViewportDrawGlow(arcade_screen.glow, RS_viewGet(0)->viewport, 0);
            RS_arcadeDrawLines(game == ARCADE_STAR_WARS ? &arcade_screen.lines[ARCADE_STAR_WARS] : &arcade_screen.lines[ARCADE_EMPIRE],
                RS_getArcadeScale(game), RS_getArcadePosition(game), 0);
            break;
        case ARCADE_JEDI:
            RS_arcadeDrawPixels(&arcade_screen.scales[ARCADE_JEDI], &arcade_screen.positions[ARCADE_JEDI]);
            break;
        }
    }
}

// Frees what RS_arcadeScreenInit has made for the pictures of the arcade games.
void RS_arcadeScreenFree()
{
    delete arcade_screen.glow;
    for (int i = 0; i < ARCADE_BUFFER_COUNT; i++)
        RS_memFree(arcade_screen.pixels[i]);
    RS_memClear(&arcade_screen, sizeof(arcade_screen));
}

// A picture of one of the first two arcade games is complete: its lines become a display list. The third game begins a new picture and gets the next pixels to write to.
// For the first two games picture can be 0.
void RS_arcadeScreenNextPicture(int game, ArcadeMachine *picture, float brightness, int offset)
{
    switch (game) {
    case ARCADE_STAR_WARS:
        RS_arcadeMakeLineCommands(&arcade_screen.lines[ARCADE_STAR_WARS], picture, brightness, offset);
        break;
    case ARCADE_EMPIRE:
        RS_arcadeMakeLineCommands(&arcade_screen.lines[ARCADE_EMPIRE], picture, brightness, offset);
        break;
    case ARCADE_JEDI:
        picture->pixels = arcade_screen.pixels[arcade_screen.next_buffer];
        arcade_screen.has_new_pixels = 1;
        arcade_screen.next_buffer = (arcade_screen.next_buffer + 1) & (ARCADE_BUFFER_COUNT - 1);
        break;
    }
    arcade_screen.frame_count++;
}

// The pixels that the third arcade game has written are sent from the processor's cache to memory, where the graphics chip reads them.
void RS_arcadeScreenFlushPixels(int game, ArcadeMachine *picture)
{
    if (game == ARCADE_JEDI)
        DCFlushRange(picture->pixels, ARCADE_PICTURE_SIZE);
}

// The glow of the lines of the arcade games gets another brightness at random in every frame. Not while they are paused.
void RS_arcadeScreenUpdateGlow(float seconds, int is_paused)
{
    if (!is_paused && arcade_screen.has_glow)
        arcade_screen.glow->RS_update(seconds);
}

// From here on the memory for a frame is not used again until RS_arcadeScreenFreeFrameMemory: the display lists of the arcade games are in it.
void RS_arcadeScreenMarkFrameMemory()
{
    RS_frameMemorySetMark(frame_memory, &arcade_screen.mark);
}

// After the last view: the arcade games need nothing more of the memory for this frame.
void RS_arcadeScreenFreeFrameMemory()
{
    if (main_renderer->RS_isLastView())
        RS_frameMemoryRemoveMark(frame_memory, &arcade_screen.mark);
}
