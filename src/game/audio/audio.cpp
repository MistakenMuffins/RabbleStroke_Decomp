#include "audio/audio.h"
#include "sound_hardware.h"
#include "audio/events.h"
#include "audio/level_audio.h"
#include "audio/music.h"
#include "audio/sound_emitter.h"
#include "audio/sound_events.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "hud/pause.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "sky/lightning.h"
#include "stdlib.h"
#include "system/memory_heap.h"

// Adds the group of one craft if it has a name and there is a group with that.
#define ADD_CRAFT(format, player_type, get_name) \
    name = get_name(player_type); \
    if (name[0]) { \
        sprintf(text, format, name); \
        if (RS_audioSdmFindGroup(&audio_sdm, text, &group)) \
            sounds->RS_addGroup(group); \
    }

// The sounds that a level needs beside its own, none yet.
LevelSounds level_sounds;

// Sets the sounds up and loads those that stay all the time.
void RS_audioInit(int part)
{
    if (part <= 0) {
        sound_event_table = RS_soundEventTableInit(new SoundEventTable);
        fn_7F659934(&sound_memory_hooks);

        u32 aram_size = RS_programGetVirtualStart() - ARGetBaseAddress();

        fn_7F655E30(56, 20, 50, 1, 3, aram_size);
        sndOutputMode(SND_OUTPUTMODE_SURROUND);
        fn_7F644640(0, 1, 1);
        RS_soundVolumesInit(&sound_volumes);
        RS_listenersInit();
        fn_7F64439C(SND_VOLUME_MAX, 0, 255);
        RS_musicStreamsInit();
        RS_audioSdmLoad(&audio_sdm, "audio/data");
        RS_audioGroupStackInit(&audio_group_stack, audio_sdm.project, audio_sdm.file_name);
        RS_soundEmitterPoolInit();
        RS_audioSongDataInit(&audio_song_data, &audio_sdm);
        is_commentary_on = 0;
        RS_levelSoundsInit(&level_sounds);
        only_music_heard = 0;
        frontend_music = FRONTEND_MUSIC_NONE;
        is_single_player_credits = 1;
        RS_audioSetStartDelay(0);
        RS_audioReverbCreate();
    }
    if (part == 1 || part < 0) {
        RS_speechInit();

        int set = RS_audioSdmFindSet(&audio_sdm, "static");

        RS_loadingWait(0, 0, 1);
        if (set != -1) {
            RS_audioGroupStackLoadSet(&audio_group_stack, audio_sdm.project->sets->items[set], 0, 1);
            RS_loadingWait(0, 0, 1);
            RS_audioSongDataLoadSet(&audio_song_data, set, LOADED_SONG_STATIC);
            RS_loadingWait(0, 0, 1);
        }
        RS_musicInit();
    }
}

