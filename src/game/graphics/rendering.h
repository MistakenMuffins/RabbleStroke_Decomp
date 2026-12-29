#ifndef RENDERING_H
#define RENDERING_H

// What the drawing of a frame uses from all the other parts of the game, as far as they have no header of their own.

#include "hud/hud_switches.h"
#include "cutscene/cs_game.h"
#include "asteroids/asteroid_field.h"
#include "console.h"
#include "globals.h"
#include "weapons/laser.h"
#include "shading/layered_fog.h"
#include "levels/level.h"
#include "main/message_box.h"
#include "hud/pause.h"
#include "graphics/view.h"
#include "shading/glow.h"

// Kept when the console is restarted.
struct RestartState {
    unsigned int checksum; // of all the rest: RS_restartStateGetChecksum
    char text[32]; // RESTART_TEXT
    unsigned char is_language_set; // the game was restarted, and this is from before that: so the language is known, too
    unsigned char is_progressive; // progressive mode has been chosen
    unsigned char language; // LANGUAGE_...
    unsigned char unk_27;
};

// Collects what glows in a picture of its own, blurs it and adds it to the picture; RS_bloomBegin starts that and RS_bloomEnd ends it.
struct GlowPass {
    unsigned char has_target_computer; // a targeting display is on: then what is drawn glows by its alpha, whatever the settings say
    unsigned char target_mode; // goes into the alpha that RS_bloomAddStages writes, in the bits above the five of the glow
    unsigned char is_running;
    unsigned char has_picture; // the blurred picture is ready to be added
    int sources; // GLOW_...: what is drawn now writes into the alpha of the picture
    BloomSettings *settings; // GAMElevel::bloom
    unsigned short width; // of the view, and half and a quarter of it
    unsigned short height;
    unsigned short half_width;
    unsigned short half_height;
    unsigned short quarter_width;
    unsigned short quarter_height;
    TextureObject textures[2];
    Viewport *viewport; // for the smaller one
    void *pixels;
    unsigned char unk_60[0x64 - 0x60];
};

// The mode of an object's RS_draw, which RS_objectDrawAllOfType hands on. DRAW_LIGHTS is another one.
enum {
    DRAW_PREPARE = 0, // before the views: shadows, reflections and other pictures that are needed for them
    DRAW_NORMAL = 1,
    DRAW_SEE_THROUGH = 2, // after what is solid: what one can see through
    DRAW_FLAT_FIGURES = 4, // the pictures of the figures that are far away
    DRAW_BOMB_PICTURE = 7 // for the picture of a targeting display from above
};

