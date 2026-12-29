// The classes FXPDLSparks, FXPDLL3DSparks and PDLDomainPoint.

class type_info;
#pragma implementation "FXPDLSparks"
#pragma implementation "FXPDLL3DSparks"
#pragma implementation "PDLDomainPoint"
#pragma implementation "PDLDomain"

#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "effects/fx.h"
#include "effects/fx_events.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "player/player.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "weapons/laser.h"

// Makes the second coordinate in the picture 256 times smaller.
static const float picture_matrix[2][4] = {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f / 256.0f, 0.0f, 0.0f}};

// Makes both coordinates in the picture 256 times smaller.
static const float picture_matrix_2[2][4] = {{1.0f / 256.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f / 256.0f, 0.0f, 0.0f}};

// Moves a spark for one frame. Returns whether it stays.
int FXPDLSparks::RS_updateParticle(void *particle, float seconds)
{
    Spark *spark = (Spark *)particle;
    float life_time = RS_loadShort(spark->life_time, 7);

    life_time -= seconds;
    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(spark->life_time, life_time, 7);

    Vec3 position;
    Vec3 line;
    Vec3 velocity;
    Vec3 way;

    RS_LOAD_PACKED_VECTOR(velocity, spark->velocity);
    way.RS_setScaled(transform.velocity, seconds * 0.9f);
    position.RS_setAlong(spark->position, velocity, seconds);
    if (!(flags & PDLSYS_NEVER_UPDATED))
        position.RS_add(way);
    line.RS_setDifference(spark->position, position);
    if (!(flags & PDLSYS_NEVER_UPDATED))
        line.RS_add(way);
    if (spark->frame_count++ > 5) {
        float length = spark->length;

        line.RS_scale(length * 0.2f);
        spark->frame_count = 6;
    }
    RS_STORE_PACKED_VECTOR(spark->line, line);
    spark->position = position;
    velocity.RS_addScaled(acceleration, seconds);
    RS_STORE_PACKED_VECTOR(spark->velocity, velocity);

    float color = RS_loadShort(spark->color, 7);
    float color_speed = RS_loadShort(spark->color_speed, 7);
    color += color_speed * seconds;
    if (color > 1.0f)
        color = 1.0f;
    RS_storeShort(spark->color, color, 7);

    float alpha = RS_loadShort(spark->alpha, 7);
    float alpha_speed = RS_loadShort(spark->alpha_speed, 6);
    float step = seconds * (1.0f / 255.0f);
    alpha -= alpha_speed * step;
    if (alpha < 0.0f)
        return 0;
    RS_storeShort(spark->alpha, alpha, 7);
    return 1;
}

// Draws a spark: a line in two colors, and a point at its place.
void FXPDLSparks::RS_drawParticle(void *data, u8 **cursor)
{
    Spark *spark = (Spark *)data;
    Vec3 end;
    Color color;
    Color end_color;
    float place = RS_loadShort(spark->color, 7);

    RS_fxColorRowGet(&color, colors, 15, 0, place * 15.0f);
    place += 0.389f;
    RS_fxColorRowGet(&end_color, colors, 15, 0, place * 15.0f);
    color.a = end_color.a = (u8)(RS_loadShort(spark->alpha, 7) * 255.0f);

    RS_LOAD_PACKED_VECTOR(end, spark->line);
    end.RS_add(spark->position);

    DisplayListWriter writer(*cursor);

    writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
    writer.RS_begin(DISPLAY_LIST_LINE_STRIP, 2);
    RS_WRITE_VECTOR(writer, spark->position);
    writer.RS_write(color.r, color.g, color.b, color.a);
    writer.RS_write((u8)0, (u8)127);
    RS_WRITE_VECTOR(writer, end);
    writer.RS_write(end_color.r, end_color.g, end_color.b, end_color.a);
    writer.RS_write((u8)0, (u8)0);
    writer.RS_begin(DISPLAY_LIST_POINTS, 1);
    RS_WRITE_VECTOR(writer, spark->position);
    writer.RS_write(color.r, color.g, color.b, color.a);
    writer.RS_write((u8)0, (u8)0);
}

