#ifndef CUTSCENE_H
#define CUTSCENE_H

#include "common.h"
#include "cutscene/cs_game.h"
#include "level_data/level_data.h"
#include "objects/object.h"
#include "shading/light_scattering.h"
#include "models/model.h"
#include "shading/texture_priority.h"

struct CSObjServices;
struct L3Dobject;
struct CSPlayer;
struct CSLightList;
struct CSScene;
struct CSCameraSetInfo;
struct CSRTEventHandler;
struct CSVFXprojection;
struct L3Dobject;
struct OBJcredits;
struct OBJcsGeneric;
struct R3Object;
struct OBJscroller;
struct Transform;
struct View;

// Kinds of events: RS_csrtEventDispatch does something else for each of them.
enum {
    CUTEVENT_TYPE_None = 0,
    CUTEVENT_TYPE_introStarwarsScroller = 1, // always with the first text
    CUTEVENT_TYPE_extroStarwarsScroller = 2, // the credits
    CUTEVENT_TYPE_screenFlash = 3,
    CUTEVENT_TYPE_destroyObject = 6,
    CUTEVENT_TYPE_fxExplosion = 9,
    CUTEVENT_TYPE_towcableAttach = 10, // these two from the list as well: the cable of a snowspeeder
    CUTEVENT_TYPE_towcableDetach = 11,
    CUTEVENT_TYPE_lodBias = 12,
    CUTEVENT_TYPE_layeredFog = 13,
    CUTEVENT_TYPE_videoPrepare = 14,
    CUTEVENT_TYPE_videoBegin = 15,
    CUTEVENT_TYPE_shadowLODHighest = 16,
    CUTEVENT_TYPE_fadeScreen = 17,
    CUTEVENT_TYPE_fxSmokeEmitter = 18, // nothing but a message for the programmers is left of it
    CUTEVENT_TYPE_throwShadow = 0x8000,
    CUTEVENT_TYPE_useLevelLights = 0x8001,
    CUTEVENT_TYPE_lightSabre = 0x8002,
    CUTEVENT_TYPE_atmosphereCrashSmoke = 0x8003,
    CUTEVENT_TYPE_sparkExplo = 0x8004,
    CUTEVENT_TYPE_plumeExplo = 0x8005,
    CUTEVENT_TYPE_atmosphereBurnSmoke = 0x8007,
    CUTEVENT_TYPE_enableDepthOfField = 0x8008,
    CUTEVENT_TYPE_enableMotionBlur = 0x8009,
    CUTEVENT_TYPE_harveyExplosion = 0x800a,
    CUTEVENT_TYPE_dust = 0x800b,
    CUTEVENT_TYPE_layeredGroundFog = 0x800c,
    CUTEVENT_TYPE_flashScreen = 0x800e,
    CUTEVENT_TYPE_overExposure = 0x800f,
    CUTEVENT_TYPE_colorCorrection = 0x8010,
    CUTEVENT_TYPE_videoOverlayFX = 0x8011,
    CUTEVENT_TYPE_treeDensityOverwrite = 0x8012,
    CUTEVENT_TYPE_screenBrightness = 0x8013,
    CUTEVENT_TYPE_setWorldDrawEnable = 0x8014,
    CUTEVENT_TYPE_setSkyDrawMode = 0x8015,
    CUTEVENT_TYPE_setLODBias = 0x8016, // RS_csrtEventDispatch only passes this one and the next on to an object
    CUTEVENT_TYPE_useHighestShadowLOD = 0x8017,
    CUTEVENT_TYPE_deactivateCutsceneObject = 0x8018,
    CUTEVENT_TYPE_setSpaceDebrisMode = 0x801b,
    CUTEVENT_TYPE_fireCraftWeapon = 0x801c,
    CUTEVENT_TYPE_lightScattering = 0x801d,
    CUTEVENT_TYPE_levelSmokeEffects = 0x801e,
    CUTEVENT_TYPE_starwarsScroller = 0x801f, // the event says which text
    CUTEVENT_TYPE_videoMode = 0x8020,
    CUTEVENT_TYPE_controlDoor = 0x8021, // the event says whether to open it
    CUTEVENT_TYPE_setSpace = 0x8023, // not in the list
    CUTEVENT_TYPE_setFog = 0x8024,
    CUTEVENT_TYPE_vfxWater = 0x8026,
    CUTEVENT_TYPE_atmosphereCrashSmokeExtended = 0x8027,
    CUTEVENT_TYPE_lightScatteringEx = 0x802a,
    CUTEVENT_TYPE_useCutsceneLights = 0x802c,
    CUTEVENT_TYPE_fadeProjectors = 0x802e,
    CUTEVENT_TYPE_waterPlane = 0x802f,
    CUTEVENT_TYPE_fondorStation = 0x8030, // moves the doors of a shield station over Fondor (OBJfondorShieldStation::RS_csSendEvent)
    CUTEVENT_TYPE_forceTwoXLighting = 0x8033,
    CUTEVENT_TYPE_setAtatFallStyle = 0x802b, // the event says which one
    CUTEVENT_TYPE_resetCloth = 0x802d, // Leia's as a slave, and Darth Vader's cape
    CUTEVENT_TYPE_blowUpAtatHead = 0x8031,
    CUTEVENT_TYPE_destroyHothGenerator = 0x8032,
    CUTEVENT_TYPE_keepObjectOnGround = 0x801a,
    // Not in the list.
    CUTSCENE_MAKE_IMPOSTOR = 0x800d, // makes or frees the impostor of the object's model
    CUTSCENE_FOOTSTEP = 0x8022, // of a walker: leaves a footprint and plays its sound
    CUTSCENE_WEAPON_TYPE = 0x8025, // a character gets another weapon
    CUTSCENE_FAR_SHADOW = 0x8028, // the object throws a shadow, without much detail
    CUTSCENE_ION_SPARKS = 0x8029, // ion sparks over the object, or not any more
    CUTSCENE_SOUND = 0xfffe,
    CUTSCENE_LASER = 0xffff
};

// When something happens in a cutscene.
struct CSEventTime {
    float start;
    float end;
};

struct CSEventTimes {
    unsigned int count;
    CSEventTime times[1]; // the real length is count
};

// An event in the file of a cutscene.
struct CSEvent {
    unsigned short type;
    unsigned short node; // the part of the cutscene's model that it is about: a place, a light or a camera
    const CSEventTimes *times;
    int name_offset; // in the texts of the cutscene's animation
    int values_offset; // from the start of the animation's values
};

// CSRTChannel::state, and what an object returns for an event that it gets.
enum {
    CS_EVENT_OFF = 0,
    CS_EVENT_ON = 1, // done until it is over
    CS_EVENT_CHANGES = 2, // is sent again in every frame, because its values can change
    CS_EVENT_UNUSED = 3, // nobody has a use for it
    CS_EVENT_KEEP_STATE = 4 // the state stays as it is
};

