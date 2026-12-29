#include "cutscene/cutscene.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "main/message_box.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "portals/portals.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "graphics_numbers.h"

enum { HALF_PICTURE_HEIGHT = 264 }; // so many lines of the picture fit into the graphics chip with antialiasing

// Changes to another display mode: gives the views their places and settings, frees what depends on the size of the picture and makes it again.
// The listeners are called before and after that.
void RS_renderApplyDisplayMode(Renderer *renderer, const char *name, float far_distance, float height_angle, const FogSettings *fog,
    const CameraEffects *effects)
{
    unsigned int i;
    u8 index;

    // BUG: with a name that no display mode has, it goes on with the one behind the last.
    for (index = 0; index < renderer->display_mode_count; index++) {
        if (!RS_stringCompareNoCase(name, renderer->display_modes[index].name))
            break;
    }

    const DisplayMode *display_mode = &renderer->display_modes[index];
    ScreenMode *mode = renderer->mode;
    for (i = 0; i < renderer->listener_count; i++)
        renderer->listeners[i](name, display_mode->viewport_count, 1);

    bool keeps_size = false;
    if (renderer->display_mode != DISPLAY_MODE_NONE) {
        const DisplayMode *last_mode = &renderer->display_modes[renderer->display_mode];
        keeps_size = display_mode->width == last_mode->width && display_mode->height == last_mode->height
            && display_mode->border_top == last_mode->border_top && display_mode->border_bottom == last_mode->border_bottom;
    }

    RS_frameQueueWaitForLastPicture();
    RS_frameQueueStop(!keeps_size);
    int has_antialiasing = display_mode->flags & DISPLAY_ANTIALIASING;
    renderer->has_strips = has_antialiasing && display_mode->height > HALF_PICTURE_HEIGHT;
    if (has_antialiasing)
        renderer->pixel_format = PIXELS_RGB565_DEPTH_16;
    else
        renderer->pixel_format = PIXELS_RGBA6_DEPTH_24;
    renderer->height_angle = height_angle;
    renderer->far_distance = far_distance;
    renderer->fog = fog;
    renderer->effects = effects;

    unsigned int picture_height = 0; // of ScreenMode::picture
    RS_screenSetPixelFormat(mode, renderer->pixel_format);
    RS_viewportSetPixelFormat(mode->viewport, renderer->pixel_format);

    RS_viewSetCount(display_mode->viewport_count);
    RS_viewClearCurrent();
    for (i = 0; i < display_mode->viewport_count; i++) {
        View *view = RS_viewGet(i);
        ViewCamera *camera = view->camera;
        Viewport *viewport = view->viewport;
        const DisplayModeViewport *place = &display_mode->viewports[i];

        while (!RS_viewIsShown(i))
            RS_viewHide(i, 1);

        RS_cameraSetFov(camera, height_angle);
        RS_cameraSetClip(camera, 0.15f, far_distance);
        RS_cameraSetAspectScale(camera, 1.0f);
        RS_cameraSetOverexposure(camera, effects->overexposure);
        RS_cameraSetMotionBlur(camera, effects->motion_blur_scale, effects->motion_blur_bias);
        RS_cameraSetExtraMotionBlur(camera, 0, 0);
        RS_cameraSetDepthOfField(camera, effects->depth_of_field_blurriness, effects->depth_of_field_distance, effects->depth_of_field_width);
        RS_cameraSetColorCorrection(camera, effects->color_correction[0], effects->color_correction[1], effects->color_correction[2]);
        RS_cameraLockEffects(camera, 0);

        RS_viewportReset(viewport);
        RS_viewportSetRect(viewport, place->x, place->y, place->width, place->height, 0);
        viewport->RS_setDither(1);
        RS_viewportSetPixelFormat(viewport, renderer->pixel_format);
        RS_viewportPushFog(viewport, fog->type, fog->start, fog->end, &fog->color);
        RS_viewportSetDepthRange(viewport, 0.0f, 1.0f);
        viewport->RS_setZFormat(DEPTH_FINER_FAR_3);
    }

    if (display_mode->flags & DISPLAY_LOW) {
        renderer->has_strips = 0;
        // The single view only fills half the height, and an overlay stretches it later: so the camera makes it lower.
        picture_height = HALF_PICTURE_HEIGHT;
        RS_viewportSetRect(RS_viewGet(0)->viewport, 0, 0, display_mode->width, HALF_PICTURE_HEIGHT, 0);
        RS_cameraSetAspectScale(RS_viewGet(0)->camera, picture_height / ((int)display_mode->height * display_mode->aspect));
        RS_viewportSetPixelFormat(mode->viewport, PIXELS_RGB8_DEPTH_24);
        RS_screenSetPixelFormat(mode, PIXELS_RGB8_DEPTH_24);
    }
    if (display_mode->flags & DISPLAY_PICTURE)
        picture_height = HALF_PICTURE_HEIGHT;

    RS_lightSetsRedrawMaps();
    RS_renderStateMarkAllViewsShining();
    RS_portalFxFreeCopyBuffers();
    if (display_mode->flags & DISPLAY_NO_PICTURE)
        picture_height = 0;

    int flags = renderer->has_strips ? SCREEN_HAS_STRIPS : 0;
    if (keeps_size)
        flags |= SCREEN_KEEPS_SIZE;
    RS_screenSetSize(renderer->mode, display_mode->width, display_mode->height, display_mode->border_top, display_mode->border_bottom,
        picture_height, 2, flags);

    RS_portalFxAllocCopyBuffers();
    RS_postFxCreateViewTextures();
    RS_bloomSetMemory(post_fx->pixels);
    display_change_count++;
    renderer->display_mode = index;
    for (i = 0; i < renderer->listener_count; i++)
        renderer->listeners[i](name, display_mode->viewport_count, 0);
}