// Sets up the graphics chip for drawing sparks.
void FXPDLSparks::RS_preDraw()
{
    fog = RS_vfxFogGet(4);
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, 4);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    GXSetNumTexGens(1);
    GXLoadTexMtxImm((float (*)[4])picture_matrix, 30, 1);
    GXSetTexCoordGen2(0, 1, 4, 30, 0, 125);
    GXEnableTexOffsets(0, 1, 1);
    GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(1);
    fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&spark_globals, 0);
}

// Sets how wide the lines and points of sparks are: thinner far away from the camera.
void FXPDLSparks::RS_preDrawUpdate()
{
    ViewCamera *camera = current_view->camera;
    float distance = RS_estimateSqrt(RS_vec3DistanceSquared(&transform.position, &camera->draw_position) * camera->distance_factor_squared) - 10.0f;
    float scale = RS_clamp(1.0f - RS_clamp(distance, 0.0f, 80.0f) * (1.0f / 80.0f), 0.25f, 1.0f);
    unsigned char width = (unsigned char)(scale * 10.0f) * 6;

    if (width < line_width_min)
        width = line_width_min;
    else if (width > line_width_max)
        width = line_width_max;

    unsigned char point_size = (unsigned char)RS_clamp(width * relative_point_size, 0.0f, 255.0f);
    GXSetLineWidth(width, 5);
    GXSetPointSize(point_size, 5);
}

// Whether a view sees their bounds, and a camera is not further away than the last distance of lod.
static inline int isVisible(const FXPARAM_GenericSparks *params, const Transform *transform)
{
    Sphere sphere = params->bsphere.RS_getSphere();
    Matrix34 matrix;

    Mtx43ToMtxScaled(transform, matrix);
    PSMTXMultVec(&sphere.center, matrix, &sphere.center);
    if (sphere.radius > 0.0f && !RS_visibleWithinRange(&sphere, 0.0f))
        return 0;
    return RS_camerasGetNearestZoomedDistance(&sphere.center) < params->lod.distances[2];
}