// What RS_csrtEventDispatch is called for.
enum { CS_EVENT_STARTS, CS_EVENT_ENDS, CS_EVENT_GOES_ON };

// What RS_csrtEventDispatch hands on.
struct CSEventMessage {
    unsigned short type;
    unsigned short unk_2;
    unsigned short node;
    unsigned char is_on;
    const void *values;
};

// An event of a cutscene that is played.
struct CSRTChannel {
    const CSEvent *event;
    const void *values; // as they are now; another struct for each type of event
    unsigned char is_on; // the time is between the start and the end
    unsigned char was_on;
    int actor_handle; // the object that the event is for, or -1
    unsigned short actor_node;
    float time;
    unsigned int state; // CS_EVENT_...
    CSRTEventHandler *first_handler;
    CSPlayer *cutscene;
    const char *name; // or 0

    // Whether the event is on now. The end is compared with the time of the last frame, so that also a short event is not missed.
    unsigned char RS_happens(float new_time) const
    {
        const CSEventTimes *times = event->times;

        for (unsigned int i = 0; i < times->count; i++) {
            if (new_time >= times->times[i].start && time <= times->times[i].end)
                return 1;
        }
        return 0;
    }

    ~CSRTChannel();
};

// Something that goes on for a while after an event of a cutscene.
struct CSRTEventHandler {
    CSRTEventHandler *next;
    CSRTEventHandler *previous;
    CSRTChannel *channel;

    CSRTEventHandler(CSRTChannel *channel) NAMED(CSRTEventHandler__ctor); // the channel's first one from now on
    virtual ~CSRTEventHandler();
    virtual int RS_update(float seconds); // returns 0 when it is over
};

// CSRTChannel::values of the depth of field and of the motion blur.
struct CSBlurValues {
    float unk_0;
    float unk_4;
};

// CSRTChannel::values of a color from 0 to 255: of the overexposure, the color correction (without alpha) and the flash.
struct CSColorValues {
    int r;
    int g;
    int b;
    int a;
    float seconds; // only the flash has it: how long it takes to fade
};

// How the fog that lies on the ground looks for a camera.
struct CSGroundFog {
    unsigned char max_intensity;
    float near_distance;
    float far_distance;
    float top_level;
    float bottom_level;
    Color color;
};

// CSEventMessage::values of CUTEVENT_TYPE_throwShadow.
struct CSShadowValues {
    int is_on;
    int is_kind_40; // it throws the shadow 0x40 (R3Object::shadow_flags) instead of the shadow 1
};

// The same of CUTEVENT_TYPE_fireCraftWeapon.
struct CSFireWeaponValues {
    int weapon; // 1 and 2: these, else the first
    int fire_mode; // see WPNCtrlLaser::RS_setFireMode
};

// Events with one number that is not whole.
struct CSFloatValues {
    float number;
};

// CSRTChannel::values of CUTEVENT_TYPE_layeredGroundFog: what CSGroundFog gets.
struct CSGroundFogValues {
    int max_intensity;
    float near_distance;
    float far_distance;
    float top_level;
    float bottom_level;
    int r;
    int g;
    int b;
};

// CSRTChannel::values of CUTEVENT_TYPE_fadeProjectors.
struct CSProjectorValues {
    float target; // probably how bright
    float seconds;
};

// CSRTChannel::values of events that only have a number: the density of the trees, a mode, or whether something is on.
struct CSNumberValues {
    int number;
};

// CSRTChannel::values of CUTEVENT_TYPE_layeredFog, the older kind of CUTEVENT_TYPE_layeredGroundFog.
struct CSLayeredFogValues {
    float top_level; // becomes a number of CSGroundFogValues
    float bottom_level;
    float near_distance;
    float far_distance;
    int r;
    int g;
    int b;
};

// CSRTChannel::values of CUTEVENT_TYPE_setSpace.
struct CSSpaceValues {
    int is_in_space;
    int has_gravity;
};

// CSRTChannel::values of CUTEVENT_TYPE_setFog.
struct CSFogValues {
    int is_new; // 0: no fog
    int type;
    float start;
    float end;
    float r; // from 0 to 1
    float g;
    float b;
    float a;
};

// CSRTChannel::values of CUTEVENT_TYPE_lightScatteringEx: what LightScattering gets, each byte of it as an int.
struct CSLightScatteringValues {
    int is_old; // the level's own one again
    int is_on;
    int unk_8;
    float unk_c[22];
    int unk_64;
    int unk_68;
    float unk_6c[3];
    int unk_78[18]; // mostly colors
    float unk_c0;
};

// Kinds of explosions. The second and third are puffs of the same smoke.
enum { CS_EXPLOSION, CS_EXPLOSION_WHITE_SMOKE, CS_EXPLOSION_SMOKE, CS_EXPLOSION_FLASH };

// CSRTChannel::values of CUTEVENT_TYPE_harveyExplosion.
struct CSExplosionValues {
    int kind;
    float size;
    float speed; // for smoke how long it stays, in units of 15 seconds
};

// CSRTChannel::values of the event that fires a laser. The place is where its event says.
struct CSLaserFireValues {
    float r; // these three say which of the game's lasers it is: the one that comes closest
    float g;
    float b;
    float speed;
    float unk_10; // see LaserShot
    float unk_14;
    float speed_factor;
    int unk_1c[3];
    float unk_28; // the flash has no size without these two
    float unk_2c;
    float unk_30;
};

// CSEventMessage::values of CUTEVENT_TYPE_fxExplosion.
struct CSExploValues {
    float first_diameter;
    float last_diameter;
    float speed;
};

// CSRTChannel::values of CUTEVENT_TYPE_sparkExplo.
struct CSSparkValues {
    float size;
};

// CSRTChannel::values of a sound or an effect. Speech is without one of the three beginnings that RS_csrtAudioEventStart knows.
struct CSSoundValues {
    unsigned char unk_0[0x20];
    union {
        char name[0x20];
        unsigned int name_words[8]; // the same, four letters each
    };
};

// CSRTChannel::values of CUTEVENT_TYPE_dust.
struct CSDustValues {
    int r;
    int g;
    int b;
    int a;
    float density; // how many puffs in a cube of 1/16
    float width; // of the box that they start in
    float length;
    float height;
    float speed; // upwards
    float size;
    float life_time;
};

struct CSRTDepthOfFieldEventHandler : CSRTEventHandler {
    CSRTDepthOfFieldEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTDepthOfFieldEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTDepthOfFieldEventHandler__RS_update);
};

struct CSRTMotionBlurEventHandler : CSRTEventHandler {
    CSRTMotionBlurEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTMotionBlurEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTMotionBlurEventHandler__RS_update);
};

struct CSRTLayeredGroundFogEventHandler : CSRTEventHandler {
    CSRTLayeredGroundFogEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTLayeredGroundFogEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTLayeredGroundFogEventHandler__RS_update);
};

