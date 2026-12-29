#ifndef COMMAND_MARKERS_H
#define COMMAND_MARKERS_H

// Places in the commands of the graphics chip. When the chip gets to one, it stops there and a function of the game is called, which decides whether it goes
// on.

#include "number_formats.h"
#include "graphics/frame_queue.h"
#include "graphics_library.h"
#include "objects/object_table.h"

enum { MARKER_COUNT = 128 };

struct CommandMarker {
    void *position; // in the buffer of the commands, right behind the marker; RS_advance clears it when it tells the chip to stop there
    MarkerFunction function; // 0 after it was called
    unsigned int number;
    int is_waiting; // the function wanted the chip to stay here, until RS_commandMarkersRelease
    const char *name;
    unsigned int user; // for the function
};

struct CommandMarkers {
    volatile unsigned char first; // the one that the chip gets to next
    volatile unsigned char next; // where the next one goes
    volatile CommandMarker markers[MARKER_COUNT]; // a ring
    volatile unsigned char is_set; // the chip has been told to stop at the first one
    unsigned int next_number;

    // The first one is done: tells the chip to go on to the next one.
    void RS_advance()
    {
        first = (first + 1) & (MARKER_COUNT - 1);
        if (first != next) {
            fn_7F635D98(markers[first].position);
            is_set = true;
            markers[first].position = 0;
        } else {
            fn_7F635E24();
            is_set = false;
        }
    }

    // Lets the chip go on behind the first marker. number 0: asks the marker's function first whether it may. Any other number is not looked at:
    // the chip can only wait at the first one.
    void RS_pass(unsigned int number)
    {
        bool were_enabled = RS_disableInterrupts();
        volatile CommandMarker *marker = &markers[first];
        int goes_on;

        if (!number) {
            goes_on = marker->function(marker->number, marker->user);
            if (!goes_on)
                marker->is_waiting = true;
            marker->function = 0;
        } else {
            marker->is_waiting = false;
            goes_on = true;
        }
        if (goes_on)
            RS_advance();
        OSRestoreInterrupts(were_enabled);
    }
};

extern "C" {

extern CommandMarkers *command_marker_ring; // there is only one

CommandMarkers *RS_commandMarkersInit(CommandMarkers *markers); // empties it
void RS_commandMarkersOnReached(); // called when the chip gets to a marker
void RS_commandMarkersPass(CommandMarkers *markers, unsigned int marker); // lets the chip go on

}

#endif
