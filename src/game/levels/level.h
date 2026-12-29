#ifndef LEVEL_H
#define LEVEL_H

#include "landscape/landscape.h"
#include "levels/level_numbers.h"
#include "shading/layered_fog.h"
#include "shading/light_scattering.h"
#include "common.h"
#include "effects/contrail_conditions.h"
#include "cutscene/cs_game.h"
#include "graphics/picture_settings.h"
#include "models/model_settings.h"
#include "tiles/tile_settings.h"
#include "vegetation/vegetation_settings.h"
#include "landscape/water.h"
#include "math/vector.h"

struct Message;

struct LightColor {
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned char alpha;

    const Color &RS_asColor() const { return *(const Color *)this; } // the same four bytes
};

// What RS_fxDebrisInit makes the FXPDLDebrisManager from.
struct DebrisManagerSettings {
    int max_particles; // 0: none is made
    float gravity;
};

// What RS_fxInit passes on to the effects, mostly how many of everything there can be.
struct EffectSettings {
    int particle_system_count;
    int particle_kilobytes;
    float particle_milliseconds;
    int unused_particle_limit; // nothing uses it (PDLManagerParams::unused_limit)
    int unk_10; // for RS_fxTexturesLoad
    int unk_14;
    int smoke_count; // for PDLSmokeManager::RS_init
    int shockwave_count;
    int shocksphere_count;
    int water_ripple_count;
    int water_splash_count;
    int light_effect_count;
    ContrailConditions contrails;
    int torpedo_trail_count;
    int has_missile_trails;
    DebrisManagerSettings debris;
    int mark_count;
    int blast_wave_count; // 1 in levels on foot
    int has_dirt_color; // the dirt that things stir up (RS_fxSpawnDirtSplash) is dirt_color
    Color dirt_color;
    int unk_74;
    int unk_78;
    int leaf_count;

    EffectSettings() NAMED(EffectSettings__ctor);
    // These two replace standard values: how many water ripples and splashes a level has, and the color of the dirt that things stir
    // up.
    void RS_setWaterRippleCount(int unk_24, int unk_28)
    {
        this->water_ripple_count = unk_24;
        this->water_splash_count = unk_28;
    }

    void RS_setDirtColor(const Color &color)
    {
        has_dirt_color = 1;
        dirt_color = color;
    }
};

// The settings of the pictures, from the registry of the level (RS_registryLoadEnvironment).

// "LightMap_Generation"
struct LightMapSettings {
    float anisotropic_angle;
    float anisotropic_width;
    unsigned char anisotropic_diffuse_atten;
    float rim_angle;
    unsigned char rim_diffuse_atten;
    unsigned char rim_intensity;
    unsigned char edge_boost;
};

// "Blooming": bright things glow.
struct BloomSettings {
    int illum_source;
    int phong_source;
    Color color;
    float gauss_tap_scale;
    unsigned char gauss_amplify;
    unsigned char is_filled_in; // 1: the settings are filled in, else RS_bloomStartup takes the usual ones
};

// "grass", and "pebbles" for the small stones: both are drawn in flat planes, one above the other.
struct GrassSettings {
    unsigned char density_threshold;
    unsigned char planes;
    unsigned char write_z;
    unsigned char z_pre_pass;
    unsigned char use_rnd_offset;
    unsigned char dark_blades;
    unsigned char light_blades;
    unsigned char blend_alpha;
    Color base_tint;
    Color rnd_tint;
    Color ambient_push;
    float height;
    float horizontal_scale;
    float x_max_bend;
    float z_max_bend;
    float x_bend_speed;
    float z_bend_speed;
    float draw_distance;
    float fade_distance;
    float fade_width;
    float height_culling;
    float height_culling_fade;
};

// "Rain"
struct RainSettings {
    unsigned int min_drops;
    unsigned int drops_per_box;
    unsigned int rnd_factor;
    unsigned int num_fade_frames;
    float direction_pitch;
    float direction_yaw;
    float drop_length;
    unsigned int drop_width;
    float horizontal_scale;
    float view_distance;
    float falling_speed;
    float wind_factor;
    Color tint_color;

    void RS_setDirection(float pitch, float yaw)
    {
        direction_pitch = pitch;
        direction_yaw = yaw;
    }
};

// How much memory a cutscene gets, in bytes, for the four arguments of CSMemory__ctor; below 0: in the other kind of memory. In a
// list.
struct CutsceneMemory {
    const CutsceneMemory *next;
    int cutscene; // the number that CSPlayer::RS_setScene looks for
    int sizes[4];
};

// The sound comes back from the walls. In the order of the arguments of RS_audioReverbStart.
struct ReverbSettings {
    int is_on;
    float pre_delay;
    float time;
    float coloration;
    float crosstalk;
    float mix;
    float damping;
};

struct TieBombSettings;
struct EnemyMissileSettings;
extern "C" void RS_tieBombSettingsInit(TieBombSettings *settings);
extern "C" void RS_enemyMissileSettingsInit(EnemyMissileSettings *settings);

// What RS_wpnReadRegistry reads from "Weapon_Settings" in the registry. EnemyWeaponSettings__ctor and RS_enemyWeaponSettingsInit call a function for each of
// the two parts, which gives it its standard values.
struct TieBombSettings {
    int damage;
    float radius;

    TieBombSettings() { RS_tieBombSettingsInit(this); }
};

struct EnemyMissileSettings {
    int max_count;
    float accuracy_time; // then they start to lose accuracy
    float accuracy_decay;

    EnemyMissileSettings() { RS_enemyMissileSettingsInit(this); }
};

struct EnemyWeaponSettings {
    TieBombSettings tie_bombs;
    EnemyMissileSettings missiles;

    EnemyWeaponSettings() NAMED(EnemyWeaponSettings__ctor);
};

struct LevelSounds; // audio.h