struct CSRTOverExposureEventHandler : CSRTEventHandler {
    CSRTOverExposureEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTOverExposureEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTOverExposureEventHandler__RS_update);
};

struct CSRTColorCorrectionEventHandler : CSRTEventHandler {
    CSRTColorCorrectionEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTColorCorrectionEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTColorCorrectionEventHandler__RS_update);
};

struct CSRTScreenBrightnessEventHandler : CSRTEventHandler {
    CSRTScreenBrightnessEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTScreenBrightnessEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTScreenBrightnessEventHandler__RS_update);
};

struct CSRTFireCraftWeaponEventHandler : CSRTEventHandler {
    int unk_10; // nothing sets it

    CSRTFireCraftWeaponEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTFireCraftWeaponEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTFireCraftWeaponEventHandler__RS_update);
};

struct CSRTBurnSmokeEventHandler : CSRTEventHandler {
    float smoke_wait; // until the next smoke

    CSRTBurnSmokeEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTBurnSmokeEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTBurnSmokeEventHandler__RS_update);
};

struct CSRTLaserFireEventHandler : CSRTEventHandler {
    int shot_handle; // of its laser, or -1

    CSRTLaserFireEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTLaserFireEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTLaserFireEventHandler__RS_update);
};

struct CSRTPlumeExplosionEventHandler : CSRTEventHandler {
    int explosion_handle; // its OBJplumeExplo, or -1

    CSRTPlumeExplosionEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTPlumeExplosionEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTPlumeExplosionEventHandler__RS_update);
};

// CSRTChannel::values of a light saber.
struct CSLightSaberValues {
    float width;
    float length;
    int unk_8;
    float unk_c;
};

struct CSRTLightSaberEventHandler : CSRTEventHandler {
    int saber_handle; // its WPNLightSaber, or -1

    CSRTLightSaberEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTLightSaberEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTLightSaberEventHandler__RS_update);
};

// CSRTChannel::values of CUTEVENT_TYPE_videoOverlayFX.
struct CSVideoOverlayValues {
    int bright_r; // see CSVFXprojection
    int bright_g;
    int bright_b;
    int bright_a;
    int tint_r;
    int tint_g;
    int tint_b;
};

struct CSRTVideoOverlayEventHandler : CSRTEventHandler {
    CSVFXprojection *projection;
    unsigned char frames_left; // until it is over, after the end of the event
    unsigned char is_shown; // the cutscene's cameras have projection

    CSRTVideoOverlayEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTVideoOverlayEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTVideoOverlayEventHandler__RS_update);
};

// CSRTChannel::values of CUTEVENT_TYPE_starwarsScroller.
struct CSScrollerValues {
    int is_rebel_strike; // 1: the text "Scrollers/SWScrollerR3", otherwise "Scrollers/SWScroller"
};

struct CSRTStarwarsScrollerEventHandler : CSRTEventHandler {
    int scroller_handle; // its OBJscroller, or -1
    float opacity;

    CSRTStarwarsScrollerEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel), scroller_handle(-1), opacity(1.0f) {}
    virtual ~CSRTStarwarsScrollerEventHandler();
    virtual int RS_update(float seconds);
};

struct CSRTCreditsScrollerEventHandler : CSRTEventHandler {
    int credits_handle; // its OBJcredits, or -1
    float unk_14; // 1

    CSRTCreditsScrollerEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel), credits_handle(-1), unk_14(1.0f) {}
    virtual ~CSRTCreditsScrollerEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTCreditsScrollerEventHandler__RS_update);
};

// The water of the landscape is not shown until the event is over, probably.
struct CSRTWaterPlane : CSRTEventHandler {
    int old_unk_188; // that of the landscape

    CSRTWaterPlane(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTWaterPlane();
    virtual int RS_update(float seconds) NAMED(CSRTWaterPlane__RS_update);
};

// A color of the smoke in the file of a cutscene, 0 to 1. Green and blue have changed places, as y and z do in some modelling programs.
struct CSSmokeColor {
    float r;
    float b;
    float g;
    float a;
};

// CSRTChannel::values of CUTEVENT_TYPE_atmosphereCrashSmoke; see CrashSmokeParams.
struct CSCrashSmokeValues {
    float life_time;
    float size;
    float size_random;
    float growth;
    float frame_speed;
    float frame_speed_random;
    int unk_18;
    CSSmokeColor colors[5];
};

// The smoke of something that crashes. Only the first two colors are used.
struct CSRTSmokeTrailEventHandler : CSRTEventHandler {
    float life_time;
    float size;
    float size_random;
    float growth;
    float frame_speed;
    float frame_speed_random;
    int unk_28;
    Color colors[5];
    int smoke_handle; // or -1

    CSRTSmokeTrailEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTSmokeTrailEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTSmokeTrailEventHandler__RS_update);
};

struct CSRTSparkExplosionEventHandler : CSRTEventHandler {
    int effect_handle; // or -1; nothing sets another value

    CSRTSparkExplosionEventHandler(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTSparkExplosionEventHandler();
    virtual int RS_update(float seconds) NAMED(CSRTSparkExplosionEventHandler__RS_update);
};

// CSRTChannel::values of CUTEVENT_TYPE_atmosphereCrashSmokeExtended.
struct CSCrashSmokeExtendedValues {
    float life_time;
    float size;
    float size_random;
    float growth;
    float frame_speed;
    float frame_speed_random;
    float rise_min;
    float rise_max;
    int unk_20;
    CSSmokeColor colors[5];
};

// The same for smoke that can also stand still at a place of the cutscene.
struct CSRTAtmosphereCrashSmokeExtended : CSRTEventHandler {
    float life_time;
    float size;
    float size_random;
    float growth;
    float frame_speed;
    float frame_speed_random;
    float rise_min;
    float rise_max;
    int unk_30;
    Color colors[5];
    int smoke_handle; // or -1
    unsigned short node; // the place, if the event is not for an object

    CSRTAtmosphereCrashSmokeExtended(CSRTChannel *channel) : CSRTEventHandler(channel) {}
    virtual ~CSRTAtmosphereCrashSmokeExtended();
    virtual int RS_update(float seconds) NAMED(CSRTAtmosphereCrashSmokeExtended__RS_update);
};

// Objects that a cutscene has an effect on.
struct CSObjects {
    unsigned int count;
    int handles[512];

    CSObjects() { count = 0; }

    unsigned int RS_find(int handle) const // returns count if it isn't there
    {
        unsigned int i;
        for (i = 0; i < count; i++) {
            if (handles[i] == handle)
                break;
        }
        return i;
    }

    void RS_remove(int handle)
    {
        for (unsigned int i = 0; i < count; i++) {
            if (handles[i] == handle) {
                handles[i] = -1;
                break;
            }
        }
    }
};

// The same for the level data of objects.
struct CSLevelObjects {
    unsigned int count;
    L3Dobject *objects[512];

