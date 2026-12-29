#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "hud/hud.h"

// Sets where the next pictures of the HUD are drawn, in pixels from the middle of the screen, or on the panel of RS_hudSetPanel. 0: in the middle.
// The pixels are those of a screen that is 640 wide.
void RS_hudSetPlace(const HudPlace *place)
{
    if (!place) {
        hud_place.x = 0.0f;
        hud_place.y = 0.0f;
        hud_place.scale_x = hud_pixel_width;
        hud_place.scale_y = hud_pixel_height;
    } else {
        hud_place.x = place->x * hud_pixel_width;
        hud_place.y = place->y * hud_pixel_height;
        hud_place.scale_x = place->scale_x * hud_pixel_width;
        hud_place.scale_y = place->scale_y * hud_pixel_height;
    }
    RS_mtxFromScaleFactors(hud_place_matrix, hud_place.scale_x, hud_place.scale_y, 1.0f);
    fn_8003ED90(hud_place_matrix, hud_place.x, hud_place.y, 0.0f);
    if (hud_is_on_panel) {
        // From the viewport to the panel: hud_panel_place comes to the corner of the panel, and up and down are exchanged.
        Matrix34 matrix;

        RS_mtxFromTranslation(matrix, -hud_panel_place.x, -hud_panel_place.y, 0.0f);
        RS_mtxScaleAxes(matrix, hud_panel_size / hud_panel_place.scale_x, -hud_panel_size / hud_panel_place.scale_y, 1.0f);
        PSMTXConcat(hud_panel_place_matrix, hud_panel_matrix.matrix, matrix);
    } else {
        RS_mtxIdentity(hud_panel_place_matrix);
    }
}

// Sets that the next pictures of the HUD are drawn on a panel that hangs in the world. matrix: where the panel is, which goes from 0 to 1 in x and y;
// 0: they are drawn on the screen again. place: what would be drawn here on the screen comes to the corner of the panel. size: how large a pixel of the
// pictures is there. scale and offset: change the size of it all around the middle of the panel, and move it; both can be 0.
void RS_hudSetPanel(Matrix34 matrix, const HudPlace *place, float size, const Vec2 *scale, const Vec2 *offset)
{
    if (!matrix) {
        RS_mtxIdentity(hud_panel_place_matrix);
        hud_is_on_panel = 0;
    } else {
        Vec3 position;
        Vec3 view_position;
        Matrix34 panel;

        if (offset) {
            hud_panel_offset = *offset;
        } else {
            hud_panel_offset.values[1] = 0.0f;
            hud_panel_offset.values[0] = 0.0f;
        }
        if (scale) {
            hud_panel_scale = *scale;
        } else {
            hud_panel_scale.values[1] = 1.0f;
            hud_panel_scale.values[0] = 1.0f;
        }
        hud_panel_size = size;
        hud_panel_place.x = place->x * hud_pixel_width;
        hud_panel_place.y = place->y * hud_pixel_height;
        hud_panel_place.scale_x = place->scale_x * hud_pixel_width;
        hud_panel_place.scale_y = place->scale_y * hud_pixel_height;

        // The place of the panel, seen from the camera
        RS_mtxGetColumn(&position, 3, matrix);
        position.RS_setDifference(position, current_view->camera->draw_position);
        fn_8003E8E0(&view_position, current_view->camera->view_matrix[0], &position);
        PSMTXConcat(hud_panel_matrix.matrix, current_view->camera->view_matrix[0], matrix);
        RS_setColumn(hud_panel_matrix, 3, view_position);

        RS_mtxFromTranslation(panel, -0.5f, -0.5f, 0.0f);
        RS_mtxScaleAxes(panel, hud_panel_scale.values[0], hud_panel_scale.values[1], 1.0f);
        fn_8003ED90(panel, hud_panel_offset.values[0] + 0.5f, hud_panel_offset.values[1] + 0.5f, 0.0f);
        PSMTXConcat(hud_panel_matrix.matrix, hud_panel_matrix.matrix, panel);
        hud_is_on_panel = 1;
    }
}

