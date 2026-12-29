#ifndef EFFECT_PARAMS_H
#define EFFECT_PARAMS_H

// Settings of particle effects. The game holds a table for each of these structs with the types and names of its fields. (Only the
// fields that are arrays here, tints, colors and those of ColorRange, have a name each in the table, and the first 48 bytes have no
// struct of their own there.)

#include "globals.h"
#include "math/vector.h"

struct BSphere {
    Vec3 center;
    float radius;
    float growth_scale;

    const Sphere &RS_getSphere() const { return *(const Sphere *)this; } // the first four numbers.
};

// What all of them start with. pPrio is one byte for some settings; those that have one (fxparam_craft_damaga_debris_flt) store it in all
// four.
#define EFFECT_DATA_FIELDS \
    int pPrio; \
    int pProtected; \
    int pAttached; \
    Vec3 pOffset; \
    const char *pLocName;

struct EffectData {
    EFFECT_DATA_FIELDS
};

// What those of particle systems start with.
#define PDL_DATA_FIELDS \
    EFFECT_DATA_FIELDS \
    BSphere bsphere;

struct PDLData {
    PDL_DATA_FIELDS
};

// For less detail further away.
struct LevelOfDetail {
    float distances[3]; // from here on only every second particle is drawn, every fourth, and none
};

// Two colors: a particle gets one that lies between them.
struct ColorRange {
    Color from;
    Color to;

    // One of the colors between them.
    void RS_random(Color *result) const { RS_colourLerp(result, &from, &to, RS_randFloat()); }
};

struct FXPARAM_GenericSparks {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int sizeOfPool;
    float spreadAngle;
    float duration;
    float density;
    float openAngle;
    float lifeTime;
    float speed;
    float gravity;
    float colorSpeedMin;
    float colorSpeedMax;
    float alphaSpeedMin;
    float alphaSpeedMax;
    float lengthMin;
    float lengthMax;
    float glowSize;
    float glowTime;
    float glowSizeSpeed;
    float glowAlphaSpeed;
    int colorPaletteIndex;
    float lineWidthMin;
    float lineWidthMax;
    float relativePointSize;
};

struct FXPARAM_L3DCustomSparks {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int inLocalCoords;
    int sizeOfPool;
    float preRoll;
    float emitterLifeTime;
    int minSparksPerBurst;
    int maxSparksPerBurst;
    float pauseAfterBurst;
    int pauseMaxMultiplier;
    float releasePerSecMin;
    float releasePerSecMax;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitHeightMin;
    float emitHeightMax;
    float emitAngleMin;
    float emitAngleMax;
    float emitSpeedMin;
    float emitSpeedMax;
    float lifetime;
    int lifetimeMaxMultiplier;
    float gravity;
    float length;
    int lengthMaxMultiplier;
    ColorRange colors[3]; // col1front, col1tail and so on to col3tail
    float fadeSpeedMin;
    float fadeSpeedMax;
    Color glowColor1;
    Color glowColor2;
    unsigned char glowIntensityMin;
    unsigned char glowIntensityMax;
    float glowSize;
    float counterscaleDistance;
    unsigned char counterScaleMinSize;
    unsigned char counterScaleMaxSize;
    float frontPointScale;
};

struct FXPARAM_CraftSurfaceDust {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int poolSize;
    int releasePerSec;
    float maxHeightAbove;
    float speedScaleObj;
    float gravityY;
    float lifetime;
    int lifetimeMinMul;
    int lifetimeMaxMul;
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float grow;
    int growMinMul;
    int growMaxMul;
    float fade;
    int fadeMinMul;
    int fadeMaxMul;
    float edgeScale;
    float edgeMinLen1;
    float edgeMinLen2;
    float edgeMinLen4;
    float upliftRot;
    int upliftMinMul;
    int upliftMaxMul;
    float sideRot;
    int sideMinMul;
    int sideMaxMul;
    float yBias;
    float yScale;
    float covFadeBegin;
    float covFadeEnd;
    unsigned char colorAlphaMin;
    unsigned char colorAlphaMax;
    unsigned char waterAlphaMin;
    unsigned char waterAlphaMax;
};

struct FXPARAM_EXPLO_CLUSTER {
    EFFECT_DATA_FIELDS
    bool useObjPos;
    bool useClsnP;
    bool useObjBSphere;
    const char *usePropertyName;
    int minCount;
    int maxCount;
    float radius;
    int radiusMinMul;
    int radiusMaxMul;
    Vec3 scatterShape;
    bool useUpperSphereHalfOnly;
    bool sizeRadRelative;
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float animSpeed;
    int animSpeedMinMul;
    int animSpeedMaxMul;
    float rotate;
    int rotateMinMul;
    int rotateMaxMul;
    float rndDelay;
    int rndDelayMinMul;
    int rndDelayMaxMul;
    bool firstAtCenter;
    float firstExtraScale;
    float firstFrameOffset;
    Vec3 firstDisplace;
    bool createLight;
    bool createLightEvery;
    bool createDetail;
    bool createDetailEvery;
    bool createGlow;
    bool createGlowEvery;
    float glowScale;
};

