#include "graphics/command_markers.h"

extern "C" {

// Called when the graphics chip has done everything up to a marker. This is an interrupt in the middle of any thread, so the
// registers for the fast conversions between numbers have to be set up.
void RS_commandMarkersOnReached()
{
    RS_setUpNumberFormats();
    command_marker_ring->RS_pass(0);
}

// Empties the ring of markers; there is only one.
CommandMarkers *RS_commandMarkersInit(CommandMarkers *markers)
{
    RS_memClear(markers, sizeof(CommandMarkers));
    markers->next_number = 1;
    command_marker_ring = markers;
    fn_7F637EEC(RS_commandMarkersOnReached);
    return markers;
}

// Puts a marker behind the commands so far: a command that calls RS_commandMarkersOnReached when the chip gets there, and the place right behind it, where the chip
// stops. The chip knows only one such place, so it is told of this one now only if no other marker is before it.
unsigned int RS_commandMarkersAdd(CommandMarkers *markers, MarkerFunction function, unsigned int user, const char *name)
{
    bool were_enabled = RS_disableInterrupts();
    void *read;
    void *write;

    fn_7F637C1C();
    fn_7F635CAC(fn_7F6360A0(), &read, &write);

    volatile CommandMarker *marker = &markers->markers[markers->next];

    marker->position = write;
    marker->function = function;
    marker->number = markers->next_number++;
    marker->is_waiting = false;
    marker->name = name;
    marker->user = user;
    if (!markers->next_number)
        markers->next_number = 1;
    if (!markers->is_set) {
        fn_7F635D98(write);
        markers->is_set = true;
    }
    markers->next = (markers->next + 1) & (MARKER_COUNT - 1);
    OSRestoreInterrupts(were_enabled);
    return marker->number;
}

// Lets the chip go on behind a marker that has held it.
void RS_commandMarkersRelease(CommandMarkers *markers, unsigned int marker)
{
    RS_commandMarkersPass(markers, marker);
}

// The same, only called by RS_commandMarkersRelease.
void RS_commandMarkersPass(CommandMarkers *markers, unsigned int number)
{
    markers->RS_pass(number);
}

}
