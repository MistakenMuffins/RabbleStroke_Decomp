// The classes OBJblokeRebelPilot, OBJblokeStormtrooper, OBJblokeRebelAssaultTrooper, OBJblokeImperialSnowTrooper, OBJblokeRebelSnowTrooper and more.

class type_info;
#pragma implementation "OBJblokeRebelPilot"
#pragma implementation "WPNbloke"
#pragma implementation "AstHandlerBloke"
#pragma implementation "OBJbloke"
#pragma implementation "OBJblokeStormtrooper"
#pragma implementation "OBJblokeRebelAssaultTrooper"
#pragma implementation "OBJblokeImperialSnowTrooper"
#pragma implementation "OBJblokeRebelSnowTrooper"
#pragma implementation "OBJblokeImperialTiePilot"
#pragma implementation "OBJblokeWomprat"
#pragma implementation "WPNblokeLaser"
#pragma implementation "AIMOVEbloke"
#pragma implementation "OBJblokeRebelPilotAI"
#pragma implementation "AIMOVEblokeStormtrooper"
#pragma implementation "OBJblokeStormtrooperAI"
#pragma implementation "AIMOVEblokeRebelAssaultTrooper"
#pragma implementation "OBJblokeRebelAssaultTrooperAI"
#pragma implementation "AIMOVEblokeImperialSnowTrooper"
#pragma implementation "OBJblokeImperialSnowTrooperAI"
#pragma implementation "AIMOVEblokeRebelSnowTrooper"
#pragma implementation "OBJblokeRebelSnowTrooperAI"
#pragma implementation "OBJblokeImperialTiePilotAI"
#pragma implementation "OBJblokeWompratAI"

#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "characters/figure_box.h"
#include "characters/figure_pictures.h"
#include "common.h"
#include "effects/effect.h"
#include "effects/marks.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/rendering.h"
#include "graphics/side_pictures.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "graphics_numbers.h"
#include "hud/hud.h"
#include "level_data/object_create.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "portals/portals.h"
#include "shading/layered_fog.h"
#include "shading/projected_light.h"
#include "shading/shadow.h"
#include "stdlib.h"
#include "weapons/laser.h"
#include "weapons/weapon.h"

extern AnimationSet bloke_stormtrooper_animations;
extern const char *const bloke_stormtrooper_animation_names[];
extern AnimationSet bloke_assault_trooper_animations;
extern const char *const bloke_assault_trooper_animation_names[];
extern AnimationSet bloke_snowtrooper_animations;
extern const char *const bloke_snowtrooper_animation_names[];
extern AnimationSet bloke_rebel_snowtrooper_animations;
extern const char *const bloke_rebel_snowtrooper_animation_names[];
extern AnimationSet bloke_tie_pilot_animations;
extern const char *const bloke_tie_pilot_animation_names[];
extern const LaserParams bloke_laser_params;
extern const LaserShotParams bloke_shot_params;
extern const float bloke_aim_limit; // how far its shots may turn towards a target
extern AnimationSet bloke_rebel_pilot_animations;
extern const char *const bloke_rebel_pilot_animation_names[];
// BUG (probably): group 0 of the womp rat, for standing, has its animation "fltWomprat_run", and group 1, for walking, "fltWomprat_stand".
extern AnimationSet bloke_womp_rat_animations;
extern const char *const bloke_womp_rat_animation_names[];

extern "C" {

void RS_blokeStormtrooperInit(OBJblokeStormtrooper *bloke);
void RS_blokeRebelAssaultTrooperInit(OBJblokeRebelAssaultTrooper *bloke);
void RS_blokeImperialSnowTrooperInit(OBJblokeImperialSnowTrooper *bloke);
void RS_blokeRebelSnowTrooperInit(OBJblokeRebelSnowTrooper *bloke);
void RS_blokeImperialTiePilotInit(OBJblokeImperialTiePilot *bloke);
void RS_blokeWompratInit(OBJblokeWomprat *bloke);

}

// The box around a small figure, from the place where it stands.
Vec3 bloke_box_middle = VEC3(0.134766f, 1.55014f, -0.11084f);

Vec3 bloke_box_half_size = VEC3(0.8f, 1.606742f, 0.8f);

// RS_getMuzzle of the laser of a small figure: the shot starts where the figure is, or at a place of its own.
int WPNblokeLaser::RS_getMuzzle(MuzzlePlace *place)
{
    static Vec3 offset = VEC3(-0.182f, 1.802f, 1.688f); // not used

    place->transform = owner->transform;
    if (muzzle_offset)
        PSMTXMultVec(&place->transform.position, owner->matrix, muzzle_offset);
    place->owner_handle = owner->handle;
    place->object_handle = NO_HANDLE;
    return 1;
}

// Gets everything ready for the flat pictures of the small figures: the textures "blokeLods...", the materials, and the memory for the list. The
// first one in a level that needs them does it. Returns whether this call did.
int RS_figurePicturesLoad(L3Dobject *)
{
    if (figure_pictures)
        return 0;

    char name[64];
    const char *const names[FIGURE_TEXTURE_COUNT] = {
        "RebelPilot", "RebelPilotShoot", "ImpStormTrooper", "ImpStormTrooperShoot", "RebelAssault", "RebelAssaultShoot", "ImpSnowTrooper",
        "ImpSnowTrooperShoot", "RebelSnowTrooper", "RebelSnowTrooperShoot", "TiePilot", "TiePilotShoot", "ImpOfficer", "ImpOfficerShoot", "Womprat",
        "Womprat", "", "",
    };
    LoadedTexture *texture = 0;

    for (int i = 0; i < FIGURE_TEXTURE_COUNT; i++) {
        sprintf(name, "blokeLods%s", names[i]);
        TextureFile *file = RS_textureFind(name, 0);
        if (file) {
            figure_textures[i] = new LoadedTexture;
            RS_textureInit(figure_textures[i], file, 1);
            texture = figure_textures[i];
        } else {
            figure_textures[i] = 0;
        }
    }

    // The materials get the last texture that was found. RS_figurePicturesDraw puts the right one in its place, but for small figures only in a level
    // without a landscape: in one with a landscape they keep this one.
    RS_memClear(&bloke_picture_material, sizeof(Material));
    RS_memClear(&character_picture_material, sizeof(Material));
    RS_memClear(&figure_shadow_material, sizeof(Material));

    bloke_picture_material.kind = MATERIAL_KIND_TEXTURE;
    bloke_picture_material.flags = MATERIAL_BLENDED_ALPHA_TESTED | MATERIAL_LEAVES_OUT_ZERO | MATERIAL_ALPHA_TESTED;
    bloke_picture_material.lowest_alpha = 200;
    bloke_picture_material.color.r = 255;
    bloke_picture_material.color.g = 255;
    bloke_picture_material.color.b = 255;
    bloke_picture_material.color.a = 255;
    if (texture)
        RS_materialAddTexture(&bloke_picture_material, MATERIAL_USE_COLOR, 0, &texture->texture);

    character_picture_material.kind = MATERIAL_KIND_TWO_TEXTURES;
    character_picture_material.flags = MATERIAL_BLENDED_ALPHA_TESTED | MATERIAL_LEAVES_OUT_ZERO | MATERIAL_ALPHA_TESTED;
    character_picture_material.lowest_alpha = 200;
    character_picture_material.color.r = 255;
    character_picture_material.color.g = 255;
    character_picture_material.color.b = 255;
    character_picture_material.color.a = 255;
    if (texture) {
        RS_materialSetTexture(&character_picture_material, MATERIAL_USE_COLOR, 0, &texture->texture);
        RS_materialSetTexture(&character_picture_material, MATERIAL_USE_1, 1, &texture->texture);
        RS_materialSetTextureCount(&character_picture_material, 2);
    }

    figure_shadow_material.kind = MATERIAL_KIND_TEXTURE;
    figure_shadow_material.flags = MATERIAL_KEEPS_LIGHTS | MATERIAL_BLACK | MATERIAL_BLENDED | MATERIAL_UNLIT;
    figure_shadow_material.color.r = 255;
    figure_shadow_material.color.g = 255;
    figure_shadow_material.color.b = 255;
    figure_shadow_material.color.a = 120;
    if (texture)
        RS_materialAddTexture(&figure_shadow_material, MATERIAL_USE_COLOR, 0, &texture->texture);

    max_figure_pictures = MAX_FIGURE_PICTURES;
    figure_pictures = (FigurePicture *)RS_memAlloc(max_figure_pictures * sizeof(FigurePicture), 1);
    for (int i = 0; i < FIGURE_TEXTURE_COUNT; i++)
        figure_picture_lists[i] = (unsigned short *)RS_memAlloc(max_figure_pictures * sizeof(unsigned short), 1);
    return 1;
}

