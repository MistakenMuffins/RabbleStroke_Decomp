#ifndef AUDIO_H
#define AUDIO_H

// The game's sounds, which are played by the library MusyX (sound_library.h).

#include "common.h"
#include "console.h"
#include "sound_library.h"

struct Vec3;

namespace AUD {
struct GAMEAudioBase;
}

// ---- Volumes ----

// A volume from 0 to 1 that can change slowly. The interrupts are off while it changes, so that nobody else sees half of it.
struct SoundFader {
    float value;
    float target;
    float speed; // how much it changes in a second

    // seconds: 0: at once
    void RS_fadeTo(float volume, float seconds)
    {
        int were_enabled = OSDisableInterrupts();
        target = volume;
        if (seconds == 0.0f)
            value = volume;
        else
            speed = (volume - value) / seconds;
        OSRestoreInterrupts(were_enabled);
    }

    void RS_update(float seconds)
    {
        int were_enabled = OSDisableInterrupts();
        if (value != target) {
            value += speed * seconds;
            if (speed < 0.0f) {
                if (value < target)
                    value = target;
            } else {
                if (value > target)
                    value = target;
            }
        }
        OSRestoreInterrupts(were_enabled);
    }
};

// The volume of one kind of sounds: the product of its parts.
struct SoundVolume {
    SoundFader level; // the game turns it down and up
    SoundFader during_speech; // what is left of it while somebody speaks
    SoundFader setting; // from the sound settings
};

struct SoundVolumes {
    SoundVolume music;
    SoundVolume effects;
    SoundVolume speech; // UNUSED: its during_speech is set, but never changes
    int is_off; // not 0: everything is silent
};

// ---- The data of the sounds ----

#define SOUND_NO_ID 0xffff // the end of a list of numbers, or none

// The sizes of the arrays here.
enum {
    AUDIO_MAX_LEVEL_EXTRAGROUPS = 32,
    MAX_GROUPS = 64,
    AUDIO_MAX_SONGS = 128,
    AUDIO_MAX_PLAYED_EFFECTS = 128
};

// An index into SoundProject::sets that the game uses without looking for its name.
enum {
    SOUND_SET_SONGS = 2 // its banks have the songs
};

// Where something stands in the file with the sounds.
struct SoundFilePart {
    u32 offset;
    u32 size;
};

// A song (MIDI data for MusyX), and the numbers that MusyX knows it by.
struct SongInfo {
    SoundFilePart data;
    SND_GROUPID group;
    SND_SONGID song;
};

// Sounds that are loaded together: the four files that MusyX needs, for one or more of its groups.
struct SoundBankInfo {
    SoundFilePart project;
    SoundFilePart pool;
    SoundFilePart sample_directory;
    SoundFilePart samples;
    SoundFilePart streams; // the list of speech that is read from the disc while it plays; size 0: none
    u32 song_count;
    SongInfo *songs;
    SND_GROUPID *groups; // SOUND_NO_ID at the end
};

struct SoundBankList {
    u32 count;
    SoundBankInfo *items[1]; // the real length is count
};

// What a level or a part of the game needs. Both lists have SOUND_NO_ID at the end.
struct SoundSet {
    SND_GROUPID *groups;
    u16 *banks; // indices into SoundProject::banks
    u32 name; // see SoundProject::texts
};

struct SoundSetList {
    u32 count;
    SoundSet *items[1]; // the real length is count
};

struct SongName {
    u32 name; // see SoundProject::texts
    SND_GROUPID group;
    SND_SONGID song;
};

struct SongNameList {
    u32 count;
    SongName items[1]; // the real length is count
};

struct SoundGroupName {
    u32 name; // see SoundProject::texts
    SND_GROUPID group;
};

struct SoundGroupNameList {
    u32 count;
    SoundGroupName items[1]; // the real length is count
};

// The levels that a sound or a song of an event is for: "all" or "<default>", the name of a SoundSet, or that of a level's mission.
struct SoundLevelNames {
    u32 count;
    u32 names[1]; // see SoundProject::texts; the real length is count
};

// A sound effect as the sound designers have set it up. One event can have several.
struct SoundEffect {
    SoundLevelNames *levels;
    SND_FXID fxid; // SOUND_NO_ID: it is silent
    u8 min_volume;
    u8 max_volume;
    float curve; // how the volume falls with the distance: SND_EMITTER::volPush
    float max_distance;
    unsigned char kind; // SOUND_...
    unsigned char unk_11[0x18 - 0x11];
};

