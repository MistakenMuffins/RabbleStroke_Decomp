#ifndef LEVEL_SELECT_H
#define LEVEL_SELECT_H

// The menu in which a level is chosen. It also shows the crafts that can be used in the level.

#include "characters/character.h"
#include "globals.h"
#include "graphics/image.h"
#include "level_data/level_data.h"
#include "levels/level_numbers.h"
#include "models/model.h"
#include "audio/narrator.h"
#include "objects/object.h"
#include "main/saved_game.h"
#include "stdlib.h"
#include "shading/texts.h"
#include "shading/texture_priority.h"
#include "menus/tween.h"
#include "math/vector.h"

struct FElevelSelect;
struct FElevelSelectAnimCamera;
struct FElevelSelectAnimRing;
struct FElevelSelectAnimTable;
struct ViewCamera;
struct Viewport;

// Fades the light of the menus' 3D scene: its ambient color, the color of the lamp and the angles that it comes from. The colors
// change from the first to the second one. The angles change the other way, which looks like a mistake of the game.
struct LightFade {
    Color ambient_colors[2];
    Color light_colors[2];
    LightAngles angles[2];
    float position; // 0 to 1
    float speed; // 1 / how long it takes in seconds
    float delay;
};

// Where the control stick or the cross is held, as MenuControls has it.
enum { MENU_LEFT = 1, MENU_RIGHT = 2, MENU_UP = 4, MENU_DOWN = 8 };

// The controller, as the menu with the levels uses it.
struct MenuControls {
    int controller;
    int direction; // MENU_...; only in the frame in which it counts: at first, and then every half second
    int held_direction; // as long as it is held
    float repeat_time; // until it counts again
    int is_c_stick_held;
};

// Which medal a level has, as the menu shows it. Those after the first one are in the order of the pictures.
enum { LEVEL_MEDAL_NONE, LEVEL_MEDAL_BRONZE, LEVEL_MEDAL_SILVER, LEVEL_MEDAL_GOLD, LEVEL_MEDAL_FINAL, LEVEL_MEDAL_COUNT = 4 };

// The name of a level at the lower edge, with its medal and arrows on both sides.
struct LevelName {
    float fade; // from -1 to 0 on its way out, from 0 to 1 on its way in
    int ways; // WAY_...: arrows for them
    int shown_ways; // where there are two arrows for one place, they take turns
    TextImage image;
    Vec2 left; // these two: a little beside the ends of the text, for the medals and arrows; -1 to 1
    Vec2 right;
    unsigned char medal; // LEVEL_MEDAL_...
    unsigned char is_one_sided; // all ways are on the same side: then their arrows are drawn on both sides
};

enum { ARROW_LEFT, ARROW_UP, ARROW_COUNT };

// The names of two levels: one comes while the other one goes. The tween is their opacity.
struct LevelNames : FElevelSelectFade {
    LevelName names[2];
    float turn_time; // 0 to 1 second
    float fade; // of the arrows, like that of a name
    IMGextended medals[LEVEL_MEDAL_COUNT];
    IMGextended arrows[ARROW_COUNT];

    LevelNames() NAMED(LevelNames__ctor);
    ~LevelNames();
};

// In menu_button_pictures. The C-stick has three pictures, one after the other.
enum { BUTTON_PICTURE_Y, BUTTON_PICTURE_A, BUTTON_PICTURE_C_STICK, BUTTON_PICTURE_COUNT = BUTTON_PICTURE_C_STICK + 3 };

enum { C_STICK_FRAME_COUNT = 4 }; // it goes through its pictures and back again

// Characters of the texts of this menu that are pictures of buttons.
enum { LETTER_C_STICK = 17, LETTER_BUTTON_A = 18 };

// The title of the menu, and what the C-stick does: it lets the narrator describe the level. The stick in that text moves. The tween is
// their opacity.
struct LevelSelectHelp : FElevelSelectFade {
    TextImage title; // "SelMission"
    TextImage buttons; // "LvlDesc"
    float frame_time; // until the stick shows its next picture
    unsigned int frame;

    LevelSelectHelp() : title(-1, 1), buttons(-1, 1) {}
};

// In state of LevelPrice.
enum { PRICE_NONE, PRICE_TOO_HIGH, PRICE_CAN_BUY, PRICE_ASKS_YES, PRICE_ASKS_NO };

