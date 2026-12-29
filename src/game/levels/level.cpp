// The class GAMElevel.

class type_info;
#pragma implementation "GAMElevel"

#include "ai/ai_collision.h"
#include "asteroids/asteroid_field.h"
#include "asteroids/asteroids.h"
#include "audio/audio.h"
#include "audio/level_audio.h"
#include "camera/camera.h"
#include "cutscene/cutscene.h"
#include "data/data_manager.h"
#include "effects/blinking_lights.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "main/license_screen.h"
#include "main/main_loop.h"
#include "main/saved_game.h"
#include "models/model.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/stats.h"
#include "scripts/script.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"
#include "stdlib.h"
#include "system/resource.h"
#include "tiles/tile_map.h"
#include "weapons/laser.h"
#include "weapons/weapon_frame.h"

// What each action does with one level. The level gets part (from 0 on) as the one that is loaded next.
#define LEVEL_ENTRY(LEVEL_CLASS) \
    if (action == LEVEL_CREATE_NUMBER && LEVEL_CLASS::RS_getNumber() == number) { \
        LEVEL_CLASS *level = new LEVEL_CLASS; \
        RS_levelSetNextPart(level, part); \
        current_level_number = LEVEL_CLASS::RS_getNumber(); \
        return level; \
    } \
    if (action == LEVEL_CREATE_NAME && RS_stringCompareNoCase(LEVEL_CLASS::RS_getName(), name) == 0) { \
        LEVEL_CLASS *level = new LEVEL_CLASS; \
        RS_levelSetNextPart(level, part); \
        current_level_number = LEVEL_CLASS::RS_getNumber(); \
        return level; \
    } \
    if (action == LEVEL_GET_NAME && LEVEL_CLASS::RS_getNumber() == number) \
        return (void *)LEVEL_CLASS::RS_getName(); \
    if (action == LEVEL_GET_NUMBER && RS_stringCompareNoCase(LEVEL_CLASS::RS_getName(), name) == 0) { \
        *result = LEVEL_CLASS::RS_getNumber(); \
        return 0; \
    } \
    if (action == LEVEL_COMPARE_NAME && RS_stringCompareNoCase(LEVEL_CLASS::RS_getName(), name) == 0) \
        return 0;

// Which crafts other than those of the players a part of a level needs: their player types, each only once. They come from the file "..._info" of the
// level; some levels need one more. part below 0: of all parts.
const int *RS_levelGetCraftTypes(GAMElevel *level, int part)
{
    char name[128];

    sprintf(name, "%s_info", level->folder);
    const short *info = (const short *)RS_textureFind(name, 0); // it finds any file in memory
    if (!info)
        return 0;

    int count = 0;
    if (current_level_number == LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE && part == 1)
        level_craft_types[count++] = PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH;
    if (current_level_number == LEVEL_NUMBER_VS_RAC_S_TATOOINE && part == 1)
        level_craft_types[count++] = PLAYER::PLAYER_TYPE_XWING;
    if (current_level_number == LEVEL_NUMBER_TRAINING && part == 3)
        level_craft_types[count++] = PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT;
    if (current_level_number == LEVEL_NUMBER_TRAINING && part == 3)
        level_craft_types[count++] = PLAYER::PLAYER_TYPE_ATST;
    if (current_level_number == LEVEL_NUMBER_COOP_07_ACADEMY)
        level_craft_types[count++] = PLAYER::PLAYER_TYPE_YWING;

    // For each part two lists of numbers, each with a number below 0 at its end. Only the second one matters here.
    int part_count = *info++;
    for (int i = 0; i < part_count; i++) {
        while (*info++ >= 0)
            ;
        if (i == part || part < 0) {
            int n; // first what the file says, then a place in level_craft_types
            while ((n = *info++) >= 0) {
                int type = RS_craftSelectGetTypeOfClass(n);
                if (type != PLAYER::PLAYER_TYPE_COUNT) {
                    for (n = 0; n < count; n++) {
                        if (level_craft_types[n] == type)
                            break;
                    }
                    if (n >= count) // it is not there yet
                        level_craft_types[count++] = type;
                }
            }
        } else {
            while (*info++ >= 0)
                ;
        }
    }
    level_craft_types[count] = PLAYER::PLAYER_TYPE_COUNT;
    return level_craft_types;
}

