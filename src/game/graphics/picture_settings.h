#ifndef PICTURE_SETTINGS_H
#define PICTURE_SETTINGS_H

#include "common.h"

// What turns gray or black in the distance.
struct FogSettings {
    unsigned int type; // the graphics chip's number for it; 0: no fog
    Color color;
    float start;
    float end;
};

// What is done to a view's picture after it is drawn. In the registry of a level: "Post_Effects".
struct CameraEffects {
    Color overexposure; // what is brighter than its alpha glows in its color; black: none. The registry calls it the "Threshold"
    float depth_of_field_distance; // what is this far away is sharp,
    float depth_of_field_width; // and what is so much nearer or further isn't any more; 0: everything is
    unsigned char depth_of_field_blurriness; // how much one sees of the blurred picture there, up to 255
    unsigned char motion_blur_scale; // how much one sees of the last picture where the alpha of PictureMemory::motion_mask is high
    unsigned char motion_blur_bias; // and everywhere; both 0: none
    unsigned char unk_f;
    short color_correction[3]; // red, green and blue; 0: none
    unsigned char unk_16[2];
};

#endif
