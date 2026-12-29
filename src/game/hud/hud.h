#ifndef HUD_H
#define HUD_H

// What the game draws over the picture.

#include "hud/hud_switches.h"
#include "graphics/image.h"
#include "math/vector.h"
#include "graphics/view.h"
#include "graphics/viewport.h"

// The parts that hang in the cockpit as panels of their own.
enum { HUD_PANEL_COMMAND_CROSS, HUD_PANEL_RADAR, HUD_PANEL_CROSSHAIR, HUD_PANEL_HEALTH, HUD_PANEL_COUNT };

// All of it.
struct Hud {
    float opacity[2]; // of each player's part; the two are multiplied
    float fade[2];
    unsigned char is_on;
    unsigned char player_count;
    unsigned char is_hidden;
    unsigned char is_on_panels[2]; // for each player: a part of it was drawn in the cockpit in this frame, not over the picture
    unsigned char unk_15[3];
    Matrix34 panels[2][HUD_PANEL_COUNT]; // where the panels in each player's cockpit are

    Hud() : is_on(0), is_hidden(0) {}

    int RS_getFirstPlace() { return player_count == 1 ? 0 : 1; } // in lists of places: the first one is for the whole screen
    unsigned int RS_getPlayerCount() const { return player_count; }
    int RS_isOnPanels(int player) { return is_on_panels[player] != 0; }
    float RS_getOpacity(int player) { return opacity[player] * fade[player]; }
};

// Where a picture of the HUD is drawn.
struct HudPlace {
    float x; // -1 to 1, or in pixels for RS_hudSetPlace and RS_hudSetPanel
    float y;
    float scale_x;
    float scale_y;
};

// So many pixels next to that place.
struct HudOffset {
    short x;
    short y;
    int alignment; // how the picture lies around that place: IMAGE_DRAW_...
};

// Lets a part of the HUD glow: what is drawn between RS_hudGlowBegin and RS_hudGlowEnd is copied from the screen into a texture and
// blurred, and RS_hudGlowDraw adds it to the picture. How bright it is changes in every frame, at random.
struct HudGlow {
    unsigned short x; // in pixels, like all sizes here
    unsigned short y;
    unsigned short width; // 0: nothing was drawn
    unsigned short height;
    unsigned short border; // the texture is so much larger on each side
    unsigned short largest_width; // that fits into pixels
    unsigned short largest_height;
    float blur;
    unsigned char blur_count;
    Color color;
    Viewport viewport;
    TextureObject texture;
    int was_writing_alpha; // before RS_hudGlowBegin
    int display_changes; // display_change_count when the texture was set up
    void *pixels;
    unsigned char lowest_alpha;
    unsigned char highest_alpha;

    void RS_clear() // nothing was drawn
    {
        height = 0;
        width = 0;
    }

    void RS_setLight(float new_blur, int new_blur_count, const Color &new_color, int new_lowest_alpha, int new_highest_alpha);

    HudGlow() NAMED(HudGlow__ctor);
    ~HudGlow();
};

enum { RADAR_BLIP_COUNT = 127, RADAR_BLIP_KIND_COUNT = 4 };

// Flags of a blip; the first two bits are its kind.
enum {
    RADAR_BLIP_KIND = 3,
    RADAR_BLIP_WHITE = 4, // instead of the color of its kind
    RADAR_BLIP_ABOVE = 8, // it is as high as the player or higher, so it is drawn after the radar itself
    RADAR_BLIP_HIDDEN = 64, // not in this frame; for the player himself, and for what flickers in the noise (Radar::fade)
    RADAR_BLIP_FLAT = 128 // its height doesn't show
};

struct L3DradarGoal; // see level_data.h

enum { RADAR_MAX_GOALS = 32 };

// Whether the arrows are on a radar that show that the goal is far above or below.
enum {
    RADAR_ARROWS_OFF = 0,
    RADAR_ARROWS_ON = 1,
    RADAR_ARROWS_FADING = 2 // still there, but going away
};

// The radar of one player. RS_radarFindBlips works out its blips in every frame: the goal and the objects around the player.
struct Radar {
    Vec3 blip_places[RADAR_BLIP_COUNT]; // on the radar
    float blip_heights[RADAR_BLIP_COUNT]; // how far it is above that, or below 0
    unsigned char blip_flags[RADAR_BLIP_COUNT]; // RADAR_BLIP_...
    unsigned char blip_order[RADAR_BLIP_COUNT]; // their numbers in the order in which they are drawn
    unsigned char unk_8ee[0x9ec - 0x8ee];
    int kind_starts[RADAR_BLIP_KIND_COUNT + 1]; // where the objects of each kind begin; the goal comes before them; the last one: how many blips there are
    int player;
    Transform transform; // what it is drawn around, see RADAR_AROUND_...
    int marks_goal_with_arrow; // the mark of the goal is a small arrow that points at it. UNUSED: always 0
    int blip_objects[RADAR_BLIP_COUNT]; // handles
    float fade; // how much noise disturbs it: 0 to 1 while that is on, -1 to 0 when it ends. At 1 no blips are shown
    int has_no_goal_direction; // set to 1 in every frame
    int goal_object; // number of the one in goals that it points at, or -1
    int goal_count; // -1: not searched for yet
    L3DradarGoal *goals[RADAR_MAX_GOALS]; // all of the level
    Vec3 shown_goal;
    Vec3 goal_place; // the same, from what the radar is drawn around
    Vec3 goal_direction; // that with the length 1
    float shown_part; // 0 to 1: builds up in two seconds
    float delay; // before that
    float shown_time; // in seconds
    L3DradarGoal *only_goal; // if it isn't 0, it points at nothing else
    Vec3 goal; // set by RS_radarsSetGoalPlace, if has_goal is set
    int has_goal;
    int goal_index; // number of the RadarMark that is the goal; -1: none
    int is_goal_waiting; // for a flag of the level's script; then the radar builds up again
    float blink_time; // until the goal's blip changes its color, every half second
    unsigned char is_blink_on;
    unsigned char arrow_state; // RADAR_ARROWS_...
    float arrow_opacity; // follows arrow_state in a quarter of a second
    float arrow_time; // 0 to 1 over and over again, for the arrows that show whether something is above or below
    float warning_opacity; // follows is_warning_on in one second
    float warning_angle; // in radians; one turn in a second
    int is_warning_on;
    int is_on;
    HudGlow glow;

    Radar(int player) NAMED(Radar__ctor);
};

enum { RADAR_ARROW_COUNT = 4 };

// The map of the level on the radars: a texture of the level, or made from the landscape by RS_radarMapMake.
struct RadarMap : public ScreenImage {
    Vec3 place; // of its corner in the world; "mapOffset X" and so on in the registry
    float pixel_size; // in the world; "meters per pixel"
    float world_to_u; // 1 / (pixel_size * its width), and the same for its height
    float world_to_v;
    float shown_u; // how large the part of it is that the radars show, in the texture: twice radar_map_reach in the world
    float shown_v;
    float opacity; // the radar's opacity is multiplied by it: 1 for a map made from the landscape, else 0.75
    int is_repeated; // beyond its edges; "repeat"
    int uses_texture_alpha; // its opacity comes from its texture. UNUSED: always 0
    int is_loaded;

    void RS_updateScale(const float &pixel_size);
};

struct L3Dobject; // see level_data.h
struct WPNplayerSecondary; // see weapon.h, like the next one
struct WPNPlayerBase;
struct WPNbasic; // see object.h

// A goal for the radars that is an object of the level data; they stand in rows, one after another. RS_radarMarksInit makes the list.
struct RadarMark {
    L3Dobject *object;
    Vec3 position;
    short previous; // number of the mark that comes before this one, or -1
    short next; // the goal after this one
    unsigned char unk_14; // UNUSED: always 0
};

// The radars of all players.
struct Radars {
    unsigned char is_on;
    unsigned char is_hidden; // they aren't drawn while it is set
    unsigned char player_count; // 1 or 2
    unsigned char unk_3;

    Radars() : is_on(0) {}
};

// The two UICTX.
struct UIContexts {
    unsigned char is_on;
    unsigned char unk_1[0x4 - 0x1];

    UIContexts() : is_on(0) {}
};

// The kinds of numbers in HudTimer: a time or a number, from a variable of the level's script or set by the game together with
// the place. RS_hudTimersWriteTimes shows the times, RS_hudCountersUpdate the numbers. HUD_TIMER_TEXT is only a text.
enum {
    HUD_TIMER_NUMBER_SCRIPT_TIME = 0,
    HUD_TIMER_NUMBER_TIME = 1,
    HUD_TIMER_NUMBER_VARIABLE = 2,
    HUD_TIMER_NUMBER_COUNT = 3,
    HUD_TIMER_TEXT = 4
};

struct Text; // see texts.h

// A timer ("%d:%02d") or counter ("%ld") on the screen.
struct HudTimer {
    TextImage *image;
    const u16 *text; // a @ in it stands for the number
    float time_left; // of a text, in half seconds; 0: it stays until it is turned off
    float opacity;
    float width; // of the text, from 0 to 1; a small change is left out, so that it doesn't tremble
    int kind; // several can be of the same; decides where it stands. 0 and 1: goes away with that player's part of the HUD
    int state; // HUD_TIMER_UNUSED, ...
    int number_kind; // HUD_TIMER_NUMBER_...
    int is_hidden;
    float x; // 0 to 1 over the whole screen, like y; 0 for counters, below 0 for timers: in the middle
    float y;
    float size; // 0: x and y don't count, it stands where its kind does; below 0: they count, but the text stays as large as it is
    union {
        int variable; // of the level's script, if the number is there
        const Text *shown_text; // of HUD_TIMER_TEXT
    };
    int count; // for HUD_TIMER_NUMBER_COUNT; below 0: the variable is shown
    float time; // for HUD_TIMER_NUMBER_TIME, in seconds; below 0: that of the script
};

enum { HUD_TIMER_UNUSED = 0, HUD_TIMER_APPEARS = 1, HUD_TIMER_SHOWN = 2, HUD_TIMER_DISAPPEARS = 3 };
enum { HUD_TIMER_COUNT = 8 };

struct HudTimers {
    unsigned char is_on;
    unsigned char is_player_hidden[2]; // these two as they were in the last frame
    unsigned char are_all_hidden;
    unsigned char unk_4[0x8 - 0x4];
    HudTimer timers[HUD_TIMER_COUNT];

    HudTimers() : is_on(0) {}
};

enum { HUD_TIMER_ALL_PLAYERS = 2, HUD_TIMER_TRAINING = 5 };