// Returns what a player's craft is called in the names of his sounds ("sfx_player_..."). "": it has no sounds of its own, like the
// small falcon, two of the guns and all players on foot.
const char *RS_audioGetPlayerCraftName(int player_type)
{
    const char *name;

    switch (player_type) {
    case PLAYER::PLAYER_TYPE_XWING:
        name = "x_wing";
        break;
    case PLAYER::PLAYER_TYPE_BWING:
        name = "b_wing";
        break;
    case PLAYER::PLAYER_TYPE_AWING:
        name = "a_wing";
        break;
    case PLAYER::PLAYER_TYPE_CLOUD_CAR:
        name = "cloud_car";
        break;
    case PLAYER::PLAYER_TYPE_SNOW_SPEEDER:
        name = "snowspeeder";
        break;
    case PLAYER::PLAYER_TYPE_YWING:
        name = "y_wing";
        break;
    case PLAYER::PLAYER_TYPE_FALCON:
        name = "falcon";
        break;
    case PLAYER::PLAYER_TYPE_FALCON_SMALL:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_FALCON_GUN:
        name = "falcon_gunport";
        break;
    case PLAYER::PLAYER_TYPE_FALCON_MINI_GUN:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_TIE_FIGHTER:
        name = "tie_fighter";
        break;
    case PLAYER::PLAYER_TYPE_TIE_INTERCEPTOR:
        name = "tie_interceptor";
        break;
    case PLAYER::PLAYER_TYPE_TIE_BOMBER:
        name = "tie_bomber";
        break;
    case PLAYER::PLAYER_TYPE_TIE_HUNTER:
        name = "tie_hunter";
        break;
    case PLAYER::PLAYER_TYPE_TIE_VADER:
        name = "darth_vader_tie";
        break;
    case PLAYER::PLAYER_TYPE_SKY_HOPPER:
        name = "t16";
        break;
    case PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE:
        name = "imperial_shutlle"; // spelled like this, other than for the wingmen
        break;
    case PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE_GUN:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_SLAVE:
        name = "slave1";
        break;
    case PLAYER::PLAYER_TYPE_SLAVE_EP2:
        name = "slave1";
        break;
    case PLAYER::PLAYER_TYPE_NSF:
        name = "nsf1";
        break;
    case PLAYER::PLAYER_TYPE_RUDI:
        name = "car";
        break;
    case PLAYER::PLAYER_TYPE_SPEEDER_BIKE:
        name = "speederbike";
        break;
    case PLAYER::PLAYER_TYPE_DANTOOINE_BIKE:
        name = "speederbike";
        break;
    case PLAYER::PLAYER_TYPE_SWOOP_BIKE:
        name = "swoopbike";
        break;
    case PLAYER::PLAYER_TYPE_ATAT_GUN:
        name = "atat";
        break;
    case PLAYER::PLAYER_TYPE_ATST:
        name = "atst";
        break;
    case PLAYER::PLAYER_TYPE_ATPT:
        name = "atpt";
        break;
    case PLAYER::PLAYER_TYPE_JSF:
        name = "jsf";
        break;
    case PLAYER::PLAYER_TYPE_IMPERIAL_TRIPOD_GUN:
        name = "tripod_laser";
        break;
    case PLAYER::PLAYER_TYPE_LAND_SPEEDER:
        name = "landspeeder";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_TAUNTAUN:
        name = "tauntaun";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_FARMBOY:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_YAVIN:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_DANTOOINE:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_DAGOBAH:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_JEDI:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LUKE_RALLTIIR:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_HAN_ENDOR:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_HAN_EMPIRE:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_WEDGE:
        name = "";
        break;
    case PLAYER::PLAYER_TYPE_LEIA_BESPIN:
        name = "";
        break;
    default:
        name = "";
        break;
    }
    return name;
}

// Returns what a wingman's craft is called in the names of his sounds ("sfx_wingmen_..."). "": it has no sounds of its own.
const char *RS_audioGetWingmanCraftName(int player_type)
{
    const char *name;

    switch (player_type) {
    case PLAYER::PLAYER_TYPE_XWING:
        name = "x_wing";
        break;
    case PLAYER::PLAYER_TYPE_BWING:
        name = "b_wing";
        break;
    case PLAYER::PLAYER_TYPE_AWING:
        name = "a_wing";
        break;
    case PLAYER::PLAYER_TYPE_CLOUD_CAR:
        name = "cloud_car";
        break;
    case PLAYER::PLAYER_TYPE_SNOW_SPEEDER:
        name = "snowspeeder";
        break;
    case PLAYER::PLAYER_TYPE_YWING:
        name = "y_wing";
        break;
    case PLAYER::PLAYER_TYPE_FALCON:
        name = "falcon";
        break;
    case PLAYER::PLAYER_TYPE_SKY_HOPPER:
        name = "t16";
        break;
    case PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE:
        name = "imperial_shuttle";
        break;
    case PLAYER::PLAYER_TYPE_SLAVE:
        name = "slave1";
        break;
    case PLAYER::PLAYER_TYPE_SLAVE_EP2:
        name = "slave1";
        break;
    case PLAYER::PLAYER_TYPE_NSF:
        name = "nsf1";
        break;
    case PLAYER::PLAYER_TYPE_RUDI:
        name = "car";
        break;
    case PLAYER::PLAYER_TYPE_SPEEDER_BIKE:
        name = "speederbike";
        break;
    case PLAYER::PLAYER_TYPE_DANTOOINE_BIKE:
        name = "speederbike";
        break;
    case PLAYER::PLAYER_TYPE_JSF:
        name = "jsf";
        break;
    case PLAYER::PLAYER_TYPE_LAND_SPEEDER:
        name = "landspeeder";
        break;
    case PLAYER::PLAYER_TYPE_TAUNTAUN:
        name = "tauntaun";
        break;
    default:
        name = "";
        break;
    }
    return name;
}