namespace AUD {

// Has no functions of its own.
struct GAMEAudioBase {
    virtual void RS_addCraftSounds(LevelSounds *sounds) = 0; // adds the groups of the players' and the wingmen's craft
    virtual void RS_loadExtraSongs(LevelSounds *sounds) = 0; // loads the songs that the level needs beside its own ones and adds their groups
    virtual void RS_setMaxVoices() = 0;
    virtual void RS_startSublevelAudio() = 0; // starts the event "sublevelaudio"
    virtual void RS_stopSublevelAudio() = 0; // stops it
    virtual void game_unk_30() = 0; virtual void game_unk_38() = 0; // called when the sounds of the level start, and when they end; no level does anything there
    virtual void RS_startAmbience() = 0; // the sounds in the background, which belong to the part of the level
    virtual void RS_stopAmbience() = 0;
    virtual void game_unk_50() = 0;
};

}

// In GAME::flags; the level's data can set them too. Only those that the levels use.
#define GAME_UNK_1 0x1
#define GAME_DRAWS_PLAYERS_LATE 0x2 // the players' objects are drawn after what is seen through. GAME::RS_update sets this one and GAME_DRAWS_COCKPITS_LATE in every frame
#define GAME_PLAYERS_HIT_EACH_OTHER 0x8 // the shots of a player hurt the others
#define GAME_YWING_HAS_TORPEDOES 0x10 // and not bombs
#define GAME_DRAWS_SKY_FIRST 0x20 // the sky is drawn before everything else, not after what is solid
#define GAME_PLAYERS_GROW 0x40 // the models of the players are drawn bigger the farther away they are
#define GAME_PLAYERS_FADE 0x80 // the objects of the players get DRAW_FADES
#define GAME_WINGMEN_GROW 0x100 // as with GAME_PLAYERS_GROW
#define GAME_UNK_200 0x200
#define GAME_DRAWS_COCKPITS_LATE 0x400 // the cockpits are drawn after what is seen through. With GAME_DRAWS_PLAYERS_LATE, and besides while a player looks out of the cockpit of a TIE fighter
#define GAME_LIGHTS_GLOW 0x800 // the lights of the level have a glow that can be seen
#define GAME_COPIES_ALL_COLORS 0x1000 // RS_levelStart passes it to RS_postFxAllocCopyBuffer
#define GAME_IS_ARCADE 0x2000 // in the level of the arcade games
#define GAME_DRONES_KEEP_SIZE 0x8000 // without it, imperial drones are drawn bigger far away
#define GAME_NO_GROUND_SEARCH 0x10000 // all shadows get SHADOW_NO_GROUND_SEARCH
#define GAME_NO_LEVEL_GLOW 0x20000 // nothing glows by the level's settings; the picture's alpha is only written for a targeting display
#define GAME_SHADOWS_LATE 0x40000 // the volumetric shadows are drawn after the volumetric fog
#define GAME_ONLY_WATER 0x80000
#define GAME_NO_SHADOWS_ON_DECORATIONS 0x100000 // those of a hangar and the like get no shadows thrown on them

// These five are the parts of GAME that RS_gameSettingsInit clears or sets as a whole.
struct TextureLodBiases { // for the textures of materials: what is added to the number of the smaller picture that the graphics chip takes, see RS_materialTextureInit
    float color_bias; // for MATERIAL_USE_COLOR, probably, by its order in the switch
    float unk_4;
    float unk_8;
    float bump_bias;
    float unk_10;
    float unk_14;
    float unk_18;
};

struct GameUnk2A8 { // for an effect: RS_sunGlareUpdate, RS_sunGlareDraw
    Color glare_color; // these four as in include/globals.h
    Color shade_color;
    float glare_angle;
    float shade_angle;
};

// LightTextureSettings::flags: which lights there are.
enum {
    WORLD_LIGHT_TEXTURE = 1, // one that throws a texture
    WORLD_LIGHT_GRADIENT = 2 // one whose color depends on how much a surface faces up or down
};

// The lights of a level that throw a picture on everything, see RS_worldLightsCreate and projected_light.h.
struct LightTextureSettings {
    unsigned char flags; // WORLD_LIGHT_...
    unsigned char motion;
    int modulates_ambient; // PROJECTED_LIGHT_MODULATES_AMBIENT for both lights
    const char *texture;
    const char *texture_2; // or 0
    float scale;
    float slope_x;
    float slope_y;
    float camera_angle;
    Color colors[4]; // of WORLD_LIGHT_GRADIENT, from what faces one way to the other
};

// For the characters on the ground.
struct BotSettings {
    unsigned char bloke_plane_count; // how many AIshared has
    unsigned char unk_1; // for a bot of OBJflock::RS_update
    unsigned char unk_2;
    unsigned char never_run_away;
    unsigned char has_ground_objects; // the ground is not only a landscape: characters look for objects to stand on, too
};

struct SoundSettings {
    float unk_0;
    unsigned char ground_kind; // these two as in include/globals.h
    unsigned char surface;
    unsigned char unk_6; // how sounds in the world are played: 1 leaves something out (RS_soundPlayAtPlace)
    float unk_8; // these thirteen: also for the sound, probably; the first is the speed of sound in meters per second
    float unk_c;
    float unk_10;
    float unk_14;
    float unk_18;
    float unk_1c;
    float unk_20;
    float unk_24;
    float unk_28;
    float unk_2c;
    unsigned char unk_30;
    float unk_34;
    float unk_38;
    int unk_3c;
    unsigned char unk_40;
    ReverbSettings reverb;
    int unk_60;
    int unk_64;
    int unk_68;
    int unk_6c;
    int unk_70;
    int unk_74;
    int unk_78;
};

// How the parts of a level name their files in "lvlBnRef": 20 bytes, probably a SHA-1 checksum. RS_bundlesKeepShared only compares them.
struct FileChecksum {
    unsigned char bytes[20];
};

