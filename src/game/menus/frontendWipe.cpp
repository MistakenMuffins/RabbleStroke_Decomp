#include "globals.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "menus/frontend.h"
#include "menus/menu_drawing.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "graphics_numbers.h"

// Main menu: draws the picture of the old page over the new one. What is left of it is shaped by the opacity of an image: the first one has an
// edge that moves over the screen, the second one a circle that shrinks, or grows when it goes backwards.
void FrontendCoreImpl::FrontendTransition::RS_draw(Viewport *viewport)
{
    if (state != WIPE_DONE) {
        float edge_matrix[2][4]; // for the first texture coordinates
        float projection[4][4];
        int image;

        RS_memClear(edge_matrix, sizeof(edge_matrix));
        if (state == WIPE_CIRCLE) {
            edge_matrix[0][0] = edge_matrix[1][1] = position; // the larger it is, the smaller the circle around the middle
            edge_matrix[1][3] = edge_matrix[0][3] = -((position - 1.0f) * 0.5f);
            image = 1;
        } else {
            edge_matrix[0][0] = 0.2f;
            edge_matrix[0][3] = position;
            edge_matrix[1][1] = 1.0f;
            image = 0;
        }

        unsigned short width = viewport->RS_getWidth();
        unsigned short height = viewport->RS_getHeight();

        RS_shadingResetMaterial(shading_state);
        RS_mtx44Ortho(projection, 0.0f, height, 0.0f, width, 0.0f, 1.0f);
        RS_viewportPushProjection(viewport, projection, 1, 1);
        GXSetNumChans(0);
        RS_useTexture(images[image], 0);
        fn_7F63A210(&picture, 1);
        GXLoadTexMtxImm(edge_matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
        GXSetNumTexGens(2);
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
        GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_1, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        GXSetNumTevStages(2);
        fn_7F63B978(0, 0, 0, CHANNEL_NONE);
        fn_7F63B978(1, 1, 1, CHANNEL_NONE);
        // The first stage gives the opacity of the image, the second one the colors of the picture.
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
        if (state == WIPE_CIRCLE && is_backwards == 1)
            GXSetBlendMode(GX_BM_BLEND, GX_BL_INVSRCALPHA, GX_BL_SRCALPHA, LOGIC_BLACK); // the old picture where the image cannot be seen
        else
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
        GXSetZMode(0, PASSES_ALWAYS, 0);
        GXSetZCompLoc(1);
        GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY); // a place on the screen
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY); // places in the textures
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_1, STORED_DIRECTLY);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_1, TEXTURE_ST, NUMBER_F32, 0);
        GXSetCullMode(HIDE_NO_SIDES);

        if (state == WIPE_CIRCLE) {
            float low = 0.1422f; // leaves out some of the image above and below, so that the circle stays round
            float high = 1.0f;

            GXBegin(PRIMITIVE_QUADS, 0, 4);
            RS_writeFlatPosition(0.0f, 0.0f);
            RS_writeTexCoordFloat(0.0f, low);
            RS_writeTexCoordFloat(0.0f, 0.0f);
            RS_writeFlatPosition(width, 0.0f);
            RS_writeTexCoordFloat(1.0f, low);
            RS_writeTexCoordFloat(1.0f, 0.0f);
            RS_writeFlatPosition(width, height);
            RS_writeTexCoordFloat(1.0f, high - low);
            RS_writeTexCoordFloat(1.0f, 1.0f);
            RS_writeFlatPosition(0.0f, height);
            RS_writeTexCoordFloat(0.0f, high - low);
            RS_writeTexCoordFloat(0.0f, 1.0f);
        } else {
            float left; // how often the image is repeated
            float right;

            if (!is_backwards) {
                left = 0.0f;
                right = width / RS_textureGetWidth(&images[0]);
            } else {
                left = width / RS_textureGetWidth(&images[0]);
                right = 0.0f;
            }
            if (state == WIPE_SIDEWAYS) {
                GXBegin(PRIMITIVE_QUADS, 0, 4);
                RS_writeFlatPosition(0.0f, 0.0f);
                RS_writeTexCoordFloat(left, 0.0f);
                RS_writeTexCoordFloat(0.0f, 0.0f);
                RS_writeFlatPosition(width, 0.0f);
                RS_writeTexCoordFloat(right, 0.0f);
                RS_writeTexCoordFloat(1.0f, 0.0f);
                RS_writeFlatPosition(width, height);
                RS_writeTexCoordFloat(right, 1.0f);
                RS_writeTexCoordFloat(1.0f, 1.0f);
                RS_writeFlatPosition(0.0f, height);
                RS_writeTexCoordFloat(left, 1.0f);
                RS_writeTexCoordFloat(0.0f, 1.0f);
            } else {
                GXBegin(PRIMITIVE_QUADS, 0, 4);
                RS_writeFlatPosition(0.0f, 0.0f);
                RS_writeTexCoordFloat(left, 0.0f);
                RS_writeTexCoordFloat(0.0f, 0.0f);
                RS_writeFlatPosition(width, 0.0f);
                RS_writeTexCoordFloat(left, 1.0f);
                RS_writeTexCoordFloat(1.0f, 0.0f);
                RS_writeFlatPosition(width, height);
                RS_writeTexCoordFloat(right, 1.0f);
                RS_writeTexCoordFloat(1.0f, 1.0f);
                RS_writeFlatPosition(0.0f, height);
                RS_writeTexCoordFloat(right, 0.0f);
                RS_writeTexCoordFloat(0.0f, 1.0f);
            }
        }
        RS_viewportPopProjection(viewport, 1);
    }
}

