#ifndef FRONTEND_H
#define FRONTEND_H

// The menus of the game: their objects, the main menu with its pages, the menus with the levels, the credits, the intro and the music hall.

#include "audio/audio.h"
#include "graphics/image.h"
#include "levels/level.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "main/saved_game.h"
#include "data/sha1.h"
#include "player/stats.h"
#include "graphics/viewport.h"

struct OBJfrontend : R3Object {
    unsigned char number; // which model it is, of those that RS_getModelNames gives
    signed char hidden; // -1: it isn't drawn, 0: it is
    unsigned char light_set; // it gets its light from it; 1: the usual one

    OBJfrontend(int type) : R3Object(type) {}
    virtual void RS_draw(int mode) NAMED(OBJfrontend__RS_draw);
    virtual void RS_init(unsigned char number) NAMED(OBJfrontend__RS_init); // number: which model it is
    virtual const char **RS_getModelNames() NAMED(OBJfrontend__RS_getModelNames); // the names of the models
    void RS_setModel(unsigned char new_number); // these two: in frontend_object.h
    void RS_drawInLight(int mode);
    virtual void RS_delete();
};

struct OBJfrontendAnim : OBJfrontend {
    float frame; // where its animation is
    float target_frame; // where that goes to
    unsigned char set; // the page it belongs to: it is only drawn while that is set up (LEVEL_frontend::RS_getSet)
    unsigned char plays_whole; // for FRONTEND_MODEL_VERSUS_KINDS: it plays the whole animation, else only the first 14 frames

    OBJfrontendAnim(int type) : OBJfrontend(type) {}
    float RS_getTime() const { return frame; } // of its animation
    virtual void RS_update() NAMED(OBJfrontendAnim__RS_update); // plays its animation
    virtual void RS_draw(int mode) NAMED(OBJfrontendAnim__RS_draw);
    virtual void RS_init(unsigned char number) NAMED(OBJfrontendAnim__RS_init);
    virtual const char **RS_getModelNames() NAMED(OBJfrontendAnim__RS_getModelNames);
    static OBJfrontendAnim *RS_create(int type) NAMED(OBJfrontendAnim__RS_create);
};

struct OBJfrontendMedal : OBJfrontend {
    float size; // 0 to 1: how far it has grown
    unsigned char is_growing; // it grows until it has its full size, else it shrinks until it is gone

    OBJfrontendMedal(int type) : OBJfrontend(type) {}
    virtual void RS_update() NAMED(OBJfrontendMedal__RS_update); // lets it swing, grow and shrink
    virtual void RS_initWithLight(unsigned char number, unsigned char light_set) NAMED(OBJfrontendMedal__RS_initWithLight); // the same as RS_init, with its light
    static OBJfrontendMedal *RS_create(int type) NAMED(OBJfrontendMedal__RS_create);
};

struct OBJfrontendHelmet : OBJfrontend {
    float target_scale; // the size that it grows or shrinks to

    OBJfrontendHelmet(int type) : OBJfrontend(type) {}
    virtual void RS_update() NAMED(OBJfrontendHelmet__RS_update); // lets it grow or shrink to target_scale, and swing
    virtual void RS_draw(int mode) NAMED(OBJfrontendHelmet__RS_draw);
    virtual void RS_init(unsigned char light_set) NAMED(OBJfrontendHelmet__RS_init); // there is only one helmet: here it is the light, not the number
    static OBJfrontendHelmet *RS_create(int type) NAMED(OBJfrontendHelmet__RS_create);
};

// The lines of a craft that turns, where the players choose theirs.
struct OBJfrontendWireframeModel : R3Object {
    float y_turn_speed; // these two: how fast it turns around the y axis and around the x axis, in degrees per second
    float x_turn_speed;
    float size; // 1: as large as it should be
    float model_scale; // what makes all crafts equally large
    unsigned char player_type; // which craft: a PLAYER::PLAYER_TYPE
    unsigned char state; // WIREFRAME_..., see frontend_object.h
    unsigned char set; // the page it belongs to, as in OBJfrontendAnim

    OBJfrontendWireframeModel(int type) : R3Object(type) {}
    virtual void RS_update() NAMED(OBJfrontendWireframeModel__RS_update); // turns it
    virtual void RS_draw(int mode) NAMED(OBJfrontendWireframeModel__RS_draw);
    virtual void RS_init() NAMED(OBJfrontendWireframeModel__RS_init);
    static OBJfrontendWireframeModel *RS_create(int type) NAMED(OBJfrontendWireframeModel__RS_create);
    virtual void RS_delete();
};

// A level for several players, as the main menu lists it.
struct VersusLevel {
    unsigned char index; // in versus_level_numbers
    unsigned char type; // for VersusGame
    unsigned char unk_2[0x4 - 0x2];
    int crafts[2]; // for each player: a bit for each one that he can choose
};

struct FElevelSelect; // see level_select.h
struct LEVEL_frontend;
struct OBJcredits;
struct Text;

enum { FRONTEND_TEXT_COUNT = 90 };
enum { LETTER_PICTURE_COUNT = 9, FIRST_LETTER_PICTURE = 16 }; // pictures that the font of the menu shows for the letters from 16 on

// A text of the menus and where it goes, 0 to 1 over the whole screen.
struct FrontendMessage {
    const Text *text;
    float x;
    float y;
};

// In FrontendCore::flags.
enum {
    FRONTEND_DONE = 1, // the menu that is on has ended: the level or the next menu starts
    FRONTEND_LEVEL_CHOSEN = 2, // a level was chosen, not another menu
    FRONTEND_LEVEL_WON = 4, // the last level was won. Stays when a menu starts
    FRONTEND_TO_HANGAR = 8, // a level was chosen, and it is not the same one again: the hangar comes next, if there are crafts to choose from (RS_frontendGetHangar)
    FRONTEND_SKIPS_HANGAR = 16, // the level starts without the hangar before it
    FRONTEND_REPLAYS_LEVEL = 32, // the same level is played again, without the hangar
    FRONTEND_KEEPS_BRIGHTNESS = 64 // the picture does not fade out at the end
};

// What the menus share: which one is on and what was chosen in it.
struct FrontendCore {
    FrontendMessage select_mission;
    FrontendMessage unlock_1;
    FrontendMessage unlock_1_single;
    FrontendMessage unlock_2;
    FrontendMessage unlock_2_single;
    FrontendMessage unlock_yes;
    TextImage *texts; // the one of the next two that is used
    TextImage *text_sets[2]; // each FRONTEND_TEXT_COUNT
    int level; // the one that was chosen, 7: none
    unsigned char level_part;
    unsigned char unk_59[0x5c - 0x59];
    int next_menu; // MENU_...: the one that comes when the one that is on ends without a level
    LEVEL_frontend *menu_level; // the level that shows the menus
    unsigned char flags; // FRONTEND_...
    unsigned char unk_65[0x68 - 0x65];
    int last_level; // these two: level and level_part of the last menu, for the next time
    int last_part;
    unsigned char unk_70[0x78 - 0x70];

    FrontendCore() NAMED(FrontendCore__ctor);
    int RS_isLevelChosen() const { return (flags & FRONTEND_LEVEL_CHOSEN) != 0; }
};

// The menus. The numbers are LEVEL_frontend's too (GAMElevel::part).
enum { MENU_MAIN, MENU_COOP, MENU_CAMPAIGN, MENU_CREDITS, MENU_INTRO };

// Which movie the intro is: the numbers are those of the cutscenes of the level with the menus.
enum { INTRO_FIRST, INTRO_SECOND };