// The same for a song.
struct SongEffect {
    SoundLevelNames *levels;
    SND_GROUPID group;
    SND_SONGID song;
    unsigned char slot; // SONG_SLOT_...
    unsigned char unk_9[2];
    unsigned char volume;
    unsigned char unk_c[0x14 - 0xc];
};

// EFFECT: SoundEffect or SongEffect.
template <class EFFECT>
struct EventEffects {
    u32 count;
    EFFECT items[1]; // the real length is count
};

template <class EFFECT>
struct NamedEventEffects {
    unsigned char unk_0[4];
    const char *event_name;
    EventEffects<EFFECT> *effects;
};

template <class EFFECT>
struct EventEffectsList {
    u32 count;
    NamedEventEffects<EFFECT> items[1]; // the real length is count
};

// The start of the file with the sounds, "audio/data".
struct SoundProject {
    u32 size;
    SoundBankList *banks;
    SoundSetList *sets;
    SongNameList *songs;
    EventEffectsList<SoundEffect> *sound_events; // what each event plays; RS_audioSdmChooseLevelEvents chooses from it
    EventEffectsList<SongEffect> *song_events;
    char *texts; // all names; the others have the distance from here to theirs
    SoundGroupNameList *groups;

    const char *RS_getText(u32 distance) const { return texts + distance; }
};

// One of the sounds or songs of an event in this level. EFFECT: SoundEffect or SongEffect.
template <class EFFECT>
struct EventReference {
    EFFECT *effect;
    EventReference *next;
};

// The sounds that the game knows.
struct AudioSDM {
    SoundProject *project;
    const char *file_name;
    EventReference<SoundEffect> **sfx_event_current_settings;
    EventReference<SoundEffect> *sfx_references;
    u32 sfx_num_references;
    u32 sfx_max_references;
    EventReference<SongEffect> **song_event_current_settings;
    EventReference<SongEffect> *song_references;
    u32 song_num_references;
    u32 song_max_references;
};

// The sound groups that a level needs beside its own: those of the players' and the wingmen's craft, and of songs.
struct LevelSounds;
extern "C" void RS_levelSoundsInit(LevelSounds *sounds);

struct LevelSounds {
    SND_GROUPID groups[AUDIO_MAX_LEVEL_EXTRAGROUPS + 1]; // SOUND_NO_ID at the end
    unsigned char num_groups;
    SoundSet *set; // the level's own sounds; 0: none

    LevelSounds() { RS_levelSoundsInit(this); }

    // Adds one, unless it is there already.
    void RS_addGroup(SND_GROUPID group)
    {
        for (u8 i = 0; i < num_groups; i++) {
            if (group == groups[i])
                return;
        }
        groups[num_groups++] = group;
    }

    // The list with its end.
    SND_GROUPID *RS_getGroups()
    {
        groups[num_groups] = SOUND_NO_ID;
        return groups;
    }
};

// ---- The loaded sounds ----

// A piece of speech that is read from the disc while it plays. They come in pairs: left and right.
struct SpeechStream {
    u16 id;
    u16 other; // the id of the other side
    u32 position; // where it begins in the file
    int is_left;
};

// What is needed to play one.
struct SpeechStreamFile {
    const char *path;
    SpeechStream *left;
    SpeechStream *right;
};

// A bank of sounds that MusyX has.
struct LoadedSoundBank {
    void *project;
    void *pool;
    void *sample_directory;
    SpeechStream *streams; // SOUND_NO_ID at the end; 0: none
    u16 bank; // the index into SoundProject::banks
    unsigned char unk_12[0x18 - 0x12];
    SND_GROUPID *groups; // those which are used; SOUND_NO_ID at the end
};

// The banks that are loaded, the newest last: MusyX can only take away the last one.
struct AudioGroupStack {
    LoadedSoundBank banks[MAX_GROUPS];
    unsigned char stack_index; // of the first free one
    SoundProject *project;
    const char *file_name;
};

// ---- The loaded songs ----

struct LoadedSong {
    SND_GROUPID group;
    SND_SONGID song;
    void *arr; // its MIDI data
    int kind; // LOADED_SONG_...
};

enum {
    LOADED_SONG_STATIC = 0, // stays all the time
    LOADED_SONG_LEVEL = 1 // goes when the level is over
};

struct AudioSongData {
    LoadedSong loaded_songs[AUDIO_MAX_SONGS];
    u32 num_loaded_songs;
    AudioSDM *sdm;

    int RS_isLoaded(SND_GROUPID group, SND_SONGID song) const
    {
        for (u32 i = 0; i < num_loaded_songs; i++) {
            if (loaded_songs[i].group == group && loaded_songs[i].song == song)
                return 1;
        }
        return 0;
    }
};