// Takes the model of a small figure away, so that another one may have one.
static inline void RS_removeModel(OBJbloke *bloke)
{
    RS_aiRemoveActiveBloke(&ai_shared);
    RS_astStopPlaying(*bloke);
    RS_objectRemoveType(bloke, GRP_PRE_RENDER);
    RS_modelInstanceRemove(bloke->model_handle);
    bloke->model_handle = 0;
}

// Updates a small figure for one frame. Near a camera and in view it gets a model, unless too many have one already. Further off or out of view it loses
// the model again: then only its flat picture is left (RS_draw). The further away it is, the less often the model's animation moves on. While it has a
// model and is near the camera of the first view, it leaves a footprint after about every second step of 1.5 meters, by chance on its left or right.
void OBJbloke::RS_update()
{
    const Transform &transform = this->transform;

    if (state_wait != 0.0f) {
        state_wait -= frame_seconds;
        if (state_wait < 0.0f)
            state_wait = 0.0f;
        // BUG (probably): it does not look whether the time is over. If it is not, RS_blokeSetState only stores the state in next_state again, and the
        // next line forgets it.
        if (next_state != BLOKE_NO_STATE) {
            RS_blokeSetState(this, next_state);
            next_state = BLOKE_NO_STATE;
        }
    }

    if (state == BLOKE_MOVES) {
        if (transform.speed == 0.0f)
            RS_astPlayFromGroup(*this, 0, 1.0f, 0);
        else
            RS_blokeWalk(*this, transform.speed);
    } else if (state == BLOKE_STATE_1) {
        state_time += frame_seconds;
        if (state_time >= bloke_state_times[kind].time)
            RS_blokeSetState(this, BLOKE_MOVES);
    }

    float distance = RS_camerasGetNearestZoomedDistance(&transform.position);

    if (distance < ai_shared.model_max_distance) {
        Sphere sphere;

        RS_calcSphere(&sphere);
        if (RS_aiSharedIsSphereInAnyView(&ai_shared, &sphere)) {
            if (!model_handle && RS_aiAddActiveBloke(&ai_shared)) {
                RS_objectSetModelByName(this, RS_getModelName(), 2, 1);
                RS_modelInstanceSetShadowFlags(model_handle, SHADOW_ON | SHADOW_ONLY_ON_GROUND | SHADOW_SELDOM_REDRAWN);
                RS_objectAddType(this, GRP_PRE_RENDER);
                RS_astStartPlaying(*this);
                step_place = this->transform.position;
            }
        } else {
            if (model_handle)
                RS_removeModel(this);
        }
    } else {
        if (model_handle)
            RS_removeModel(this);
    }

    int is_animated = 0;
    if (model_handle && state == BLOKE_MOVES) {
        AstHandler &animation = *this;

        if (transform.speed == 0.0f)
            RS_blokeStand(animation);
        else
            RS_blokeWalk(animation, transform.speed);
        is_animated = 1;
        frame = RS_astGetFrame(&animation);

        // In every frame up to 15 meters away, in each tenth one from about 38 meters on. In a cutscene always in every frame.
        float longest = 10.0f / game_frame_rate;
        float shortest = 1.0f / game_frame_rate;
        float interval = (distance - 15.0f) * 0.04f;
        interval = interval * longest + shortest;
        if (interval <= shortest)
            interval = 0.0f;
        else if (interval >= longest)
            interval = longest;
        if (ai_shared.is_cutscene)
            interval = 0.0f;
        animation.update_interval = interval;
        RS_astUpdate(animation);

        if (RS_vec3Distance(&transform.position, &RS_viewGet(0)->camera->draw_position) < 1000.0f
            && RS_vec3Distance(&step_place, &transform.position) > 1.5f) {
            if ((RS_randInt() & 1) == 0) {
                Transform step = transform;
                Color color;
                float side;

                color.r = color.g = color.b = 255;
                color.a = (RS_randInt() & 15) + 240;
                step.position.u.values[1] += 0.05f;
                if (RS_randInt() & 1)
                    side = 0.3f;
                else
                    side = -0.3f;
                step.position.RS_addScaled(transform.rotation[0], side);
                RS_markAdd(0, MARK_FADES_OUT, &step, 0.25f, 0.15f, 8.0f, &color, 0, 0);
            }
            step_place = transform.position;
        }
    }

    // Without a model the picture moves on instead: it has 16 frames.
    if (!is_animated && bloke_pictures[current_animation].is_animated) {
        float speed = transform.speed * 8.0f;

        frame += frame_seconds * speed;
        if (frame >= 16.0f)
            frame -= 16.0f;
    }
}

// The room that it is in, or 0xffff.
static inline u16 RS_getRoom(const OBJbloke *bloke)
{
    return bloke->rooms.count ? bloke->rooms.rooms[0] : 0xffff;
}

