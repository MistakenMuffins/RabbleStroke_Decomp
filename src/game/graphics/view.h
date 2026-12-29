#ifndef VIEW_H
#define VIEW_H

#include "shading/texture_priority.h"
#include "math/vector.h"
#include "graphics/viewport.h"

// Two planes, as the functions with paired numbers want them: backwards. A place is in front of a plane if its dot product with the normal plus the distance is
// above 0.
struct PlanePair {
    float distances[2];
    float z[2]; // of their normals
    float y[2];
    float x[2];
};

// The sides of what a camera sees, for RS_sphereInView.
struct ViewPlanes {
    PlanePair sides[2];
    Vec3 far_normal; // of the plane behind which nothing is drawn
    float far_distance;
};

// The camera of a view (0x434 bytes), not one of the game's CAMERA classes.
struct ViewCamera {
    ViewCamera() NAMED(RS_cameraCtor);

    Vec3 draw_position; // the position that the picture is drawn from
    Vec3 position; // the same for what is in view, see below
    // From here on the first one of each two is what the picture is drawn with, and the second one is what decides what is in view. RS_cameraUpdate
    // copies the first to the second, but not while keeps_volume is set.
    Vec3 forward[2]; // the way that it looks
    Vec3 side[2]; // the axis that points sideways in the picture
    Vec3 up[2]; // the axis that points up in the picture
    int has_height_angle; // height_angle decides how much it sees, else view_angle
    float view_angle; // in degrees: from the left to the right edge of the picture
    float height_angle; // from the lower to the upper edge
    float side_slope; // how far to the side it sees at a distance of 1
    float up_slope; // the same up and down
    float top; // these four are used with has_fixed_sides
    float bottom;
    float left;
    float right;
    float distance_factor; // distances count this many times as much: less when the camera sees a small angle or has many pixels
    float distance_factor_squared; // the square of distance_factor
    float aspect_scale; // aspect is the viewport's times this
    float aspect; // width of the picture / height
    float near_distance; // nothing nearer than this is drawn
    float far_distance; // nor anything further away; copied to ModelManager::far_distance
    float unk_9c; // always 0.2, never read
    float unk_a0; // always 5.5, never read
    unsigned char unk_a4[0x184 - 0xa4];
    Matrix34 facing_matrix[2]; // from the camera to the world: a flat thing drawn with it faces the camera
    Matrix34 view_matrix[2]; // from the world to the camera
    float projection[4][4];
    float inverse_projection[4][4];
    int corner_count; // how many of the next ones are used: 5
    Vec3 corners[8]; // of what it sees
    Vec3 plane_normals[6]; // the sides of what it sees: 0 is far away, then the four around it
    float plane_distances[6];
    ViewPlanes planes; // the same planes
    // The same planes in the camera's own axes, for RS_viewContainsSphere. The four around it go through the camera, and left and right are alike, as are up and down: so two
    // numbers are enough for each pair.
    float seen_far_distance; // far_distance, below 0
    float seen_x_plane_x; // of their normals
    float seen_y_plane_y;
    float seen_x_plane_z;
    float seen_y_plane_z;
    float pixels_side; // this and the next one: how many pixels something of size 1 has at a distance of 1, negative; for the size of the impostors
    float pixels_up;
    int keeps_volume; // 1: position and the second ones of forward to view_matrix stay as they are, so what is in view does, too
    int has_fixed_sides; // what it sees doesn't get wider with the distance: it goes from left to right and from bottom to top. UNUSED: always 0
    CameraEffects effects;
    CameraEffects saved_effects; // since RS_cameraSaveEffects
    unsigned char extra_motion_blur_scale; // these two are added to those of effects
    unsigned char extra_motion_blur_bias;
    unsigned char has_saved_effects;
    unsigned char unk_42f;
    int are_effects_locked; // nothing changes them
};

struct Viewport;

enum { VIEW_COUNT = 2, SECONDARY_VIEW_COUNT = 4 };

// What a view draws models for. An animated model keeps its matrices for each of them apart, under a number from RS_animViewAllocate.
enum {
    ANIM_VIEW_MODEL = 0, // the model itself
    ANIM_VIEW_REFLECTION = 1, // the picture of its reflection
    ANIM_VIEW_SIMPLE_SHAPE = 2, // as one of the simple shapes, late
    ANIM_VIEW_COUNT = 3
};