namespace FrontendCoreImpl {

struct StateManager {
    virtual int RS_start() = 0;
    virtual int RS_end() = 0;
    virtual int RS_update(float seconds) = 0;
    virtual int unk_20();
};

struct StateManagerShared {
    FrontendCore *core;
};

// The pages of the main menu.
enum {
    PAGE_UNK_0 = 0, // these three do nothing
    PAGE_UNK_1 = 1,
    PAGE_UNK_2 = 2,
    PAGE_MAIN = 3,
    PAGE_LEVEL = 4, // this one and the next end the menu: the level that was chosen starts
    PAGE_MENU = 5, // another menu comes
    PAGE_VERSUS_MENU = 6, // which kind of level for two players
    PAGE_VERSUS_LEVELS = 7, // the level for two players and its rules
    PAGE_RESET_VERSUS_RULES = 8, // are you sure? The rules of the level get their first values again
    PAGE_VERSUS_CRAFTS = 9,
    PAGE_VERSUS_SCORES = 10, // these two: after a level against each other
    PAGE_VERSUS_RACE_RESULT = 11,
    PAGE_OPTIONS = 12,
    PAGE_LEADERS = 13,
    PAGE_PASSCODES = 14,
    PAGE_GAME_SETTINGS = 15,
    PAGE_VIDEO_SETTINGS = 16,
    PAGE_SOUND_SETTINGS = 17,
    PAGE_LANGUAGES = 18,
    PAGE_SPECIAL_FEATURES = 19,
    PAGE_RESET_GAME_SETTINGS = 20, // are you sure? So are 22 and 25
    PAGE_VOLUME = 21,
    PAGE_RESET_SOUND_SETTINGS = 22,
    PAGE_PROGRESSIVE = 23, // can the picture be seen?
    PAGE_INTERLACE = 24, // it can't: the old picture comes back
    PAGE_RESET_VIDEO_SETTINGS = 25,
    PAGE_MOVIE = 26, // which one is in FrontendMenu::page_state
    PAGE_GALLERY = 27, // the music hall or the art gallery
    PAGE_CANT_SAVE = 28, // a warning
    PAGE_SAVE = 29, // saves the game; the page after it is in FrontendMenu::page_state
    PAGE_SELECT_GAME = 30,
    PAGE_NAMES = 31, // the players type their names
    PAGE_CONFIRM_NAMES = 32,
    PAGE_ERASE_GAME = 33, // are you sure?
    PAGE_WON = 34, // these two: after a level that was won or lost, then the page with the results
    PAGE_LOST = 35,
    PAGE_RESULTS = 36,
    PAGE_GAME_OVER = 37, // after a level without lives, then the page with the results
    PAGE_TRAINING = 38, // the results of a training level
    PAGE_NONE = 39, // no other page comes
    PAGE_COUNT = 40
};

// FrontendMenu::page_state for some of the pages.
// How many letters are typed, and the last passcode that was found, or NO_PASSCODE.
enum { PASSCODES_LENGTH, PASSCODES_LAST };
// The numbers of two texts, -1: the page doesn't have it; and whether it has the line for the arcade games.
enum { FEATURES_COMMENTARY_TEXT, FEATURES_ACE_MODE_TEXT, FEATURES_HAS_ARCADE };
// CRAFT_TYPE_PILOT_1 and 2 are for the two players: PILOT_.... CRAFT_TYPE_LETTERS, also one for each: how many letters he has typed.
enum { CRAFT_TYPE_NAME_TEXT = 1, CRAFT_TYPE_PILOT_1, CRAFT_TYPE_PILOT_2, CRAFT_TYPE_LETTERS, CRAFT_TYPE_FIRST_QUESTION_TEXT = 6, CRAFT_TYPE_QUESTION_END };

// Where each player's texts start on the page with the crafts.
enum { CRAFTS_FIRST_TEXT = 2, CRAFTS_FIRST_RULE_TEXT = 4, CRAFTS_LAST_RULE_TEXT = 6, CRAFTS_READY_TEXT = 8, CRAFTS_NAME_TEXT = 10 };
// What a player does on that page, also in page_state, first of all.
enum { CRAFTS_CHOOSES = 0, CRAFTS_SETS_RULES = 1, CRAFTS_READY = 2 };

// What page_state holds on the page that shows a movie: which one, then whether it was stopped, which nothing reads, and whether it was started.
enum { MOVIE_PAGE_KIND, MOVIE_PAGE_WAS_STOPPED = 2, MOVIE_PAGE_IS_STARTED };
enum { MOVIE_KIND_TRAILER, MOVIE_KIND_MAKING_OF, MOVIE_KIND_DEMO /* one of the scenes */ };

// What a player does with the name that he uses against others.
enum { PILOT_CHOOSES = 0, PILOT_TYPES = 1, PILOT_ERASES = 2 /* is he sure? */, PILOT_READY = 3 };

enum { WIPE_SIDEWAYS = 0, WIPE_DOWN = 1 /* or up */, WIPE_CIRCLE = 2, WIPE_KIND_COUNT = 3, WIPE_DONE = 4 }; // FrontendTransition::state

enum { DEMO_MOVIE_COUNT = 7 }; // the scenes that come when nobody presses a button on the first page

// FrontendMenu::medals.
enum { MEDAL_MODEL_BRONZE, MEDAL_MODEL_SILVER, MEDAL_MODEL_GOLD, MEDAL_MODEL_NONE, MEDAL_MODEL_ACE, MEDAL_MODEL_COUNT };

enum { HELMET_MODEL = MEDAL_MODEL_COUNT }; // OBJfrontend::number of the helmet: its name stands behind those of the medals

// The numbers of the models of the background, after their names in frontend_model_names.
enum {
    FRONTEND_MODEL_LAST_BACKGROUND = 6, // the first seven are drawn behind everything else of a page
    FRONTEND_MODEL_TITLE_MOVIE = 7,
    FRONTEND_MODEL_TITLE = 8,
    FRONTEND_MODEL_OPTIONS = 9,
    FRONTEND_MODEL_LEADERS = 10,
    FRONTEND_MODEL_PASSCODES = 11,
    FRONTEND_MODEL_GAME_SETTINGS = 12,
    FRONTEND_MODEL_VIDEO_SETTINGS = 13,
    FRONTEND_MODEL_SOUND_SETTINGS = 14,
    FRONTEND_MODEL_LANGUAGES = 15,
    FRONTEND_MODEL_SPECIAL_FEATURES = 16,
    FRONTEND_MODEL_LEVEL_SELECT = 17,
    FRONTEND_MODEL_VERSUS_MOVIE = 18,
    FRONTEND_MODEL_VERSUS_KINDS = 19,
    FRONTEND_MODEL_VERSUS_RULES = 20,
    FRONTEND_MODEL_VERSUS = 21,
    FRONTEND_MODEL_B_WING_LEFT = 22, // these four: a craft from the front. The next number is the same one from behind
    FRONTEND_MODEL_B_WING_RIGHT = 24,
    FRONTEND_MODEL_X_WING_LEFT = 26,
    FRONTEND_MODEL_X_WING_RIGHT = 28,
    FRONTEND_MODEL_COUNT = 30
};

enum { MEDAL_NOTHING_NEW = 5 }; // from RS_findMedal, else 1 to 4 as RS_profileGetMedal

// A texture, and an image, that is freed together with what it is in.
struct OwnTexture : LoadedTexture {
    ~OwnTexture() { RS_textureFree(this); }
};

struct OwnImage : ScreenImage {
    ~OwnImage()
    {
        RS_imageFree(this);
        RS_textureFree(this);
    }
};

// Shows the old page over the new one and takes it away.
struct FrontendTransition {
    OwnImage images[2]; // of the edge between the pages
    TextureObject picture; // of the old page
    unsigned char state; // which kind it is while it runs, else WIPE_DONE
    unsigned char is_backwards; // the edge goes the other way, or the circle grows
    float position; // of the edge; for the circle its scale
    void *pixels; // of picture

    FrontendTransition() NAMED(FrontendCoreImpl__FrontendTransition__ctor);
    ~FrontendTransition();
    void RS_startAny() NAMED(FrontendCoreImpl__FrontendTransition__RS_startAny); // one of the three kinds, at random
    void RS_start(int kind, unsigned char backwards) NAMED(FrontendCoreImpl__FrontendTransition__RS_start);
    void RS_update() NAMED(FrontendCoreImpl__FrontendTransition__RS_update);
    void RS_startSideways() NAMED(FrontendCoreImpl__FrontendTransition__RS_startSideways);
    void RS_updateSideways() NAMED(FrontendCoreImpl__FrontendTransition__RS_updateSideways);
    void RS_startDown() NAMED(FrontendCoreImpl__FrontendTransition__RS_startDown);
    void RS_updateDown() NAMED(FrontendCoreImpl__FrontendTransition__RS_updateDown);
    void RS_startCircle() NAMED(FrontendCoreImpl__FrontendTransition__RS_startCircle);
    void RS_updateCircle() NAMED(FrontendCoreImpl__FrontendTransition__RS_updateCircle);
    void RS_copyPicture(Viewport *viewport, int half) NAMED(FrontendCoreImpl__FrontendTransition__RS_copyPicture); // keeps what is on the screen as the old page

    void RS_draw(Viewport *viewport) NAMED(FrontendCoreImpl__FrontendTransition__RS_draw);

