#include "math_asm.h"
#include "models/model.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"

// Whether two materials look nearly the same: they are of the same kind, have the same textures and almost the same colors.
int RS_materialsLookAlike(const Material *a, const Material *b)
{
    if (a == b)
        return 1;
    if (a->kind != b->kind)
        return 0;
    if (a->flags != b->flags)
        return 0;
    if (RS_colorGetDifference(&a->color, &b->color) > 32)
        return 0;
    if (RS_colorGetDifference(&a->shine_color, &b->shine_color) > 32)
        return 0;
    if (RS_abs(a->shine_size - b->shine_size) > 0.1f)
        return 0;
    if (RS_abs((float)(a->shine - b->shine)) > 24.0f)
        return 0;
    if (RS_abs(a->bump_scale - b->bump_scale) > 0.05f)
        return 0;
    if (a->movie_brightness != b->movie_brightness)
        return 0;

    const MaterialTextures &textures = a->textures;
    const MaterialTextures &other = b->textures;

    if (textures.texture_count != other.texture_count)
        return 0;
    for (int i = 0; i < textures.texture_count; i++) {
        if (GXGetTexObjData(&textures.list[i].texture) != GXGetTexObjData(&other.list[i].texture))
            return 0;
    }
    for (int i = 0; i < MATERIAL_USE_COUNT; i++) {
        const MaterialTextureUse &use = textures.uses[i];
        const MaterialTextureUse &other_use = other.uses[i];

        if (use.texture != other_use.texture || use.flags != other_use.flags || textures.uses[i].coord != other.uses[i].coord)
            return 0;
    }
    return (a->unk_2f & 15) == (b->unk_2f & 15);
}

// The material with this name, or 0.
Material *RS_materialFindByName(MaterialList *materials, const char *name)
{
    Material *material = materials->materials;

    for (unsigned int i = 0; i < materials->count; i++, material++) {
        if (RS_stringCompareNoCase(material->name, name) == 0)
            return material;
    }
    return 0;
}

// One of a material's textures.
TextureObject *RS_materialGetTexture(Material *material, int place)
{
    return &material->textures.list[place].texture;
}

// Gives a material one more texture, for one of its uses (MATERIAL_USE_...).
void RS_materialAddTexture(Material *material, int use, int place, TextureObject *texture)
{
    RS_materialSetTexture(material, use, place, texture);
    material->textures.texture_count++;
}

// Replaces one of a material's textures by a copy of another one, for one of its uses.
void RS_materialSetTexture(Material *material, int use, int place, TextureObject *texture)
{
    TextureObject *own = &material->textures.list[place].texture;

    RS_textureCacheRemoveTexture(texture);
    RS_textureCacheRemoveTexture(own);
    RS_textureCacheInvalidateTexture(texture);
    RS_textureCacheInvalidateTexture(own);
    RS_memCopy(own, texture, sizeof(TextureObject));
    RS_materialSetTextureUse(material, use, place);
}

// Sets which one of a material's textures is for one of its uses.
void RS_materialSetTextureUse(Material *material, int use, signed char place)
{
    material->textures.uses[use].texture = place;
    RS_renderStateForgetMaterial(material);
}

// Sets how many textures a material has.
void RS_materialSetTextureCount(Material *material, unsigned char texture_count)
{
    material->textures.texture_count = texture_count;
    RS_renderStateForgetMaterial(material);
}

// Sets and clears flags of a material. Its textures get what the flags say about their edges.
void RS_materialChangeFlags(Material *material, int set_flags, int clear_flags)
{
    material->flags = (material->flags | set_flags) & ~clear_flags;
    render_state->material = 0;

    int wrap_s = !(material->flags & MATERIAL_CLAMP_S);
    int wrap_t = !(material->flags & MATERIAL_CLAMP_T);

    for (unsigned int i = 0; i < material->textures.texture_count; i++)
        fn_7F639DA4(&material->textures.list[i].texture, wrap_s, wrap_t);
}

// Sets movie_brightness of a material, from 0 to 1. The material has to be set up again after that.
void RS_materialSetMovieBrightness(Material *material, float value)
{
    RenderState *state = render_state;

    material->movie_brightness = (u8)(value * 255.0f);
    state->material = 0;
}