// Says how many medals a bonus level costs, and asks whether to buy it. The tween is not used.
struct LevelPrice : FElevelSelectFade {
    int state; // PRICE_...
    int level;
    TextImage price;
    float price_opacity;
    TextImage question;
    float question_opacity;
    int place; // which of the places in level_price_places the texts have

    LevelPrice() : price(-1, 1), question(-1, 1) {}
};

// A model that flickers like a hologram: every few moments its width and its height change a little.
struct HologramCraft {
    Vec2 angles; // its pitch and its yaw, in degrees
    Vec2 size; // width and height; 1 is the normal size
    Vec2 target_size;
    float width_time; // how long a change by 1 takes, in seconds
    float height_time;
    int model; // an instance
    int kind; // its place in level_select_craft_shapes
    unsigned char is_available; // green instead of red
    unsigned char alpha;
};

struct CraftModel {
    const char *name;
    int model; // an instance
};

enum { HOLOGRAM_CRAFT_COUNT = 12 }; // how many crafts FElevelSelectCrafts has room for

// The crafts that can be used in a level, as holograms. The tween is their opacity.
struct FElevelSelectCrafts : FElevelSelectFade {
    HologramCraft crafts[HOLOGRAM_CRAFT_COUNT];
    int count;
    int has_human; // one of the crafts is a person who walks
    int is_jedi; // he has a light saber: PLAYER_TYPE_LUKE_DAGOBAH or PLAYER_TYPE_LUKE_JEDI
    TextImage message;
    unsigned short message_text[512];
    TextImage title;
    CraftModel models[32]; // the last one has no name

    FElevelSelectCrafts() : message(-1, 1), title(-1, 1) {}
    void RS_init() NAMED(FElevelSelectCrafts__RS_init); // loads the models
    void RS_update(float seconds) NAMED(FElevelSelectCrafts__RS_update);
    int RS_show(int level) NAMED(FElevelSelectCrafts__RS_show); // shows the crafts for a level; returns 0 if there are none to choose
    void RS_addCraft(int craft, int is_available) NAMED(FElevelSelectCrafts__RS_addCraft);
    void RS_draw(Viewport *viewport) NAMED(FElevelSelectCrafts__RS_draw); // draws them
    void RS_drawCraft(Viewport *viewport, int craft, float x, float y) NAMED(FElevelSelectCrafts__RS_drawCraft); // draws one of them
    void RS_free() NAMED(FElevelSelectCrafts__RS_free); // frees the models
    void RS_fadeOut() NAMED(FElevelSelectCrafts__RS_fadeOut); // fades them out
    void RS_clear() NAMED(FElevelSelectCrafts__RS_clear); // none is shown
    const unsigned int *RS_listForLevel(int level) NAMED(FElevelSelectCrafts__RS_listForLevel); // those that can be used in a level: see CRAFT_IS_LOCKED. 0: none
};

enum { CRAFT_LIST_END = 50, CRAFT_COUNT = 50, CRAFT_LIST_SIZE = 64 };

// An entry of the list that FElevelSelectCrafts::RS_listForLevel makes: a craft, and whether the player doesn't have it yet.
enum { CRAFT_NUMBER = 0xffff, CRAFT_FLAGS = 0xffff0000, CRAFT_IS_LOCKED = 0x80000000 };

// How a craft is shown.
struct CraftShape {
    int craft; // a PLAYER::PLAYER_TYPE; CRAFT_LIST_END: the end of the list
    const char *model_name;
    float x; // where it is drawn, next to its place
    float y;
    float z;
    float scale;
};

// A loaded file with the animation of a pilot.
struct PilotAnimationFile {
    union {
        int animation_offset; // from the start of the file; it is in the file, so the place has to be worked out at run time
        unsigned char bytes[4]; // as long as necessary
    };
};

struct FElevelSelectPilot : R3Object, SIMAhandler {
    float frame_now; // of its animation

    FElevelSelectPilot(int type) : R3Object(type), SIMAhandler(this) {}
    virtual void RS_delete();
    void RS_init(int model, int animation) NAMED(FElevelSelectPilot__RS_init);
    virtual void RS_update();
};

// Part of a panel.
struct PanelLook {
    float opacity;
    float brightness; // of the noise
    float next_brightness; // where it goes
    float brightness_time; // until it goes elsewhere, in seconds
    unsigned char frame; // UNUSED: counts from 0 to 3
    float flash; // 0 to 1, now and then. UNUSED: only flash_color is made from it
    float flash_speed; // per second; 0: no flash
    float zoom; // of the second color texture of the movie: mostly 1, else somewhat less; these three as for the brightness
    float next_zoom;
    float zoom_time;