// Main menu: the change between two pages: there is none yet, and it gets the texture for a picture of the whole screen.
FrontendCoreImpl::FrontendTransition::FrontendTransition()
{
    state = WIPE_DONE;
    position = 0.0f;

    Viewport *viewport = RS_screenGet()->viewport;
    unsigned short width = viewport->RS_getWidth();
    unsigned short height = viewport->RS_getHeight();

    pixels = RS_memAlloc(GXGetTexBufferSize(width, height, GX_TF_RGB565, 0, 0), 6);
    fn_7F63999C(&picture, pixels, width, height, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
}

// Main menu: frees the picture of the old page that the change between two pages needs. The two images free themselves.
FrontendCoreImpl::FrontendTransition::~FrontendTransition()
{
    RS_textureCacheRemoveTexture(&picture);
    RS_memFree(pixels);
}

// Main menu: one of the three ways to go from page to page starts, at random.
void FrontendCoreImpl::FrontendTransition::RS_startAny()
{
    int kind = RS_randIntMax(WIPE_KIND_COUNT - 1);

    RS_start(kind, RS_randIntMax(1));
}

// Main menu: starts one of the ways to go from page to page.
void FrontendCoreImpl::FrontendTransition::RS_start(int kind, unsigned char backwards)
{
    state = kind;
    is_backwards = backwards;
    (this->*transition_start_methods[kind])();
}

// Main menu: what goes from page to page goes on for one frame.
void FrontendCoreImpl::FrontendTransition::RS_update()
{
    if (state != WIPE_DONE)
        (this->*transition_update_methods[state])();
}

// Main menu: the next page begins to come in from the side.
void FrontendCoreImpl::FrontendTransition::RS_startSideways()
{
    position = 1.0f;
}

// Moves the edge between the two pages sideways over the screen, in a little more than half a second.
void FrontendCoreImpl::FrontendTransition::RS_updateSideways()
{
    Viewport *screen = RS_screenGet()->viewport;
    int width = screen->RS_getWidth();
    int height = screen->RS_getHeight();
    int count = width / RS_textureGetWidth(&images[0]);
    float end = -count * 0.2f;

    if (position > end)
        position += end * frame_seconds * 2.0f;
    else
        state = WIPE_DONE;
}

// Main menu: the next page begins to come in from above or below.
void FrontendCoreImpl::FrontendTransition::RS_startDown()
{
    position = 1.0f;
}

// Moves the edge between the two pages up or down over the screen, in a little more than half a second.
void FrontendCoreImpl::FrontendTransition::RS_updateDown()
{
    Viewport *screen = RS_screenGet()->viewport;
    int width = screen->RS_getWidth();
    int height = screen->RS_getHeight();
    int count = height / RS_textureGetWidth(&images[0]);
    float end = -(count + 1.0f) * 0.2f;

    if (position > end)
        position += end * frame_seconds * 2.0f;
    else
        state = WIPE_DONE;
}

// Main menu: the old page begins to shrink in a circle that is twice as large as the image at first; backwards, the new page begins to grow in a
// circle from nothing.
void FrontendCoreImpl::FrontendTransition::RS_startCircle()
{
    if (!is_backwards)
        position = 0.5f;
    else
        position = 200.0f;
}

// Changes the size of the circle between the two pages for one frame: evenly between twice the size of the image and nothing, in one second.
void FrontendCoreImpl::FrontendTransition::RS_updateCircle()
{
    float before = (position - 1.0f) * 0.5f / position; // -0.5 for the largest circle, 0.5 for none
    float progress;

    if (!is_backwards)
        progress = before + frame_seconds;
    else
        progress = before - frame_seconds;
    position = 1.0f / (1.0f - progress * 2.0f);
    if (!is_backwards) {
        if (progress >= 0.5f) {
            state = WIPE_DONE;
            position = 200.0f;
        }
    } else {
        if (progress <= -0.5f) {
            state = WIPE_DONE;
            position = 0.0f;
        }
    }
}

// Main menu: copies the picture of the old page, if something goes from page to page. half: 0 or 1, which half
// of the picture has just been drawn, if it is too high to be drawn at once.
void FrontendCoreImpl::FrontendTransition::RS_copyPicture(Viewport *viewport, int half)
{
    if (state != WIPE_DONE)
        RS_viewportCopyToTexture(viewport, &picture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, (unsigned char)(half + 1));
}
