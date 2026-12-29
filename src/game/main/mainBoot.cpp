// The start of the program, before the game itself.

#include "number_formats.h"
#include "sound_hardware.h"
#include "main/program_settings.h"
#include "system/console_reset.h"
#include "system/memory_heap.h"
#include "system/program_start.h"
#include "system/thread.h"

// Where the program starts: sets up the console's parts and the game's threads, then runs the game, which is in virtual memory.
int main()
{
    GameThreadSettings game;

    fn_80027D34();
    fn_8002C134();
    fn_8002E4B0();
    fn_7F200E74();
    RS_consoleResetInit();
    ARQInit();
    fn_800321D0(0);
    LCEnable();
    PPCDisableSpeculation();
    RS_gsysInitThreads();
    RS_padInit();

    RS_programGetSetting(SETTING_GAME, &game, sizeof(game));
    game.start();

    for (;;)
        ;
}

extern "C" {

// Sets up the conversion of small numbers to floats, the sound chip's memory and the game's memory. The program's start calls it before main.
void RS_programInit()
{
    RS_setUpNumberFormats();
    ARInit(0, 0);
    RS_memInit();
}

}
