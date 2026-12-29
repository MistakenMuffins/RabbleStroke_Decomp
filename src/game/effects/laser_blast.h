#ifndef LASER_BLAST_H
#define LASER_BLAST_H

#include "math/vector.h"
#include "graphics/view.h"

// The flashes of lasers, which are drawn as flat squares that face the camera.

// Their textures are weapons/lasBlstGreen, lasBlstRed, lasBlstBlue, lasBlstPinkyRed and lasBlasterBlstRed.
enum { LASER_BLAST_COLOR_COUNT = 5 };

enum { MAX_LASER_BLASTS = 128 };

struct LaserBlast {
    LaserBlast *next;
    Vec3 position;
    float size;
    float draw_distance;
    unsigned char alpha;
};

extern "C" {

extern LaserBlast *laser_blasts[LASER_BLAST_COLOR_COUNT]; // the blasts of this frame, by color
extern LoadedTexture laser_blast_textures[LASER_BLAST_COLOR_COUNT];
extern const char *const laser_blast_texture_names[LASER_BLAST_COLOR_COUNT]; // the names of their files
extern LaserBlast laser_blast_pool[MAX_LASER_BLASTS];
extern LaserBlast *free_laser_blasts; // the first one that is not used
extern const int laser_blast_colors[]; // for RS_laserBlastGetColor: one for each of the LASER_COLOR_COUNT colors of lasers
extern Color laser_blast_tint; // what they are multiplied with; the alpha is that of the last one

void RS_laserBlastSetupDraw(LoadedTexture *texture); // prepares the graphics chip
void RS_laserBlastDraw(LoadedTexture *texture, const Vec3 *position, float size, unsigned char alpha); // draws one
void RS_laserBlastsDrawByColor(void);
void RS_fxLaserBlastsInit(); // loads the textures and makes the list of unused flashes
void RS_laserBlastsClear(); // removes all flashes
void RS_fxLaserBlastsFree(); // gives the textures back
void RS_laserBlastsDraw(); // draws all flashes
int RS_laserBlastGetColor(int color); // the color of the flash for a laser's color, or LASER_BLAST_COLOR_COUNT if there is none
void RS_laserBlastAdd(int color, const Vec3 *position, int alpha, float size, float draw_distance); // adds a flash for this frame

}

// Puts all flashes into the list of unused ones.
inline void RS_clearLaserBlasts()
{
    unsigned int i;

    for (i = 1; i < MAX_LASER_BLASTS; i++)
        laser_blast_pool[i - 1].next = &laser_blast_pool[i];
    laser_blast_pool[i - 1].next = 0;
    free_laser_blasts = laser_blast_pool;
    for (i = 0; i < LASER_BLAST_COLOR_COUNT; i++)
        laser_blasts[i] = 0;
}

#endif