    int RS_isRunning() const
    {
        if (state == WIPE_DONE)
            return 0;
        return 1;
    }
};

typedef void (FrontendTransition::*TransitionMethod)();

extern "C" {

extern TransitionMethod transition_start_methods[WIPE_KIND_COUNT]; // these two: how each kind starts, and what it does for each frame
extern TransitionMethod transition_update_methods[WIPE_KIND_COUNT];
float RS_frontendAnimGetLastFrame(const OBJfrontendAnim *model); // how far its animation goes
extern const char *versus_craft_picture_names[]; // the picture of each craft
int RS_frontendGetUnlockedCrafts(); // the crafts for two players that are not locked, a bit for each
extern const Color selection_blink_white; // these two: between them the line that is chosen blinks
extern const Color selection_blink_yellow;
void RS_frontendHelmetShow(OBJfrontendHelmet *helmet); // from now on it grows
void RS_frontendHelmetHide(OBJfrontendHelmet *helmet); // from now on it shrinks until it is gone
void RS_frontendWireframeShow(OBJfrontendWireframeModel *model); // sets state to 1
void RS_frontendWireframeFinishHiding(OBJfrontendWireframeModel *model); // if state is 2: sets it to 0
void RS_frontendWireframeSetCraft(OBJfrontendWireframeModel *model, int type); // shows this PLAYER::PLAYER_TYPE from now on
void RS_frontendWireframeSetPosition(OBJfrontendWireframeModel *model, const Vec3 *position); // moves it there
void RS_frontendMedalShow(OBJfrontendMedal *medal); // from now on it grows
void RS_frontendMedalHide(OBJfrontendMedal *medal); // from now on it shrinks until it is gone
void RS_frontendWireframeStartHiding(OBJfrontendWireframeModel *model); // if state is 1: sets it to 2
void RS_frontendAnimGetPartMatrix(OBJfrontendAnim *model, int part, Matrix34 matrix); // where a part of the background is on the screen
void RS_frontendIconPictureLoaded(void *data, unsigned int size, void *icons); // these two: such functions for FrontendIcons
void RS_frontendIconMaskLoaded(void *data, unsigned int size, void *icons);

}

// FrontendBar::state: what it does now.
enum { BAR_OFF, BAR_COMES, BAR_ON, BAR_GOES };

// The bar behind the line that is chosen; it fades out to the right.
struct FrontendBar {
    unsigned char state; // BAR_...
    Color color;
    float shown_y; // where it is drawn; it follows y
    float height; // these two: from the text that it is behind
    float y;
    float unk_14;
    float highlight_x; // where its light is
    float left;
    float middle; // from here on it fades
    float right;
    OBJfrontendAnim *model; // or 0; the bar is only there while its animation is at the end
    const TextImage *text;
    OwnTexture picture; // "selectionBar"

    FrontendBar() NAMED(FrontendCoreImpl__FrontendBar__ctor);
    void RS_setColor(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
    {
        color.r = red;
        color.g = green;
        color.b = blue;
        color.a = alpha;
    }
    void RS_draw() NAMED(FrontendCoreImpl__FrontendBar__RS_draw);
    void RS_update() NAMED(FrontendCoreImpl__FrontendBar__RS_update);
    void RS_setModel(OBJfrontendAnim *model) NAMED(FrontendCoreImpl__FrontendBar__RS_setModel);
    void RS_setText(const TextImage *text) NAMED(FrontendCoreImpl__FrontendBar__RS_setText); // goes behind another text
    void RS_hide() NAMED(FrontendCoreImpl__FrontendBar__RS_hide);
    void RS_show() NAMED(FrontendCoreImpl__FrontendBar__RS_show);
    void RS_place() NAMED(FrontendCoreImpl__FrontendBar__RS_place); // where its text is
    void RS_setEdges(float left, float middle, float right, float highlight_x) NAMED(FrontendCoreImpl__FrontendBar__RS_setEdges);
};

// A light that runs along a line when it is chosen.
struct FrontendStreak {
    unsigned char is_on;
    unsigned char is_from_left; // it moves to the right, else to the left
    unsigned char unk_2;
    float x; // these two: of its middle, in pixels, from the middle of the screen
    float y;
    OwnTexture picture; // "laser"

    FrontendStreak() NAMED(FrontendCoreImpl__FrontendStreak__ctor);
    ~FrontendStreak();
    void RS_load() NAMED(FrontendCoreImpl__FrontendStreak__RS_load);
    void RS_update() NAMED(FrontendCoreImpl__FrontendStreak__RS_update);
    void RS_draw() NAMED(FrontendCoreImpl__FrontendStreak__RS_draw);
    // y: from the upper end of the screen; the first number isn't used, the last one goes to unk_2.
    void RS_start(int unk_r4, float y, int unk_r5) NAMED(FrontendCoreImpl__FrontendStreak__RS_start);
};

enum { ICONS_PER_PAGE = 6, ICON_PICTURE_GALLERY = 28 /* the first one of the gallery */, ICON_PICTURE_COUNT = 116, ICON_PICTURE_SMALL_MASK = 27, ICON_PICTURE_MASK = 115, ICON_PICTURE_NONE = 117 };

enum { ICON_MIRRORED = 1, ICON_HAS_MASK = 2 }; // flags

enum { BACKGROUND_PART_NONE = 255 }; // FrontendIcon::part and FrontendArc::part: it doesn't move with the background

struct FrontendIcon {
    unsigned char picture; // its number, or ICON_PICTURE_NONE
    unsigned char part; // of the background, that it moves with; or BACKGROUND_PART_NONE
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned char flags; // ICON_...
    float opacity; // up to 255
    float x; // these two: its place in pixels, from the middle of the screen or from its part
    float y;
};

// Small pictures next to the lines, six on each of the two pages. The bigger ones of the gallery are read from the disc when they are needed.
struct FrontendIcons {
    FrontendIcon icons[2][ICONS_PER_PAGE];
    OwnTexture pictures[ICON_PICTURE_COUNT];
    unsigned char set; // the page whose icons change
    unsigned char loaded_picture; // the one that has been read; these two: or ICON_PICTURE_NONE
    unsigned char next_picture; // the one that is being read
    unsigned char next_icon; // the icon that gets it
    TextureFile *next_file;
    TextureFile *loaded_file;
    TextureFile *mask_file;
    unsigned char mask_state; // 1: it is being read, 2: it is there

    FrontendIcons() NAMED(FrontendCoreImpl__FrontendIcons__ctor);
    ~FrontendIcons();
    void RS_setPicture(int icon, unsigned char picture) NAMED(FrontendCoreImpl__FrontendIcons__RS_setPicture);
    void RS_pictureLoaded() NAMED(FrontendCoreImpl__FrontendIcons__RS_pictureLoaded);
    int RS_isLoading() { return next_picture != ICON_PICTURE_NONE ? 1 : 0; }
    void RS_loadMask() NAMED(FrontendCoreImpl__FrontendIcons__RS_loadMask);
    void RS_maskLoaded() NAMED(FrontendCoreImpl__FrontendIcons__RS_maskLoaded);
    void RS_setPart(int icon, unsigned char part) NAMED(FrontendCoreImpl__FrontendIcons__RS_setPart); // puts it back to its usual place as well
    void RS_setPlace(int icon, float x, float y) NAMED(FrontendCoreImpl__FrontendIcons__RS_setPlace);
    void RS_setMirrored(int icon, int is_mirrored) NAMED(FrontendCoreImpl__FrontendIcons__RS_setMirrored);
    void RS_setHasMask(int icon) NAMED(FrontendCoreImpl__FrontendIcons__RS_setHasMask);
    void RS_clear() NAMED(FrontendCoreImpl__FrontendIcons__RS_clear);
    void RS_setColor(int icon, unsigned char red, unsigned char green, unsigned char blue) NAMED(FrontendCoreImpl__FrontendIcons__RS_setColor);
    float RS_getOpacity(unsigned char icon) { return icons[set][icon].opacity; } // up to 255
    void RS_setOpacity(unsigned char icon, float opacity) { icons[set][icon].opacity = opacity; }
    void RS_draw(OBJfrontendAnim *background, unsigned char set) NAMED(FrontendCoreImpl__FrontendIcons__RS_draw);
};

// The blueprint in the background: tiles that move and drawings made of lines ("blueprintTile1", "lineworksTitle1"), up to eight pictures
// for each of the two pages.

// FrontendArc::picture. The first ones are the tiles.
enum {
    ARC_PICTURE_VERSUS_CRAFTS_GOLD = 4,
    ARC_PICTURE_VERSUS_CRAFTS_RED = 5,
    ARC_PICTURE_TITLE_1 = 6,
    ARC_PICTURE_TITLE_2 = 7,
    ARC_PICTURE_SELECT_GAME = 8,
    ARC_PICTURE_VERSUS_KINDS = 9,
    ARC_PICTURE_LANGUAGES = 10,
    ARC_PICTURE_OPTIONS = 11,
    ARC_PICTURE_PASSCODES_1 = 12,
    ARC_PICTURE_PASSCODES_2 = 13,
    ARC_PICTURE_GAME_SETTINGS = 14,
    ARC_PICTURE_VIDEO_SETTINGS_1 = 15,
    ARC_PICTURE_VIDEO_SETTINGS_2 = 16,
    ARC_PICTURE_SOUND_SETTINGS = 17,
    ARC_PICTURE_SPECIAL_FEATURES = 18,
    ARC_PICTURE_LEADERS = 19
};

enum { ARCS_PER_PAGE = 8, ARC_PICTURE_COUNT = 22, ARC_PICTURE_ANY = 23 /* one of the tiles, at random */, ARC_PICTURE_NONE = 24 };
enum { ARC_TILE_COUNT = 4 }; // the first of the pictures are tiles, which are repeated
enum { ARC_MASK_COUNT = 1, ARC_MASK_ANY = 2 };

// One of those pictures: the first two of a page are its tiles, the others its drawings.
struct FrontendArc {
    OBJfrontendAnim *model; // these two: the part of the background that it moves with
    unsigned char picture;
    unsigned char part; // or BACKGROUND_PART_NONE
    float u; // these four: its texture moves
    float v;
    float u_speed;
    float v_speed;
    float opacity; // up to 255
    Matrix34 matrix;
};

struct FrontendArcs {
    FrontendArc arcs[2][ARCS_PER_PAGE];
    unsigned char page_masks[2]; // which of the masks each page uses
    unsigned char tile_colors[2]; // 0 or 1, at random: which colors the tiles of each page have
    Vec2 picture_scales[ARC_PICTURE_COUNT]; // how often each picture fits on the screen, across and down
    OwnTexture pictures[ARC_PICTURE_COUNT];
    OwnTexture masks[ARC_MASK_COUNT][2]; // where the two tiles can be seen: one texture for each. "blueprintAlphaMaskTitle" and "...Title2"