// ---- Listeners ----

// Who hears the sounds: one for each part of a split screen.
struct AudioListener {
    SND_LISTENER listener;
    unsigned char is_jump_signalled; // he will be at another place at once
    unsigned char is_jumping; // he is, so MusyX is told that he has no speed. UNUSED in effect: RS_listenersUpdate never gives him one anyway
};

struct AudioListeners {
    unsigned char num_active;
    AudioListener listeners[2];
};

// ---- Music ----

// The music of the menus.
enum {
    FRONTEND_MUSIC_NONE = 0,
    FRONTEND_MUSIC_TITLE = 1,
    FRONTEND_MUSIC_MISSION_SELECT = 2,
    FRONTEND_MUSIC_MISSION_COMPLETE = 3,
    FRONTEND_MUSIC_MISSION_COMPLETE_COOP = 4,
    FRONTEND_MUSIC_MISSION_FAILED = 5,
    FRONTEND_MUSIC_MISSION_FAILED_COOP = 6,
    FRONTEND_MUSIC_VERSUS_COMPLETE = 7,
    FRONTEND_MUSIC_FADED = 8, // the music that plays fades out; the next change stops it at once
    FRONTEND_MUSIC_LOAD = 9
};

// The reverb of a level.
struct AudioReverb {
    unsigned char unk_0[0xb0]; // UNUSED
    int is_off;
    unsigned char unk_b4[0x118 - 0xb4];
};

// What a reverb sounds like, in the order of SND_AUX_REVERBHI. ReverbSettings in level.h has another order.
struct ReverbEffect {
    float coloration;
    float mix;
    float time;
    float damping;
    float pre_delay;
    float crosstalk;

    ReverbEffect(float coloration, float mix, float time, float damping, float pre_delay, float crosstalk)
    {
        this->coloration = coloration;
        this->mix = mix;
        this->time = time;
        this->damping = damping;
        this->pre_delay = pre_delay;
        this->crosstalk = crosstalk;
    }
};