// The settings that all levels share, on top of those that RS_gameSettingsInit gives them: the sound, how much of everything there is room for, and what each player
// starts as. It also remembers which levels were played.
void GAMElevel::RS_overrideDefaults()
{
    GAME::RS_overrideDefaults();
    if (next_part >= 0)
        part = next_part;

    unsigned int i;
    for (i = LEVEL_HISTORY_COUNT - 1; i > 0; i--) {
        level_history_numbers[i] = level_history_numbers[i - 1];
        level_history_parts[i] = level_history_parts[i - 1];
    }
    level_history_numbers[0] = current_level_number;
    level_history_parts[0] = part;

    sound.unk_0 = 0.5f;
    sound.unk_34 = 0.5f;
    sound.unk_c = 1.0f;
    sound.unk_10 = 0.0f;
    sound.unk_20 = 0.0f;
    sound.unk_6 = 0;
    sound.surface = SURFACE_GRITTY;
    sound.ground_kind = 3;
    sound.unk_18 = 0.9f;
    sound.unk_14 = 0.8f;
    sound.unk_28 = 0.0f;
    sound.unk_3c = 0;
    sound.unk_2c = 1.5f;
    sound.unk_24 = 0.0f;
    sound.unk_30 = 1;
    sound.unk_1c = -5.0f;
    sound.unk_8 = 340.0f;
    sound.unk_38 = 100000.0f;
    sound.unk_40 = 2;
    sound.unk_70 = 0;
    sound.unk_74 = 0;
    sound.unk_78 = 0;
    sound.reverb.is_on = 0;
    sound.reverb.time = 1.5f;
    sound.reverb.pre_delay = 0.04f;
    sound.reverb.damping = 0.2f;
    sound.reverb.coloration = 0.67f;
    sound.reverb.crosstalk = 1.0f;
    sound.reverb.mix = 1.0f;
    sound.unk_60 = 0;
    sound.unk_64 = 200;
    sound.unk_68 = 33;
    sound.unk_6c = 100;
    texture_counts[0] = 24;
    texture_counts[1] = 64;
    texture_counts[2] = 128;
    texture_counts[3] = 256;
    texture_counts[4] = 256;
    models.second_shade_size = 48;
    models.first_shade_size = 256;
    models.second_shade_count = 64;
    models.first_shade_count = 4;
    models.second_picture_size = 96;
    models.first_picture_size = 192;
    models.first_picture_count = 3;
    models.second_picture_count = 12;
    EffectSettings *effects = &this->effects;
    effects->smoke_count = 256;
    effects->shockwave_count = 32;
    effects->shocksphere_count = 32;
    effects->unk_10 = 128;
    effects->unk_14 = 192;
    effects->water_ripple_count = 64;
    effects->water_splash_count = 32;
    effects->contrails.con_trail_count = 32;
    effects->debris.max_particles = 64;
    effects->light_effect_count = 64;
    effects->torpedo_trail_count = 32;
    effects->blast_wave_count = 64;
    effects->debris.gravity = 80.0f;
    effects->mark_count = 256;
    effects->contrails.lower_altitude = -1000.0f;
    effects->contrails.lower_humidity = 20.0f;
    effects->contrails.lower_temperature = -60.0f;
    effects->contrails.upper_altitude = 400.0f;
    effects->contrails.upper_humidity = 40.0f;
    effects->contrails.upper_temperature = -70.0f;
    RS_fxSetLevel(current_level_number, part);

    has_players = 1;
    for (i = 0; i < player_count; i++) {
        int type = RS_getPlayerType(i);
        level_player_types[i] = type;
        chosen_player_types[i] = PLAYER::PLAYER_TYPE_COUNT;
        RS_playerSetConfig(i, type, part ? RS_keepsPlayerType(part, i) : 0);
    }
    for (; i < 2; i++) {
        chosen_player_types[i] = PLAYER::PLAYER_TYPE_COUNT;
        level_player_types[i] = PLAYER::PLAYER_TYPE_COUNT;
        RS_playerSetConfig(i, PLAYER::PLAYER_TYPE_COUNT, 0);
    }
    RS_hudResetSettings(&game_hud);
}