extern "C" {

// Light sets, one bit for each. Lights are added to some of them, and what is drawn uses one.
enum { LIGHT_SET_FIRST = 1 }; // the bit of the first set, which the level starts with
extern unsigned char global_light_set; // the bit of the set "GlobalsOnly"
extern unsigned char scene_light_sets; // that and LIGHT_SET_FIRST

extern GlowPass *current_bloom;

RestartState *RS_restartStateGet(); // the only one
void OSSetProgressiveMode(int is_on);
void OSSetEuRgb60Mode(int is_on);
float RS_frameQueueGetFrameTime(); // how many seconds the game goes on for its next picture

void RS_renderDefineDisplayModes(Renderer *renderer);
int RS_renderDetectTvFormat(); // finds out how the picture is sent to the television, and returns its SCREEN_FORMAT_...
void RS_renderPreView(int view, View *extra_view); // draws the picture for a targeting display of this view
// The passes of a frame; view: -1 in those that aren't for one view.
void RS_renderPass0PerViewPrep(int view, Viewport *viewport, ViewCamera *camera);
void RS_renderPass1(int view, Viewport *viewport, ViewCamera *camera);
void RS_renderPass2Scene(int view, Viewport *viewport, ViewCamera *camera);
void RS_renderPass3ViewHud(int view, Viewport *viewport, ViewCamera *camera);
void RS_renderPass4ScreenHud(int view, Viewport *viewport, ViewCamera *camera);
void RS_splitBarDrawGrey(DisplayModeOverlay *overlay, unsigned char strip);
void RS_splitBarDrawBlack(DisplayModeOverlay *overlay, unsigned char strip);
void RS_letterboxDrawHardAntialiased(DisplayModeOverlay *overlay, unsigned char strip); // stretches the low picture of the hard letterbox
void RS_letterboxDrawSoftAntialiased(DisplayModeOverlay *overlay, unsigned char strip); // draws that of the soft one between its black lines

// ShadingState, prerender/ and shading/
void RS_scatteringUpdate(); // before a frame is drawn: fills the textures of the light scattering again if something has changed
Color *RS_scatteringGetLightColor(); // the color that the sun's light has after its way through the air
void RS_lightsSetScatteringColor(const Color *color); // gives a color to all lights that have FRAME_LIGHT_SCATTERED
void RS_shadingResetChanCtrl(int always); // turns the color channels off, if they are on or always
void RS_gfxSetSwapTables(int tables); // sets up the swap tables of the stages, a bit for each
// These three are for RS_shadingStartFrame.
void RS_renderStateStartFrame(); // sets up what stays the same for all materials
void RS_lightsNextBuffer(); // takes the next buffer for the lights
void RS_volumetricFogsStartFrame(); // no volumetric fogs in any view yet
void RS_impostorsRunCommand(int command, int unk_r4); // IMPOSTORS_... for each part of the scene; the second one isn't used
void RS_bloomDraw(Viewport *viewport); // adds the blurred picture
void RS_bloomSetMemory(void *pixels); // makes the textures there; 0: none
// Adds the stages that write how much a material glows into the alpha of the picture. kind: GLOW_... ignores_alpha: not from the alpha that the stages
// before gave, but the same everywhere.
void RS_bloomAddStages(StageCounters *counters, int kind, int ignores_alpha);
void RS_bloomDrawSquare(); // sends a square over the whole picture, with a texture
void RS_bloomSetupDraw(); // sets up the vertices for it
void RS_postInstanceRenderViewport(int view); // draws the simple shapes
void RS_volumetricFogsDraw(int view);
void RS_pointTestsUpdateView(int view); // goes on with the tests whether a point can be seen
void RS_shadingAdvanceTime(ShadingState *renderer, int moves, float frame_time); // moves: 0 while the game stands still
void RS_shadingStartFrame(ShadingState *renderer); // before a frame
void RS_shadingBeginView(ShadingState *renderer, int view); // before and after a view
void RS_shadingEndView(ShadingState *renderer, int view);
TextureObject *RS_postFxGetMotionBlurTexture(); // the one of the first view: PictureMemory::motion_blur_textures
void RS_lightsUseGlobalForMatrix(Matrix34 view_matrix, int view); // only the lights that shine on everything, for a view with a matrix of its own
void RS_lightSetsUpdateDirections(Matrix34 view_matrix, int view); // gives each light set the direction of its first light that shines from far away
void RS_bloomEnd(Viewport *viewport, int is_left_out); // is_left_out: nothing is added to the picture
void RS_postFxDraw(int view); // changes the finished picture as its camera says, see CameraEffects
void RS_shadowsUpdateLight(); // finds which way the light shines that the shadows come from
void RS_impostorsCalcScreenPixels(int view); // works out impostor_screen_pixels

// world/, objects and effects
void RS_laserShotsDraw(int only_frees); // after the last view, or with only_frees, it gives the memory of the display lists back
void RS_debugTextStartFrame(); // starts the text for the developers again at the top
void RS_modelsStartFrame(void); // before a frame is drawn
void RS_portalFxCopyPicture(Viewport *viewport); // copies the picture for the effects of the portals
void RS_aiSharedFindViewRight(AIshared *shared); // works out which way is to the right in the picture, on flat ground
void RS_figurePicturesDraw(int is_target_computer); // draws the flat pictures of far figures (figure_pictures.h); 1: only those for the target computer
void RS_vegetationDrawSolid();
void RS_vegTypesDraw(int is_alpha); // draws the small plants: what is solid of them, or what one can see through
void RS_landscapeDraw();
void RS_portalsDrawRooms(int view); // this and the next two are of the portals
void RS_portalsDrawShadows(int view);
void RS_portalsDrawMirrorDepth(int view);
void RS_landscapeDrawShadowsAndWater();
void RS_vegetationDrawTransparent();
void RS_modelsDrawWaiting(); // draws what one can see through of the models, the farthest first
void RS_modelShadesDrawOnObjects(int view); // draws the shadows that fall on GRP_FX_SHADOW_RECEIVER
void RS_volumetricShadowsDraw(); // draws their sides into the alpha of the picture,
void RS_volumetricShadowsDarken(); // and then makes it darker where they are
void RS_fxDraw();
void RS_screenTintDraw(int view); // see RS_screenTintSet
void RS_wireframesClearLate(); // wireframes wait from now on
void RS_wireframesDrawLate(); // draws those that wait
void RS_bombsDraw(int mode); // DRAW_...
void RS_laserImagesDrawOfType(int type); // draws all objects of a type that RS_laserImageDraw draws
void RS_stunTrailsDraw();
void RS_targetDisplayDraw(TargetDisplaySwitch *display_switch, int player); // draws a player's targeting display; display_switch: target_display_switch, here and below
View *RS_hudPreView(TargetDisplaySwitch *display_switch, int player); // the view from above for a targeting display that shows where a bomb falls, or 0
int RS_portalRenderCullViews(); // the views that see what is outside of the rooms, one bit for each; all of them where there are no rooms
void RS_landscapeUpdateViews(int views); // these two prepare what each of these views sees
void RS_vegetationStartFrame(int views);
void RS_modelShadesDrawTextures();
void RS_modelReflectionsRender();
void RS_portalsUpdateLightmaps();
void RS_landscapeWaterUpdateWaves();
void RS_landscapeMakeVertices();
void RS_vegetationUpdateLight();
void RS_figurePicturesClear();
void RS_fxDrawOverlays(int view);
void RS_modelsUseView(); // takes over what the models need from current_view
void fn_7F227FAC(); // after views were drawn; empty

}

#endif
