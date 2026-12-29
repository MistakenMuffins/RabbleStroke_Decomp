// The class LEVEL_TEST_E3_All.

class type_info;
#pragma implementation "LEVEL_TEST_E3_All"

#include "data/data_manager.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/level_special.h"
#include "math/vector.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "shading/projected_light.h"
#include "sky/sky.h"
#include "stdlib.h"
#include "system/resource.h"

int LEVEL_TEST_E3_All::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_ATST;
}

// The settings of the level that was made for the E3 show. When it starts, it begins its list of cutscenes and parts, too.
void LEVEL_TEST_E3_All::RS_overrideDefaults()
{
    if (is_first_load)
        RS_csSequenceStart(&sequence, test_e3_all_steps);
    GAMElevel::RS_overrideDefaults();
    switch (part) {
    case 0:
        RS_e3EndorSetDefaults(this);
        break;
    case 1:
        RS_e3HothSetDefaults(this);
        break;
    case 2:
        RS_e3ThirdPartSetDefaults(this);
        break;
    default:
        GAMElevel::RS_overrideDefaults();
        break;
    }
    has_players = 0;
    game_hud.is_hidden = 1;
    RS_memClear(texture_counts, sizeof(texture_counts));
    if (!is_first_load)
        RS_csSequenceUpdate(&sequence, 0, 0.0f);
}

// Loads the test level that was made for a trade fair: each of its first three parts is loaded in its own way.
void LEVEL_TEST_E3_All::RS_levelStart()
{
    switch (part) {
    case 0:
        RS_e3EndorLoad(this);
        break;
    case 1:
        RS_e3HothLoad(this);
        break;
    case 2:
        RS_e3ThirdPartLoad(this);
        break;
    default:
        RS_levelLoad(this);
        break;
    }
}

// The end of a part of the test level for the trade fair. The first part has a light set of its own to remove.
void LEVEL_TEST_E3_All::RS_free()
{
    if (part == 0)
        RS_e3EndorFree(this);
    else
        GAMElevel::RS_free();
}

// Updates the level of the E3 show for one frame: its first part has a version of its own, and its list of cutscenes and parts goes on.
void LEVEL_TEST_E3_All::RS_update(float seconds, int is_paused)
{
    if (part == 0)
        RS_e3EndorUpdate(this, is_paused, seconds);
    else
        GAMElevel::RS_update(seconds, is_paused);
    RS_csSequenceUpdate(&sequence, 0, seconds);
}

// Sets up the lights of the test level for the trade fair.
void LEVEL_TEST_E3_All::RS_setLights()
{
    if (part == 0)
        RS_e3EndorSetLights(this);
    else
        GAME::RS_setLights();
}

// Loads the files of the level of the E3 show: the first time all packages in E3_Test_lvl but "00", and those of the AT-ST.
void LEVEL_TEST_E3_All::RS_loadFiles()
{
    if (is_first_load) {
        char name[80];
        char path[80];
        ResourceSearch search;

        if (RS_gsysSearchFirst(&search, "E3_Test_lvl", 0)) {
            do {
                if (fn_8003D4C8(search.name, "00")) {
                    sprintf(path, "E3_Test_lvl/%s", search.name);
                    sprintf(name, "E3_Test.%s", search.name);
                    RS_packedPackageRead(path, name, 0);
                }
            } while (RS_gsysSearchNext(&search));
        }
        RS_packedPackageRead("plCraft/atst_crft", "pl_atst_craftTex", 0);
        RS_packedPackageRead("plCraft/atst_base", "pl_atst_base", 0);
    }
    GAMElevel::RS_loadFiles();
}

// The opposite of LEVEL_TEST_E3_All::RS_loadFiles: gives the files back when the E3 show's level is over.
void LEVEL_TEST_E3_All::RS_freeFiles()
{
    if (RS_getNextStep()) {
        char name[80];
        ResourceSearch search;

        if (RS_gsysSearchFirst(&search, "E3_Test_lvl", 0)) {
            do {
                if (fn_8003D4C8(search.name, "00")) {
                    sprintf(name, "E3_Test.%s", search.name);
                    RS_packedPackageFree(name);
                }
            } while (RS_gsysSearchNext(&search));
        }
        RS_packedPackageFree("pl_atst_craftTex");
        RS_packedPackageFree("pl_atst_base");
    }
    GAMElevel::RS_freeFiles();
}

