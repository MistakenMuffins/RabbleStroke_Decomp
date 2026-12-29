#include "graphics/rendering.h"
#include "levels/level.h"
#include "models/volumetric_shadow.h"

// The two kinds of volumetric shadows.
OLEMAboneShadow bone_shadows;

OLEMAprimShadow prim_shadows;

// Makes the picture darker where the volumetric shadows are, after RS_volumetricShadowsDraw: their sides have left something in the alpha of the picture there.
void RS_volumetricShadowsDarken()
{
    Viewport *viewport = current_view->viewport;

    if (viewport->pixel_format != 1)
        return;

    RS_viewportClearAlphaUser(viewport);
    if (!views_have_shadows[current_view_number] || !level_shadow_alpha || !*level_shadow_alpha)
        return;

    RS_viewportUseFlatProjection(viewport);

    TextureObject *texture = &post_fx->alpha_texture;
    RS_viewportCopyToTexture(viewport, texture, COPY_CLEARS_ALPHA, GX_CTF_A8, 0);
    RS_shadingResetMaterial(shading_state);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCCLR, LOGIC_OLD);
    GXSetZMode(0, 7, 0);
    GXSetZCompLoc(1);
    GXSetAlphaCompare(7, 0, 1, 7, 0);
    setTevRegisterAlpha(1, *level_shadow_alpha);
    setTevColorOperation(0, 8, 15, 3, 15, 0, 8, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 7, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 0, 0, 255);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetNumChans(0);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    fn_7F63A210(texture, 0);
    GXSetCurrentMtx(60);
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S8, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    GXSetClipMode(0);
    GXBegin(DISPLAY_LIST_QUADS, 0, 4);
    RS_writeNormal(-1, 1, -100);
    RS_writeSignedTexCoord(0, 0);
    RS_writeNormal(1, 1, -100);
    RS_writeSignedTexCoord(1, 0);
    RS_writeNormal(1, -1, -100);
    RS_writeSignedTexCoord(1, 1);
    RS_writeNormal(-1, -1, -100);
    RS_writeSignedTexCoord(0, 1);
    RS_viewportSetProjection(viewport);
}

// Works out how far a volumetric shadow has to reach in each direction to go through everything that is in view, and whether it may come too near to the
// camera. Returns 0 if it can't be seen at all.
int RS_volumetricShadowGetReach(OLEMAsimpleShadow *, Matrix34, const Sphere *sphere, const ShadowCaster *caster, float *near_length,
                                float *far_length, bool *is_near_camera)
{
    ViewCamera *camera = current_view->camera;
    Vec3 far_place;
    Vec3 near_place;
    Vec3 direction; // to the light

    switch (caster->light.kind) {
    case SHADOW_LIGHT_DIRECTION:
        direction.RS_setNegative(caster->light.vector);
        break;
    case SHADOW_LIGHT_POSITION:
        direction.RS_setDifference(caster->light.vector, sphere->center);
        RS_vec3Normalize(&direction);
        break;
    }
    far_place.RS_setBehind(sphere->center, direction, caster->length);

    Vec3 start = sphere->center;
    Vec3 end;
    Vec3 middle = start;
    end.RS_setBehind(sphere->center, direction, caster->length);
    int is_far_cut = 0;
    int is_near_cut = 0;
    for (unsigned int i = 1; i < 5; i++) { // the four sides of what the camera sees
        const Vec3 &normal = camera->plane_normals[i];
        float start_distance = start.RS_dot(normal) - camera->plane_distances[i];
        float end_distance = end.RS_dot(normal) - camera->plane_distances[i];

        if (start_distance > sphere->radius && end_distance < 0.0f) {
            Vec3 way;

            way.RS_setDifference(start, end);
            is_near_cut = 1;
            float length = RS_vec3Normalize(&way);
            float part = RS_abs(end_distance);
            float whole = part + RS_abs(start_distance);
            length = length * part / whole;
            start.RS_setAlong(end, way, length);
            start.RS_setAlong(start, direction, sphere->radius / normal.RS_dot(direction));
        } else if (start_distance < 0.0f && end_distance > sphere->radius) {
            Vec3 way;

            way.RS_setDifference(end, start);
            is_far_cut = 1;
            float length = RS_vec3Normalize(&way);
            float part = RS_abs(start_distance);
            float whole = part + RS_abs(end_distance);
            length = length * part / whole;
            end.RS_setAlong(start, way, length);
            end.RS_setAlong(end, direction, sphere->radius / normal.RS_dot(direction));
        } else if (start_distance > sphere->radius && end_distance > sphere->radius) {
            return 0;
        }
    }
    *near_length = RS_vec3Distance(&start, &middle);
    *far_length = RS_vec3Distance(&end, &middle);
    near_place.RS_setBehind(sphere->center, direction, *near_length);
    far_place.RS_setBehind(sphere->center, direction, *far_length);

    float radius = sphere->radius;
    float plane_distance = camera->forward[0].RS_dot(camera->draw_position) + camera->near_distance;
    float near_depth = camera->forward[0].RS_dot(near_place) - plane_distance;
    float far_depth = camera->forward[0].RS_dot(far_place) - plane_distance;
    if (near_depth < 0.0f && far_depth > 0.0f || near_depth > 0.0f && far_depth < 0.0f)
        *is_near_camera = 1;
    else if (RS_abs(near_depth) <= radius || RS_abs(far_depth) <= radius)
        *is_near_camera = 1;
    else
        *is_near_camera = 0;
    if (!*is_near_camera) {
        float near_size = (radius * camera->projection[0][0] - near_depth * camera->projection[0][2]) / near_depth;
        float far_size = (radius * camera->projection[0][0] - far_depth * camera->projection[0][2]) / far_depth;

        if (is_near_cut && near_size > 0.5f || is_far_cut && far_size > 0.5f)
            *is_near_camera = 1;
        else if (near_size > 1.0f || far_size > 1.0f)
            *is_near_camera = 1;
    }
    return 1;
}