    FrontendArcs() NAMED(FrontendCoreImpl__FrontendArcs__ctor);
    ~FrontendArcs();
    void RS_load() NAMED(FrontendCoreImpl__FrontendArcs__RS_load);
    void RS_update() NAMED(FrontendCoreImpl__FrontendArcs__RS_update);
    void RS_hide() NAMED(FrontendCoreImpl__FrontendArcs__RS_hide);
    void RS_drawPass(unsigned char set, int is_second) NAMED(FrontendCoreImpl__FrontendArcs__RS_drawPass);
    void RS_drawTile(unsigned char set, int arc) NAMED(FrontendCoreImpl__FrontendArcs__RS_drawTile);
    void RS_drawGlow(unsigned char set) NAMED(FrontendCoreImpl__FrontendArcs__RS_drawGlow);
    void RS_start() NAMED(FrontendCoreImpl__FrontendArcs__RS_start);
    void RS_startMoving() NAMED(FrontendCoreImpl__FrontendArcs__RS_startMoving); // the textures of the first two get a direction
    void RS_setMask(unsigned char set, unsigned char mask) NAMED(FrontendCoreImpl__FrontendArcs__RS_setMask);
    void RS_setTexture(unsigned char set, unsigned char arc, unsigned char texture) NAMED(FrontendCoreImpl__FrontendArcs__RS_setTexture); // texture: a picture, or ARC_PICTURE_ANY or ARC_PICTURE_NONE
    void RS_setModel(unsigned char set, int arc, OBJfrontendAnim *model, unsigned char part)
    {
        arcs[set][arc].part = part;
        arcs[set][arc].model = model;
    }
    void RS_draw(unsigned char set) NAMED(FrontendCoreImpl__FrontendArcs__RS_draw);
};

enum { WHEEL_LETTER_COUNT = 28 }; // A to Z, ! and ?

enum { WHEEL_BACK = 1, WHEEL_ON = 2 }; // which way it is turned

// Each letter turns around itself while it is the chosen one, and then goes on until it stands as before.
struct WheelLetter {
    float angle; // in radians
    float angle_speed; // for each second
};

// The wheel with letters, for typing a name. Drawn over the texts, through a small viewport of its own while its state is 3 or 4.
struct FrontendOverlay {
    unsigned char is_on;
    unsigned char letter; // the number of the one that is chosen
    unsigned char set; // the page that it belongs to
    unsigned char state; // where it stands. 0: at the left, 1: at the right, 2: at the right, a little nearer to the middle, 3 and 4: in the first and second player's viewport
    float opacity; // up to 255; 0: not drawn
    float unk_8;
    float unk_c;
    float unk_10;
    float angle; // how far the wheel has turned, in radians
    float radius; // it is large at first and shrinks to its usual size, and grows again when the wheel goes away
    float angle_speed; // in radians for each second
    unsigned char is_ready; // else it cannot be turned and no letter is shown as chosen
    Font *font;
    unsigned char directions; // WHEEL_...
    unsigned char last_letter; // these two: for the sound of the wheel
    unsigned char has_clicked; // set when another letter came to the front
    WheelLetter letters[WHEEL_LETTER_COUNT];

    FrontendOverlay() NAMED(FrontendCoreImpl__FrontendOverlay__ctor);
    ~FrontendOverlay();
    void RS_start(unsigned char new_set, int new_state) NAMED(FrontendCoreImpl__FrontendOverlay__RS_start);
    void RS_stop() NAMED(FrontendCoreImpl__FrontendOverlay__RS_stop);
    void RS_setReady(unsigned char is_on)
    {
        if (is_ready != is_on) {
            is_ready = is_on;
            last_letter = letter;
            directions = 0;
            has_clicked = 0;
        }
    }
    void RS_update(unsigned char directions) NAMED(FrontendCoreImpl__FrontendOverlay__RS_update);
    char RS_getLetter() NAMED(FrontendCoreImpl__FrontendOverlay__RS_getLetter); // the character that is chosen
    char RS_letterAt(int number) NAMED(FrontendCoreImpl__FrontendOverlay__RS_letterAt);
    // The first number isn't used. The chosen letter gets the color of the first of the texts.
    void RS_draw(int unk_r4, TextImage *texts, Viewport **viewports) NAMED(FrontendCoreImpl__FrontendOverlay__RS_draw);
};

enum { STRIP_OFF, STRIP_STARTS, STRIP_ON, STRIP_ENDS }; // FrontendStrip::is_on
enum { STRIP_UP = 1, STRIP_DOWN = 2 }; // which way it is turned: to the picture before or to the next one
enum { STRIP_PICTURE_COUNT = 30, STRIP_PIECE_COUNT = 5, STRIP_EDGE_COUNT = 7 };

// The line between two pictures of the strip.
struct StripEdge {
    Vec3 left;
    Vec3 right;
};

// A strip of five pictures around a wheel, each with the next craft; the ones above and below the chosen one fade out.
struct FrontendStrip {
    unsigned char is_on; // STRIP_...
    unsigned char can_turn;
    unsigned char set; // the page that it belongs to
    unsigned char selected; // which of the pictures
    unsigned char first_edge; // of the first piece that is drawn
    unsigned char pieces_above; // so many pieces are drawn before the chosen one
    short picture_count;
    unsigned char crafts[32]; // which one each picture shows
    OwnTexture pictures[STRIP_PICTURE_COUNT];
    StripEdge edges[STRIP_EDGE_COUNT];
    Vec3 position;
    float angle; // these two: how far the wheel has turned from the chosen craft, in radians
    float angle_speed; // for each second

    FrontendStrip() NAMED(FrontendCoreImpl__FrontendStrip__ctor);
    void RS_update(int direction) NAMED(FrontendCoreImpl__FrontendStrip__RS_update); // direction: STRIP_UP, STRIP_DOWN, or 0: it stops at a picture
    // crafts: a bit for each that can be chosen, if it is not locked; craft: the one that is chosen now.
    void RS_start(int player, int player_count, int crafts, int craft, unsigned char set) NAMED(FrontendCoreImpl__FrontendStrip__RS_start);
    void RS_stop() NAMED(FrontendCoreImpl__FrontendStrip__RS_stop);
    void RS_freeWhenStopped() NAMED(FrontendCoreImpl__FrontendStrip__RS_freeWhenStopped);
    void RS_draw(unsigned char set) NAMED(FrontendCoreImpl__FrontendStrip__RS_draw);
    int RS_getCraft() const { return crafts[selected]; } // the chosen one, a PLAYER::PLAYER_TYPE
};

enum { NAME_LENGTH = 3 };

// The screen above a saved game: it shows the level that was chosen last, one of the pictures of a movie.
struct OBJfrontendSelectGame : R3Object {
    signed char hidden; // -1: it isn't drawn, 0: it is
    Material *material; // the one with the movie
    float opacity;
    unsigned char picture; // which one of the movie: there are four next to each other
    unsigned char is_used; // the game was started; else the screen is black
    unsigned char unk_166; // only written
    int has_five_rows; // of pictures, else four

    OBJfrontendSelectGame(int type) : R3Object(type) {}
    virtual void RS_draw(int mode) NAMED(FrontendCoreImpl__OBJfrontendSelectGame__RS_draw);
    virtual void RS_init() NAMED(FrontendCoreImpl__OBJfrontendSelectGame__RS_init); // gives it its first values
    virtual void RS_delete();
    virtual void RS_update();
};

struct OBJfrontendSelectGameRebelLogo : R3Object {
    signed char hidden; // these as in OBJfrontendSelectGame; it is shown while the game wasn't started
    Material *material;
    unsigned char picture;
    unsigned char unk_161; // only written
    int has_five_rows;