    PanelLook() NAMED(PanelLook__ctor);
};

// One of the pictures that the projector shows.
struct FElevelSelectProjectorPanel : R3Object {
    int is_flat; // 0: it is turned around the projector and to the camera, else it lies flat
    Vec2 angles; // around the vertical axis and up, in degrees
    Vec2 place; // from the middle, in panels
    Vec2 size; // 0 to 1; it grows and falls back a little while it appears
    Vec2 position; // where it is, if it lies flat
    int picture; // of a level: which one of the movie; -1: none
    Vec3 *point_buffers[4]; // they take turns, as the graphics chip may still read the last one
    Vec3 *points; // the one for this frame
    Color *color_buffers[4]; // the same for the points' colors
    Color *colors;
    unsigned char buffer; // which one is next
    int has_textures;
    TextureObject textures[3];
    Color noise_color; // for the noise over the picture: another one in each frame
    Color light_color; // white; alpha: the opposite of the noise's
    Color flash_color; // UNUSED: it is worked out, but nothing is drawn with it
    Matrix34 noise_matrix; // where the noise is taken from its texture
    float strength; // factor for opacity
    int is_closing; // it fades away. UNUSED: always 0
    int video; // the movie with the pictures of all levels; -1: none
    u8 video_columns; // how many pictures it has next to each other, and below each other
    u8 video_rows;
    ScreenImage *alpha_image; // the projector's: it lies over all panels together
    Vec2 alpha_scale;
    PanelLook look;

    FElevelSelectProjectorPanel(int type) : R3Object(type) {}

    void RS_setSize(float width, float height)
    {
        size.values[0] = width;
        size.values[1] = height;
    }

    void RS_init(int video, int is_flat) NAMED(FElevelSelectProjectorPanel__RS_init);
    virtual void RS_update();
    virtual void RS_draw(int mode);
    static void RS_initShared() NAMED(FElevelSelectProjectorPanel__RS_initShared); // makes what all panels share: the commands that draw their grid, and the noise
    virtual void RS_delete();
    void RS_setPlace(float x, float y) NAMED(FElevelSelectProjectorPanel__RS_setPlace); // sets its place
    static void RS_freeShared() NAMED(FElevelSelectProjectorPanel__RS_freeShared); // frees that again
};

struct ProjectorCell {
    unsigned char level; // 255: none
    unsigned char picture; // of the level: which one of the movie
};

// Which ways there is a level to go to.
enum { WAY_LEFT = 1, WAY_RIGHT = 2, WAY_UP = 4, WAY_DOWN = 8 };

// Shows a part of a map of levels, three times three panels around the place that is chosen. The tween is its opacity.
struct FElevelSelectProjector : FElevelSelectFade {
    int video; // the movie with the pictures of all levels; -1: none
    ProjectorCell *cells; // row after row
    int column_count;
    int row_count;
    int shown_column; // the panels have the levels of the cells around this one
    int shown_row;
    float column; // the place that is shown now
    float row;
    int from_column;
    int from_row;
    int next_columns[2]; // where to go
    int next_rows[2];
    int next_count;
    float progress; // 0 to 1, on the way to the first of them
    unsigned int panels[3][3]; // handles, row after row
    ScreenImage alpha_image; // "PanelAlphaRect"
    FElevelSelectFade size; // how far the panels have grown

    ~FElevelSelectProjector()
    {
        RS_imageFree(&alpha_image);
        RS_textureFree(&alpha_image);
    }