struct FXPARAM_SurfacePointSplash {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int sizeOfPool;
    float emitDuration;
    float preRoll;
    float impactDirVsNormal;
    float lifeTimeMin;
    float lifeTimeMax;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitHeightMin;
    float emitHeightMax;
    float emitSpeedMin;
    float emitSpeedMax;
    float emitOutscale;
    int emitOutscaleMinMul;
    int emitOutscaleMaxMul;
    float emitDirJitter;
    float emitSpeedYBoostMin;
    float emitSpeedYBoostMax;
    float gravityY;
    float gravityXZ;
    bool additiveBlending;
    bool useLandscapeColor;
    signed char causeWaterRipples;
    unsigned char alphaMin;
    unsigned char alphaMax;
    unsigned char pointSizeMin;
    unsigned char pointSizeMax;
    float pointSizeCounterScale;
    float col_HUE_percentage;
    float col_SAT_percentage;
    float col_BRI_percentage;
    Color baseColor;
    float alphaDecPerSec;
};

struct FXPARAM_ExploStreak {
    PDL_DATA_FIELDS
    int sizeOfPool;
    int numParticlesMin;
    int numParticlesMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float lifeTimeMin;
    float lifeTimeMax;
    float emitSpeedMin;
    float emitSpeedMax;
    float gravity;
    float emitSizeMin;
    float emitSizeMax;
    float sizeGrowMin;
    float sizeGrowMax;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitAngleMin;
    float emitAngleMax;
    ColorRange tints[4];
    int oddsForLines;
    float colorIterateMaxOffset;
    float colorIterateSpeedMin;
    float colorIterateSpeedMax;
    float alphaDecreasePerSecMin;
    float alphaDecreasePerSecMax;
};

struct FXPARAM_TwisterTest {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int sizeOfPool;
    int poolSizeMaxKB;
    int numParticlesMin;
    int numParticlesMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float twistRotSpeedMin;
    float twistRotSpeedMax;
    float twistRotDecayMin;
    float twistRotDecayMax;
    float twistRotMinimum;
    float particleYSpeedMin;
    float particleYSpeedMax;
    float emitSizeMin;
    float emitSizeMax;
    float sizeGrowMin;
    float sizeGrowMax;
    float baseRadiusMin;
    float baseRadiusMax;
    float emitRadiusScaleMin;
    float emitRadiusScaleMax;
    float topRadiusMin;
    float topRadiusMax;
    float exitLifetimeMin;
    float exitLifetimeMax;
    float gravity;
    int numberOfRings;
    float heightPerRing;
    int shape0to4;
    float ringTimeDisplaceMin;
    float ringTimeDisplaceMax;
    float ringDisplaceScaleMin;
    float ringDisplaceScaleMax;
    float ringDisplaceSpeedMin;
    float ringDisplaceSpeedMax;
    float ringTiltScaleMin;
    float ringTiltScaleMax;
    float ringTiltMinDeg;
    float ringTiltMaxDeg;
    ColorRange tints[4];
    int oddsForLines;
    int lineFPSLengthMin;
    int lineFPSLengthMax;
    float colorIterateMaxOffset;
    float colorIterateSpeedMin;
    float colorIterateSpeedMax;
    float alphaDecreasePerSecMin;
    float alphaDecreasePerSecMax;
};

struct FXPARAM_ElectricDischargeIon {
    PDL_DATA_FIELDS
    Vec3 emitterOffset;
    int sizeOfPool;
    int numParticlesMin;
    int numParticlesMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float fpsMin;
    float fpsMax;
    float sizeMin;
    float sizeMax;
    float sizeGrowMin;
    float sizeGrowMax;
    float emitRadiusMin;
    float emitRadiusMax;
    int rotSpeedMin;
    int rotSpeedMax;
    int alphaDecPerSecMin;
    int alphaDecPerSecMax;
};

struct FXPARAM_ConcussionHit {
    PDL_DATA_FIELDS
    Vec3 emitterOffset;
    int sizeOfPool;
    int numParticlesMin;
    int numParticlesMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float fpsMin;
    float fpsMax;
    float sizeMin;
    float sizeMax;
    float sizeGrowMin;
    float sizeGrowMax;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitCylinderHeight;
    int rotSpeedMin;
    int rotSpeedMax;
    int initialAlphaMin;
    int initialAlphaMax;
    int alphaDecPerSecMin;
    int alphaDecPerSecMax;
};

// Explosions one after the other, each with a puff of smoke if wanted.
struct FXPARAM_EXPLO_ARRAY {
    PDL_DATA_FIELDS
    int numExplosMin;
    int numExplosMax;
    float releasePerSecMin;
    float releasePerSecMax;
    const void *exploParam; // the FXPARAM_EXPLO_AT_OBJ_CENTER of each explosion
    Vec3 emitterMoveDir;
    float emitterGravity;
    int smoke;
    float smkDiameter;
    float smkDiameterAdd;
    float smkGrowth;
    float smkAniSpd;
    float smkAniSpdAdd;
    float smkStartFrm;
    float smkDelay;
    float smkFadeOut;
    Color smkColors[2];
};

struct FXPARAM_FireBurst {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int sizeOfPool;
    int numParticlesMin;
    int numParticlesMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float emitSpeedMin;
    float emitSpeedMax;
    float animTimeScaleMin;
    float animTimeScaleMax;
    float emitSizeMin;
    float emitSizeMax;
    float sizeGrowMin;
    float sizeGrowMax;
    float sizeSquishMin;
    float sizeSquishMax;
    short rotMinDPS;
    short rotMaxDPS;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitAngleMin;
    float emitAngleMax;
    int emitOutwardOnly;
    int attached;
    float lightRadius;
    int lightSetting;
    Vec3 emitterMoveDir;
    Vec3 offsetVector;
    int enableTint;
    ColorRange tint; // tint1, tint2
};

