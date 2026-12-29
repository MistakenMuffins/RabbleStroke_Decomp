#include "audio/audio.h"
#include "audio/sound_events.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object_table.h"

// How well a sound fits the level that is played; 0: not at all.
enum {
    SOUND_LEVEL_ALL = 1, // it is for all levels
    SOUND_LEVEL_SET = 2, // for those with this set of sounds
    SOUND_LEVEL_MISSION = 3 // for this mission
};

enum { EVENT_MAX_EFFECTS = 8 }; // how many of an event can fit equally well; nothing checks it

// Makes a pointer out of a distance from base.
template <class T>
inline T *RS_relocate(T *distance, const void *base)
{
    return (T *)((u32)distance + (u32)base);
}

// Loads the file that says what the events play, if it is there. What stands in it as a distance from its start becomes a pointer; the names of the events are counted
// from the start of its texts. Then it takes memory for what RS_audioSdmChooseLevelEvents chooses.
void RS_audioSdmLoad(AudioSDM *sdm, const char *file_name)
{
    u32 i;
    u32 j;

    sdm->file_name = file_name;
    if (RS_gsysProbeResource(file_name, 0) == 1) {
        u32 *start = (u32 *)RS_dataManRead(file_name, 0, sizeof(u32), 1, 0, 0, 0);

        RS_loadingWait(0, 0, 1);

        i = *start; // the size of the file
        RS_memFree(start);
        sdm->project = (SoundProject *)RS_dataManRead(file_name, 0, i, 1, 0, 0, 0);
        RS_loadingWait(0, 0, 1);

        sdm->project->texts = RS_relocate(sdm->project->texts, sdm->project);
        if (sdm->project->banks) {
            sdm->project->banks = RS_relocate(sdm->project->banks, sdm->project);

            SoundBankList *banks = sdm->project->banks;

            for (i = 0; i < banks->count; i++) {
                banks->items[i] = RS_relocate(banks->items[i], sdm->project);

                SoundBankInfo *bank = banks->items[i];

                if (bank->songs)
                    bank->songs = RS_relocate(bank->songs, sdm->project);
                if (bank->groups)
                    bank->groups = RS_relocate(bank->groups, sdm->project);
            }
        }
        if (sdm->project->sets) {
            sdm->project->sets = RS_relocate(sdm->project->sets, sdm->project);

            SoundSetList *sets = sdm->project->sets;

            for (i = 0; i < sets->count; i++) {
                sets->items[i] = RS_relocate(sets->items[i], sdm->project);

                SoundSet *set = sets->items[i];

                if (set->banks)
                    set->banks = RS_relocate(set->banks, sdm->project);
                if (set->groups)
                    set->groups = RS_relocate(set->groups, sdm->project);
            }
        }
        sdm->project->songs = RS_relocate(sdm->project->songs, sdm->project);
        sdm->project->groups = RS_relocate(sdm->project->groups, sdm->project);

        sdm->sfx_max_references = 0;
        sdm->project->sound_events = RS_relocate(sdm->project->sound_events, sdm->project);

        NamedEventEffects<SoundEffect> *sound_events = sdm->project->sound_events->items;

        for (i = 0; i < sdm->project->sound_events->count; i++) {
            sound_events[i].event_name = RS_relocate(sound_events[i].event_name, sdm->project->texts);
            sound_events[i].effects = RS_relocate(sound_events[i].effects, sdm->project);
            for (j = 0; j < sound_events[i].effects->count; j++)
                sound_events[i].effects->items[j].levels = RS_relocate(sound_events[i].effects->items[j].levels, sdm->project);
            sdm->sfx_max_references += sound_events[i].effects->count;
        }

        u32 sound_event_count = sdm->project->sound_events->count;

        sdm->sfx_event_current_settings =
            sound_event_count ? (EventReference<SoundEffect> **)RS_memAlloc(sound_event_count * sizeof(EventReference<SoundEffect> *), 1) : 0;

        u32 sound_count = sdm->sfx_max_references;

        sdm->sfx_references = sound_count ? new EventReference<SoundEffect>[sound_count] : 0;

        sdm->song_max_references = 0;
        sdm->project->song_events = RS_relocate(sdm->project->song_events, sdm->project);

        NamedEventEffects<SongEffect> *song_events = sdm->project->song_events->items;

        for (i = 0; i < sdm->project->song_events->count; i++) {
            song_events[i].event_name = RS_relocate(song_events[i].event_name, sdm->project->texts);
            song_events[i].effects = RS_relocate(song_events[i].effects, sdm->project);
            for (j = 0; j < song_events[i].effects->count; j++)
                song_events[i].effects->items[j].levels = RS_relocate(song_events[i].effects->items[j].levels, sdm->project);
            sdm->song_max_references += song_events[i].effects->count;
        }

        u32 song_event_count = sdm->project->song_events->count;

        sdm->song_event_current_settings =
            song_event_count ? (EventReference<SongEffect> **)RS_memAlloc(song_event_count * sizeof(EventReference<SongEffect> *), 1) : 0;

        u32 song_count = sdm->song_max_references;

        sdm->song_references = song_count ? new EventReference<SongEffect>[song_count] : 0;
    }
}

// Puts an effect in front of the others of its event.
template <class EFFECT>
inline void RS_addReference(EventReference<EFFECT> *&references, u32 &num_references, EventReference<EFFECT> *&first, EFFECT *effect)
{
    references[num_references].next = first;
    references[num_references].effect = effect;
    first = &references[num_references++];
}

// From now on an event has these sounds or songs.
template <class EFFECT>
inline void RS_addSoundEvent(EventReference<EFFECT> *first, const char *event_name)
{
    SoundEvent event(first);

    RS_soundEventTableAdd(sound_event_table, event_name, &event);
}