enum {
    COMMAND_MENU_WINGMEN = 0,
    COMMAND_MENU_WINGMEN_STAY = 1, // for a player on foot
    COMMAND_MENU_GROUND = 2, // for those who fight on the ground: defend or retreat
    COMMAND_MENU_EWOKS = 3, // the same on Endor, with a catapult and logs
    COMMAND_MENU_REPAIR = 4, // R2 repairs the craft
    COMMAND_MENU_OPEN = 5, // instead of COMMAND_MENU_GROUND for a player on foot
    COMMAND_MENU_LOCKS = 6, // for the wingmen while the targeting computer has locks
    COMMAND_MENU_VERSUS = 7, // while has_versus_orders is set
    COMMAND_MENU_CONFIRM = 8, // yes or no
    COMMAND_MENU_TRAINING = 9, // the same orders as COMMAND_MENU_LOCKS; while has_training_orders is set
    COMMAND_MENU_COUNT = 10,
    COMMAND_MENU_NONE = 11
};

enum {
    COMMAND_FORM = 0,
    COMMAND_FLEE = 1,
    COMMAND_ATTACK = 2,
    COMMAND_DEFEND = 3,
    COMMAND_RETREAT = 4,
    COMMAND_STAY = 5,
    COMMAND_REPAIR = 6,
    COMMAND_CONFIRM = 7,
    COMMAND_CANCEL = 8,
    COMMAND_TIES = 9,
    COMMAND_GUNS = 10,
    COMMAND_ATST = 11,
    COMMAND_ATPT = 12,
    COMMAND_CATAPULT = 13,
    COMMAND_LOG_ROLL = 14,
    COMMAND_LOG_SWING = 15,
    COMMAND_PLAYER = 16,
    COMMAND_WEAPON = 17,
    COMMAND_OPEN = 18,
    COMMAND_APC = 19,
    COMMAND_SUBS = 20,
    COMMAND_NONE = 22
};

// More textures after those of the commands.
enum {
    COMMAND_IMAGE_CROSS = 21, // sComCross
    // The signs in the middle of the cross:
    COMMAND_IMAGE_REPAIR_SIGN = 22, // sComCrossR2
    COMMAND_IMAGE_GROUND_SIGN = 23, // sComCrossGR
    COMMAND_IMAGE_EWOKS_SIGN = 24, // sComCrossEW
    COMMAND_IMAGE_COUNT = 25
};

// In which menu an order was given.
enum { ORDER_KIND_WINGMEN = 0, ORDER_KIND_EWOKS = 1 /* COMMAND_MENU_GROUND, _EWOKS and _OPEN */, ORDER_KIND_NONE = 2 };
enum { ORDER_TIME_OVER = 0, ORDER_UP = 1, ORDER_RIGHT = 2, ORDER_DOWN = 3, ORDER_LEFT = 4, ORDER_NOT_GIVEN = 5 /* the cross has just opened */, ORDER_NONE = 6 };
enum { COMMAND_DIRECTION_UP = 0, COMMAND_DIRECTION_RIGHT = 1, COMMAND_DIRECTION_DOWN = 2, COMMAND_DIRECTION_LEFT = 3, COMMAND_DIRECTION_NONE = 4 }; // clockwise
enum { COMMAND_NOT_CHOSEN = 255 }; // for RS_commandCrossDrawCommands: none of the four is drawn as the chosen one
// Steps of a cross.
enum {
    COMMAND_CROSS_APPEARS = 0,
    COMMAND_CROSS_OPEN = 1,
    COMMAND_CROSS_DISAPPEARS = 2,
    COMMAND_CROSS_ORDER_GIVEN = 3, // then it closes or asks for a confirmation
    COMMAND_CROSS_CHANGES_MENU = 4,
    COMMAND_CROSS_CLOSED = 5
};

enum { COMMAND_COUNT = 4 }; // at the top, on the right, at the bottom, on the left
enum { COMMAND_USED_LEFT = 1, COMMAND_USED_RIGHT = 2, COMMAND_USED_TOP = 4, COMMAND_USED_BOTTOM = 8, COMMAND_USED_ANY = 15 }; // CommandMenu::used

// The orders that a cross offers.
struct CommandMenu {
    int commands[COMMAND_COUNT]; // their pictures as well
    unsigned char used; // COMMAND_USED_...
    unsigned char is_filled;
    unsigned char is_open; // also while a more important menu is shown instead
};

enum { COMMAND_TARGET_COUNT = 10 };

// The objects that can be attacked with one of the orders.
struct CommandTargets {
    int count;
    unsigned int handles[COMMAND_TARGET_COUNT];
    int is_whole_class[COMMAND_TARGET_COUNT]; // all objects of the same class can be attacked, not only this one
};

struct CommandCross {
    int player;
    int wingman_count;
    unsigned char can_choose;
    unsigned char is_blocked; // can't be opened
    unsigned char is_opened_by_player;
    unsigned char is_on_foot; // the player is on foot; there are other orders then
    float opacity;
    unsigned char chosen_direction; // the direction of the order that was just given, 0 to 3
    unsigned char unk_11; // the next value for was_wingmen_menu_open: 1 at first, then one more
    unsigned char unk_12[0x14 - 0x12];
    float open_delay; // in seconds: when it is over, the menu for the wingmen opens by itself
    float step_time; // how far the step is, 0 to 1; while it is open the seconds until it closes
    float menu_opacity; // the opacity of the menu that is shown, while it changes to another one
    int step; // COMMAND_CROSS_...
    int order; // the last one: ORDER_...
    int order_kind; // ORDER_KIND_...
    CommandMenu menus[COMMAND_MENU_COUNT];
    int menu; // the open one or COMMAND_MENU_NONE
    int next_menu; // the one that it changes to, or COMMAND_MENU_NONE
    int menu_to_confirm; // the one whose third order has to be confirmed, or COMMAND_MENU_NONE
    CommandTargets targets[4]; // the second and the first list for the wingmen, then the same for the others
    int weapon_count; // how often the order "weapon" can still be given
    unsigned int ground_groups[COMMAND_TARGET_COUNT + 1]; // handles of those who get the orders for the ground; 0xffff at the end
    // For the first two kinds of orders: what is said when a menu opens, then the four orders, then the answers to them (RS_commandCrossSayOrder).
    char speeches[2][9][20];
    // For the player's Game Boy Advance:
    int link_menu; // what it shows
    unsigned char link_used; // CommandMenu::used of that menu
    int link_is_shown;
    int link_direction; // what was pressed last
    float link_delay; // until something can be pressed again
    int is_linked;
    int is_from_link; // the order was given with it
    int direction; // that of the order that was given with it, or COMMAND_DIRECTION_NONE
    HudGlow glow;

    // The same as RS_commandCrossSetCanChoose.
    void RS_setCanChoose(int value)
    {
        if (value) {
            if (!can_choose)
                can_choose = 1;
        } else {
            if (can_choose)
                can_choose = 0;
        }
    }
};

// The crosses for giving orders (their texture is called sComCrossA), one for each player.
struct CommandCrosses {
    unsigned char is_on;
    unsigned char unk_1[0x4 - 0x1];

    CommandCrosses() : is_on(0) {}
};

// The crosshairs of all players.
struct Crosshairs {
    unsigned char is_on;
    unsigned char unk_1[0x4 - 0x1];

    Crosshairs() : is_on(0) {}
};

enum { CROSSHAIR_WEAPON_COUNT = 2 };

// The kinds of weapons that have a model next to the crosshair, with the names of the models.
enum {
    CROSSHAIR_WEAPON_MISSILE = 0, // wireOverlayMissile
    CROSSHAIR_WEAPON_MISSILE_SECOND = 1, // the same, if the second button fires it
    CROSSHAIR_WEAPON_TORPEDO = 2, // wireOverlayTorpedo
    CROSSHAIR_WEAPON_CLUSTER_MISSILE = 3, // wireOverlayClusterMissile
    CROSSHAIR_WEAPON_BOMB = 4, // wireOverlayBomb
    CROSSHAIR_WEAPON_RIFLE = 5, // wireOverlayStormtrooperRifle
    CROSSHAIR_WEAPON_GRENADE = 6, // wireOverlayLukesHothGrenade
    CROSSHAIR_WEAPON_SONIC_MINE = 7, // wireOverlaySonicMine
    CROSSHAIR_WEAPON_NONE = 8
};

// A second weapon that is shown next to the crosshair.
struct CrosshairWeapon {
    int ammo;
    int model; // a model instance
    float fade; // -1 to 0 while it goes away, then it is removed; 0 to 1 while it appears
    float flash; // 1 when it got more ammo, then down to 0
    int kind; // or CROSSHAIR_WEAPON_NONE
    WPNplayerSecondary *weapon; // these two have the ammo; each can be 0
    WPNbasic *character_weapons;
    int button; // 0 or 1: which of the player's weapon buttons fires it
    int shows_no_ammo; // set for PLAYER_TYPE_TAUNTAUN
};

// One player's crosshair.
struct Crosshair {
    unsigned short unk_0;
    float unk_4;
    int unk_8; // 8 at first, like the kind of a weapon
    int model; // a model instance
    float angle; // of the models of its weapons, in degrees; they turn slowly
    float fade; // -1 to 0 while it disappears, 0 to 1 while it appears; the part for the second button of the weapons
    float first_fade; // the same for the first button
    float charge; // of the ion cannon or stun gun, 0 to 1
    float laser_charge; // likewise
    unsigned char hides_button_a;
    CrosshairWeapon weapons[CROSSHAIR_WEAPON_COUNT];
    unsigned char unk_70;
    unsigned char unk_71;
    unsigned char upgrade; // the level of the upgrade of the second weapon, 0 to 3
    HudGlow glow;
    ImagePalette *charge_palette; // the colors of CrosshairData::spread: the first ones show the charge of the laser, the rest the other one
};

// The pictures for the upgrade of the second weapon: Crosshair::upgrade - 1, as an upgrade of 0 has none. All of them have the texture sPwrUpSecC.
enum {
    CROSSHAIR_SECOND_P = 0, // with sPwrUpSecP
    CROSSHAIR_SECOND_H = 1, // with sPwrUpSecH
    CROSSHAIR_SECOND_PH = 2, // with sPwrUpSecPH
    CROSSHAIR_SECOND_COUNT = 3
};

// Where they are, for crosshair_image_offsets.
enum {
    CROSSHAIR_PLACE_SPREAD = 0,
    CROSSHAIR_PLACE_NUMBERS = 1, // one for each button of the weapons
    CROSSHAIR_PLACE_FRAME = 3,
    CROSSHAIR_PLACE_BUTTON_A = 4,
    CROSSHAIR_PLACE_BUTTON_B = 5,
    CROSSHAIR_PLACE_SECOND = 6,
    CROSSHAIR_PLACE_COUNT = 7
};

