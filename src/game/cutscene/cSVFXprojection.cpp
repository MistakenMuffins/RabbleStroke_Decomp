// The classes CSVFXprojection and CSVFXbase.

class type_info;
#pragma implementation "CSVFXprojection"
#pragma implementation "CSVFXbase"

#include "cutscene/cutscene.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "objects/object_table.h"
#include "shading/tev.h"

static inline void RS_sendCorner(int x, int y, int s, int t, float line)
{
    GXWGFifo[0].as_s8 = x;
    GXWGFifo[0].as_s8 = y;
    GXWGFifo[0].as_u8 = s;
    GXWGFifo[0].as_u8 = t;
    GXWGFifo[0].as_f32 = 0.0f;
    GXWGFifo[0].as_f32 = line;
}

// Draws a projection of a cutscene: the picture of its camera set in its color, with lines over it like on an old screen. It is added to what is there.
void CSVFXprojection::RS_draw()
{
    RS_shadingResetMaterial(shading_state);
    // the picture in its color, then times the lines
    setTevColor(0, 15, 2, 8, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 7, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 0, 0, 255);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    setTevColor(1, 15, 8, 0, 15, 0, 0, 1, 0, 0);
    setTevAlpha(1, 7, 7, 7, 0, 0, 0, 1, 0, 0);
    fn_7F63B978(1, 1, 1, 255);
    GXSetTexCoordGen2(1, 1, 5, 60, 0, 125);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(1, 1, 1, 0);
    GXSetZMode(0, 7, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(0);
    GXSetNumTevStages(2);
    GXSetNumTexGens(2);
    fn_7F63A210(picture, 0);
    fn_7F63A210(&lines, 1);
    GXSetTevColor(1, color);
    GXClearVtxDesc();
    GXSetCurrentMtx(60);
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxDesc(14, 1);
    GXSetVtxAttrFmt(0, 9, 0, 1, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXSetVtxAttrFmt(0, 14, 1, 4, 0);
    GXSetClipMode(0);

    float line_count = RS_viewGet(0)->viewport->RS_getHeight() * 0.175f;
    float first_line = flags & CSVFXprojection::LINES_MOVED ? 0.0f : 0.125f;

    GXBegin(128, 0, 4);
    RS_sendCorner(-1, 1, 0, 0, first_line);
    RS_sendCorner(1, 1, 1, 0, first_line);
    RS_sendCorner(1, -1, 1, 1, line_count + first_line);
    RS_sendCorner(-1, -1, 0, 1, line_count + first_line);
}

// Makes the projection of a cutscene, with its usual colors.
CSVFXprojection *RS_csProjectionCreate()
{
    CSVFXprojection *projection = new CSVFXprojection();

    if (projection) {
        projection->line_pixels = 0;
        projection->tint.r = 224;
        projection->tint.g = 224;
        projection->tint.b = 224;
        projection->bright_color.r = 100;
        projection->bright_color.g = 110;
        projection->bright_color.b = 90;
        projection->bright_color.a = 32;
        projection->focus = 0.0f;
        projection->depth_of_field = 0.0f;
        projection->blur = 255;
    }
    return projection;
}

// Prepares a projection in a cutscene: makes the small texture with its lines.
void CSVFXprojection::RS_start(TextureObject *picture, void *image, View *view)
{
    this->picture = picture;
    line_pixels = (unsigned char *)RS_memAlloc(32, 6);
    // 8 x 4 pixels: a light line and a dark one in turn
    for (unsigned char i = 0; i < 4; i += 2) {
        RS_memSet(&line_pixels[i * 8], 255, 8);
        RS_memSet(&line_pixels[(i + 1) * 8], 64, 8);
    }
    DCFlushRange(line_pixels, 32);
    fn_7F63999C(&lines, line_pixels, 8, 4, 1, 0, 1, 0);
    this->view = view;
    this->image = image;
    flags = 0;
}

// Destructor of a projection in a cutscene.
CSVFXprojection::~CSVFXprojection()
{
    if (line_pixels) {
        RS_textureCacheRemoveTexture(&lines);
        RS_memFree(line_pixels);
    }
}

// Lets a projection in a cutscene flicker: a new brightness in every frame, and the lines move. Nothing happens while time stands still.
void CSVFXprojection::RS_update(float seconds)
{
    if (seconds > 0.0f) {
        unsigned char noise = RS_randInt() & 31;

        color.r = tint.r + noise;
        color.g = tint.g + noise;
        color.b = tint.b + noise;
        flags++;
    }
}

// Sets the colors of a projection in a cutscene. The tint stays below 255, because CSVFXprojection::RS_update adds up to 31 to it.
void RS_csProjectionSetColors(CSVFXprojection *projection, Color bright_color, Color tint)
{
    projection->bright_color = bright_color;
    projection->tint = tint;
    if (projection->tint.r > 224)
        projection->tint.r = 244;
    if (projection->tint.g > 224)
        projection->tint.g = 244;
    if (projection->tint.b > 224)
        projection->tint.b = 244;
}

// Sets how far away the picture of a cutscene is sharp.
void CSVFXprojection::RS_setFocus(float new_focus)
{
    focus = new_focus;
}

// Sets how much of the picture of a cutscene is sharp before and behind its focus.
void CSVFXprojection::RS_setDepthOfField(float new_depth_of_field)
{
    depth_of_field = new_depth_of_field;
}

// Draws the effects of a projection into the picture of its camera set: the bright parts, and what is out of focus.
void CSVFXprojection::RS_apply()
{
    RS_postFxDrawOverexposure(&bright_color);
    RS_postFxDrawDepthOfField(focus, depth_of_field, blur);
}
