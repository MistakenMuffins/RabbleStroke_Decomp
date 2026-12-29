#include "audio/audio.h"
#include "objects/object_table.h"

// Loads the songs of a set: those of its banks that belong to one of its groups and aren't loaded yet.
void RS_audioSongDataLoadSet(AudioSongData *loaded, int set, int kind)
{
    SoundSet *sounds = loaded->sdm->project->sets->items[set];

    for (u32 i = 0; sounds->banks[i] != SOUND_NO_ID; i++) {
        SoundBankInfo *info = loaded->sdm->project->banks->items[sounds->banks[i]];
        SongInfo *songs = info->songs;
        if (info->song_count) {
            for (u32 j = 0; sounds->groups[j] != SOUND_NO_ID; j++) {
                for (u32 k = 0; k < info->song_count; k++) {
                    if (songs[k].group == sounds->groups[j] && !loaded->RS_isLoaded(songs[k].group, songs[k].song)) {
                        loaded->loaded_songs[loaded->num_loaded_songs].group = songs[k].group;
                        loaded->loaded_songs[loaded->num_loaded_songs].song = songs[k].song;
                        loaded->loaded_songs[loaded->num_loaded_songs].kind = kind;
                        loaded->loaded_songs[loaded->num_loaded_songs].arr =
                            RS_dataManRead(loaded->sdm->file_name, songs[k].data.offset, songs[k].data.size, 1, 1, 0, 0);
                        loaded->num_loaded_songs++;
                    }
                }
            }
        }
    }
}

// Empties the list of songs and tells it where they come from.
void RS_audioSongDataInit(AudioSongData *loaded, AudioSDM *sdm)
{
    loaded->sdm = sdm;
    loaded->num_loaded_songs = 0;
}

// Returns whether a song is loaded.
int RS_audioSongDataHasSong(const AudioSongData *loaded, SND_GROUPID group, SND_SONGID song)
{
    return loaded->RS_isLoaded(group, song);
}

// Removes a song and closes the gap in the list.
void RS_audioSongDataFreeSong(AudioSongData *loaded, const SongInfo *song)
{
    for (u32 i = 0; i < loaded->num_loaded_songs; i++) {
        if (loaded->loaded_songs[i].group == song->group && loaded->loaded_songs[i].song == song->song) {
            RS_memFree(loaded->loaded_songs[i].arr);
            for (u32 j = i + 1; j < loaded->num_loaded_songs; j++)
                loaded->loaded_songs[j - 1] = loaded->loaded_songs[j];
            loaded->num_loaded_songs--;
            break;
        }
    }
}

// Removes all songs of one kind (LOADED_SONG_...) and closes the gaps in the list.
void RS_audioSongDataFreeKind(AudioSongData *loaded, int kind)
{
    u32 i = 0;

    while (i < loaded->num_loaded_songs) {
        if (loaded->loaded_songs[i].kind == kind) {
            RS_memFree(loaded->loaded_songs[i].arr);
            for (u32 j = i + 1; j < loaded->num_loaded_songs; j++)
                loaded->loaded_songs[j - 1] = loaded->loaded_songs[j];
            loaded->num_loaded_songs--;
        } else {
            i++;
        }
    }
}

// Loads a song and puts it at the end of the list, without a look at whether it is there already.
void RS_audioSongDataLoadSong(AudioSongData *loaded, const SongInfo *song, int kind)
{
    loaded->loaded_songs[loaded->num_loaded_songs].group = song->group;
    loaded->loaded_songs[loaded->num_loaded_songs].song = song->song;
    loaded->loaded_songs[loaded->num_loaded_songs].kind = kind;
    loaded->loaded_songs[loaded->num_loaded_songs].arr = RS_dataManRead(loaded->sdm->file_name, song->data.offset, song->data.size, 1, 1, 0, 0);
    loaded->num_loaded_songs++;
}

// Returns the MIDI data of a song, or 0 if it isn't loaded.
void *RS_audioSongDataGetSong(const AudioSongData *loaded, SND_GROUPID group, SND_SONGID song)
{
    for (u32 i = 0; i < loaded->num_loaded_songs; i++) {
        if (loaded->loaded_songs[i].group == group && loaded->loaded_songs[i].song == song)
            return loaded->loaded_songs[i].arr;
    }
    return 0;
}