    // These three are inline here, and also functions of their own.
    void RS_free() NAMED(FElevelSelectProjector__RS_free); // frees what it has
    void RS_forgetVideo() NAMED(FElevelSelectProjector__RS_forgetVideo); // the movie with the pictures is gone
    void RS_showAt(int new_column, int new_row) NAMED(FElevelSelectProjector__RS_showAt); // shows a place of the map at once
    void RS_init(int video) NAMED(FElevelSelectProjector__RS_init); // makes the panels
    void RS_update(float seconds) NAMED(FElevelSelectProjector__RS_update);
    // WAY_...: where there are levels that can be chosen. at_next, here and below: 0: from what it shows now, 1: from where it will stop.
    int RS_getWays(int at_next) NAMED(FElevelSelectProjector__RS_getWays);
    void RS_setMapSize(int column_count, int row_count) NAMED(FElevelSelectProjector__RS_setMapSize); // makes an empty map; 0: none
    void RS_showLevel(int level) NAMED(FElevelSelectProjector__RS_showLevel); // shows the place of a level at once
    void RS_setMapLevel(int column, int row, int level, int picture) NAMED(FElevelSelectProjector__RS_setMapLevel); // puts a level on the map
    int RS_moveBy(int columns, int rows) NAMED(FElevelSelectProjector__RS_moveBy); // goes on from where it is or will be; returns 0 if it can't
    int RS_moveTo(int column, int row) NAMED(FElevelSelectProjector__RS_moveTo); // goes to this place; -1: the one that it has
    int RS_getLevel(int at_next) NAMED(FElevelSelectProjector__RS_getLevel); // the level that it shows; -1: none
    void RS_getPlace(int *column, int *row, int at_next) NAMED(FElevelSelectProjector__RS_getPlace); // the place that it shows
    int RS_findLevel(int level, int *column, int *row) NAMED(FElevelSelectProjector__RS_findLevel); // where a level is; returns 0 if it isn't there
    FElevelSelectProjectorPanel *RS_getPanel(int column, int row) NAMED(FElevelSelectProjector__RS_getPanel);
    int RS_getLevelNear(int columns, int rows) NAMED(FElevelSelectProjector__RS_getLevelNear); // the level that far from the one that it shows; -1: none
    int RS_canGoToLevel(int level) NAMED(FElevelSelectProjector__RS_canGoToLevel); // whether a level can be chosen
    int RS_canPlayLevel(int level) NAMED(FElevelSelectProjector__RS_canPlayLevel); // whether a level can be played: not if it has to be bought first
    void RS_draw() NAMED(FElevelSelectProjector__RS_draw); // draws it
    void RS_getLastPlace(int *column, int *row) NAMED(FElevelSelectProjector__RS_getLastPlace); // where it is, or will be when it has stopped
};

// The projector for one player: it stands in the middle of a ring.
struct FElevelSelectPrRing : R3Object, FElevelSelectProjector {
    Vec3 light_direction;

    FElevelSelectPrRing(int type) : R3Object(type) {}

    FElevelSelectProjector &RS_projector() { return *this; }
    void RS_init(int video) NAMED(FElevelSelectPrRing__RS_init);
    virtual void RS_update();
    virtual void RS_delete();
    void RS_free() NAMED(FElevelSelectPrRing__RS_free); // frees what it has
    virtual void RS_draw(int mode);
    void RS_setLightDirection(float x, float y) NAMED(FElevelSelectPrRing__RS_setLightDirection); // where its light comes from: angles in degrees
    void RS_forgetVideo() NAMED(FElevelSelectPrRing__RS_forgetVideo); // the movie is gone
};

// In buy_state of FElevelSelect: the player is asked whether to buy the level.
enum { BUY_NOT_ASKED, BUY_NO, BUY_YES };

enum { ANIM_RING_COUNT = 8 };

// The menu with the levels.
struct FElevelSelect {
    LightFade *light;
    FElevelSelectProjector *projector;
    LevelNames *names;
    LevelSelectHelp *help;
    LevelPrice *price;
    FElevelSelectFade *pilots;
    FElevelSelectCrafts *crafts;
    int table_handle; // these two: -1: not found yet
    int ring_handles[ANIM_RING_COUNT];
    int is_closing; // everything fades out
    int is_closed;
    int went_back; // 0: a level was chosen
    MenuControls *controls;
    int video; // the movie with the pictures of all levels; -1: none
    int can_buy; // the level that is shown is for sale, and the player has enough medal points for it
    unsigned char buy_state; // BUY_...
    unsigned char is_choosing_craft; // the level is chosen already
    float speech_delay; // until the level is described
    int was_level_won; // FRONTEND_LEVEL_WON
    int skips_hangar; // not 0: sets FRONTEND_SKIPS_HANGAR

