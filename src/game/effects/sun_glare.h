#ifndef SUN_GLARE_H
#define SUN_GLARE_H

// The picture of a view gets brighter when the player looks into the sun, and is tinted a little around that.

struct SunGlare {
    float glare[2]; // for each view, from 0 to 1: how much of Global_800A0908::glare_color is added to it
    float shade[2]; // and how much of shade_color is taken away
};

extern "C" {

extern SunGlare view_sun_glares;
extern const int sun_hit_types[1]; // the type of the objects that hide the sun

void RS_sunGlareUpdate(float seconds); // moves both towards what the views see now
void RS_sunGlareDraw(int view); // changes the picture of a view
void RS_fxSunGlareInit(); // sets all of them to 0

}

#endif