struct FXPARAM_FIRE_SMOKE {
    PDL_DATA_FIELDS
    int sizeOfPool;
    int numParticlesMin;
    int numParticlesMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float lightRadius;
    int lightSetting;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitAngleMin;
    float emitAngleMax;
    int emitOutwardOnly;
    float emitSpeedMin;
    float emitSpeedMax;
    float emitSizeMin;
    float emitSizeMax;
    float sizeSquishMin;
    float sizeSquishMax;
    short rotMinDPS;
    short rotMaxDPS;
    float fireAnimTimeScaleMin;
    float fireAnimTimeScaleMax;
    float fireSizeGrowMin;
    float fireSizeGrowMax;
    ColorRange fireTint;
    float smokeAnimTimeScaleMin;
    float smokeAnimTimeScaleMax;
    float smokeSizeGrowMin;
    float smokeSizeGrowMax;
    float smokeSizeAscendMin;
    float smokeSizeAscendMax;
    ColorRange smokeTintS;
    ColorRange smokeTintE;
    float smokeTintSpeedMin;
    float smokeTintSpeedMax;
    unsigned char smokeAlphaMin;
    unsigned char smokeAlphaMax;
    float smokeAlphaFadeSpeedMin;
    float smokeAlphaFadeSpeedMax;
    float renderExploFirstFrame;
    float renderExploTransitionFrame;
    float renderExploLastFrame;
    float renderSmokeTransitionScale;
};

struct FXPARAM_WaterSmoke {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int sizeOfPool;
    int numParticlesMin;
    int numParticlesMax;
    float releaseRate;
    float preRoll;
    float scatterRadiusMin;
    float scatterRadiusMax;
    float emitAngleMin;
    float emitAngleMax;
    int outwardOnly;
    float emitSpeedMin;
    float emitSpeedMax;
    float gravity;
    float startSizeMin;
    float startSizeMax;
    float sizeGrowMin;
    float sizeGrowMax;
    float startFrameRnd;
    float animSpeedMin;
    float animSpeedMax;
    Color tintA;
    Color tintB;
    float alphaFadeSpeedMin;
    float alphaFadeSpeedMax;
    int lightScatter;
    int additiveBlend;
    float covFadeBegin;
    float covFadeEnd;
};

struct FXPARAM_WaterParticles {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int sizeOfPool;
    int numParticlesMin;
    int numParticlesMax;
    float releaseRate;
    float preRoll;
    float scatterRadiusMin;
    float scatterRadiusMax;
    float emitAngleMin;
    float emitAngleMax;
    int outwardOnly;
    float speed;
    int speedMinMul;
    int speedMaxMul;
    float verticalBoost;
    int verticalBoostMinMul;
    int verticalBoostMaxMul;
    float gravity;
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float spinDegPerSecMin;
    float spinDegPerSecMax;
    float sizeGrow;
    int sizeGrowMinMul;
    int sizeGrowMaxMul;
    Color tintA;
    Color tintB;
    float alphaFadeSpeedMin;
    float alphaFadeSpeedMax;
    float covFadeBegin;
    float covFadeEnd;
    int lightScatter;
    int additiveBlend;
    const FXPARAM_WaterSmoke *linkedSmokeParam;
};

struct FXPARAM_WaterfallSpray {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int sizeOfPool;
    float preRollSec;
    float minZ_extrude;
    float maxZ_extrude;
    float releasePerSecMin;
    float releasePerSecMax;
    int emitAngleMin;
    int emitAngleMax;
    float emitYOffset;
    int emitYOffsetMinMul;
    int emitYOffsetMaxMul;
    float lifetime;
    int lifetimeMinMul;
    int lifetimeMaxMul;
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float grow;
    int growMinMul;
    int growMaxMul;
    float speed;
    int speedMinMul;
    int speedMaxMul;
    float verticalBoost;
    int verticalBoostMinMul;
    int verticalBoostMaxMul;
    float gravity;
    int gravityMinMul;
    int gravityMaxMul;
    float spinDegPerSecMin;
    float spinDegPerSecMax;
    float animSpeed;
    int animSpeedMinMul;
    int animSpeedMaxMul;
    float startframe;
    int startframeMinMul;
    int startframeMaxMul;
    float alphaFade;
    int alphaFadeMinMul;
    int alphaFadeMaxMul;
    float fadeOutWhenLifeBelow;
    int scattering;
    Color baseColor;
    float col_HUE_percentage;
    float col_SAT_percentageMin;
    float col_SAT_percentageMax;
    float col_BRI_percentageMin;
    float col_BRI_percentageMax;
    float coverageBegin;
    float coverageEnd;
};

