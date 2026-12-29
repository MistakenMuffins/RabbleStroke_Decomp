#ifndef HANGAR_H
#define HANGAR_H

// The place where the players choose their craft.

#include "animation/curve.h"
#include "vehicles/hangar_craft.h"
#include "hud/hud.h"
#include "graphics/image.h"
#include "levels/level.h"
#include "level_data/level_data.h"
#include "menus/level_select.h"
#include "system/pad.h"
#include "player/player.h"
#include "shading/texts.h"
#include "menus/tween.h"

// What is written on the screen of a hangar.
struct HangarText {
    FElevelSelectFade fade;
};

// "selectCraft", at the start.
struct HangarSelectText : HangarText {
    TextImage image;
    int is_game; // "selectGame" instead

    HangarSelectText() {}
};

// "waiting", for a player who has chosen already.
struct HangarWaitingText : HangarText {
    TextImage image;
    int player;

    HangarWaitingText() {}
};

// About the craft that stands before each player.
struct HangarCraftText : HangarText {
    TextImage names[2];
    TextImage upgrades[2]; // of its second weapon, see RS_hangarWeaponIcon
    TextImage description; // "craftDescription": the button for it, probably
    FElevelSelectFade fades[2];
    int craft[2]; // PLAYER::PLAYER_TYPE, -1: none
    float stick_picture_time;
    unsigned int stick_picture; // which picture of the C-stick comes next; the fourth is the second one again
    int is_available[2]; // the player can take it

    HangarCraftText() NAMED(HangarCraftText__ctor);
};

// The pictures of the buttons, for a single player.
struct HangarButtons : HangarText {
    enum { Y_BUTTON, X_BUTTON, ARROW, HELMET, JUMP, PICTURE_COUNT };
    IMGextended pictures[PICTURE_COUNT];
};

// A craft that a player gets in all hangars with a prize.
struct HangarPrize {
    unsigned char craft; // a PLAYER::PLAYER_TYPE, PLAYER_TYPE_COUNT at the end
    unsigned char prize; // PRIZE_..., 255: he has it from the start
};

// Which hangar comes before a level.
struct HangarLevel {
    unsigned short level; // its number, LEVEL_NUMBER_NONE at the end
    unsigned short hangar; // the number of the hangar, or LEVEL_NUMBER_NONE
    unsigned char craft[2]; // what the players get for the level and stand before at first; PLAYER_TYPE_COUNT for the second one: he plays alone
    unsigned char player_types[2]; // what they are in the hangar
    int unk_8;
};
enum { LEVEL_NUMBER_NONE = 74 };

struct LEVELhangar : GAMElevel {
    Curve curves[2];
    HangarSelectText *select_text;
    HangarWaitingText *waiting_text;
    HangarCraftText *craft_text;
    HangarButtons *buttons;
    unsigned int craft[2]; // what stands before each player: a handle of level data, or 0
    unsigned int chosen_craft[2]; // the same for what he has taken
    int choosing_count; // how many players still have to take one
    float speech_delay; // until a player can start the narrator again
    float idle_time; // until the narrator starts by himself
    int speech_player; // who started him
    int is_stick_held[2];
    FElevelSelectFade view_darkness[2]; // for each player

    LEVELhangar() NAMED(LEVELhangar__ctor);
    virtual void RS_addCraftSounds(LevelSounds *sounds);
    virtual void RS_startLeaveMusic(); // when the players have chosen
    virtual int RS_getHangarIndex(); // 2: they choose a game, not a craft
    virtual void RS_overrideDefaults() NAMED(LEVELhangar__RS_overrideDefaults);
    virtual void RS_levelStart() NAMED(LEVELhangar__RS_levelStart); // loads a hangar
    virtual void RS_update(float seconds, int is_paused) NAMED(LEVELhangar__RS_update);
    virtual int RS_getFirstPlayerType(int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual int RS_getPartPlayerType(int part, int player);
    virtual void RS_free() NAMED(LEVELhangar__RS_free);
};

// The hangars; their names and numbers are in levels.h.
struct LEVEL_Hangar_Calamari : LEVELhangar {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getHangarIndex();
    virtual void RS_levelStart();
    virtual void RS_setLights();
    virtual void RS_free();
    virtual void RS_startLeaveMusic();
};

struct LEVEL_Hangar_Hoth : LEVELhangar {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getHangarIndex();
    virtual void RS_levelStart();
    virtual void RS_startLeaveMusic();
};

struct LEVEL_Hangar_Imperial : LEVELhangar {
    static int RS_getNumber();
    static const char *RS_getName();