// Sets where the next pictures of the HUD are drawn on the screen, from -1 to 1, and no longer on a panel. 0: in the middle.
void RS_hudSetRelativePlace(const HudPlace *place)
{
    if (!place) {
        hud_place.x = 0.0f;
        hud_place.y = 0.0f;
        hud_place.scale_x = hud_pixel_width;
        hud_place.scale_y = hud_pixel_height;
    } else {
        hud_place.x = place->x;
        hud_place.y = place->y;
        hud_place.scale_x = place->scale_x * hud_pixel_width;
        hud_place.scale_y = place->scale_y * hud_pixel_height;
    }
    RS_mtxFromScaleFactors(hud_place_matrix, hud_place.scale_x, hud_place.scale_y, 1.0f);
    fn_8003ED90(hud_place_matrix, hud_place.x, hud_place.y, 0.0f);
    hud_is_on_panel = 0;
}

// Draws a picture of the HUD, or the part of it that is set, next to the place that is set now, or on the panel in the cockpit. With a matrix it
// is turned around that place, but never drawn on the panel. While hud_measures_drawn_area is set, whole pictures without a matrix also count for how
// much of the screen is drawn on.
void RS_hudElementDraw(IMGextended *image, const HudOffset *offset, const Color *color, float opacity, const Matrix34 *matrix)
{
    unsigned short alignment = offset->alignment;
    Matrix34 turned;
    Color faded;

    if (opacity != 1.0f) {
        if (!color)
            color = &hud_white_color;
        faded.r = color->r;
        faded.g = color->g;
        faded.b = color->b;
        faded.a = (unsigned char)(color->a * opacity);
        color = &faded;
    }

    if (image->part_width) {
        Vec2 low;
        Vec2 high;
        Vec2 place;
        Vec2 size;

        low.values[0] = (float)image->part_x / (float)image->file->width;
        low.values[1] = (float)image->part_y / (float)image->file->height;
        high.values[0] = (float)(image->part_x + image->part_width) / (float)image->file->width;
        high.values[1] = (float)(image->part_y + image->part_height) / (float)image->file->height;
        if (matrix) {
            PSMTXConcat(turned, hud_place_matrix, *(Matrix34 *)matrix);
            GXLoadPosMtxImm(turned, POSITION_MATRIX_0);
            GXSetCurrentMtx(POSITION_MATRIX_0);
            place.values[0] = offset->x;
            place.values[1] = offset->y;
            size.values[0] = image->part_width;
            size.values[1] = image->part_height;
            RS_imageDrawPart(image, &place, &size, &low, &high, offset->alignment, color, 1);
        } else {
            place.values[0] = offset->x * hud_place.scale_x + hud_place.x;
            place.values[1] = offset->y * hud_place.scale_y + hud_place.y;
            size.values[0] = image->part_width * hud_place.scale_x * image->scale;
            size.values[1] = image->part_height * hud_place.scale_y * image->scale;
            GXLoadPosMtxImm(hud_panel_place_matrix, POSITION_MATRIX_0);
            GXSetCurrentMtx(POSITION_MATRIX_0);
            RS_imageDrawPart(image, &place, &size, &low, &high, offset->alignment, color, 1);
        }
    } else if (matrix) {
        PSMTXConcat(turned, hud_place_matrix, *(Matrix34 *)matrix);
        GXLoadPosMtxImm(turned, POSITION_MATRIX_0);
        GXSetCurrentMtx(POSITION_MATRIX_0);
        RS_imageDraw(image, offset->x, offset->y, image->file->width, image->file->height, offset->alignment, color, 1);
    } else {
        float x;
        float y;
        float width;
        float height;

        if (image->uses_screen_pixels) {
            x = offset->x * hud_place.scale_x + hud_place.x;
            y = offset->y * hud_place.scale_y + hud_place.y;
            width = (float)image->file->width * hud_place.scale_x * image->scale * hud_pixel_ratio;
            height = (float)image->file->height * hud_place.scale_y * image->scale;
        } else {
            x = offset->x * hud_place.scale_x + hud_place.x;
            y = offset->y * hud_place.scale_y + hud_place.y;
            width = (float)image->file->width * hud_place.scale_x * image->scale;
            height = (float)image->file->height * hud_place.scale_y * image->scale;
        }
        if (hud_measures_drawn_area) {
            if (alignment & IMAGE_DRAW_CENTERED) { // from here on its place is that of its corner
                alignment &= ~IMAGE_DRAW_CENTERED;
                x -= width * 0.5f;
                y += height * 0.5f;
            }
            if (x < hud_drawn_low.values[0])
                hud_drawn_low.values[0] = x;
            if (x + width > hud_drawn_high.values[0])
                hud_drawn_high.values[0] = x + width;
            if (y - height < hud_drawn_low.values[1])
                hud_drawn_low.values[1] = y - height;
            if (y > hud_drawn_high.values[1])
                hud_drawn_high.values[1] = y;
        }
        GXLoadPosMtxImm(hud_panel_place_matrix, POSITION_MATRIX_0);
        GXSetCurrentMtx(POSITION_MATRIX_0);
        RS_imageDraw(image, x, y, width, height, alignment, color, 1);
    }
}