// "lvlBnRef": which files each part of a level uses, one list behind the other.
struct PartFiles {
    unsigned short count;
    FileChecksum files[1]; // count of them

    const PartFiles *RS_getNext() const { return (const PartFiles *)&files[count]; }
};

struct LevelFiles {
    unsigned short part_count;
    PartFiles parts[1]; // the first one
};

struct BundleManager; // what RS_bundlesKeepShared works on, see data_manager.h
struct ShadingState;
struct TextureManager;
struct TexturePriorities;
struct LevelDataTable;
struct ViewCamera;
struct Viewport;

struct GAME : AUD::GAMEAudioBase, CSGame {
    int unk_4c;
    int vm_page_count; // memory for the game's virtual memory while the level runs, in pages of 4 KB (RS_gameSetVmPages)
    int fifo_size; // of the queue of commands for the graphics chip, in bytes (RS_gfxFifoSetup)
    int texture_buffer_size; // in bytes (RS_texPoolSetBufferSize)
    const char *display_mode; // 0: "game_nrm_1vp" or "game_nrm_2vp"
    unsigned short max_object_count;
    unsigned short object_node_count; // for the lists that these objects are in
    unsigned short object_tree_depth; // these two are for RS_collideInit: how deep the tree of the objects goes, and how many nodes it has
    unsigned short object_tree_node_count;
    unsigned char projected_shadow_alpha; // how dark the shadows are
    unsigned char volumetric_shadow_alpha;
    unsigned char has_shadow_light; // the shadows have a light of their own
    unsigned char uses_shadow_angles; // its direction is shadow_angles, else that of the first light
    unsigned char unk_6c;
    float shadow_distance; // shadows further away are not drawn; 0: 35, or 250 if there is no landscape
    float shadow_camera_distance; // also for the shadows; 0: 90, or 900
    LightAngles shadow_angles;
    int max_mini_shadow_casters; // OLEMAprimShadow::RS_start
    int unk_84;
    int unk_88;
    unsigned char dither_strength; // goes to ShadingState::dither_strength
    unsigned short matrix_count; // RS_meshDrawCreateMatrices makes room for so many matrices
    int frame_memory_size; // of frame_memory, in bytes
    TextureLodBiases texture_lod_biases;
    int max_light_count; // this and light_distance are for RS_lightsInit (light_set.h)
    int first_chip_light; // for RS_chipLightsSetFirstReserved
    float light_distance;
    float normal_bending;
    int light_scale_4;
    LightColor ambient_color;
    unsigned int light_count;
    LightAngles light_angles[4];
    LightColor light_colors[4];
    float laser_light_size; // how far the light of a laser shot reaches; 0: 2, or 30 if there is no landscape
    int max_blinking_lights;
    unsigned char light_set; // these three are light sets of the level itself, see RS_lightSetCreate: "Forest"
    unsigned char decoration_light_set; // "Decoration", only used on Yavin
    unsigned char portal_light_set; // "Portals" in the hangars; 1 while there is none of its own
    unsigned char unk_107[0x108 - 0x107];
    int player_count; // that the level is made for: 1 or 2
    float far_distance; // nothing further away is drawn
    float view_angle; // of the cameras, in degrees
    float cockpit_view_angle; // another one, for some of the player's cameras (PLAYERcameraCockpit::RS_reset)
    unsigned char uses_near_depth; // for RS_renderPass2Scene
    FogSettings fog;
    int layered_fog_flags; // LAYERED_FOG_...
    LayeredFogSettings layered_fogs[2];
    LightMapSettings light_map;
    CameraEffects post_effects;
    BloomSettings bloom;
    GameUnk2A8 unk_2a8;
    ModelSettings models;
    LandscapeSettings *landscape;
    WaterSettings water;
    TileSettings tiles;
    VegetationSettings *vegetation;
    RainSettings *rain;
    GrassSettings grass;
    GrassSettings pebbles; // it has no blades that bend and no tints of its own in the registry
    unsigned char unk_484[0x488 - 0x484];
    // A sun that is a picture in the sky (SkySun).
    float sun_glow_size;
    float sun_disc_size; // together with the glow
    float sun_size; // without it
    float sun_pitch;
    float sun_yaw;
    float sun_distance; // from the camera
    unsigned char sun_glow_alpha;
    unsigned char sun_disc_alpha;
    unsigned char sun_alpha;
    unsigned char unk_4a3;
    LightScattering light_scattering;
    LightTextureSettings light_texture;
    EffectSettings effects;
    EnemyWeaponSettings enemy_weapons;
    BotSettings bots;
    unsigned short texture_counts[5]; // how many textures of 64, 32, 16, 8 and 4 pixels there is room for (RS_preImpostorPoolStartup)
    int portal_flags; // PORTALS_...; these three are for RS_portalsLoad
    int portal_effect_kind;
    int lightmap_block_count; // how much memory the lightmaps get, in units of 1024 bytes
    SoundSettings sound;
    int flags; // GAME_UNK_...
    int is_picture_hidden; // for RS_renderFrame
    int sky_draw_mode; // see Global_800A0908
    int frame; // counts how often RS_update ran
    float time; // how long this part is played already, in seconds
    float unpaused_time; // the same without the time that it was paused
    bool has_no_landscape; // the same as Global_800A0908::has_no_landscape: many objects use other settings then
    int in_space; // these two can be changed by scripts
    int has_gravity;
    int is_on_speeder_bike;
    float player_counter_scale; // how large players far away get, see Global_800A0908
    float wingman_counter_scale;
    const CutsceneMemory *cutscene_memory; // of those cutscenes that need more than usual
    int frame_state;
    unsigned char controllers; // that can be used in the pause screen, one bit for each
    unsigned char unk_6cd[0x6d0 - 0x6cd];
    void *unk_6d0; // memory that GAME::RS_end frees
    void *vm_pages; // what vm_page_count asks for
    // Such as "frontend". It stands in the names of its files (<folder>_lvl/00) and of the texts for its objectives
    // (PauseMenu/Objectives/<folder>/<number>), and the developers' commentary has a piece of speech with it.
    const char *folder;

