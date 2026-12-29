#include "data/data_manager.h"
#include "graphics/image.h"
#include "system/gba_link.h"
#include "system/pad.h"
#include "system/thread.h"

// The header of a Game Boy Advance program: the name of the game from 0xa0 to 0xab, its code up to 0xaf, then other information. The checksum
// at 0xbd is for all of these.
enum {
    GBA_HEADER_NAME = 0xa0,
    GBA_HEADER_GAME_CODE = 0xac,
    GBA_HEADER_CHECKSUM = 0xbd
};

// Puts the pictures into a message. Each has 6 bits; those of the fourth are spread over the other three bytes.
static inline void RS_setPictures(unsigned char *message, unsigned char command, const GbaLink *link)
{
    message[0] = command;
    message[1] = (link->pictures[0] & 0x3f) | ((link->pictures[3] & 0x03) << 6);
    message[2] = (link->pictures[1] & 0x3f) | ((link->pictures[3] & 0x0c) << 4);
    message[3] = (link->pictures[2] & 0x3f) | ((link->pictures[3] & 0x30) << 2);
}

// Makes a message without pictures.
static inline void RS_setEmpty(unsigned char *message, unsigned char command)
{
    message[0] = command;
    message[1] = 0;
    message[2] = 0;
    message[3] = 0;
}

// Takes the link to a Game Boy Advance one step further: looks for one, sends it the program, then the pictures of the orders, and gets back
// what was pressed. Whenever a call to it fails, the link starts again from the beginning.
void RS_gbaLinkStateMachine(GbaLink *link)
{
    unsigned char percent;
    unsigned char status;
    unsigned char message[4];
    int result; // of the calls that wait for the answer; those that go on in the background give theirs to RS_gbaLinkRequestDone

    switch (link->step) {
    case GBA_LINK_LOOKS:
        if (SIProbe(link->port) == SI_GBA) {
            link->step = GBA_LINK_ASKS_STATUS;
            link->result = GBA_NOT_READY;
            link->unk_24 = 0;
        }
        break;
    case GBA_LINK_ASKS_STATUS:
        link->is_done = 0;
        GBAGetStatusAsync(link->port, &link->status, RS_gbaLinkRequestDone);
        link->step = GBA_LINK_GETS_STATUS;
        break;
    case GBA_LINK_GETS_STATUS:
        if (link->is_done) {
            if (link->result == GBA_READY) {
                link->is_done = 0;
                // 4 and 2: the color and the speed of the logo that is shown meanwhile
                GBAJoyBootAsync(link->port, 4, 2, link->program, link->program_size, &link->status, RS_gbaLinkRequestDone);
                link->step = GBA_LINK_BOOTS;
            } else {
                link->step = GBA_LINK_LOOKS;
            }
        }
        break;
    case GBA_LINK_BOOTS:
        if (GBAGetProcessStatus(link->port, &percent) != GBA_BUSY && link->is_done) {
            if (link->result == GBA_READY)
                link->step = GBA_LINK_STARTS;
            else
                link->step = GBA_LINK_LOOKS;
        }
        break;
    case GBA_LINK_STARTS:
        if (link->show_step == GBA_LINK_VISIBLE) {
            link->step = GBA_LINK_SENDS_PICTURES;
        } else {
            link->is_done = 0;
            link->result = GBAGetStatus(link->port, &link->status);
            link->step = GBA_LINK_CHECKS_PROGRAM;
        }
        break;
    case GBA_LINK_CHECKS_PROGRAM:
        if (link->result == GBA_READY) {
            if (!(link->status & GBA_JSTAT_RECV)) {
                RS_setEmpty(message, GBA_MESSAGE_NOTHING);
                link->result = GBA_NOT_READY;
                GBAWriteAsync(link->port, message, &link->status, RS_gbaLinkRequestDone);
                link->wait_count = 0;
                link->step = GBA_LINK_WAITS_FOR_PROGRAM;
            } else {
                link->step = GBA_LINK_STARTS;
            }
        } else {
            link->step = GBA_LINK_LOOKS;
        }
        break;
    case GBA_LINK_WAITS_FOR_PROGRAM:
        if (link->result == GBA_READY) {
            link->step = GBA_LINK_STARTS;
        } else {
            link->wait_count++;
            if (link->wait_count > 6)
                link->step = GBA_LINK_LOOKS;
        }
        break;
    case GBA_LINK_SENDS_PICTURES:
        result = GBAGetStatus(link->port, &link->status);

        if (result == GBA_READY) {
            if (!(link->status & GBA_JSTAT_RECV)) {
                RS_setPictures(message, GBA_MESSAGE_SHOW, link);
                link->is_done = 0;
                GBAWriteAsync(link->port, message, &link->status, RS_gbaLinkRequestDone);
                link->step++;
            }
        } else {
            link->step = GBA_LINK_LOOKS;
        }
        break;
    case GBA_LINK_HAS_SENT_PICTURES:
        if (link->is_done) {
            if (link->result == GBA_READY)
                link->step++;
            else
                link->step = GBA_LINK_LOOKS;
        }
        break;
    case GBA_LINK_RECEIVES:
        result = GBAGetStatus(link->port, &status);

        if (result == GBA_READY) {
            if (status & GBA_JSTAT_SEND) {
                link->is_done = 0;
                GBAReadAsync(link->port, link->answer, &link->status, RS_gbaLinkRequestDone);
                link->step++;
            }
        } else {
            link->step = GBA_LINK_LOOKS;
        }
        break;
    case GBA_LINK_HAS_RECEIVED:
        if (link->is_done) {
            if (link->result == GBA_READY) {
                if (link->answer[0]) {
                    link->step++;
                    link->answer[0] = link->answer[1];
                    link->has_pressed = 1;
                } else {
                    link->step++;
                }
            } else {
                link->step = GBA_LINK_LOOKS;
            }
        }
        break;
    case GBA_LINK_SHOWS:
        result = GBAGetStatus(link->port, &link->status);

        if (result != GBA_READY) {
            link->step = GBA_LINK_LOOKS;
        } else if (!(link->status & GBA_JSTAT_RECV)) {
            if (link->show_step == GBA_LINK_VISIBLE) {
                RS_setEmpty(message, GBA_MESSAGE_NOTHING);
                link->step = GBA_LINK_HAS_SENT_PICTURES;
            } else if (link->show_step == GBA_LINK_CHANGED) {
                link->show_step = GBA_LINK_VISIBLE;
                link->step = GBA_LINK_HAS_SENT_PICTURES;
                RS_setPictures(message, GBA_MESSAGE_CHANGE, link);
            } else {
                RS_setEmpty(message, GBA_MESSAGE_SHOW);
                link->show_step = GBA_LINK_HIDDEN;
                link->step = GBA_LINK_WAITS_FOR_PROGRAM;
                link->wait_count = 0;
            }
            link->is_done = 0;
            // UNUSED: nothing reads this result.
            result = GBAWriteAsync(link->port, message, &link->status, RS_gbaLinkRequestDone);
        }
        break;
    }
}