// Draws over a finished view what its display mode asks for: with edges, black bars along its upper and lower edge, else a black layer that makes it darker.
// RS_renderFrame does the first one for each view, RS_renderPass3ViewHud the second one.
void RS_renderDrawSorted(Renderer *renderer, int view, Viewport *viewport, int edges)
{
    const DisplayMode *mode = &renderer->display_modes[renderer->display_mode];
    const DisplayModeViewport *place = &mode->viewports[view];
    float edge;

    switch (edges) {
    case 1:
        if (!place->has_edges)
            break;
        edge = mode->edge;
        if (edge > 0.0f) {
            Material material;
            RS_memClear(&material, sizeof(Material));
            material.kind = MATERIAL_KIND_PLAIN;
            material.color.a = 255;
            material.flags = MATERIAL_TWO_SIDED;
            RS_materialPrepareDraw(0);
            RS_materialSetupDraw(&material, &render_state->white, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
            GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
            GXClearVtxDesc();
            GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
            GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);

            // One bar along the upper edge and one along the lower.
            GXBegin(PRIMITIVE_QUADS, 0, 8);
            RS_writePosition(-1.0f, 1.0f, -100.0f);
            RS_writePosition(1.0f, 1.0f, -100.0f);
            RS_writePosition(1.0f, 1.0f - edge, -100.0f);
            RS_writePosition(-1.0f, 1.0f - edge, -100.0f);
            RS_writePosition(-1.0f, -1.0f + edge, -100.0f);
            RS_writePosition(1.0f, -1.0f + edge, -100.0f);
            RS_writePosition(1.0f, -1.0f, -100.0f);
            RS_writePosition(-1.0f, -1.0f, -100.0f);
        }
        break;
    case 0:
        if (place->darkness) {
            Color color;
            color.r = 0;
            color.g = 0;
            color.b = 0;
            color.a = place->darkness;
            RS_viewportFill(viewport, &color, 0, 0, 1);
        }
        break;
    }
}

// Makes the object that has the passes and display modes of the renderer.
Renderer::Renderer(ScreenMode *screen_mode)
{
    RS_memClear(this, sizeof(Renderer));
    display_mode = DISPLAY_MODE_NONE;
    mode = screen_mode;
    main_renderer = this;
}

