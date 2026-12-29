#include "globals.h"
#include "level_data/level_data.h"
#include "objects/object_table.h"
#include "scripts/script.h"
#include "tiles/tile_map.h"

#define BLACKOUT_TIME 5.0f // in seconds: so long the lights flicker, then they stay out

// Lets the lights in an area start to flicker, if there is still a free entry in tile_blackouts.
inline void RS_blackoutStart(TileMap *map, L3Dobject *area)
{
    for (int i = 0; i < MAX_TILE_BLACKOUTS; i++) {
        if (!tile_blackouts[i].map) {
            tile_blackouts[i].map = map;
            tile_blackouts[i].center = area->position;
            tile_blackouts[i].radius = area->radius;
            tile_blackouts[i].time = 0.0f;
            tile_blackouts[i].is_on = 1;
            break;
        }
    }
}

// These two do nothing.
inline void RS_noCheck()
{
}

inline void RS_noChecks()
{
    RS_noCheck();
    RS_noCheck();
    RS_noCheck();
    RS_noCheck();
    RS_noCheck();
    RS_noCheck();
    RS_noCheck();
    RS_noCheck();
    RS_noCheck();
    RS_noCheck();
    RS_noCheck();
}

// Lets the lights of the buildings in an area flicker for a while and then go out. The level data says where, and which flag of the level starts it. The longer
// they flicker, the less often they change.
void RS_tileBlackoutsUpdate(TileMap *map, float seconds)
{
    unsigned int handle = 0;

    while ((handle = RS_l3dFindByClass(L3D_CLASS_BLACKOUT, handle)) != 0xffff) {
        L3Dobject *area = RS_l3dFromHandle(handle);
        int flag = RS_getHandleIndex(area->blackout.flag);

        if (flag >= 0 && RS_isFlagSet(flag)) {
            area->blackout.flag = 0xffff;
            RS_blackoutStart(map, area);
        }
    }

    TileBlackout *blackout = tile_blackouts;

    for (int i = 0; i < MAX_TILE_BLACKOUTS; i++, blackout++) {
        if (blackout->map) {
            blackout->time += seconds;
            RS_noChecks();
            if (blackout->time > BLACKOUT_TIME) {
                RS_tilesSwitchLights(blackout->map, &blackout->center, 0, blackout->radius);
                blackout->map = 0;
            } else if (RS_randFloat() >= blackout->time * 0.1f + 0.45f) {
                blackout->is_on ^= 1;
                RS_tilesSwitchLights(blackout->map, &blackout->center, blackout->is_on, blackout->radius);
            }
        }
    }
}

// Turns the lights of the tiles in a square around a place on or off.
void RS_tilesSwitchLights(TileMap *map, const Vec3 *center, int is_on, float radius)
{
    Vec3 place; // in tiles
    Vec3 reach;
    Vec3 size;

    size.RS_set(radius, radius, radius);
    fn_8003E978(&place, &reach, map->world_to_map, center, &size);

    int first_column = MAX((short)(place.u.values[0] - reach.u.values[0]), 0);
    int first_row = MAX((short)(place.u.values[2] - reach.u.values[2]), 0);
    int last_column = MIN((short)(place.u.values[0] + reach.u.values[0]), map->width - 1);
    int last_row = MIN((short)(place.u.values[2] + reach.u.values[2]), map->height - 1);

    for (int row = first_row; row <= last_row; row++) {
        for (int column = first_column; column <= last_column; column++) {
            unsigned char *cell = &map->cells[column + row * map->width];

            if (*cell != NO_TILE) {
                *cell &= ~TILE_LIGHTS_OFF;
                if (!is_on)
                    *cell |= TILE_LIGHTS_OFF;
            }
        }
    }
}

// Forgets about all lights that flicker.
void RS_tileBlackoutsClear()
{
    RS_memClear(tile_blackouts, sizeof(tile_blackouts));
}
