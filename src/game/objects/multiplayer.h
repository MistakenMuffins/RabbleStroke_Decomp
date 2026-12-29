#ifndef MULTIPLAYER_H
#define MULTIPLAYER_H

#include "animation/curve.h"
#include "graphics/image.h"
#include "level_data/level_data.h"
#include "objects/object.h"
#include "scripts/script.h"
#include "shading/tev.h"

// The versus mode in which the players capture bases.

struct L3DcraftPlace;
struct L3DcraftSelect;

// A symbol in the level that turns, and that each player sees or doesn't see for himself.
struct OBJcraftSelect : R3Object {
    int symbol_colors; // which of craft_select_symbol_colors
    int is_change; // 0: a player who comes to it only starts a script
    float opacity[2]; // of its symbol, for each player
    float symbol_angle[2]; // in degrees, for each player
    float symbol_size;
    float far_distance; // from near_distance to this one the symbol gets larger, and is drawn higher up
    float near_distance;
    float far_growth;
    float far_height;

    OBJcraftSelect(int type) : R3Object(type) {}
    virtual void RS_draw(int mode) NAMED(OBJcraftSelect__RS_draw);
    virtual void RS_update() NAMED(OBJcraftSelect__RS_update);
};

// CraftSelectSlot::state.
enum {
    CRAFT_SLOT_OFF = 0,
    CRAFT_SLOT_WAITS = 1, // for a player
    CRAFT_SLOT_CHANGES = 2, // the player gets the craft
    CRAFT_SLOT_COMES = 3, // the player comes to it
    CRAFT_SLOT_LEAVES = 4, // he has the craft, and is still near
    CRAFT_SLOT_LEAVES_SCRIPT = 5, // the same after a script was started
    CRAFT_SLOT_IS_NEW = 6 // it was just made, and waits until nobody is near
};

// OBJcraftSelectAI::symbol_state.
enum { SYMBOL_HIDDEN = 0, SYMBOL_APPEARS = 1, SYMBOL_SHOWN = 2, SYMBOL_GOES = 3 };

enum { CRAFT_SLOT_COUNT = 2, CRAFT_PLACE_COUNT = 5 };

// The change of one player.
struct CraftSelectSlot {
    int state; // CRAFT_SLOT_...
    L3DcraftPlace *place; // where his old craft goes, or 0
    int player; // or -1
};

// A place in the level where a player gets another craft.
struct OBJcraftSelectAI : OBJcraftSelect {
    int has_unk_b0; // the level data has a number there
    L3Dobject *carrier; // what it moves with, or 0
    // Where these are as seen from the carrier.
    Matrix34 own_matrix;
    Matrix34 craft_matrix;
    Matrix34 place_matrices[CRAFT_PLACE_COUNT];
    CraftSelectSlot slots[CRAFT_SLOT_COUNT];
    int slot; // the one that is looked at now, or -1
    int slot_count; // how many players change at once
    int is_for_two; // 1: both players change to one craft
    int is_done; // it is removed as soon as the symbol is hidden
    int is_off;
    float show_distance; // a player who is nearer sees the symbol
    float take_distance; // and nearer than this he changes
    int symbol_state[2]; // SYMBOL_..., for each player
    int has_landscape; // which of craft_symbol_hide_factors
    float radar_time; // for the blinking on the radar
    L3DcraftSelect *l3d_select; // the level data that it was made from

    OBJcraftSelectAI(int type) : OBJcraftSelect(type) {}

    int RS_getState() const
    {
        if (slot >= 0)
            return slots[slot].state;
        return slots[0].state;
    }

    PLAYER *RS_getPlayer();

    // Whether there is a player for each slot.
    bool RS_isFull() const
    {
        int i;

        for (i = 0; i < slot_count; i++) {
            if (slots[i].state != CRAFT_SLOT_CHANGES && slots[i].state != CRAFT_SLOT_LEAVES)
                break;
        }
        return i >= slot_count;
    }

    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJcraftSelectAI__RS_initFromLevel);
    virtual void RS_update();
    static OBJcraftSelectAI *RS_create(int type) NAMED(OBJcraftSelectAI__RS_create);
    virtual void RS_delete();
};

// The kinds of points that OBJplayerVsModeSettings counts.
enum { BASE_NO_POINTS = 3 };

enum {
    BASE_STAGE_COUNT = 6,
    BASE_LATER_STAGES = 4, // from stage 2 on
    BASE_LAST_STAGE = BASE_STAGE_COUNT - 1,
    BASE_GUARD_COUNT = 2
};