struct FXPARAM_WaterWake {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int sizeOfPool;
    int useLocalOffset;
    Vec3 localOffset;
    int alwaysUpright;
    int alwaysOnSurface;
    float surfaceOffset;
    float maxUnderWaterDepth;
    float maxAboveWater;
    int loseIfAbove;
    float emitTime;
    int emitTimeMinMul;
    int emitTimeMaxMul;
    int emitParticleMin;
    int emitParticleMax;
    float releasePerSecMin;
    float releasePerSecMax;
    int useSpeedRelease;
    float releaseSpeedMul;
    float releaseClampMin;
    float releaseClampMax;
    float lifetime;
    int lifetimeMinMul;
    int lifetimeMaxMul;
    float height;
    int heightMinMul;
    int heightMaxMul;
    int useSpeedYScale;
    float yScaleSpeedMul;
    float yScaleClampMin;
    float yScaleClampMax;
    float length;
    int lengthMinMul;
    int lengthMaxMul;
    int useSpeedZScale;
    float zScaleSpeedMul;
    float zScaleClampMin;
    float zScaleClampMax;
    float heightGrow;
    int heightGrowMinMul;
    int heightGrowMaxMul;
    float lengthGrow;
    int lengthGrowMinMul;
    int lengthGrowMaxMul;
    float frontLead;
    int frontLeadMinMul;
    int frontLeadMaxMul;
    float xDisplace;
    int xDisplaceMinMul;
    int xDisplaceMaxMul;
    float skew;
    int skewMinMul;
    int skewMaxMul;
    float tiltStart;
    int tiltStartMinMul;
    int tiltStartMaxMul;
    float tiltEnd;
    int tiltEndMinMul;
    int tiltEndMaxMul;
    float tiltSpeed;
    int tiltSpeedMinMul;
    int tiltSpeedMaxMul;
    float animSpeed;
    int animSpeedMinMul;
    int animSpeedMaxMul;
    unsigned char alphaMin;
    unsigned char alphaMax;
    float alphaFade;
    int alphaFadeMinMul;
    int alphaFadeMaxMul;
    float fadeOutWhenLifeBelow;
    int additive;
    int scattering;
    Color baseColor;
    float col_HUE_percentage;
    float col_SAT_percentageMin;
    float col_SAT_percentageMax;
    float col_BRI_percentageMin;
    float col_BRI_percentageMax;
};

struct FXPARAM_TreeLeaf {
    unsigned char pPrio;
    int pProtected;
    int pAttached;
    Vec3 pOffset;
    const char *pLocName;
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float sizeDistort;
    int sizeDistortMinMul;
    int sizeDistortMaxMul;
    float lifeTime;
    int lifeTimeMinMul;
    int lifeTimeMaxMul;
    float spinSpeed;
    int spinSpeedMinMul;
    int spinSpeedMaxMul;
    int spinBySpeed;
    float spinBySpeedScale;
    int spinDirByParent;
    float spinParentAngle;
    int spinParentAngleMinMul;
    int spinParentAngleMaxMul;
    int scaleParentSpeed;
    float speed;
    int speedMinMul;
    int speedMaxMul;
    float slide;
    int slideMinMul;
    int slideMaxMul;
    float speedDecay;
    int speedDecayMinMul;
    int speedDecayMaxMul;
    float speedMin;
    int speedMinMinMul;
    int speedMinMaxMul;
    int speedDecayDot;
    float speedDecayDotScale;
    int speedDecayDotScaleMinMul;
    int speedDecayDotScaleMaxMul;
    Vec3 dir;
    float dirJitter;
    int dirJitterMinMul;
    int dirJitterMaxMul;
    int dirXformByParent;
    float gravity;
    float verticalBoost;
    int verticalBoostMinMul;
    int verticalBoostMaxMul;
    float fadeOutWhenLifeBelow;
    Color baseColor;
    unsigned char alphaMin;
    unsigned char alphaMax;
    float col_HUE_percentage;
    float col_SAT_percentageMin;
    float col_SAT_percentageMax;
    float col_BRI_percentageMin;
    float col_BRI_percentageMax;
    int alphaDecPerSecMin;
    int alphaDecPerSecMax;
};

// A shock wave that is a model.
struct FXPARAM_Shockwave3DO {
    PDL_DATA_FIELDS
    float startSizeMin;
    float startSizeMax;
    float endSizeMin;
    float endSizeMax;
    float startHeightMin;
    float startHeightMax;
    float endHeightMin;
    float endHeightMax;
    float timeMin;
    float timeMax;
    u32 timeIntrPol;
    float timeAlphaFadeStart;
    int attach2Object; // it keeps the handle of the object that it starts at
    int customTint;
    int tintIsRange;
    Color tintA;
    Color tintB;
    float minSpinDeg;
    float maxSpinDeg;
    Vec3 dirAndSpeed;
};

struct FXPARAM_WaterSplash {
    PDL_DATA_FIELDS
    float startSizeMin;
    float startSizeMax;
    float endSizeMin;
    float endSizeMax;
    float startHeightMin;
    float startHeightMax;
    float endHeightMin;
    float endHeightMax;
    float timeMin;
    float timeMax;
    float timeIntoScale;
    float timeAlphaFadeStart;
    int tintIsRange;
    Color tintA;
    Color tintB;
    Vec3 dirAndSpeed;
};

struct FXPARAM_WaterRipple {
    PDL_DATA_FIELDS
    int numMin;
    int numMax;
    float delay;
    int delayMinMul;
    int delayMaxMul;
    float displace;
    int displaceMinMul;
    int displaceMaxMul;
    float startSizeMin;
    float startSizeMax;
    float endSizeMin;
    float endSizeMax;
    float startHeightMin;
    float startHeightMax;
    float endHeightMin;
    float endHeightMax;
    float timeMin;
    float timeMax;
    float timeAlphaFadeStart;
    int tintIsRange;
    Color tintA;
    Color tintB;
};