// Draws a small figure. DRAW_PREPARE: the shadow of its model; DRAW_NORMAL: the model, which fades out far away; DRAW_FLAT_FIGURES: the flat picture,
// which fades in there and is all that is left further off or without a model.
void OBJbloke::RS_draw(int mode)
{
    const Transform &transform = this->transform;
    float distance;
    unsigned char alpha;

    if (mode != DRAW_PREPARE) {
        ViewCamera *camera = current_view->camera;

        distance = RS_vec3Distance(&this->transform.position, &camera->position) * camera->distance_factor;
    } else {
        distance = 0.0f;
    }

    switch (mode) {
    case DRAW_PREPARE:
        if (model_handle)
            RS_modelInstanceCastShadow(model_handle, matrix, 1.0f);
        break;
    case DRAW_NORMAL: {
        float max_distance = ai_shared.model_max_distance;
        float fade_distance = ai_shared.model_fade_distance;

        if (distance < max_distance && model_handle) {
            if (distance > fade_distance)
                alpha = (unsigned char)((max_distance - distance) * 255.0f / (max_distance - fade_distance));
            else
                alpha = 255;
            RS_modelInstanceSetOpacity(model_handle, alpha);
            RS_modelInstanceDraw(model_handle, 0, 0, matrix, 0, 0.0f, 0);
        }
        break;
    }
    case DRAW_FLAT_FIGURES: {
        float min_distance = ai_shared.picture_min_distance;
        float full_distance = ai_shared.picture_full_distance;

        if (distance >= min_distance || !model_handle) {
            const BlokePicture *picture = &bloke_pictures[current_animation];

            if (!picture->is_animated)
                frame = 0.0f;

            int target_color = draw_flags & DRAW_IN_TARGET_COMPUTER ? target_mode : 0;
            if (model_handle && distance < full_distance) {
                alpha = (unsigned char)((distance - min_distance) * 255.0f / (full_distance - min_distance));

                if (alpha)
                    RS_figurePicturesAdd(transform.position, transform.rotation[2], picture->texture + (kind << 1), picture->column, picture->width,
                        (int)frame, alpha, 0, kind, RS_getRoom(this), 0, target_color);
            } else {
                RS_figurePicturesAdd(transform.position, transform.rotation[2], picture->texture + (kind << 1), picture->column, picture->width,
                    (int)frame, 255, model_handle == 0, kind, RS_getRoom(this), 0, target_color);
            }
        }
        break;
    }
    }
}

// Adds the flat picture of a figure to those that are drawn in this frame, if it is in front of the camera and not too far away. Only near ones have a
// shadow.
void RS_figurePicturesAdd(const Vec3 &position, const Vec3 &direction, int texture, int column, float width, float frame, int alpha, int has_shadow,
                          int kind, int room, unsigned char character, unsigned char target_kind)
{
    if (figure_picture_count < max_figure_pictures) {
        ViewCamera *camera = current_view->camera;
        Vec3 way;

        way.RS_setDifference(position, camera->draw_position);
        float distance = RS_vec3DistanceSquared(&position, &camera->draw_position) * camera->distance_factor_squared;
        if (distance >= ai_shared.picture_max_distance_squared || camera->forward[0].RS_dot(way) < 0.0f)
            return;

        figure_picture_lists[texture][figure_texture_picture_counts[texture]++] = figure_picture_count;
        FigurePicture *picture = &figure_pictures[figure_picture_count++];

        picture->position = position;
        if (character > CHARACTER_PICTURE_COUNT) // it lies on the ground
            picture->position.u.values[1] += -0.15f;
        picture->direction[0] = (signed char)(direction.u.values[0] * 64.0f);
        picture->direction[1] = (signed char)(direction.u.values[1] * 64.0f);
        picture->direction[2] = (signed char)(direction.u.values[2] * 64.0f);
        picture->width = width;
        picture->column = column;
        picture->frame = frame;
        picture->alpha = alpha;
        picture->room = room;
        picture->character = character;
        picture->target_kind = target_kind;
        if (distance < 1000000.0f) {
            if (has_shadow) {
                picture->kind = kind | FIGURE_HAS_SHADOW;
                figure_texture_shadow_counts[texture]++;
            } else {
                picture->kind = kind;
            }
        } else {
            picture->kind = kind;
        }
    } else {
        RS_debugPrint("blokeDrawInfoArrayIndex too small!\n");
    }
}

// The corners of a picture: a place, a normal and a texture coordinate.
static inline void RS_writePlace(float x, float y, float z)
{
    GXWGFifo[0].as_f32 = x;
    GXWGFifo[0].as_f32 = y;
    GXWGFifo[0].as_f32 = z;
}

// These two in 8 bits for each number, in the formats that RS_figurePicturesDraw sets up.
static inline void RS_writeNormal(float x, float y, float z)
{
    RS_WRITE_PACKED_NORMAL(GXWGFifo[0].as_pair, x, y, z);
}

static inline void RS_writeCoord(float s, float t)
{
    RS_WRITE_PACKED_COORD(GXWGFifo[0].as_pair, s, t);
}

static inline FigurePicture *RS_getPicture(int texture, unsigned int i)
{
    return &figure_pictures[figure_picture_lists[texture][i]];
}

// The pictures of a character, or 0 if they are not loaded.
static inline SidePictureList *RS_getCharacterPictures(const FigurePicture *picture)
{
    SidePictureList **lists = character_picture_lists[0];

    return lists[picture->character - 1];
}

// One picture of a character. The shape says from which side it is seen.
static inline TextureObject *RS_getCharacterTexture(const FigurePicture *picture, const FigurePictureShape *shape, int frame)
{
    SidePictures *pictures = RS_getCharacterPictures(picture)->pictures[picture->column];

    return pictures->RS_getTexture((unsigned int)shape->s + frame * pictures->column_count);
}