    FElevelSelect() NAMED(FElevelSelect__ctor);
    virtual ~FElevelSelect();
    virtual void RS_start() = 0; // makes its objects
    virtual void RS_end() NAMED(FElevelSelect__RS_end); // deletes them
    virtual int RS_update(float seconds) NAMED(FElevelSelect__RS_update); // returns whether the menu is over
    virtual void RS_close() NAMED(FElevelSelect__RS_close); // starts to fade everything out
    virtual void RS_draw(Viewport *viewport, ViewCamera *camera) NAMED(FElevelSelect__RS_draw);
    virtual void RS_control(float seconds) NAMED(FElevelSelect__RS_control); // does what the player wants
    virtual void RS_makeMap() = 0; // puts the levels on the map of the projector

    int RS_getChoice(int &level, int &level_part) NAMED(FElevelSelect__RS_getChoice); // the level and its first part, 0; returns 0 if no level was chosen
    void RS_init(const char *movie_name) NAMED(FElevelSelect__RS_init); // what both menus share; the movie has the pictures of all levels
    inline void RS_fadeOut(); // everything
    int RS_getLevel() NAMED(FElevelSelect__RS_getLevel); // that is shown, or will be when the projector has stopped
    void RS_updateBuying(float) NAMED(FElevelSelect__RS_updateBuying); // asks whether to buy a level, and does it
    inline void RS_describe(int level); // what the next one does
    int RS_speakDescription(int level) NAMED(FElevelSelect__RS_speakDescription); // -1: only stops the last one. Returns whether there is one
    const char *RS_getSpeech(int level) NAMED(FElevelSelect__RS_getSpeech); // the name of that sound, or 0
    FElevelSelectAnimTable *RS_getTable() NAMED(FElevelSelect__RS_getTable); // these two look for the object at first
    FElevelSelectAnimRing *RS_getAnimRing(int ring) NAMED(FElevelSelect__RS_getAnimRing); // 0: there is none
};

struct FElevelSelectCoop : FElevelSelect {
    FElevelSelectCoop() {}
    virtual void RS_start() NAMED(FElevelSelectCoop__RS_start);
    virtual int RS_update(float seconds) NAMED(FElevelSelectCoop__RS_update);
    virtual void RS_makeMap() NAMED(FElevelSelectCoop__RS_makeMap);

    inline int RS_getStartLevel(); // the level that is shown at first; -1: none
};

enum { MAP_RING_COUNT = 3 };

struct FElevelSelectCampaign : FElevelSelect {
    int ring; // the one that was in front
    int chosen_ring; // the one that comes to the front: 0 is the left one
    float turn; // 0 to 1: on the way from the one to the other
    int map_ring_handles[MAP_RING_COUNT]; // of FElevelSelectPrRing: each has a part of the map
    FElevelSelectFade tween; // of how high the rings are

    FElevelSelectCampaign() {}
    virtual void RS_start() NAMED(FElevelSelectCampaign__RS_start);
    virtual void RS_end() NAMED(FElevelSelectCampaign__RS_end);
    virtual int RS_update(float seconds) NAMED(FElevelSelectCampaign__RS_update);
    virtual void RS_close() NAMED(FElevelSelectCampaign__RS_close);
    virtual void RS_draw(Viewport *viewport, ViewCamera *camera) NAMED(FElevelSelectCampaign__RS_draw);
    virtual void RS_control(float seconds) NAMED(FElevelSelectCampaign__RS_control);
    virtual void RS_makeMap() NAMED(FElevelSelectCampaign__RS_makeMap);

    FElevelSelectPrRing *RS_getRing(int ring) NAMED(FElevelSelectCampaign__RS_getRing); // 0: it is gone
    int RS_getRingLevel() NAMED(FElevelSelectCampaign__RS_getRingLevel); // the level that the chosen ring shows
    inline int RS_addRingWays(int ways); // adds those to the rings next to the chosen one, if there is a level to choose
};

// The ring with a handle, or 0 if it is gone.
inline FElevelSelectPrRing *RS_getPrRing(int handle)
{
    R3Object *object = RS_handleToObject(handle);

    if (object)
        return (FElevelSelectPrRing *)object;
    return 0;
}

// Something of the briefing room that moves: its animation follows the tween.
struct FElevelSelectAnim : R3Object, SIMAhandler, FElevelSelectFade {
    FElevelSelectAnim(int type) : R3Object(type), SIMAhandler(this) {}

    FElevelSelectFade &RS_tween() { return *this; }
    virtual void RS_delete();
};