// Finds the sound groups for the craft of the players and the wingmen in all parts of the level: "sfx_player_..." and "sfx_wingmen_...".
void GAMElevel::RS_addCraftSounds(LevelSounds *sounds)
{
    char text[256];
    SND_GROUPID group;
    const char *name;

    for (u32 player = 0; player < player_count; player++) {
        ADD_CRAFT("sfx_player_%s", RS_getFirstPlayerType(player), RS_audioGetPlayerCraftName)
        ADD_CRAFT("sfx_wingmen_%s", RS_getFirstPlayerType(player), RS_audioGetWingmanCraftName)
    }

    for (int part = 0; part < RS_levelGetPartCount(this); part++) {
        for (u32 player = 0; player < player_count; player++) {
            if (!RS_keepsPlayerType(part, player)) {
                ADD_CRAFT("sfx_player_%s", RS_getPartPlayerType(part, player), RS_audioGetPlayerCraftName)
                ADD_CRAFT("sfx_wingmen_%s", RS_getPartPlayerType(part, player), RS_audioGetWingmanCraftName)
            }
        }
        const int *types = RS_levelGetCraftTypes(this, part);
        for (int i = 0; types[i] != PLAYER::PLAYER_TYPE_COUNT; i++) {
            ADD_CRAFT("sfx_player_%s", types[i], RS_audioGetPlayerCraftName)
            ADD_CRAFT("sfx_wingmen_%s", types[i], RS_audioGetWingmanCraftName)
        }
    }
}

// Loads the songs that a level needs beside those of its own set, and adds their groups. No level needs any: the list of names is empty.
void GAMElevel::RS_loadExtraSongs(LevelSounds *sounds)
{
    for (int part = 0; part < RS_levelGetPartCount(this); part++) {
        const char **names = extra_song_names;
        for (int i = 0; names[i]; i++) {
            SND_GROUPID group;
            SND_SONGID song;
            if (RS_audioFindSong(names[i], &group, &song) && !RS_audioSongDataHasSong(&audio_song_data, group, song)) {
                for (u32 j = 0; audio_sdm.project->sets->items[SOUND_SET_SONGS]->banks[j] != SOUND_NO_ID; j++) {
                    SoundBankInfo *bank = audio_sdm.project->banks->items[audio_sdm.project->sets->items[SOUND_SET_SONGS]->banks[j]];
                    SongInfo *songs = bank->songs;
                    u32 song_count = bank->song_count;
                    u32 k;
                    for (k = 0; k < song_count; k++) {
                        if (songs[k].group == group && songs[k].song == song) {
                            RS_audioSongDataLoadSong(&audio_song_data, &songs[k], LOADED_SONG_LEVEL);
                            sounds->RS_addGroup(group);
                            break;
                        }
                    }
                    if (k != song_count)
                        break;
                }
            }
        }
    }
}

// Loads the sounds of a level: those of its own set, and from the set "pool" the groups that the level and its craft need.
void RS_audioLoadLevel()
{
    SND_GROUPID *groups[2];

    LevelSounds *sounds = &level_sounds;

    RS_levelSoundsClearGroups(sounds);
    sounds->set = 0;
    RS_speechClearVersions();
    RS_getLevelAudio()->RS_addCraftSounds(sounds);
    RS_getLevelAudio()->RS_loadExtraSongs(sounds);

    const char *name = RS_eventsGetLevelName();
    int set = name[0] ? RS_audioSdmFindSet(&audio_sdm, name) : -1;
    if (set != -1) {
        level_sounds.set = audio_sdm.project->sets->items[set];
        groups[0] = level_sounds.set->groups;
    } else {
        level_sounds.set = 0;
        groups[0] = (SND_GROUPID *)no_groups_to_load;
    }
    groups[1] = level_sounds.RS_getGroups();
    if (set != -1)
        RS_audioSongDataLoadSet(&audio_song_data, set, LOADED_SONG_LEVEL);

    int pool = RS_audioSdmFindSet(&audio_sdm, "pool");
    if (pool != -1)
        RS_audioGroupStackLoadSet(&audio_group_stack, audio_sdm.project->sets->items[pool], groups, 2);
    if (level_sounds.set)
        RS_audioGroupStackLoadSet(&audio_group_stack, level_sounds.set, 0, 1);
    RS_commentaryPrepare();
    has_song_started = 0;
}