// One of the later stages of a base in the level data.
struct BaseStageSettings {
    int health; // that the base gets
    int time; // until the next stage, in seconds
    unsigned int building; // these are handles of level data
    unsigned int guards[BASE_GUARD_COUNT]; // the base makes them with this stage, and probably removes them
                                           // when it is destroyed
    int script; // in bytes from the start of the L3Dobject, 0: none
};

// The level's data about a base.
struct BaseSettings : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    int hit_script; // runs whenever the base is hit; like all scripts: in bytes from the start of the L3Dobject, 0: none
    unsigned int first_stage; // that it has at the start
    int first_team; // that it belongs to at the start, 0: none
    int point_kind;
    float point_time; // so often its owner gets points, in seconds
    unsigned int free_building; // what is there while it is free
    int free_script;
    int capture_time; // these two for stage 1
    int capture_script;
    BaseStageSettings later_stages[BASE_LATER_STAGES];
};

// What RS_baseGetStage finds out about a stage.
struct BaseStage {
    unsigned int building; // see BaseStageSettings; 0: none
    unsigned int guards[BASE_GUARD_COUNT];
    int time;
    union {
        int script_distance;
        const void *script;
    };
    int health;
};

struct OBJmultiPlayerTAG_BuildingAI;

struct OBJmultiPlayerTAG_Base : OBJcraftSelect {
    unsigned char unk_184[0x188 - 0x184];
    BaseSettings *settings;
    int team; // 2 for the first player, 3 for the second
    int owner; // the number of the player who has captured it, or -1
    float point_time_left;
    float stage_time_left;
    int stage; // how much of it has been built; 0 until it is captured
    int building_handles[BASE_STAGE_COUNT]; // these three: for each stage; -1: none
    float unk_1b8[BASE_STAGE_COUNT];
    int guard_handles[BASE_STAGE_COUNT][BASE_GUARD_COUNT];
    L3DaiModePart ai_mode; // what its buildings and guards get
    Vec3 bar_position;
    float shown_stage; // follows stage - 1 slowly

    int full_health;
    float bar_half_width; // of its health bar
    float bar_half_height;
    float bar_near_distance; // further away the bar gets larger
    float bar_growth; // so much for each unit of distance

    OBJmultiPlayerTAG_Base(int type) : OBJcraftSelect(type) {}
    void RS_init(L3Dobject *settings) NAMED(OBJmultiPlayerTAG_Base__RS_init);
    virtual void RS_update();
    virtual void RS_draw(int mode) NAMED(OBJmultiPlayerTAG_Base__RS_draw);
    virtual int RS_handleMessage(Message *message);
    virtual void RS_delete();
    static int RS_load(L3Dobject *l3d_obj) NAMED(OBJmultiPlayerTAG_Base__RS_load);
};

// One of the buildings of a base.
struct OBJmultiPlayerTAG_BuildingAI : OBJsimple {
    int base_handle; // -1 at first
    int team; // 0 at first; 2 and 3 have a color of their own
    float opacity; // 0 to 255
    float color_change; // 0 to 1
    Color old_color;

    OBJmultiPlayerTAG_BuildingAI(int type) : OBJsimple(type) {}
    virtual void RS_init(L3Dobject *l3d_obj);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

// The colors in base_colors.
enum { BAR_FRAME, BAR_BACKGROUND, BAR_FULL = 6, BAR_EMPTY, BAR_COLOR_COUNT };

// A text that a versus mode shows; alpha is a curve for its opacity. OBJplayerVsModeSettings has these from 0x25c on.
struct VsModeText {
    TextImage *image;
    const char *text; // 0 when the text comes from the game's language file
    Curve alpha;
    float x;
    float y;
    float scale;

    VsModeText() NAMED(VsModeText__ctor); // makes the image; everything else is 0, the scale 1
    ~VsModeText();
};

struct RaceTexts {
    VsModeText time;
    VsModeText winner;