    GAME() NAMED(GAME__ctor);
    virtual ~GAME() {}
    virtual void RS_overrideDefaults() NAMED(GAME__RS_overrideDefaults);
    virtual void RS_loadFiles();
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused) NAMED(GAME__RS_update);
    virtual void RS_setLights() NAMED(GAME__RS_setLights); // sets up the lights of a level: the shared version
    // Runs at the end of each part of a level: RS_gameMain calls RS_levelStart, which loads the part, then RS_update and RS_setLights
    // while it is played, and this one, RS_freeFiles and RS_end when it is over.
    virtual void RS_free() NAMED(GAME__RS_free); // frees what every level has in a part
    virtual void RS_freeFiles() NAMED(GAME__RS_freeFiles); // removes what belongs to the part of the level
    virtual void RS_end() NAMED(GAME__RS_end); // Frees everything
    virtual void RS_updateCameras(float seconds); // once a frame, also while the pause screen is open (with 0)
    virtual int RS_getNextStep(); // what comes after this part: made from GAMElevel::end_state and next_part
    virtual void RS_setTimeOfDay(); // the training level's version looks at the clock of the console
};

// How a part of a level has ended.
enum {
    LEVEL_END_WON = 0,
    LEVEL_END_LOST = 1,
    LEVEL_END_2 = 2,
    LEVEL_END_CHOSEN = 3, // only LEVEL_frontend: the player has chosen a level
    LEVEL_END_4 = 4,
    LEVEL_END_NOT_YET = 5
};

struct PLAYERconfigEntrySpeederBike;

struct GAMElevel : GAME {
    int part; // which part of the level is played, from 0 on
    int next_part; // -1: none
    int part_count; // -1: not counted yet, see RS_levelGetPartCount
    int is_first_load; // the files of the whole level are not there yet
    int is_first_part;
    int has_players; // the menus and the arcade games have none
    int end_state; // LEVEL_END_...

    GAMElevel() NAMED(GAMElevel__ctor);
    virtual void RS_addCraftSounds(LevelSounds *sounds); virtual void RS_loadExtraSongs(LevelSounds *sounds); virtual void RS_setMaxVoices(); virtual void RS_startSublevelAudio();
    virtual void RS_stopSublevelAudio(); virtual void game_unk_30(); virtual void game_unk_38(); virtual void RS_startAmbience(); virtual void RS_stopAmbience();
    virtual void game_unk_50();
    virtual char *RS_loadPartPack(int number, char *result); // loads the pack of a part of the level, or of a cutscene; result gets its name
    virtual void RS_freePartPack(int number);
    virtual void RS_setResult(int unk_r4, int unk_r5); // OBJplayerVsModeSettings::RS_update calls it when a versus mode is over
    virtual void RS_playHitEffects(Message *message); // something was hit: shows the effect on the level and plays the sound, and in some levels runs the scripts of the hit boxes
    // What a player starts as, a PLAYER::PLAYER_TYPE.
    virtual int RS_getPlayerType(int player) NAMED(GAMElevel__RS_getPlayerType); // asks one of the next ones, unless he has chosen something
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player); // the last argument of RS_playerSetConfig
    virtual int RS_getFirstPlayerType(int player); // in the first part of the level
    virtual void RS_adjustSpeederBike(PLAYERconfigEntrySpeederBike *config); // can change the settings of the speeder bikes for its level, probably
    virtual void RS_overrideDefaults() NAMED(GAMElevel__RS_overrideDefaults);
    virtual void RS_loadFiles() NAMED(GAMElevel__RS_loadFiles); // loads the files of a part, before RS_levelLoad
    virtual void RS_freeFiles() NAMED(GAMElevel__RS_freeFiles); // and frees them
    virtual void RS_end() NAMED(GAMElevel__RS_end);
    virtual int RS_getNextStep() NAMED(GAMElevel__RS_getNextStep);
    virtual void RS_free() NAMED(LEVEL__RS_free);
    virtual void RS_update(float seconds, int is_paused) NAMED(LEVEL__RS_update);
};

struct LEVELbonus : GAMElevel {
    virtual void RS_overrideDefaults() NAMED(LEVELbonus__RS_overrideDefaults);
    virtual void RS_levelStart() NAMED(LEVELbonus__RS_levelStart);
    virtual void RS_playHitEffects(Message *message);
};

struct LEVELcamp : GAMElevel {
    virtual void RS_overrideDefaults() NAMED(LEVELcamp__RS_overrideDefaults);
    virtual void RS_levelStart() NAMED(LEVELcamp__RS_levelStart); // LEVELcamp's,
    virtual void RS_playHitEffects(Message *message);
};