// Sets up the drawing of the sides of volumetric shadows: in one color, and only where the picture is not in front of them.
void RS_volumetricShadowsSetupDraw(OLEMAsimpleShadow *)
{
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, 15, 15, 15, 2, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 7, 7, 1, 0, 0, 1, 0, 0);
    fn_7F63B978(0, 255, 255, 4);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetZCompLoc(1);
    GXSetChanAmbColor(4, shadow_side_color);
    GXSetChanMatColor(4, shadow_side_color);
    fn_7F63965C(4, 1, 0, 0, 0, 0, 2);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
}

// Returns whether a volumetric shadow can be seen: from its model as far as it reaches away from the light.
int RS_volumetricShadowIsInView(OLEMAsimpleShadow *, const Sphere *sphere, Matrix34, const ShadowCaster *caster)
{
    Vec3 direction; // to the light
    Vec3 start;
    Vec3 end;
    Vec3 middle;

    switch (caster->light.kind) {
    case SHADOW_LIGHT_DIRECTION:
        direction.RS_setNegative(caster->light.vector);
        break;
    case SHADOW_LIGHT_POSITION:
        direction.RS_setDifference(caster->light.vector, sphere->center);
        RS_vec3Normalize(&direction);
        break;
    }
    start.RS_setAlong(sphere->center, direction, sphere->radius);
    end.RS_setBehind(sphere->center, direction, caster->length + sphere->radius);
    middle.RS_setScaledSum(start, end, 0.5f);
    float radius = RS_vec3Distance(&start, &end) * 0.5f;
    return RS_sphereInView(&middle, radius, &current_view->camera->planes);
}

// Notes the volumetric shadow of a mini instance for this frame. length: how far it reaches.
void RS_volumetricShadowsAddMini(MiniInstance *instance, Matrix34 matrix, float length)
{
    RS_primShadowAddMini(&prim_shadows, instance, matrix, length);
}

// Draws the sides of all volumetric shadows of a view into the alpha of its picture, before RS_volumetricShadowsDarken makes the picture darker there.
void RS_volumetricShadowsDraw()
{
    Viewport *viewport = current_view->viewport;
    int is_hidden = viewport->pixel_format != 1;

    if (!is_hidden)
        RS_viewportSetAlphaUser(viewport, "volumetric shadows");

    int bone_view = current_view_number;
    views_have_shadows[bone_view] = bone_shadows.OLEMAboneShadow::RS_drawAll(is_hidden);
    int prim_view = current_view_number;
    views_have_shadows[prim_view] |= prim_shadows.OLEMAprimShadow::RS_drawAll(is_hidden);
}