// Makes sparks with their glow where something was hit, at a place, or at an object, if a camera is near enough. Hits by players always get them, and
// another glow; the others only once in 4 frames.
void RS_fxSpawnGenericSparks(R3Object *object, const EffectPlace *place, const FXPARAM_GenericSparks *params)
{
    R3Object *owner = 0;
    Transform transform;

    if (place->message && place->message->hit) {
        if (place->message->direction) {
            // They fly back to where the shot came from, more or less.
            Vec3 direction;

            direction.RS_setDifference(place->message->hit->normal_2, *place->message->direction);
            if (RS_vec3Normalize(&direction) >= 0.000001f)
                RS_transformFromUp(&transform, &place->message->hit->position, &direction);
            else
                RS_transformFromUp(&transform, &place->message->hit->position, &place->message->hit->normal_2);
        } else {
            RS_transformFromUp(&transform, &place->message->hit->position, &place->message->hit->normal_2);
        }
        owner = RS_handleToObject(place->message->sender_handle);
    } else if (place->transform) {
        transform = *place->transform;
    } else if (object) {
        transform = object->transform;
    } else {
        return;
    }

    RS_mtxRotateLocalAxisDeg(&transform, 0, RS_randRange(-params->spreadAngle, params->spreadAngle));
    RS_mtxRotateLocalAxisDeg(&transform, 2, RS_randRange(-params->spreadAngle, params->spreadAngle));

    if (!isVisible(params, &transform))
        return;

    bool is_from_player = owner && RS_objOwnerPlayerIndex(owner) >= 0;

    if (!is_from_player && current_game->frame < spark_globals.next_frame)
        return;
    spark_globals.last_frame = current_game->frame;
    spark_globals.next_frame = current_game->frame + 4;

    int id = RS_pdlCreate<FXPDLSparks>(2, 1, params->sizeOfPool);
    FXPDLSparks *sparks = dynamic_cast<FXPDLSparks *>(PDLManager::RS_getPtrById(id));

    if (sparks) {
        sparks->RS_setPlace(&transform);
        sparks->params = params;

        float density = params->density * 100.0f;

        sparks->emit_count = fn_8003E69C(density * params->duration);
        sparks->emit_rate = density;
        sparks->emit_rate_random = density * 0.1f;
        sparks->emit_rate_decrease = sparks->emit_rate_decrease_decrease = 0.0f;
        sparks->new_life_time = params->lifeTime * 0.5f;
        sparks->new_life_time_random = params->lifeTime * 0.5f;
        if (current_game->has_gravity)
            sparks->acceleration.RS_set(0.0f, params->gravity, 0.0f);
        else
            sparks->acceleration.RS_clear();
        sparks->directions.RS_setAngles(0.0f, params->openAngle, 0.0f, params->openAngle);
        sparks->directions.RS_setSpeed(params->speed * 0.5f, params->speed * 0.5f);
        if (params->colorPaletteIndex >= 0)
            sparks->colors = spark_globals.palettes[params->colorPaletteIndex > 7 ? 7 : params->colorPaletteIndex];
        else
            sparks->colors = explosion_light_colors;
        sparks->line_width_min = (unsigned char)RS_clamp(params->lineWidthMin * 6.0f, 0.0f, 255.0f);
        sparks->line_width_max = (unsigned char)RS_clamp(params->lineWidthMax * 6.0f, 0.0f, 255.0f);
        sparks->relative_point_size = params->relativePointSize;
        if (object)
            sparks->RS_attachToPart(place->owner, -1, 0, &transform, 0, 1);
        sparks->lod = &params->lod;

        if (params->glowSize > 0.0f && current_game->frame >= spark_globals.next_glow_frame) {
            Vec3 position;
            GlowSettings glow;

            spark_globals.next_glow_frame = current_game->frame + 20;
            if (place->message && place->message->hit) {
                const GroundHit *hit = place->message->hit;
                const Vec3 *up = &hit->normal_2;

                position.RS_setAlong(hit->position, *up, current_game->has_no_landscape ? 4.0f : 0.08f);
            } else {
                position.RS_setAlong(transform.position, transform.rotation[1], current_game->has_no_landscape ? 4.0f : 0.2f);
            }
            glow.RS_reset();
            glow.RS_setStill(&position, params->glowTime, params->glowSize, params->glowSizeSpeed, params->glowAlphaSpeed, 0);
            glow.attached_to = id;
            RS_glowAdd(&glow);
        }
        RS_pdlSetData(id, params);
    }

    if (is_from_player && current_game->has_no_landscape && current_game->frame >= spark_globals.next_flash_frame) {
        Vec3 position;
        GlowSettings glow;

        spark_globals.next_flash_frame = current_game->frame + 20;
        if (place->message && place->message->hit) {
            const GroundHit *hit = place->message->hit;
            const Vec3 *up = &hit->normal_2;

            position.RS_setAlong(hit->position, *up, current_game->has_no_landscape ? 4.0f : 0.2f);
        } else {
            position.RS_setAlong(transform.position, transform.rotation[1], current_game->has_no_landscape ? 4.0f : 0.2f);
        }
        glow.RS_reset();
        glow.RS_setStill(&position, retrace_seconds * 3.0f, 50.0f, 0.0f, 0.0f, 2);
        glow.distance_fade = 0.0002f;
        glow.attached_to = id;
        RS_glowAdd(&glow);
    }
}

