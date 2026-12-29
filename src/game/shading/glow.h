#ifndef GLOW_H
#define GLOW_H

// What makes something glow, one bit for each: RenderState::alpha_output, MaterialSetup::flags, GlowPass::sources. While any is set, the alpha of the picture is
// how much it glows.
enum {
    GLOW_ILLUM = 1, // a material that lights up by itself, if BloomSettings::illum_source is set
    GLOW_PHONG = 2, // the bright spot on a material that shines, if BloomSettings::phong_source is set
    GLOW_TARGET_COMPUTER = 4 // a targeting display
};

#endif