struct View {
    unsigned char hide_count; // 0: it is shown, see RS_viewHide
    unsigned char index; // in ViewTable::views
    unsigned char is_main; // it is one of the game's own views, not a secondary one
    unsigned char has_own_anim_views; // else it shares anim_views with one of the game's views
    ViewCamera *camera;
    Viewport *viewport;
    unsigned char anim_views[ANIM_VIEW_COUNT]; // by ANIM_VIEW_...; copied to ModelManager::anim_views
    unsigned char unk_f;
};

// All views.
struct ViewTable {
    View views[VIEW_COUNT + SECONDARY_VIEW_COUNT]; // first those of the game: one for each half of a split screen
    unsigned char unk_60; // 1, never read
    unsigned char count; // of the game's views that are in use
    unsigned char secondary_count; // the same for the others
};

struct ModelShade;
struct ModelPicture;

// What other parts of the game add to be called while a picture is drawn. The ground, for example, finds out this way what falls on it.
typedef void (*LightCallback)(const Vec3 *center, float radius); // for each light with a place that is added to a frame
typedef void (*ShadowCallback)(const Vec3 *center, float radius, ModelShade *shade); // for each shadow of a model
typedef void (*ReflectionCallback)(const Vec3 *place, float radius, ModelPicture *picture); // for each reflection of a model

// Two pictures of a bright spot, which stay in the graphics chip's memory.
struct ShineTextures {
    TextureObject textures[2]; // "phong" and "blinn", after the two ways to work out a bright spot; the materials with MATERIAL_OTHER_SHINE have the second one
    unsigned short size; // how wide and high they are
};

// The six pictures of what is around, which shiny things reflect, and the picture of a ball that reflects them, which is what the
// materials use.
struct EnvironmentMap {
    void *ball; // the commands that draw it
    unsigned int ball_size; // how many bytes that are
    TextureObject texture; // the picture of the ball
    void *pixels; // of that picture
    TextureObject *pictures[6]; // that are used now
    TextureObject level_textures[6]; // of the files envMap/lft and so on
    TextureObject *level_pictures[6]; // the ones from before, while own_pictures is used
    TextureObject own_pictures[6];
    int has_own_pictures;
    Viewport *viewport; // where the ball is drawn
};

// Made once at the start (0x6c bytes); holds the state of the renderer.
struct ShadingState {
    int frame_count;
    float time; // starts again at the beginning of a level
    float frame_time; // how long the last frame took
    EnvironmentMap *environment;
    ShineTextures *shine;
    unsigned short light_map_size; // how wide and high the pictures of the light sets and that of the environment are
    unsigned char light_set; // "default", see RS_lightSetCreate
    unsigned char unk_17;
    int is_drawing; // from the start of RS_renderFrame until the cameras are updated for the next one
    unsigned int light_callback_count;
    LightCallback light_callbacks[4];
    unsigned int shadow_callback_count;
    ShadowCallback shadow_callbacks[4];
    unsigned int reflection_callback_count;
    ReflectionCallback reflection_callbacks[4];
    int unk_58; // the first parameter of RS_init; never read
    unsigned char dither_strength; // how strong the dither texture is, 0: not used at all (RS_ditherAddStage)
    int is_material_reset; // whether drawing without a material is set up
    float bump_scale; // how strong the bump maps of all materials are now; 1 but for a level's tiles and for some things that are far away
    unsigned char unk_68[0x6c - 0x68];

    void RS_init(int unk_r4, int light_map_size) NAMED(RS_shadingInit); // unk_r4: 3
    ShadingState(int unk_r4, int light_map_size);
};

// The place of a view in the picture.
struct DisplayModeViewport {
    unsigned short x;
    unsigned short y;
    unsigned short width;
    unsigned short height;
    unsigned char has_edges; // black bars are drawn along its upper and lower edge, see RS_renderDrawSorted
    unsigned char darkness; // 255: black
};

struct DisplayModeOverlay;
typedef void (*DisplayModeDraw)(DisplayModeOverlay *overlay, unsigned char strip);

// Drawn over the finished picture.
struct DisplayModeOverlay {
    Viewport *viewport; // or 0
    DisplayModeDraw draw;
};

// DisplayMode::flags
enum {
    DISPLAY_ANTIALIASING = 1, // the graphics chip only has room for 264 lines then, so the picture is drawn in two halves
    DISPLAY_LOW = 2, // in one half with fewer lines instead. An overlay stretches it
    DISPLAY_NO_PICTURE = 4, // there is no memory for ScreenMode::picture
    DISPLAY_PICTURE = 8 // there is
};