// Called when a call of a link that goes on in the background is done: keeps the result for the next step.
void RS_gbaLinkRequestDone(int port, int result)
{
    gba_links.links[port - GBA_LINK_FIRST_PORT]->result = result;
    gba_links.links[port - GBA_LINK_FIRST_PORT]->is_done = 1;
}

// Gets the links to the Game Boy Advances ready: loads the program for them, makes a link for both players and starts the thread that runs them.
void RS_gbaLinksInit(GbaLinks *links)
{
    GBAInit();
    links->links[0] = 0;
    links->links[1] = 0;
    RS_packageLoad("gameboy", "gameboy", 0, 0, 0);
    links->program = (unsigned char *)RS_textureFind("gameboyTestRom", &links->program_size); // it finds any file in memory
    RS_gbaLinksSetGameCode(links, links->program, "ABCD");
    RS_gbaLinksCreateLink(links, 0);
    RS_gbaLinksCreateLink(links, 1);
    RS_gsysStartThread(RS_gsysCreateThread(2, 0x4000, 9, RS_gbaLinksThreadMain), 0);
}

// Makes the link to the Game Boy Advance of a player.
void RS_gbaLinksCreateLink(GbaLinks *links, int player)
{
    links->links[player] = new GbaLink;
    links->links[player]->port = player + GBA_LINK_FIRST_PORT;
    links->links[player]->RS_setProgram(links->program, links->program_size);
}

// Whether the Game Boy Advance of a player is connected and runs the program.
int RS_gbaPlayerIsConnected(GbaLinks *links, int player)
{
    return links->links[player] ? RS_gbaLinkIsConnected(links->links[player]) : 0;
}

// Gives the program for the Game Boy Advances another game code, four letters, and its header the checksum that goes with it.
void RS_gbaLinksSetGameCode(GbaLinks *, unsigned char *program, const char *game_code)
{
    int i;
    int checksum;

    for (i = 0; i < 4; i++)
        program[GBA_HEADER_GAME_CODE + i] = game_code[i];

    checksum = 0xe7; // -0x19, as the Game Boy Advance expects it

    for (i = GBA_HEADER_NAME; i < GBA_HEADER_CHECKSUM; i++)
        checksum -= program[i];
    program[i] = checksum;
}