// Gives an effect for sparks its settings and its place. object: that they come from, or 0.
void FXPDLL3DSparks::RS_init(R3Object *object, const EffectPlace *place, const FXPARAM_L3DCustomSparks *params)
{
    this->params = params;

    if (object) {
        if (place->message && place->message->hit) {
            // They fly back to where the shot came from, more or less.
            Transform transform;

            if (place->message->direction) {
                Vec3 direction;
                direction.RS_setDifference(place->message->hit->normal_2, *place->message->direction);
                if (RS_vec3Normalize(&direction) >= 1e-6f)
                    RS_transformFromUp(&transform, &place->message->hit->position, &direction);
                else
                    RS_transformFromUp(&transform, &place->message->hit->position, &place->message->hit->normal_2);
            } else {
                RS_transformFromUp(&transform, &place->message->hit->position, &place->message->hit->normal_2);
            }

            PDLSystem::RS_setTransform(&transform);
        } else {
            PDLSystem::RS_setTransform(&object->transform);
        }

        if (this->params->pAttached)
            PDLSystem::RS_attachToObject(place->owner);
    } else {
        PDLSystem::RS_setTransform(place->transform);
        if (place->owner != -1)
            PDLSystem::RS_attachToObject(place->owner);
    }

    lod = &params->lod;

    if (object && params->pLocName) {
        int part = RS_modelInstanceFindName(object->model_handle, params->pLocName);
        PDLSystem::RS_attachToPart(place->owner, part, 0, 0, &params->pOffset, 0);
    }

    positions.RS_setRadius(params->emitRadiusMin, params->emitRadiusMax);
    positions.RS_setHeight(params->emitHeightMin, params->emitHeightMax);
    // BUG: the last argument is how much can be added to the speed, but it gets the highest speed itself. So these sparks can fly as fast as
    // emitSpeedMin + emitSpeedMax.
    directions.RS_setSpeed(params->emitSpeedMin, params->emitSpeedMax);
    directions.RS_setAngles(params->emitAngleMin, params->emitAngleMax, params->emitAngleMin, params->emitAngleMax);

    emitter_life_time = params->emitterLifeTime;
    emit_rate_decrease_decrease = 0.0f;
    emit_rate_decrease = 0.0f;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = RS_randIntRange(params->minSparksPerBurst, params->maxSparksPerBurst);
    emit_rate = params->releasePerSecMin;
    emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
    pause = params->pauseAfterBurst * RS_randIntMax(params->pauseMaxMultiplier);
    has_sparks_in_burst = 0;

    if (params->preRoll != 0.0f)
        PDLSystem::RS_preRoll(params->preRoll, retrace_seconds);
}

// The first part of the update of sparks with their own settings: after a burst and its pause the next one starts, their glow flickers, and after
// the life time of the emitter no more of them are made.
void FXPDLL3DSparks::RS_startUpdate(float seconds)
{
    if ((flags & PDLSYS_IS_STOPPING) == 0) {
        if (emit_count == 0) {
            if (pause > 0.0f)
                pause -= seconds;
            if (pause <= 0.0f) {
                emit_count = RS_randIntRange(params->minSparksPerBurst, params->maxSparksPerBurst);
                emit_rate = params->releasePerSecMin;
                emit_rate_random = params->releasePerSecMax - params->releasePerSecMin;
                pause = params->pauseAfterBurst * RS_randIntMax(params->pauseMaxMultiplier);
            }
            has_sparks_in_burst = 0;
        } else if (has_sparks_in_burst && seconds > 0.0f) {
            RS_colourLerp(&glow_color, &params->glowColor1, &params->glowColor2, RS_randFloat());

            int intensity = RS_randIntRange(params->glowIntensityMin, params->glowIntensityMax);
            float alpha = glow_color.a * (1.0f / 255.0f);

            alpha *= intensity;
            glow_color.a = (u8)alpha;
        }
    } else {
        has_sparks_in_burst = 0;
    }

    if (emitter_life_time > 0.0f) {
        emitter_life_time -= seconds;
        if (emitter_life_time <= 0.0f)
            flags |= PDLSYS_IS_STOPPING;
    }

    drawn_counts[1] = 0;
    drawn_counts[0] = 0;
    has_matrix = 0;
}