    int has_changed; // RS_imperialHangarChange has been called
    FElevelSelectFade change; // how far the fog and the lights are

    virtual void RS_overrideDefaults();
    virtual void RS_setLights();
    virtual int RS_getHangarIndex();
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_free();
};

struct LEVEL_Hangar_Yavin : LEVELhangar {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getHangarIndex();
    virtual void RS_levelStart();
    virtual void RS_setLights();
    virtual void RS_free();
    virtual void RS_startLeaveMusic();
};

extern "C" {

// What the narrator tells about each craft: names of sounds, 0 at the end.
extern const char *xwing_hangar_speech[];
extern const char *ywing_hangar_speech[];
extern const char *awing_hangar_speech[];
extern const char *bwing_hangar_speech[];
extern const char *snowspeeder_hangar_speech[];
extern const char *falcon_hangar_speech[];
extern const char *vader_tie_hangar_speech[];
extern const char *slave1_hangar_speech[];
extern const char *tiebomber_hangar_speech[];
extern const char *tiehunter_hangar_speech[];
extern const char *nsf1_hangar_speech[2];
extern const char *imperial_shuttle_hangar_speech[2];
extern const char *tie_hangar_speech[2];
extern const char *rudimobil_hangar_speech[2];
extern const char *jsf_hangar_speech[2];

int RS_buildHangar(int level, int *hangar, int only_asks); // works out which craft there are for a level; returns whether it has a hangar
// These three add a craft to one of the three lists (level.h), and to the first one as well, unless it is there already.
void RS_hangarAddUnlockedCraft(int craft); // to the second one: the player has won it
void RS_hangarAddOfferedCraft(int craft); // to the third one: it can be taken
void RS_hangarAddShownCraft(int craft); // only to the first one: it just stands there
void RS_hangarListCampaignCraft(int level, int hangar); // which craft there are in the hangars of the campaign with one player; hangar: 11 to 14
void RS_hangarListCoopCraft(int level, int hangar); // and with two players
int RS_hangarGetPlayerCount(); // how many players are in the hangar
GAMElevel *RS_levelCreateNext(); // makes the level
void RS_levelSetNext(int number, int part); // says which level RS_levelCreateNext makes, by its number
int RS_hangarIsCraftUnlocked(int craft); // after that: whether the player can take it
int RS_hangarIsCraftOffered(int craft); // whether it has a place there, probably also if he doesn't have it yet
extern const HangarLevel hangar_levels[];
extern const HangarPrize hangar_campaign_prizes[]; // with one player
extern const HangarPrize hangar_coop_prizes[]; // with two
int RS_hangarCanTakeCraft(LEVELhangar *hangar, int player, unsigned int craft); // whether the player can take what this handle stands for: nobody else has it
void RS_hangarStopNarrator(LEVELhangar *hangar, int player); // silences the narrator if this player started him, or always with -1
void RS_hangarUpdateChoice(LEVELhangar *hangar, int player);
void RS_hangarSelectTextInit(HangarSelectText *text, int is_game);
void RS_hangarWaitingTextInit(HangarWaitingText *text);
void RS_hangarCraftTextInit(HangarCraftText *text); // these four set everything up when the hangar is loaded
void RS_hangarButtonsInit(HangarButtons *buttons);
void RS_hangarSelectTextFree(HangarSelectText *text); // these four: before they are freed; they do nothing, apart from the last one, probably
void RS_hangarWaitingTextFree(HangarWaitingText *text);
void RS_hangarCraftTextFree(HangarCraftText *text);
void RS_hangarButtonsFree(HangarButtons *buttons);
void RS_hangarSelectTextUpdate(HangarSelectText *text, float seconds); // and these in every frame
void RS_hangarWaitingTextUpdate(HangarWaitingText *text, float seconds);
void RS_hangarCraftTextUpdate(HangarCraftText *text, float seconds);
void RS_hangarButtonsUpdate(HangarButtons *buttons, float seconds);
void RS_hangarTextPicturesFree(); // takes back RS_hangarTextPicturesLoad
extern const Color imperial_hangar_old_fog_color; // the fog of the Imperial hangar at first, and after it has changed
extern const Color imperial_hangar_fog_color;
extern const Color imperial_hangar_old_light_color; // the same for Global_800A0908::light_color
extern const Color imperial_hangar_light_color;
extern const HudPlace hangar_y_button_place; // on the left
extern const HudPlace hangar_x_button_place; // on the right
extern const HudOffset hangar_button_offsets[6]; // of each picture from there
void RS_hangarButtonsDraw(HangarButtons *buttons, Viewport *viewport); // draws them
void RS_hangarTextPicturesLoad(); // loads the pictures and fonts for the texts
void RS_hangarDrawPass(int view, Viewport *viewport, ViewCamera *camera); // draws the texts
extern const float hangar_select_text_heights[2]; // how far down the texts are, with one player and with two
extern const float hangar_waiting_text_heights[2]; // for each player
const Text *RS_hangarFindText(const char *name); // of the hangar
const Text *RS_hangarWeaponIcon(int player_type, unsigned int level); // the picture of its second weapon, or 0
const Text *RS_hangarGetCraftName(int craft); // the name of a craft
void RS_hangarCraftTextShow(HangarCraftText *text, int player, int craft, int is_available); // craft: a PLAYER::PLAYER_TYPE, -1: he stands before none
void RS_hangarWaitingTextShow(HangarWaitingText *text, int player); // shows it
extern int hangar_start_craft[2]; // the craft that each player had last, so that he starts in front of it.
void RS_hangarUpdateNarrator(LEVELhangar *hangar, float seconds);
void RS_imperialHangarChange(LEVEL_Hangar_Imperial *hangar); // for a script: once, runs a script of the first player's start

}

// The three lists: whether a craft is in one, the same as RS_hangarIsCraftShown and the next two, and how it is added.
inline int RS_isShown(int craft)
{
    for (unsigned int i = 0; i < HANGAR_CRAFT_MAX && hangar_shown_craft[i] != PLAYER::PLAYER_TYPE_COUNT; i++) {
        if (hangar_shown_craft[i] == craft)
            return 1;
    }
    return 0;
}

inline void RS_addShown(int craft)
{
    unsigned int count = 0;
    while (count < HANGAR_CRAFT_MAX && hangar_shown_craft[count] != PLAYER::PLAYER_TYPE_COUNT)
        count++;
    hangar_shown_craft[count] = craft;
    hangar_shown_craft[count + 1] = PLAYER::PLAYER_TYPE_COUNT;
}

inline int RS_isWon(int craft)
{
    for (unsigned int i = 0; i < HANGAR_CRAFT_MAX && hangar_unlocked_craft[i] != PLAYER::PLAYER_TYPE_COUNT; i++) {
        if (hangar_unlocked_craft[i] == craft)
            return 1;
    }
    return 0;
}

inline void RS_addWon(int craft)
{
    unsigned int count = 0;
    while (count < HANGAR_CRAFT_MAX && hangar_unlocked_craft[count] != PLAYER::PLAYER_TYPE_COUNT)
        count++;
    hangar_unlocked_craft[count] = craft;
    hangar_unlocked_craft[count + 1] = PLAYER::PLAYER_TYPE_COUNT;
}

inline int RS_isOffered(int craft)
{
    for (unsigned int i = 0; i < HANGAR_CRAFT_MAX && hangar_offered_craft[i] != PLAYER::PLAYER_TYPE_COUNT; i++) {
        if (hangar_offered_craft[i] == craft)
            return 1;
    }
    return 0;
}

inline void RS_addOffered(int craft)
{
    unsigned int count = 0;
    while (count < HANGAR_CRAFT_MAX && hangar_offered_craft[count] != PLAYER::PLAYER_TYPE_COUNT)
        count++;
    hangar_offered_craft[count] = craft;
    hangar_offered_craft[count + 1] = PLAYER::PLAYER_TYPE_COUNT;
}

// Sets up a text of the hangar by its name, like RS_showMenuText of level_select.h.
inline void RS_setHangarText(TextImage *image, const char *name, const Vec2 *place, float size, const Color *color, int shadow, const u16 *letters)
{
    RS_menuTextSetUp(image, RS_hangarFindText(name), place, size, color, shadow, letters);
}

#endif