    CSLevelObjects() { count = 0; }
};

// CSServices::mode.
enum {
    CS_HIDES_NOTHING = -1,
    CS_HIDES_OTHERS = 0, // all objects but those of the list
    CS_HIDES_LIST = 1
};

// Plays a scene, and hides objects of the level meanwhile.
struct CSServices {
    CSObjects hidden; // the objects that it has hidden
    CSLevelObjects listed; // the scripts put them there: they are hidden, or all others are
    int mode; // CS_HIDES_...
    int is_list_locked; // not 0: the scripts cannot change listed and mode any more
    int can_skip;

    CSServices() NAMED(CSServices__ctor);
    virtual ~CSServices();
    virtual int RS_update(float seconds) = 0; // returns 0 when it is over
    virtual void RS_draw(int mode) = 0; // draws its model, only with 1
    // after the last frame; returns whether the next scene may start, probably. Here always 1
    virtual int RS_canStartNext() NAMED(CSServices__RS_canStartNext);
    virtual void RS_setLights() NAMED(CSServices__RS_setLights); // those of the level
    virtual void RS_drawCameraPictures() = 0; // before the first pass, for each view
    virtual void RS_drawBeforeWorld() = 0;
    virtual void RS_drawProjections() = 0;
    virtual void RS_loadFiles(); // nothing here, like the next two
    virtual void RS_end();
    virtual void RS_moveCameras();
    virtual void RS_setCanSkip(int can_skip) NAMED(CSServices__RS_setCanSkip);
    virtual int RS_canSkip() NAMED(CSServices__RS_canSkip); // returns can_skip
    virtual int RS_hasAmbience(); // here always 1
};

// In CSPlayer::flags.
enum {
    CUTSCENE_STARTS_AGAIN = 0x1000000, // the buttons that skip a cutscene let this one start again
    CUTSCENE_ENDS_WITH_MOVIE = 0x2000000, // see RS_movieShadersPrepareShutdown
    CUTSCENE_SKIPPED = 0x4000000, // probably; the scrollers end early
    CUTSCENE_HAS_SCROLLER = 0x8000000
};

// Draws a picture over that of a camera.
struct CSVFXbase {
    virtual ~CSVFXbase() {}
};

struct CSVFXprojection : CSVFXbase {
    enum { LINES_MOVED = 2 };

    TextureObject *picture; // what the camera set sees
    TextureObject lines; // a small one with light and dark lines, that go over it
    unsigned char *line_pixels;
    Color tint;
    Color bright_color; // probably of the parts that are brighter than its alpha
    float focus; // see RS_postFxDrawDepthOfField
    float depth_of_field; // 0: none
    unsigned char blur;
    Color color; // of all of it: tint with a noise
    unsigned char flags; // LINES_MOVED: the lines are moved by a part of their height
    unsigned char unk_42[0x44 - 0x42];
    View *view;
    void *image; // the memory of picture

    virtual ~CSVFXprojection();
    virtual void RS_start(TextureObject *texture, void *image, View *view) NAMED(CSVFXprojection__RS_start); // of the camera set that it is for
    virtual void RS_update(float seconds) NAMED(CSVFXprojection__RS_update); // it flickers
    virtual void RS_apply(); // it is drawn into the picture of its camera set
    virtual void RS_draw() NAMED(CSVFXprojection__RS_draw);
    virtual void RS_setFocus(float new_focus); virtual void RS_setDepthOfField(float new_depth_of_field);
};

// Which cameras belong together, from the file of a cutscene.
struct CSCameraList {
    int sets_offset; // of a CSCameraSetInfo, from the start of the CSScene
    int camera_count;
    int cameras[1]; // the real length is camera_count: nodes of the cutscene's model, or -1

    inline CSCameraSetInfo *RS_getSets(CSScene *scene) const;
    int RS_getCamera(int index) const { return index >= 0 && index < camera_count ? cameras[index] : -1; }

    void RS_findCamera(int index, int *camera) const
    {
        if (index >= 0 && index < camera_count)
            *camera = cameras[index];
        else
            *camera = -1;
    }

    // Returns the camera, or the first one of all if it is -1.
    int RS_getValid(int camera) const
    {
        if (camera == -1) {
            int i;

            for (i = 0; cameras[i] == -1 && i < camera_count; i++) {
            }
            if (i != camera_count)
                camera = cameras[i];
        }
        return camera;
    }
};

// Which camera set changes its camera during a cutscene.
struct CSCameraCutInfo {
    int value_offset; // of the number of the camera, from the start of the animation's values
    int set; // or -1
};

// The camera sets of a cutscene, from its file.
struct CSCameraSetInfo {
    unsigned int set_count;
    unsigned int cut_count;
    CSCameraCutInfo cuts[1]; // the real length is cut_count
};

// The same while the cutscene plays.
struct CSCameraCut {
    const CSCameraCutInfo *info;
    const int *camera; // which one of the CSCameraList is used now
};

// A part of an actor's model that the cutscene's animation moves.
struct CSActorPart {
    int name_offset; // from the start of the file's texts
    int value_offset; // of its value, from the start of the animation's values
};

// An actor in the file of a cutscene. The offsets of texts are from the start of the file's texts.
struct CSActorInfo {
    int kind_name; // such as "xwing", see RS_csObjectInit
    int type_name; // offset of a text; "player" for the craft of a player
    int name; // offset of the text
    int model_name; // offset of the text
    int animation_name; // offset of the text, or -1
    int unk_14;
    float speed; // of the animation
    float start; // where the animation starts, in seconds
    int node; // where it is
    int camera_set; // not 0: only this one shows it
    unsigned int part_count;
    CSActorPart parts[1]; // the real length is part_count
};

// The start of the file of a cutscene.
struct CSScene {
    int texts_offset;
    int cameras_offset; // of a CSCameraList
    int lights_offset; // of an offset for each camera set
    unsigned int actor_count;
    int actor_offsets[1]; // of a CSActorInfo; the real length is actor_count

    inline const CSCameraList *RS_getCameras() const;
    inline const CSLightList *RS_getLights(int set) const;

    const char *RS_getTexts() const
    {
        int address = (int)this + texts_offset;
        return (const char *)address;
    }