// How the model of a kind of weapon is drawn next to the crosshair.
struct CrosshairModel {
    int kind; // CROSSHAIR_WEAPON_...
    float x;
    float y;
    float unk_c; // 0 for all of them
    float scale;
};

// All crosshairs and their pictures.
struct CrosshairData {
    Crosshair *crosshairs[2]; // one for each player
    // The last three are an array.
    IMGextended numbers; // sLfNumbers
    IMGextended frame; // sPwrUpFrame
    IMGextended frame_c; // the same with sPwrUpFrameAlphaC
    IMGextended spread; // sPwrUpSpread
    IMGextended spread_b; // the same
    IMGextended button_a; // sPwrUpButtonA
    IMGextended button_b; // sPwrUpButtonB
    IMGextended seconds[CROSSHAIR_SECOND_COUNT]; // see CROSSHAIR_SECOND_P

    CrosshairData() NAMED(CrosshairData__ctor);
};

// How the crosshair is drawn on its panel in the cockpit of one kind of craft.
struct CrosshairPanel {
    unsigned char player_type; // PLAYER_TYPE_COUNT ends the list and is used for all others
    float size;
    Vec2 offset;
    Vec2 scale;
};

// A picture that fades in or out, with the button that belongs to it.
struct HudPicture {
    int picture; // 0 for none
    int button; // the picture of the button that has to be pressed: HUD_BUTTON_...
    float flash; // 1 to 0 after it was shown: the picture is brighter
    float opacity; // 0 to 1; below 0 while it fades out
    int is_hidden; // it fades to 0, but stays
};

// The modes of UICTX: each one shows the player a hint, usually a picture.
enum {
    HUD_MODE_NONE = 0,
    // How a player on foot destroys an AT-AT.
    HUD_MODE_TOW = 1, // he stands under a walker that he can shoot the harpoon at
    HUD_MODE_TOW_HARPOON = 2, // he takes the harpoon in his hand
    HUD_MODE_TOW_SHOOT = 3, // and shoots it
    HUD_MODE_TOW_CLIMB = 4, // the rope pulls him up
    HUD_MODE_TOW_SABER = 5, // he strikes with the lightsaber
    HUD_MODE_TOW_CUT = 6, // it cuts the walker open
    HUD_MODE_TOW_OPEN = 7, // the hole is there
    HUD_MODE_TOW_GRENADE = 8, // he can take a grenade
    HUD_MODE_TOW_AIM = 9, // he looks for the hole
    HUD_MODE_TOW_THROW = 10, // he looks at it and can throw the grenade
    HUD_MODE_TOW_THROWN = 11,
    HUD_MODE_TOW_BOARD = 12, // instead of the grenade: he goes in and takes over the walker's guns
    HUD_MODE_DOOR = 13, // a door can be opened or closed: becomes one of the next two
    HUD_MODE_DOOR_OPEN = 14,
    HUD_MODE_DOOR_CLOSE = 15,
    HUD_MODE_GRAPPLE = 16, // the grappling hook can be used: becomes the next one
    HUD_MODE_GRAPPLE_READY = 17, // the player can start to aim with the C stick
    HUD_MODE_GRAPPLE_AIM = 18,
    HUD_MODE_GRAPPLE_SHOOT = 19, // he looks at the target
    HUD_MODE_TRIPOD = 20, // a tripod gun can be used
    HUD_MODE_RACE = 21, // which player is nearer to the next goal of a race
    HUD_MODE_SABER = 22, // now is the time to use the lightsaber
    HUD_MODE_SABER_B = 23, // the same with the other button
    HUD_MODE_BOMB = 24, // a snow speeder can pick up a bomb (on Ralltiir)
    HUD_MODE_CHARGE = 25, // a detonator charge can be placed
    HUD_MODE_CHANGE = 26, // to the guns of the Falcon, or to the tauntaun
    HUD_MODE_FLOATY = 27, // an object can be lifted with the Force (OBJfloatyForceObjectAI): the player has to tap B
    HUD_MODE_TOW_WALKER = 28, // fly around the walker that the cable is tied to
    HUD_MODE_LEAVE = 29, // how to leave the tripod gun: RS_tripodGunMount asks for it when the player climbs on it, and the texture is cSymLeave
    HUD_MODE_BUMP = 30, // push the neighbour with the bike, to one side
    HUD_MODE_BUMP_MIRRORED = 31, // or the other
    HUD_MODE_ION_HINT = 32, // how an ion cannon is charged
    HUD_MODE_MOVE = 33, // the picture is cSymMoveR
    HUD_MODE_ANY = 35, // every mode belongs to it and it belongs to every mode
    // Groups of modes: RS_hintModesBelongTogether says whether a mode belongs to one.
    HUD_MODES_TOW = 36, // 1 to 12
    HUD_MODES_DOOR = 37, // 13 to 15
    HUD_MODES_GRAPPLE = 38, // 16 to 19
    HUD_MODES_TRIPOD = 39, // 20
    HUD_MODES_SABER = 40, // 22 and 23
    HUD_MODES_BUMP = 41 // 30 and 31
};

// The pictures of a hint, for RS_hintDrawPicture, which knows the texture of each.
enum {
    HUD_PICTURE_NONE = 0,
    HUD_PICTURE_HARPOON = 1, // cSymHarpoon
    HUD_PICTURE_SABER = 3, // cSymSaber
    HUD_PICTURE_DOOR_OPEN = 4, // cSymDoorO
    HUD_PICTURE_DOOR_CLOSE = 5, // cSymDoorC
    HUD_PICTURE_GRENADE = 6, // cSymGrenade
    HUD_PICTURE_BOMB = 7, // cSymBomb
    HUD_PICTURE_CHARGE = 8, // cSymCharge
    HUD_PICTURE_BUMP = 9, // cSymBump
    HUD_PICTURE_BUMP_MIRRORED = 10, // the same
    HUD_PICTURE_FALCON_GUN = 11, // cSymFalconGun
    HUD_PICTURE_LEAVE = 12, // cSymLeave
    HUD_PICTURE_TOW_ATAT = 13, // cSymTowAtAt
    HUD_PICTURE_TRIPOD = 14, // cSymTripod
    HUD_PICTURE_ION_HINT = 15, // the next one with cSymIonColor over it
    HUD_PICTURE_ION_BASE = 16, // cSymIonBase
    HUD_PICTURE_MOVE = 17, // cSymMoveR
    HUD_PICTURE_TAUNTAUN = 18, // cSymTaunTaun
    // The buttons, drawn next to it:
    HUD_BUTTON_C = 19, // sPwrUpButtonC1 to C3, one after another: the C stick is moved
    HUD_BUTTON_B = 20, // sPwrUpButtonB
    HUD_BUTTON_A = 21, // sPwrUpButtonA
    HUD_BUTTON_ION_RELEASED = 22, // cSymIonB0
    HUD_BUTTON_ION_PRESSED = 23, // cSymIonB1
    HUD_FRAME = 24, // cFrameB, around the picture and the button
    HUD_FRAME_C = 25, // cFrameA, the same for the C stick
    HUD_FRAME_NONE = 26, // cFrameE, the same without a button
    HUD_BUTTON_NONE = 27 // only the frame of the picture
};

// What the functions of the hints say to RS_hintSetMode when the mode changes.
enum {
    HUD_CHANGE_NOT_MINE = 0,
    HUD_CHANGE_ALLOWED = 1,
    HUD_CHANGE_ALLOWED_LAST = 2, // and no other one is asked
    HUD_CHANGE_ENDED = 4 // no other one is asked; the mode stays if none has allowed it
};

// The numbers of the pictures in UICTX::image_numbers, each with its texture.
enum {
    UI_IMAGE_BUTTON_A = 0, // sPwrUpButtonA
    UI_IMAGE_BUTTON_B = 1, // sPwrUpButtonB
    UI_IMAGE_BUTTON_C1 = 2, // sPwrUpButtonC1
    UI_IMAGE_BUTTON_C2 = 3, // sPwrUpButtonC2
    UI_IMAGE_BUTTON_C3 = 4, // sPwrUpButtonC3
    UI_IMAGE_ION_RELEASED = 5, // cSymIonB0
    UI_IMAGE_ION_PRESSED = 6, // cSymIonB1
    UI_IMAGE_HARPOON = 7, // cSymHarpoon
    UI_IMAGE_SABER = 8, // cSymSaber
    UI_IMAGE_DOOR_OPEN = 9, // cSymDoorO
    UI_IMAGE_DOOR_CLOSE = 10, // cSymDoorC
    UI_IMAGE_GRENADE = 11, // cSymGrenade
    UI_IMAGE_BOMB = 12, // cSymBomb
    UI_IMAGE_CHARGE = 13, // cSymCharge
    UI_IMAGE_BUMP = 14, // cSymBump
    UI_IMAGE_FALCON_GUN = 15, // cSymFalconGun
    UI_IMAGE_LEAVE = 16, // cSymLeave
    UI_IMAGE_TOW_ATAT = 17, // cSymTowAtAt
    UI_IMAGE_TRIPOD = 18, // cSymTripod
    UI_IMAGE_ION_BASE = 19, // cSymIonBase
    UI_IMAGE_ION_COLOR = 20, // cSymIonColor
    UI_IMAGE_MOVE = 21, // cSymMoveR
    UI_IMAGE_TAUNTAUN = 22, // cSymTaunTaun
    UI_IMAGE_RACE_A = 23, // cSymRaceA
    UI_IMAGE_RACE_B = 24, // cSymRaceB
    UI_IMAGE_RACE_C = 25, // cSymRaceC
    UI_IMAGE_FRAME_A = 26, // cFrameA
    UI_IMAGE_FRAME_B = 27, // cFrameB
    UI_IMAGE_FRAME_E = 28 // cFrameE
};

struct LeaveHint {
    float delay; // in seconds
    float idle_time; // how long the player hasn't fired
    int is_shown;
};

// Shows how an ion cannon is charged: ION_HINT_... one after another, several times.
enum { ION_HINT_RELEASED, ION_HINT_PRESSED, ION_HINT_CHARGING, ION_HINT_FIRED };

struct IonHint {
    float time_left; // of the step
    unsigned int step;
    int times_left;
    float charge; // 0 to 1
};

// Which player is nearest to a place.
struct RaceHint {
    const L3Dobject *goal; // the area to reach, or 0
    float longest_distance; // of any player so far
    float distances[2]; // of each player, divided by the longest one
    float number_scales[2]; // the size of each player's number; rises to 0.5 for the first one and falls to 0.4 for the other
    unsigned char ranking[2]; // the players, the nearest one first
};

