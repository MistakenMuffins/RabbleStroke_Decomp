#include "audio/events.h"
#include "effects/rain.h"
#include "globals.h"
#include "hud/pause.h"
#include "levels/level.h"

// Constructor of the rain of a level: makes it from the settings in the registry.
FallingRain::FallingRain(float) // UNUSED: the number.
{
    level_rain = new FXrain2(current_game->rain);
}

// Destructor of the rain of a level: removes it.
FallingRain::~FallingRain()
{
    delete level_rain;
}

// Moves the rain of the level, if there is any. Every frame.
void RS_rainUpdate(float seconds)
{
    if (level_rain)
        level_rain->RS_update(seconds);
}

// Draws the rain of the level, if there is any.
void RS_rainDraw()
{
    if (level_rain)
        level_rain->RS_draw();
}

// Lets the rain of the level get this strong within so many seconds, if there is any. A command of the scripts.
void RS_rainSetStrength(float strength, float seconds)
{
    if (level_rain)
        level_rain->RS_setStrength(strength, seconds);
}

// Turns the rain of the level off, if there is any: a cutscene hides the world.
void RS_rainTurnOff()
{
    if (level_rain)
        level_rain->is_off = 1;
}

// Turns the rain of the level on again, if there is any.
void RS_rainTurnOn()
{
    if (level_rain)
        level_rain->is_off = 0;
}