    OBJfrontendSelectGameRebelLogo(int type) : R3Object(type) {}
    void RS_setPicture(unsigned char new_picture) { picture = new_picture; }
    virtual void RS_draw(int mode) NAMED(FrontendCoreImpl__OBJfrontendSelectGameRebelLogo__RS_draw);
    virtual void RS_init() NAMED(FrontendCoreImpl__OBJfrontendSelectGameRebelLogo__RS_init); // gives it its first values
    virtual void RS_update() NAMED(FrontendCoreImpl__OBJfrontendSelectGameRebelLogo__RS_update); // every frame: turns it
    virtual void RS_delete();
};

// What the list of the best players does.
enum {
    LEADERS_NONE,
    LEADERS_FIRST_COME,
    LEADERS_FIRST_STAY,
    LEADERS_FIRST_LEAVE,
    LEADERS_SECOND_COME,
    LEADERS_SECOND_STAY,
    LEADERS_SECOND_LEAVE,
    LEADERS_CLOSE, // the page is left
    LEADERS_UNKNOWN_8, // these two: the texts leave as in LEADERS_FIRST_LEAVE, then nothing comes
    LEADERS_UNKNOWN_9
};

// Where the texts of the players start on their page, and how many each has: name, a text that RS_show doesn't set, rank, and four numbers of medals.
enum { LEADERS_FIRST_TEXT = 3, LEADER_TEXT_COUNT = 7 };

// The list of the best players, which moves over its page: first the best five come, stay for some seconds and leave, then the next five.
struct FrontendLeaders {
    float time; // since the state started
    float offset; // how far the texts are from their places, in dots: their ranks and the numbers of their places one way, all others the other way
    float old_offset; // where they were when the page was left
    unsigned char state; // LEADERS_...
    unsigned char unk_d; // only written
    unsigned char shows_first; // 1 if the first five are shown, else 0
    unsigned char unk_f;

    FrontendLeaders() { state = LEADERS_NONE; }
    // place: one in the list, from 0, or -1. The five with it are shown first.
    void RS_start(TextImage *texts, int place)
    {
        state = place <= 4 ? LEADERS_FIRST_COME : LEADERS_SECOND_COME;
        time = 0.0f;
        offset = 500.0f;
        unk_d = 0;
        RS_show(texts);
    }
    void RS_update(TextImage *texts) NAMED(FrontendCoreImpl__FrontendLeaders__RS_update);
    void RS_place(TextImage *texts) NAMED(FrontendCoreImpl__FrontendLeaders__RS_place); // moves the texts to their places for this frame
    void RS_show(TextImage *texts) NAMED(FrontendCoreImpl__FrontendLeaders__RS_show); // writes their names and scores into the texts
};

enum { SHOWN_GAME_COUNT = 5 };
// How big the first of them and its sign are; the others are half as big.
#define GAME_SCALE (0.6f * 1.12f)
#define LOGO_SCALE 1.7f
enum { GAMES_NONE, GAMES_STILL, GAMES_MOVE, GAMES_LEAVE };

// The page where a saved game is chosen: what it shows for each of them.
struct FrontendGames {
    OBJfrontendSelectGame *games[SHOWN_GAME_COUNT];
    OBJfrontendSelectGameRebelLogo *logos[SHOWN_GAME_COUNT];
    float move_time; // from 0 to 1, while they move
    unsigned char direction; // where they move: 0: each to the place before, 1: to the next one
    unsigned char state; // GAMES_...
    unsigned char first_profile; // of the five: 0 for the games of one player, 5 for those of two
    unsigned char unk_2f;

    FrontendGames()
    {
        state = GAMES_NONE;
        move_time = 0.0f;
    }
    void RS_start(int new_first_profile, int has_five_rows, int unk_r6)
    {
        state = GAMES_STILL;
        first_profile = new_first_profile;
        for (int i = 0; i < SHOWN_GAME_COUNT; i++) {
            games[i]->hidden = 0;
            games[i]->unk_166 = unk_r6;
            games[i]->has_five_rows = has_five_rows;
            logos[i]->hidden = 0;
            logos[i]->unk_161 = unk_r6;
            logos[i]->has_five_rows = has_five_rows;
        }
        RS_show();
    }
    void RS_move(int new_direction)
    {
        move_time = 0.0f;
        direction = new_direction;
        state = GAMES_MOVE;
    }
    void RS_load() NAMED(FrontendCoreImpl__FrontendGames__RS_load); // makes the models
    void RS_update() NAMED(FrontendCoreImpl__FrontendGames__RS_update);
    void RS_show() NAMED(FrontendCoreImpl__FrontendGames__RS_show); // each with the level that its player chose last
    // Where one of them is now: it moves to the place of the next one or of the one before, those at the front in a curve.
    void RS_getPlace(int number, Vec2 *place, float *scale) NAMED(FrontendCoreImpl__FrontendGames__RS_getPlace);
};

// How long a player has held each direction, in seconds.
union MenuRepeatTimes {
    struct {
        float up;
        float down;
        float left;
        float right;
    };
    float times[4];
};

// What the main menu keeps while it is on. Many more fields are used by its bigger pages. There are two pages, the one that is on and
// the one that comes or goes: what is there twice is for them, and the pointers before it are to the one that is set up now.
struct FrontendMenu {
    float seconds; // since the last frame
    unsigned char next_page; // these two: see RS_setPage
    unsigned char next_selection;
    unsigned char unk_6[0x8 - 0x6];
    float page_delay; // in seconds: so long the page that is on stays before next_page comes
    int unk_c; // not 0: next_page doesn't come. Nothing sets it
    int texts_fade_first; // not 0: the texts fade out before the next page comes
    int models_leave_first; // not 0: the models leave before the next page comes
    int has_medals; // not 0: RS_setPage lets the medals of a page with a result shrink
    unsigned char next_wipe; // 0: RS_setPage starts a transition and goes on with the other one of the two pages
    unsigned char level; // the one that is chosen
    unsigned char level_part;
    unsigned char returns_to_main; // the page with the leaders goes back to the main page, not to the options
    float time; // in seconds, since the menu started
    int pressed; // PAD_BUTTON_...: by any player since the last frame, and again and again while a direction is held
    int player_pressed[2]; // the same for each player
    MenuRepeatTimes repeat_times[2];
    int held; // PAD_BUTTON_...: by any player
    int player_held[2];
    unsigned char waits_for_model; // set while the model of a new page comes; no button counts then
    signed char first_lines[2]; // of each column; -1: there is no such column
    union {
        signed char last_lines[2]; // the one after the last line of each column
        unsigned char line_count; // the same for a page with one column; the texts after the lines are its title and so on
    };
    unsigned char text_count; // of the page that is set up now
    union {
        signed char selections[2]; // which line of each column
        signed char selection;
    };
    unsigned char is_sideways; // the lines stand beside each other: left and right change the one that is chosen
    unsigned char is_locked[40]; // lines that can't be chosen
    unsigned char unk_8d[0x90 - 0x8d];
    float unk_90[2]; // for each column: 0 is written when a page starts, nothing reads it
    int blinks[2][26]; // from RS_textImageStartColorAnimation: the line that is chosen in each column and the text that goes with it; the others are not used
    float opacity; // of the page, up to 255
    float text_opacities[FRONTEND_TEXT_COUNT];
    float text_lights[FRONTEND_TEXT_COUNT]; // 0 to 1: the line that is chosen gets brighter
    OwnTexture letter_pictures[LETTER_PICTURE_COUNT]; // see letter_picture_names
    Font *font; // of the texts
    Font *franklin_font; // these three are named after their families
    Font *small_franklin_font;
    Font *starwars_font;
    unsigned char *text_parts; // the part of the background that a text moves with, 255: none
    unsigned char text_part_sets[2][FRONTEND_TEXT_COUNT];
    signed char *text_leaders; // the text whose movement and light it shares, -1: it has its own
    signed char text_leader_sets[2][FRONTEND_TEXT_COUNT];
    Matrix34 *text_matrices;
    Matrix34 text_matrix_sets[2][FRONTEND_TEXT_COUNT];
    float *text_slides; // 0 to 1: how far a text has come to its place
    float text_slide_sets[2][FRONTEND_TEXT_COUNT];
    float (*text_x)[FRONTEND_TEXT_COUNT]; // its place in pixels, one for each column; -1: none
    float text_x_sets[2][2][FRONTEND_TEXT_COUNT];
    unsigned char *text_columns; // which of the two places is used
    unsigned char text_column_sets[2][FRONTEND_TEXT_COUNT];
    unsigned char text_align_mode; // what text_x is. 0: the text stands there as it is aligned, 1: the middle of the text, 2: its left end, also if it is centered
    unsigned char unk_32a9[0x32ac - 0x32a9];
    int page_state[24]; // what the page that is on needs, mostly numbers of texts. PAGE_SAVE: the page after it, and the line there
    float page_time; // of the page: how many seconds it stays, or the opacity of its arrows, which goes up and down
    char names[2][15]; // of the players; NAME_LENGTH letters each. The page with the passcodes uses it too
    unsigned char background_model; // these four: numbers of models; the second and the last one are the next ones
    unsigned char next_background_model;
    unsigned char craft_model;
    unsigned char next_craft_model;
    unsigned char model_numbers[2]; // the model that the texts of each page move with, or MODEL_NONE
    unsigned char next_model; // or MODEL_KEEP
    unsigned char old_background_model; // gets background_model when the models leave
    unsigned char unk_3336[0x3338 - 0x3336];
    OBJfrontendMedal *medals[MEDAL_MODEL_COUNT]; // these are for the pages with a result
    OBJfrontendAnim **models;
    OBJfrontendAnim *model_sets[2][FRONTEND_MODEL_COUNT];
    OBJfrontendWireframeModel *versus_crafts[2]; // the ones that the players choose
    OBJfrontendHelmet *helmet;
    FrontendStreak streak;
    FrontendBar bars[2];
    FrontendOverlay overlays[2];
    FrontendArcs arcs;
    FrontendStrip strips[2];
    FrontendIcons icons;
    TextureViewport pictures; // of the background, one texture for each page
    unsigned char is_drawing_picture; // while FrontendCoreImpl::OrthoStateManager::RS_drawGlow draws the background of a page into one of pictures
    unsigned char unk_6dd5[0x6dd8 - 0x6dd5];
    Viewport *overlay_viewports[2]; // made when they are needed first
    FrontendLeaders leaders;
    FrontendGames games;
    MedalRequirements requirements[4]; // of the level, for each medal
    unsigned char is_slider_on; // the bar for a volume
    unsigned char unk_6e81[0x6e84 - 0x6e81];
    float slider_opacity; // 0 to 1; 0: it is not drawn
    float slider_level; // 0 to 1
    float slider_y;
    unsigned char is_slider_moving; // whether the volume was changed in the last frame
    unsigned char unk_6e91[0x6e94 - 0x6e91];
    float background_movie_delay; // in seconds
    float background_movie_opacity; // up to 255
    unsigned char background_movie; // BACKGROUND_MOVIE_..., or 23 until the first one comes
    unsigned char next_background_movie; // the same, or BACKGROUND_MOVIE_KEEP
    unsigned char demo_movie; // the next one of the DEMO_MOVIE_COUNT scenes
    unsigned char unk_6e9f;
    int is_movie_on; // nothing else is drawn then
    int is_movie_closing; // it was stopped, or is over; the page is left when that is done
    unsigned char unk_6ea8[0x6eac - 0x6ea8];
    unsigned char light_sets[2]; // of the background: the sets of lights "frontendmedal" and "frontendhelmet"
    unsigned char set; // which of the two pages is set up now
    unsigned char unk_6eaf;
    FrontendTransition transition;