struct FXPARAM_Shocksphere {
    PDL_DATA_FIELDS
    int useObjectShape;
    int expandRetract;
    int atBSphereCenter;
    int alwaysUpright;
    Vec3 startShape;
    Vec3 endShape;
    float startSizeMin;
    float startSizeMax;
    float endSizeMin;
    float endSizeMax;
    float timeMin;
    float timeMax;
    float timeAlphaFadeStart;
    float timeIntoScale;
    int attach2Object;
    int customTint;
    int tintIsRange;
    int alternateTexture;
    Color tintA;
    Color tintB;
    int spinMajorAxisOnly;
    float minSpinDeg;
    float maxSpinDeg;
    Vec3 dirAndSpeed;
};

struct FXPARAM_RalltiirBombSparks {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    int sizeOfPool;
    float releasePerSecMin;
    float releasePerSecMax;
    float lifeTimeMin;
    float lifeTimeMax;
    float orbitRadiusMin;
    float orbitRadiusMax;
    int orbitSpeedMin;
    int orbitSpeedMax;
    Vec3 orbitShape;
    Vec3 orbitWobbleOffset;
    Vec3 orbitWobbleSpeedMin;
    Vec3 orbitWobbleSpeedMax;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitCylinderLength;
    float emitSpeedMin;
    float emitSpeedMax;
    float emitAngleMin;
    float emitAngleMax;
    float gravity;
    int lengthMin;
    int lengthMax;
    float cscale_ScaleP;
    int pointSizeMin;
    int pointSizeMax;
    float cscale_ScaleL;
    int lineWidthMin;
    int lineWidthMax;
    unsigned char pixelID;
};

struct FXPARAM_EXPLO_AT_CLSN_P {
    PDL_DATA_FIELDS
    float diameter;
    float diameterRndAdd;
    float speedScale;
    float speedScaleRndAdd;
    short rotMinDPS;
    short rotMaxDPS;
    float startDelay;
    bool createLight;
    bool createDetail;
    bool createGlowSingle;
};

struct FXPARAM_EXPLO_AT_OBJ_CENTER {
    EFFECT_DATA_FIELDS
    bool atBSphereCenter;
    int minCount;
    int maxCount;
    float minScatterRadiusScale;
    float maxScatterRadiusScale;
    float minDiameterScale;
    float diameterRndAddScale;
    float speedScale;
    float speedScaleRndAdd;
    short rotMinDPS;
    short rotMaxDPS;
    float startDelay;
    bool createLight;
    bool createDetail;
    bool createGlowSingle;
    bool createGlowEvery;
};

// Several bursts of fire at the same time that fly apart, each with one of the four settings.
struct FXPARAM_FireBurstShape {
    EFFECT_DATA_FIELDS
    int numberOfBurstMin;
    int numberOfBurstMax;
    const void *burstParam1;
    const void *burstParam2;
    const void *burstParam3;
    const void *burstParam4;
    float emitterSpeedMin;
    float emitterSpeedMax;
    float emitterGravity;
};

struct FXPARAM_GLOW {
    EFFECT_DATA_FIELDS
    float sizeScale;
    Vec3 dirAndSpeed;
    float sizeSpeed;
    float alphaSpeed;
    float lifeTime;
    float delay;
    bool customColor;
    Color color;
};

struct FXPARAM_L3DCustomExplo {
    EFFECT_DATA_FIELDS
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float animSpeed;
    int animSpeedMinMul;
    int animSpeedMaxMul;
    float spinSpeed;
    int spinSpeedMinMul;
    int spinSpeedMaxMul;
    short numExplosMin;
    short numExplosMax;
    float scatterDistance;
    int scatterDistMinMul;
    int scatterDistMaxMul;
    bool scatter3d;
    float glowScaleFactor;
    bool createLight;
    bool createDetail;
};

struct FXPARAM_ASTEROID_DEBRIS {
    PDL_DATA_FIELDS
    int sizeOfPool;
    int numDebrisMin;
    int numDebrisMax;
    float bitsPerSecondMin;
    float bitsPerSecondMax;
    float sizeMin;
    float sizeMax;
    signed char maxModelIndex;
    float emitAngle;
    float speedMin;
    float speedMax;
    float lifeTimeMin;
    float lifeTimeMax;
    float spinDegPerSecMin;
    float spinDegPerSecMax;
    float preRollSec;
    bool cylindrical;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitHeightMin;
    float emitHeightMax;
    bool emitOutwardOnly;
    float fadeOutWhenLifeBelow;
    float lightEmitterCollectRadius;
    float speedDecayAfterTime;
    float speedDecayUpToTime;
    float speedDecayMinSpeedThreshold;
    float speedDecayPerSecond;
    float speedDecayGravAfterTime;
    float speedDecayGravUpToTime;
    float speedDecayGravMinSpeedThreshold;
    float speedDecayGravPerSecond;
    Color color;
};