// How the picture is drawn, for example "game_nrm_1vp" for the game with one view.
struct DisplayMode {
    char name[35];
    unsigned char viewport_count;
    DisplayModeViewport viewports[VIEW_COUNT]; // one for each view
    unsigned char flags; // DISPLAY_...
    unsigned char unk_39;
    unsigned short width;
    unsigned short height;
    unsigned short border_top; // black lines above the picture
    unsigned short border_bottom;
    unsigned char unk_42[2];
    float aspect;
    float edge; // how much of each view its edges take, for DisplayModeViewport::has_edges
    unsigned char overlay_count;
    unsigned char unk_4d[3];
    DisplayModeOverlay overlays[4];
};

// A display mode in use.
struct DisplayModeUse {
    char name[0x24]; // DisplayMode::name
    float far_distance;
    float height_angle;
    const FogSettings *fog;
    const CameraEffects *effects;
};

// view: -1 in a pass that isn't for one view; the others are 0 where there is none.
typedef void (*RenderPassDraw)(int view, Viewport *viewport, ViewCamera *camera);

// One function of a pass.
struct RenderPass {
    RenderPassDraw draw; // or 0
    unsigned char is_exclusive; // the ones that were added before are not called
    unsigned char unk_5[3];
};

enum { RENDER_PASS_COUNT = 5, DISPLAY_MODE_NONE = 255 };

// Called before and after a display mode is set.
typedef void (*DisplayModeListener)(const char *name, int view_count, int is_before);

// Has the passes in which a picture is drawn, and the display modes.
struct Renderer {
    unsigned char display_mode_count;
    unsigned char unk_1[3];
    DisplayMode display_modes[16]; // all there are
    unsigned char display_mode; // the one in use, or DISPLAY_MODE_NONE
    unsigned char has_strips; // the picture is drawn in two halves
    unsigned char unk_706[2];
    int pixel_format; // PIXELS_...
    float height_angle; // these are the settings of the display mode in use
    float far_distance;
    const FogSettings *fog;
    const CameraEffects *effects;
    unsigned char is_last_view; // the picture is complete after this view
    unsigned char use_index; // the last one of uses
    unsigned char unk_71e[2];
    DisplayModeUse uses[3]; // a stack: RS_renderPushDisplayMode adds one
    unsigned char pass_use_counts[RENDER_PASS_COUNT]; // how many of the next ones are used in each pass
    unsigned char unk_7c1[3];
    RenderPass passes[RENDER_PASS_COUNT][4]; // the last one is called first
    unsigned char listener_count;
    unsigned char unk_865[3];
    DisplayModeListener listeners[2];
    ScreenMode *mode;

    Renderer(ScreenMode *screen_mode) NAMED(Renderer__ctor);

    const char *RS_getDisplayModeName() const { return display_modes[display_mode].name; }
    int RS_isLastView() const { return is_last_view != 0; }
    void RS_setLastView(bool is_last) { is_last_view = is_last; }
};

// Whether the picture is drawn in two halves.
inline int RS_hasStrips(const Renderer *renderer) { return renderer->has_strips ? 1 : 0; }

// What the drawing of a frame keeps.
struct Rendering {
    unsigned short copy_height; // 456: how many lines the copy of the picture has room for, see RS_postFxAllocCopyBuffer
    unsigned char is_european; // the console has the European video modes, so 50 or 60 Hz can be chosen
    unsigned char is_progressive; // as it was chosen before the game started
    unsigned char is_60hz; // the same
    unsigned char is_standard_mode; // neither progressive mode nor 60 Hz was chosen
    unsigned char shown_views; // a bit for each view that is drawn
    unsigned char unk_7;
    ScreenMode *mode;
    Renderer *renderer;
    FogSettings no_fog; // the standard for display modes: all 0
    CameraEffects no_effects;
};

struct MaterialList;
struct ModelShade;
struct TextureFile;
struct WaterShader; // the shader of the water, see water_shader.h