// The level starts: all kinds of sounds are heard again, and the background sounds start.
void RS_audioStartLevel()
{
    RS_vmTouchPriorityPages();
    RS_audioSdmChooseLevelEvents(&audio_sdm);
    if (!has_song_started)
        RS_musicZoneStop(300);
    RS_getLevelAudio()->RS_setMaxVoices();
    RS_audioSetStartDelay(5);
    // music and effects are quieter in a level with the developers' commentary, so that it can be understood
    if (!is_commentary_on)
        RS_soundVolumesSetDuringSpeech(&sound_volumes, 1.0f, 1.0f, 0.0f);
    else
        RS_soundVolumesSetDuringSpeech(&sound_volumes, 0.4f, 0.4f, 0.3f);
    RS_soundVolumesFade(&sound_volumes, 1.0f, 1.0f, 1.0f, 0.0f);
    RS_getLevelAudio()->RS_startAmbience();
    RS_commentaryStart();
    RS_genericSoundsClear();
    level_sounds_started = 0;
}

// The level is over: removes its sounds and songs, in the opposite order of RS_audioLoadLevel.
void RS_audioFreeLevel()
{
    SND_GROUPID *groups[2];

    RS_musicStopAll();
    RS_commentaryStop();
    if (level_sounds.set) {
        RS_audioGroupStackFreeSet(&audio_group_stack, level_sounds.set, 0, 1);
        groups[0] = level_sounds.set->groups;
    } else {
        groups[0] = (SND_GROUPID *)no_groups_to_free;
    }
    groups[1] = level_sounds.RS_getGroups();

    int pool = RS_audioSdmFindSet(&audio_sdm, "pool");
    if (pool != -1)
        RS_audioGroupStackFreeSet(&audio_group_stack, audio_sdm.project->sets->items[pool], groups, 2);
    RS_audioSongDataFreeKind(&audio_song_data, LOADED_SONG_LEVEL);
    RS_levelSoundsClearGroups(&level_sounds);
    level_sounds.set = 0;
}

// Changes the music of the menus (FRONTEND_MUSIC_...): stops the old one and starts the new one. Returns 0 if it plays already.
int RS_musicSetFrontendState(int state)
{
    if (state == frontend_music)
        return 0;

    switch (frontend_music) {
    case FRONTEND_MUSIC_NONE:
        break;
    case FRONTEND_MUSIC_TITLE:
        RS_eventTurnOff("mus_rogue_title");
        break;
    case FRONTEND_MUSIC_MISSION_SELECT:
        RS_eventTurnOff("mus_mission_select");
        break;
    case FRONTEND_MUSIC_MISSION_COMPLETE:
        RS_eventTurnOff("mus_mission_complete");
        break;
    case FRONTEND_MUSIC_MISSION_COMPLETE_COOP:
        RS_eventTurnOff("mus_mission_complete_coop");
        break;
    case FRONTEND_MUSIC_MISSION_FAILED:
        RS_eventTurnOff("mus_mission_failed");
        break;
    case FRONTEND_MUSIC_MISSION_FAILED_COOP:
        RS_eventTurnOff("mus_mission_failed_coop");
        break;
    case FRONTEND_MUSIC_VERSUS_COMPLETE:
        RS_eventTurnOff("mus_versus_complete");
        break;
    case FRONTEND_MUSIC_LOAD:
        RS_eventTurnOff("mus_load");
        break;
    case FRONTEND_MUSIC_FADED:
        RS_musicStopAll();
        break;
    }

    switch (state) {
    case FRONTEND_MUSIC_NONE:
        break;
    case FRONTEND_MUSIC_TITLE:
        RS_eventTurnOn("mus_rogue_title");
        break;
    case FRONTEND_MUSIC_MISSION_SELECT:
        RS_eventTurnOn("mus_mission_select");
        break;
    case FRONTEND_MUSIC_MISSION_COMPLETE:
        RS_eventTurnOn("mus_mission_complete");
        break;
    case FRONTEND_MUSIC_MISSION_COMPLETE_COOP:
        RS_eventTurnOn("mus_mission_complete_coop");
        break;
    case FRONTEND_MUSIC_MISSION_FAILED:
        RS_eventTurnOn("mus_mission_failed");
        break;
    case FRONTEND_MUSIC_MISSION_FAILED_COOP:
        RS_eventTurnOn("mus_mission_failed_coop");
        break;
    case FRONTEND_MUSIC_VERSUS_COMPLETE:
        RS_eventTurnOn("mus_versus_complete");
        break;
    case FRONTEND_MUSIC_LOAD:
        RS_eventTurnOn("mus_load");
        break;
    }
    frontend_music = state;
    return 1;
}