// Adds a display mode and returns its index. RS_displayModeSetFrame and those after it then set it up.
int RS_displayModeAdd(Renderer *renderer, const char *name)
{
    u8 index = renderer->display_mode_count++;
    DisplayMode *mode = &renderer->display_modes[index];
    RS_gsysStrcpy(mode->name, name);
    mode->aspect = 1.0f;
    return index;
}

// Sets the size of the whole picture of a display mode, and how many black lines are above and below it.
void RS_displayModeSetFrame(Renderer *renderer, int mode, int width, int height, int border_top, int border_bottom, int flags)
{
    DisplayMode *display_mode = &renderer->display_modes[mode];
    display_mode->width = width;
    display_mode->height = height;
    display_mode->border_top = border_top;
    display_mode->border_bottom = border_bottom;
    display_mode->flags = flags;
}

// Sets how much a display mode is stretched afterwards, so that the camera can correct it.
void RS_displayModeSetAspect(Renderer *renderer, int mode, float aspect)
{
    renderer->display_modes[mode].aspect = aspect;
}

// Sets how high the bar at each edge of a view is, for views with has_edges: 1 is half of the view.
void RS_displayModeSetEdge(Renderer *renderer, int mode, float edge)
{
    renderer->display_modes[mode].edge = edge;
}

// Adds the place of a view to a display mode, in pixels.
void RS_displayModeAddViewport(Renderer *renderer, int mode, int x, int y, int width, int height)
{
    DisplayMode *display_mode = &renderer->display_modes[mode];
    DisplayModeViewport *viewport = &display_mode->viewports[display_mode->viewport_count++];
    viewport->x = x;
    viewport->y = y;
    viewport->width = width;
    viewport->height = height;
    viewport->darkness = 0;
    viewport->has_edges = 0;
}

// Adds something that is drawn over the finished picture of a display mode, for example the bar between two views.
void RS_displayModeAddOverlay(Renderer *renderer, int mode, Viewport *viewport, DisplayModeDraw draw)
{
    DisplayMode *display_mode = &renderer->display_modes[mode];
    DisplayModeOverlay *overlay = &display_mode->overlays[display_mode->overlay_count++];
    overlay->viewport = viewport;
    overlay->draw = draw;
}

// Adds a function that is called whenever the display mode changes.
void RS_renderAddDisplayModeListener(Renderer *renderer, DisplayModeListener listener)
{
    renderer->listeners[renderer->listener_count++] = listener;
}

// Takes a function of RS_renderAddDisplayModeListener away again.
void RS_renderRemoveDisplayModeListener(Renderer *renderer, DisplayModeListener listener)
{
    for (unsigned int i = 0; i < renderer->listener_count; i++) {
        if (renderer->listeners[i] == listener) {
            for (unsigned int next = i + 1; next < renderer->listener_count; next++, i++)
                renderer->listeners[i] = renderer->listeners[next];
            renderer->listener_count--;
            return;
        }
    }
}

// Tells in which parts the picture is drawn: 0 to 0 is all at once, 1 to 2 the upper and then the lower half.
void RS_renderGetStripRange(Renderer *renderer, u8 *first, u8 *last)
{
    if (renderer->has_strips) {
        *first = 1;
        *last = 2;
    } else {
        *first = *last = 0;
    }
}

// Uses another display mode until RS_renderPopDisplayMode. -1 and 0 keep the settings that are used now.
void RS_renderPushDisplayMode(Renderer *renderer, const char *name, float far_distance, float height_angle, const FogSettings *fog,
    const CameraEffects *effects)
{
    if (far_distance == -1.0f)
        far_distance = renderer->far_distance;
    if (height_angle == -1.0f)
        height_angle = renderer->height_angle;
    if (!fog)
        fog = renderer->fog;
    if (!effects)
        effects = renderer->effects;

    DisplayModeUse *use = &renderer->uses[++renderer->use_index];
    use->far_distance = far_distance;
    use->height_angle = height_angle;
    use->fog = fog;
    use->effects = effects;
    RS_gsysStrcpy(use->name, name);
    RS_renderApplyDisplayMode(renderer, name, far_distance, height_angle, fog, effects);
}