// The trails are in percent of all pieces; each has its settings (FXPARAM_FIRE_SMOKE, FXPARAM_FireBurst or FXPARAM_Smoke), or a choice of them, see FX_ONE_OF.
struct FXPARAM_FinalDebris {
    PDL_DATA_FIELDS
    int sizeOfPool;
    float preRollSec;
    bool shapeDebris;
    int numToEmitMin;
    int numToEmitMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitHeightMin;
    float emitHeightMax;
    bool emitOutwardOnly;
    float particleVolumeInM3;
    float sizeUpscaleMax;
    bool minOf1perVolume;
    const char *subMatrixName;
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float emitAngleMin;
    float emitAngleMax;
    float parentObjSpeedScale;
    float speed;
    int speedMinMul;
    int speedMaxMul;
    float lifeTimeMin;
    float lifeTimeMax;
    float spinBySpeedScale;
    float spinDegPerSecMin;
    float spinDegPerSecMax;
    float gravity;
    float verticalBoost;
    int verticalBoostMinMul;
    int verticalBoostMaxMul;
    float speedDecayAfterTime;
    float speedDecayUpToTime;
    float speedDecayMinSpeedThreshold;
    float speedDecayPerSecond;
    float speedDecayGravAfterTime;
    float speedDecayGravUpToTime;
    float speedDecayGravMinSpeedThreshold;
    float speedDecayGravPerSecond;
    float fadeOutWhenLifeBelow;
    float lightEmitterCollectRadius;
    short Odds_MtlLrgRound;
    short Odds_MtlLrgTwist;
    short Odds_MtlSmlRound;
    short Odds_MtlSmlTwist;
    short Odds_StnSmlRound;
    short Odds_StnMedRound;
    short Odds_StnLrgRound;
    bool collWith3do;
    int bounceEvery;
    short minBounces;
    short maxBounces;
    bool dieAfterBounce;
    float bounceFrictionScale;
    float bounceSpinDecay;
    bool triggerDefaultEvent;
    const char *hitEventName;
    bool createMarks;
    u32 markType;
    float markScale;
    Color markColorA;
    Color markColorB;
    float markDuration;
    bool enableTint;
    bool useHMapColorAtEmitPos;
    Color baseColor;
    float col_HUE_percentage;
    float col_SAT_percentageMin;
    float col_SAT_percentageMax;
    float col_BRI_percentageMin;
    float col_BRI_percentageMax;
    short fireSmokeTrailPercentage;
    const void *fireSmokeParam;
    short fireTrailPercentage;
    const void *fireTrailParam;
    short smokeTrailPercentage;
    const void *smokeTrailParam;
};

struct FXPARAM_L3DCustomDebris {
    PDL_DATA_FIELDS
    int sizeOfPool;
    float preRollSec;
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float emitAngleMin;
    float emitAngleMax;
    float speed;
    int speedMinMul;
    int speedMaxMul;
    float lifeTimeMin;
    float lifeTimeMax;
    float spinDegPerSecMin;
    float spinDegPerSecMax;
    float gravity;
    short Odds_MtlLrgRound;
    short Odds_MtlLrgTwist;
    short Odds_MtlSmlRound;
    short Odds_MtlSmlTwist;
    short Odds_StnSmlRound;
    short Odds_StnMedRound;
    short Odds_StnLrgRound;
    bool collWith3do;
    int bounceEvery;
    short minBounces;
    short maxBounces;
    bool dieAfterBounce;
    float bounceFrictionScale;
    float bounceSpinDecay;
    bool enableTint;
    Color baseColor;
    float col_HUE_percentage;
    float col_SAT_percentageMin;
    float col_SAT_percentageMax;
    float col_BRI_percentageMin;
    float col_BRI_percentageMax;
};

struct FXPARAM_MissileSmokeTrail {
    PDL_DATA_FIELDS
    int sizeOfPool;
    Vec3 emitterOffset;
    bool cameraRelative;
    int numParticlesMin;
    int numParticlesMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float emitSpeedMin;
    float emitSpeedMax;
    float animTimeScaleMin;
    float animTimeScaleMax;
    float emitSizeMin;
    float emitSizeMax;
    float sizeGrowMin;
    float sizeGrowMax;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitAngleMin;
    float emitAngleMax;
    float smokeSizeAscendMin;
    float smokeSizeAscendMax;
    bool lerpColorPairs;
    short numRandomColors;
    Color smokeTints[8];
    float smokeAlphaDecreasePerSec;
    float rotateMinDegPerSec;
    float rotateMaxDegPerSec;
    bool rotateDirRnd;
};

struct FXPARAM_SurfaceDigIn {
    PDL_DATA_FIELDS
    int sizeOfPool;
    Vec3 emitterOffset;
    bool cameraRelative;
    int numParticlesMin;
    int numParticlesMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float emitSpeedMin;
    float emitSpeedMax;
    float animTimeScaleMin;
    float animTimeScaleMax;
    float emitSizeMin;
    float emitSizeMax;
    float sizeGrowMin;
    float sizeGrowMax;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitAngleMin;
    float emitAngleMax;
    float smokeSizeAscendMin;
    float smokeSizeAscendMax;
    bool lerpColorPairs;
    short numRandomColors;
    Color smokeTint01;
    Color smokeTint02;
    Color smokeTint03;
    Color smokeTint04;
    Color smokeTint05;
    Color smokeTint06;
    Color smokeTint07;
    Color smokeTint08;
    float smokeAlphaDecreasePerSec;
};