    const CSActorInfo *RS_getActor(int index) const
    {
        int address = (int)this + actor_offsets[index];
        return (const CSActorInfo *)address;
    }
};

inline CSCameraSetInfo *CSCameraList::RS_getSets(CSScene *scene) const
{
    int address = sets_offset + (int)scene;
    return (CSCameraSetInfo *)address;
}

inline const CSCameraList *CSScene::RS_getCameras() const
{
    int address = cameras_offset + (int)this;
    return (const CSCameraList *)address;
}

// The lights of a camera set: nodes of the cutscene's model.
struct CSLightList {
    unsigned short count;
    unsigned short nodes[1]; // the real length is count
};

// Where the lights of each camera set are in the file of a cutscene.
struct CSLightTable {
    int unk_0;
    int offsets[1]; // of a CSLightList, from the start of the CSScene; the real length is the number of the camera sets
};

inline const CSLightList *CSScene::RS_getLights(int set) const
{
    int table = lights_offset + (int)this;
    int address = ((const CSLightTable *)table)->offsets[set] + (int)this;
    return (const CSLightList *)address;
}

// What a camera of a cutscene does with its picture.
struct CSCameraEffects {
    int has_depth_of_field;
    CSBlurValues depth_of_field;
    int has_motion_blur;
    CSBlurValues motion_blur;
    int has_ground_fog;
    CSGroundFog ground_fog;
    int has_overexposure;
    Color overexposure;
    int has_color_correction;
    Color color_correction;

    CSCameraEffects() : has_depth_of_field(0), has_motion_blur(0), has_ground_fog(0), has_overexposure(0), has_color_correction(0)
    {
        depth_of_field.unk_0 = 10.0f;
        depth_of_field.unk_4 = 0.0f;
    }
};

// Some cameras of a cutscene of which one is used at a time. The first set is for the view of the game; each other set has a view of its own whose picture goes
// to a texture, for example that of a projection.
struct CSCameraSet {
    const CSCameraList *cameras;
    int camera; // the node of the one that is used now
    View *view; // 0 for the first set
    const CSLightList *lights;
    void *image; // the memory of texture, or 0
    TextureObject texture;
    CSVFXprojection *projection; // drawn over the picture, or 0
    int *objects; // the handles of the objects that only this set shows, then -1
    Color background;
    int uses_level_lights;
    int uses_cutscene_lights;
    CSCameraEffects *effects; // for each node of the model that can be a camera, or 0
    int has_motion_blur; // these five: the view has it now
    int has_depth_of_field;
    int has_ground_fog;
    int has_overexposure;
    int has_color_correction;

    CSCameraSet() NAMED(CSCameraSet__ctor);
    ~CSCameraSet();
};

// An object that plays in a cutscene.
struct CSRTObjReference {
    int *parts; // the parts of its model that the cutscene moves, one for each of info->parts; -1: it has no such part. Or 0
    const CSActorInfo *info;
    int handle; // or -1
    int node; // where it is; -1: where info says

    CSRTObjReference() NAMED(CSRTObjReference__ctor);

    void RS_forgetObject()
    {
        if (parts) {
            delete[] parts;
            parts = 0;
        }
        handle = -1;
    }

    inline void RS_setObject(R3Object *object, const CSActorInfo *info, const char *texts); // see cutscene_actor.h

    ~CSRTObjReference(); // removes the object
    void RS_deactivate() NAMED(CSRTObjReference__RS_deactivate); // removes the object
};

// Where the craft of the player has places for others in the cutscene, probably: nodes of its model.
struct CSCraftNodes {
    int next; // of nodes[0], for the next actor
    int nodes[3][8];
    int *ends[3]; // behind the last one of each list
    struct {
        unsigned int is_filled : 1;
        unsigned int unk_bit_1 : 1;
        unsigned int unk_bit_2 : 1; // see CSPlayer::unk_bit_8
        unsigned int uses_hangar_name : 1; // see CSPlayer::unk_bit_9; names[2] of CSCraftNames is used
        unsigned int unk_bits : 28;
    };

    void RS_clear()
    {
        next = 0;
        ends[0] = nodes[0];
        for (unsigned int i = 1; i < 3; i++)
            ends[i] = nodes[i];
    }
};

// How the craft of a player are called in cutscenes: "xwing", "xwing_ply" and "xwing_hangar" for the first type.
struct CSCraftNames {
    const char *names[3];
};

// What a cutscene changes, as it was before; put back at its end.
struct CSSavedSettings {
    int unk_0; // lbl_800A1270 (audio.h), which is always 0
    int was_in_space; // these two: what the level has, put back at the end
    int had_gravity;
    int fog_type; // that of the level
    float fog_start;
    float fog_end;
    Color fog_color;
    int has_new_fog; // a cutscene has changed it
    float near_distance; // of the camera: nothing nearer is drawn, and nothing further away
    float far_distance;
    int has_light_scattering;
    int unk_2c; // see RS_aiSharedCutsceneBegin in globals.h
    int light_set_flags; // of light set 1
};

// Plays a cutscene.
struct CSPlayer : CSServices {
    CSScene *scene;
    NamedNodes *named_nodes; // those of the scene's animation
    CSRTObjReference *actors;
    int model; // for RS_modelInstanceGetNodeMatrix; its nodes are the places of the cutscene
    const CSEvent *events;
    unsigned int event_count;
    CSRTChannel *channels; // one for each event
    AnimRange range; // of the animation: all of the cutscene, in frames
    float time; // in frames
    float start_time; // what it shows starts here; before that there can be a part that only moves things into their places
    float usual_brightness; // the brightness of the screen; no event can make it brighter
    const CSCameraList *camera_header;
    CSCameraSet *camera_sets; // 0 without any
    CSCameraCut *camera_cuts; // or 0
    float brightness; // of the screen; the first is put here when an event for it ends
    char *music; // the name of its sound event
    unsigned char unk_1060[0x1064 - 0x1060];
    CSSavedSettings *settings;
    int scene_number;
    int sounds; // for RS_cutsceneSoundsUpdate; 0: none
    char name[0x50];
    LightScattering old_light_scattering; // that of the level, for the end
    union {
        unsigned int flags; // CUTSCENE_...
        struct {
            unsigned int uses_clip : 1; // the level is drawn; near_distance and far_distance of settings are for all cameras
            unsigned int old_sky_draw_mode : 1; // Global_800A0908::sky_draw_mode
            unsigned int is_quiet : 1; // see RS_csPlayerSetQuiet; the time stands still too
            unsigned int had_light_scattering : 1; // before it started
            unsigned int has_scroller : 1; // these three: CUTSCENE_...
            unsigned int is_skipped : 1;
            unsigned int ends_with_movie : 1;
            unsigned int starts_again : 1;
            unsigned int unk_bit_8 : 1; // it is "W_02_Ep2.02c00"
            unsigned int unk_bit_9 : 1; // it is "coop_01_DS1.01c00"
            unsigned int has_ambience : 1; // the level's sounds in the background are on
        };
    };
    const void *end_script; // runs when it is over; or 0
    L3Dobject *sender; // for both scripts