struct PLAYERcockpit;
struct PlayerTables; // see player.h
struct UICTX;
extern "C" int RS_hintModesBelongTogether(UICTX *hud, int mode, int other); // whether one of two modes belongs to the other; hud isn't used
extern "C" int RS_hintModeIsInGroup(int mode, int group); // whether a mode belongs to a group
extern "C" int RS_hintSetMode(UICTX *hud, int mode); // changes the mode; returns whether it worked

struct TowHint {
    int walker; // a handle
    int part; // of the walker
    int is_boarding; // in the end the player goes into the walker, he throws no grenade
    int has_point; // the player looks at the walker
    int has_other_weapon; // he holds the harpoon, or can only use the lightsaber: he gets his usual weapon back later
    int has_harpoon; // it is his second weapon now, and is removed later
    int is_button_shown; // that of HUD_MODE_TOW_CLIMB: he is near enough to the walker
    float delay; // before the next mode, in seconds
};

enum { WALKER_PART_HOLE = 24, WALKER_POINT_HOLE = 1000 }; // where the lightsaber cuts an AT-AT open: a part of its model and one of its points to aim at

struct SaberHint {
    float age; // in seconds
    float duration;
};

struct ChangeHint {
    int is_falcon; // or the tauntaun
    float time;
    int count; // how often the picture came and went
};

struct GrappleHint {
    int target; // the handle of what the hook can be shot at
    int unk_4; // UNUSED: always 0
};

struct MoveHint {
    float time_left; // until the picture is shown, then until the hint ends
    int count; // how often that time was over
};

// The pictures in one player's view.
struct UICTX {
    unsigned char image_numbers[29]; // in images, counted from 1; 0 until the picture is used
    unsigned char image_count;
    IMGextended images[16];
    ImagePalette *ion_palette; // of UI_IMAGE_ION_COLOR
    unsigned char player;
    unsigned char layout; // 0 if one player has the whole screen, else 1 or 2
    int mode;
    int is_c_stick_pushed; // since the last time RS_hintIsCStickPushed looked
    HudPicture pictures[6]; // only the first two are used
    float c_stick_time; // 0 to 4 over and over again
    unsigned char c_stick_step; // 0 to 2: which picture of the C stick is shown
    HudGlow glow; // around the button
    int glow_button; // whose glow it is: HUD_BUTTON_...
    union { // for each mode
        int object; // a handle; for the modes of doors, tripod guns, bombs, charges and floaties
        TowHint tow_hint;
        SaberHint saber_hint;
        ChangeHint change_hint;
        MoveHint move_hint;
        GrappleHint grapple_hint;
        LeaveHint leave_hint;
        IonHint ion_hint;
        RaceHint race_hint;
    };
    unsigned char unk_9e4[0x9e8 - 0x9e4];

    IMGextended *RS_getLoadedImage(int image) { return &images[image_numbers[image] - 1]; }

    // Each of these is 0 when another kind of hint is shown.
    int *RS_getObject(int hint) { return RS_hintModesBelongTogether(this, mode, hint) ? &object : 0; } // hint: one of the modes that have one
    TowHint *RS_getTowHint() { return RS_hintModesBelongTogether(this, mode, HUD_MODES_TOW) ? &tow_hint : 0; }
    GrappleHint *RS_getGrappleHint() { return RS_hintModesBelongTogether(this, mode, HUD_MODES_GRAPPLE) ? &grapple_hint : 0; }
    RaceHint *RS_getRaceHint() { return RS_hintModesBelongTogether(this, mode, HUD_MODE_RACE) ? &race_hint : 0; }
    SaberHint *RS_getSaberHint() { return RS_hintModesBelongTogether(this, mode, HUD_MODES_SABER) ? &saber_hint : 0; }
    ChangeHint *RS_getChangeHint() { return RS_hintModesBelongTogether(this, mode, HUD_MODE_CHANGE) ? &change_hint : 0; }
    MoveHint *RS_getMoveHint() { return RS_hintModesBelongTogether(this, mode, HUD_MODE_MOVE) ? &move_hint : 0; }

    // The same as RS_hintModesBelongTogether. For the hints that say something about the old and the new mode.
    int RS_belongsTo(int mode, int group)
    {
        if (RS_hintModeIsInGroup(mode, group))
            return 1;
        return RS_hintModeIsInGroup(group, mode);
    }

    int RS_showTowHint(int walker, int part)
    {
        if (RS_hintSetMode(this, HUD_MODE_TOW)) {
            TowHint *hint = RS_getTowHint();

            hint->walker = walker;
            hint->part = part;
            return 1;
        }
        return 0;
    }

    IMGextended *RS_getImage(int image) NAMED(UICTX__RS_getImage); // loads it if necessary; 0 if there is no such picture
};

// Whether a mode is the same as another one or belongs to it.
#define HUD_IS_MODE(hud, mode, other) ((mode) == (other) || RS_hintModesBelongTogether(hud, mode, other))

inline IMGextended::IMGextended()
{
    part_height = 0;
    part_width = 0;
    scale = 1.0f;
    uses_screen_pixels = 0;
}

// Where the picture of a hint and its button are.
struct HintPlaces {
    HudPlace picture;
    HudPlace button;
};

enum { HEALTH_HIT_COUNT = 4, HEALTH_BAR_COUNT = 21, HEALTH_COLOR_COUNT = 4 };

// One player's health and speedup, with a small model of the ship that turns as the ship does.
struct HealthDisplay {
    int model; // a model instance, or 0
    Vec3 rotation; // of the model, in degrees
    float hit_times[HEALTH_HIT_COUNT]; // these four fall to 0 after a hit
    float hit_places[HEALTH_HIT_COUNT]; // where each hit is on the ring around the model, 0 to 255
    float health; // 1 is all of it
    float shown_health; // follows it
    float boost; // how far the speedup is charged, from 0 to 1
    float shown_boost;
    float boost_flash; // 1 to 0: when it has lost a lot
    float blink; // 0 to 1 over and over again, when there is not much health left
    float flash_time; // 1 to 0 in one and a half seconds, while the model flashes
    float model_scale;
    float number_time; // in seconds, for the next one
    int number; // of the lives, which is shown for some time
    Vec3 last_forward; // of the ship, without its height
    Vec3 last_direction; // forward, with it
    Color model_color;
    int kind; // index in health_models; never below 0
    HudGlow glow;
    ImagePalette *health_palette; // each of its colors is one bar
    ImagePalette *boost_palette;
};

// Where they are, for health_image_offsets.
enum {
    HEALTH_PLACE_OUTER = 0,
    HEALTH_PLACE_INNER = 1,
    HEALTH_PLACE_ONE_DIGIT = 2,
    HEALTH_PLACE_BOOST_PLACE = 3, // the place that the next one is measured from
    HEALTH_PLACE_BOOST = 4,
    HEALTH_PLACE_FIRST_DIGIT = 5,
    HEALTH_PLACE_SECOND_DIGIT = 6,
    HEALTH_PLACE_COUNT = 7
};

// All health displays, and what they share.
struct HealthDisplayData {
    HealthDisplay *displays[2]; // one for each player
    IMGextended outer; // sLfOuter
    IMGextended inner; // sLfInner, with sLfCCycleA for its opacity; the bars of the health
    IMGextended cycle; // sLfCCycle: the hits
    IMGextended numbers; // sLfNumbers
    IMGextended boost; // sLfBoost, with sLfBoostA for its opacity; the bars of the speedup
    Transform identity; // nothing is turned or moved

    HealthDisplayData() NAMED(HealthDisplayData__ctor);
};

// How the small model of a ship is drawn.
struct HealthModel {
    int player_type; // PLAYER_TYPE_COUNT ends the list and is used for all others
    float x;
    float y;
    float z;
    float scale;
    Vec3 tilt; // how much it turns
    Vec2 panel_offset; // for RS_hudSetPanel, when it is drawn on a panel in the cockpit
    Vec2 panel_scale;
};

enum {
    TARGET_DISPLAY_OFF = 0,
    TARGET_DISPLAY_COMPUTER = 1, // the picture of the targeting computer
    TARGET_DISPLAY_BOMBS = 2
};

// The targeting display of one player's cockpit. It has a view of its own.
struct TargetDisplay {
    float turn; // 1 to 0 while it comes up, 0 to -1 while it goes away
    int mode; // TARGET_DISPLAY_BOMBS: it shows from above where a bomb would fall
    unsigned char unk_8; // UNUSED: always 0
    unsigned char is_on;
    unsigned char is_place_unknown; // the model that it is a part of is not there
    unsigned char is_green; // or orange; in the TIEs, at the gun of an Imperial shuttle and at that of an AT-AT
    unsigned char turns_around_x;
    unsigned char is_part; // of the model of the cockpit or gun, see corner_parts; else it is a model of its own
    unsigned char is_part_of_object; // not of the cockpit, but of the object that the player is
    unsigned char unk_f;
    Transform transform; // of the display's own model: how it stands in front of the camera
    Matrix34 matrix; // the same
    int frame; // in which RS_targetDisplayUpdatePlace worked out where it is, or -1
    Vec3 bomb_place;
    int has_bomb_place;
    Vec3 bomb_offset; // from the player to bomb_place, also when there is none now
    float camera_height; // above the player, in units of 200; 1 at first
    Vec3 corner_places[4]; // from the camera
    Vec2 corners[4]; // on the screen, from -1 to 1
    int corner_parts[4]; // of the model; upper left, upper right, lower right, lower left
    View *view;
    int is_locking; // locks are made in it; set by RS_playerSetTargetLocking
};

struct Message; // see player.h

enum { TARGET_PALETTE_SIZE = 256, TARGET_COLOR_COUNT = 8, TARGET_SHADE_COUNT = TARGET_PALETTE_SIZE / TARGET_COLOR_COUNT };

// What the pixels of the pictures are.
enum {
    TARGET_FORMAT_BOMBS = GX_TF_RGB565,
    TARGET_FORMAT_COMPUTER = GX_TF_C8 // for a palette
};

// The pictures of the displays. Each pixel is what the copied alpha of the screen has: the TARGET_... number of the object there (target_mode) in the upper
// three bits, which gives one of TARGET_COLOR_COUNT colors, and its glow in the others, which has no effect.
struct TargetDisplayPictures {
    union {
        unsigned short palettes[2][TARGET_PALETTE_SIZE];
        unsigned short palettes_by_color[2][TARGET_COLOR_COUNT][TARGET_SHADE_COUNT];
    };
    PaletteObject palette_objects[2];
    TextureObject textures[2][3]; // for each player: two with a palette, and one with its own colors for TARGET_DISPLAY_BOMBS
    void *pixels; // of all textures, or 0
    int modes[2]; // for which they were made
};