// Draws the flat pictures of all figures that were added in this frame (RS_figurePicturesAdd), texture by texture: first the shadows, which are the same
// pictures lying on the ground, then the pictures, which always face the camera. For the target computer it draws only those that are shown there, into the
// alpha of the picture, and keeps the list; otherwise the list is empty afterwards.
void RS_figurePicturesDraw(int is_target_computer)
{
    if (!figure_picture_count)
        return;
    if (!RS_bloomHasTargetComputer() && is_target_computer)
        return;

    const Vec3 *light; // which way it shines

    RS_materialPrepareDraw(0);
    RS_lightsUseGlobal();

    ViewCamera *camera = current_view->camera;

    LCQueueWait(0);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXLoadPosMtxImm(camera->view_matrix[0], POSITION_MATRIX_0);
    GXLoadNrmMtxImm(camera->view_matrix[0], POSITION_MATRIX_0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_NORMAL, NORMAL_ALONE, NUMBER_S8, 6);
    GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITHOUT_ALPHA, COLOR_AS_RGBA8, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U8, 7);
    RS_SET_PACKED_STORES(PACKED_FORMAT(PACKED_S8, 6), PACKED_FORMAT(PACKED_U8, 7));

    const Vec3 &forward = camera->forward[0];
    figure_picture_normal.u.values[0] = -forward.u.values[0];
    figure_picture_normal.u.values[1] = 0.2f - forward.u.values[1];
    figure_picture_normal.u.values[2] = -forward.u.values[2];
    fn_8003EEF8(&figure_picture_normal);

    light = RS_shadowsGetLightDirection();
    float rise = RS_abs(light->u.values[1]) > 0.0001f ? light->u.values[1] : 0.0001f;
    Vec3 side; // from the middle of a shadow to its edge
    Vec3 tip; // from the feet of a figure to where the shadow of its head is. The first figure's height counts for all of a texture.
    Vec3 head; // that place

    side.RS_set(-light->u.values[2], 0.0f, light->u.values[0]);
    if (RS_abs(side.u.values[0]) < 0.000001f && RS_abs(side.u.values[2]) < 0.000001f)
        side.u.values[0] = 1.0f;
    RS_vec3Normalize(&side);

    float row_height = current_game->has_no_landscape ? 0.125f : 1.0f; // of the 8 rows of a texture, one for each side
    int fog_mask = RS_layeredFogObjectMask(0, 0.0f, 100000.0f);

    for (unsigned int texture = 0; texture < FIGURE_TEXTURE_COUNT; texture++) {
        if (!figure_texture_picture_counts[texture])
            continue;

        FigurePictureShape *shape = FIGURE_PICTURE_SHAPES;
        for (unsigned int i = 0; i < figure_texture_picture_counts[texture]; i++, shape++) {
            const FigurePicture *picture = RS_getPicture(texture, i);
            shape->half_x = ai_shared.view_right_x;
            shape->half_z = ai_shared.view_right_z;

            float scale = ai_shared.picture_scale;
            float width;
            float height = 8.0f;

            // From the middle to an edge, and the height, before picture_scale.
            // BUG (probably): a small figure has 0 there, so the sizes for them further down (width and height) are never used.
            if (picture->character <= CHARACTER_PICTURE_COUNT) {
                width = 2.07f;
            } else if (picture->character) {
                width = 4.1814f; // a dead character lies on the ground
                height = 2.02f;
            } else if (texture - FIGURE_TEXTURE_WOMPRAT > 1) {
                width = 3.0f;
            } else {
                width = 3.0f * 1.7f;
                height = 8.0f * 1.7f;
            }
            shape->half_x *= scale * width;
            shape->height = scale * height;
            shape->half_z *= scale * width;

            Vec3 direction; // as the camera sees it
            direction.RS_set(picture->direction[0] * (1.0f / 64.0f), picture->direction[1] * (1.0f / 64.0f), picture->direction[2] * (1.0f / 64.0f));
            fn_8003E8E0(&direction, camera->view_matrix[0], &direction);

            float x = RS_abs(direction.u.values[0]);
            float z = RS_abs(direction.u.values[2]);
            unsigned char octant;
            float past; // 0 where one octant ends and the next one starts

            if (x >= z) {
                octant = 1;
                past = x - 2.0f * z;
            } else {
                octant = 0;
                past = 2.0f * x - z;
            }
            if (past >= 0.0f)
                octant++;
            if (direction.u.values[2] < 0.0f)
                octant = 4 - octant;
            if (direction.u.values[0] < 0.0f)
                octant = 8 - octant;
            if (octant == 8)
                octant = 0;

            if (!picture->character) {
                shape->s = ((int)picture->frame + picture->column) * picture->width;
                shape->t = octant * row_height;
            } else {
                shape->t = 0.0f;
                shape->s = octant;
                if (picture->character == CHARACTER_PICTURE_EWOK + 1) { // the fifth list: an Ewok, who is smaller
                    shape->half_x *= 0.7f;
                    shape->height *= 0.68f;
                    shape->half_z *= 0.7f;
                }
            }
        }

        TextureObject *figure_texture; // 0: the one that is in the material already
        if (current_game->has_no_landscape) {
            figure_texture = 0;
            if (figure_textures[texture])
                figure_texture = &figure_textures[texture]->texture;
        } else {
            figure_texture = 0;
        }

        if (figure_texture_shadow_counts[texture] && !is_target_computer) {
            RS_materialSetupDraw(&figure_shadow_material, &figure_shadow_material.color, 0, 0, DRAW_WITHOUT_LIGHTS | DRAW_WITHOUT_NORMAL_LIGHTS, 0,
                                 0.0f, fog_mask);
            if (figure_texture)
                fn_7F63A210(figure_texture, render_state->texture_map);
            GXClearVtxDesc();
            shape = FIGURE_PICTURE_SHAPES;
            GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
            GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);

            if (texture < FIGURE_TEXTURE_CHARACTERS) {
                GXBegin(PRIMITIVE_QUADS, 0, (unsigned short)(figure_texture_shadow_counts[texture] * 4));

                tip.RS_setScaled(*light, -shape->height / rise);
                tip.u.values[1] += shape->height + 0.15f;
                for (unsigned int i = 0; i < figure_texture_picture_counts[texture]; i++, shape++) {
                    const FigurePicture *picture = RS_getPicture(texture, i);

                    if (picture->kind & FIGURE_HAS_SHADOW) {
                        head.RS_setSum(picture->position, tip);
                        RS_writePlace(picture->position.u.values[0] - side.u.values[0], head.u.values[1],
                                      picture->position.u.values[2] - side.u.values[2]);
                        RS_writeCoord(shape->s, shape->t + row_height);
                        RS_writePlace(head.u.values[0] - side.u.values[0], head.u.values[1], head.u.values[2] - side.u.values[2]);
                        RS_writeCoord(shape->s, shape->t);
                        RS_writePlace(head.u.values[0] + side.u.values[0], head.u.values[1], head.u.values[2] + side.u.values[2]);
                        RS_writeCoord(shape->s + picture->width, shape->t);
                        RS_writePlace(picture->position.u.values[0] + side.u.values[0], head.u.values[1],
                                      picture->position.u.values[2] + side.u.values[2]);
                        RS_writeCoord(shape->s + picture->width, shape->t + row_height);
                    }
                }
            } else {
                tip.RS_setScaled(*light, -shape->height / rise);
                tip.u.values[1] += shape->height + 0.15f;
                for (unsigned int i = 0; i < figure_texture_picture_counts[texture]; i++) {
                    const FigurePicture *picture = RS_getPicture(texture, i);

                    // BUG (probably): without a shadow it does not go on to the next shape either, so the ones after it get the wrong shapes.
                    if (!(picture->kind & FIGURE_HAS_SHADOW))
                        continue;

                    int frame = (int)picture->frame;
                    if (frame != -1 && RS_getCharacterPictures(picture))
                        fn_7F63A210(RS_getCharacterTexture(picture, shape, frame), render_state->texture_map);

                    head.RS_setSum(picture->position, tip);
                    GXBegin(PRIMITIVE_QUADS, 0, 4);
                    RS_writePlace(picture->position.u.values[0] - side.u.values[0], head.u.values[1],
                                  picture->position.u.values[2] - side.u.values[2]);
                    RS_writeCoord(0.0f, shape->t + row_height);
                    RS_writePlace(head.u.values[0] - side.u.values[0], head.u.values[1], head.u.values[2] - side.u.values[2]);
                    RS_writeCoord(0.0f, shape->t);
                    RS_writePlace(head.u.values[0] + side.u.values[0], head.u.values[1], head.u.values[2] + side.u.values[2]);
                    RS_writeCoord(picture->width, shape->t);
                    RS_writePlace(picture->position.u.values[0] + side.u.values[0], head.u.values[1],
                                  picture->position.u.values[2] + side.u.values[2]);
                    RS_writeCoord(picture->width, shape->t + row_height);
                    shape++;
                }
            }
        }

        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
        if (!is_target_computer)
            RS_depthStateSetBlendedWritesDepth(1);

        int has_room_lights = 0;
        ProjectedLight *room_light = 0;
        if (current_portals && current_portals->data->lightmaps)
            has_room_lights = 1;

        shape = FIGURE_PICTURE_SHAPES;
        int room = 0;
        // No room has these numbers, so that the first picture sets up its material.
        int material_room = 0xfefefefe;
        int light_room = 0xfefefefe;
        Viewport *viewport = current_view->viewport;
        int target_kind = 0;

        for (unsigned int i = 0; i < figure_texture_picture_counts[texture]; i++) {
            const FigurePicture *picture = RS_getPicture(texture, i);

            if (has_room_lights && picture->room != light_room) {
                if (picture->room != 0xffff)
                    room_light = RS_lightmapsGetProjectedLight(picture->room);
                else
                    room_light = 0;
                room = picture->room;
                light_room = room;
            }

            if (material_room != room) {
                if (room_light)
                    RS_lightListAdd(RS_worldLightsGetList(), room_light);
                if (!picture->character) {
                    RS_materialSetupDraw(&bloke_picture_material, &render_state->white, 0, 0, 0, 0, 0.05f, fog_mask);
                    if (figure_texture)
                        fn_7F63A210(figure_texture, render_state->texture_map);
                } else {
                    RS_materialSetupDraw(&character_picture_material, &render_state->white, 0, 0, 0, 0, 0.05f, fog_mask);
                }
                if (room_light)
                    RS_lightListRemoveLast(RS_worldLightsGetList(), room_light);
                material_room = room;
            }

            float s;
            if (picture->character) {
                if (RS_getCharacterPictures(picture)) {
                    int frame = (int)picture->frame;

                    // Two pictures at once: it fades from one to the next.
                    if (frame != -1) {
                        fn_7F63A210(RS_getCharacterTexture(picture, shape, frame), render_state->texture_map);
                        int next_frame = frame + 1;
                        if (next_frame >= RS_figurePicturesGetFrameCount(picture->column))
                            next_frame = 0;
                        fn_7F63A210(RS_getCharacterTexture(picture, shape, next_frame), render_state->texture_map + 1);
                    }
                    RS_constantColorSetGreen(3, (unsigned char)((picture->frame - frame) * 255.0f));
                }
                s = 0.0f;
            } else {
                s = shape->s;
            }

            if (is_target_computer) {
                // BUG (probably): here, too, the shape stays that of the picture that is left out.
                if (!picture->target_kind)
                    continue;
                if (picture->target_kind != target_kind) {
                    RS_viewportSetWritesColor(viewport, 0);
                    RS_viewportSetWritesAlpha(viewport, 1);
                    RS_viewportSetFixedAlpha(viewport, 1, picture->target_kind << 5);
                    RS_debugTextPrint("set %d", picture->target_kind);
                    target_kind = picture->target_kind;
                }
            } else {
                RS_constantColorSetAlpha(0, picture->alpha);
            }

            GXSetClipMode(CLIPPING_ON);
            GXBegin(PRIMITIVE_QUADS, 0, 4);
            RS_writePlace(picture->position.u.values[0] - shape->half_x, picture->position.u.values[1],
                          picture->position.u.values[2] - shape->half_z);
            RS_writeNormal(figure_picture_normal.u.values[0], figure_picture_normal.u.values[1], figure_picture_normal.u.values[2]);
            RS_writeCoord(s, shape->t + row_height);
            RS_writePlace(picture->position.u.values[0] - shape->half_x, picture->position.u.values[1] + shape->height,
                picture->position.u.values[2] - shape->half_z);
            RS_writeNormal(figure_picture_normal.u.values[0], figure_picture_normal.u.values[1], figure_picture_normal.u.values[2]);
            RS_writeCoord(s, shape->t);
            RS_writePlace(picture->position.u.values[0] + shape->half_x, picture->position.u.values[1] + shape->height,
                picture->position.u.values[2] + shape->half_z);
            RS_writeNormal(figure_picture_normal.u.values[0], figure_picture_normal.u.values[1], figure_picture_normal.u.values[2]);
            RS_writeCoord(s + picture->width, shape->t);
            RS_writePlace(picture->position.u.values[0] + shape->half_x, picture->position.u.values[1],
                          picture->position.u.values[2] + shape->half_z);
            RS_writeNormal(figure_picture_normal.u.values[0], figure_picture_normal.u.values[1], figure_picture_normal.u.values[2]);
            RS_writeCoord(s + picture->width, shape->t + row_height);
            shape++;
        }

        if (is_target_computer) {
            RS_viewportSetFixedAlpha(viewport, 0, 0);
            RS_viewportSetWritesAlpha(viewport, 0);
            RS_viewportSetWritesColor(viewport, 1);
        } else {
            figure_texture_picture_counts[texture] = 0;
            figure_texture_shadow_counts[texture] = 0;
            RS_depthStateSetBlendedWritesDepth(0);
        }
    }

    if (!is_target_computer)
        figure_picture_count = 0;
}

