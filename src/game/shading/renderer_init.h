#ifndef RENDERER_INIT_H
#define RENDERER_INIT_H

// What RS_shadingInit starts when the game begins.

struct ShineTextures;
struct TextureObject;

extern "C" {

void RS_gfxFifoInit(); // starts the graphics chip
void RS_lodBiasesClear(); // nothing is added for the smaller pictures of textures from now on (lod_biases)
void RS_consoleResetOnGraphicsStarted();
void RS_renderStateInit();
void RS_depthStateInit(); // the state of the depth
void RS_shadowTexturesCreate();
void RS_screenColorsInit(); // the list of the colors and pictures over the screen
void RS_wireframesInit(); // the material and the texture of wireframes
void RS_postFxInit(); // the PictureMemory
void RS_projectedLightsInit(); // the list of all lights that throw a picture
void RS_worldLightsInit(); // and what those of a level are kept in
void RS_postInstancesInit(); // the lists of simple shapes
void RS_renderStateReset();
void RS_viewportInitMaterials(); // the two materials that a picture is drawn over the screen with
void RS_depthPicturesInit();
extern unsigned char *lbl_800A0DB0; // these two are never read: the first bytes of ShadingState::unk_68
extern unsigned char *lbl_800A0DB4;

// For each frame, from RS_shadingAdvanceTime:
void RS_screenTintsUpdate(float seconds);
void RS_worldLightsUpdate(float seconds);
void RS_preImpostorPoolUpdate();

ShineTextures *RS_shineTexturesLoad(); // loads the two pictures
void RS_shineTexturesFree(ShineTextures *shine); // and frees them
void RS_textureCacheRemoveKept(TextureObject *texture); // the opposite of RS_textureCacheAddKept

}

#endif