// The settings of the first part of the E3 show's level, the forest of Endor.
void RS_e3EndorSetDefaults(GAMElevel *level)
{
    RS_gameCreateVegetationSettings(level);
    level->folder = "E3_Test";
    level->light_texture.flags = WORLD_LIGHT_TEXTURE;
    level->light_texture.modulates_ambient = PROJECTED_LIGHT_MODULATES_AMBIENT;
    level->light_texture.texture = "dappledlightOBJ";
    level->light_texture.texture_2 = "dappledlight";
    level->light_texture.slope_y = 0.0082f;
    level->light_texture.scale = 1.4f;
    level->vegetation->pictures_have_two_lights = 1;
    level->vegetation->fern_sway = 4.0f;
    level->matrix_count = 1024;
    level->first_chip_light = 4;
    level->has_shadow_light = 1;
    level->projected_shadow_alpha = 60;
    level->post_effects.motion_blur_scale = 60;
    level->post_effects.motion_blur_bias = 0;
    level->post_effects.overexposure.r = 40;
    level->post_effects.overexposure.g = 40;
    level->post_effects.overexposure.b = 55;
    level->post_effects.overexposure.a = 110;
    level->far_distance = 400.0f;
}

// Loads the first part of the test level for the trade fair: the forest of Endor.
void RS_e3EndorLoad(GAMElevel *level)
{
    LightSetOptions options;
    RS_memClear(&options, sizeof(options));
    options.flags = LIGHT_SET_SCALE_2;
    level->light_set = RS_lightSetCreate("Forest", &options);

    static_cast<LEVELcamp *>(level)->LEVELcamp::RS_levelStart();
    RS_skyEndorCreate(15);
}

// Updates the forest of Endor; its first light sways as in LEVEL_E_01_Luke::RS_update.
void RS_e3EndorUpdate(GAMElevel *level, int is_paused, float seconds)
{
    level->GAMElevel::RS_update(seconds, is_paused);

    level->light_angles[0].x = sinf(shading_state->time * 0.61f * 2.0f) * 25.0f + 125.0f;
    level->light_angles[0].y = cosf(shading_state->time * 0.72f * 2.0f) * 30.0f + 65.0f;

    Vec3 direction;
    RS_lightAnglesToDirection(&direction, &level->light_angles[0]);
    RS_renderingComputeDynamicRimLighting(&direction, &RS_viewGet(0)->camera->forward[1]);
}

// The same as LEVEL_E_01_Luke::RS_setLights.
void RS_e3EndorSetLights(GAMElevel *level)
{
    level->GAME::RS_setLights();
    RS_lightSetSetAmbientColor(level->light_set, &level->ambient_color);
    for (unsigned int i = 0; i < 2; i++) {
        Vec3 direction;
        RS_lightAnglesToDirection(&direction, &level->light_angles[i]);
        RS_lightAddDirectional(level->light_set, i == 0, &level->light_colors[i], &direction, 255);
    }
}

void RS_e3EndorFree(GAMElevel *level)
{
    level->GAMElevel::RS_free();
    RS_lightSetFree(level->light_set);
    level->light_set = 0;
}

// The settings of the second part of the E3 show's level.
void RS_e3HothSetDefaults(GAMElevel *level)
{
    level->folder = "E3_Test";
    level->far_distance = 8800.0f;
    level->first_chip_light = 4;
}

// Loads the second part of the test level for the trade fair, on Hoth.
void RS_e3HothLoad(GAMElevel *level)
{
    static_cast<LEVELcamp *>(level)->LEVELcamp::RS_levelStart();
    RS_skyHothCreate(15, 0);
}

// The settings of the third part of the E3 show's level.
void RS_e3ThirdPartSetDefaults(GAMElevel *level)
{
    level->folder = "E3_Test";
    level->models.second_shade_size = 48;
    level->models.first_shade_size = 512;
    level->models.second_shade_count = 4;
    level->models.first_shade_count = 1;
    level->first_chip_light = 4;
}

void RS_e3ThirdPartLoad(GAMElevel *level)
{
    RS_levelLoad(level);
}