// Sets up a new spark of an effect with its own settings.
void FXPDLL3DSparks::RS_emit(void *particle)
{
    L3DSpark *spark = static_cast<L3DSpark *>(particle);
    float value;
    short speed;

    has_sparks_in_burst = 1;
    positions.RS_getRandomPoint(&spark->position);
    if (params->inLocalCoords) {
        spark->speed = directions.RS_getPackedRandomDirection(&spark->direction.x, &spark->direction.y, &spark->direction.z, &speed, 0,
                                                              &spark->position);
    } else {
        spark->speed = directions.RS_getPackedRandomDirection(&spark->direction.x, &spark->direction.y, &spark->direction.z, &speed, matrix,
                                                              &spark->position);
        PSMTXMultVec(&spark->position, matrix, &spark->position);
    }
    value = 1.0f;
    RS_storeShort(spark->alpha, value, 7);
    value = params->lifetime * RS_randIntRange(1, params->lifetimeMaxMultiplier < 1
            ? 1 : params->lifetimeMaxMultiplier);
    RS_storeShort(spark->life_time, value, 7);
    value = params->length * RS_randIntRange(1, params->lengthMaxMultiplier < 1
            ? 1 : params->lengthMaxMultiplier);
    RS_storeShort(spark->length, value, 7);
    value = RS_randRange(params->fadeSpeedMin, params->fadeSpeedMax) * (1.0f / 255.0f);
    RS_storeShort(spark->alpha_speed, value, 7);
    spark->color = RS_randIntMax(2);
}

// Draws a spark with its own settings: a line that fades towards its end, with a point at its front. Before the first one of each view it draws the glow that they come
// from.
void FXPDLL3DSparks::RS_drawParticle(void *data, u8 **cursor)
{
    L3DSpark *spark = (L3DSpark *)data;
    Vec3 seen_place;

    PSMTXMultVec(&seen_place, pdl_views[pdl_view_number]->camera->view_matrix[0],
                 params->inLocalCoords ? &transform.position : &spark->position);

    // The further away, the thinner the line, so that it always looks the same.
    u8 width = (u8)RS_clamp(-pdl_views[pdl_view_number]->camera->projection[1][1] / seen_place.u.values[2] * params->counterscaleDistance,
                            params->counterScaleMinSize, params->counterScaleMaxSize);
    u8 point_size = (u8)RS_min(width * params->frontPointScale, 255.0f);
    float length = RS_loadShort(spark->length, 7);
    Vec3 end;

    spark->RS_getEnd(end, length);

    float alpha = RS_loadShort(spark->alpha, 7);
    DisplayListWriter writer(*cursor);

    if (++drawn_counts[pdl_view_number] == 1 && has_sparks_in_burst && params->glowSize > 0.0f) {
        static Vec3 origin = VEC3(0.0f, 0.0f, 0.0f);
        const Vec3 *middle;
        const Matrix34 *facing;
        Matrix34 local_facing;

        if (params->inLocalCoords) {
            if (!has_matrix) {
                Mtx43ToMtxScaled(&transform, from_world);
                RS_mtxInverseNoScale(from_world, from_world);
                has_matrix = 1;
            }
            PSMTXConcat(local_facing, from_world, pdl_views[pdl_view_number]->camera->facing_matrix[0]);
            facing = &local_facing;
            middle = &origin;
        } else {
            middle = &transform.position;
            facing = &pdl_views[pdl_view_number]->camera->facing_matrix[0];
        }

        float size = params->glowSize;
        Vec3 corner_b;
        Vec3 corner_a;
        Vec3 right;
        Vec3 up;

        RS_SET_FACING_AXES(right, up, *facing, 0.0f, 1.0f);
        RS_SET_CORNERS(corner_a, corner_b, right, up, size);

        DisplayListWriter glow(*cursor);

        glow.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
        glow.RS_begin(DISPLAY_LIST_QUADS, 4);
        RS_WRITE_SUM(glow, *middle, corner_a);
        glow.RS_write(glow_color.r, glow_color.g, glow_color.b, glow_color.a);
        glow.RS_write((u8)0, (u8)0);
        RS_WRITE_SUM(glow, *middle, corner_b);
        glow.RS_write(glow_color.r, glow_color.g, glow_color.b, glow_color.a);
        glow.RS_write((u8)255, (u8)0);
        RS_WRITE_DIFFERENCE(glow, *middle, corner_a);
        glow.RS_write(glow_color.r, glow_color.g, glow_color.b, glow_color.a);
        glow.RS_write((u8)255, (u8)255);
        RS_WRITE_DIFFERENCE(glow, *middle, corner_b);
        glow.RS_write(glow_color.r, glow_color.g, glow_color.b, glow_color.a);
        glow.RS_write((u8)0, (u8)255);
    }

    if (width == 0 || point_size == 0)
        return;

    const Color &front = params->colors[spark->color].from;
    const Color &back = params->colors[spark->color].to;

    writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
    writer.RS_loadDrawRegister(BP_LINE_POINT_SIZE | point_size << 8 | width);
    writer.RS_begin(DISPLAY_LIST_LINE_STRIP, 2);
    RS_WRITE_VECTOR(writer, end);
    writer.RS_write(back.r, back.g, back.b, (u8)(back.a * alpha));
    writer.RS_write((u8)0, (u8)0);

    u8 front_alpha = (u8)(front.a * alpha);

    RS_WRITE_VECTOR(writer, spark->position);
    writer.RS_write(front.r, front.g, front.b, front_alpha);
    writer.RS_write((u8)0, (u8)127);
    writer.RS_begin(DISPLAY_LIST_POINTS, 1);
    RS_WRITE_VECTOR(writer, spark->position);
    writer.RS_write(front.r, front.g, front.b, front_alpha);
    writer.RS_write((u8)0, (u8)0);
}

