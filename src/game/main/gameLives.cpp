#include "main/saved_game.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "player/player.h"
#include "weapons/weapon.h"

extern "C" {

// Takes one life of a player. If they use up all lives together, the one with the most loses it. In a mission nobody loses any while the
// flag for that is set. 255 are any number. Returns how many he has then.
int RS_livesTake(PlayerLives *lives, int player)
{
    if (!RS_saveGetVersusRules(&current_saved_game, -1) && RS_saveIsFlagOn(&current_saved_game, PROFILE_KEEPS_LIVES))
        return lives->RS_getCount(player);

    unsigned int target;
    if (lives->is_shared) {
        target = 0;
        unsigned int count = player_manager->count;
        for (unsigned int i = 1; i < count; i++) {
            if ((unsigned int)lives->lives[i] > (unsigned int)lives->lives[target])
                target = i;
        }
    } else {
        target = player;
    }
    if (lives->lives[target] != 0 && lives->lives[target] != 255)
        lives->lives[target]--;
    return lives->RS_getCount(player);
}

// How many shots the secondary weapons of the players who share their lives have left, with those that are still flying.
//
// BUG: the loop looks at is_shared before its first turn, too, so a player with lives of his own always gets 0.
int RS_livesCountSecondaryShots(PlayerLives *lives, int player)
{
    unsigned int i = player;
    if (lives->is_shared)
        i = 0;
    int count = 0;
    for (; i < player_manager->RS_getCount() && lives->is_shared; i++) {
        PLAYER *craft = player_manager->RS_getPlayer(i);
        if (craft) {
            for (unsigned int slot = 0; slot < 4; slot++) { // only the first secondary weapon counts
                WPNPlayerBase *weapon = craft->RS_getWeapon(slot);
                if (weapon) {
                    WPNplayerSecondary *secondary = dynamic_cast<WPNplayerSecondary *>(weapon);
                    if (secondary) {
                        count += secondary->ammo;
                        break;
                    }
                }
            }
            ObjectIterator iterator;
            for (int handle = RS_objectIterFirst(GRP_ROCKETS, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
                R3Object *object = RS_handleToObject(handle);
                if (object) {
                    WPNbaseRocket *rocket = dynamic_cast<WPNbaseRocket *>(object);
                    if (rocket && rocket->player == i)
                        count++;
                }
            }
        }
    }
    return count;
}

// Takes all lives from both players; each has his own from now on.
void RS_livesReset(PlayerLives *lives)
{
    lives->is_shared = 0;
    for (unsigned int i = 0; i < 2; i++)
        RS_livesSet(lives, i, 0);
}

// Sets how many lives a player has, or both (3). Returns how many he has then, of both that of the first one.
int RS_livesSet(PlayerLives *lives, int player, int count)
{
    if (player == 3) {
        for (unsigned int i = 0; i < 2; i++)
            RS_livesSet(lives, i, count);
        return RS_livesGet(lives, 0);
    }
    lives->lives[player] = count;
    return RS_livesGet(lives, player);
}

// Returns how many lives a player has left; if they use up all lives together: how many there are in all.
int RS_livesGet(PlayerLives *lives, int player)
{
    return lives->RS_getCount(player);
}

// A player gets one more life. If they use up all lives together, the one with the fewest gets it. Returns how many he has then.
int RS_livesAdd(PlayerLives *lives, int player)
{
    unsigned int target;
    if (lives->is_shared) {
        target = 0;
        unsigned int count = player_manager->count;
        for (unsigned int i = 1; i < count; i++) {
            if ((unsigned int)lives->lives[i] < (unsigned int)lives->lives[target])
                target = i;
        }
    } else {
        target = player;
    }
    lives->lives[target]++;
    return lives->RS_getCount(player);
}

}