// Loads the files of a part of a level, and before the first one also those of the whole level.
void GAMElevel::RS_loadFiles()
{
    char name[80];
    char file[80];
    RS_lodBiasesSet(&texture_lod_biases);
    if (is_first_load) {
        RS_eventsSetLevel();
        RS_audioLoadLevel();
        if (RS_levelHistoryGet(0, 0) != LEVEL_NUMBER_FRONTEND) {
            RS_statsReset(&level_stats);
            RS_saveResetFound(&current_saved_game);
        }
        sprintf(file, "%s_lvl/00", folder);
        sprintf(name, "%s.00", folder);
        RS_packageLoad(file, name, 3, 0, 0);
        is_first_load = 0;
        RS_savedValuesClear();
    } else {
        RS_statsOnNextPart(&level_stats);
    }

    RS_gameSetVmPages(this, vm_page_count);
    RS_bundlesMoveKept(&bundle_manager);
    sprintf(file, "%s_lvl/%02ld", folder, part + 1);
    sprintf(name, "%s.%02ld", folder, part + 1);
    RS_packageLoad(file, name, 3, 0, 0);
    RS_dataManClearPreloads();
    if (has_players) {
        RS_playerModelsInit();
    } else {
        for (unsigned int i = 0; i < 2; i++)
            chosen_player_types[i] = level_player_types[i];
    }
}

// Frees what a part of a level has loaded. If no other part follows, also what the whole level has.
void GAMElevel::RS_freeFiles()
{
    char name[80];
    if (!RS_getNextStep()) {
        const LevelFiles *files = (const LevelFiles *)RS_packagesFindFile("lvlBnRef", 0);
        const PartFiles *part = files->parts;
        for (int i = 0; i < this->part; i++)
            part = part->RS_getNext();
        const PartFiles *old_part = part;
        part = files->parts;
        for (int i = 0; i < next_part; i++)
            part = part->RS_getNext();
        RS_bundlesKeepShared(&bundle_manager, old_part->count, old_part->files, part->count, part->files);
    }

    sprintf(name, "%s.%02ld", folder, this->part + 1);
    RS_packageFree(name);
    if (RS_getNextStep()) {
        RS_audioFreeLevel();
        sprintf(name, "%s.00", folder);
        RS_packageFree(name);
        GAME::RS_freeFiles();
    }
}

