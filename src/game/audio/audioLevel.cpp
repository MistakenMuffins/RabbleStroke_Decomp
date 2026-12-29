#include "audio/events.h"
#include "levels/level.h"
#include "models/model.h"

// Starts the event "sublevelaudio", which has the sounds that a whole part of the level needs. The menus have none.
void GAMElevel::RS_startSublevelAudio()
{
    if (RS_stringCompareNoCase(current_level->folder, "frontend"))
        RS_eventTurnOn("sublevelaudio");
}

// Stops the event "sublevelaudio" again.
void GAMElevel::RS_stopSublevelAudio()
{
    if (RS_stringCompareNoCase(current_level->folder, "frontend"))
        RS_eventTurnOff("sublevelaudio");
}

// The sounds of the level start (RS_audioUpdate). Does nothing, and no level has one of its own.
void GAMElevel::game_unk_30()
{
}

// The sounds of the level end (RS_audioEndLevel). Does nothing, and no level has one of its own.
void GAMElevel::game_unk_38()
{
}

// A level has no sounds in the background, unless it has a function of its own for them.
void GAMElevel::RS_startAmbience()
{
}

// Stops the sounds in the background: there are none, unless the level has a function of its own.
void GAMElevel::RS_stopAmbience()
{
}

// UNUSED: nothing calls it. Does nothing, and no level has one of its own.
void GAMElevel::game_unk_50()
{
}