// Sets up the graphics chip for drawing sparks that are lines.
void FXPDLL3DSparks::RS_preDraw()
{
    fog = RS_vfxFogGet(4);
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, 4);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 0, 0);
    GXSetNumTexGens(1);
    GXLoadTexMtxImm((float (*)[4])picture_matrix_2, 30, 1);
    GXSetTexCoordGen2(0, 1, 4, 30, 0, 125);
    GXEnableTexOffsets(0, 1, 1);
    GXSetBlendMode(1, 4, 1, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetNumChans(1);
    fn_7F63965C(4, 0, 1, 1, 0, 0, 2);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetVtxAttrFmt(0, 13, 1, 0, 0);
    GXSetCurrentMtx(0);
    fn_7F63A210(&spark_globals, 0);
}

// Makes sparks. Returns the effect's handle, or -1.
int RS_fxSpawnCustomSparks(R3Object *object, const EffectPlace &place, const FXPARAM_L3DCustomSparks *params)
{
    int id = RS_pdlCreate<FXPDLL3DSparks>(7, 10, params->sizeOfPool);
    FXPDLL3DSparks *sparks = dynamic_cast<FXPDLL3DSparks *>(PDLManager::RS_getPtrById(id));

    if (!sparks)
        return PDL_INVALID_ID;
    sparks->RS_init(object, &place, params);
    RS_pdlSetData(id, params);
    return id;
}

extern "C" {

// Loads the texture and the colors of generic sparks, at the start of a level.
void RS_fxSparksInit()
{
    RS_memClear(&spark_globals, sizeof(spark_globals));
    RS_textureInitFromFile(&spark_globals, 0, RS_packagesFindFile("SFXLightFlash", 0), 0, 0, 0.0f);
    spark_globals.palettes = (const Color (*)[16])RS_packagesFindFile("particlePalette", 0);
}

// Makes the graphics chip forget its textures.
void RS_fxSparksFree()
{
    RS_textureCacheRemoveAllTextures();
}

}

// The object that they belong to is gone. They stay.
int FXPDLSparks::RS_onOwnerGone()
{
    return 1;
}

const Sphere *FXPDLSparks::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