struct FElevelSelectAnimRing : FElevelSelectAnim {
    FElevelSelectAnimRing(int type) : FElevelSelectAnim(type) {}
    virtual void RS_update();
    void RS_init(L3Dobject *l3d_obj, const NodeNames *node_names) NAMED(FElevelSelectAnimRing__RS_init);
};

// Which part of the table it is: each is an object of its own.
enum { TABLE_MAIN, TABLE_LIT, TABLE_LIGHT_RING, TABLE_PART_COUNT };

struct FElevelSelectAnimTable : FElevelSelectAnim {
    int part; // TABLE_...
    int part_handles[TABLE_PART_COUNT]; // of all parts, only for the main one
    int unk_198; // always 1
    int is_light_on;
    float flicker_time; // until the light goes on or off

    FElevelSelectAnimTable(int type) : FElevelSelectAnim(type) {}
    void RS_init(L3Dobject *l3d_obj) NAMED(FElevelSelectAnimTable__RS_init);
    virtual void RS_update();
    void RS_initPart(int part) NAMED(FElevelSelectAnimTable__RS_initPart); // sets one of its parts up
    FElevelSelectAnim *RS_getPart(int part) NAMED(FElevelSelectAnimTable__RS_getPart); // one of its parts, or 0
};

// The camera of the briefing room: it is where the animation of its model has the camera.
struct FElevelSelectAnimCamera : R3Object {
    AstHandler *animation;
    AnimationSet animations; // only one
    Matrix34 camera_matrix;
    char *move_name; // of its only animation: the name of its model and "_move"

    FElevelSelectAnimCamera(int type) : R3Object(type) {}
    void RS_init(L3Dobject *l3d_obj) NAMED(FElevelSelectAnimCamera__RS_init);
    static FElevelSelectAnimCamera *RS_getCamera() NAMED(FElevelSelectAnimCamera__RS_getCamera); // the camera of the briefing room
    virtual void RS_delete();
    virtual void RS_update() NAMED(FElevelSelectAnimCamera__RS_update);
    void RS_applyToViews() NAMED(FElevelSelectAnimCamera__RS_applyToViews); // puts the cameras of all views there
};