    FrontendMenu() NAMED(FrontendCoreImpl__FrontendMenu__ctor);
    ~FrontendMenu();
    int RS_getTextLeader(int text) // the text whose movement this one shares, or itself
    {
        int leader = text_leaders[text];

        if (leader == -1)
            return text;
        return leader;
    }
};

// One of the models of the background goes to the end of its animation.
inline void RS_modelToEnd(OBJfrontendAnim **models, int number)
{
    models[number]->target_frame = RS_frontendAnimGetLastFrame(models[number]);
}

// The movies behind the pages. BACKGROUND_MOVIE_ANY: the one that RS_gamehubNextMovieFile gives.
enum { BACKGROUND_MOVIE_COOP = 19, BACKGROUND_MOVIE_VIDEOS = 20, BACKGROUND_MOVIE_KEEP = 21 /* no other one comes */, BACKGROUND_MOVIE_ANY = 22 };

// These come after the numbers of the models of the background: nothing is there, or nothing changes.
enum {
    BACKGROUND_MODEL_NONE = 31, // these two: for background_model
    BACKGROUND_MODEL_KEEP = 32,
    BACKGROUND_MODEL_ANY = 33, // only for RS_setModels: one of the first seven models at random
    CRAFT_MODEL_NONE = 34, // this and CRAFT_MODEL_KEEP: for craft_model
    CRAFT_MODEL_B_WING_LEFT = 35, // these four only for RS_setModels: the craft from the front or from behind, at random
    CRAFT_MODEL_B_WING_RIGHT = 36,
    CRAFT_MODEL_X_WING_LEFT = 37,
    CRAFT_MODEL_X_WING_RIGHT = 38,
    CRAFT_MODEL_KEEP = 39,
    MODEL_NONE = 40, // these two: for model_numbers and next_model
    MODEL_KEEP = 41
};

struct OrthoStateManager;
typedef void (OrthoStateManager::*PageMethod)();

// The main menu with all its pages.
struct OrthoStateManager : StateManager, StateManagerShared {
    PageMethod *start_methods; // one for each page; 0: none, or these methods are not set up yet
    PageMethod *update_methods; // the same for each frame
    FrontendMenu *menu; // 0 while it is not on
    unsigned char unk_14[0x54 - 0x14];
    unsigned char page; // PAGE_...
    signed char high_score_place; // where the result of the last level stands in the list of the best players, from 0; -1: it doesn't
    unsigned char unk_56; // always 1
    unsigned char can_save;
    VersusGame versus;
    unsigned char returns_to_features; // the main menu starts with the page of the special features the next time: the intro, the credits or an arcade game was started there

    OrthoStateManager() NAMED(FrontendCoreImpl__OrthoStateManager__ctor);
    virtual int RS_start() NAMED(FrontendCoreImpl__OrthoStateManager__RS_start);
    virtual int RS_end() NAMED(FrontendCoreImpl__OrthoStateManager__RS_end);
    virtual int RS_update(float seconds) NAMED(FrontendCoreImpl__OrthoStateManager__RS_update);
    virtual int unk_20();
    virtual ~OrthoStateManager();

