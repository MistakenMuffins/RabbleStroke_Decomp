// The class LEVEL_W_04_Omega4.

class type_info;
#pragma implementation "LEVEL_W_04_Omega4"

#include "graphics/view.h"
#include "levels/level.h"
#include "player/player.h"
#include "sky/sky.h"

// The settings of the level of Omega 4, on foot. Its second part has a waterfall; the second and the third echo.
void LEVEL_W_04_Omega4::RS_overrideDefaults()
{
    LEVELcamp::RS_overrideDefaults();
    folder = "W_04_Omega4";
    in_space = 0;
    has_gravity = 1;
    far_distance = 1800.0f;
    models.unk_10 = 1;
    flags |= GAME_UNK_1 | GAME_COPIES_ALL_COLORS | GAME_DRONES_KEEP_SIZE;
    switch (part) {
    case 0:
    case 3:
        frame_memory_size = 1800 * 1024;
        matrix_count = 2048;
        vm_page_count = 316;
        texture_buffer_size = 2500 * 1024;
        cutscene_memory = &omega4_start_cutscene_memory;
        break;
    case 1:
        frame_memory_size = 600 * 1024;
        matrix_count = 2048;
        texture_buffer_size = 3200 * 1024;
        lightmap_block_count = 1280;
        portal_flags |= 0x1002;
        shadow_camera_distance = 180.0f;
        cutscene_memory = &omega4_second_cutscene_memory;
        effects.torpedo_trail_count = 128;
        light_texture.motion = 2;
        light_texture.texture = "waterFallBase";
        light_texture.flags = WORLD_LIGHT_TEXTURE;
        light_texture.modulates_ambient = 1;
        break;
    case 2:
        frame_memory_size = 700 * 1024;
        matrix_count = 1024;
        texture_buffer_size = 2700 * 1024;
        lightmap_block_count = 512;
        cutscene_memory = &omega4_third_cutscene_memory;
        portal_flags |= 2;
        flags |= GAME_ONLY_WATER;
        effects.particle_kilobytes = 384;
        break;
    }
    models.second_picture_count = 0;
    models.first_picture_count = 0;
    sound.unk_6 = 2;
    if (part == 1 || part == 2) {
        sound.reverb.is_on = 1;
        sound.reverb.time = 0.6f;
        sound.reverb.pre_delay = 0.01f;
        sound.reverb.damping = 0.8f;
        sound.reverb.coloration = 0.67f;
        sound.reverb.crosstalk = 1.0f;
        sound.reverb.mix = 1.0f;
    }
    RS_playerSetStartWeapons(0, omega4_start_weapons);
}

int LEVEL_W_04_Omega4::RS_getPartPlayerType(int part, int player)
{
    if (part == 2)
        return PLAYER::PLAYER_TYPE_ATAT_GUN;
    return PLAYER::PLAYER_TYPE_ATST;
}

int LEVEL_W_04_Omega4::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the level of Omega 4: its sky, and keeps the angles of its light, which LEVEL_W_04_Omega4::RS_update changes.
void LEVEL_W_04_Omega4::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyPrefsbeltDayCreate(15, 450.0f);
    loaded_light_angles[0] = light_angles[0];
    loaded_light_angles[1] = light_angles[1];
}

// Updates the level of Omega 4 for one frame: in its second part the light always comes from one place, so its angle depends on where the camera is.
void LEVEL_W_04_Omega4::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (part == 1) {
        ViewCamera *camera = RS_viewGet(0)->camera;
        Vec3 way;
        Vec3 light;

        light.RS_set(535.33f, 0.0f, 164.24f);
        way.RS_setDifference(camera->position, light);
        way.u.values[1] = 0.0f;
        RS_vec3Normalize(&way);

        float angle = (float)atan2(way.u.values[0], way.u.values[2]) * 57.29578f;

        light_texture.camera_angle = angle;
        light_angles[1].y = angle;
        light_angles[0].y = angle;
    }
}