// How well a list of names fits the level: 0 or a SOUND_LEVEL_...
inline u32 RS_getSoundLevel(const AudioSDM *sdm, const SoundLevelNames *levels, const char *set, const char *mission)
{
    u32 match = 0;

    for (u32 k = 0; k < levels->count; k++) {
        const char *name = sdm->project->RS_getText(levels->names[k]);

        if (!RS_stringCompareNoCase(name, mission)) {
            match = SOUND_LEVEL_MISSION;
            break;
        }
        if (match <= SOUND_LEVEL_ALL && !RS_stringCompareNoCase(name, set))
            match = SOUND_LEVEL_SET;
        if (match == 0 && (!RS_stringCompareNoCase(name, "<default>") || !RS_stringCompareNoCase(name, "all")))
            match = SOUND_LEVEL_ALL;
    }
    return match;
}

// Chooses what the events play in this level. A sound can be for all levels, for those with a certain set of sounds, or for one mission. Of an event's
// sounds only those are taken that fit best; the same goes for its songs.
void RS_audioSdmChooseLevelEvents(AudioSDM *sdm)
{
    u32 i;
    u32 j;
    const char *set = RS_eventsGetLevelName();
    const char *mission = RS_eventsGetMissionName();

    RS_soundEventTableClear(sound_event_table);

    sdm->sfx_num_references = 0;
    for (i = 0; i < sdm->project->sound_events->count; i++) {
        EventEffects<SoundEffect> *effects = sdm->project->sound_events->items[i].effects;
        SoundEffect *chosen[SOUND_LEVEL_MISSION][EVENT_MAX_EFFECTS];
        u32 counts[SOUND_LEVEL_MISSION];

        for (j = 0; j < SOUND_LEVEL_MISSION; j++)
            counts[j] = 0;

        u32 best = 0;

        for (j = 0; j < effects->count; j++) {
            u32 match = RS_getSoundLevel(sdm, effects->items[j].levels, set, mission);

            if (match != 0) {
                chosen[match - 1][counts[match - 1]++] = &effects->items[j];
                if (match > best)
                    best = match;
            }
        }

        sdm->sfx_event_current_settings[i] = 0;
        if (best != 0) {
            for (j = 0; j < counts[best - 1]; j++) {
                RS_addReference(sdm->sfx_references, sdm->sfx_num_references, sdm->sfx_event_current_settings[i], chosen[best - 1][j]);
            }
        }
    }
    for (i = 0; i < sdm->project->sound_events->count; i++) {
        if (sdm->sfx_event_current_settings[i]) {
            RS_addSoundEvent(sdm->sfx_event_current_settings[i], sdm->project->sound_events->items[i].event_name);
        }
    }

    sdm->song_num_references = 0;
    for (i = 0; i < sdm->project->song_events->count; i++) {
        EventEffects<SongEffect> *effects = sdm->project->song_events->items[i].effects;
        SongEffect *chosen[SOUND_LEVEL_MISSION][EVENT_MAX_EFFECTS];
        u32 counts[SOUND_LEVEL_MISSION];

        for (j = 0; j < SOUND_LEVEL_MISSION; j++)
            counts[j] = 0;

        u32 best = 0;

        for (j = 0; j < effects->count; j++) {
            u32 match = RS_getSoundLevel(sdm, effects->items[j].levels, set, mission);

            if (match != 0) {
                chosen[match - 1][counts[match - 1]++] = &effects->items[j];
                if (match > best)
                    best = match;
            }
        }

        sdm->song_event_current_settings[i] = 0;
        if (best != 0) {
            for (j = 0; j < counts[best - 1]; j++) {
                RS_addReference(sdm->song_references, sdm->song_num_references, sdm->song_event_current_settings[i], chosen[best - 1][j]);
            }
        }
    }
    for (i = 0; i < sdm->project->song_events->count; i++) {
        if (sdm->song_event_current_settings[i]) {
            RS_addSoundEvent(sdm->song_event_current_settings[i], sdm->project->song_events->items[i].event_name);
        }
    }
}

// Finds a set of sounds by its name, without a difference between small and capital letters. Returns its index, or -1 if there is none.
int RS_audioSdmFindSet(AudioSDM *sdm, const char *name)
{
    for (u32 i = 0; i < sdm->project->sets->count; i++) {
        if (!RS_stringCompareNoCase(RS_audioSdmGetText(sdm, sdm->project->sets->items[i]->name), name))
            return i;
    }
    return -1;
}

// Finds a song by its name and gives the two numbers that MusyX knows it by. Returns whether there is one.
int RS_audioSdmFindSong(AudioSDM *sdm, const char *name, SND_GROUPID *group, SND_SONGID *song)
{
    for (u32 i = 0; i < sdm->project->songs->count; i++) {
        if (!RS_stringCompareNoCase(RS_audioSdmGetText(sdm, sdm->project->songs->items[i].name), name)) {
            *group = sdm->project->songs->items[i].group;
            *song = sdm->project->songs->items[i].song;
            return 1;
        }
    }
    return 0;
}

// Finds a group of sounds by its name and gives its number. Returns whether there is one.
int RS_audioSdmFindGroup(AudioSDM *sdm, const char *name, SND_GROUPID *group)
{
    for (u32 i = 0; i < sdm->project->groups->count; i++) {
        if (!RS_stringCompareNoCase(RS_audioSdmGetText(sdm, sdm->project->groups->items[i].name), name)) {
            *group = sdm->project->groups->items[i].group;
            return 1;
        }
    }
    return 0;
}

// Returns a name of the file with the sounds; name: its distance from the first one.
char *RS_audioSdmGetText(AudioSDM *sdm, u32 name)
{
    return &sdm->project->texts[name];
}