int OBJblokeStormtrooperAI::RS_initFromLevel(L3Dobject *record)
{
    model_handle = 0;
    RS_aiInit(record, AI_SETS_SIDE, 2);
    weapon.RS_set(this, -1, record, 0);
    RS_addWeapon(&weapon);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    kind = BLOKE_STORMTROOPER;
    RS_resetBloke(this);
    RS_astLoadAnimations(*this, 4, &bloke_stormtrooper_animations, "blokeStormtrooper", bloke_stormtrooper_animation_names,
                         bloke_stormtrooper_animations.name_count, 0);
    RS_objectAddType(this, GRP_BLOKE_DRAW);
    RS_initWeapon(this);
    return 1;
}

int OBJblokeRebelAssaultTrooperAI::RS_initFromLevel(L3Dobject *record)
{
    model_handle = 0;
    RS_aiInit(record, AI_SETS_SIDE, 2);
    weapon.RS_set(this, -1, record, 0);
    RS_addWeapon(&weapon);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    kind = BLOKE_REBEL_ASSAULT_TROOPER;
    RS_resetBloke(this);
    RS_astLoadAnimations(*this, 1, &bloke_assault_trooper_animations, "blokeRebelAssaultTrooper", bloke_assault_trooper_animation_names,
                         bloke_assault_trooper_animations.name_count, 0);
    RS_objectAddType(this, GRP_BLOKE_DRAW);
    RS_initWeapon(this);
    return 1;
}