extern "C" {

extern ScreenImage screen_noise_image; // "ScreenNoise"
extern unsigned char projector_light_set; // the light set "fePanels" for the ring; 0: none
extern void *panel_draw_commands; // the commands that draw a panel's grid
extern unsigned int panel_draw_commands_size; // how many bytes they take
// These three are in halves of the screen:
extern float level_craft_row_offset; // how far the two rows of crafts are above and below their middle
extern float level_crafts_middle_y; // how far the middle of the crafts is above that of the screen
extern float level_craft_column_distance; // the distance between two crafts of a row

extern const Color glow_clear_color; // black, and nothing can be seen through it: clears the opacity of the picture
extern FElevelSelect *active_level_select; // the menu while it is on
extern const Color briefing_first_ambient_color; // these six: the light of the briefing room, at first and later
extern const Color briefing_first_light_color;
extern const LightAngles briefing_first_light_angles;
extern const Color briefing_ambient_color;
extern const Color briefing_light_color;
extern const LightAngles briefing_light_angles;
extern const Color menu_text_color; // of texts and arrows
extern const Color arrow_shadow_color; // black, for the shadows of the arrows
extern ScreenImage menu_button_pictures[BUTTON_PICTURE_COUNT]; // BUTTON_PICTURE_...
extern Color price_answer_blink_color_a; // these two: color 2 of LevelPrice::question blinks between them; probably that is the answer that is chosen
extern Color price_answer_blink_color_b;
extern unsigned int level_craft_list[CRAFT_LIST_SIZE]; // the crafts for a level, up to CRAFT_LIST_END
extern const Vec2 level_price_places[3]; // the places for the texts of LevelPrice: at the left, in the middle and at the right
extern const CraftShape level_select_craft_shapes[]; // how each craft is shown
extern const char *const briefing_pilot_model_names[4]; // the models of the pilots
extern const char *level_text_name; // the second part of the last one that was looked for
extern const char *level_text_prefixes[2]; // what the names of the levels' texts begin with: for two players and for one

void RS_lightFadeSet(LightFade *fade, const Color *ambient_color, const Color *light_color, const LightAngles *angles); // sets the light at once
// Starts to change it.
void RS_lightFadeStart(LightFade *fade, const Color *ambient_color, const Color *light_color, const LightAngles *angles, float duration, float delay);
void RS_lightFadeUpdate(LightFade *fade, float seconds);
void RS_lightFadeGetValues(const LightFade *fade, Color *ambient_color, Color *light_color, LightAngles *angles); // mixes the values
void RS_menuControlsInit(MenuControls *controls);
bool RS_menuControlsBuyPressed(MenuControls *controls); // whether A was pressed; also as RS_menuControlsChoosePressed
bool RS_menuControlsChoosePressed(MenuControls *controls);
bool RS_menuControlsBackPressed(MenuControls *controls); // the same for B
bool RS_menuControlsBothTriggersHeld(MenuControls *controls); // whether L and R are both down
bool RS_menuControlsCStickMoved(MenuControls *controls); // whether the C-stick has just been pushed to its edge
bool RS_menuControlsAreOff(MenuControls *controls); // always false: nothing turns the controls off
void RS_menuControlsUpdate(MenuControls *controls, float seconds);

int RS_speechIsPlaying(); // whether the narrator speaks

void RS_levelSelectPilotsInit(FElevelSelectFade *pilots); // makes the pilots; the parameter is not used
void RS_levelSelectPilotsFree(FElevelSelectFade *pilots); // these two do nothing
void RS_levelSelectPilotsUpdate(FElevelSelectFade *pilots, float seconds);

const Text *RS_levelSelectGetLevelName(int level); // the text with a level's name
// Sets up a text of the menu. place: 0: at the corner. color: 0: white. shadow: 1 or 2: how large. letters: 0: those of the text.
void RS_menuTextSetUp(TextImage *image, const Text *text, const Vec2 *place, float size, const Color *color, int shadow, const u16 *letters);
void RS_levelSelectLoadButtons(); // loads the pictures of the buttons and puts them into the font
void RS_levelSelectFreeButtons();
void RS_levelNamesUpdate(LevelNames *names, float seconds);
// Shows another level; below 0: none. place: 0: at the left, 1: in the middle, 2: at the right.
void RS_levelNamesShow(LevelNames *names, int level, unsigned int ways, int place);
void RS_levelNamesDrawMedalsAndArrows(LevelNames *names, Viewport *viewport); // draws medals and arrows
void RS_levelNamesInit(LevelNames *names); // loads the pictures
void RS_levelNamesFree(LevelNames *names);
void RS_levelNamesHideArrows(LevelNames *names, int is_hidden); // hides or shows the arrows
void RS_levelSelectHelpInit(LevelSelectHelp *help);
void RS_levelSelectHelpUpdate(LevelSelectHelp *help, float seconds);
void RS_levelSelectHelpFree(LevelSelectHelp *help); // does nothing
int RS_levelPriceShow(LevelPrice *price, int level, int place); // shows what a level costs; returns whether it can be bought now
const Text *RS_levelSelectFindText(const char *name); // finds a text of this menu
void RS_levelPriceInit(LevelPrice *price);
void RS_levelPriceFree(LevelPrice *price); // does nothing
void RS_levelPriceUpdate(LevelPrice *price, float seconds);
void RS_levelPriceAsk(LevelPrice *price, int is_yes); // asks whether to buy it: which answer is chosen

extern const NodeNames briefing_table_node_names; // for all parts of the table
extern const NodeNames briefing_ring_node_names; // for the rings

void FElevelSelectProjector__RS_free(FElevelSelectProjector *projector); // frees what it has
void FElevelSelectProjector__RS_forgetVideo(FElevelSelectProjector *projector); // the movie with the pictures is gone
void FElevelSelectProjector__RS_showAt(FElevelSelectProjector *projector, int column, int row); // it shows this place at once
void FElevelSelectPrRing__RS_init(FElevelSelectPrRing *ring, int video); // sets it up

}

// The same as RS_menuTextSetUp for a text by its name.
inline void RS_showMenuText(TextImage *image, const char *name, const Vec2 *place, float size, const Color *color, int shadow, const u16 *letters)
{
    RS_menuTextSetUp(image, RS_levelSelectFindText(name), place, size, color, shadow, letters);
}

// Frees what it has.
inline void FElevelSelectProjector::RS_free()
{
    FElevelSelectProjectorPanel::RS_freeShared();
    FElevelSelectProjector::RS_setMapSize(0, 0);
}

// It shows a place of its map at once.
inline void FElevelSelectProjector::RS_showAt(int new_column, int new_row)
{
    next_count = 0;
    progress = 1.0f;
    from_column = new_column;
    from_row = new_row;
    column = new_column;
    row = new_row;
}