// Loads a part of a level: everything from its files, then the players, and runs the scripts of its start.
void RS_levelLoad(GAMElevel *level)
{
    RS_levelStart(level);
    RS_eventsSetLevel();
    RS_preImpostorPoolStartup(level->texture_counts);
    RS_weaponSystemInit();
    RS_cameraManagerCreate();
    RS_playerManagerCreate(level->player_count, level->is_first_part ^ 1);
    default_camera_fov = level->view_angle;
    default_cockpit_fov = level->cockpit_view_angle;

    LevelDataTable *data = (LevelDataTable *)RS_packagesFindFile("dat", 0);
    void *splines = RS_packagesFindFile("spl", 0);
    void *debug = RS_packagesFindFile("dbg", 0);
    RS_levelDataInit(data, splines, debug);

    // what the level itself has not set
    level->has_no_landscape = data->has_landscape == 0;
    if (level->shadow_distance <= 0.0f)
        level->shadow_distance = level->has_no_landscape ? 250.0f : 35.0f;
    if (level->shadow_camera_distance <= 0.0f)
        level->shadow_camera_distance = level->has_no_landscape ? 900.0f : 90.0f;
    RS_levelInitShadows(level);
    if (level->laser_light_size < 0.0f)
        level->laser_light_size = level->has_no_landscape ? 30.0f : 2.0f;

    RS_worldLightsCreate(&level->light_texture);
    RS_worldDummyCreate();
    RS_landscapeLoad(level->landscape, &level->water, (level->flags & GAME_ONLY_WATER) != 0);
    RS_tilesLoad(level);
    RS_vegetationInit(data, level);
    RS_vegTypesInit();
    RS_portalsLoad(level->portal_flags, level->portal_effect_kind, level->portal_light_set, level->lightmap_block_count);
    RS_asteroidsCreate();
    RS_asteroidDustCreate();
    RS_asteroidStreamsLoad();
    for (unsigned int view = 0; view < RS_viewGetCount(); view++) {
        L3DplayerStart *start = RS_playerFindStart(view);
        if (start)
            RS_landscapeCacheUpdate(view, &start->position);
    }
    RS_audioStartLevel();
    if (current_game->has_reverb)
        RS_levelReverbStart();
    RS_layeredFogReset();
    if (level->layered_fog_flags & LAYERED_FOG_ON) {
        RS_layeredFogSetSettings(&level->layered_fogs[0], 0);
        if (level->layered_fogs[1].max_intensity)
            RS_layeredFogSetSettings(&level->layered_fogs[1], 1);
    }
    RS_layeredFogSetFlags(level->layered_fog_flags);
    RS_bloomStartup(&level->bloom, post_fx->pixels);
    RS_fxInit(&level->effects);
    RS_placedEffectsInit();
    if (level->has_players)
        RS_hudInit(&game_hud);
    RS_hangarPlacePlayers();
    if (level->has_players) {
        RS_cameraManagerCreateZones(current_camera_manager);
        player_manager->RS_findStarts(0);
        player_manager->RS_spawnAll();
        player_manager->RS_startAll();
    }
    RS_aiLevelStart();
    RS_levelObjectsUpdate(0);
    if (level->has_players)
        player_manager->RS_placeAll(0, 1);

    L3DplayerStart *start = (L3DplayerStart *)RS_l3dFindByName("player_StartPosition");
    if (start) {
        if (start->level_script)
            RS_scriptRun(start->RS_getScript(start->level_script), 0, start, start);
        if (start->part_script)
            RS_scriptRun(start->RS_getScript(start->part_script), 0, start, start);
        if (start->frame_scripts[0])
            RS_scriptAddLevelScript(start->RS_getScript(start->frame_scripts[0]), 0, 0);
        if (start->frame_scripts[1])
            RS_scriptAddLevelScript(start->RS_getScript(start->frame_scripts[1]), 0, 0);
        if (start->frame_scripts[2])
            RS_scriptAddLevelScript(start->RS_getScript(start->frame_scripts[2]), 0, 0);
    }
    RS_aiLevelLoaded();
    level->RS_load();
    RS_blinkingLightsInit();
    RS_volumetricShadowsLoad(&level->volumetric_shadow_alpha);
}

// A part of a level is over: runs the last script of the player's start, saves how the players are for the next part and frees everything that the part has
// made.
void GAMElevel::RS_free()
{
    if (RS_frontendGetVersusGame()->result != VERSUS_GIVEN_UP) {
        L3DplayerStart *start = (L3DplayerStart *)RS_l3dFindByName("player_StartPosition");
        if (start && start->end_script)
            RS_scriptRun(start->RS_getScript(start->end_script), 0, start, start);
    }
    RS_audioEndLevel();
    if (sound.reverb.is_on)
        RS_levelReverbStop();
    RS_eventsEndAll();
    RS_blinkingLightsFree();
    RS_volumetricShadowsFree();
    RS_asteroidStreamsFree();
    RS_asteroidDustFree();
    RS_asteroidsFree();
    RS_vegTypesFree();
    RS_vegetationFree();
    RS_tilesFree();
    RS_landscapeFree();
    RS_portalsFree();
    RS_worldLightsFree();
    RS_bloomShutdown();
    RS_postInstancesFreeTexture();
    RS_lightSetsFreeMaps();
    RS_worldDummyRemove();
    RS_wingmenRemove();
    player_manager->RS_saveStates();
    RS_playerManagerFree();
    RS_cameraManagerFree();
    RS_statsOnLevelStart(&level_stats);
    RS_hudFree(&game_hud);
    RS_placedEffectsFree();
    RS_fxFree();
    RS_weaponSystemFree();
    GAME::RS_free();
    RS_levelDataFree();
    RS_aiLevelEnd();
    RS_aiCollisionFreeLists();
}

