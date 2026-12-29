#include "audio/events.h"
#include "audio/level_audio.h"
#include "cutscene/cutscene.h"

// Starts the scene -2 or -3 with these values.
static inline void RS_playFrom(const CSStart &start, int scene)
{
    RS_getGame()->start = start;
    RS_csServicesPlayNow(&current_game->cutscenes, scene);
}

// Goes on with a list of cutscenes, until it has to wait for something.
//
// is_start: the level has not begun yet, so a part that is over only says which one comes next.
void RS_csSequenceUpdate(CSSequence *sequence, int is_start, float seconds)
{
    if (!sequence->current)
        return;
    if (sequence->wait == 0.0f) {
        int has_started = 0;
        int stops = 0;

        for (;;) {
            switch (sequence->current->type) {
            case CS_STEP_PLAY:
                has_started = 1;
                RS_csServicesPlayNow(&current_game->cutscenes, sequence->current->number);
                break;
            case CS_STEP_PLAY_AT_PLACE: {
                CSStart start;

                start.data = sequence->current->data;
                start.position.u.values[0] = sequence->current->position.u.values[0];
                start.position.u.values[1] = sequence->current->position.u.values[1];
                start.position.u.values[2] = sequence->current->position.u.values[2];
                RS_playFrom(start, -2);
                has_started = 1;
                break;
            }
            case CS_STEP_PLAY_WITH_DATA: {
                CSStart start;

                start.data = sequence->current->data;
                RS_playFrom(start, -3);
                has_started = 1;
                break;
            }
            case CS_STEP_WAIT_FOR_CUTSCENE:
                if ((has_started || RS_csServicesIsPlaying(&current_game->cutscenes)) && !RS_csServicesIsFinished(&current_game->cutscenes))
                    stops = 1;
                break;
            case CS_STEP_WAIT:
                sequence->wait = sequence->current->seconds;
                sequence->current++;
                stops = 1;
                break;
            case CS_STEP_END_PART: {
                GAMElevel *level = dynamic_cast<GAMElevel *>(RS_getGame());

                if (!is_start)
                    RS_levelGoToPart(level, sequence->current->number, 1);
                else
                    RS_levelSetNextPart(level, sequence->current->number);
                if (!is_start) {
                    sequence->current++;
                    stops = 1;
                }
                break;
            }
            case CS_STEP_JUMP:
                sequence->current = sequence->current->target - 1;
                break;
            case CS_STEP_END:
                sequence->current = 0;
                stops = 1;
                break;
            // BUG: the text of the message is not the name of the event but the code that gives the name.
            case CS_STEP_START_EVENT:
                RS_eventTurnOn("(const char *)pc->data");
                break;
            case CS_STEP_STOP_EVENT:
                RS_eventTurnOff("(const char *)pc->data");
                break;
            }
            if (stops)
                return;
            sequence->current++;
        }
    } else {
        sequence->wait -= seconds;
        if (sequence->wait < 0.0f)
            sequence->wait = 0.0f;
    }
}

// Starts a list of cutscenes.
void RS_csSequenceStart(CSSequence *sequence, const CSSequenceStep *steps)
{
    sequence->current = steps;
    sequence->wait = 0.0f;
    RS_csSequenceUpdate(sequence, 1, 0.0f);
}
