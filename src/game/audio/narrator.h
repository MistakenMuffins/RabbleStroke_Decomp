#ifndef NARRATOR_H
#define NARRATOR_H

// Speech that is read from the disc while it plays.

#include "sound_library.h"

// Each speaker has a number, so that one of them can be stopped or muted. 0: the narrator of the missions, and most
// characters; 1: the character that the player is; 3: the speech of cutscenes.
// 4: the hangar uses it for the sounds called NAR...; 5: the voices of the command crosses; 6: the developers' commentary.
enum { SPEECH_NARRATOR = 4, SPEECH_COMMANDS = 5, SPEECH_COMMENTARY = 6 };

extern "C" {

int RS_speechQueueHasSpeaker(int speaker); // whether something of the speaker waits to be played
int RS_speechIsSpeakerPlaying(int speaker); // whether the speaker speaks now
void RS_speechQueueClear(); // forgets what waits
void RS_speechStop(); // stops what plays
void RS_speechEnd(); // ends all speech: what plays, what waits and the captions
void RS_speechQueueRemoveSpeaker(int speaker); // forgets what waits of one speaker
void RS_speechStopSpeaker(int speaker); // stops what one speaker says
void RS_speechSetVersion(const char *name, int version); // which recording is used of the pieces of speech whose names begin with this one
void RS_speechSetMuted(const int *speakers, int count); // these speakers must be silent; 0: nobody
// Plays it after what waits already; returns whether it will. pan: up to 127, SND_PAN_CENTER is the middle. unused: always 255. delay: the pause after it.
int RS_speechQueueAdd(const char *name, int pan, int speaker, int unused, float delay);
void RS_speechUpdate(float seconds); // once in a frame

}

// The narrator says something.
inline void RS_startSpeech(const char *speech, float delay)
{
    RS_speechQueueAdd(speech, SND_PAN_CENTER, 0, 255, delay);
}

#endif