// Constructor of the base class of most levels.
GAMElevel::GAMElevel()
{
    part = 0;
    next_part = -1;
    part_count = -1;
    is_first_load = 1;
    is_first_part = 1;
    has_players = 1;
    end_state = LEVEL_END_NOT_YET;
    for (unsigned int i = 0; i < 2; i++)
        chosen_player_types[i] = 50;
    RS_playerForgetStates(1);
}

// Knows all levels of the game: makes them, and translates between their numbers and their names. action: LEVEL_CREATE_..., LEVEL_GET_...
void *RS_levelCreate(int action, int folder, int number, const char *name, int part, int *result)
{
    char folder_name[128];
    if (action == LEVEL_CREATE_FOLDER) {
        if (folder < 0 || folder >= level_folder_count) {
            action = LEVEL_CREATE_NUMBER;
            number = 1;
        } else {
            RS_gsysStrcpy(folder_name, level_folders[folder].name);
            action = LEVEL_CREATE_NAME;
            folder_name[RS_gsysStrlen(folder_name) - 4] = '\0'; // without "_lvl"
            name = folder_name;
        }
    }

    LEVEL_ENTRY(LEVELtestUnknown)
    LEVEL_ENTRY(LEVELtest)
    LEVEL_ENTRY(LEVELtestSigmund)
    LEVEL_ENTRY(LEVELtestTony)
    LEVEL_ENTRY(LEVELtestThomas)
    LEVEL_ENTRY(LEVELtestAchim)
    LEVEL_ENTRY(LEVELtestAlisha)
    LEVEL_ENTRY(LEVEL_frontend)
    LEVEL_ENTRY(LEVEL_Training)
    LEVEL_ENTRY(LEVEL_E_01_Luke)
    LEVEL_ENTRY(LEVEL_E_02_Han)
    LEVEL_ENTRY(LEVEL_Hangar_Calamari)
    LEVEL_ENTRY(LEVEL_Hangar_Hoth)
    LEVEL_ENTRY(LEVEL_Hangar_Imperial)
    LEVEL_ENTRY(LEVEL_Hangar_Yavin)
    LEVEL_ENTRY(LEVEL_L_01_Yavin)
    LEVEL_ENTRY(LEVEL_L_02_Dantooine)
    LEVEL_ENTRY(LEVEL_L_03_Ralltiir)
    LEVEL_ENTRY(LEVEL_L_04_Ralltiir_Part2)
    LEVEL_ENTRY(LEVEL_L_06_Hoth)
    LEVEL_ENTRY(LEVEL_W_01_Bakura)
    LEVEL_ENTRY(LEVEL_W_02_Ep2)
    LEVEL_ENTRY(LEVEL_W_03_Omega3and4)
    LEVEL_ENTRY(LEVEL_W_04_Omega4)
    LEVEL_ENTRY(LEVEL_W_05_FondorShipyards)
    LEVEL_ENTRY(LEVEL_coop_01_DS1)
    LEVEL_ENTRY(LEVEL_coop_02_Ison)
    LEVEL_ENTRY(LEVEL_coop_03_Hoth)
    LEVEL_ENTRY(LEVEL_coop_04_Maw)
    LEVEL_ENTRY(LEVEL_coop_05_Razor)
    LEVEL_ENTRY(LEVEL_coop_06_Kothlis)
    LEVEL_ENTRY(LEVEL_coop_07_Academy)
    LEVEL_ENTRY(LEVEL_coop_08_Bespin)
    LEVEL_ENTRY(LEVEL_coop_09_Endor)
    LEVEL_ENTRY(LEVEL_coop_10_DS2)
    LEVEL_ENTRY(LEVEL_coop_11_FalconGunner)
    LEVEL_ENTRY(LEVEL_coop_12_Asteroids)
    LEVEL_ENTRY(LEVEL_coop_15_Endurance)
    LEVEL_ENTRY(LEVEL_vs_DOG_F_Asteroids)
    LEVEL_ENTRY(LEVEL_vs_DOG_F_Bespin)
    LEVEL_ENTRY(LEVEL_vs_DOG_F_DeathStar2)
    LEVEL_ENTRY(LEVEL_vs_DOG_F_EndorSpace)
    LEVEL_ENTRY(LEVEL_vs_DOG_F_Hoth)
    LEVEL_ENTRY(LEVEL_vs_DOG_F_Ison)
    LEVEL_ENTRY(LEVEL_vs_RAC_F_DeathStarTrench)
    LEVEL_ENTRY(LEVEL_vs_RAC_S_EndorSurface)
    LEVEL_ENTRY(LEVEL_vs_RAC_S_Tatooine)
    LEVEL_ENTRY(LEVEL_vs_RAM_F_Asteroids)
    LEVEL_ENTRY(LEVEL_vs_RAM_F_GasPlatform)
    LEVEL_ENTRY(LEVEL_vs_RAM_F_Hoth)
    LEVEL_ENTRY(LEVEL_vs_RAM_F_Kothlis)
    LEVEL_ENTRY(LEVEL_vs_RAM_F_DeathStar)
    LEVEL_ENTRY(LEVEL_vs_RAM_S_Hoth)
    LEVEL_ENTRY(LEVEL_vs_RAM_W_Endor)
    LEVEL_ENTRY(LEVEL_vs_RAM_W_Tatooine)
    LEVEL_ENTRY(LEVEL_vs_TAG_F_Academy)
    LEVEL_ENTRY(LEVEL_vs_TAG_F_Asteroids)
    LEVEL_ENTRY(LEVEL_vs_TAG_F_Kothlis)
    LEVEL_ENTRY(LEVEL_vs_TAG_F_Maw)
    LEVEL_ENTRY(LEVEL_vs_TAG_F_Tatooine)
    LEVEL_ENTRY(LEVEL_vs_TAG_S_Hoth)
    LEVEL_ENTRY(LEVEL_B_01_DeathStarEscape)
    LEVEL_ENTRY(LEVEL_B_02_Hoth)
    LEVEL_ENTRY(LEVEL_B_03_Bespin)
    LEVEL_ENTRY(LEVEL_B_04_Dagobah)
    LEVEL_ENTRY(LEVEL_B_05_SarlaccPit)
    LEVEL_ENTRY(LEVEL_B_06_Executor)
    LEVEL_ENTRY(LEVEL_B_07_Endurance)
    LEVEL_ENTRY(LEVEL_TEST_E3_All)
    LEVEL_ENTRY(LEVEL_Arcade)

    if (action == LEVEL_COMPARE_NAME || action == LEVEL_GET_NAME)
        return 0;

    // No level has this name or number: the test level with the files of that name.
    // BUG (probably): LEVEL_GET_NUMBER with an unknown name comes here too. It makes a level that nobody asked for, and *result stays as it was.
    RS_gsysStrcpy(test_unknown_level_name, name);
    return RS_levelCreate(LEVEL_CREATE_NUMBER, 0, 0, 0, part, 0);
}

