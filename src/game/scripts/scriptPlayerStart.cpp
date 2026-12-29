#include "hud/pause.h"
#include "level_data/level_data.h"
#include "player/player.h"
#include "scripts/script.h"

struct ShowMovieCommand {
    unsigned char type;
    unsigned char size;
    u16 name; // where its text is: see RS_getScriptText
    unsigned char number; // which of the L3DmovieScripts has its scripts
};

struct PlayerLineCommand {
    unsigned char type;
    unsigned char size;
    u16 start; // the handle of its level data
};

struct OnePlayerLineCommand {
    unsigned char type;
    unsigned char size;
    u16 start; // the handle of its level data
    unsigned char player;
};

// Script command: shows a movie, with the scripts that the level has for its start and its end.
int RS_scriptPlayMovieWithScripts(const ShowMovieCommand *command)
{
    const char *name = RS_getScriptText(command, command->name);
    unsigned int handle = RS_l3dFindByClass(L3D_CLASS_MOVIE_SCRIPTS, 0);
    L3DmovieScripts *scripts = (L3DmovieScripts *)RS_l3dFromHandle(handle);
    void *start_script;
    void *end_script;
    if (scripts) {
        const L3DmovieScripts::Movie *movies = scripts->movies;
        start_script = scripts->RS_getScript(movies[command->number].start_script);
        end_script = scripts->RS_getScript(movies[command->number].end_script);
    } else {
        end_script = 0;
        start_script = 0;
    }
    RS_pauseShowMovie(name, start_script, end_script);
    return 0;
}

// Script command: sets the place where the player who flew into the area starts, or where all start.
int RS_scriptSetAlignTarget(const PlayerLineCommand *command, L3Dobject *area, L3Dobject *sender)
{
    int player = RS_getAreaPlayer(area, sender);
    L3Dobject *start = RS_l3dFromHandle(command->start);
    if (player >= 0)
        player_manager->RS_setPlayerStart(player, start);
    else {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++)
            player_manager->RS_setPlayerStart(i, start);
    }
    return 0;
}

// Script command: sets the place where a player starts.
int RS_scriptSetPlayerAlignTarget(const OnePlayerLineCommand *command)
{
    L3Dobject *start = RS_l3dFromHandle(command->start);
    player_manager->RS_setPlayerStart(command->player, start);
    return 0;
}