extern "C" {

extern ViewTable view_table;
extern View *current_view; // the view that is drawn now, or 0
void RS_viewportAddColor(Viewport *viewport, const Color *color); // adds a color to all of it
extern ShadingState *shading_state;
extern Renderer *main_renderer;
extern const Vec3 box_points[13]; // where the points of RS_boxDistanceToCamera are in a box: 0 to 1 on each axis
extern Rendering rendering_state;

int RS_displayModeAdd(Renderer *renderer, const char *name); // returns its index, for the next ones
void RS_displayModeSetFrame(Renderer *renderer, int mode, int width, int height, int border_top, int border_bottom, int flags);
void RS_displayModeSetAspect(Renderer *renderer, int mode, float aspect);
void RS_displayModeSetEdge(Renderer *renderer, int mode, float edge); // how much of each view its edges take
void RS_displayModeAddViewport(Renderer *renderer, int mode, int x, int y, int width, int height);
void RS_displayModeAddOverlay(Renderer *renderer, int mode, Viewport *viewport, DisplayModeDraw draw); // viewport can be 0
void RS_renderAddDisplayModeListener(Renderer *renderer, DisplayModeListener listener);
void RS_renderRemoveDisplayModeListener(Renderer *renderer, DisplayModeListener listener);
void RS_renderGetStripRange(Renderer *renderer, u8 *first, u8 *last); // 1 and 2 if the picture is drawn in two halves, else 0
void RS_renderApplyDisplayMode(Renderer *renderer, const char *name, float far_distance, float height_angle, const FogSettings *fog,
    const CameraEffects *effects);
void RS_renderSetDisplayMode(Renderer *renderer, const char *name, float far_distance, float height_angle, const FogSettings *fog,
    const CameraEffects *effects); // forgets the ones before
void RS_renderStripDone(Renderer *renderer, unsigned char strip); // draws the overlays
void RS_renderSetViewEdges(Renderer *renderer, int view, int has_edges); // sets DisplayModeViewport::has_edges, in the display mode that is in use
void RS_renderSetViewDarkness(Renderer *renderer, int view, int darkness); // makes a view darker, up to 255: black
void RS_renderRunPass(Renderer *renderer, int pass, int view, Viewport *viewport, ViewCamera *camera);
void RS_renderDrawSorted(Renderer *renderer, int view, Viewport *viewport, int edges);
extern WaterShader *water_shader;
float RS_cameraGetDepth(ViewCamera *camera, float distance); // the depth that something this far away gets, see there
extern int current_view_number; // the index of the view that is drawn now, or -1
extern unsigned char lbl_800A0D4F; // the last byte of current_view_number
extern Matrix34 model_view_matrix; // the view matrix of the camera that is drawn now

int RS_sphereInView(const Vec3 *center, float radius, const ViewPlanes *planes); // returns whether a sphere is in view
int RS_fxIsSphereVisible(const Vec3 *center, float radius, float max_distance); // whether a sphere is in one of the views and not further away

View *RS_viewGet(int view);
View *RS_viewAllocSecondary(int view); // finds a free one that is not one of the game's, and gives it the settings of this one; below 0: of none
void RS_viewFreeSecondary(View *view); // removes one that is not one of the game's
// These set the effects of a camera.
void RS_cameraSetMotionBlur(ViewCamera *camera, u8 scale, u8 bias); // both 0: none
void RS_cameraSetDepthOfField(ViewCamera *camera, u8 blurriness, float distance, float width); // width 0: none
void RS_cameraSetOverexposure(ViewCamera *camera, Color color); // black: none
void RS_cameraSetColorCorrection(ViewCamera *camera, signed char r, signed char g, signed char b); // all 0: none
unsigned int RS_viewGetCount();
void RS_viewTableInit();
void RS_viewSetCount(int count);
void RS_viewSetCurrent(int view);
void RS_viewClearCurrent();
void RS_cameraSetAspectScale(ViewCamera *camera, float scale);
void RS_cameraSetFov(ViewCamera *camera, float height_angle); // in degrees
void RS_cullingVolumeFixedSides(ViewCamera *camera); // RS_cullingVolume for has_fixed_sides
void RS_cameraCalcPixelScale(ViewCamera *camera, Viewport *viewport); // works out pixels_side and pixels_up
void RS_cameraLockEffects(ViewCamera *camera, int are_effects_locked);
void RS_cameraSetExtraMotionBlur(ViewCamera *camera, u8 scale, u8 bias); // motion blur that is added to the other one
void RS_viewHide(int view, int is_shown); // hides or shows it; it is shown if it was shown as often as hidden
int RS_viewIsShown(int view);
void RS_cameraReset(ViewCamera *camera);
void RS_cameraUpdate(ViewCamera *camera, Viewport *viewport); // works out everything that depends on its place and view angle
void RS_cullingVolume(ViewCamera *camera); // works out the sides of what it sees
// The nearest camera of the game's views: the square of its distance, and the distance itself (with its zoom: RS_camerasGetNearestZoomedDistance in effect.h).
// RS_camerasGetNearestZoomedDistanceSquared corrects for its zoom.
float RS_camerasGetNearestDistanceSquared(const Vec3 *place);
float RS_camerasGetNearestZoomedDistanceSquared(const Vec3 *place);
float RS_camerasGetNearestDistance(const Vec3 *place);
// Where a place is on the screen: x and y from -1 to 1. Returns its depth, or 0 if it has none. is_seen: the place is as the camera sees it, not in the
// world. copy: which one of ViewCamera::view_matrix.
float RS_cameraProject(ViewCamera *camera, Vec3 *result, const Vec3 *place, int is_seen, int copy);
float RS_cameraUnproject(ViewCamera *camera, Vec3 *result, const Vec3 *screen_place, int is_direction, int copy); // the other way round
void RS_viewportSetScissor(Viewport *viewport, int, float x, float y, float width, float height); // draws only in this part of it, from 0 to 1. The second parameter isn't used
void RS_viewportClearScissor(Viewport *viewport); // in all of it again
// Whether the TV is not kept black. It uses neither of its parameters.
int RS_renderCanChangeDisplayMode(Renderer *renderer, const char *name);
void RS_cameraSaveEffects(ViewCamera *camera); // keeps its effects
void RS_cameraRestoreEffects(ViewCamera *camera); // and gives them back
void RS_cameraSetMatrix(ViewCamera *camera, Matrix34 matrix); // moves and turns it to where this matrix puts it
void RS_cameraSetClip(ViewCamera *camera, float near_distance, float far_distance); // what is nearer or further away isn't drawn; -1 keeps what it is
void RS_landscapeSetViewportVisible(unsigned char view, int is_visible); // hides or shows the ground in a view, and counts how often
void RS_screenTintSet(int view, const Color *color); // a color over the whole picture
void RS_screenTintFlash(int view, const Color *color, float seconds); // one that fades away in this time, if there is none that does already

void RS_viewportSetWritesColor(Viewport *viewport, bool writes_color); // if it changes
void RS_viewportSetWritesAlpha(Viewport *viewport, bool writes_alpha); // if it changes
void RS_shadingResetMaterial(ShadingState *renderer); // sets up drawing without a material, if it is not yet
void RS_shadingRegisterLightCallback(ShadingState *renderer, LightCallback function); // adds one to light_callbacks
void RS_shadingUnRegisterLightCallback(ShadingState *renderer, LightCallback function); // removes it
void RS_shadingCallLightCallbacks(ShadingState *renderer, const Vec3 *center, float radius); // calls all of them
void RS_shadingRegisterShadowCallback(ShadingState *renderer, ShadowCallback function); // these three: the same for shadow_callbacks
void RS_shadingUnRegisterShadowCallback(ShadingState *renderer, ShadowCallback function);
void RS_shadingCallShadowCallbacks(ShadingState *renderer, const Vec3 *center, float radius, ModelShade *shade);
void RS_shadingRegisterReflectionCallback(ShadingState *renderer, ReflectionCallback function); // and these for reflection_callbacks
void RS_shadingUnRegisterReflectionCallback(ShadingState *renderer, ReflectionCallback function);
void RS_shadingCallReflectionCallbacks(ShadingState *renderer, const Vec3 *place, float radius, ModelPicture *picture);
void RS_lineSetupDraw(); // sets up drawing lines in one color
void RS_lineDraw(const Vec3 *from, const Vec3 *to, u8 r, u8 g, u8 b); // draws a line in the world
// Gives it six other pictures, in the order left, front, right, back, top and bottom, until RS_environmentMapPop.
void RS_environmentMapPush(EnvironmentMap *environment, TextureFile **files);
void RS_environmentMapPop(EnvironmentMap *environment);
EnvironmentMap *RS_environmentMapCreate(u16 size, int steps, int format); // makes one; size: of the picture of the ball, steps: how round the ball is
void RS_environmentMapDraw(EnvironmentMap *environment, Matrix34 camera, const Color *color); // draws the ball as this camera sees it, for the materials
void RS_environmentMapFree(EnvironmentMap *environment);
void RS_ditherLoadMatrix(ViewCamera *camera); // before a view is drawn: has the dither texture lie over the picture as this camera sees it
void RS_lightsUseNone(); // the materials are drawn without lights
void RS_viewportPushFog(Viewport *viewport, int type, float start, float end, const Color *color); // uses this fog until RS_viewportPopFog
void RS_viewportPopFog(Viewport *viewport);
// What is drawn from here on writes how much it glows into the alpha of the picture. all_glows: only if there is a targeting display, whatever the
// settings of the level say. goes_on: after RS_bloomPause.
void RS_bloomBegin(Viewport *viewport, int all_glows, int goes_on);
void RS_bloomPause(Viewport *viewport); // what is drawn doesn't write it any more, until RS_bloomBegin; for a part of the sky
void RS_portalFxSetMatrix(Matrix34 matrix); // keeps the inverse of a matrix for the effects of the portals, once in 64 frames
void RS_depthStateSetPlane(float depth); // what is drawn from now on all has this depth, until RS_depthStateReset
void RS_depthStateReset(); // the depth is as usual again
// Adds a light for this frame that shines in all directions, with FRAME_LIGHT_... in flags. view: or ALL_VIEWS.
void RS_lightAddPoint(unsigned char light_set, int flags, const Color *color, const Vec3 *position, float size, int view);
extern unsigned char level_light_sets; // the bits of the light sets that shine on the level: LIGHT_SET_FIRST, and that of the portals
int RS_materialPrepareDraw(int material_flags); // sets up the lights and the state that materials with these flags need
// These two say how strong bump maps are from now on, by the matrices that they move the pictures of the light with.
void RS_gfxLoadBumpMatrices(float scale);
void RS_gfxSetBumpScale(int always, float scale); // calls the first one if the scale is another one, or always
void RS_lightsUseForSphere(const Vec3 *center, int is_in_world, float radius); // turns the lights on that reach a sphere; is_in_world: else in the camera's own axes
void RS_lightsUseGlobal(void); // turns only those on that shine on everything
void RS_modelRaiseTexturePriorities(TexturePriorities *priorities, MaterialList *materials, float size); // their textures are drawn this large
int RS_waterShaderHasReflections(WaterShader *water); // whether models are reflected in the water
int RS_waterShaderGetReflectionAlpha(WaterShader *water); // how well one sees them there
const Color *RS_waterShaderGetSpecularColor(WaterShader *water); // the color of the light on the water
int RS_landscapeHasWater(); // whether the ground of the level has water

// What a map of squares on the ground needs to find those that a view sees; the corners are ViewCamera::corners in squares.
int RS_viewCountSteps(float square_size, float far_distance); // how many steps of a square's size are enough for the sides of a view and for its far end
float RS_hullGetCornerTangent(const Vec3 *corners, const Vec3 *outline, const int *ends); // the tangent of half the angle that the outline has at the first corner, which is the camera
void RS_hullFromPoints(const Vec3 *corners, Vec3 *outline, int *ends, int count);
// The sides of what the view sees, as planes: for each one how high it is above the square of the camera, and how much higher from one column or row to
// the next. floor_count of them are below the view, ceiling_count above it.
void RS_mapPlanesFromShape(const Vec3 *corners, int column, int row, int *floor_count, int *ceiling_count, float *offsets, float *column_steps, float *row_steps,
    int count);

ScreenMode *RS_screenGet(); // the one that is used
void RS_screenSetBrightness(ScreenMode *mode, float brightness); // ScreenMode::brightness
void RS_viewportDrawColor(Viewport *viewport, const Color *color, int blend); // fills a viewport with a color

}

// These two: whether a camera sees something of a sphere in the world.
inline int RS_viewSeesSphere(const ViewCamera *camera, const Sphere &sphere)
{
    return RS_sphereInView(&sphere.center, sphere.radius, &camera->planes);
}

inline int RS_viewSeesSphere(const ViewCamera *camera, const Vec3 &center, float radius)
{
    return RS_sphereInView(&center, radius, &camera->planes);
}

inline ShadingState::ShadingState(int unk_r4, int light_map_size)
{
    shading_state = this;
    RS_init(unk_r4, light_map_size);
}

// The same by the planes of the camera alone.
inline int RS_isSphereInView(const Sphere &sphere, const ViewPlanes &planes)
{
    return RS_sphereInView(&sphere.center, sphere.radius, &planes);
}

// Whether one of the views is drawn now.
inline bool RS_isViewDrawn()
{
    return current_view != 0;
}

#endif