extern "C" {

// Makes the list of the level folders on the disc: those whose names end in "_lvl", how many parts each has and the number of its level.
void RS_levelFoldersInit()
{
    ResourceSearch search;
    char path[256];
    LevelFolder *folders = 0;
    int count;

    // the first time it only counts them, the second time it fills the list
    for (int fills = 0; fills < 2; fills++) {
        count = 0;
        if (RS_gsysSearchFirst(&search, "", 0)) {
            do {
                if (RS_gsysStrlen(search.name) > 3 && fn_8003D4C8(&search.name[RS_gsysStrlen(search.name) - 4], "_lvl") == 0
                    && RS_gsysProbeResource(search.name, 0) == 2) {
                    if (fills == 1) {
                        int part = 1;
                        folders[count].name = search.name;
                        while (sprintf(path, "%s/%02ld", search.name, part), RS_gsysProbeResource(path, 0) == 1)
                            part++;
                        if (part == 0)
                            continue;
                        folders[count].part_count = part - 1;
                    }
                    count++;
                }
            } while (RS_gsysSearchNext(&search));
        }
        if (fills == 0) {
            folders = new LevelFolder[count];
            RS_memClear(folders, count * sizeof(LevelFolder));
        }
    }

    level_folder_count = count;
    level_folders = folders;
    for (count = 0; count < level_folder_count; count++) {
        RS_gsysStrcpy(path, level_folders[count].name);
        path[RS_gsysStrlen(path) - 4] = 0;
        RS_levelCreate(LEVEL_GET_NUMBER, 0, LEVEL_NUMBER_COUNT, path, 0, &level_folders[count].number);
    }
}

}