    virtual ~CSPlayer();
    virtual int RS_update(float seconds);
    virtual void RS_draw(int mode);
    virtual int RS_canStartNext(); // if the next scene may not start, it was ended here. Probably
    virtual void RS_setLights(); // turns the lights of all camera sets on
    virtual void RS_drawCameraPictures();
    virtual void RS_drawBeforeWorld() NAMED(CSPlayer__RS_drawBeforeWorld);
    virtual void RS_drawProjections();
    virtual void RS_end();
    virtual void RS_moveCameras(); // sets the cameras of all camera sets
    virtual int RS_hasAmbience();
    virtual void RS_load(const char *name, const void *start_script, const void *end_script, L3Dobject *sender);
    virtual void RS_setScene(int new_scene); // before RS_load: makes room in the memory for it, and remembers its name
};

// The scene in the hangar that a player sees before he starts, or after.
struct CSHangarScene {
    CSSceneEntry *entry;
    CSScene *scene;
    NamedNodes *names; // of the nodes of the model
    CSRTObjReference *actor; // the craft
    int model;
    AnimRange range; // of the model's animation, in frames
    float frame;
    const CSCameraList *camera_header;
    CSCameraSet *camera_sets; // or 0
    CSCameraCut *camera_cuts; // or 0
    bool is_over;

    CSHangarScene(); // only RS_csHangarPlayerStart makes one
    ~CSHangarScene();
};

// For the cutscenes of the hangar.
struct CSHangarPlayer : CSServices {
    CSHangarScene *scenes; // one for each player
    float brightness; // these two are 1
    float letterbox; // for RS_gameSetCutsceneBrightness
    float time; // since it began, in seconds
    int scene_count; // how many of them are played

    CSHangarPlayer() NAMED(CSHangarPlayer__ctor);
    virtual ~CSHangarPlayer();
    virtual int RS_update(float seconds) NAMED(CSHangarPlayer__RS_update);
    virtual void RS_draw(int mode) NAMED(CSHangarPlayer__RS_draw);
    virtual int RS_canStartNext() NAMED(CSHangarPlayer__RS_canStartNext);
    virtual void RS_drawCameraPictures();
    virtual void RS_drawBeforeWorld();
    virtual void RS_drawProjections();
    virtual void RS_loadFiles() NAMED(CSHangarPlayer__RS_loadFiles);
    virtual void RS_end() NAMED(CSHangarPlayer__RS_end);
    virtual void RS_moveCameras() NAMED(CSHangarPlayer__RS_moveCameras);
};

struct Heap;

extern "C" {

void RS_heapCreate(Heap **result, void *memory, unsigned int size, int is_aligned); // these five are about heaps (memory_heap.h): makes one
void RS_heapRemove(Heap *heap);
void *RS_heapAlloc(Heap *heap, int size); // 0 if there is no room
int RS_heapContains(Heap *heap, void *memory); // whether it is in it
void RS_heapGiveBack(Heap *heap, void *memory);

}

// Memory that is made free for a cutscene: that of the pictures and of the landscape.
struct CSMemory {
    struct Region {
        void *start; // or 0
        unsigned int size;
        char *next; // what is still free
        unsigned int free;
    };

    Region frame_region; // from the memory for the graphics chip
    Region screen_region; // from that of the targeting displays
    void *blocks[2]; // for the main heap; or 0
    int is_allocated[2]; // the block is from RS_memAlloc
    unsigned int block_sizes[2];
    Heap *heaps[2]; // these are for the cutscene
    unsigned int heap_count;
    int old_max_vertices; // of the landscape, from before the cutscene; 0: it was not changed

    // Takes some from the first heap that has room, or returns 0.
    void *RS_allocate(int size)
    {
        for (unsigned int i = 0; i < heap_count; i++) {
            void *memory = RS_heapAlloc(heaps[i], size);

            if (memory)
                return memory;
        }
        return 0;
    }

    // Returns whether the memory was from one of the heaps.
    int RS_free(void *memory)
    {
        for (unsigned int i = 0; i < heap_count; i++) {
            if (RS_heapContains(heaps[i], memory)) {
                RS_heapGiveBack(heaps[i], memory);
                return 1;
            }
        }
        return 0;
    }

    CSMemory(int size, int screen_size, int frame_size, int unk_r7) NAMED(CSMemory__ctor);
    ~CSMemory();
};

// What a light of a cutscene's model is now.
struct CSLightValues {
    const MatrixValue *matrix; // where the node of the model is, or 0
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char type; // CS_LIGHT_...
    float strength;
    float unk_c;
    float unk_10;
    unsigned char unk_14;
};

enum { CS_LIGHT_AMBIENT, CS_LIGHT_DIRECTION, CS_LIGHT_POINT };

// A step of a list that runs cutscenes one after another.
struct CSSequenceStep {
    int type; // CS_STEP_...
    int number; // of a cutscene or of a part of the level
    int unk_8;
    union {
        float seconds;
        Vec3 position;
    };
    union {
        const CSSequenceStep *target;
        const void *data;
    };
};

enum {
    CS_STEP_PLAY = 0,
    CS_STEP_WAIT_FOR_CUTSCENE = 1,
    CS_STEP_WAIT = 2,
    CS_STEP_END_PART = 3,
    CS_STEP_PLAY_AT_PLACE = 4, // for the cutscene -2
    CS_STEP_PLAY_WITH_DATA = 5, // for the cutscene -3
    CS_STEP_START_EVENT = 6,
    CS_STEP_STOP_EVENT = 7,
    CS_STEP_JUMP = 8,
    CS_STEP_END = 9
};

// Cutscenes, music, waiting: what a level shows by itself, one after the other (RS_csSequenceUpdate).
struct CSSequence {
    const CSSequenceStep *current; // 0: it is over
    float wait; // in seconds