    void RS_step(float seconds)
    {
        RS_curveStep(&time.alpha, seconds);
        RS_curveStep(&winner.alpha, seconds);
    }
};

enum { VS_MODE_PLAYER_COUNT = 4, RACE_TIME_LENGTH = 10 };

// Where the numbers of the versus modes are on the screen.
struct VsModeLayout {
    float counter_size;
    float timer_size;
    float unk_8;
    float timer_y;
    struct {
        int kind;
        float x;
        float y;
    } counters[2]; // for each player
};

enum { VERSUS_DOGFIGHT, VERSUS_RAMPAGE, VERSUS_TAG, VERSUS_SPECIAL, VERSUS_KIND_COUNT }; // the kinds of levels for several players, as the main menu shows them

enum { VERSUS_TYPE_CAMPAIGN = 1, VERSUS_TYPE_COOP = 2, VERSUS_TYPE_VERSUS = 3, VERSUS_TYPE_RACE = 4 };

// The game for several players that was chosen in the main menu, and how it ended.
// VersusGame::result: the player has left the level in the pause menu, or one of the two has no lives left.
enum { VERSUS_GIVEN_UP = 253, VERSUS_SECOND_OUT = 254, VERSUS_FIRST_OUT = 255 };

struct VersusGame {
    unsigned char type; // VERSUS_TYPE_...
    unsigned char kind; // VERSUS_...
    unsigned char number; // of the level among those of its kind
    unsigned char player_count;
    unsigned char unk_4;
    unsigned char time_limit_timer; // which timer of the level it is
    unsigned char result; // how the level ended. 0: nothing yet, else VERSUS_..., or the number that the script gave: in a mission, which way it was lost
    unsigned char unk_7;
    float times[2]; // of the players, in a race
    int points[VS_MODE_PLAYER_COUNT];
};

// What RS_versusModeGivePointsForKill gives points for.
enum { POINTS_KIND_0, POINTS_KIND_1, POINTS_KIND_2 };

// The level data of an OBJplayerVsModeSettings.
struct L3DversusMode : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int points_0; // for POINTS_KIND_0, and so on
    int points_1;
    int points_2;
    int points_other; // for a player whose own object is destroyed with 9 as its killer (RS_versusModeGivePointsForKill)
    unsigned int point_counters[2]; // handles: these counters of the level's scripts get the points of the two players
    unsigned char unk_68[0x74 - 0x68];
    unsigned int goal; // a handle: the area that has to be reached in a race
};

struct OBJplayerVsModeSettings : R3Object {
    L3DversusMode *l3d_mode; // the level data that it was made from
    const L3Dobject *goal; // the area that has to be reached; 0 if it is not a race
    int points[VS_MODE_PLAYER_COUNT];
    int points_to_win; // 0: any number
    float time_left; // below 0: there is no limit
    float counter_fade[VS_MODE_PLAYER_COUNT]; // the counters move while the player's cross for orders is open
    int loses_points; // a player does, for what he destroys on his own side
    int wingmen_give_points; // 1; if it were 0, killers from 4 to 7 would give no points
    int has_arrived[VS_MODE_PLAYER_COUNT];
    int has_winner;
    Curve brightness[VS_MODE_PLAYER_COUNT]; // of the player's part of the screen, probably
    float race_times[VS_MODE_PLAYER_COUNT];
    char race_time_texts[VS_MODE_PLAYER_COUNT][RACE_TIME_LENGTH];
    RaceTexts race_texts[VS_MODE_PLAYER_COUNT];

    OBJplayerVsModeSettings(int type) : R3Object(type) {}
    void RS_initFromLevel(L3Dobject *l3d_mode) NAMED(OBJplayerVsModeSettings__RS_initFromLevel);
    virtual void RS_update() NAMED(OBJplayerVsModeSettings__RS_update); // for one frame
    static int RS_load() NAMED(OBJplayerVsModeSettings__RS_load);
    virtual void RS_delete();
};