// Lightning has struck on Dantooine: plays the thunder if the place is near: less than 500 away in part 0 of the level, or 800 in part 2. In a
// cutscene and in part 1 there is none. Returns whether it did. The second parameter is not used.
int RS_thunderPlay(Vec3 position, int)
{
    int part;

    if (RS_levelHistoryGet(&part, 0) == LEVEL_NUMBER_L_02_DANTOOINE && (part == 0 || part == 2) && !RS_csServicesIsPlaying(&current_game->cutscenes)) {
        Vec3 ear = *(const Vec3 *)&RS_listenersGet(0)->pos; // MusyX has a vector type of its own
        Vec3 place = position;

        // only the distance on the ground counts
        ear.u.values[1] = 0.0f;
        position.u.values[1] = 0.0f;
        float distance = RS_vec3Distance(&position, &ear);
        if ((part == 0 && distance < 500.0f) || (part == 2 && distance < 800.0f)) {
            Transform transform;
            RS_transformReset(&transform);
            transform.position = place;
            RS_eventPlayAtPlace(&transform, "dantooine_thunder");
            return 1;
        }
    }
    return 0;
}

extern "C" {

// Gives the sound library memory, which can be virtual: SND_HOOKS::malloc.
void *RS_audioAlloc(u32 len)
{
    return RS_memAlloc(len, MEMORY_FLAG_PRIORITY | MEMORY_FLAG_UNUSED_1);
}

// Gives the sound library memory that can't be virtual: SND_HOOKS::mallocPhysical.
void *RS_audioAllocPhysical(u32 len)
{
    return RS_memAlloc(len, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
}

}

// Finds a piece of speech that is read from the disc while it plays.
SpeechStreamFile *RS_audioFindSpeech(u16 id)
{
    return RS_audioGroupStackFindSpeech(&audio_group_stack, id);
}

// A level that has no sounds yet.
void RS_levelSoundsInit(LevelSounds *sounds)
{
    RS_levelSoundsClearGroups(sounds);
    sounds->set = 0;
}

// Forgets the groups that a level needs beside its own ones.
void RS_levelSoundsClearGroups(LevelSounds *sounds)
{
    sounds->num_groups = 0;
}

// Sets how many voices of MusyX music and effects can have at most: 20 and 50. Together they can only have 56, see RS_audioInit.
void GAMElevel::RS_setMaxVoices()
{
    sndSetMaxVoices(20, 50);
}

// The level is over: its background sounds stop, and effects and speech fade out. The music goes on.
void RS_audioEndLevel()
{
    RS_getLevelAudio()->game_unk_38();
    RS_getLevelAudio()->RS_stopSublevelAudio();
    RS_soundVolumesFade(&sound_volumes, 1.0f, 0.0f, 0.0f, 0.3f);
    RS_getLevelAudio()->RS_stopAmbience();
    RS_soundEmitterPoolClear();
    RS_audioUpdate(0.0f);
}

// Returns the number of a sound effect, or SOUND_NO_ID if there is none with this name.
u16 RS_audioGetEventSound(const char *name)
{
    return RS_soundEventFindFirstSound(name);
}

// Sets whether effects have sounds.
void RS_genericSoundsSetOn(int have_sounds)
{
    generic_sounds_on = have_sounds;
}

// Returns whether effects have sounds.
int RS_genericSoundsIsOn()
{
    return generic_sounds_on;
}

// Keeps in mind that the sound of an effect has been played, so that it isn't played again. Returns 0 if there is no room.
int RS_genericSoundsAdd(const void *effect)
{
    if (effect) {
        if (generic_sound_count != AUDIO_MAX_PLAYED_EFFECTS) {
            generic_sound_effects[generic_sound_count++] = effect;
            return 1;
        }
        RS_debugPrint("\033[31maudio.cpp: too many generic SFX, tell Nicolas !\n"); // in red
    }
    return 0;
}

// Returns whether the sound of an effect has been played already.
int RS_genericSoundsHas(const void *effect)
{
    for (u16 i = 0; i < generic_sound_count; i++) {
        if (effect == generic_sound_effects[i])
            return 1;
    }
    return 0;
}

// Forgets which effects have played their sounds.
void RS_genericSoundsClear()
{
    for (u16 i = 0; i < AUDIO_MAX_PLAYED_EFFECTS; i++)
        generic_sound_effects[i] = 0;
    generic_sound_count = 0;
}

// Tells the sounds which credits are shown, and so which music they have.
void RS_creditsSetSinglePlayer(unsigned char is_single_player)
{
    is_single_player_credits = is_single_player;
}

// Returns whether the credits are those of the one-player game.
unsigned char RS_creditsIsSinglePlayer()
{
    return is_single_player_credits;
}
