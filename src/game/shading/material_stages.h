#ifndef MATERIAL_STAGES_H
#define MATERIAL_STAGES_H

// What the functions that set up the stages of a material share (material_stage_functions, called by RS_materialSetupDraw).

#include "shading/chip_lights.h"
#include "graphics_library.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "shading/texture_projection.h"
#include "graphics/view.h"

// The picture of the bright spot that a material shines with.
inline TextureObject *RS_getShineTexture(const Material *material)
{
    TextureObject *texture = shading_state->shine->textures;

    if (material && material->flags & MATERIAL_OTHER_SHINE)
        texture++;
    return texture;
}

inline void RS_loadShineTexture(const Material *material, int texture_map)
{
    fn_7F63A094(RS_getShineTexture(material), RS_textureCacheGetKeptRegion(RS_getShineTexture(material)), texture_map);
}

// Whether a texture of a material is not the one for its color.
inline int RS_isOtherTexture(int texture, const Material *material)
{
    return texture != material->textures.uses[MATERIAL_USE_COLOR].texture;
}

// Moves where a stage reads its texture by what an indirect stage read.
inline void RS_bendStage(int stage, int indirect_stage, int bias, int matrix, int wrap, int adds_previous)
{
    fn_7F63AE54(stage, indirect_stage, 0, bias, matrix, wrap, wrap, adds_previous, 0, 0);
    render_state->indirect_stages |= 1 << stage;
}

inline void RS_bendStageAsBefore(int stage)
{
    fn_7F63B338(stage);
    render_state->indirect_stages |= 1 << stage;
}

// The bump map, for an indirect stage.
inline void RS_loadBumpTexture(Material *material, int texture_map)
{
    fn_7F63A210(&material->textures.list[material->textures.uses[MATERIAL_USE_BUMP].texture].texture, texture_map);
}

// The round picture of what is around, or 0.
inline TextureObject *RS_getEnvironmentTexture()
{
    return shading_state->environment ? &shading_state->environment->texture : 0;
}

#endif