    // Each page has a method that starts it and one for each frame.
    void RS_setPage(unsigned char page, unsigned char selection) NAMED(FrontendCoreImpl__OrthoStateManager__RS_setPage); // goes to another page, to a line there
    // The models of a page. model: the one that its texts move with. BACKGROUND_MODEL_ANY doesn't give the same one again.
    // Nothing changes if the page has this model already, unless it is MODEL_NONE or is_forced.
    // The models that were there play back to the start of their animations.
    void RS_setModels(int model, int background_model, int craft_model, int is_forced) NAMED(FrontendCoreImpl__OrthoStateManager__RS_setModels);
    void RS_drawOverTexts() NAMED(FrontendCoreImpl__OrthoStateManager__RS_drawOverTexts);
    void RS_startStreak(unsigned char line) NAMED(FrontendCoreImpl__OrthoStateManager__RS_startStreak); // shows that a line was chosen
    void RS_startPage(unsigned char new_page, unsigned char selection) NAMED(FrontendCoreImpl__OrthoStateManager__RS_startPage);
    void RS_startOptions() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startOptions);
    void RS_startGameSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startGameSettings);
    void RS_showGameSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showGameSettings); // which of them are on
    void RS_startVideoSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startVideoSettings);
    void RS_startLeaders() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startLeaders);
    void RS_startPasscodes() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startPasscodes);
    void RS_updatePasscodes() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updatePasscodes);
    void RS_startSelectGame() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startSelectGame);
    void RS_showSelection() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showSelection); // shows which line of each column is chosen
    void RS_setGameTextOpacity() // what belongs to the chosen game gets as bright as its name
    {
        menu->text_opacities[3] = menu->text_opacities[0];
        menu->text_opacities[4] = menu->text_opacities[0];
        menu->text_opacities[5] = menu->text_opacities[0];
        menu->text_opacities[6] = menu->text_opacities[0];
        menu->text_opacities[8] = menu->text_opacities[0];
        menu->text_opacities[9] = menu->text_opacities[0];
        if (RS_profileCountAceMedals(&current_saved_game, current_saved_game.profile)) {
            menu->text_opacities[10] = menu->text_opacities[0];
            menu->text_opacities[11] = menu->text_opacities[0];
        }
    }
    void RS_showGames() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showGames); // the names, and how far the chosen one has come
    void RS_startSoundSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startSoundSettings);
    void RS_startVolume() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startVolume);
    void RS_updateSpecialFeatures() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateSpecialFeatures);
    void RS_updateSelectGame() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateSelectGame);
    void RS_startSpecialFeatures() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startSpecialFeatures);
    void RS_showSpecialFeatures() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showSpecialFeatures); // which of them are on
    void RS_startVersusKinds() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startVersusKinds);
    void RS_startPage0() NAMED(fn_7F5E52E0); // these six are empty: the first three pages do nothing
    void RS_startPage1() NAMED(fn_7F5E52E8);
    void RS_startPage2() NAMED(fn_7F5E52F0);
    void RS_updatePage0() NAMED(fn_7F5E52E4);
    void RS_updatePage1() NAMED(fn_7F5E52EC);
    void RS_updatePage2() NAMED(fn_7F5E52F4);
    void RS_updateWon() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateWon);
    void RS_updateLost() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateLost);
    void RS_updateVersusRules() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateVersusRules);
    void RS_updateVersusCrafts() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateVersusCrafts);
    void RS_updateSave() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateSave);
    void RS_missionEndScreen() NAMED(RS_missionEndScreen); // what the players have done in the level, and their medals
    void RS_startTraining() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startTraining); // the same after a training level
    void RS_setPageMethods() NAMED(FrontendCoreImpl__OrthoStateManager__RS_setPageMethods);
    void RS_updateVersusKinds() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateVersusKinds);
    void RS_startVersusCrafts() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startVersusCrafts);
    void RS_showVersusCrafts() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showVersusCrafts); // shows the crafts that the players have chosen
    void RS_showVersusRules() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showVersusRules); // the picture, the name and the rules of the chosen level
    void RS_startVersusScores() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startVersusScores); // these two: who has won, after a level for several players
    void RS_startVersusRaceResult() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startVersusRaceResult);
    void RS_countVersusResult(int winner) NAMED(FrontendCoreImpl__OrthoStateManager__RS_countVersusResult); // for the names that the players use. 1 or 2, 0: none
    void RS_startMain() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startMain);
    // What a player has reached in the level, to compare it with what he needs for a medal. With two players and is_single 0: both together.
    void RS_resultsGetMedalStats(MedalRequirements *result, int player, int is_single) NAMED(RS_resultsGetMedalStats);
    void RS_startGallery() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startGallery); // the music hall or the art gallery, by page_state
    void RS_showVersusKinds() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showVersusKinds); // these two: the two halves of the page that RS_startVersusKinds sets up
    void RS_showVersusPilots() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showVersusPilots);
    void RS_showVersusNames() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showVersusNames);
    void RS_setBackgroundMovie(int movie) NAMED(FrontendCoreImpl__OrthoStateManager__RS_setBackgroundMovie);
    int RS_getSet()
    {
        if (!menu)
            return 0;
        return menu->set;
    }
    void RS_setSet(unsigned char set)
    {
        if (menu)
            menu->set = set;
    }
    FrontendTransition *RS_getTransition()
    {
        if (!menu)
            return 0;
        return &menu->transition;
    }
    int RS_getLightSet(int light)
    {
        if (menu)
            return menu->light_sets[light];
        return 1;
    }
    float RS_getTime() NAMED(FrontendCoreImpl__OrthoStateManager__RS_getTime);
    void RS_useSet(int set) NAMED(FrontendCoreImpl__OrthoStateManager__RS_useSet); // sets up the other one of the two pages from now on
    void RS_showNames() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showNames); // of the players, while they type them
    void RS_placeSongTitle(); // see song_title.h
    void RS_updateGallery() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateGallery);
    void RS_updateMain() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateMain);
    void RS_updateLeaders() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateLeaders);
    void RS_updateGameSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateGameSettings);
    void RS_startResetSettings(const char *title) NAMED(FrontendCoreImpl__OrthoStateManager__RS_startResetSettings); // the texts of the next three: are you sure?
    void RS_startResetGameSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startResetGameSettings);
    void RS_startResetVideoSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startResetVideoSettings);
    void RS_startResetSoundSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startResetSoundSettings);
    void RS_updateVideoSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateVideoSettings);
    void RS_startProgressive() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startProgressive); // these two: can the player see the new picture?
    void RS_updateProgressive() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateProgressive);
    void RS_updateSoundSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateSoundSettings);
    void RS_updateVolume() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateVolume);
    void RS_startLanguages() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startLanguages);
    void RS_updateLanguages() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateLanguages);
    void RS_showLanguages() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showLanguages);
    void RS_updateMovie() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateMovie);
    void RS_startCantSave() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startCantSave);
    void RS_startNames() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startNames); // the players type their names
    void RS_updateNames() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateNames);
    void RS_startConfirmNames() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startConfirmNames);
    void RS_updateConfirmNames() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateConfirmNames);
    void RS_startEraseGame() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startEraseGame);
    void RS_startWon() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startWon); // these two: after a level that was won or lost
    void RS_startLost() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startLost);
    void RS_updateResults() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateResults); // for each frame of the page with the results
    void RS_startGameOver() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startGameOver);
    void RS_startResetVersusRules() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startResetVersusRules);
    void RS_startVersusRules() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startVersusRules); // the level for several players is chosen and gets its rules
    void RS_drawGlow(Viewport *viewport) NAMED(FrontendCoreImpl__OrthoStateManager__RS_drawGlow); // draws the background into its texture
    // The best medal that these results are enough for, if the player does not have it yet. is_ace can be 0.
    int RS_findMedal(const MedalRequirements *stats, int *is_ace) NAMED(FrontendCoreImpl__OrthoStateManager__RS_findMedal);
    void RS_countResult() NAMED(FrontendCoreImpl__OrthoStateManager__RS_countResult); // what was reached in the level belongs to the player now
    void RS_showSong() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showSong); // its name in the music hall, between two arrows
    void RS_setPoints(int player, int points) NAMED(FrontendCoreImpl__OrthoStateManager__RS_setPoints);
    int RS_getPoints(int player)
    {
        int number;

        if (player == 0)
            number = 0;
        else
            number = 1;
        return versus.points[number];
    }
    void RS_startTimeLimit(int timer) NAMED(FrontendCoreImpl__OrthoStateManager__RS_startTimeLimit); // sets a timer of the level to the time limit of its rules
    void RS_startTargetScore(int counter) NAMED(FrontendCoreImpl__OrthoStateManager__RS_startTargetScore); // sets a number of the level to the target score of its rules
    void RS_drawBehind(Viewport *viewport) NAMED(FrontendCoreImpl__OrthoStateManager__RS_drawBehind);
    void RS_placeCamera() NAMED(FrontendCoreImpl__OrthoStateManager__RS_placeCamera); // puts the camera of the first view where the menu is seen from
    void RS_drawInFront(Viewport *viewport) NAMED(FrontendCoreImpl__OrthoStateManager__RS_drawInFront);
    void RS_drawSlider() NAMED(FrontendCoreImpl__OrthoStateManager__RS_drawSlider);
    void RS_updateResetVersusRules() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateResetVersusRules);
    void RS_updateResetVideoSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateResetVideoSettings);
    void RS_startMovie() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startMovie);
    void RS_startLevelPage() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startLevelPage);
    void RS_updateLevelPage() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateLevelPage);
    void RS_startMenuPage() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startMenuPage);
    void RS_updateMenuPage() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateMenuPage);
    void RS_updateVersusScores() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateVersusScores); // these two: after a level for two players
    void RS_updateVersusRaceResult() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateVersusRaceResult);
    void RS_updateOptions() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateOptions);
    void RS_updateResetGameSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateResetGameSettings);
    void RS_startInterlace() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startInterlace);
    void RS_showSoundMode() NAMED(FrontendCoreImpl__OrthoStateManager__RS_showSoundMode);
    void RS_updateResetSoundSettings() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateResetSoundSettings);
    void RS_updateCantSave() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateCantSave);
    void RS_startSave() NAMED(FrontendCoreImpl__OrthoStateManager__RS_startSave);
    void RS_updateEraseGame() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateEraseGame);
    void RS_updateGameOver() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateGameOver);
    void RS_updateTraining() NAMED(FrontendCoreImpl__OrthoStateManager__RS_updateTraining);
};

// Another part of the menus below; nothing uses it.
struct SwitchState {
    int unk_0;
    int unk_4;
};

// The menu with the levels for two players.
struct CoopStateManager : StateManager, StateManagerShared, SwitchState {
    FElevelSelect *level_select;

    virtual int RS_start() NAMED(FrontendCoreImpl__CoopStateManager__RS_start);
    virtual int RS_end() NAMED(FrontendCoreImpl__CoopStateManager__RS_end);
    virtual int RS_update(float seconds) NAMED(FrontendCoreImpl__CoopStateManager__RS_update);
    virtual int unk_20();
    virtual ~CoopStateManager();
};

// The same for one player.
struct CampainStateManager : StateManager, StateManagerShared, SwitchState {
    FElevelSelect *level_select;