struct FXPARAM_SurfacePointSplashScale {
    EFFECT_DATA_FIELDS
    const void *linkedDirtStruct;
    float poolScale;
    int poolMin;
    int poolMax;
    float durationScale;
    float durationMin;
    float durationMax;
    float radiusScale;
    float radiusMin;
    float radiusMax;
    float heightScale;
    float heightMin;
    float heightMax;
    float speedScale;
    float speedMin;
    float speedMax;
    float speedboostScale;
    float speedboostMin;
    float speedboostMax;
    float gravityScale;
    float gravityMin;
    float gravityMax;
    float gravityScaleXZ;
    float gravityMinXZ;
    float gravityMaxXZ;
};

struct FXPARAM_ConTrail {
    PDL_DATA_FIELDS
    Vec3 emitterOffset;
    int numPoints;
    float sampleTime;
    float ageTimeScale;
    float texShiftSpeed;
    bool flatTrail;
    bool flatFacesCamera;
    bool textured;
    bool flipLocHdg;
    bool rotLoc90;
    int oddsForTear;
    int tesselLevel;
    float sizeAtFront;
    float sizeAtEnd;
    int numColors;
    Color col01;
    Color col02;
    Color col03;
    Color col04;
    Color col05;
    Color col06;
    Color col07;
    Color col08;
    Color col09;
    Color col10;
    Color col11;
    Color col12;
    Color col13;
    Color col14;
    Color col15;
    Color col16;
};

struct FXPARAM_ExploLight {
    EFFECT_DATA_FIELDS
    Vec3 localOffset;
    float radius;
    float totalTimeMin;
    float totalTimeMax;
    float fadeBeforeEndMin;
    float fadeBeforeEndMax;
    int defaultPalette;
    int defaultModPalette;
    float modulationSpeed;
    int numColors;
    Color colors[16]; // col01 to col16
};

struct FXPARAM_FootPrint {
    EFFECT_DATA_FIELDS
    int type;
};

struct FXPARAM_ScorchMark {
    EFFECT_DATA_FIELDS
    int type;
    bool stMode;
    float gndScaleXmin;
    float gndScaleXmax;
    float gndScaleZmin;
    float gndScaleZmax;
    float gndRaiseY;
    unsigned char gndMinAlpha;
    unsigned char gndMaxAlpha;
    Color gndColor;
    float gndLifeTime;
    float fltScaleXmin;
    float fltScaleXmax;
    float fltScaleZmin;
    float fltScaleZmax;
    float fltRaiseY;
    unsigned char fltMinAlpha;
    unsigned char fltMaxAlpha;
    Color fltColor;
    float fltLifeTime;
    float maxRndRotate;
};

struct FXPARAM_BreakingGlass {
    PDL_DATA_FIELDS
    int sizeOfPool;
    float preRollSec;
    Vec3 sizeOfEmitBox;
    short xSteps;
    short ySteps;
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float emitAngleMin;
    float emitAngleMax;
    float speed;
    int speedMinMul;
    int speedMaxMul;
    float lifeTimeMin;
    float lifeTimeMax;
    float spinDegPerSecMin;
    float spinDegPerSecMax;
    short minBounces;
    short maxBounces;
    float bounceFrictionScaleMin;
    float bounceFrictionScaleMax;
    float bounceSpinDecay;
    float gravity;
    float impDirScale;
};

struct FXPARAM_BattleDroid {
    PDL_DATA_FIELDS
    int sizeOfPool;
    float preRollSec;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitHeightMin;
    float emitHeightMax;
    bool emitOutwardOnly;
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float emitAngleMin;
    float emitAngleMax;
    float parentObjSpeedScale;
    float speed;
    int speedMinMul;
    int speedMaxMul;
    float lifeTimeMin;
    float lifeTimeMax;
    float spinBySpeedScale;
    float spinDegPerSecMin;
    float spinDegPerSecMax;
    float gravity;
    float verticalBoost;
    int verticalBoostMinMul;
    int verticalBoostMaxMul;
    float speedDecayAfterTime;
    float speedDecayUpToTime;
    float speedDecayMinSpeedThreshold;
    float speedDecayPerSecond;
    float speedDecayGravAfterTime;
    float speedDecayGravUpToTime;
    float speedDecayGravMinSpeedThreshold;
    float speedDecayGravPerSecond;
    float fadeOutWhenLifeBelow;
    float lightEmitterCollectRadius;
    bool collWith3do;
    int bounceEvery;
    short minBounces;
    short maxBounces;
    bool dieAfterBounce;
    float bounceFrictionScale;
    float bounceSpinDecay;
    short fireSmokeTrailPercentage;
    const void *fireSmokeParam;
    short fireTrailPercentage;
    const void *fireTrailParam;
    short smokeTrailPercentage;
    const void *smokeTrailParam;
};