// Deletes all systems of sparks: when a cutscene is loaded, and when it is over.
void RS_fxSparksRemoveAll()
{
    PDLManager::RS_deleteIf(RS_pdlIsGenericSparks);
}

FXPDLSparks::FXPDLSparks(int max_particles) : PDLSystem(sizeof(Spark), max_particles)
{
    flags |= 0x300;
}

FXPDLSparks::~FXPDLSparks()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLSparks::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 4), PACKED_FORMAT(PACKED_S16, 9));
}

// Sets up a new spark: where it starts, a random velocity, and how fast it fades.
void FXPDLSparks::RS_emit(void *particle)
{
    Spark *spark = static_cast<Spark *>(particle);
    Vec3 velocity;

    spark->position = position;
    spark->line.x = spark->line.y = spark->line.z = 0;
    directions.RS_getRandomVelocity(&velocity, 0);
    fn_8003E8E0(&velocity, matrix, &velocity);
    RS_STORE_PACKED_VECTOR(spark->velocity, velocity);
    RS_storeShort(spark->life_time, life_time, 7);
    spark->color = 0;
    RS_storeShort(spark->alpha, 1.0f, 7);
    RS_storeShort(spark->color_speed, RS_randRange(params->colorSpeedMin, params->colorSpeedMax), 7);
    RS_storeShort(spark->alpha_speed, RS_randRange(params->alphaSpeedMin, params->alphaSpeedMax), 6);
    spark->length = (unsigned char)RS_min(RS_randRange(params->lengthMin, params->lengthMax) * 5.0f, 255.0f);
    spark->frame_count = 0;
}

// The object that they belong to is gone. They stay.
int FXPDLL3DSparks::RS_onOwnerGone()
{
    return 1;
}

const Sphere *FXPDLL3DSparks::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLL3DSparks::FXPDLL3DSparks(int max_particles) : PDLSystem(sizeof(L3DSpark), max_particles)
{
    flags |= 0xb00;
}

FXPDLL3DSparks::~FXPDLL3DSparks()
{
    PDLSystem::RS_leaveManager();
}

void FXPDLL3DSparks::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S8, 7), PACKED_FORMAT(PACKED_S16, 9));
}

// Moves a spark for one frame. Returns whether it stays.
int FXPDLL3DSparks::RS_updateParticle(void *particle, float seconds)
{
    L3DSpark *spark = (L3DSpark *)particle;
    float life_time = RS_loadShort(spark->life_time, 7);

    life_time -= seconds;
    if (life_time <= 0.0f)
        return 0;
    RS_storeShort(spark->life_time, life_time, 7);

    Vec3 velocity;
    RS_LOAD_PACKED_VECTOR(velocity, spark->direction);
    velocity.RS_scale(spark->speed);
    spark->position.RS_addScaled(velocity, seconds);
    velocity.u.values[1] -= params->gravity * seconds;
    spark->speed = RS_vec3Normalize(&velocity);
    RS_STORE_PACKED_VECTOR(spark->direction, velocity);

    float alpha = RS_loadShort(spark->alpha, 7);
    float alpha_speed = RS_loadShort(spark->alpha_speed, 7);
    alpha -= alpha_speed * seconds;
    if (alpha <= 0.0f)
        return 0;
    RS_storeShort(spark->alpha, alpha, 7);
    return 1;
}

// Sets the matrix for sparks: from their own place, or from the world.
void FXPDLL3DSparks::RS_preDrawUpdate()
{
    if (params->inLocalCoords) {
        Matrix34 matrix;

        Mtx43ToMtxScaled(&transform, matrix);
        PSMTXConcat(matrix, current_view->camera->view_matrix[0], matrix);
        GXLoadPosMtxImm(matrix, 0);
    } else {
        GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);
    }
}

// Whether a particle system is one of generic sparks.
int RS_pdlIsGenericSparks(PDLSystem *system)
{
    return dynamic_cast<FXPDLSparks *>(system) ? 1 : 0;
}