// Gets both kinds of volumetric shadows ready, when the game starts.
void RS_volumetricShadowsInit()
{
    RS_boneShadowInit(&bone_shadows);
    RS_primShadowInit(&prim_shadows);
}

// Gets the volumetric shadows ready for a level. The one on Ralltiir may have more of them.
void RS_volumetricShadowsLoad(const unsigned char *volumetric_shadow_alpha)
{
    for (unsigned int i = 0; i < SHADOW_VIEWS; i++)
        views_have_shadows[i] = 0;
    RS_volumetricShadowsCreateEntries(&bone_shadows, 64);
    if (dynamic_cast<LEVEL_L_03_Ralltiir *>(current_level))
        RS_volumetricShadowsCreateEntries(&prim_shadows, 256);
    else
        RS_volumetricShadowsCreateEntries(&prim_shadows, 64);
    level_shadow_alpha = volumetric_shadow_alpha;
}

// Frees what the volumetric shadows have for a level.
void RS_volumetricShadowsFree()
{
    level_shadow_alpha = 0;
    RS_volumetricShadowsFreeEntries(&bone_shadows);
    RS_volumetricShadowsFreeEntries(&prim_shadows);
}

// Constructor of a ShadowCaster.
ShadowCaster::ShadowCaster()
{
    RS_init();
}

// Sets the graphics chip back to what everything but the volumetric shadows needs.
void RS_volumetricShadowsEndDraw(OLEMAsimpleShadow *)
{
    Viewport *viewport = current_view->viewport;

    RS_viewportSetWritesColor(viewport, 1);
    RS_viewportSetWritesAlpha(viewport, 0);
    GXSetClipMode(0);
}

// Draws the sides of one shadow, if it was added in this frame.
void RS_volumetricShadowDraw(ShadowEntry *entry, int is_stencil)
{
    if (mesh_frame != entry->frame)
        return;

    Viewport *viewport = current_view->viewport;

    if (is_stencil) {
        GXSetCullMode(1);
        GXSetTevColor(1, volumetric_shadow_draw_color);
        RS_viewportSetWritesColor(viewport, 1);
        RS_viewportSetWritesAlpha(viewport, 0);
        GXSetZMode(1, 3, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_INVSRCALPHA, 0);
    } else {
        GXSetTevColor(1, volumetric_shadow_count_color);
        RS_viewportSetWritesColor(viewport, 0);
        RS_viewportSetWritesAlpha(viewport, 1);
        GXSetZMode(1, 6, 0);
    }
    GXSetClipMode(entry->RS_isFarFromCamera() ? 1 : 0);
    entry->shadow->RS_draw(entry->model_data, entry->caster, entry, is_stencil);
}

// Makes what an instance of a model needs to throw a volumetric shadow; its length depends on the size of the model.
void *RS_volumetricShadowCreateCaster(void *model_data, ModelInstance *instance)
{
    if (!model_data)
        return 0;

    ShadowCaster *caster = new ShadowCaster;
    caster->length = RS_animGetSphere(&instance->animation)->radius * 8.0f;
    return caster;
}

void RS_volumetricShadowFreeCaster(void *, void *caster, ModelInstance *)
{
    ShadowCaster *shadow_caster = (ShadowCaster *)caster;

    if (shadow_caster)
        delete shadow_caster;
}

// Takes the memory for the shadows of each view, for a level.
void RS_volumetricShadowsCreateEntries(OLEMAsimpleShadow *shadow, unsigned int capacity)
{
    unsigned int i;

    shadow->capacity = capacity;
    for (i = 0; i < SHADOW_VIEWS; i++) {
        shadow->counts[i] = 0;
        shadow->entries[i] = 0;
    }
    for (i = 0; i < RS_viewGetCount(); i++)
        shadow->entries[i] = new ShadowEntry[shadow->capacity];
    for (; i < SHADOW_VIEWS; i++)
        shadow->entries[i] = 0;
    shadow->RS_start();
}

// Frees the memory of the shadows after a level.
void RS_volumetricShadowsFreeEntries(OLEMAsimpleShadow *shadow)
{
    shadow->RS_end();
    for (unsigned int i = 0; i < SHADOW_VIEWS; i++)
        delete[] shadow->entries[i];
}