int OBJblokeImperialSnowTrooperAI::RS_initFromLevel(L3Dobject *record)
{
    model_handle = 0;
    RS_aiInit(record, AI_SETS_SIDE, 2);
    weapon.RS_set(this, -1, record, 0);
    RS_addWeapon(&weapon);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    kind = BLOKE_IMPERIAL_SNOW_TROOPER;
    RS_resetBloke(this);
    RS_astLoadAnimations(*this, 5, &bloke_snowtrooper_animations, "blokeImperialSnowTrooper", bloke_snowtrooper_animation_names,
                         bloke_snowtrooper_animations.name_count, 0);
    RS_objectAddType(this, GRP_BLOKE_DRAW);
    RS_initWeapon(this);
    laser.shot.color = 4;
    return 1;
}

int OBJblokeRebelSnowTrooperAI::RS_initFromLevel(L3Dobject *record)
{
    model_handle = 0;
    RS_aiInit(record, AI_SETS_SIDE, 2);
    weapon.RS_set(this, -1, record, 0);
    RS_addWeapon(&weapon);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    kind = BLOKE_REBEL_SNOW_TROOPER;
    RS_resetBloke(this);
    RS_astLoadAnimations(*this, 2, &bloke_rebel_snowtrooper_animations, "blokeRebelSnowTrooper", bloke_rebel_snowtrooper_animation_names,
                         bloke_rebel_snowtrooper_animations.name_count, 0);
    RS_objectAddType(this, GRP_BLOKE_DRAW);
    RS_initWeapon(this);
    return 1;
}

int OBJblokeImperialTiePilotAI::RS_initFromLevel(L3Dobject *record)
{
    model_handle = 0;
    RS_aiInit(record, AI_SETS_SIDE, 2);
    weapon.RS_set(this, -1, record, 0);
    RS_addWeapon(&weapon);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    kind = BLOKE_TIE_PILOT;
    RS_resetBloke(this);
    RS_astLoadAnimations(*this, 3, &bloke_tie_pilot_animations, "blokeImperialTiePilot", bloke_tie_pilot_animation_names,
                         bloke_tie_pilot_animations.name_count, 0);
    RS_objectAddType(this, GRP_BLOKE_DRAW);
    RS_initWeapon(this);
    return 1;
}

OBJblokeRebelPilot::OBJblokeRebelPilot(int type) : OBJbloke(type)
{
}

OBJblokeStormtrooper::OBJblokeStormtrooper(int type) : OBJbloke(type)
{
}

OBJblokeRebelAssaultTrooper::OBJblokeRebelAssaultTrooper(int type) : OBJbloke(type)
{
}

OBJblokeImperialSnowTrooper::OBJblokeImperialSnowTrooper(int type) : OBJbloke(type)
{
}

OBJblokeRebelSnowTrooper::OBJblokeRebelSnowTrooper(int type) : OBJbloke(type)
{
}

OBJblokeImperialTiePilot::OBJblokeImperialTiePilot(int type) : OBJbloke(type)
{
}

OBJblokeWomprat::OBJblokeWomprat(int type) : OBJbloke(type)
{
}

// Gives the weapon of a small figure its owner, the settings of its laser and the place where its shots start.
void WPNbloke::RS_initWeapon(R3Object *owner)
{
    WPNblokeLaser *laser = &this->laser;

    RS_weaponsSetOwner(this, owner);
    RS_laserSetSettings(laser, &bloke_laser_params, &bloke_shot_params, &bloke_aim_limit);
    laser->muzzle_offset = RS_getMuzzleOffset();
}

// Its only weapon is its laser.
WPNCtrlBase *WPNbloke::RS_getWeapon(int index)
{
    return &laser;
}

// Where the shots of a small figure start, from the place where it stands.
const Vec3 *WPNbloke::RS_getMuzzleOffset()
{
    static Vec3 offset = VEC3(-0.182f, 1.802f, 1.688f); // the same numbers as in WPNblokeLaser::RS_getMuzzle

    return &offset;
}

// Lets a small figure stand.
void RS_blokeStand(AstHandler &animation)
{
    RS_astPlayFromGroup(animation, 0, 1.0f, 0);
}

// Lets a small figure walk; its animation fits the speed.
void RS_blokeWalk(AstHandler &animation, float speed)
{
    RS_astPlayFromGroup(animation, 1, speed, ANIMATION_SPEED_AHEAD);
}

static inline void RS_deleteTexture(LoadedTexture *texture)
{
    if (texture) {
        RS_textureFree(texture);
        delete texture;
    }
}

// Frees what RS_figurePicturesLoad made for the flat pictures of the small figures: the list, the numbers in it for each texture, and the textures.
int RS_figurePicturesFree(L3Dobject *)
{
    if (figure_pictures) {
        RS_memFree(figure_pictures);
        figure_pictures = 0;
        for (unsigned int i = 0; i < FIGURE_TEXTURE_COUNT; i++)
            RS_memFree(figure_picture_lists[i]);
        for (int i = 0; i < FIGURE_TEXTURE_COUNT; i++) {
            if (figure_textures[i]) {
                RS_textureFree(figure_textures[i]); // RS_deleteTexture does it once more, which has no effect
                RS_deleteTexture(figure_textures[i]);
            }
        }
    }
    return 1;
}

// Gives a small figure a model, in place of its flat picture. Does nothing if it has one already, or while too many have one (ai_shared counts them).
void RS_blokeLoadModel(OBJbloke *bloke)
{
    if (!bloke->model_handle && RS_aiAddActiveBloke(&ai_shared)) {
        RS_objectSetModelByName(bloke, bloke->RS_getModelName(), 2, 1);
        RS_modelInstanceSetShadowFlags(bloke->model_handle, SHADOW_ON | SHADOW_ONLY_ON_GROUND | SHADOW_SELDOM_REDRAWN);
        RS_objectAddType(bloke, GRP_PRE_RENDER);
        RS_astStartPlaying(*bloke);
        bloke->step_place = bloke->transform.position;
    }
}