// One of the colors changes to another one and back.
struct TargetColorBlink {
    float time_left;
    float durations[2]; // how long each of the two is shown: the other one, then its own
    unsigned char is_own_color; // now
    unsigned char other_color;
    unsigned char color;
};

struct TargetDisplays {
    int model; // a model instance, or 0
    unsigned char model_kind; // 0, 1 when the screen is divided, 2 for the binoculars
    int uses_other_colors; // the colors come from the second half of target_display_colors and don't blink. UNUSED: always 0
    int is_binoculars; // the model is CockpitBinoculars, not CockpitTargetComputer: for players on foot, on bikes and at the gun of an AT-AT
    TargetDisplayPictures *pictures;
    struct AnimClip *clip; // the animation of CockpitBinoculars, or 0
    // Values that parts of the model of the binoculars follow; three of the four change at random:
    float move_starts[4];
    float move_ends[4];
    float move_left[4]; // 1 to 0
    float move_speeds[4];
    TargetColorBlink blinks[3];
    TargetDisplay displays[2]; // one for each player
};

extern "C" {

extern TargetDisplays target_displays;
extern Vec3 target_display_model_scales[3]; // for each TargetDisplays::model_kind: how large the model is
extern Vec3 target_display_model_places[3]; // for each TargetDisplays::model_kind: where the model is, along the three axes of its camera
extern const Color target_display_colors[2][2][TARGET_COLOR_COUNT]; // the colors of the displays: the usual or the other ones, and for each of the two palettes

// The health displays:
extern const HealthModel health_models[];
extern const Color health_model_color; // the usual color of the model
extern const Color health_flash_color; // while it flashes
extern const Color health_blink_color; // what the usual color blinks to when there is not much health left
extern const float health_bar_values[HEALTH_COLOR_COUNT]; // health, from the highest to the lowest, for the next two
extern const Color health_first_bar_colors[HEALTH_COLOR_COUNT]; // of the first bar
extern const Color health_last_bar_colors[HEALTH_COLOR_COUNT]; // of the last one
void RS_healthDisplaysUpdate(HealthDisplaySwitch *health_displays, float seconds);
void RS_healthDisplayMixColor(Color *result, float value, const float *values, const Color *colors, int count); // the color for a value
// Colors the first count bars from one color to another, and clears the others. is_backwards: starts at the last one.
void RS_healthDisplayColorBars(unsigned short *colors, const Color *from, const Color *to, int count, int empty_count, int is_backwards);
enum { HIT_LIGHT_COUNT = 255 };
extern const float hit_light_times[]; // the time of a hit, from the highest to the lowest, for the next one
extern const Color hit_light_colors[]; // the light of a hit
void RS_healthDisplayRemoveModel(HealthDisplaySwitch *displays, int player); // removes the model
void RS_healthDisplayShowHit(HealthDisplaySwitch *displays, int player, const Transform *transform, const Message *message); // shows a hit; transform: the player's
void RS_healthDisplayColorHits(unsigned short *colors, const float *hit_times, const float *hit_places); // colors a palette for the hits

extern Hud game_hud;
void RS_hudPanels(Hud *hud); // draws everything of the display that is not in the world
void RS_hudUpdate(Hud *hud, float seconds); // once each frame

// Where the parts of the HUD stand: when one player has the whole screen, then for each of two players. In pixels.
extern const HudPlace health_display_places[]; // the health
extern const HudPlace crosshair_places[]; // the crosshair
extern const HudPlace command_cross_places[]; // the command cross
extern const HudPlace radar_places[]; // the radar
// How they are drawn on their panels in the cockpit (the health: health_models):
extern const CrosshairPanel crosshair_panels[];
extern float command_cross_panel_size; // the size of the command cross
extern Vec2 command_cross_panel_offset; // its offset
extern Vec2 command_cross_panel_scale; // its scale
extern float radar_panel_size; // the same for the radar
extern Vec2 radar_panel_offset;
extern Vec2 radar_panel_scale;
void RS_healthDisplaysDrawPlayer(HealthDisplaySwitch *displays, int player, float opacity); // draws a player's health display
void RS_crosshairsDrawPlayer(Crosshairs *crosshairs, int player, float opacity); // draws a player's crosshair
void RS_radarsDrawPlayer(Radars *radars, int player, float opacity); // draws a player's radar
void RS_healthDisplayShowLives(HealthDisplaySwitch *displays, int player, int number); // shows a number at the health display for ten seconds
// Colors the bars of a charge, from one color to another, and clears the others. last: the number of the last one.
void RS_crosshairColorChargeBars(unsigned short *colors, int last, const Color *from, const Color *to, float charge);
extern const HudOffset crosshair_image_offsets[CROSSHAIR_PLACE_COUNT]; // where the pictures of the crosshair are
extern const HudPlace crosshair_weapon_places[][CROSSHAIR_WEAPON_COUNT]; // where the models of its weapons are, like crosshair_places, for each button; -1 to 1
extern CrosshairModel crosshair_weapon_models[]; // for each kind
extern const Color crosshair_frame_color; // of the crosshair
extern const Color crosshair_number_color; // of the numbers
extern const Color crosshair_number_flash_color; // the other one while they flash
extern const Color crosshair_weapon_color; // of the models
extern const Color crosshair_spread_color; // of CrosshairData::spread
extern const Color crosshair_button_color; // of the buttons
extern const Color crosshair_charge_start_color; // the first and last color of the charge of the ion cannon or stun gun
extern const Color crosshair_charge_end_color;
extern const Color crosshair_laser_start_color; // the same for the laser
extern const Color crosshair_laser_end_color;
extern const HudOffset health_image_offsets[HEALTH_PLACE_COUNT]; // where the pictures of the health display are
extern const HudPlace health_model_places[]; // where the model of the ship is, like health_display_places; -1 to 1
extern const Color health_number_color; // of its number
extern const Color health_boost_color; // of the speedup

// Where the pictures of the HUD are drawn:
extern HudPlace hud_place; // the place, set by RS_hudSetRelativePlace; its scale is that of a pixel
extern Matrix34 hud_place_matrix; // moves the pictures there
extern float hud_pixel_width; // the width of a pixel in the viewport, which goes from -1 to 1
extern float hud_pixel_height; // its height
extern MatrixValue hud_panel_matrix; // from a panel of the HUD that hangs in the world to the camera; set by RS_hudSetPanel
extern HudPlace hud_panel_place; // the place on the screen that comes to the corner of that panel
extern Matrix34 hud_panel_place_matrix; // moves the pictures on the panel, or nothing
extern float hud_panel_size; // how large a pixel of the pictures is on the panel, which goes from 0 to 1
extern Vec2 hud_panel_scale; // its scale
extern Vec2 hud_panel_offset; // how far the pictures are moved on it
extern int hud_measures_drawn_area; // RS_hudElementDraw keeps hud_drawn_low and hud_drawn_high up to date: how much of the screen is drawn on
extern float hud_pixel_ratio; // how wide a pixel of the screen is, measured in those of hud_pixel_width
extern Vec2 hud_drawn_low; // the lowest place
extern Vec2 hud_drawn_high; // the highest one
extern int hud_is_on_panel; // pictures are drawn on the panel of RS_hudSetPanel, not over the screen
extern int display_change_count; // goes up whenever RS_renderApplyDisplayMode changes the video mode
void RS_hudBeginDrawnArea(); // starts to look how much of the screen is drawn on
void RS_hudEndDrawnArea();
void RS_hudHide(Hud *hud, int is_at_once, int player); // hides the HUD of a player, or of all with -1
void RS_hudDrawOnPanels(Hud *hud, int player); // draws what the displays of his cockpit show
void RS_hudShow(Hud *hud, int is_at_once, int player);
void RS_hudResetSettings(Hud *); // puts back the settings of the radars, the targeting displays and the command crosses, before a level sets its own
void RS_hudFree(Hud *hud); // frees what a part of a level has of it
void RS_hudInit(Hud *hud); // gets it ready for a part of a level
void RS_hudGetDrawnArea(Vec2 *low, Vec2 *high, int in_pixels); // the corners of that part, from -1 to 1 or in pixels
extern CrosshairData crosshair_data;
extern HudTimers hud_timers;
extern int next_hud_timer_kind; // the kind of the next HudTimer that a script shows; HUD_TIMER_ALL_PLAYERS unless a command has set it
extern UIContexts hints_switch;
int RS_hintsShowCircleWalker(UIContexts *contexts, int player); // shows the hint that he has to fly around the walker
int RS_hintsHideCircleWalker(UIContexts *contexts, int player); // takes it away again
int RS_hintsShowGrapple(UIContexts *contexts, int player, int target); // shows a player the hint that he can use the grappling hook at this object
int RS_hintsHideGrapple(UIContexts *contexts, int player, int target);
int RS_hintsShowDetonatorCharge(UIContexts *contexts, int player, int charge); // shows the hint that he can place a detonator charge
int RS_hintsHideDetonatorCharge(UIContexts *contexts, int player, int charge);
int RS_hintsShowTow(UIContexts *contexts, int player, int walker, int part); // shows a player on foot the hint that he can shoot the harpoon at an AT-AT
int RS_hintsShowTowBoarding(UIContexts *contexts, int player, int walker, int part); // the same for a walker that he can go into
int RS_hintsHideTow(UIContexts *contexts, int player, int walker);
// The hints for tripod guns; gun: a handle. They return whether something has changed.
int RS_hintsShowTripod(UIContexts *contexts, int player, int gun); // shows a player the hint that he can use one
int RS_hintsHideTripod(UIContexts *contexts, int player, int gun); // takes it away again
int RS_hintsShowLeaveTripod(UIContexts *contexts, int player); // gets the hint ready how to leave one
int RS_hintsHideLeaveTripod(UIContexts *contexts, int player); // ends that
int RS_hintsShowRaceGoal(UIContexts *contexts, const L3Dobject *goal); // shows the first player the hint for the next goal of a race
int RS_hintsShowDoor(UIContexts *contexts, int player, int door); // shows a player the hint that he can open or close a door
int RS_hintsHideDoor(UIContexts *contexts, int player, int door);
int RS_hintsShowSaber(UIContexts *contexts, int player, float duration); // shows a player for some seconds the hint that he can use his lightsaber now
int RS_hintsHideSaber(UIContexts *contexts, int player);
extern Crosshairs crosshairs_switch;
extern CommandCrosses command_cross_switch;
extern CommandCross *player_command_crosses[2]; // one for each player
extern IMGextended command_cross_images[]; // the pictures of the command crosses, by command
extern const char *const command_cross_image_names[]; // the names of their textures
extern int has_ewok_orders; // the level is on Endor: COMMAND_MENU_EWOKS is used (the levels E_02_Han and vs_RAM_W_Endor set it)
extern int has_versus_orders; // the level is a versus level: COMMAND_MENU_VERSUS is used
extern int level_counters[128]; // variables of the level's script
extern float script_timers[64]; // its timers, in seconds: see running_script_timers
// These two decide whether something is said when COMMAND_MENU_WINGMEN opens (RS_commandCrossOpenMenu): always until a player has opened a cross himself,
// later only if it opens by itself and has not been open before.
extern unsigned char no_player_opened_command_cross; // 1 until a player has opened a cross himself
extern unsigned char was_wingmen_menu_open; // not 0: COMMAND_MENU_WINGMEN has been open
extern const Color command_glow_color; // of the glow of the command crosses
extern int has_training_orders; // the level is the training level: COMMAND_MENU_TRAINING is used

// Classes of objects that wingmen can attack, 0xffff at the end. The two lists give different orders.
extern const u16 command_first_target_classes[];
extern const u16 command_second_target_classes[];

int RS_hintsShowMove(UIContexts *contexts, int player); // shows him the hint how to move
int RS_hintsShowCraftChange(UIContexts *contexts, int player, int is_falcon); // shows the hint for changing to the guns of the Falcon, or to the tauntaun
int RS_hintsShowBomb(UIContexts *contexts, int player, int bomb); // shows the hint for lifting a bomb (Ralltiir)
int RS_hintsHideBomb(UIContexts *contexts, int player, int bomb);
int RS_hintsShowFloaty(UIContexts *contexts, int player, int object_handle); // shows the hint for lifting an object
int RS_hintsHideFloaty(UIContexts *contexts, int player, int object_handle);
void RS_commandCrossFindTargets(CommandCross *cross); // adds the classes of the level that the wingmen can attack to their menu
int RS_commandCrossMarkLockedTargets(CommandCross *cross); // the wingmen attack what the targeting computer has locks on; returns whether there is something
void RS_commandCrossFireWingmenWeapons(CommandCross *cross); // the wingmen fire their second weapon at what the player has locks on, or else aims at
void RS_commandCrossAddTarget(CommandCross *cross, int is_wingmen, unsigned int handle, int is_second_list, int is_whole_class);
void RS_commandCrossUpdateGba(CommandCross *cross, float seconds);
void RS_commandCrossOpenMenu(CommandCross *cross, int menu); // opens a menu, or closes the open one with COMMAND_MENU_NONE
void RS_commandCrossUpdate(CommandCross *cross, float seconds);
void RS_commandCrossesUpdate(CommandCrosses *crosses, float seconds); // updates all crosses
void RS_commandCrossReset(CommandCross *cross); // sets the orders of all menus
void RS_commandCrossesReset(CommandCrosses *crosses, int player); // likewise; -1: for all players
void RS_commandCrossOpenOrders(CommandCross *cross, int is_ground); // opens the menu for the wingmen or the one for the others
void RS_commandCrossesOpenOrders(CommandCrosses *crosses, int is_ground, int player); // likewise; -1: for all players
void RS_commandCrossAllowOrder(CommandCross *cross, unsigned int number, int is_allowed, int is_ground); // allows an order or forbids it
void RS_commandCrossesAllowOrder(CommandCrosses *crosses, int number, int is_allowed, int player, int is_ground); // likewise; -1: for all players
void RS_commandCrossesSetBlocked(CommandCrosses *crosses, int is_blocked, int player); // -1: for all players
void RS_commandCrossesOpenRepair(CommandCrosses *crosses, int is_open, int player); // opens or closes the menu for repairs
void RS_commandCrossAddGroundGroup(CommandCross *cross, unsigned int handle); // adds a group of objects that get the orders for the ground
void RS_commandCrossesAddGroundGroup(CommandCrosses *crosses, unsigned int handle, int player); // likewise; -1: for all players
// Add objects of the level data that can be attacked with the orders for the wingmen, or with those for the ground.
void RS_commandCrossesAddWingmenTarget(CommandCrosses *crosses, unsigned int handle, int is_second_list, int is_whole_class, int player);
void RS_commandCrossesAddGroundTarget(CommandCrosses *crosses, unsigned int handle, int is_second_list, int is_whole_class, int player);
int RS_commandCrossesGetOrder(CommandCrosses *crosses, int player); // the last order; -1: of any player
void RS_commandCrossResetGba(CommandCross *cross); // nothing is shown on the player's Game Boy Advance, and nothing was pressed
int RS_commandCrossOpenRepair(CommandCross *cross, int is_open); // opens or closes the menu for repairs
void RS_commandCrossOpenLocks(CommandCross *cross, int is_open); // the same for that of the targeting computer's locks
void RS_commandCrossesUseUsualOrders(CommandCrosses *crosses); // the usual orders again: clears has_ewok_orders, has_versus_orders and has_training_orders
void RS_commandCrossesUseEwokOrders(CommandCrosses *crosses); // sets has_ewok_orders: the orders for the Ewoks
void RS_commandCrossesUseVersusOrders(CommandCrosses *crosses); // sets has_versus_orders, in versus levels
void RS_commandCrossesUseTrainingOrders(CommandCrosses *crosses); // sets has_training_orders, in the training level
void RS_commandCrossSetCanChoose(CommandCross *cross, int value); // sets can_choose
void RS_commandCrossClearGroundGroups(CommandCross *cross); // nobody on the ground gets the orders any more
void RS_commandCrossRunOrderScript(CommandCross *cross); // runs the script that the level has for when an order was given
void RS_commandCrossRefillWeapon(CommandCross *cross); // the order "weapon" can be given three times
void RS_commandCrossesRefillWeapon(CommandCrosses *crosses, int player); // likewise
int RS_commandCrossesGetWeaponCount(CommandCrosses *crosses, int player); // how often it can still be given
void RS_commandCrossInit(CommandCross *cross, int player); // sets everything in it
void RS_commandCrossOrderGround(CommandCross *cross, int direction); // gives an order to those on the ground
// Chooses what the wingmen or those on the ground attack: one of the two lists, all objects of a type, or another player. -1: not
// this one. Returns whether there is anything.
int RS_commandCrossMarkTargets(CommandCross *cross, int is_wingmen, int is_second_list, int object_type, int player);
void RS_commandCrossSayOrder(CommandCross *cross, int kind, int direction); // says an order and the answer to it
void RS_commandCrossClearGbaScreen(CommandCross *cross); // the same as RS_commandCrossRelease, which calls it
void RS_commandCrossRelease(CommandCross *cross); // the player's Game Boy Advance shows nothing any more
void RS_commandCrossDraw(CommandCross *cross, float opacity);
void RS_commandCrossDrawCommands(CommandCross *cross, int menu, int chosen, float opacity); // draws the commands of a menu; chosen: the direction of one
extern const Color command_sign_color; // of the sign in the middle of a cross
extern const Color command_shadow_color; // of the shadows of the commands
extern const Color command_color; // of the commands
extern const Color chosen_command_color; // of the chosen one
extern const HudOffset command_cross_image_offsets[]; // the four quarters of the cross, then where the commands are, then the sign in the middle
enum { COMMAND_PLACE_TOP = 4, COMMAND_PLACE_RIGHT = 5, COMMAND_PLACE_BOTTOM = 6, COMMAND_PLACE_LEFT = 7, COMMAND_PLACE_MIDDLE = 8 }; // in command_cross_image_offsets
void RS_commandCrossesInit(CommandCrosses *crosses); // makes the crosses of all players
void RS_commandCrossesFree(CommandCrosses *crosses);
void RS_hudSetScaleForScreen(); // works out how large a pixel is on the screen, for the pictures of the HUD
void RS_radarsDraw(Radars *radars); // draws the radars
void RS_crosshairsDraw(Crosshairs *crosshairs);
void RS_hintsDraw(UIContexts *contexts); // draws the hints
void RS_healthDisplaysDraw(HealthDisplaySwitch *displays); // draws the health displays
void RS_hudTimersDraw(HudTimers *timers); // does nothing: the timers are texts, which are drawn with all others
extern Radars radars_switch;
// The pictures of the radars, with the names of their textures:
extern IMGextended radar_frame_image; // sRadarFrame with sRadarFrameAlpha
extern IMGextended radar_glow_image; // sRadarFrameGlow
extern IMGextended radar_arrow_image; // sRadarUp
extern IMGextended radar_flash_image; // sRadarFrameFlash
extern ScreenImage radar_alpha_image; // sRdAplha
extern ScreenImage radar_lens_image; // 64 x 64 pixels, worked out by RS_radarsMakeLens
extern ScreenImage radar_goal_image; // sRdObj
extern ScreenImage radar_noise_image; // 32 x 32 pixels, random ones
extern RadarMap radar_map;
extern float radar_map_reach; // how far the map would go from the middle of the radars to their edges without the lens, in the world; from RS_radarsMakeLens
extern float radar_lens_power; // an exponent: how quickly things move together towards the edge of the radars
extern const u16 radar_mark_classes[3]; // the classes of the objects that become marks, L3D_CLASS_COUNT at the end
extern RadarMark *radar_marks; // the goals that stand in rows, or 0 if the level has none
extern unsigned int radar_mark_count; // how many
extern Radar *player_radars[2]; // one for each player, or 0
// What the radars are drawn around:
enum {
    RADAR_AROUND_CAMERA = 0, // the first player's camera, without its tilt
    RADAR_AROUND_PLAYER = 1, // the player, without his tilt
    RADAR_AROUND_PLAYER_TILTED = 2 // the player; it is tilted as he is
};
// Settings of the radars, set by the levels:
extern int radar_center_kind; // RADAR_AROUND_...
extern int radar_uses_camera_place; // for RADAR_AROUND_CAMERA: whether its place is that of the camera, not that of the player
extern float radar_height; // the height that is used for RADAR_AROUND_CAMERA and RADAR_AROUND_PLAYER, not the player's own
extern float radar_range; // how far they reach, in the world
extern float radar_lens_strength; // written into the matrix of the map; "indirect scale" in the registry: how much its edge is distorted
// The mark of the goal gets wider and disappears when the goal is near: between these two distances, as parts of radar_range.
extern float radar_goal_fade_start; // nearer than this it is gone
extern float radar_goal_fade_end; // from here on it can be seen fully
void RS_radarsSetRange(Radars *radars, float reach); // these three set them
void RS_radarsSetGoalFade(Radars *radars, float start, float end);
void RS_radarsTurnOffArrows(Radars *radars);
extern int radar_arrows_are_off; // whether there are no arrows that show that the goal is far above or below
extern float radar_arrows_on_angle; // how far above or below the goal must be for them, in degrees
extern float radar_arrows_off_angle; // below that they go away
extern const Color radar_glow_color; // of the glow of the radars
extern const Color radar_goal_color; // of the mark of the goal
extern const Color radar_blink_color; // of the flash around the radars when there is a warning, and of the goal's mark while it blinks
extern const HudOffset radar_frame_offset; // where the pictures of the frame are
extern const Color radar_arrow_color; // of the arrows
extern const Color radar_blip_colors[8]; // of the blips, by the lowest three bits of their flags
// The types of objects of each kind, OBJECT_TYPE_COUNT at the end; in the order of Radar::kind_starts, so the last kind comes first.
extern const int radar_blip_types[RADAR_BLIP_KIND_COUNT][2];
extern const Color radar_line_colors[RADAR_BLIP_KIND_COUNT]; // of the lines from them to the radar
extern Color radar_blip_opacity_color; // red. Only its alpha counts: the opacity of the blips that are drawn
extern const HudOffset radar_arrow_offsets[2]; // where an arrow up and one down are
extern const HudPlace radar_arrow_places[RADAR_ARROW_COUNT]; // the arrows, from the middle of the radar
void RS_radarsResetSettings(Radars *radars); // the usual values of these settings
void RS_radarsSetCenterKind(Radars *radars, int center, float height); // sets radar_center_kind, and radar_height if it isn't set yet
void RS_radarResetArrows(Radar *radar);
void RS_radarGetMatrices(Radar *radar, float projection[4][4], Matrix34 matrix, float angle, int is_turned); // how it is drawn in space; matrix can be 0
int RS_radarDrawArrows(Radar *radar, float opacity, int is_up); // draws the arrows for a goal that is higher or lower; returns whether it drew any
int RS_hintsShowIonCharge(UIContexts *contexts, int player); // shows a player how an ion cannon is charged
void RS_radarsSetOnlyGoal(Radars *radars, int player, L3DradarGoal *goal); // sets the only goal that the player's radar points at; 0: none
void RS_radarsSkipDelay(Radars *radars, int player); // lets a radar appear without its delay
void RS_radarsSetNoisy(Radars *radars, int player, int is_on); // disturbs it with noise, or ends that
void RS_radarsSetGoalPlace(Radars *radars, int player, const Vec3 *place); // sets the player's goal; 0: none
void RS_radarSetCenter(Radar *radar, const Transform *transform); // sets Radar::transform; transform: the player's
void RS_radarFindBlips(Radar *radar); // finds what it shows
void RS_radarDrawBlips(Radar *radar, int is_above, float opacity); // draws the blips of one side, below or above the player
void RS_radarDrawMap(Radar *radar, float opacity); // draws the map
void RS_radarDrawGoal(Radar *radar, float opacity); // draws the mark of the goal
// Draws a sector around the direction of the goal. width: the angle of the sector, in radians. angle: the
// direction of the goal. distance: how far the sector is moved back, away from the goal.
void RS_radarDrawGoalSector(Radar *radar, const Color *color, float width, float angle, float distance, Matrix34 matrix, float projection[4][4]);
void RS_radarsMakeLens(); // works out the round edge of the radars
void RS_radarsRemakeLens(Radars *radars); // the same, if they are used
int RS_radarMapLoad(); // loads the texture of the map; whether there is one
void RS_radarMapMake(); // makes the map from the landscape
void RS_radarMarksInit(); // makes the list of marks
void RS_commandCrossesDraw(CommandCrosses *crosses);
void RS_commandCrossSetSpeeches(CommandCross *cross, int kind, const char *const *speeches); // sets the nine speeches of one kind: CommandCross::speeches
void RS_commandCrossesSetSpeeches(CommandCrosses *crosses, int kind, const char *const *speeches, int player); // likewise; -1: for all players
int RS_commandCrossesGetOrderKind(CommandCrosses *crosses, int player); // the kind of the last order; -1: of any player
void RS_hudSetScaleForViewport(Viewport *viewport); // the HUD is drawn into this one; 0: that of the view that is drawn now
void RS_hudSetPlace(const HudPlace *place); // like RS_hudSetRelativePlace, but on the panel if there is one; 0: in the middle
void RS_hudSetPanel(Matrix34 matrix, const HudPlace *place, float size, const Vec2 *scale, const Vec2 *offset);
void RS_hudSetRelativePlace(const HudPlace *place); // the next pictures are drawn here
// Where a point is in the viewport, from -1 to 1, and how large the pictures are there. x and y: in pixels from the place that is set. The scales can
// be 0.
void RS_hudGetScreenPlace(float *result_x, float *result_y, float *scale_x, float *scale_y, float x, float y);
extern const Color hud_white_color; // white: for the pictures that are drawn without a color, but with an opacity
// color and matrix (which turns the picture) can be 0.
void RS_hudElementDraw(IMGextended *image, const HudOffset *offset, const Color *color, float opacity, const Matrix34 *matrix);
// Whether a player's targeting display shows a picture now. is_bombs: whether it is that of TARGET_DISPLAY_BOMBS.
int RS_targetDisplayShowsPicture(int player, int is_bombs);
void RS_targetDisplayUpdatePlace(int player); // finds where a player's targeting display is
void RS_targetDisplayDrawComputerPicture(int player); // draws the picture of TARGET_DISPLAY_COMPUTER
void RS_targetDisplayDrawBombPicture(int player); // the same for TARGET_DISPLAY_BOMBS
void RS_targetDisplayColorBombPicture(int player); // draws the picture of TARGET_DISPLAY_BOMBS in its colors, with the cross
int RS_targetDisplaySetMode(TargetDisplaySwitch *displays, int player, int mode); // starts to turn the display on, or off with 0; returns whether it is on
int RS_targetDisplayIsOn(TargetDisplaySwitch *displays, int player); // whether it is on, also while it comes up or goes away
void RS_targetDisplaySetGreen(TargetDisplaySwitch *displays, int player, int is_green); // sets its color
void RS_targetDisplaySetPartOfObject(TargetDisplaySwitch *displays, int player, int is_part_of_object);
void RS_targetDisplaySetLocking(TargetDisplaySwitch *displays, int player, int is_locking);
void RS_targetDisplaysResetColors(TargetDisplaySwitch *displays); // the usual colors
void RS_targetDisplayGrabComputerPicture(TargetDisplaySwitch *displays, int player); // copies the picture for TARGET_DISPLAY_COMPUTER from the screen
void RS_targetDisplayGrabBombPicture(TargetDisplaySwitch *displays, int player); // the same for TARGET_DISPLAY_BOMBS
void RS_targetDisplaysFreePictures(TargetDisplaySwitch *displays); // removes the model and the pictures' pixels
void RS_targetDisplayTurnOff(TargetDisplaySwitch *displays, int player, int is_now); // turns a display off; is_now: at once
void RS_gfxFifoGiveBackMemory(void *pixels); // gives back memory from RS_gfxFifoTakeMemory
int RS_bloomHasTargetComputer(); // whether GlowPass::has_target_computer is set
int RS_bloomIsRunningForLevel(); // whether what is drawn now glows by the settings of the level
void RS_targetDisplaysMakePalettes(); // works out the palettes of the targeting displays
void RS_targetDisplaysUpdatePictures(); // makes the pictures and the model of the displays, or removes them
void RS_bloomSetTargetComputer(int is_on); // sets what RS_bloomHasTargetComputer returns
void RS_targetDisplaysSetPaletteColor(unsigned char other_color, unsigned char color, int is_own_color); // changes one color of them
ViewCamera *RS_targetDisplayGetBombCamera(TargetDisplaySwitch *displays, int player); // the camera above the place where a bomb would fall, or 0
// The next three are for TARGET_DISPLAY_BOMBS.
float RS_targetDisplayGetCameraHeight(TargetDisplaySwitch *displays, int player); // how high its camera is: TargetDisplay::camera_height
void RS_targetDisplaySetCameraHeight(TargetDisplaySwitch *displays, int player, float value);
void RS_targetDisplaySetBombPlace(TargetDisplaySwitch *displays, int player, const Vec3 *place); // the place where a bomb would fall; 0: none
void RS_pauseSetForbidden(int is_forbidden); // the pause screen can't be opened, or can again; 0 when a level starts
int RS_pauseIsOpenOrOpening(); // whether the pause screen is open or about to open

void RS_hudTimersInit(HudTimers *timers); // turns them on
void RS_hudTimersFree(HudTimers *timers); // turns them off
// These three show a text of the group InGame, a counter or a timer, or let it fade out. kind: 0 or 1 for a player, or HUD_TIMER_ALL_PLAYERS.
void RS_hudTimersShowText(HudTimers *timers, const char *name, float time, int is_on, int kind);
void RS_hudTimersShowCounter(HudTimers *timers, const char *name, int variable, int is_on, int kind);
void RS_hudTimersShowTimer(HudTimers *timers, const char *name, int variable, int is_on, int kind);
extern const Color hud_text_color; // of the timers' texts
// Where the middle of the texts of each kind is: 0 is the top of the screen, 1 the bottom.
extern const float hud_text_heights[];
// Where the upper edge of the counters of each kind is, likewise. For counters that the game has not given a place of their own.
extern const float hud_counter_heights[];
// The same for the timers. It has three numbers, all the same; only the first one is used, for all kinds.
extern const float hud_timer_heights[];
void RS_hudCountersUpdate(HudTimers *timers); // writes the numbers of all counters
void RS_hudTimersWriteTimes(HudTimers *timers); // the same for all timers
// These two set all counters or timers of one kind and move them. For timers y can be below 0: the height stays.
void RS_hudCountersSetCount(HudTimers *timers, int kind, int count, float x, float y, float size);
void RS_hudTimersSetTime(HudTimers *timers, int kind, float time, float x, float y, float size);
void RS_textInsertNumber(HudTimers *timers, u16 *result, const u16 *text, const char *number); // puts a number in the place of each @
void RS_hudGlowUpdate(HudGlow *glow, float seconds); // changes how bright it is
void RS_hudGlowSetAlphaRange(HudGlow *glow, int lowest_alpha, int highest_alpha);
}