    CSSequence() { current = 0; }
};

extern "C" {

extern const char *second_part_suffix; // "_part2"

extern CSMemory *current_cutscene_memory; // or 0
extern const char *player_craft_prefix; // "player_craft_p", probably; the number of the player follows
extern const char *craft_node_name_format; // "player_craft_p%ld_%s"
extern const CSCraftNames cutscene_craft_names[]; // for each PLAYER_TYPE
void RS_csCraftNodesClear(CSCraftNodes *craft_nodes); // these two: it has no nodes; and finds them
void RS_csCraftNodesFind(CSCraftNodes *craft_nodes, NamedNodes *named_nodes);
// These two give it a new object, or one that stands for one of the level.
void RS_csActorCreateObject(CSRTObjReference *actor, const CSActorInfo *info, const char *texts, const struct CSObjectInfo *object_info, float *start, float *end);
void RS_csActorCreateFromLevelObject(CSRTObjReference *actor, const CSActorInfo *info, const char *texts, L3Dobject *l3d_object);
void *RS_csMemoryAlloc(unsigned int size, int flags); // these two allocate and free with it
void RS_csMemoryFree(void *memory);
void RS_animGetLight(AnimState *animation, int track, CSLightValues *result, unsigned short node);
void RS_csSequenceUpdate(CSSequence *sequence, int is_start, float seconds);
void RS_csSequenceStart(CSSequence *sequence, const CSSequenceStep *steps); // starts with the first of these
extern const CSSequenceStep test_e3_all_steps[]; // those of LEVEL_TEST_E3_All
extern const char *cutscene_display_mode; // these two: names of display modes, "letterboxed_hard_1vp_aa" and "frontend_aa"
extern const char *frontend_cutscene_display_mode;
extern L3Dobject *hangar_scene_places[2]; // for each player: the place in the hangar that he has chosen his craft at, or 0; for CSHangarPlayer
void RS_csHangarSetPlace(int player, L3Dobject *l3d_obj);

CSPlayer *RS_csPlayerNew();
const char *RS_csPlayerGetDisplayMode(CSPlayer *cutscene); // the display mode that it needs
void RS_csPlayerLoadScene(CSPlayer *cutscene, int scene);
void RS_csPlayerRunScripts(int scene); // both that of its start and that of its end, for a scene that is not shown
float RS_csPlayerGetFrame(const CSPlayer *cutscene); // returns how long it is played already
CSHangarPlayer *RS_csHangarPlayerNew();
void RS_csHangarPlayerStart(CSHangarPlayer *player); // starts it
void RS_csHangarSceneStart(CSHangarScene *scene, int player, L3Dobject *l3d_obj); // starts the scene of a player
void RS_csHangarSceneCreateCameras(CSHangarScene *scene); // makes its camera sets
int RS_csHangarSceneUpdate(CSHangarScene *scene, int player, float seconds); // plays it further; returns 0 when it is over
void RS_csHangarForgetPlaces(); // forgets what RS_csHangarSetPlace has set
void RS_csServicesResetObjectList(CSServices *services, int is_hidden); // see RS_csServicesReleaseObject
void RS_csServicesListObject(CSServices *services, L3Dobject *l3d_obj, int is_hidden); // see RS_csServicesBindObject
void RS_csServicesHideObjects(CSServices *services); // hides the objects of the level, by mode
void RS_csServicesShowObjects(CSServices *services); // shows what it has hidden
extern int cutscene_skip_buttons; // which buttons end a scene
int RS_csPlayerSkipPressed(int player);
void RS_csPlayerSetSkipButtons(int kind); // sets cutscene_skip_buttons
int RS_csPlayerUpdate(CSPlayer *cutscene, float seconds);
void RS_gameSetCutsceneDone(int is_done);
void RS_gamehubEndWithoutFade(); // sets ends_without_fade: a cutscene was skipped, probably; the level ends without a fade then
void RS_cutsceneSoundsUpdate(int sounds, float time); // plays the sounds that belong to the times of a cutscene
void RS_csPlayerUpdateCamera(CSPlayer *cutscene);
int RS_csPlayerUpdateLetterbox(CSPlayer *cutscene);
void RS_csPlayerUpdateSceneLight(CSCameraSet *set, float seconds); // goes on with what is drawn over its picture
void RS_csActorUpdate(CSRTObjReference *actor, AnimState *scene_model, int model, float seconds);
void RS_csrtChannelUpdate(CSRTChannel *channel, float time, float seconds);
void RS_csrtEventDispatch(CSRTChannel *channel, int what);
void RS_csActorForgetObject(CSRTObjReference *actor);
void RS_csPlayerReplaceFog(CSPlayer *cutscene, int type, float start, float end, const Color *color);
void RS_csrtSetFog(CSPlayer *cutscene, int is_on);
void RS_csrtSetHasGravity(CSPlayer *cutscene, int has_gravity);
void RS_csrtSetInSpace(CSPlayer *cutscene, int is_in_space);
// The events that RS_csrtEventDispatch hands on. Those that return a handler go on for a while.
CSRTLaserFireEventHandler *RS_csrtLaserFireEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtAudioEventStart(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtDestroyActor(CSRTChannel *channel, const CSEventMessage *event);
CSRTAtmosphereCrashSmokeExtended *RS_csrtAtmosphereCrashSmokeExtendedNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTBurnSmokeEventHandler *RS_csrtBurnSmokeEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTColorCorrectionEventHandler *RS_csrtColorCorrectionEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTCreditsScrollerEventHandler *RS_csrtCreditsScrollerEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTDepthOfFieldEventHandler *RS_csrtDepthOfFieldEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtExplosionBurst(CSRTChannel *channel, const CSEventMessage *event);
CSRTFireCraftWeaponEventHandler *RS_csrtFireCraftWeaponEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTLayeredGroundFogEventHandler *RS_csrtLayeredGroundFogEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTLightSaberEventHandler *RS_csrtLightSaberEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTMotionBlurEventHandler *RS_csrtMotionBlurEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTOverExposureEventHandler *RS_csrtOverExposureEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTPlumeExplosionEventHandler *RS_csrtPlumeExplosionEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtRandomDebrisFX(CSRTChannel *channel, const CSEventMessage *event);
CSRTScreenBrightnessEventHandler *RS_csrtScreenBrightnessEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtScreenFlashStart(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtSetSkyDrawMode(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtSetWorldDraw(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtLightScatteringOff(CSRTChannel *channel, const CSEventMessage *event);
CSRTSmokeTrailEventHandler *RS_csrtSmokeTrailEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTSparkExplosionEventHandler *RS_csrtSparkExplosionEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTStarwarsScrollerEventHandler *RS_csrtStarwarsScrollerEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTVideoOverlayEventHandler *RS_csrtVideoOverlayEventHandlerNew(CSRTChannel *channel, const CSEventMessage *event);
CSRTWaterPlane *RS_csrtWaterPlaneNew(CSRTChannel *channel, const CSEventMessage *event);
void RS_csrtProjectorFade(CSRTChannel *channel, const CSEventMessage *event);
void RS_csrtWaterSplash(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtSetTreeDensity(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtSetSpaceDebrisMode(CSRTChannel *channel, const CSEventMessage *event);
CSRTEventHandler *RS_csrtSetVideoMode(CSRTChannel *channel, const CSEventMessage *event);
void RS_csrtSpawnExplo(const CSEventMessage *event, int model); // model: the cutscene's; for its node
int RS_csCreateLevelObject(unsigned int l3d_handle); // makes an object of the level; returns its handle, or -1
void RS_csCreateLevelObjects(int *handles, unsigned int l3d_handle, int count); // the same several times
void fn_7F588A28(int is_on); // is_on: see RS_csrtSetSpaceDebrisMode
void RS_csrtSmokeEmitter(R3Object *object, const Transform *transform, const void *values, int model, int node);
int fn_7F3804A0(CSPlayer *cutscene);
void RS_csPlayerSetAmbience(CSPlayer *cutscene, int is_on);
void RS_csPlayerInitCameras(CSPlayer *cutscene);
void RS_csPlayerEnd(CSPlayer *cutscene); // tells the level that it is over
void RS_csrtChannelInit(CSRTChannel *channel, const CSEvent *event, float time, CSPlayer *cutscene, const CSRTObjReference *actors, unsigned int actor_count,
    const char *name); // the constructor of a channel
const CSEvent *RS_animGetEvents(AnimState *animation, unsigned int *count); // the events in the file of a model
const char *RS_animGetEventTexts(AnimState *animation); // its texts
int RS_cutsceneSoundsFind(const char *name); // the sounds of the cutscene with this name, for RS_cutsceneSoundsUpdate; 0: none
void RS_vegetationSetTreeDensity(int density); // how many trees stand in a square at most: sets it and keeps the old one
void RS_vegetationRestoreTreeDensity(); // sets the old one again: see RS_csrtSetTreeDensity
void RS_fxSmokePuffsRemoveAll(); // these five are called when a cutscene starts and when it is over; probably they remove effects
void RS_fxSparksRemoveAll();
void RS_fxExplosionsRemoveAll(); // these three: the explosions, the lasers, and the effects behind the shots of ion cannons
void RS_laserShotsRemoveAll();
void RS_ionRearFXRemoveAll();
void RS_csPlayerSetObjectsInvulnerable(CSPlayer *cutscene, int is_invulnerable); // all objects of the level
// Sets up a camera set. number: its place among the sets.
void RS_csCameraSetInit(CSCameraSet *set, const CSRTObjReference *actors, unsigned int actor_count, int number, const CSScene *scene);
void RS_csCameraCutInit(CSCameraCut *cut, const CSCameraCutInfo *info, const unsigned char *values, CSCameraSet *sets, const CSCameraList *cameras);
void RS_csCameraCutUpdate(CSCameraCut *cut, CSCameraSet *sets, int is_heard, const CSCameraList *cameras); // is_heard: the sounds have to know when the camera jumps
int RS_csCameraGetValid(int camera, const CSCameraList *cameras); // the first camera of all if it is -1
int RS_csCameraCutIsPending(CSCameraCut *cut, CSCameraSet *sets, const CSCameraList *cameras); // returns whether its set has another camera now
void RS_csrtSetLevelLights(CSPlayer *cutscene, int is_on);
void RS_csrtSetCutsceneLights(CSPlayer *cutscene, int is_on);
void RS_csPlayerSetLightScattering(CSPlayer *cutscene, const LightScattering *light_scattering); // uses it for the level
void RS_csPlayerRestoreLightScattering(CSPlayer *cutscene); // uses the level's own light scattering again
void RS_csPlayerSetLightScatteringOn(CSPlayer *cutscene, int is_on); // turns the light scattering on or off; on: only if the settings have one
int RS_csPlayerGetActorHandle(CSPlayer *cutscene, int actor); // returns the actor's handle
void RS_csPlayerDeactivateActor(CSPlayer *cutscene, int actor); // removes the actor
const char *RS_csPlayerGetMusic(CSPlayer *cutscene); // returns music
void RS_csPlayerSetQuiet(CSPlayer *cutscene, int is_quiet); // for all its actors: RS_csActorSetQuiet
void RS_csPlayerSetMusic(CSPlayer *cutscene, const char *name); // sets music
void RS_csPlayerFreeCameras(CSPlayer *cutscene); // removes the camera sets
void RS_csCameraSetUseLights(CSCameraSet *set, AnimState *model); // turns the lights on that it uses
void RS_csCameraSetMoveCamera(CSCameraSet *set, int view, AnimState *model, int uses_clip, float near_distance, float far_distance); // puts the view's camera where the
    // set's one is, with its effects. view: for the first set
R3Object *RS_csObjectGetRealObject(OBJcsGeneric *object); // the object that it stands for, or itself
int RS_pausableSoundsSetObjectQuiet(R3Object *object, int is_quiet); // stops its sounds for a while, or lets them go on
void RS_csObjectSetQuiet(OBJcsGeneric *object, int is_quiet); // the same for the object of an actor
void RS_csPlayerGetParentNodes(CSPlayer *cutscene, unsigned short *nodes, int *count, unsigned short node); // gives a node of the model, and those that it belongs to. count: first how
    // many there is room for, then how many there are
// These set an effect of those cameras of a set that are one of the nodes.
void RS_csCameraSetSetDepthOfField(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on, float width, float blurriness); // the depth of field
void RS_csCameraSetSetMotionBlur(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on, float amount, float bias); // the motion blur
void RS_csCameraSetSetGroundFog(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on, const CSGroundFog *fog);
void RS_csCameraSetSetOverExposure(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on, Color color); // the overexposure
void RS_csCameraSetSetColorCorrection(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on, Color color); // the color correction
int RS_csCameraSetSetProjection(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, CSVFXprojection *projection); // the projection of the whole set;
    // returns whether the set has one of the nodes
void RS_csCameraSetDrawPicture(CSCameraSet *set); // draws what its camera sees, into its texture
void RS_csCameraSetDrawProjection(CSCameraSet *set); // draws its projection
void RS_csActorSetQuiet(CSRTObjReference *actor, int is_quiet); // stops the sounds of its object for a while, or lets them go on
// These two for the cameras with that node.
void RS_csPlayerSetDepthOfField(CSPlayer *cutscene, int camera, int is_on, float width, float blurriness); // the depth of field
void RS_csPlayerSetMotionBlur(CSPlayer *cutscene, int camera, int is_on, float amount, float bias); // the motion blur
void RS_csPlayerSetGroundFog(CSPlayer *cutscene, int camera, int is_on, const CSGroundFog *fog); // the same for the fog on the ground
void RS_csPlayerSetOverExposure(CSPlayer *cutscene, int camera, int is_on, Color color); // the overexposure
void RS_csPlayerSetColorCorrection(CSPlayer *cutscene, int camera, int is_on, Color color); // the color correction
int RS_csPlayerSetProjection(CSPlayer *cutscene, int camera, CSVFXprojection *projection); // for the camera with that node; 0 if there is none
void RS_csrtGetNodeTransform(Transform *result, int model, int node); // where a part of the cutscene's model is
CSVFXprojection *RS_csProjectionCreate();
void RS_csProjectionSetColors(CSVFXprojection *projection, Color bright_color, Color tint); // sets them; 244 is the highest for the tint
void RS_creditsSetSinglePlayer(unsigned char is_single_player); // tells the sounds which music the credits have
unsigned char RS_creditsIsSinglePlayer(); // returns that
void RS_pausableSoundsSetVoicesQuiet(int unk_r3);

int RS_objCsGenericEventHandler(OBJcsGeneric *object, const CSEventMessage *event, int *result); // an event of a cutscene for one of its
                                                                                                 // objects. result: gets 1 if something was
                                                                                                 // done with it
int RS_gsysStrlen(const char *text); // strlen
char *RS_gsysStrcpy(char *destination, const char *source); // strcpy

}

inline void RS_findCutsceneNodes(CSPlayer *cutscene, unsigned short *nodes, int *count, unsigned short node)
{
    RS_animGetParentNodes(RS_modelInstanceGetAnimation(cutscene->model), nodes, count, node);
    nodes[(*count)++] = node;
}

#endif