// What a player needs for a medal in a level: from the registry (mReq_<level>/<medal>/...), or some numbers by the medal if it is not there.
void RS_medalLoadRequirements(MedalRequirements *requirements, int level, int medal, int is_ace_from_registry)
{
    if (medal == 3 && !is_ace_from_registry) {
        *requirements = *RS_saveGetAceRequirements(&current_saved_game, 0, level);
        return;
    }

    requirements->seconds = 600 - medal * 120;
    requirements->kills = medal * 10 + 10;
    requirements->accuracy = medal * 5 + 10;
    requirements->saves = medal;
    requirements->lives = 3 - medal;
    requirements->tgt_comp = medal * 20;

    const char *level_name = (const char *)RS_levelCreate(LEVEL_GET_NAME, 0, level, 0, 0, 0);
    if (level_name) {
        char name[256];
        sprintf(name, "mReq_%s", level_name);
        RegistryKey *key = RS_regFind(level_registry, name);
        if (key) {
            sprintf(name, "%s/seconds", medal_key_names[medal]);
            RS_regGetU32(key, name, &requirements->seconds);
            sprintf(name, "%s/kills", medal_key_names[medal]);
            RS_regGetU32(key, name, &requirements->kills);
            sprintf(name, "%s/accuracy", medal_key_names[medal]);
            RS_regGetU32(key, name, &requirements->accuracy);
            sprintf(name, "%s/saves", medal_key_names[medal]);
            RS_regGetU32(key, name, &requirements->saves);
            sprintf(name, "%s/lives", medal_key_names[medal]);
            RS_regGetU32(key, name, &requirements->lives);
            sprintf(name, "%s/tgtComp", medal_key_names[medal]);
            RS_regGetU32(key, name, &requirements->tgt_comp);
        }
    }
}

// Does not change the speeder bikes.
void GAMElevel::RS_adjustSpeederBike(PLAYERconfigEntrySpeederBike *config)
{
}

LEVELhangar::LEVELhangar()
{
}

// What was chosen for the player, else what the level or its part says.
int GAMElevel::RS_getPlayerType(int player)
{
    int type = chosen_player_types[player];
    if (type == PLAYER::PLAYER_TYPE_COUNT) {
        if (part)
            type = RS_getPartPlayerType(part, player);
        else
            type = RS_getFirstPlayerType(player);
    }
    return type;
}

// Chooses what a player starts the level as.
void RS_levelSetPlayerType(GAMElevel *, int player, int type)
{
    chosen_player_types[player] = type;
}

// What a player starts as in a part of the level.
int GAMElevel::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_XWING;
}

// What RS_playerSetConfig gets as its last argument (keeps_last).
int GAMElevel::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The craft from the hangar, else what the first part says.
int GAMElevel::RS_getFirstPlayerType(int player)
{
    int type = RS_hangarGetTakenCraft(player);
    if (type == PLAYER::PLAYER_TYPE_COUNT)
        type = RS_getPartPlayerType(0, player);
    return type;
}

// Frees everything, like all of GAME's, and clears is_first_part.
void GAMElevel::RS_end()
{
    GAME::RS_end();
    is_first_part = 0;
}

// GAMElevel::RS_update, every frame of a level: the players, the scripts, the statistics and the display.
void GAMElevel::RS_update(float seconds, int is_paused)
{
    GAME::RS_update(seconds, is_paused);
    player_manager->RS_playerManagerUpdateInput(seconds);
    if (!is_paused) {
        if (!RS_isPlaying()) {
            RS_scriptRunLevelScripts();
            RS_levelObjectsUpdate(frame);
            RS_statsUpdate(&level_stats, seconds);
        }
        RS_hudUpdate(&game_hud, seconds);
    }
    PLAYERmanager *players = player_manager;
    float time;
    if (is_paused)
        time = 0.0f;
    else
        time = seconds;
    players->RS_update(time);
}

