#ifndef PLAYER_MANAGER_H
#define PLAYER_MANAGER_H

// Code that several functions of PLAYERmanager share.

#include "hud/hud.h"
#include "graphics/image.h"
#include "models/model.h"
#include "player/player.h"
#include "hud/target_computer.h"

extern "C" {

extern const char *turnback_model_name;
extern const char *turnback_anim_name; // its animation
extern ModelNameEntry turnback_node_names[];

}

// Loads the animation that moves a craft while it turns back at the edge of the level.
inline void RS_makeTurnback(PLAYERmanager *players)
{
    players->turnback_model = RS_modelInstanceCreate(turnback_model_name, 0, 0, turnback_node_names);
    players->turnback_clip = (AnimClip *)RS_textureFind(turnback_anim_name, 0);
    RS_modelInstancePrepareClip(players->turnback_model, players->turnback_clip, &players->turnback_range);
    RS_modelInstanceGetClipRange(players->turnback_model, players->turnback_range.clip, &players->turnback_range);
    RS_modelInstanceStartClip(players->turnback_model, &players->turnback_range, 0);
}

inline void RS_removePlayer(PLAYERmanager *players, int player)
{
    PLAYERinfo *info = &players->entries[player];
    if (info->player) {
        RS_healthDisplayRemoveModel(&health_display_switch, player);
        RS_targetCompTurnOff(&target_computer_switch, player);
        players->count--;
        info->RS_removeObject();
    }
}

// The areas of the level.

// From the axes of the level data to those of the game, or back.
inline void RS_turnAxes(Vec3 &place)
{
    Vec3 old = place;
    place.u.values[0] = old.u.values[0];
    place.u.values[1] = -old.u.values[1];
    place.u.values[2] = -old.u.values[2];
}

// Makes an area larger on all sides, or smaller if size is below 0. is_high: PLAYERmanager::RS_isAreaHigh; without it the height stays the same.
inline void RS_growArea(unsigned char is_high, Vec3 &low, Vec3 &high, float size)
{
    Vec3 margin;

    if (!is_high)
        margin.RS_set(size, 0.0f, size);
    else
        margin.RS_set(size, size, size);
    low.RS_subtract(margin);
    high.RS_add(margin);
}

#endif
