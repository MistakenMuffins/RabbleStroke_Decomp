#include "audio/audio.h"
#include "stdlib.h"
#include "system/memory_heap.h"

// Loads the sounds of a set. Of each bank only those sound groups are used which are in one of the lists; a bank without any isn't loaded.
//
// groups: list_count lists, 0: only the set's own one.
void RS_audioGroupStackLoadSet(AudioGroupStack *stack, SoundSet *set, SND_GROUPID **groups, u32 list_count)
{
    if (!groups)
        groups = &set->groups;

    for (u32 i = 0; set->banks[i] != SOUND_NO_ID; i++) {
        SoundBankInfo *info = stack->project->banks->items[set->banks[i]];
        u32 count = 0;
        u32 list, j, k;

        for (list = 0; list < list_count; list++) {
            for (j = 0; groups[list][j] != SOUND_NO_ID; j++) {
                for (k = 0; info->groups[k] != SOUND_NO_ID; k++) {
                    if (info->groups[k] == groups[list][j]) {
                        count++;
                        break;
                    }
                }
            }
        }

        if (count) {
            // the same search again, now that it is known how many there are
            SND_GROUPID *used = (SND_GROUPID *)RS_memAlloc((count + 1) * sizeof(SND_GROUPID), MEMORY_FLAG_UNUSED_1);
            count = 0;
            for (list = 0; list < list_count; list++) {
                for (j = 0; groups[list][j] != SOUND_NO_ID; j++) {
                    for (k = 0; info->groups[k] != SOUND_NO_ID; k++) {
                        if (info->groups[k] == groups[list][j]) {
                            used[count++] = groups[list][j];
                            break;
                        }
                    }
                }
            }
            used[count] = SOUND_NO_ID;

            stack->banks[stack->stack_index].groups = used;
            stack->banks[stack->stack_index].bank = set->banks[i];
            stack->banks[stack->stack_index].project = RS_dataManRead(stack->file_name, info->project.offset, info->project.size, 1, MEMORY_FLAG_UNUSED_1, 0, 0);
            stack->banks[stack->stack_index].pool = RS_dataManRead(stack->file_name, info->pool.offset, info->pool.size, 1, MEMORY_FLAG_UNUSED_1, 0, 0);
            if (info->streams.size)
                stack->banks[stack->stack_index].streams =
                    (SpeechStream *)RS_dataManRead(stack->file_name, info->streams.offset, info->streams.size, 1, MEMORY_FLAG_UNUSED_1, 0, 0);
            else
                stack->banks[stack->stack_index].streams = 0;
            stack->banks[stack->stack_index].sample_directory =
                RS_dataManRead(stack->file_name, info->sample_directory.offset, info->sample_directory.size, 1, MEMORY_FLAG_UNUSED_1, 0, 0);
            // the samples are only needed until MusyX has copied them, see RS_audioGroupStackOnSamplesRead
            RS_dataManRead(stack->file_name, info->samples.offset, info->samples.size, 0, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4,
                           RS_audioGroupStackOnSamplesRead, &stack->banks[stack->stack_index]);
            stack->stack_index++;
        }
    }
}

// Removes the sounds of a set again, in the opposite order: the last set that was loaded has to go first. The lists have to be the same as for loading.
void RS_audioGroupStackFreeSet(AudioGroupStack *stack, SoundSet *set, SND_GROUPID **groups, u32 list_count)
{
    if (!groups)
        groups = &set->groups;

    if (set->banks[0] == SOUND_NO_ID)
        return;
    int i = 0;
    while (set->banks[i] != SOUND_NO_ID)
        i++;
    for (i--; i >= 0; i--) {
        SoundBankInfo *info = stack->project->banks->items[set->banks[i]];
        int is_loaded = 0;

        for (int list = list_count - 1; list >= 0; list--) {
            if (groups[list][0] == SOUND_NO_ID)
                continue;
            int j = 0;
            while (groups[list][j] != SOUND_NO_ID)
                j++;
            for (j--; j >= 0; j--) {
                for (u32 k = 0; info->groups[k] != SOUND_NO_ID; k++) {
                    if (info->groups[k] == groups[list][j]) {
                        sndPopGroup();
                        is_loaded = 1;
                        break;
                    }
                }
            }
        }

        if (is_loaded) {
            stack->stack_index--;
            if (stack->banks[stack->stack_index].streams)
                RS_memFree(stack->banks[stack->stack_index].streams);
            RS_memFree(stack->banks[stack->stack_index].sample_directory);
            RS_memFree(stack->banks[stack->stack_index].pool);
            RS_memFree(stack->banks[stack->stack_index].project);
            RS_memFree(stack->banks[stack->stack_index].groups);
        }
    }
}

// Finds a piece of speech in the banks that are loaded, the newest first, and the other side of it if it is in stereo. Returns 0 if there is none.
SpeechStreamFile *RS_audioGroupStackFindSpeech(const AudioGroupStack *stack, u16 id)
{
    static SpeechStreamFile file;
    static char path[128];

    for (int i = stack->stack_index - 1; i >= 0; i--) {
        if (!stack->banks[i].streams)
            continue;
        for (SpeechStream *stream = stack->banks[i].streams; stream->id != SOUND_NO_ID; stream++) {
            if (stream->id != id)
                continue;
            if (!stream->is_left) {
                file.right = stream;
                for (stream = stack->banks[i].streams; stream->id != SOUND_NO_ID; stream++) {
                    if (stream->id == file.right->other) {
                        file.left = stream;
                        break;
                    }
                }
            } else {
                file.left = stream;
                for (stream = stack->banks[i].streams; stream->id != SOUND_NO_ID; stream++) {
                    if (stream->id == file.left->other) {
                        file.right = stream;
                        break;
                    }
                }
            }
            sprintf(path, "/Rogue3/dg%05d.vsp", stack->banks[i].bank);
            file.path = path;
            return &file;
        }
    }
    return 0;
}

// Empties the stack and tells it where its sounds come from.
void RS_audioGroupStackInit(AudioGroupStack *stack, SoundProject *project, const char *file_name)
{
    stack->stack_index = 0;
    stack->file_name = file_name;
    stack->project = project;
}

// The samples of a bank have been read: gives its groups to MusyX, which copies the samples into the sound memory. The buffer isn't needed after that.
void RS_audioGroupStackOnSamplesRead(void *samples, u32, void *user)
{
    LoadedSoundBank *bank = (LoadedSoundBank *)user;

    for (int i = 0; bank->groups[i] != SOUND_NO_ID; i++)
        sndPushGroup(bank->project, bank->groups[i], samples, bank->sample_directory, bank->pool);
    RS_memFree(samples);
}