extern "C" {

extern LevelSounds level_sounds;
extern AudioReverb *audio_reverb; // 0 until RS_audioReverbCreate makes it
extern SND_AUX_REVERBHI audio_reverb_data; // the data of the reverb
extern unsigned char lbl_800A1270; // UNUSED: only cutscenes set it (fn_7F5C76A4), and read it to put it back afterwards
// The reverb of the level that is played: RS_audioReverbStart copies these from the fields of Global_800A0908 with nearly the same names.
extern int level_has_reverb;
extern float level_reverb_coloration;
extern float level_reverb_crosstalk;
extern float level_reverb_mix;
extern float level_reverb_damping;
extern float level_reverb_pre_delay;
extern float level_reverb_time;
extern char event_level_name[128]; // see RS_eventsGetLevelName
extern char event_mission_name[128]; // see RS_eventsGetMissionName
extern AudioGroupStack audio_group_stack;
extern AudioSDM audio_sdm;
extern AudioSongData audio_song_data;
extern AudioListeners audio_listeners;
extern SND_HOOKS sound_memory_hooks;
extern const SND_FVECTOR listener_start_position; // these three are a new listener's: no place and no speed, his heading and up
extern const SND_FVECTOR listener_start_heading;
extern const SND_FVECTOR listener_start_up;
extern const SND_FVECTOR listener_no_velocity; // no speed
extern SoundVolumes sound_volumes;
extern unsigned char only_music_heard; // while it is set, only the music that plays is heard: nobody can change the volumes or the music
extern const char *extra_song_names[1]; // the songs that a level needs beside those of its set; 0 at the end. There are none
extern int generic_sounds_on; // whether effects have sounds, see RS_genericSoundsSetOn
extern u16 generic_sound_count; // how many there are in the next one
extern const void *generic_sound_effects[AUDIO_MAX_PLAYED_EFFECTS]; // the effects whose sounds have been played
extern int frontend_music; // FRONTEND_MUSIC_...: what plays now
extern SND_VOICEID effect_volume_test_voice; // the sound that tries the volume of the effects
extern SND_VOICEID speech_volume_test_voice; // the same for the speech
extern unsigned char is_commentary_on; // whether the developers' commentary plays in this level, see RS_commentaryPrepare
extern unsigned char has_song_started; // whether slot 1 has been told to play a song since the sounds of the level were loaded; if not, RS_audioStartLevel stops the old one
extern unsigned char level_sounds_started; // whether the sounds of the level have been started
extern int audio_start_delay; // for so many updates the sounds of the level still have to wait before they start
extern int speech_language_before_commentary; // the language of the speech before the developers' commentary
extern unsigned char is_single_player_credits; // whether the credits are those of the one-player game; it chooses their music, see RS_creditsSetSinglePlayer
extern const SND_OUTPUTMODE sound_output_modes[2]; // mono and surround: the game has no use for SND_OUTPUTMODE_STEREO
extern const SND_GROUPID no_groups_to_load[1]; // these two: no groups, only the SOUND_NO_ID at the end of a list
extern const SND_GROUPID no_groups_to_free[1];

// Reads a part of a file in the background. size 0: the rest of the file. is_new: takes memory for it at once, with these flags of
// RS_memAlloc, and returns it. Without it, memory is only taken when the part is read, and done gets it. done: may be 0; it is called when the part has been read.
void *RS_dataManRead(const char *file_name, u32 offset, u32 size, int is_new, int memory_flags, void (*done)(void *data, u32 size, void *user), void *user);
// Waits, while the game's picture goes on, until *left and *is_busy are 0 (both pointers may be 0) and, if is_for_files is not 0, until all files are read.
void RS_loadingWait(const int *left, const int *is_busy, int is_for_files);

// The sounds of the craft and of the level
const char *RS_audioGetPlayerCraftName(int player_type); // the name of a craft that a player flies, for his sounds; "": it has none of its own
const char *RS_audioGetWingmanCraftName(int player_type); // the same for a wingman's
void RS_audioLoadLevel(); // loads the sounds of a level
void RS_audioStartLevel(); // the level starts: its sounds may be heard
void RS_audioFreeLevel(); // removes the sounds of the level
void RS_genericSoundsSetOn(int have_sounds); // whether effects have sounds: they have none while a level's effects are set up (RS_hitBoxesRunScripts)
int RS_genericSoundsIsOn(); // returns that
int RS_genericSoundsAdd(const void *effect); // keeps in mind that this effect's sound has been played
int RS_genericSoundsHas(const void *effect); // whether it has been played
void RS_genericSoundsClear(); // forgets all of them
SpeechStreamFile *RS_audioFindSpeech(u16 id); // RS_audioGroupStackFindSpeech for audio_group_stack
void RS_levelSoundsClearGroups(LevelSounds *sounds);
u16 RS_audioGetEventSound(const char *name); // the number of a sound effect; SOUND_NO_ID if there is none

// The volumes
void RS_soundVolumesInit(SoundVolumes *volumes);
void RS_soundVolumesUpdate(SoundVolumes *volumes, float seconds);
void RS_soundVolumesSetSettings(SoundVolumes *volumes, float music, float effects, float speech); // from the sound settings; one below 0 stays as it is
void RS_soundVolumesFade(SoundVolumes *volumes, float music, float effects, float speech, float seconds); // turns the kinds of sounds down or up within that time
void RS_soundVolumesSetDuringSpeech(SoundVolumes *volumes, float music, float effects, float seconds); // how loud these two are while somebody speaks
float RS_soundVolumesGetSpeech(const SoundVolumes *volumes); // how loud speech is
float RS_soundVolumesGetMovies(const SoundVolumes *volumes); // how loud movies are: 0 if the sound is off, else 1
float RS_soundVolumesGetEffects(const SoundVolumes *volumes); // how loud effects are
void RS_audioSetStereo(int is_stereo); // or else mono, see sound_output_modes
SND_SEQID RS_songStart(SND_GROUPID group, SND_SONGID song, SND_PLAYPARA *settings);
void RS_songCrossFade(SND_SEQID *new_song, SND_SEQID old_song, u16 old_time, u16 new_time, u8 volume, SND_GROUPID group, SND_SONGID song);
void RS_audioSetOnlyMusic(int is_only_music);

// The loaded sounds
void RS_audioGroupStackLoadSet(AudioGroupStack *stack, SoundSet *set, SND_GROUPID **groups, u32 list_count);
void RS_audioGroupStackFreeSet(AudioGroupStack *stack, SoundSet *set, SND_GROUPID **groups, u32 list_count);
SpeechStreamFile *RS_audioGroupStackFindSpeech(const AudioGroupStack *stack, u16 id);
void RS_audioGroupStackInit(AudioGroupStack *stack, SoundProject *project, const char *file_name);
void RS_audioGroupStackOnSamplesRead(void *samples, u32 size, void *bank);

// Finds sounds and songs by their names
int RS_audioSdmFindSet(AudioSDM *sdm, const char *name); // the index of a SoundSet; -1: there is none
int RS_audioSdmFindSong(AudioSDM *sdm, const char *name, SND_GROUPID *group, SND_SONGID *song); // finds a song; returns 0 if there is none
int RS_audioSdmFindGroup(AudioSDM *sdm, const char *name, SND_GROUPID *group); // finds a group of sounds; returns 0 if there is none
char *RS_audioSdmGetText(AudioSDM *sdm, u32 name);

// The loaded songs
void RS_audioSongDataLoadSet(AudioSongData *loaded, int set, int kind); // loads the songs of a SoundSet that belong to its groups
void RS_audioSongDataInit(AudioSongData *loaded, AudioSDM *sdm);
int RS_audioSongDataHasSong(const AudioSongData *loaded, SND_GROUPID group, SND_SONGID song);
void RS_audioSongDataFreeSong(AudioSongData *loaded, const SongInfo *song);
void RS_audioSongDataFreeKind(AudioSongData *loaded, int kind);
void RS_audioSongDataLoadSong(AudioSongData *loaded, const SongInfo *song, int kind);
void *RS_audioSongDataGetSong(const AudioSongData *loaded, SND_GROUPID group, SND_SONGID song); // 0 if it isn't loaded

// The reverb
void RS_audioReverbStart(AudioReverb *reverb); // switches it on, if the level has one
void RS_audioReverbCreate(); // makes audio_reverb
AudioReverb *RS_audioReverbInit(AudioReverb *reverb);
void fn_7F5C76A4(int value); // these two: set and return lbl_800A1270
unsigned char fn_7F5C76AC();
void RS_levelReverbStart(); // switches the reverb on
void RS_levelReverbStop(); // and off
void RS_audioReverbStop(AudioReverb *reverb);

// The listeners
SND_LISTENER *RS_listenersGet(int viewport);
int RS_audioEventHasReverb(const char *event_name); // whether the sounds of this event get reverb
void RS_listenersUpdate(); // tells MusyX where the listeners are
SND_LISTENER *RS_listenersFindNearest(const Vec3 *position, float *distance); // the one that is nearest to a place
void RS_listenersInit(); // makes the first one
void RS_signalListenerJump(int viewport); // the camera jumps
void RS_audioOnCameraCut(int viewport); // only calls that

// The update of all sounds, the commentary and the music
void RS_soundEmitterPoolClear();
void RS_audioUpdate(float seconds); // updates all sounds
void RS_audioSetStartDelay(int updates); // the sounds of the level start that many updates later: sets audio_start_delay
// The developers' commentary, which the menu of the special features turns on: PROFILE_COMMENTARY_ON of the saved game, see FrontendCoreImpl::OrthoStateManager::RS_showSpecialFeatures.
void RS_commentaryPrepare(); // if it is on and this level has one, changes the language of the speech to it (audio/voiceDir_com_all)
void RS_commentaryStop();
int RS_commentaryGetOldLanguage(); // the language of the speech that was set before the developers' commentary
void RS_commentaryStart(); // starts it: a piece of speech with the name of the level
void RS_musicStopAll(); // stops the music at once
void RS_musicZoneStop(u16 time); // stops the song of slot 1, see music.h; time: how long it fades out, in milliseconds
int RS_audioFindSong(const char *name, SND_GROUPID *group, SND_SONGID *song); // finds a song by its name

// Other files
void RS_audioInit(int part); // sets the sounds up. 0: all but the loaded ones, 1: those that stay all the time, less than 0: both
u32 RS_programGetVirtualStart(); // the end of the sounds' part of the audio memory; its start: ARGetBaseAddress
int RS_musicStreamsInit(); // makes the streams for music; returns whether that worked
void RS_speechInit(); // gets the speech ready, with the list of the pieces in the language that is set
void RS_speechClearVersions(); // forgets which recordings of the speech are to be used
void RS_vmTouchPriorityPages(); // brings the pages of virtual memory into main memory that should stay there for longer
void RS_audioSdmLoad(AudioSDM *sdm, const char *file_name); // loads the file with all this
void RS_audioSdmChooseLevelEvents(AudioSDM *sdm); // chooses the sounds and songs of all events for this level
void RS_eventsSetLevel(); // sets event_level_name and event_mission_name for the level that is played
void RS_eventsSetLevelName(const char *set_name);
const char *RS_eventsGetMissionName(); // the name of the level and its mission: "<level>:<mission>"; FxEventManager::RS_registerLevelEvents takes the effects of both
const char *RS_eventsGetLevelName(); // the name of the level's SoundSet; "": it has none

}

#endif
