#include "audio/audio.h"
#include "audio/music.h"
#include "cutscene/cutscene.h"
#include "menus/frontend.h"
#include "models/model.h"
#include "movie/video.h"

// Finds the data of all songs of the music hall: their names begin with "sng" in the file with the sounds. Returns 0 if one is missing.
int AudioGallery::RS_init(int new_unk_c5a)
{
    for (u16 i = 0; i < SONG_COUNT; i++) {
        char name[56];

        RS_gsysStrcpy(name, "sng");
        RS_gsysStrcat(name, gallery_songs[i].song);
        if (!RS_audioSdmFindSong(&audio_sdm, name, &songs[i].info.group, &songs[i].info.song)) {
            RS_debugPrint("\x1b[31mError: unable to translate song name: %s\n\x1b[30m", name);
            return 0;
        }
        for (u32 j = 0; j < audio_sdm.project->sets->count; j++) {
            SoundSet *set = audio_sdm.project->sets->items[j];

            for (u32 k = 0; set->banks[k] != SOUND_NO_ID; k++) {
                SoundBankInfo *bank = audio_sdm.project->banks->items[set->banks[k]];
                SongInfo *bank_songs = bank->songs;

                for (u32 l = 0; l < bank->song_count; l++) {
                    if (bank_songs[l].group == songs[i].info.group && bank_songs[l].song == songs[i].info.song) {
                        songs[i].info.data.offset = bank_songs[l].data.offset;
                        songs[i].info.data.size = bank_songs[l].data.size;
                        songs[i].set = j;
                    }
                }
            }
        }
        songs[i].unk_10 = 0;
    }
    song = SOUND_NO_ID;
    unk_c5a = new_unk_c5a;
    state = GALLERY_IDLE;
    return 1;
}

// Returns how many songs the music hall has.
int AudioGallery::RS_getSongCount()
{
    return SONG_COUNT;
}

// Copies the name of a song in the music hall. Returns 0 if there is no such song.
int AudioGallery::RS_getSongName(unsigned short song, char *name)
{
    int found;

    if (song < SONG_COUNT) {
        RS_gsysStrcpy(name, gallery_songs[song].name);
        found = 1;
    } else {
        found = 0;
    }
    return found;
}

// Returns what the music hall does now.
unsigned char AudioGallery::RS_getState()
{
    return state;
}

// Loads a song of the music hall and its sounds. Returns 0 if there is no such song, or if the last one has not been removed yet.
int AudioGallery::RS_loadSong(unsigned short new_song)
{
    if (state != GALLERY_IDLE || new_song >= SONG_COUNT || !level_sounds.set)
        return 0;

    song = new_song;
    state = GALLERY_LOADED;
    RS_debugPrint("AudioGallery: loadSong\n");
    RS_audioSongDataLoadSong(&audio_song_data, &songs[new_song].info, LOADED_SONG_LEVEL);

    SND_GROUPID groups[2] = {songs[new_song].info.group, SOUND_NO_ID};
    SND_GROUPID *lists[1] = {groups};

    RS_audioGroupStackLoadSet(&audio_group_stack, audio_sdm.project->sets->items[songs[new_song].set], lists, 1);
    return 1;
}

// Starts the song of the music hall that is loaded, in slot 1 of the music. Returns 0 if there is none.
int AudioGallery::RS_musicZonePlay()
{
    int result;

    if (state == GALLERY_LOADED) {
        RS_debugPrint("AudioGallery: musicZonePlay\n");

        RS_musicZonePlaySong(songs[song].info.group, songs[song].info.song, (gallery_songs + song)->volume, 300, 0.0f);
        state = GALLERY_PLAYS;
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

// Removes the song that the music hall has played, and its sounds. Returns 0 if RS_stop has not been called before.
int AudioGallery::RS_unload()
{
    int result;

    if (state == GALLERY_STOPS) {
        RS_audioSongDataFreeSong(&audio_song_data, &songs[song].info);

        SND_GROUPID groups[2] = {songs[song].info.group, SOUND_NO_ID};
        SND_GROUPID *list = groups;

        RS_audioGroupStackFreeSet(&audio_group_stack, audio_sdm.project->sets->items[songs[song].set], &list, 1);
        song = SOUND_NO_ID;
        state = GALLERY_IDLE;
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

// Fades out the song that plays in the music hall. Returns 0 if there is none.
int AudioGallery::RS_stop()
{
    int result;

    if (state == GALLERY_PLAYS) {
        state = GALLERY_STOPS;
        RS_musicZoneStop(1900);
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

// Does nothing. The page of the music hall calls it when the player leaves it.
int AudioGallery::fn_7F5CD300()
{
    return 1;
}