    virtual int RS_start() NAMED(FrontendCoreImpl__CampainStateManager__RS_start);
    virtual int RS_end() NAMED(FrontendCoreImpl__CampainStateManager__RS_end);
    virtual int RS_update(float seconds) NAMED(FrontendCoreImpl__CampainStateManager__RS_update);
    virtual int unk_20();
    virtual ~CampainStateManager();
};

// Shows the credits. They come after the last mission, or from the main menu.
struct CreditsStateManager : StateManager, StateManagerShared, SwitchState {
    virtual int RS_start() NAMED(FrontendCoreImpl__CreditsStateManager__RS_start);
    virtual int RS_end() NAMED(FrontendCoreImpl__CreditsStateManager__RS_end);
    virtual int RS_update(float seconds) NAMED(FrontendCoreImpl__CreditsStateManager__RS_update);
    virtual int unk_20();
    virtual ~CreditsStateManager();
};

// Shows a movie of the intro: see frontend_intro_movie.
struct IntroStateManager : StateManager, StateManagerShared, SwitchState {
    virtual int RS_start() NAMED(FrontendCoreImpl__IntroStateManager__RS_start);
    virtual int RS_end() NAMED(FrontendCoreImpl__IntroStateManager__RS_end);
    virtual int RS_update(float seconds) NAMED(FrontendCoreImpl__IntroStateManager__RS_update);
    virtual int unk_20();
    virtual ~IntroStateManager();
};

}

enum { SONG_COUNT = 158 };

// A song in the music hall.
struct GallerySong {
    char song[50]; // "mus_..."
    char name[50]; // the one that is shown
    unsigned char unk_64[0x6c - 0x64];
    unsigned char volume;
    unsigned char unk_6d[0x70 - 0x6d];
};

enum {
    GALLERY_IDLE = 0,
    GALLERY_LOADED = 1, // the song and its sounds are being loaded
    GALLERY_PLAYS = 2,
    GALLERY_STOPS = 3 // it is faded out
};

// What the music hall knows of a song.
struct AudioGallerySong {
    SongInfo info;
    int set; // the SoundSet with its sounds
    unsigned char unk_10; // 0
};

// Plays the songs in the music hall.
struct AudioGallery {
    AudioGallerySong songs[SONG_COUNT];
    unsigned short song; // the one that is loaded or played, 65535: none
    unsigned char unk_c5a; // what RS_init got
    unsigned char state; // GALLERY_...

    // Those that return int return 1 if it worked.
    int RS_init(int new_unk_c5a) NAMED(AudioGallery__RS_init); // finds the data of all songs
    int RS_getSongCount() NAMED(AudioGallery__RS_getSongCount);
    int RS_getSongName(unsigned short song, char *name) NAMED(AudioGallery__RS_getSongName); // copies the name that is shown
    unsigned char RS_getState() NAMED(AudioGallery__RS_getState);
    int RS_loadSong(unsigned short new_song) NAMED(AudioGallery__RS_loadSong);
    int RS_musicZonePlay() NAMED(AudioGallery__RS_musicZonePlay); // starts the song that is loaded
    int RS_unload() NAMED(AudioGallery__RS_unload); // after RS_stop: gives the memory of the song back
    int RS_stop() NAMED(AudioGallery__RS_stop); // the song gets quiet and ends
    int fn_7F5CD300() NAMED(fn_7F5CD300); // does nothing and returns 1
};

// All menus of the game.
struct Frontend : FrontendCore {
    FrontendCoreImpl::StateManager *manager; // of the menu that is on
    FrontendCoreImpl::OrthoStateManager main_menu;
    FrontendCoreImpl::CoopStateManager coop;
    FrontendCoreImpl::CampainStateManager campaign;
    FrontendCoreImpl::CreditsStateManager credits;
    FrontendCoreImpl::IntroStateManager intro;

    Frontend() NAMED(Frontend__ctor);
    void RS_setMenu(int menu, FrontendCoreImpl::StateManager *new_manager)
    {
        next_menu = menu;
        manager = new_manager;
    }
};

// The level that shows the menus.
struct LEVEL_frontend : GAMElevel {
    static int RS_getNumber();
    static const char *RS_getName();

    int unk_6f8; // nothing uses it

    LEVEL_frontend() NAMED(LEVEL_frontend__ctor);
    int RS_isDrawingPicture() NAMED(LEVEL_frontend__RS_isDrawingPicture); // whether the main menu draws a picture for its background at the moment
    unsigned char RS_getSet() NAMED(LEVEL_frontend__RS_getSet); // which of the two pages of the main menu is set up now
    // One of its passes of the renderer (RS_mainMenuDraw); view and camera are what every pass gets.
    void RS_drawMainMenu(int view, Viewport *viewport, ViewCamera *camera) NAMED(LEVEL_frontend__RS_drawMainMenu);
    virtual ~LEVEL_frontend();
    virtual void RS_overrideDefaults();
    virtual void RS_levelStart();
    virtual void RS_setLights();
    virtual int RS_getNextStep();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_updateCameras(float seconds);
    virtual void RS_free();
};

extern "C" {

extern Frontend *current_frontend;
extern Frontend frontend_menus; // the one that current_frontend points to
extern const VersusLevel *const versus_levels[VERSUS_KIND_COUNT]; // the levels of each kind
extern const char *letter_picture_names[LETTER_PICTURE_COUNT]; // the pictures that are letters: medals and large words
extern const char *transition_image_names[2]; // the pictures of the two transitions with an edge: "verticleWipe" and "circularWipe"
extern const Color menu_glow_color; // of the background's picture
extern const char *level_name_texts[]; // the texts with the names of all levels, by their numbers
extern const char *craft_select_text_names[10]; // these two: texts of the page where the players choose their crafts
extern const char *craft_select_rule_text_names[9];
extern const unsigned char versus_level_counts[]; // how many levels of each kind (VERSUS_KIND_COUNT) there are, with those that can be locked
extern const char *const versus_level_name_texts[VERSUS_LEVEL_COUNT - 1]; // the texts with the names of the levels, in the order of versus_level_numbers
extern const char *const versus_level_description_texts[VERSUS_LEVEL_COUNT - 1]; // the same: the texts that describe them
extern const unsigned char versus_level_numbers[VERSUS_LEVEL_COUNT]; // the numbers of the levels for several players
extern OBJcredits *frontend_credits; // the one of the menus
void RS_frontendSetIntroMovie(unsigned char movie); // sets frontend_intro_movie
extern unsigned char frontend_intro_movie; // INTRO_...: what IntroStateManager shows

void RS_frontendCoreCreateTexts(FrontendCore *core); // makes both sets of texts
void RS_frontendCoreFreeTexts(FrontendCore *core);
void RS_frontendCoreUseTextSet(FrontendCore *core, int set); // which of them is used from now on
extern const GallerySong gallery_songs[SONG_COUNT];
enum { PASSCODE_COUNT = 52, PASSCODE_LENGTH = 8, NO_PASSCODE = 53 };
extern "C" const unsigned char passcode_digests[PASSCODE_COUNT][SHA1_DIGEST_SIZE]; // the digests of all passcodes
extern AudioGallery audio_gallery;
extern LEVEL_frontend *frontend_level; // the level while it is on, else 0
float RS_frontendGetTime(); // the time of the main menu, for its light and for what swings there
void RS_frontendSetPoints(int player, int points); // these: see the methods of the main menu
void RS_frontendSetLevelWon(int is_set); // FRONTEND_LEVEL_WON
void RS_frontendGetLastLevel(int *level, int *part); // FrontendCore::last_level and last_part
int RS_frontendGetHangar(int *hangar); // whether the hangar comes before the level that was chosen, and which one
void RS_frontendStartTimeLimit(int timer);
void RS_frontendStartTargetScore(int counter);
extern const Color craft_strip_color; // these two: of the pictures of FrontendStrip
extern const Color craft_strip_glow_color;
extern const Color blueprint_dark_tile_glow_color; // these four: of the tiles of FrontendArcs. The first and the third one: in the second pass
extern const Color blueprint_dark_tile_color;
extern const Color blueprint_bright_tile_glow_color;
extern const Color blueprint_bright_tile_color;
extern const Color blueprint_picture_glow_color; // these two: of its other pictures, in the second pass and in the first one
extern const Color blueprint_picture_color;
void RS_frontendFreeSidePictures(); // frees the pictures from the side, if there are any
void RS_frontendPrepareFlatPictures(); // gets ready to draw the flat pictures of the main menu
void RS_frontendFreePageMethods(FrontendCoreImpl::OrthoStateManager *manager); // frees its memory
void RS_mainMenuDraw(int view, Viewport *viewport, ViewCamera *camera); // draws the main menu, as a pass of the renderer

}

#endif