// angle: from the top to the bottom of the picture, in degrees.
inline void RS_makePerspective(float result[4][4], float angle, float aspect, float near, float far)
{
    RS_mtx44Perspective(result, tanf(angle * 0.0087266462f), aspect, near, far);
}

enum { DIGIT_WIDTH = 27, DIGIT_COUNT = 10 };

// Where the last digit of a number is in the picture sLfNumbers, which has them in the order 1 to 9, 0.
inline short RS_getDigitX(int number)
{
    return (number + DIGIT_COUNT - 1) % DIGIT_COUNT * DIGIT_WIDTH;
}

// The panel that the pictures are drawn on now, or 0.
inline Matrix34 *RS_hudGetPanel()
{
    return hud_is_on_panel ? &hud_panel_matrix.matrix : 0;
}

inline void RadarMap::RS_updateScale(const float &pixel_size)
{
    world_to_u = 1.0f / (pixel_size * RS_textureGetWidth(this));
    world_to_v = 1.0f / (pixel_size * RS_textureGetHeight(this));
    shown_u = radar_map_reach * 2.0f * world_to_u;
    shown_v = radar_map_reach * 2.0f * world_to_v;
}

inline void HudGlow::RS_setLight(float new_blur, int new_blur_count, const Color &new_color, int new_lowest_alpha, int new_highest_alpha)
{
    color = new_color;
    blur = new_blur;
    blur_count = new_blur_count;
    RS_hudGlowSetAlphaRange(this, new_lowest_alpha, new_highest_alpha);
}

