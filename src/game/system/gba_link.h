#ifndef GBA_LINK_H
#define GBA_LINK_H

#include "controller_library.h"

// The Game Boy Advance that a player can give orders with (see RS_gbaLinkStateMachine).

enum GbaLinkStep {
    GBA_LINK_LOOKS = 0, // for a Game Boy Advance in the controller port
    GBA_LINK_ASKS_STATUS = 1,
    GBA_LINK_GETS_STATUS = 2, // and sends the program when it has it
    GBA_LINK_BOOTS = 3,
    GBA_LINK_STARTS = 4, // the program runs; from here on the link counts as connected
    GBA_LINK_CHECKS_PROGRAM = 5, // sends an empty message if the last one was read
    GBA_LINK_WAITS_FOR_PROGRAM = 6,
    GBA_LINK_SENDS_PICTURES = 8,
    GBA_LINK_HAS_SENT_PICTURES = 9,
    GBA_LINK_RECEIVES = 10, // what was pressed
    GBA_LINK_HAS_RECEIVED = 11,
    GBA_LINK_SHOWS = 12, // sends new pictures, that there are none any more, or an empty message if nothing has changed
    GBA_LINK_UNK_13 = 13 // never set; does not count as connected
};

enum {
    GBA_LINK_HIDDEN = 0,
    GBA_LINK_VISIBLE = 1,
    GBA_LINK_CHANGED = 2 // the pictures have changed
};

// In the first byte of a message to the program.
enum {
    GBA_MESSAGE_NOTHING = 0, // nothing new
    GBA_MESSAGE_SHOW = 1, // the pictures that follow, or zeros when nothing is to be shown any more
    GBA_MESSAGE_CHANGE = 3 // other pictures than before
};

enum { GBA_LINK_FIRST_PORT = 2 }; // the first player's Game Boy Advance is in the third controller port

struct GbaLink {
    unsigned char step; // a GbaLinkStep
    unsigned char port; // which controller port it is in
    unsigned char unk_2;
    unsigned char status; // of the Game Boy Advance, GBA_JSTAT_...
    unsigned char *program; // for the Game Boy Advance
    unsigned int program_size;
    int result; // of the last call, GBA_READY if it went well
    unsigned char answer[4]; // from the program: 0 or 1 whether something was pressed, then what; RS_gbaLinkGetPressed finds the latter in the first byte
    unsigned char has_pressed;
    unsigned char show_step; // GBA_LINK_HIDDEN ...
    unsigned char is_done; // the last call is finished
    unsigned char pictures[4];
    unsigned char unk_1b[0x24 - 0x1b];
    unsigned char unk_24; // set to 0 when a Game Boy Advance is found, never read
    unsigned char wait_count; // how often the link has looked for an answer in GBA_LINK_WAITS_FOR_PROGRAM

    GbaLink() NAMED(GbaLink__ctor);
    void RS_setProgram(unsigned char *program, unsigned int size)
    {
        this->program = program;
        program_size = size;
    }
};

struct GbaLinks {
    GbaLink *links[2]; // for each player
    unsigned char *program;
    unsigned int program_size;
};

extern "C" {

extern GbaLinks gba_links;

void RS_gbaLinkStateMachine(GbaLink *link); // takes the link one step further
void RS_gbaLinkRequestDone(int port, int result); // called when what a link asked for is done
void RS_gbaLinksInit(GbaLinks *links); // gets them ready, when the game starts
void RS_gbaLinksCreateLink(GbaLinks *links, int player); // makes the link of a player
void RS_gbaLinksUpdate(GbaLinks *links); // takes all links one step further
int RS_gbaPlayerIsConnected(GbaLinks *links, int player); // whether it is connected
void RS_gbaLinksSetGameCode(GbaLinks *links, unsigned char *program, const char *game_code); // gives the program another game code
void RS_gbaPlayerSetPictures(GbaLinks *links, int player, unsigned char picture_0, unsigned char picture_1, unsigned char picture_2,
                 unsigned char picture_3); // sets the pictures
void RS_gbaPlayerShowPictures(GbaLinks *links, int player);
int RS_gbaPlayerGetPressed(GbaLinks *links, int player, unsigned int *pressed); // whether something was pressed, and what
void RS_gbaPlayerHidePictures(GbaLinks *links, int player); // shows nothing
void RS_gbaLinksThreadMain(void *); // the thread of the links

// The same for one link.
int RS_gbaLinkIsConnected(GbaLink *link);
void RS_gbaLinkSetPictures(GbaLink *link, unsigned char picture_0, unsigned char picture_1, unsigned char picture_2, unsigned char picture_3);
void RS_gbaLinkShowPictures(GbaLink *link);
int RS_gbaLinkGetPressed(GbaLink *link, unsigned int *pressed);
void RS_gbaLinkHidePictures(GbaLink *link);

}

#endif