// Loads one more group of files for this part of the level, if there is one. result gets its name; returns it, or 0.
char *GAMElevel::RS_loadPartPack(int number, char *result)
{
    char name[80];
    char file[80];
    sprintf(file, "%s_lvl/%02ldc%02ld", folder, part + 1, number);
    sprintf(name, "%s.%02ldc%02ld", folder, part + 1, number);
    RS_gsysStrcpy(result, name);
    if (!RS_gsysProbeResource(file, 0))
        return 0;
    RS_packageLoad(file, name, 1, 0, 0);
    return result;
}

// Frees what GAMElevel::RS_loadPartPack has loaded.
void GAMElevel::RS_freePartPack(int number)
{
    char name[80];
    sprintf(name, "%s.%02ldc%02ld", folder, part + 1, number);
    RS_packageFree(name);
}

// The end of a part of the level: chooses the next part. is_over: there is none, even if the level has more.
void GAMElevel::RS_setResult(int is_won, int is_over)
{
    if (is_won) {
        end_state = LEVEL_END_WON;
        if (!is_over) {
            int next = part + 1;
            next_part = next;
            if (next < RS_levelGetPartCount(this))
                return;
        }
        next_part = -1;
    } else {
        end_state = LEVEL_END_LOST;
        next_part = -1;
    }
}

// What comes after this part.
int GAMElevel::RS_getNextStep()
{
    int unk = RS_frontendComesAfterLevel();
    if (end_state == LEVEL_END_WON) {
        if (next_part < 0 && unk)
            return NEXT_STEP_MENUS;
        return NEXT_STEP_PART;
    }
    if (end_state == LEVEL_END_2)
        return NEXT_STEP_SAME_LEVEL;
    if (end_state == LEVEL_END_LOST)
        return NEXT_STEP_MENUS;
    if (end_state == LEVEL_END_4)
        return NEXT_STEP_RESTART;
    return NEXT_STEP_LEVEL;
}

// Returns how many parts a level has, from the table of the folders on the disc, or -1.
int RS_levelGetPartCount(GAMElevel *level)
{
    if (level->part_count > 0)
        return level->part_count;

    char name[128];
    sprintf(name, "%s_lvl", level->folder);
    for (int i = 0; i < level_folder_count; i++) {
        if (RS_stringCompareNoCase(name, level_folders[i].name) == 0)
            return level->part_count = level_folders[i].part_count;
    }
    return -1;
}

// Returns which part of the level is played.
int RS_levelGetPart(GAMElevel *level)
{
    return level->part;
}

// Says which level RS_levelCreateNext makes, by its number.
void RS_levelSetNext(int number, int part)
{
    next_level_number = number;
    next_level_part = part;
    next_level_action = 0;
}

// Makes the level that was asked for.
GAMElevel *RS_levelCreateNext()
{
    GAMElevel *level = (GAMElevel *)RS_levelCreate(next_level_action, next_level_folder, next_level_number, next_level_name, next_level_part, 0);
    level->frame_state = 0;
    return level;
}

// Ends this part of the level and goes on with another one.
void RS_levelGoToPart(GAMElevel *level, int part, int runs_scripts)
{
    if (!RS_gamehubWasEndRequested()) {
        level->next_part = part;
        level->end_state = LEVEL_END_WON;
        RS_gamehubRequestEnd(0);
        if (runs_scripts)
            RS_gamehubSetBlack();
    }
}

// Sets the part of the level that comes next.
void RS_levelSetNextPart(GAMElevel *level, int part)
{
    level->next_part = part;
}

// The usual one has no effect and no sound of its own.
void GAMElevel::RS_playHitEffects(Message *message)
{
}

// Returns the number of one of the last levels that were played: index 0 is the current one, 1 the one before, up to 7. part gets which
// part of the level it was; it may be 0.
int RS_levelHistoryGet(int *part, int index)
{
    if (part)
        *part = level_history_parts[index];
    return level_history_numbers[index];
}

// Sets up the shadows of a level: how dark they are, where their light comes from and how far away they are still drawn.
void RS_levelInitShadows(GAMElevel *level)
{
    const LightAngles *angles;

    if (level->has_shadow_light)
        angles = level->uses_shadow_angles ? &level->shadow_angles : &level->light_angles[0];
    else
        angles = 0;
    RS_shadowsSetSettings(level->shadow_distance, level->shadow_camera_distance, level->projected_shadow_alpha, angles);
}