void OBJbloke::RS_delete()
{
    if (model_handle) {
        RS_aiRemoveActiveBloke(&ai_shared);
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    RS_weaponsRelease(*this);
    delete this;
}

// It has been destroyed: starts the effects of that at the place where it was hit.
int OBJbloke::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_blokeHit");
    return 1;
}

// Sets the state of a small figure, or keeps it for later while the last one must not change yet.
void RS_blokeSetState(OBJbloke *bloke, int state)
{
    if (bloke->state == (unsigned char)state)
        return;
    if (bloke->state_wait == 0.0f) {
        bloke->state = state;
        bloke->state_wait = 0.2f;
        switch (bloke->state) {
        case BLOKE_MOVES:
            break;
        case BLOKE_STATE_1:
            bloke->state_time = 0.0f;
            break;
        }
    } else {
        bloke->next_state = state;
    }
}

// Empties the list of the small figures' flat pictures.
void RS_figurePicturesClear()
{
    for (int i = 0; i < FIGURE_TEXTURE_COUNT; i++) {
        figure_texture_picture_counts[i] = 0;
        figure_texture_shadow_counts[i] = 0;
    }
    figure_picture_count = 0;
}

// The sphere around a small figure, in the world.
int OBJbloke::RS_calcSphere(Sphere *result)
{
    result->radius = 1.599097f;
    result->center.RS_setSum(transform.position, bloke_box_middle);
    return 1;
}

// The sphere around a small figure, in the world. One variable for all of them: the next call changes it.
const Sphere *OBJbloke::RS_getSphere()
{
    RS_calcSphere(&bloke_sphere);
    return &bloke_sphere;
}

// The box around a small figure, in the world: its axes and its middle, and in velocity the way from there to a corner.
int OBJbloke::RS_calcBox(Transform *result)
{
    const Transform &transform = this->transform;

    result->position.u.values[0] = transform.position.u.values[0];
    result->position.u.values[1] = transform.position.u.values[1] + bloke_box_middle.u.values[1];
    result->position.u.values[2] = transform.position.u.values[2];
    result->rotation[1] = transform.rotation[1];
    result->rotation[0] = transform.rotation[0];
    result->rotation[2] = transform.rotation[2];
    result->velocity = bloke_box_half_size;
    return 1;
}

// The flags that it has at first when it roams, see ROAMING_...
int AIMOVEbloke::RS_getRoamingFlags()
{
    return ROAMING_KEEPS_AXES | ROAMING_LOSS_IGNORED;
}

void OBJblokeRebelPilot::RS_init()
{
    kind = BLOKE_REBEL_PILOT;
    RS_resetBloke(this);
    RS_astLoadAnimations(*this, 0, &bloke_rebel_pilot_animations, "blokeRebelPilot", bloke_rebel_pilot_animation_names,
                         bloke_rebel_pilot_animations.name_count, 0);
    RS_objectAddType(this, GRP_BLOKE_DRAW);
    RS_initWeapon(this);
}

OBJblokeRebelPilotAI *OBJblokeRebelPilotAI::RS_create(int type)
{
    return new OBJblokeRebelPilotAI(type);
}

int OBJblokeRebelPilotAI::RS_initFromLevel(L3Dobject *record)
{
    model_handle = 0;
    RS_aiInit(record, AI_SETS_SIDE, 2);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    kind = BLOKE_REBEL_PILOT;
    RS_resetBloke(this);
    RS_astLoadAnimations(*this, 0, &bloke_rebel_pilot_animations, "blokeRebelPilot", bloke_rebel_pilot_animation_names,
                         bloke_rebel_pilot_animations.name_count, 0);
    RS_objectAddType(this, GRP_BLOKE_DRAW);
    RS_initWeapon(this);
    return 1;
}

void OBJblokeRebelPilotAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJbloke::RS_update();
}

int OBJblokeRebelPilotAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

const char *OBJblokeRebelPilotAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        return common->vrml;
    return 0;
}

// A rebel pilot on foot that the computer controls is destroyed: it starts the effects of that and does not stay in the level.
int OBJblokeRebelPilotAI::RS_destroyObject(Message *message)
{
    RS_destroyed(message);
    return 0;
}

void OBJblokeStormtrooper::RS_init()
{
    RS_blokeStormtrooperInit(this);
}

extern "C" {

void RS_blokeStormtrooperInit(OBJblokeStormtrooper *bloke)
{
    bloke->kind = BLOKE_STORMTROOPER;
    RS_resetBloke(bloke);
    RS_astLoadAnimations(*bloke, 4, &bloke_stormtrooper_animations, "blokeStormtrooper", bloke_stormtrooper_animation_names,
                         bloke_stormtrooper_animations.name_count, 0);
    RS_objectAddType(bloke, GRP_BLOKE_DRAW);
    bloke->RS_initWeapon(bloke);
}

}

AIfire *AIMOVEblokeStormtrooper::RS_getMainWeapon()
{
    return &static_cast<OBJblokeStormtrooperAI *>(object)->weapon;
}

OBJblokeStormtrooperAI *OBJblokeStormtrooperAI::RS_create(int type)
{
    return new OBJblokeStormtrooperAI(type);
}

void OBJblokeStormtrooperAI::RS_delete()
{
    if (model_handle) {
        RS_aiRemoveActiveBloke(&ai_shared);
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    RS_weaponsRelease(*this);
    delete this;
}

void OBJblokeStormtrooperAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJbloke::RS_update();
}

int OBJblokeStormtrooperAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

const char *OBJblokeStormtrooperAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        return common->vrml;
    return 0;
}

void OBJblokeRebelAssaultTrooper::RS_init()
{
    RS_blokeRebelAssaultTrooperInit(this);
}

extern "C" {

void RS_blokeRebelAssaultTrooperInit(OBJblokeRebelAssaultTrooper *bloke)
{
    bloke->kind = BLOKE_REBEL_ASSAULT_TROOPER;
    RS_resetBloke(bloke);
    RS_astLoadAnimations(*bloke, 1, &bloke_assault_trooper_animations, "blokeRebelAssaultTrooper", bloke_assault_trooper_animation_names,
                         bloke_assault_trooper_animations.name_count, 0);
    RS_objectAddType(bloke, GRP_BLOKE_DRAW);
    bloke->RS_initWeapon(bloke);
}

}

AIfire *AIMOVEblokeRebelAssaultTrooper::RS_getMainWeapon()
{
    return &static_cast<OBJblokeRebelAssaultTrooperAI *>(object)->weapon;
}

OBJblokeRebelAssaultTrooperAI *OBJblokeRebelAssaultTrooperAI::RS_create(int type)
{
    return new OBJblokeRebelAssaultTrooperAI(type);
}