// The movie with the pictures of the levels is gone.
inline void FElevelSelectProjector::RS_forgetVideo()
{
    video = -1;
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++)
            FElevelSelectProjector::RS_getPanel(column, row)->video = -1;
    }
}

// Sets up one of the things that move in the briefing room from the level data; also as FElevelSelectAnimRing::RS_init.
inline void RS_initMenuAnim(FElevelSelectAnim *anim, L3Dobject *l3d_obj, const NodeNames *node_names)
{
    Transform &transform = anim->RS_changeTransform();
    L3Dcommon *common = l3d_obj->RS_getCommon();

    RS_l3dGetTransform(&transform, l3d_obj);
    RS_objectAddType(anim, GRP_HARMLESS);
    RS_objectAddType(anim, GRP_DRAW_IN_TGT_COMP);
    anim->node_names = node_names;
    RS_objectSetModelByName(anim, common->vrml, 0, INSTANCE_NO_EXTRA);
    RS_tweenStart(&anim->RS_tween(), 0.0f, 0.0f, 0.0f, 0.0f);
    anim->RS_applyTransform();
}

// Makes another part of the table and returns its handle.
inline int RS_makeTablePart(int type, int part)
{
    FElevelSelectAnimTable *table = new FElevelSelectAnimTable(type);

    table->RS_initPart(part);
    return table->handle;
}

// What both menus do to close.
inline void FElevelSelect::RS_fadeOut()
{
    if (!is_closing) {
        is_closing = 1;
        RS_tweenGoTo(projector, 0.0f, 0.5f, 0.0f);
        RS_tweenGoTo(&RS_getTable()->RS_tween(), 0.0f, 1.0f, 0.0f);
        RS_tweenGoTo(crafts, 0.0f, 0.5f, 0.0f);
        RS_timeOfDayInit();
    }
}

inline void FElevelSelect::RS_describe(int level)
{
    const char *speech = RS_getSpeech(level);

    RS_speechQueueClear();
    RS_speechStop();
    if (speech)
        RS_speechQueueAdd(speech, 64, 0, 255, 0.0f);
}

inline int FElevelSelectCampaign::RS_addRingWays(int ways)
{
    if (chosen_ring > 0) {
        int level = RS_getRing(chosen_ring - 1)->RS_projector().RS_getLevel(1);

        if (level >= 0 && RS_getRing(chosen_ring - 1)->RS_projector().RS_canGoToLevel(level))
            ways |= WAY_LEFT;
    }
    if (chosen_ring < MAP_RING_COUNT - 1) {
        int level = RS_getRing(chosen_ring + 1)->RS_projector().RS_getLevel(1);

        if (level >= 0 && RS_getRing(chosen_ring + 1)->RS_projector().RS_canGoToLevel(level))
            ways |= WAY_RIGHT;
    }
    return ways;
}

// The level after the last one if that was won, else the last one itself.
inline int FElevelSelectCoop::RS_getStartLevel()
{
    if (was_level_won) {
        switch (current_saved_game.profiles[current_saved_game.profile].coop_level) {
        case LEVEL_NUMBER_COOP_01_DS1: return LEVEL_NUMBER_COOP_02_ISON;
        case LEVEL_NUMBER_COOP_02_ISON: return LEVEL_NUMBER_COOP_03_HOTH;
        case LEVEL_NUMBER_COOP_03_HOTH: return LEVEL_NUMBER_COOP_04_MAW;
        case LEVEL_NUMBER_COOP_04_MAW: return LEVEL_NUMBER_COOP_05_RAZOR;
        case LEVEL_NUMBER_COOP_05_RAZOR: return LEVEL_NUMBER_COOP_06_KOTHLIS;
        case LEVEL_NUMBER_COOP_06_KOTHLIS: return LEVEL_NUMBER_COOP_07_ACADEMY;
        case LEVEL_NUMBER_COOP_07_ACADEMY: return LEVEL_NUMBER_COOP_08_BESPIN;
        case LEVEL_NUMBER_COOP_08_BESPIN: return LEVEL_NUMBER_COOP_09_ENDOR;
        case LEVEL_NUMBER_COOP_09_ENDOR: return LEVEL_NUMBER_COOP_10_DS2;
        }
    }
    return current_saved_game.profiles[current_saved_game.profile].coop_level;
}

#endif