// Sets the pictures of the orders that the Game Boy Advance of a player shows.
void RS_gbaPlayerSetPictures(GbaLinks *links, int player, unsigned char picture_0, unsigned char picture_1, unsigned char picture_2,
                             unsigned char picture_3)
{
    RS_gbaLinkSetPictures(links->links[player], picture_0, picture_1, picture_2, picture_3);
}

// Lets the Game Boy Advance of a player show the pictures.
void RS_gbaPlayerShowPictures(GbaLinks *links, int player)
{
    RS_gbaLinkShowPictures(links->links[player]);
}

// Whether something was pressed on the Game Boy Advance of a player, and what.
int RS_gbaPlayerGetPressed(GbaLinks *links, int player, unsigned int *pressed)
{
    return RS_gbaLinkGetPressed(links->links[player], pressed);
}

// Lets the Game Boy Advance of a player show nothing any more.
void RS_gbaPlayerHidePictures(GbaLinks *links, int player)
{
    RS_gbaLinkHidePictures(links->links[player]);
}

// Constructor of the link to a Game Boy Advance: it looks for one first, and shows nothing yet.
GbaLink::GbaLink()
{
    step = GBA_LINK_LOOKS;
    has_pressed = 0;
    show_step = GBA_LINK_HIDDEN;
    pictures[0] = 0;
    pictures[1] = 1;
    pictures[2] = 2;
    pictures[3] = 3;
}

// Whether a link has a Game Boy Advance that runs the program.
int RS_gbaLinkIsConnected(GbaLink *link)
{
    switch (link->step) {
    case GBA_LINK_LOOKS:
    case GBA_LINK_ASKS_STATUS:
    case GBA_LINK_GETS_STATUS:
    case GBA_LINK_BOOTS:
    case GBA_LINK_UNK_13:
        return 0;
    case GBA_LINK_STARTS:
    case GBA_LINK_CHECKS_PROGRAM:
    case GBA_LINK_WAITS_FOR_PROGRAM:
    case 7: // never set
    case GBA_LINK_SENDS_PICTURES:
    case GBA_LINK_HAS_SENT_PICTURES:
    case GBA_LINK_RECEIVES:
    case GBA_LINK_HAS_RECEIVED:
    case GBA_LINK_SHOWS:
        return 1;
    }
    return 0;
}

// Sets the pictures that a Game Boy Advance shows. If it shows some already, it gets the new ones.
void RS_gbaLinkSetPictures(GbaLink *link, unsigned char picture_0, unsigned char picture_1, unsigned char picture_2, unsigned char picture_3)
{
    link->pictures[0] = picture_0;
    link->pictures[1] = picture_1;
    link->pictures[2] = picture_2;
    link->pictures[3] = picture_3;
    if (link->show_step == GBA_LINK_VISIBLE)
        link->show_step = GBA_LINK_CHANGED;
}

// Lets a Game Boy Advance show the pictures, and forgets what was pressed before.
void RS_gbaLinkShowPictures(GbaLink *link)
{
    if (link->show_step == GBA_LINK_HIDDEN) {
        link->has_pressed = 0;
        link->show_step = GBA_LINK_VISIBLE;
    }
}

// Whether something was pressed on a Game Boy Advance since the last call, and what.
int RS_gbaLinkGetPressed(GbaLink *link, unsigned int *pressed)
{
    if (link->has_pressed) {
        *pressed = link->answer[0];
        link->has_pressed = 0;
        return 1;
    }
    return 0;
}

// Lets a Game Boy Advance show nothing any more.
void RS_gbaLinkHidePictures(GbaLink *link)
{
    if (link->show_step != GBA_LINK_HIDDEN)
        link->show_step = GBA_LINK_HIDDEN;
}

// The thread of the links to the Game Boy Advances: takes them one step further in every frame, for ever.
void RS_gbaLinksThreadMain(void *)
{
    for (;;) {
        VIWaitForRetrace();
        RS_gbaLinksUpdate(&gba_links);
    }
}

// Takes the links of all players to their Game Boy Advances one step further.
void RS_gbaLinksUpdate(GbaLinks *links)
{
    for (int i = 0; i < 2; i++) {
        if (links->links[i])
            RS_gbaLinkStateMachine(links->links[i]);
    }
}