extern "C" {

extern const Color base_colors[BAR_COLOR_COUNT];
extern const Color base_team_colors[3]; // of the teams: none (white), 2 and 3
extern int versus_mode_handle; // the handle of the OBJplayerVsModeSettings, or -1
extern int lbl_800A0AC8;

// Base and buildings
void RS_baseGetStage(BaseStage *result, BaseSettings *settings, int stage);
OBJmultiPlayerTAG_BuildingAI *RS_baseGetBuilding(OBJmultiPlayerTAG_Base *base, int stage); // its building, or 0
R3Object *RS_baseGetGuard(OBJmultiPlayerTAG_Base *base, int stage, int guard); // one of its guards, or 0
void RS_baseBuildingSetTeam(OBJmultiPlayerTAG_BuildingAI *building, int base_handle, int team); // sets whom it belongs to
// Starts a stage: makes its objects and runs its script. sender_handle: who has caused it.
void RS_baseStartStage(OBJmultiPlayerTAG_Base *base, int stage, int sender_handle, int is_complete, int is_quiet);
void RS_versusModeForbidWingmen(); // no wingmen are made in the level
void RS_versusModeForbidClass(int object_class); // no object of this class is made in the level
void RS_versusModeFindFont(); // finds the font
void RS_versusModeForgetFont(); // forgets it

extern const Color craft_select_symbol_colors[][3]; // of the symbol of OBJcraftSelect: the two that it changes between, and that of the light around it
extern float craft_symbol_hide_factors[2]; // from so many times show_distance on the symbol goes away; the second for levels with a landscape

int RS_craftSelectRemoveModel(OBJcraftSelect *select); // takes its model away
int RS_craftSelectSetSymbolModel(OBJcraftSelect *select, const char *model_name, int unk_r5, int unk_r6); // gives it a model; returns whether it has one
void RS_craftSelectUpdateWaiting(OBJcraftSelectAI *select); // what the current slot does when it waits,
void RS_craftSelectUpdateComing(OBJcraftSelectAI *select); // when a player comes,
void RS_craftSelectUpdateChanging(OBJcraftSelectAI *select); // when he changes
void RS_craftSelectUpdateLeaving(OBJcraftSelectAI *select); // and until he leaves
void RS_craftSelectMoveWithCarrier(OBJcraftSelectAI *select); // moves it and what belongs to it with its carrier
// Moves the object of a handle with the carrier. Only the last three arguments are used.
void RS_craftSelectMoveObject(OBJcraftSelectAI *select, Matrix34 place, unsigned int handle, Matrix34 carrier_matrix);
void RS_craftSelectChoosePlace(OBJcraftSelectAI *select); // chooses the best free place for the old craft of the current player
float RS_craftPlaceGetFit(const L3DcraftPlace *place, int type); // how well it fits a craft, a PLAYER::PLAYER_TYPE: from 0 to 1
void RS_craftSelectSetOff(OBJcraftSelectAI *select, int is_off); // turns it off or on
int RS_craftSelectHasPlayer(OBJcraftSelectAI *select, int player); // whether this player has a slot
int RS_craftSelectCountWaiting(OBJcraftSelectAI *select); // how many slots wait for a player
PLAYER *RS_craftSelectGetPlayer(OBJcraftSelectAI *select); // the player of the current slot
// Works out where the object of a handle is as seen from the carrier.
void RS_craftSelectGetPlaceOnCarrier(OBJcraftSelectAI *select, Matrix34 result, unsigned int handle, L3Dobject *carrier);
void RS_craftSelectGetOldCraftPlace(OBJcraftSelectAI *select, Transform *result); // where the old craft of the current player goes
void RS_craftSelectSetState(OBJcraftSelectAI *select, int state); // sets the state of the current slot, or of all if there is none

// Draws a rectangle in one color, from -half_height to half_height.
void RS_baseDrawBar(OBJmultiPlayerTAG_Base *base, Matrix34 matrix, float left, float right, float half_height, const Color *color);
void RS_baseUpdateCapture(OBJmultiPlayerTAG_Base *base);
void RS_baseSetTeam(OBJmultiPlayerTAG_Base *base, int team, int stage, int is_quiet); // gives it to a team; is_quiet: without the script of the stage
void RS_baseUpdateStage(OBJmultiPlayerTAG_Base *base); // builds the next stage when it is time
extern VsModeLayout versus_mode_layout;

void RS_versusTextShow(VsModeText *text, const char *string); // shows it
void RS_versusTextShowByName(VsModeText *text, const char *name); // shows the text with this name from the game's language file
void RS_versusTextSetPosition(VsModeText *text, float x, float y);
void RS_versusTextSetScale(VsModeText *text, float scale);
void RS_versusTextFadeIn(VsModeText *text, float time); // fades it in
void RS_raceTextsSetOpacity(RaceTexts *texts, float opacity); // of the rest of what is on the screen
inline void RS_addPoints(OBJplayerVsModeSettings *settings, int player, int points)
{
    settings->points[player] += points;
    if (settings->points[player] < 0)
        settings->points[player] = 0;

    int counter;
    if ((player == 0 && (counter = RS_getHandleIndex(settings->l3d_mode->point_counters[0])) >= 0)
        || (player == 1 && (counter = RS_getHandleIndex(settings->l3d_mode->point_counters[1])) >= 0))
        level_counters[counter & 127] = settings->points[player];
}

VersusGame *RS_frontendGetVersusGame();
OBJplayerVsModeSettings *RS_versusModeGet(); // the only one, or 0
void RS_versusModeGivePointsForKill(OBJplayerVsModeSettings *settings, L3Dobject *l3d_target, L3Dobject *l3d_sender, int kind); // the same for something that was destroyed; kind: see POINTS_KIND_0
void RS_versusModeGivePoints(OBJplayerVsModeSettings *settings, int player, int point_kind); // gives the player points

}

#endif
