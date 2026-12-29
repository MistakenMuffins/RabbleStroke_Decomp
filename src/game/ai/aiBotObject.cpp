#include "characters/character.h"
#include "scripts/script.h"

extern "C" {

// Starts BOT_COMMAND_FACE_OBJECT: the bot will stand and turn to an object. If it is a character it plays an animation first.
int RS_botStartFaceObject(AIbot *bot)
{
    RS_botChangeState(bot, BOT_FACE_OBJECT);
    if (!bot->commands[bot->command].face.object_id || !RS_scriptResolveId(&bot->state_data.object, 1, bot->commands[bot->command].face.object_id, 0))
        bot->state_data.object = -1;
    AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
    if (move)
        RS_characterMovePlayAnimation(move, bot->move->RS_getCharacter()->RS_getFaceObjectAnimation(), 1.0f);
    return 1;
}

// Gives a bot a BOT_COMMAND_FACE_OBJECT. place and is_once: see RS_addBotCommand.
void RS_botAddFaceObjectCommand(AIbot *bot, int place, int is_once, int object_id, int unk_2)
{
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_FACE_OBJECT);
    bot->commands[index].face.object_id = object_id;
    bot->commands[index].face.unk_2 = unk_2;
}

// What a bot does in BOT_FACE_OBJECT: it stands and turns to the object, if that still exists.
int RS_botUpdateFaceObject(AIbot *bot, Transform *transform)
{
    R3Object *object = RS_handleToObject(bot->state_data.object);
    if (object) {
        RS_botWalkTo(bot, transform, &object->transform.position, 0.0f, -1.0f, 0);
        RS_transformSetLevel(transform);
    } else
        RS_botWalk(bot, transform, 0.0f, 0);
    return 1;
}

}