extern "C" {
void RS_hudGlowSetRect(HudGlow *glow, int x, int y, int width, int height); // sets its place and size, and makes the texture if it has to be larger
int RS_hudGlowIsEmpty(const HudGlow *glow); // whether nothing was drawn
void RS_hudGlowBegin(HudGlow *glow, int is_hidden); // what is drawn from now on glows; is_hidden: it is not on the screen itself
void RS_hudGlowEnd(HudGlow *glow, int is_hidden); // ends it, and makes the texture
void RS_hudGlowDraw(HudGlow *glow); // draws the glow
void RS_radarUpdate(Radar *radar, float seconds);
void RS_radarUpdateArrows(Radar *radar, float seconds); // moves its arrows on, once in a second
extern UICTX *player_hints[2]; // of each player
void RS_hintsInitPlayer(UICTX *hud, unsigned char player); // gives everything in it its first values
void RS_hintsFreePlayer(UICTX *hud); // frees its pictures
// Draws one HUD_PICTURE_..., HUD_BUTTON_... or HUD_FRAME_...; flash: 1 to 0, it gets brighter and darker twice
void RS_hintDrawPicture(UICTX *hud, int picture, float opacity, float flash);
extern IMGextended race_number_image; // sLfNumbers, for the numbers of the players in a race
// Where the pictures of the hints are, in all three layouts:
extern const HintPlaces hint_places[];
extern const HudPlace race_hint_place[]; // the way in a race
extern const HudOffset race_hint_start_offset[]; // these three: of its left end (UI_IMAGE_RACE_A),
extern const HudOffset race_hint_line_offset[]; // of the line (UI_IMAGE_RACE_B, 22 times as wide)
extern const HudOffset race_hint_end_offset[]; // and of its right end, the goal (UI_IMAGE_RACE_C)
extern const HudOffset race_number_offset[]; // of the players' numbers
extern const Color race_hint_color; // of the way
extern const Color race_number_colors[2]; // of the players
// Of the frames, the buttons and the pictures:
extern const HudOffset hint_frame_offset;
extern const HudOffset hint_empty_frame_offset;
extern const HudOffset hint_button_a_offset;
extern const HudOffset hint_button_offset;
extern const HudOffset hint_harpoon_offset;
extern const HudOffset hint_saber_offset;
extern const HudOffset hint_picture_offset;
extern const HudOffset hint_mirrored_picture_offset;
extern const Color hint_harpoon_saber_door_color; // of the harpoon, the lightsaber and the doors
extern const Color hint_picture_color; // of the other pictures but the ion cannon; the same color
extern const Color hint_ion_color;
extern const Color hint_button_color;
extern const Color hint_c_stick_color;
int RS_hintsIsAnyShown(UIContexts *contexts, int player); // whether the player's UICTX has a mode
extern const Color crosshair_glow_color; // of the glow of the crosshairs
// Shows a weapon next to the crosshair, or none: CROSSHAIR_WEAPON_...; is_only_removed: only takes away the one with the same button. Returns 0 for none.
CrosshairWeapon *RS_crosshairReplaceWeapon(int player, int kind, int is_only_removed);
void RS_crosshairsSetWeapon(Crosshairs *crosshairs, WPNPlayerBase *weapon, int is_removed); // shows a weapon that a player has got next to his crosshair, or takes it away
void RS_crosshairUpdateAmmo(int player); // counts the ammo of the weapons next to the crosshair
// While a hint uses a button of the weapons, they may not fire with it, and the part of the crosshair for it disappears. RS_crosshairsSetButtonALocked: the
// second button, on A; RS_crosshairsSetButtonBLocked: the first one, on B.
void RS_crosshairsSetButtonALocked(Crosshairs *crosshairs, int player, int is_locked);
void RS_crosshairsSetButtonBLocked(Crosshairs *crosshairs, int player, int is_locked);
extern int lbl_800A2F58; // UNUSED: set to 1 with the hints
extern const Color hint_glow_color; // of the glow of the hints
extern const char *hint_image_names[]; // the names of the textures in UICTX::images
void RS_hintsInit(UIContexts *contexts); // makes the hints of all players
void RS_hintsFree(UIContexts *contexts);
void RS_hintsUpdate(UIContexts *contexts, float seconds);
void RS_crosshairsInit(Crosshairs *crosshairs); // makes the crosshairs
void RS_crosshairsFree(Crosshairs *crosshairs);
void RS_radarsInit(Radars *radars); // makes the radars
void RS_radarsFree(Radars *radars);
void RS_radarsUpdate(Radars *radars, float seconds);
void RS_healthDisplaysInit(HealthDisplaySwitch *displays); // makes the health displays
void RS_healthDisplaysFree(HealthDisplaySwitch *displays);
void RS_targetDisplaysInit(TargetDisplaySwitch *displays); // makes the targeting displays
void RS_targetDisplaysFree(TargetDisplaySwitch *displays);
void RS_targetDisplaysUpdate(TargetDisplaySwitch *displays, float seconds);
void RS_hudTimersUpdate(HudTimers *timers, float seconds); // updates the timers
int RS_cockpitGetPanelMatrices(PLAYERcockpit *cockpit, Matrix34 *panels); // where the HUD_PANEL_COUNT panels of a cockpit are; 0 if it has none
// Draw a player's part of the HUD on a panel of his cockpit:
void RS_healthDisplaysDrawOnPanel(HealthDisplaySwitch *displays, int player, Matrix34 panel); // the health
void RS_crosshairsDrawOnPanel(Crosshairs *crosshairs, int player, Matrix34 panel); // the crosshair
void RS_commandCrossesDrawOnPanel(CommandCrosses *crosses, int player, Matrix34 panel); // the command cross
void RS_radarsDrawOnPanel(Radars *radars, int player, Matrix34 panel); // the radar
void RS_hintsUpdatePlayer(UICTX *hud, float seconds); // updates the hints of a player
void RS_hintsDrawPlayer(UICTX *hud, float opacity);
// Update the hints of one group of modes each. 1: no other one is asked.
int RS_hintTowUpdate(UICTX *hud, float seconds);
int RS_hintDoorUpdate(UICTX *hud, float seconds);
int RS_hintGrappleUpdate(UICTX *hud, float seconds);
int RS_hintTripodUpdate(UICTX *hud, float seconds);
int RS_hintRaceUpdate(UICTX *hud, float seconds);
int RS_hintSaberUpdate(UICTX *hud, float seconds);
int RS_hintBombUpdate(UICTX *hud, float seconds);
int RS_hintDetonatorChargeUpdate(UICTX *hud, float seconds);
int RS_hintCraftChangeUpdate(UICTX *hud, float seconds);
int RS_hintFloatyUpdate(UICTX *hud, float seconds);
int RS_hintLeaveTripodUpdate(UICTX *hud, float seconds);
int RS_hintIonChargeUpdate(UICTX *hud, float seconds);
int RS_hintMoveUpdate(UICTX *hud, float seconds);
// Ask one kind of hint each whether the mode may change, and prepare it: HUD_CHANGE_...
int RS_hintTowOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintDoorOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintGrappleOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintTripodOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintRaceOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintSaberOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintBombOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintDetonatorChargeOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintCraftChangeOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintFloatyOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintCircleWalkerOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintLeaveTripodOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintBumpOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintIonChargeOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintMoveOnModeChange(UICTX *hud, int old_mode, int mode);
int RS_hintNoneOnModeChange(UICTX *hud, int old_mode, int mode);
void RS_hintUpdateMode(UICTX *hud, float seconds); // updates the hint of the mode
void RS_crosshairsUpdate(Crosshairs *crosshairs, float seconds);
// Waits until the graphics chip has done everything and the last picture is on the TV, so that nothing is removed that it still draws. Returns 1.
int RS_frameQueueWaitForLastPicture();
void RS_crosshairsSetCharge(Crosshairs *crosshairs, int player, float charge); // shows the charge of the ion cannon or stun gun
void RS_crosshairsSetLaserCharge(Crosshairs *crosshairs, int player, float charge); // the same for the laser
float RS_crosshairsGetCharge(Crosshairs *crosshairs, int player); // the shown charge of the ion cannon or stun gun
void RS_healthDisplaySetHealth(HealthDisplaySwitch *displays, int player, float health, const Transform *transform); // sets the health that is shown, and the speedup's charge
void RS_healthDisplaySetModel(HealthDisplaySwitch *displays, int player); // gives a health display the model of the player's craft
int RS_radarGoalIsShown(const L3DradarGoal *goal, int player); // whether a player's radar can point at it now; player -1: any
// Finds the next goal of the level for a radar where the goals come one after another. position: the player's place, or 0 for that of the radar itself.
// Returns 0 if the level has none, or the radar has its goal from somewhere else.
int RS_radarUpdateGoalInRow(Radar *radar, const Vec3 *position, float seconds);
// Finds the nearest goal of the level for a radar, and works out where it is from the player. position: see RS_radarUpdateGoalInRow.
void RS_radarUpdateNearestGoal(Radar *radar, const Vec3 *position, float seconds);
int RS_commandCrossIsOpen(CommandCrosses *crosses, int player); // whether the player's cross is open on the screen; -1 for any player

int RS_hintShowPicture(UICTX *hud, int picture, int button); // shows a hint; without a picture, fades them out and frees this button for the weapons
int RS_hintIsCStickPushed(UICTX *hud); // whether the player has just pushed the C stick to a side

}

extern "C" int RS_hintsShowMoveNow(UIContexts *hints, int player); // shows him the hint how to move at once
extern "C" int RS_hintsHideMove(UIContexts *hints, int player); // takes it away again

// For a bike that can ram the one next to it.
extern "C" int RS_hintsShowBump(UIContexts *hints, int player, int is_negative_side); // shows to which of the two sides
extern "C" int RS_hintsHideBump(UIContexts *hints, int player); // no longer

#endif