// Gives the corners of the part of the screen that was drawn on: from -1 to 1, or in pixels, counted from above.
void RS_hudGetDrawnArea(Vec2 *low, Vec2 *high, int in_pixels)
{
    if (!(hud_drawn_high.values[0] > hud_drawn_low.values[0]) || !(hud_drawn_high.values[1] > hud_drawn_low.values[1])) {
        hud_drawn_low.values[0] = 0.0f;
        hud_drawn_high.values[0] = 0.0f;
        hud_drawn_low.values[1] = 0.0f;
        hud_drawn_high.values[1] = 0.0f;
    }
    if (in_pixels) {
        unsigned int pixels_wide = RS_screenGet()->width;
        float width = pixels_wide;
        unsigned int pixels_high = RS_screenGet()->height;
        float height = pixels_high;
        const float edge = 1.0f; // the places go from -1 to 1
        float half_width = width * 0.5f;
        float half_height = height * 0.5f;

        low->values[0] = (int)((hud_drawn_low.values[0] + edge) * half_width);
        low->values[1] = (int)((edge - hud_drawn_high.values[1]) * half_height);
        high->values[0] = (int)((hud_drawn_high.values[0] + edge) * half_width + 0.99f);
        high->values[1] = (int)((edge - hud_drawn_low.values[1]) * half_height + 0.99f);
    } else {
        *low = hud_drawn_low;
        *high = hud_drawn_high;
    }
}

// Sets the part of a picture that is drawn, in pixels. Without a width or height: that of the whole texture.
void IMGextended::RS_setPart(int x, int y, int width, int height)
{
    part_x = x;
    part_y = y;
    if (!width)
        part_width = file->width;
    else
        part_width = width;
    if (!height)
        part_height = file->height;
    else
        part_height = height;
}

// Works out how large a pixel is on the whole screen, for the pictures of the HUD: they are made for a screen of 640 pixels.
void RS_hudSetScaleForScreen()
{
    float aspect = RS_screenGet()->aspect;

    hud_pixel_width = 1.0f / 320.0f;
    hud_pixel_height = aspect * (1.0f / 320.0f);

    unsigned int width = RS_screenGet()->width;

    hud_measures_drawn_area = 0;
    hud_pixel_ratio = 1.0f / width * 2.0f / hud_pixel_width;
}

// Says into which viewport the HUD is drawn: works out how large a pixel of a screen of 640 pixels is in it. 0: that of the view that is drawn now.
void RS_hudSetScaleForViewport(Viewport *viewport)
{
    float aspect;

    if (viewport)
        aspect = RS_viewportAspect(viewport);
    else
        aspect = RS_viewportAspect(current_view->viewport);
    hud_pixel_width = 1.0f / 320.0f;
    hud_pixel_height = aspect * (1.0f / 320.0f);
    hud_measures_drawn_area = 0;
}

// Starts to look which part of the screen the pictures of the HUD are drawn on. RS_hudElementDraw makes it larger with each one.
void RS_hudBeginDrawnArea()
{
    // Beyond all places, so that the first picture sets them.
    hud_drawn_low.values[0] = hud_drawn_low.values[1] = 1000.0f;
    hud_drawn_high.values[0] = hud_drawn_high.values[1] = -1000.0f;
    hud_measures_drawn_area = 1;
}

// Ends what RS_hudBeginDrawnArea starts. RS_hudGetDrawnArea gives the result.
void RS_hudEndDrawnArea()
{
    hud_measures_drawn_area = 0;
}

// Where a point of the HUD is in the viewport, from -1 to 1, and how large the pictures are drawn there. x and y are in pixels from the place
// that RS_hudSetPlace or RS_hudSetRelativePlace has set.
void RS_hudGetScreenPlace(float *result_x, float *result_y, float *scale_x, float *scale_y, float x, float y)
{
    *result_x = x * hud_pixel_width + hud_place.x;
    *result_y = y * hud_pixel_height + hud_place.y;
    if (scale_x)
        *scale_x = hud_place.scale_x / hud_pixel_width;
    if (scale_y)
        *scale_y = hud_place.scale_y / hud_pixel_height;
}
