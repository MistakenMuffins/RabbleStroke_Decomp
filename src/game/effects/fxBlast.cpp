#include "effects/laser_blast.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "shading/tev.h"
#include "weapons/laser.h"

// The textures of laser blasts, not loaded yet.
LoadedTexture laser_blast_textures[LASER_BLAST_COLOR_COUNT];

// Sets the graphics chip up for the flashes of lasers. They are added to the picture, as bright as their alpha, and hide nothing.
void RS_laserBlastSetupDraw(LoadedTexture *texture)
{
    RS_shadingResetMaterial(shading_state);
    GXSetCurrentMtx(60);
    setTevColor(0, 15, 15, 15, 8, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 1, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 0, 0, 255);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetBlendMode(1, 1, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    fn_7F63A210(texture, 0);
}

// Draws the flash of a laser: a square with its texture. position: seen from the camera. UNUSED: texture, RS_laserBlastSetupDraw has loaded it
// already.
void RS_laserBlastDraw(LoadedTexture *texture, const Vec3 *position, float size, unsigned char alpha)
{
    laser_blast_tint.a = alpha;
    GXSetTevColor(1, laser_blast_tint);
    GXSetClipMode(0);

    float half_size = size * 0.5f;

    GXBegin(0x80, 0, 4);
    RS_writePosition(position->u.values[0] - half_size, position->u.values[1] + half_size, position->u.values[2]);
    RS_writeTexCoord(0, 0);
    RS_writePosition(position->u.values[0] + half_size, position->u.values[1] + half_size, position->u.values[2]);
    RS_writeTexCoord(1, 0);
    RS_writePosition(position->u.values[0] + half_size, position->u.values[1] - half_size, position->u.values[2]);
    RS_writeTexCoord(1, 1);
    RS_writePosition(position->u.values[0] - half_size, position->u.values[1] - half_size, position->u.values[2]);
    RS_writeTexCoord(0, 1);
}

// Draws the flashes of the lasers. Those that are far away are drawn larger, up to three times as large.
void RS_laserBlastsDrawByColor(void)
{
    for (unsigned int i = 0; i < LASER_BLAST_COLOR_COUNT; i++) {
        LaserBlast *blast = laser_blasts[i];

        if (blast) {
            RS_laserBlastSetupDraw(&laser_blast_textures[i]);

            do {
                ViewCamera *camera = current_view->camera;
                Vec4 projected;
                Vec3 position;

                PSMTXMultVec(&position, camera->view_matrix[0], &blast->position);
                if (position.u.parts.z < -camera->near_distance) {
                    float distance = RS_vec3Length(&position);

                    if (distance <= blast->draw_distance) {
                        // Moves it a little towards the camera.
                        if (distance != 0.0f)
                            position.RS_scale((distance - blast->size * 0.66f) / distance);

                        float scale;
                        if (distance > 50.0f)
                            scale = RS_min((distance - 50.0f) / blast->draw_distance, 1.0f) * 2.0f + 1.0f;
                        else
                            scale = 1.0f;

                        RS_mtx44MultVec3(&projected, camera->projection, &position);
                        if (projected.x * 0.5f < projected.w && projected.y * 0.5f < projected.w)
                            RS_laserBlastDraw(&laser_blast_textures[i], &position, blast->size * scale, blast->alpha);
                    }
                }
                blast = blast->next;
            } while (blast);
        }
    }
}

// Gives the color of a laser's flash.
int RS_laserBlastGetColor(int color)
{
    if (color >= LASER_COLOR_COUNT)
        return LASER_BLAST_COLOR_COUNT;
    return laser_blast_colors[color];
}

// Adds the flash of a laser for this frame. Nothing happens if there are too many already.
void RS_laserBlastAdd(int color, const Vec3 *position, int alpha, float size, float draw_distance)
{
    LaserBlast *blast = free_laser_blasts;

    if (!blast)
        return;
    blast->position = *position;
    blast->alpha = alpha;
    blast->size = size;
    blast->draw_distance = draw_distance;
    free_laser_blasts = free_laser_blasts->next;
    blast->next = laser_blasts[color];
    laser_blasts[color] = blast;
}

// Loads the textures of the flashes of lasers, and removes all flashes.
void RS_fxLaserBlastsInit()
{
    for (unsigned int i = 0; i < LASER_BLAST_COLOR_COUNT; i++) {
        TextureFile *file = RS_packagesFindFile(laser_blast_texture_names[i], 0);

        RS_textureInit(&laser_blast_textures[i], file, 1);
    }
    RS_clearLaserBlasts();
}

// Gives the textures of the flashes of lasers back.
void RS_fxLaserBlastsFree()
{
    for (unsigned int i = 0; i < LASER_BLAST_COLOR_COUNT; i++)
        RS_textureFree(&laser_blast_textures[i]);
}

// Draws the flashes of all lasers.
void RS_laserBlastsDraw()
{
    RS_laserBlastsDrawByColor();
}

// Removes all flashes of lasers, at the end of a frame.
void RS_laserBlastsClear()
{
    RS_clearLaserBlasts();
}