struct LEVELcoop : GAMElevel {
    virtual void RS_overrideDefaults() NAMED(LEVELcoop__RS_overrideDefaults);
    virtual void RS_levelStart() NAMED(LEVELcoop__RS_levelStart);
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_coop_04_Maw : LEVELcoop {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_B_03_Bespin : LEVELbonus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_Training : LEVELcamp {
    static int RS_getNumber();
    static const char *RS_getName();

    float timer_offset; // 0 to 1: how far the timer has moved out of the way of the command cross

    virtual void RS_overrideDefaults();
    virtual void RS_setTimeOfDay();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

// The battle in the background of a level: shots, explosions and smoke that hurt nobody.
struct HARVEYS {
    int is_on; // 0: nothing happens

    HARVEYS() { is_on = 1; }
    virtual void RS_resetBattle(); // after the files of the level have been loaded: resets its counters
    virtual void harveys_unk_10();
    virtual void RS_updateBattle(float seconds);
    virtual int RS_setBattleOn(int is_on) NAMED(HARVEYS__RS_setBattleOn); // shows them or not, probably: with the world during a cutscene
    // A random direction, at least min_angle and at most max_angle (radians) away from an axis of length 1.
    void RS_getRandomDirectionNear(Vec3 *result, const Vec3 *axis, float min_angle, float max_angle) NAMED(HARVEYS__RS_getRandomDirectionNear);
    // A random place around center. distance_range: how much the distance can change in all. min_angle, max_angle: the heading lies between them, in radians.
    void RS_getRandomPlaceAround(Vec3 *result, const Vec3 *center, float distance, float distance_range, float min_angle, float max_angle)
        NAMED(HARVEYS__RS_getRandomPlaceAround);
    // A random place in a box.
    void RS_getRandomPlaceInBox(Vec3 *result, float x_min, float y_min, float z_min, float x_max, float y_max, float z_max)
        NAMED(HARVEYS__RS_getRandomPlaceInBox);
    // The same around the middle of all cameras.
    void RS_getRandomPlaceAroundCameras(Vec3 *result, volatile float distance, float distance_range, float min_height, float max_height,
                                        int above_ground) NAMED(HARVEYS__RS_getRandomPlaceAroundCameras);
    // A random place so far away that no camera is farther from center. The height is that above the ground if above_ground is not 0.
    void RS_getRandomPlaceBeyondCameras(Vec3 *result, float distance, const Vec3 *center, float distance_range, float min_height, float max_height,
                                        int above_ground) NAMED(HARVEYS__RS_getRandomPlaceBeyondCameras);
};

struct HARVEYSralltiir : HARVEYS {
    float laser_timer; // until the next one, in seconds; the other timers, too

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};

// In those with it, unk_8 is not 0 once a player has come near; one bit for each player.
struct HARVEYSexecutor : HARVEYS {
    unsigned char seen_players; // as in HARVEYSbakura
    unsigned char near_players;
    float explosion_timer;
    float laser_timer;

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};
struct HARVEYSyavin : HARVEYS {
    float laser_timer;
    float explosion_timer;
    float smoke_timer;

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};
struct HARVEYSbakura : HARVEYS {
    unsigned char seen_players; // all that have been near its place so far, one bit for each
    unsigned char near_players; // those that are now
    float explosion_timer;
    float laser_timer;

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};
struct HARVEYSfondor : HARVEYS {
    unsigned char seen_players; // as in HARVEYSbakura
    unsigned char near_players;
    float explosion_timer;
    float laser_timer;

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};
struct HARVEYSrazor : HARVEYS {
    unsigned char seen_players; // as in HARVEYSbakura; only the first place counts
    unsigned char near_players; // for the first of its two places
    unsigned char near_players_2; // for the second one
    float explosion_timer; // at the first place
    float explosion_timer_2;

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};
struct HARVEYSbespin : HARVEYS {
    unsigned char seen_players; // those that have been in the area, one bit for each
    float smoke_timer;
    float laser_timer;

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};
struct HARVEYSendor : HARVEYS {
    float ship_explosion_timer; // around the objects that the other timers don't look at
    float explosion_timer; // until the next group of them; not the same time each time
    float laser_timer;

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};
struct HARVEYSds1 : HARVEYS {
    float laser_timer;
    float explosion_timer;

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};
struct HARVEYSw03Water : HARVEYS {
    unsigned char seen_players; // as in HARVEYSbakura
    float smoke_timer;
    float unk_10;
    int last_room;

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};

struct LEVEL_B_06_Executor : LEVELbonus, HARVEYSexecutor {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
};
struct LEVEL_L_01_Yavin : LEVELcamp, HARVEYSyavin {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual void RS_setLights();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_free();
};
struct LEVEL_W_01_Bakura : LEVELcamp, HARVEYSbakura {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_setLights();
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_free();
};
struct LEVEL_W_03_Omega3and4 : LEVELcamp, HARVEYSw03Water {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
};
struct LEVEL_W_04_Omega4 : LEVELcamp {
    static int RS_getNumber();
    static const char *RS_getName();

    LightAngles loaded_light_angles[2]; // the first two of light_angles, as they were when the level was loaded

    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_playHitEffects(Message *message);
};
struct LEVEL_W_05_FondorShipyards : LEVELcamp, HARVEYSfondor {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
};
struct LEVEL_coop_05_Razor : LEVELcoop, HARVEYSrazor {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_free();
};
struct LEVEL_coop_08_Bespin : LEVELcoop, HARVEYSbespin {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
};
struct LEVEL_coop_09_Endor : LEVELcoop, HARVEYSendor {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
};
struct LEVEL_coop_15_Endurance : LEVELcoop, HARVEYSds1 {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
};

// The rain that falls, made as GAME::rain says.
struct FallingRain {
    unsigned char unk_0[0xb0];

    FallingRain(float unk_f1) NAMED(FallingRain__ctor);
    ~FallingRain();
};

struct LEVEL_B_04_Dagobah : LEVELbonus {
    static int RS_getNumber();
    static const char *RS_getName();

    FallingRain *falling_rain;

    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_free();
};
struct LEVEL_L_02_Dantooine : LEVELcamp {
    static int RS_getNumber();
    static const char *RS_getName();

    FallingRain *falling_rain;

    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_adjustSpeederBike(PLAYERconfigEntrySpeederBike *config);
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_free();
};
struct LEVEL_coop_07_Academy : LEVELcoop {
    static int RS_getNumber();
    static const char *RS_getName();

    FallingRain *falling_rain;

    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual int RS_getNextStep();
    virtual void RS_free();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

// The snow that the wind blows over the ground in the first part of Hoth, see RS_hothUpdateSnowFog.
struct HothFog {
    unsigned char is_new; // starts again from the settings of the level
    unsigned char has_no_height; // the height of the ground starts again
    float gust_time;
    float pause; // until the next gust, in seconds
    float gust_length;
    float gust_strength;
    float blizzard; // on a tauntaun the fog fills everything after 10 seconds: 0 to 1
    float height_sum; // of the ground below the player
    float height_count;
    FogMove move; // from here on the settings of the level
    unsigned char max_intensity;
    float strength_top_down;
    float top_level;
    float bottom_level;
};
struct HARVEYShoth : HARVEYS {
    float laser_timer;
    float explosion_timer;
    HothFog snow_fog; // the wind blows it over the ground

    virtual void RS_resetBattle();
    virtual void RS_updateBattle(float seconds);
};
struct LEVEL_L_06_Hoth : LEVELcamp, HARVEYShoth {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual void RS_update(float seconds, int is_paused);
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};
struct LEVEL_coop_01_DS1 : LEVELcoop, HARVEYSds1 {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_free();
};
struct LEVEL_coop_10_DS2 : LEVELcoop, HARVEYSds1 {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPlayerType(int player);
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_free();
};

struct LEVEL_L_03_Ralltiir : LEVELcamp, HARVEYSralltiir {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

struct SKYgeneric;
struct L3Dobject;

// In LightSet::flags and LightSetOptions::flags.
enum { LIGHT_SET_HAS_MAPS = 1, LIGHT_SET_SCALE_2 = 2, LIGHT_SET_OVERBRIGHT = 4, LIGHT_SET_BENDS_NORMALS = 8 };

// How a light set is made (0x20 bytes). RS_lightSetCreate uses standard values if it gets none.
struct LightSetOptions {
    unsigned char flags;
    LightColor ambient_color;
    unsigned char unk_5[0x8 - 0x5];
    float anisotropic_angle;
    float anisotropic_width;
    unsigned char anisotropic_diffuse_atten;
    unsigned char unk_11[0x14 - 0x11];
    float rim_angle;
    unsigned char rim_diffuse_atten;
    unsigned char rim_intensity;
    unsigned char unk_1a[0x1c - 0x1a];
    float normal_bending;
};

// How a level is played: alone, or by two players together.
struct LevelMode {
    int is_coop; // two players play the level together. Each kind of level sets it when it starts; the hangar plays "mus_hangar_coop" for it
    unsigned char unk_4[0x194 - 0x4];
};

extern "C" {

extern LevelMode level_mode;

// What RS_levelCreate does.
enum {
    LEVEL_CREATE_NUMBER = 0, // makes the level with this number
    LEVEL_CREATE_NAME = 1, // ... with this name
    LEVEL_CREATE_FOLDER = 2, // ... whose files are in this entry of level_folders
    LEVEL_GET_NAME = 3, // returns the name of the level with this number, a const char *
    LEVEL_GET_NUMBER = 4, // puts the number of the level with this name into *result
    LEVEL_COMPARE_NAME = 5 // only compares the names and returns 0
};
// All about the levels in one place; action is one of these. part: the part of a new level that is loaded first, from 0 on.
void *RS_levelCreate(int action, int folder, int number, const char *name, int part, int *result);
extern int current_level_number; // the number of the level that it made last
extern char test_unknown_level_name[64]; // the name of LEVELtestUnknown: the last one that belonged to no other level
void RS_levelSetNextPart(GAMElevel *level, int part); // sets GAMElevel::next_part

// Finds the lights of a light set for a view that shine from far away, at most max_count; returns how many there are.
int RS_lightsFindDirectional(int light_set, int view, int max_count, Vec3 *directions, Color *colors, int only_main);
int RS_lightSetCreate(const char *name, const LightSetOptions *options); // makes one; options can be 0
void RS_lightSetFree(unsigned char light_set);
void RS_lightSetUse(int light_set); // things that are drawn from now on get their light from it.
void RS_lightSetSetAmbientColor(int light_set, const LightColor *color); // the color of what no light reaches
void RS_lightAddDirectional(int light_set, int flags, const LightColor *color, const Vec3 *direction, int view);
extern LightColor pause_ambient_color; // the light on the pause screen
extern LightColor pause_lamp_color; // of the lamp that goes around there
void RS_gamehubRequestEnd(int keeps_brightness); // the level ends; keeps_brightness: the picture does not fade

extern unsigned char academy_first_part; // which part LEVEL_coop_07_Academy starts with, 0 or 1; more: by the clock
extern int chosen_player_types[2]; // for each player, 50 at the start of a level; probably the craft chosen in the hangar
extern int level_player_types[2]; // what each player starts as, a PLAYER::PLAYER_TYPE; PLAYER_TYPE_COUNT: there is no such player

void RS_playerForgetStates(int forgets_types); // forgets what is kept of the players for the next part of a level

extern GAMElevel *current_level; // the level that is played
void RS_levelSetPlayerType(GAMElevel *level, int player, int type); // what the player starts as in the next part
void RS_levelGoToPart(GAMElevel *level, int part, int runs_scripts); // goes on with another part of the level
void RS_registryLoadEnvironment(GAME *game); // reads what the registry of the level says about its surroundings
void RS_wpnReadRegistry(); // and about the weapons, into the level that is played
void RS_gameCreateLandscapeSettings(GAME *game); // allocates its landscape settings
void RS_gameCreateVegetationSettings(GAME *game); // its vegetation settings
void RS_gameCreateRainSettings(GAME *game); // its rain settings

int RS_fxGetLevel(int *part); // the number of the level that the effects were set up for, and which part of it: like RS_levelHistoryGet with index 0, probably

// The level that is loaded next: the first three arguments of RS_levelCreate and one more.
extern int next_level_action;
extern int next_level_folder;
extern int next_level_number;
extern int next_level_part;
extern const char next_level_name[]; // its name

// The levels whose files are on the disc.
struct LevelFolder {
    const char *name; // "%s_lvl"
    unsigned char unk_4[0x8 - 0x4];
    int number; // of the level, as for RS_levelCreate
    unsigned char part_count;
};
extern LevelFolder *level_folders;
extern int level_folder_count; // how many there are

// The last 8 levels that were played, one entry for each part that was loaded: 0 is the current one, 1 the one before.
// GAMElevel::RS_overrideDefaults moves them all up by one place and writes the new one. RS_levelHistoryGet gives them.
#define LEVEL_HISTORY_COUNT 8
extern int level_history_numbers[LEVEL_HISTORY_COUNT]; // the numbers of the levels, as for RS_levelCreate
extern unsigned char level_history_parts[LEVEL_HISTORY_COUNT]; // which part of the level it was

int RS_levelGetPartCount(GAMElevel *level); // how many parts it has, -1: it isn't on the disc
int RS_hangarGetTakenCraft(int player); // the PLAYER::PLAYER_TYPE of the craft that he took in the hangar, 50: none
int RS_frontendComesAfterLevel(); // returns whether something is set in the game with several rounds, see RS_frontendGetVersusGame
int RS_gsysProbeResource(const char *file, int id); // whether the file is there, in the package with this id or in any (0): 1: it is a file, 2: a folder, else 0
void RS_effectSettingsInit(EffectSettings *settings); // sets them to their standard values
void RS_gameSettingsInit(GAME *game); // the same for all settings of a level, before the level sets its own (RS_overrideDefaults)
void RS_levelStart(GAME *game); // GAME's version: sets up everything for a part of a level
// These get other parts of the game ready for a new level. They are here because only RS_levelStart calls them.
void RS_texturePrioritiesReset(TexturePriorities *priorities);
void RS_texPoolSetBufferSize(unsigned int size);
void RS_gamehubReset();
int RS_renderGetCopyHeight();
void RS_postFxAllocCopyBuffer(int width, int height, int has_three_bytes);
void RS_gfxFifoSetup(int size);
void RS_postInstancesClear();
void RS_volumetricFogsInit();
void RS_shadingSetLightSettings(ShadingState *renderer, const LightMapSettings *settings, int light_scale_4, float normal_bending);
void RS_meshDrawCreateMatrices(unsigned short matrix_count);
int RS_landscapeFileHasWater(); // returns whether the level has ground with water
void RS_modelsStartLevel(const ModelSettings *settings);
int RS_objectTableInit(int object_count, int node_count);
int RS_collideInit(int max_depth, int node_count); // returns 1
void RS_shadingLoadShineTextures(ShadingState *renderer);
void RS_shadingCreateEnvironmentMap(ShadingState *renderer);
void RS_postFxReset();
void RS_frameMemoryCreate(int size); // makes the frame memory, frame_memory
// The same, only for RS_levelLoad and the functions before it.
void RS_playerManagerCreate(int player_count, int keeps_records);
void RS_preImpostorPoolStartup(const unsigned short *texture_counts);
void RS_cameraManagerCreate();
void RS_levelInitShadows(GAMElevel *level);
void RS_worldLightsCreate(const LightTextureSettings *settings); // makes the lights of the level that throw a picture
int RS_worldDummyCreate(void);
void RS_landscapeLoad(LandscapeSettings *landscape, WaterSettings *water, int is_only_water);
void RS_vegetationInit(LevelDataTable *table, GAME *game); // makes the vegetation; can write to the table (RS_placedPlantsListModels)
void RS_vegTypesInit();
void RS_portalsLoad(int flags, int effect_kind, int light_set, int lightmap_block_count);
void RS_landscapeCacheUpdate(int view, const Vec3 *place);
void RS_bloomStartup(BloomSettings *settings, unsigned char *pixels); // starts the glow (GlowPass)
void RS_fxInit(const EffectSettings *settings);
void RS_placedEffectsInit();
void RS_hangarPlacePlayers(); // when a hangar starts
void RS_aiLevelStart();
void RS_aiLevelLoaded();
void RS_volumetricShadowsInit(); // gets the shadows ready, when the game starts
void RS_volumetricShadowsLoad(const unsigned char *volumetric_shadow_alpha);
// Keeps those of the first files that are also among the second ones. Returns how many they are.
int RS_bundlesKeepShared(BundleManager *bundles, unsigned int old_count, const FileChecksum *old_files, unsigned int new_count, const FileChecksum *new_files);
void RS_bundlesMoveKept(BundleManager *bundles); // frees the others, probably
extern TextureLodBiases lod_biases; // that is used now
void RS_lodBiasesSet(const TextureLodBiases *biases); // copies it
TextureLodBiases *RS_lodBiasesGet(); // returns the one that is used
void RS_savedValuesClear();
void RS_gameSetVmPages(GAME *game, int page_count);
void RS_playerModelsInit();
// These free what the last part of a level had, for GAME::RS_free and GAME::RS_end.
int RS_objectRemoveAll();
void RS_shadingEmptyTextureCache(ShadingState *renderer);
void RS_shadingFreeEnvironmentMap(ShadingState *renderer);
void RS_shadingFreeShineTextures(ShadingState *renderer);
void RS_volumetricFogsFree();
void RS_postFxFreeCopyBuffer();
void RS_frameMemoryFree();
int RS_collideFree();
// These free what a part of a level has, for GAMElevel::RS_free.
void RS_audioEndLevel();
void RS_eventsEndAll();
void RS_volumetricShadowsFree();
void RS_vegTypesFree();
void RS_vegetationFree();
void RS_landscapeFree();
void RS_portalsFree();
void RS_worldLightsFree(); // the lights of RS_worldLightsCreate
void RS_bloomShutdown();
void RS_postInstancesFreeTexture();
void RS_worldDummyRemove(); // the asteroids' too, probably
void RS_playerManagerFree();
void RS_cameraManagerFree();
void RS_placedEffectsFree();
void RS_fxFree();
void RS_levelDataFree();
void RS_aiLevelEnd();
int RS_objectTableFree();
void RS_modelsEndLevel();
void RS_meshDrawFreeMatrices();
void RS_preImpostorPoolShutdown();
void RS_gfxFifoFree();
void RS_portalsAddFlashLights();
int RS_vmRemovePool(void *pages); // takes that memory back; returns 0 if it can't
int RS_vmAddPool(void *memory, int size); // gives memory to the virtual memory; returns how many pages that makes

// For GAME::RS_update.
void RS_texMgrUpdateBlending(TextureManager *textures, float seconds);
int RS_postInstancesWereDrawn();
int RS_screenTintsAreVisible();
// And these for RS_gameSettingsInit: each gives some settings of a level their standard values.
void RS_waterSettingsSetDefaults(WaterSettings *settings);
void RS_enemyWeaponSettingsInit(EnemyWeaponSettings *settings);
void RS_botSettingsInit(BotSettings *settings);
void RS_playerResetStartSettings(); // what the players start with
void RS_shadowsSetSettings(float distance, float camera_distance, unsigned char alpha, const LightAngles *angles); // sets up the shadows; angles 0: no light of their own
void RS_gamehubSetBlack();
void RS_levelObjectsUpdate(int frame); // RS_levelObjectsRemoveFar goes through another one of its four lists in each frame

int RS_levelGetPart(GAMElevel *level); // gives a number that stands in the names of its texture files

// Makes the sky as l3d_obj says, or as the first sky in the level's data if that is 0. Returns 0 if there is none. name may be 0.
SKYgeneric *RS_skyCreate(L3Dobject *l3d_obj, const char *name);
void RS_levelLoad(GAMElevel *level);
extern GAMElevel *arcade_level; // the level of the arcade games while it is on, else 0
void RS_omega3SetCorridorSounds(LEVEL_W_03_Omega3and4 *level, int unk_r4);
void RS_lightAnglesToDirection(Vec3 *direction, const LightAngles *angles);
void RS_renderingComputeDynamicRimLighting(const Vec3 *light_direction, const Vec3 *view_direction); // sets a color value by the angle between the two
void RS_omega3PlayFlybySounds(LEVEL_W_03_Omega3and4 *level);
int RS_hitBoxesRunScripts(Message *message); // runs the scripts of a level for what was hit, by its place.
void RS_e3EndorLoad(GAMElevel *level); // these three load the parts of LEVEL_TEST_E3_All
void RS_e3HothLoad(GAMElevel *level);
void RS_e3ThirdPartLoad(GAMElevel *level);
void RS_e3EndorFree(GAMElevel *level); // the end of its first part, see GAME::RS_start
// For LEVEL_coop_10_DS2: makes the ball of the shields, if the part has one, frees it, and draws the objects of GRP_FX_POST_ORTHOGONAL_RENDER, as a pass of the renderer.
void RS_ds2ShieldMakeBall();
void RS_ds2ShieldFreeBall();
void RS_deathStar2DrawEffects(int view, Viewport *viewport, ViewCamera *camera);
void RS_hothUpdateSnowFog(LEVEL_L_06_Hoth *level, float seconds, int is_paused); // the blowing snow on Hoth
void RS_e3EndorSetLights(GAMElevel *level); // sets up the lights of its first part
extern int hangar_taken_craft[2]; // what each player took in the hangar, a PLAYER::PLAYER_TYPE
extern int hangar_level; // for which level, by its number
// The craft that stand in a hangar: three lists of a PLAYER::PLAYER_TYPE, ended by PLAYER_TYPE_COUNT. RS_hangarListCampaignCraft fills the first one.
#define HANGAR_CRAFT_MAX 64
extern unsigned char hangar_shown_craft[HANGAR_CRAFT_MAX + 1];
extern unsigned char hangar_unlocked_craft[HANGAR_CRAFT_MAX + 1];
extern unsigned char hangar_offered_craft[HANGAR_CRAFT_MAX + 1];
extern unsigned char hangar_player_types[2]; // what each player starts as in the hangar; the second one is PLAYER_TYPE_COUNT if he is alone
extern const LightColor yavin_hangar_ambient_color; // these three are for the hangar of Yavin; this one is for what no light reaches
extern const LightColor yavin_hangar_light_color;
extern const LightColor yavin_hangar_opposite_light_color;
extern const LightColor imperial_hangar_ambient_color; // the same in the Imperial hangar before the picture changes, and then
extern const LightColor imperial_hangar_changed_ambient_color;
extern const LightColor calamari_hangar_ambient_color; // the same in the hangar of the Calamari

// GAME::RS_overrideDefaults of the base classes: the settings that their levels share.
void RS_fxSetLevel(int number, int part); // tells the effects which level and part they are for

extern const CutsceneMemory hoth_cutscene_memory;
extern const CutsceneMemory han_start_cutscene_memory;
extern const CutsceneMemory han_second_cutscene_memory;
extern const CutsceneMemory yavin_last_cutscene_memory;
extern const CutsceneMemory dantooine_start_cutscene_memory;
extern const CutsceneMemory dantooine_second_cutscene_memory;
extern const CutsceneMemory dantooine_third_cutscene_memory;
extern const CutsceneMemory ralltiir_second_cutscene_memory;
extern const CutsceneMemory ralltiir_part2_second_cutscene_memory;
extern const CutsceneMemory ralltiir_part2_start_cutscene_memory;
extern const CutsceneMemory omega4_third_cutscene_memory;
extern const CutsceneMemory omega4_second_cutscene_memory;
extern const CutsceneMemory omega4_start_cutscene_memory;
extern const CutsceneMemory coop_kothlis_cutscene_memory;
extern const CutsceneMemory coop_death_star_cutscene_memory;

}

#endif