void OBJblokeRebelAssaultTrooperAI::RS_delete()
{
    if (model_handle) {
        RS_aiRemoveActiveBloke(&ai_shared);
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    RS_weaponsRelease(*this);
    delete this;
}

void OBJblokeRebelAssaultTrooperAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJbloke::RS_update();
}

int OBJblokeRebelAssaultTrooperAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

const char *OBJblokeRebelAssaultTrooperAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        return common->vrml;
    return 0;
}

void OBJblokeImperialSnowTrooper::RS_init()
{
    RS_blokeImperialSnowTrooperInit(this);
}

extern "C" {

void RS_blokeImperialSnowTrooperInit(OBJblokeImperialSnowTrooper *bloke)
{
    bloke->kind = BLOKE_IMPERIAL_SNOW_TROOPER;
    RS_resetBloke(bloke);
    RS_astLoadAnimations(*bloke, 5, &bloke_snowtrooper_animations, "blokeImperialSnowTrooper", bloke_snowtrooper_animation_names,
                         bloke_snowtrooper_animations.name_count, 0);
    RS_objectAddType(bloke, GRP_BLOKE_DRAW);
    bloke->RS_initWeapon(bloke);
    bloke->laser.shot.color = 4;
}

}

AIfire *AIMOVEblokeImperialSnowTrooper::RS_getMainWeapon()
{
    return &static_cast<OBJblokeImperialSnowTrooperAI *>(object)->weapon;
}

OBJblokeImperialSnowTrooperAI *OBJblokeImperialSnowTrooperAI::RS_create(int type)
{
    return new OBJblokeImperialSnowTrooperAI(type);
}

void OBJblokeImperialSnowTrooperAI::RS_delete()
{
    if (model_handle) {
        RS_aiRemoveActiveBloke(&ai_shared);
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    RS_weaponsRelease(*this);
    delete this;
}

void OBJblokeImperialSnowTrooperAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJbloke::RS_update();
}

int OBJblokeImperialSnowTrooperAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

const char *OBJblokeImperialSnowTrooperAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        return common->vrml;
    return 0;
}

void OBJblokeRebelSnowTrooper::RS_init()
{
    RS_blokeRebelSnowTrooperInit(this);
}

extern "C" {

void RS_blokeRebelSnowTrooperInit(OBJblokeRebelSnowTrooper *bloke)
{
    bloke->kind = BLOKE_REBEL_SNOW_TROOPER;
    RS_resetBloke(bloke);
    RS_astLoadAnimations(*bloke, 2, &bloke_rebel_snowtrooper_animations, "blokeRebelSnowTrooper", bloke_rebel_snowtrooper_animation_names,
                         bloke_rebel_snowtrooper_animations.name_count, 0);
    RS_objectAddType(bloke, GRP_BLOKE_DRAW);
    bloke->RS_initWeapon(bloke);
}

}

AIfire *AIMOVEblokeRebelSnowTrooper::RS_getMainWeapon()
{
    return &static_cast<OBJblokeRebelSnowTrooperAI *>(object)->weapon;
}

OBJblokeRebelSnowTrooperAI *OBJblokeRebelSnowTrooperAI::RS_create(int type)
{
    return new OBJblokeRebelSnowTrooperAI(type);
}

void OBJblokeRebelSnowTrooperAI::RS_delete()
{
    if (model_handle) {
        RS_aiRemoveActiveBloke(&ai_shared);
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    RS_weaponsRelease(*this);
    delete this;
}

void OBJblokeRebelSnowTrooperAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJbloke::RS_update();
}

int OBJblokeRebelSnowTrooperAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

const char *OBJblokeRebelSnowTrooperAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        return common->vrml;
    return 0;
}

void OBJblokeImperialTiePilot::RS_init()
{
    RS_blokeImperialTiePilotInit(this);
}

extern "C" {

void RS_blokeImperialTiePilotInit(OBJblokeImperialTiePilot *bloke)
{
    bloke->kind = BLOKE_TIE_PILOT;
    RS_resetBloke(bloke);
    RS_astLoadAnimations(*bloke, 3, &bloke_tie_pilot_animations, "blokeImperialTiePilot", bloke_tie_pilot_animation_names,
                         bloke_tie_pilot_animations.name_count, 0);
    RS_objectAddType(bloke, GRP_BLOKE_DRAW);
    bloke->RS_initWeapon(bloke);
}

}

OBJblokeImperialTiePilotAI *OBJblokeImperialTiePilotAI::RS_create(int type)
{
    return new OBJblokeImperialTiePilotAI(type);
}

void OBJblokeImperialTiePilotAI::RS_delete()
{
    if (model_handle) {
        RS_aiRemoveActiveBloke(&ai_shared);
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    RS_weaponsRelease(*this);
    delete this;
}

void OBJblokeImperialTiePilotAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJbloke::RS_update();
}

int OBJblokeImperialTiePilotAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

const char *OBJblokeImperialTiePilotAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        return common->vrml;
    return 0;
}

AIfire *OBJblokeImperialTiePilotAI::RS_getMainWeapon()
{
    return &weapon;
}

void OBJblokeWomprat::RS_init()
{
    RS_blokeWompratInit(this);
}

extern "C" {

void RS_blokeWompratInit(OBJblokeWomprat *bloke)
{
    bloke->kind = BLOKE_WOMP_RAT;
    RS_resetBloke(bloke);
    RS_astLoadAnimations(*bloke, 6, &bloke_womp_rat_animations, "blokeWomprat", bloke_womp_rat_animation_names,
                         bloke_womp_rat_animations.name_count, 0);
    RS_objectAddType(bloke, GRP_BLOKE_DRAW);
    bloke->RS_initWeapon(bloke);
}

}

OBJblokeWompratAI *OBJblokeWompratAI::RS_create(int type)
{
    return new OBJblokeWompratAI(type);
}

void OBJblokeWompratAI::RS_delete()
{
    if (model_handle) {
        RS_aiRemoveActiveBloke(&ai_shared);
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    RS_weaponsRelease(*this);
    delete this;
}

int OBJblokeWompratAI::RS_initFromLevel(L3Dobject *record)
{
    model_handle = 0;
    RS_aiInit(record, AI_SETS_SIDE, 2);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    kind = BLOKE_WOMP_RAT;
    RS_resetBloke(this);
    RS_astLoadAnimations(*this, 6, &bloke_womp_rat_animations, "blokeWomprat", bloke_womp_rat_animation_names,
                         bloke_womp_rat_animations.name_count, 0);
    RS_objectAddType(this, GRP_BLOKE_DRAW);
    RS_initWeapon(this);
    return 1;
}

void OBJblokeWompratAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    OBJbloke::RS_update();
}

int OBJblokeWompratAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

const char *OBJblokeWompratAI::RS_getModelName()
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        return common->vrml;
    return 0;
}