// Pieces of rock and metal that fly around (FXPDLDebris).
struct FXPARAM_Debris {
    PDL_DATA_FIELDS
    int sizeOfPool;
    int numParticlesMin;
    int numParticlesMax;
    float releasePerSecMin;
    float releasePerSecMax;
    float sizeMin;
    float sizeMax;
    float emitAngleMax;
    float speedMin;
    float speedMax;
    float lifeTimeMin;
    float lifeTimeMax;
    float gravity;
    float spinDegPerSecMin;
    float spinDegPerSecMax;
    float preRollSec;
    short fireSmokeTrailPercentage;
    const void *fireSmokeParam;
    short fireTrailPercentage;
    const void *fireTrailParam;
    short smokeTrailPercentage;
    const void *smokeTrailParam;
    bool useEmitShape; // the next four are used
    float emitRadiusMin;
    float emitRadiusMax;
    float emitHeightMin;
    float emitHeightMax;
    int emitOutwardOnly;
    bool usesHitSettings; // another class of debris that also uses the next five
    float endHeight;
    float hitHeight;
    int hitsWhenFalling;
    const char *hitEventName;
    int staysAfterHit;
    float fadeOutWhenLifeBelow;
    float lightEmitterCollectRadius;
    float speedDecayAfterTime;
    float speedDecayUpToTime;
    float speedDecayMinSpeedThreshold;
    float speedDecayPerSecond;
    float speedDecayGravAfterTime;
    float speedDecayGravUpToTime;
    float speedDecayGravMinSpeedThreshold;
    float speedDecayGravPerSecond;
};

// Pieces of an object's own model that fly around (FXPDLDebris too).
struct FXPARAM_ShapeDebris {
    PDL_DATA_FIELDS
    int sizeOfPool;
    int usesSmallModels; // the smaller models are used
    float particleVolumeInM3; // the volume of a piece, like FXPARAM_FinalDebris::particleVolumeInM3
    float sizeUpscaleMax; // how much bigger the pieces may get, like sizeUpscaleMax
    int minOf1perVolume; // like minOf1perVolume
    float size;
    int sizeMinMul;
    int sizeMaxMul;
    float verticalBoostMin;
    float verticalBoostMax;
    float gravity;
    float parentObjSpeedScale;
    float speedMin;
    float speedMax;
    float lifeTimeMin;
    float lifeTimeRndAdd;
    int spinBySpeed;
    float spinDegPerSecMin;
    float spinDegPerSecMax;
    int unk_7c;
    short fireSmokeTrailPercentage;
    const void *fireSmokeParam;
    short fireTrailPercentage;
    const void *fireTrailParam;
    short smokeTrailPercentage;
    const void *smokeTrailParam;
    float fadeOutWhenLifeBelow;
    float lightEmitterCollectRadius;
    float speedDecayAfterTime;
    float speedDecayUpToTime;
    float speedDecayMinSpeedThreshold;
    float speedDecayPerSecond;
    float speedDecayGravAfterTime;
    float speedDecayGravUpToTime;
    float speedDecayGravMinSpeedThreshold;
    float speedDecayGravPerSecond;
    bool collWith3do;
    int bounceEvery;
    short minBounces;
    short maxBounces;
    float bounceFrictionScale;
    float bounceSpinDecay;
    bool createMarks;
    bool markType;
    float markScale;
    ColorRange markColors;
    float markDuration;
};

// The settings of an FXPDLSmoke. In many of them the second number of two is how much the first one may differ, as a part of it.
struct FXPARAM_Smoke {
    PDL_DATA_FIELDS
    LevelOfDetail lod;
    bool startsAtHit; // it starts where the hit is, even if there is an object
    int isUpright; // it is not turned like the object or the place that it starts at
    bool blend; // makes an FXPDLSmokeBlend
    int additiveBlend;
    int sizeOfPool;
    int numParticles; // -1: it goes on
    float preRollSec;
    float emitRadiusMin;
    float emitRadiusMax;
    float emitAngleMin;
    float emitAngleMax;
    float releasePerSec;
    float releasePerSecVariation;
    float releaseDecrease;
    float releaseDecreaseVariation;
    float lifeTime;
    float lifeTimeVariation;
    float size;
    float sizeVariation;
    float sizeScale;
    float sizeScaleGrow; // each second
    float endSize;
    float endSizeVariation;
    float sizeSquish;
    float unk_9c;
    float speed;
    float speedVariation;
    float riseMin;
    float riseMax;
    float frameSpeed;
    float frameSpeedVariation;
    short rotMinDPS;
    short rotMaxDPS;
    float alphaDecrease; // a second; 255 is all of it
    int stopsLoopingEarly; // the animation no longer starts over once the life time is over; 0: it does until the smoke has nearly faded
    Color colors[2];
    short withHeat; // it also starts the heat of fxparam_smoke_detail_twister
    bool useOffset; // for the part that it is attached to
    Vec3 attachOffset;
    const char *attachPartName; // the part of the object's model; 0 is the whole object
    bool attachToObject;
    int stopsWithoutOwner;
};

// One puff of smoke (PDLSmokeManager::RS_spawn).
struct FXPARAM_SmokeMaverick {
    EFFECT_DATA_FIELDS
    bool startsAtHit; // it starts where the hit is, even if there is an object
    float diameter;
    float diameterAdd;
    float growth;
    float aniSpd;
    float aniSpdAdd;
    float startFrm;
    float delay;
    float fadeOut;
    Color colors[2];
    float parentObjSpeedScale;
    Vec3 velocity;
    Vec3 unk_58;
};

extern "C" int RS_fxSpawnWaterfallSpray(int object_handle, const FXPARAM_WaterfallSpray *params); // makes the spray of a waterfall and returns its handle; params can be 0

#endif