// Goes back to the display mode before RS_renderPushDisplayMode.
void RS_renderPopDisplayMode(Renderer *renderer)
{
    DisplayModeUse *use = &renderer->uses[--renderer->use_index];
    RS_renderApplyDisplayMode(renderer, use->name, use->far_distance, use->height_angle, use->fog, use->effects);
}

// Uses another display mode and forgets all that were used before. All parameters have to be set here.
void RS_renderSetDisplayMode(Renderer *renderer, const char *name, float far_distance, float height_angle, const FogSettings *fog,
    const CameraEffects *effects)
{
    DisplayModeUse *use = &renderer->uses[0];
    use->far_distance = far_distance;
    use->height_angle = height_angle;
    use->fog = fog;
    use->effects = effects;
    RS_gsysStrcpy(use->name, name);
    renderer->use_index = 0;
    RS_renderApplyDisplayMode(renderer, name, far_distance, height_angle, fog, effects);
}

// Whether the display mode can change now: not while the TV is still kept black after the last change. The parameters are never used.
int RS_renderCanChangeDisplayMode(Renderer *, const char *)
{
    return !RS_frameQueueIsBlack();
}

// Draws the overlays of the display mode after all views of a strip are drawn.
void RS_renderStripDone(Renderer *renderer, unsigned char strip)
{
    DisplayMode *mode = &renderer->display_modes[renderer->display_mode];
    for (unsigned int i = 0; i < mode->overlay_count; i++) {
        DisplayModeOverlay *overlay = &mode->overlays[i];
        Viewport *viewport = overlay->viewport;
        if (viewport) {
            RS_viewportSetPixelFormat(viewport, renderer->pixel_format);
            if (RS_viewportPush(viewport, strip, 0))
                overlay->draw(overlay, strip);
            RS_viewportPop(viewport);
        } else {
            overlay->draw(overlay, strip);
        }
    }
}

// Sets whether RS_renderDrawSorted draws the bars at the edges of a view.
void RS_renderSetViewEdges(Renderer *renderer, int view, int has_edges)
{
    DisplayMode *mode = &renderer->display_modes[renderer->display_mode];
    mode->viewports[view].has_edges = has_edges;
}

// Sets how dark a view is: 0 as it is, 255 black.
void RS_renderSetViewDarkness(Renderer *renderer, int view, int darkness)
{
    DisplayMode *mode = &renderer->display_modes[renderer->display_mode];
    mode->viewports[view].darkness = darkness;
}

// Adds a function to one of the passes in which a picture is drawn. An exclusive one replaces those that were added before until
// RS_renderUnregisterPass.
void RS_renderRegisterPass(Renderer *renderer, int pass, int is_exclusive, RenderPassDraw draw)
{
    RenderPass *added = &renderer->passes[pass][renderer->pass_use_counts[pass]++];
    added->is_exclusive = is_exclusive;
    added->draw = draw;
}

// Takes back the last RS_renderRegisterPass of a pass.
void RS_renderUnregisterPass(Renderer *renderer, int pass)
{
    renderer->pass_use_counts[pass]--;
}

// Calls one function of a pass, and returns whether it is the last one.
inline int RS_callPass(const Renderer *renderer, int pass, int i, int view, Viewport *viewport, ViewCamera *camera)
{
    const RenderPass *passes = renderer->passes[pass];
    if (passes[i].draw)
        passes[i].draw(view, viewport, camera);
    return passes[i].is_exclusive;
}

// Calls the functions of a pass, the last one that was added first, up to one that is exclusive.
void RS_renderRunPass(Renderer *renderer, int pass, int view, Viewport *viewport, ViewCamera *camera)
{
    for (int i = renderer->pass_use_counts[pass] - 1; i >= 0 && !RS_callPass(renderer, pass, i, view, viewport, camera); i--)
        ;
}
