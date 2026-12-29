// The class FXPDLTwister.

class type_info;
#pragma implementation "FXPDLTwister"

#include "ai/homing.h"
#include "effects/effect.h"
#include "effects/effect_params.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "player/player.h"
#include "shading/tev.h"
#include "weapons/laser.h"

// How a ring stands.
struct RingPose {
    Vec3 angles; // in radians
    Vec3 smooth_angles;
    Vec3 smooth_position;
};

// How the rings get wider from the bottom of a twister to its top.
enum {
    TWISTER_SHAPE_TANGENT = 0,
    TWISTER_SHAPE_WIDE_TANGENT = 1,
    TWISTER_SHAPE_SQUARE = 2,
    TWISTER_SHAPE_SINE = 3
};

#define RADIANS_PER_DEGREE 0.017453292f

// Makes the second coordinate in the picture 256 times smaller.
static const float picture_matrix[2][4] = {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f / 256.0f, 0.0f, 0.0f}};

// Moves one ring of a twister. It is pulled towards a random place, and later towards the next one as well; when it is too far
// from the middle it is pulled back. It leans in the direction in which it has gone.
void TwisterRing::RS_update(float seconds)
{
    if (seconds == 0.0f)
        return;

    Vec3 way;
    Vec3 next_way;

    way.RS_setDifference(place, transform.position);
    next_way.RS_setDifference(next_place, place);
    velocity.RS_addScaled(way, seconds);
    if (place_time > 0.5f) {
        next_way.RS_setDifference(next_place, transform.position);
        velocity.RS_addScaled(next_way, seconds);
    }
    transform.position.RS_addScaled(velocity, seconds * displace_speed);

    Vec3 to_middle;

    to_middle.RS_setDifference(rest.position, transform.position);

    float distance = RS_vec3Length(&to_middle);

    if (distance >= displace_scale)
        velocity.RS_addScaled(to_middle, RS_sqrt(distance - displace_scale) * RS_min(seconds * 60.0f, 1.0f));

    place_time += seconds * places_per_second;
    if (place_time > 1.0f) {
        place_time -= 1.0f;
        RS_setNextPlace();
        previous_place = transform.position;
    }

    way.RS_setDifference(transform.position, last_position);

    Vec3 position = transform.position;

    transform = rest;
    transform.position = position;

    Vec3 axis;
    Vec3 direction;

    if (VecNormalize(&direction, &way) > 0.000001f) {
        Quaternion rotation;

        RS_vec3Cross(&axis, &rest.rotation[1], &direction);

        float angle = RS_acos(rest.rotation[1].RS_dot(direction));

        angle *= RS_toDegrees(tilt_scale);
        angle = RS_min(angle, tilt_max);
        RS_quatFromAxisDeg(&rotation, &axis, angle);
        RS_transformRotate(&transform, &rotation);
        RS_transformStraighten(&transform);
    }
}

// Works out the matrices of a twister's rings: the angles and the place of each are mixed with those of the rings below and above it.
void FXPDLTwister::RS_updateRingMatrices()
{
    RingPose poses[number_of_rings];
    int i;

    for (i = 0; i < number_of_rings; i++)
        RS_transformToAngles(&rings[i].transform, &poses[i].angles);
    for (i = 0; i < number_of_rings; i++) {
        if (i == 0) {
            poses[i].smooth_angles.RS_setScaledBy(poses[i].angles, 2.0f / 3.0f);
            poses[i].smooth_angles.RS_addScaledBy(poses[i + 1].angles, 1.0f / 3.0f);
            poses[i].smooth_position.RS_setScaledBy(rings[i].transform.position, 2.0f / 3.0f);
            poses[i].smooth_position.RS_addScaledBy(rings[i + 1].transform.position, 1.0f / 3.0f);
            poses[i].smooth_position.u.values[1] = rings[i].transform.position.u.values[1];
        } else if (i == number_of_rings - 1) {
            poses[i].smooth_angles.RS_setScaledBy(poses[i].angles, 2.0f / 3.0f);
            poses[i].smooth_angles.RS_addScaledBy(poses[i - 1].angles, 1.0f / 3.0f);
            poses[i].smooth_position.RS_setScaledBy(rings[i].transform.position, 2.0f / 3.0f);
            poses[i].smooth_position.RS_addScaledBy(rings[i - 1].transform.position, 1.0f / 3.0f);
            poses[i].smooth_position.u.values[1] = rings[i].transform.position.u.values[1];
        } else {
            poses[i].smooth_angles.RS_setScaledBy(poses[i].angles, 0.4f);
            poses[i].smooth_angles.RS_addScaledBy(poses[i - 1].angles, 0.3f);
            poses[i].smooth_angles.RS_addScaledBy(poses[i + 1].angles, 0.3f);
            poses[i].smooth_position.RS_setScaledBy(rings[i].transform.position, 0.4f);
            poses[i].smooth_position.RS_addScaledBy(rings[i - 1].transform.position, 0.3f);
            poses[i].smooth_position.RS_addScaledBy(rings[i + 1].transform.position, 0.3f);
        }
    }
    for (i = 0; i < number_of_rings; i++) {
        RS_mtxFromRotXRad(rings[i].matrix, poses[i].smooth_angles.u.values[0]);
        RS_mtxRotYRad(rings[i].matrix, poses[i].smooth_angles.u.values[1]);
        RS_mtxRotZRad(rings[i].matrix, poses[i].smooth_angles.u.values[2]);
        RS_mtxTranslate(rings[i].matrix, &poses[i].smooth_position);
    }
}

// Sets how wide a ring is for TWISTER_SHAPE_SINE.
inline void RS_setSineScale(float angle, float growth, float base_radius, TwisterRing &ring)
{
    ring.rest.scale = sinf(angle) * growth + base_radius;
}

// Sets up a twister with its settings: what it makes, and the rings that it consists of. scale: of its size and speed.
void FXPDLTwister::RS_init(const FXPARAM_TwisterTest *params, float scale)
{
    this->params = params;
    this->scale = scale;
    size.RS_set(params->emitSizeMin * scale, params->emitSizeMax * scale);
    size_grow.RS_set(params->sizeGrowMin * scale, params->sizeGrowMax * scale);
    rise_speed.RS_set(params->particleYSpeedMin * scale, params->particleYSpeedMax * scale);
    exit_life_time.RS_set(params->exitLifetimeMin, params->exitLifetimeMax);
    rotation_speed.RS_set(params->twistRotSpeedMin * RADIANS_PER_DEGREE, params->twistRotSpeedMax * RADIANS_PER_DEGREE);
    rotation_decay = RS_randRange(params->twistRotDecayMin, params->twistRotDecayMax) * RADIANS_PER_DEGREE;
    rotation_minimum = params->twistRotMinimum * RADIANS_PER_DEGREE;
    radius_scale_min = params->emitRadiusScaleMin;
    radius_scale_max = params->emitRadiusScaleMax;
    gravity = -params->gravity * scale;
    new_life_time_random = 0.0f;
    new_life_time = 0.0f;
    emit_count = params->numParticlesMin >= 0 ? (int)(RS_randIntRange(params->numParticlesMin, params->numParticlesMax) * scale) : -1;
    emit_rate = params->releasePerSecMin * scale;
    emit_rate_random = (params->releasePerSecMax - params->releasePerSecMin) * scale;
    emit_rate_decrease = emit_rate_decrease_decrease = 0.0f;
    strength = 1.0f;
    height_per_ring = params->heightPerRing;
    number_of_rings = params->numberOfRings;
    rings = new TwisterRing[number_of_rings];

    float base_radius = RS_randRange(params->baseRadiusMin, params->baseRadiusMax);
    float growth = RS_randRange(params->topRadiusMin, params->topRadiusMax) - base_radius;
    float growth_per_ring = growth / (number_of_rings - 1);

    for (int i = 0; i < number_of_rings; i++) {
        rings[i].last_position = transform.position;
        RS_transformReset(&rings[i].rest);
        rings[i].rest.position.RS_setAlong(transform.position, transform.rotation[1], height_per_ring * i);

        float value = (float)i / (number_of_rings - 1); // how high it is, from 0 to 1
        float tangent;
        float widening;

        switch (params->shape0to4) {
        case TWISTER_SHAPE_TANGENT:
            tangent = tanf(value * (4.0f / 3.1415927f));
            widening = growth * (1.0f / 3.1415927f);
            rings[i].rest.scale = tangent * widening + base_radius;
            break;
        case TWISTER_SHAPE_WIDE_TANGENT:
            tangent = tanf(value);
            widening = growth * (2.0f / 3.1415927f);
            rings[i].rest.scale = tangent * widening + base_radius;
            break;
        case TWISTER_SHAPE_SQUARE:
            rings[i].rest.scale = value * value * growth + base_radius;
            break;
        case TWISTER_SHAPE_SINE:
            RS_setSineScale(value * 1.5707964f, growth, base_radius, rings[i]);
            break;
        default:
            rings[i].rest.scale = i * growth_per_ring + base_radius;
            break;
        }
        value = RS_randRange(params->ringDisplaceScaleMin, params->ringDisplaceScaleMax);
        rings[i].displace_scale = value * RS_sqrt(i);
        // BUG: a division of whole numbers, so only the highest ring leans
        rings[i].tilt_scale = RS_randRange(params->ringTiltScaleMin, params->ringTiltScaleMax) * (i / (number_of_rings - 1));
        rings[i].tilt_max = RS_randRange(params->ringTiltMinDeg, params->ringTiltMaxDeg);
        rings[i].places_per_second = 1.0f / RS_randRange(params->ringTimeDisplaceMin, params->ringTimeDisplaceMax);
        rings[i].displace_speed = RS_randRange(params->ringDisplaceSpeedMin, params->ringDisplaceSpeedMax);
        rings[i].transform = rings[i].rest;
        // Three times, for all three places.
        rings[i].RS_setNextPlace();
        rings[i].RS_setNextPlace();
        rings[i].RS_setNextPlace();
        rings[i].transform.position = rings[i].previous_place;
        rings[i].place_time = 0.0f;
        rings[i].velocity.RS_clear();
    }
}

// Sets up a new particle at the bottom of a twister.
void FXPDLTwister::RS_emit(void *particle_data)
{
    TwisterParticle *particle = static_cast<TwisterParticle *>(particle_data);
    float value;
    const ColorRange *tints = params->tints;

    value = size.RS_getRandom();
    RS_storeShort(particle->size, value, 7);
    value = size_grow.RS_getRandom();
    RS_storeShort(particle->size_grow, value, 7);
    particle->tint = RS_randIntMax(3);
    particle->alpha = RS_randIntRange(tints[particle->tint].from.a, tints[particle->tint].to.a);
    value = RS_randFloatMax(params->colorIterateMaxOffset);
    RS_storeShort(particle->color, value, 7);
    value = RS_randRange(params->colorIterateSpeedMin, params->colorIterateSpeedMax);
    RS_storeShort(particle->color_speed, value, 7);

    int line_length = RS_randIntRange(params->lineFPSLengthMin, params->lineFPSLengthMax);
    if (RS_randIntMax(100) >= params->oddsForLines)
        line_length = 0;
    particle->line_length = line_length;
    value = RS_randRange(radius_scale_min, radius_scale_max);
    RS_storeShort(particle->radius_scale, value, 7);
    value = RS_randRange(0.0f, 6.2831855f);
    RS_storeShort(particle->angle, value, 7);
    value = rotation_speed.RS_getRandom();
    RS_storeShort(particle->rotation_speed, value, 7);
    value = 0.0f;
    RS_storeShort(particle->height, value, 6);
    value = rise_speed.RS_getRandom();
    RS_storeShort(particle->rise_speed, value, 6);
    particle->has_left = false;
    particle->position.RS_setAll(0.0f);
}

// Moves a particle of a twister for one frame: it turns with the rings while it rises, and flies on by itself once it is above the highest one. Returns 0 when it is
// gone.
int FXPDLTwister::RS_updateParticle(void *data, float seconds)
{
    TwisterParticle *particle = (TwisterParticle *)data;

    if (seconds != 0.0f) {
        float height = RS_loadShort(particle->height, 6);

        height += RS_loadShort(particle->rise_speed, 6) * seconds;
        RS_storeShort(particle->height, height, 6);

        int ring = (int)(height / height_per_ring);

        if (ring >= number_of_rings) {
            if (!particle->has_left) {
                particle->has_left = true;
                RS_storeShort(particle->angle, exit_life_time.RS_getRandom(), 7);
                particle->position.RS_add(transform.position);
                RS_storeShort(particle->rotation_speed, 1.0f, 7);
                RS_storeShort(particle->rise_speed, RS_randRange(params->alphaDecreasePerSecMin, params->alphaDecreasePerSecMax), 6);
            }
            if (particle->has_left == true) {
                Vec3 velocity;

                RS_LOAD_PACKED_VECTOR(velocity, particle->velocity);
                particle->position.RS_addScaledBy(velocity, seconds);
                velocity.RS_add(fall);
                RS_STORE_PACKED_VECTOR(particle->velocity, velocity);

                float time_left = RS_loadShort(particle->angle, 7);

                time_left -= seconds;
                if (time_left <= 0.0f)
                    return 0;
                RS_storeShort(particle->angle, time_left, 7);

                float alpha = RS_loadShort(particle->rotation_speed, 7);
                float decrease = RS_loadShort(particle->rise_speed, 6);

                float share = seconds * (1.0f / 255.0f); // its speed is for an alpha of 0 to 255

                alpha -= decrease * share;

                if (alpha < 0.0f)
                    return 0;
                RS_storeShort(particle->rotation_speed, alpha, 7);
            }
        } else {
            float angle = RS_loadShort(particle->angle, 7);
            float speed = RS_loadShort(particle->rotation_speed, 7);

            speed -= rotation_decay * seconds;
            if (speed < rotation_minimum)
                speed = rotation_minimum;
            RS_storeShort(particle->rotation_speed, speed, 7);
            speed *= seconds;
            // BUG: after a full turn it goes one step further than it should
            while ((angle += speed) > 6.2831855f)
                angle -= 6.2831855f;
            RS_storeShort(particle->angle, angle, 7);

            float above_ring = height - ring * height_per_ring;
            float radius = RS_loadShort(particle->radius_scale, 7);
            Vec3 offset;
            Vec3 place;
            Vec3 next_place;
            Vec3 way;
            float y;

            if (ring >= number_of_rings - 1) {
                ring = number_of_rings - 1;
                y = above_ring;
            } else {
                y = 0.0f;
            }
            offset.u.values[1] = y;

            int half_degrees = fn_8003E69C(RS_toDegrees(angle) * 2.0f);

            offset.u.values[0] = twister_globals.sines[half_degrees];
            offset.u.values[2] = twister_globals.sines[half_degrees + TwisterGlobals::SINE_QUARTER];
            offset.u.values[0] *= radius * rings[ring].transform.scale;
            offset.u.values[2] *= radius * rings[ring].transform.scale;
            PSMTXMultVec(&place, rings[ring].matrix, &offset);
            ring++;
            if (ring < number_of_rings) {
                float growth = rings[ring].transform.scale / rings[ring - 1].transform.scale;

                offset.u.values[0] *= growth;
                offset.u.values[2] *= growth;
                PSMTXMultVec(&next_place, rings[ring].matrix, &offset);
                RS_vec3Lerp(&place, &next_place, &place, above_ring / height_per_ring);
            }

            // Its velocity is only needed when it leaves the twister, and for drawing it as a line.
            float per_second = 1.0f / seconds;
            way = particle->position;

            particle->position.RS_setDifference(place, transform.position);
            way.RS_setDifference(particle->position, way);
            way.RS_scaleBy(per_second);
            RS_STORE_PACKED_VECTOR(particle->velocity, way);
        }

        float size = RS_loadShort(particle->size, 7);

        size = RS_clamp(RS_loadShort(particle->size_grow, 7) * seconds + size, 0.0f, 42.5f);
        if (size <= 0.0f)
            return 0;
        RS_storeShort(particle->size, size, 7);

        float color = RS_loadShort(particle->color, 7);

        color += RS_loadShort(particle->color_speed, 7) * seconds;
        if (color > 1.0f)
            color = 1.0f;
        RS_storeShort(particle->color, color, 7);
    }
    return 1;
}

// Draws a particle of a twister: a point, or a line along the way it flies.
void FXPDLTwister::RS_drawParticle(void *data, u8 **cursor)
{
    TwisterParticle *particle = (TwisterParticle *)data;
    const ColorRange *tints = params->tints;
    Color color;
    Vec3 position;

    float place = RS_loadShort(particle->color, 7);

    RS_colourLerp(&color, &tints[particle->tint].from, &tints[particle->tint].to, place);
    if (!particle->has_left) {
        position.RS_setSum(particle->position, transform.position);
        color.a = particle->alpha;
    } else {
        position = particle->position;
        color.a = (u8)(RS_loadShort(particle->rotation_speed, 7) * particle->alpha);
    }

    float size = RS_loadShort(particle->size, 7);

    size *= view_details[pdl_view_number].scale;
    if (size == 0.0f)
        return;

    u8 alpha = (u8)(color.a * strength);

    if (alpha == 0)
        return;
    if (!particle->line_length) {
        DisplayListWriter writer(*cursor);

        writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
        float width_scale = view_details[pdl_view_number].scale * 6.0f;

        writer.RS_loadDrawRegister(BP_LINE_POINT_SIZE | (u8)(RS_min(size, 42.0f) * width_scale) << 8);
        writer.RS_begin(DISPLAY_LIST_POINTS, 1);
        RS_WRITE_VECTOR(writer, position);
        writer.RS_write(color.r, color.g, color.b, alpha);
        writer.RS_write((u8)0, (u8)0);
    } else {
        Vec3 velocity;
        Vec3 end;

        RS_LOAD_PACKED_VECTOR(velocity, particle->velocity);
        end.RS_setBehind(position, velocity, retrace_seconds * particle->line_length);

        DisplayListWriter writer(*cursor);

        writer.RS_loadTransformRegister(XF_CLIP_DISABLE, 0);
        float width_scale = view_details[pdl_view_number].scale * 6.0f;

        writer.RS_loadDrawRegister(BP_LINE_POINT_SIZE | (u8)(RS_min(size, 42.0f) * width_scale));
        writer.RS_begin(DISPLAY_LIST_LINES, 2);
        RS_WRITE_VECTOR(writer, position);
        writer.RS_write(color.r, color.g, color.b, alpha);
        writer.RS_write((u8)0, (u8)0);
        RS_WRITE_VECTOR(writer, end);
        writer.RS_write(color.r, color.g, color.b, alpha);
        writer.RS_write((u8)0, (u8)255);
    }
}

// Sets up the graphics chip for drawing a whirl.
void FXPDLTwister::RS_preDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, 4);
    setTevColor(0, 15, 8, 10, 15, 0, 0, 1, 0, 0);
    setTevAlpha(0, 7, 4, 5, 7, 0, 0, 1, 1, 0);
    GXSetNumTexGens(1);
    GXLoadTexMtxImm((float (*)[4])picture_matrix, 30, 1);
    GXSetTexCoordGen2(0, 1, 4, 30, 0, 125);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetClipMode(0);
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
    GXEnableTexOffsets(0, 1, 1);
    fn_7F63A210(&twister_globals.texture, 0);
}

// Makes a twister at an object, where something was hit, or at a place. Returns the effect's handle, or -1.
int RS_fxSpawnTwister(R3Object *object, const EffectPlace *place, const FXPARAM_TwisterTest *params)
{
    int pool_size = params->sizeOfPool;

    if (params->poolSizeMaxKB && pool_size * sizeof(TwisterParticle) > params->poolSizeMaxKB * 1024)
        pool_size = params->poolSizeMaxKB * 1024 / sizeof(TwisterParticle);

    int id = RS_pdlCreate<FXPDLTwister>(18, 22, pool_size);
    FXPDLTwister *twister = dynamic_cast<FXPDLTwister *>(PDLManager::RS_getPtrById(id));

    if (twister) {
        Transform transform;

        if (object) {
            transform = object->transform;
        } else if (place->message && place->message->hit) {
            transform.position = place->message->hit->position;
            transform.rotation[1] = place->message->hit->normal_2;
            transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
            RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        } else if (place->transform) {
            transform = *place->transform;
            transform.velocity.RS_clear();
            transform.speed = 0.0f;
            transform.scale = 1.0f;
        }
        twister->RS_setPlace(&transform);
        twister->RS_init(params, 1.0f);
        twister->lod = &params->lod;
        twister->RS_setMovedFromOutside(1);
        RS_pdlSetData(id, params);
    }
    return id;
}

const Sphere *FXPDLTwister::RS_getDataBounds(float *growth_scale)
{
    if (data) {
        *growth_scale = data->bsphere.growth_scale;
        return &data->bsphere.RS_getSphere();
    }
    return 0;
}

FXPDLTwister::FXPDLTwister(int max_particles) : PDLSystem(sizeof(TwisterParticle), max_particles)
{
    rings = 0;
    flags |= PDLSYS_HAS_VIEW_UPDATE | PDLSYS_CAN_BE_DELETED;
}

// Destructor of a twister: frees its rings.
FXPDLTwister::~FXPDLTwister()
{
    delete[] rings;
    PDLSystem::RS_leaveManager();
}

void FXPDLTwister::RS_setPackedFormats()
{
    RS_SET_PACKED_FORMATS(PACKED_FORMAT(PACKED_S16, 6), PACKED_FORMAT(PACKED_S16, 9));
}

// The first part of the update of a twister: moves its rings, and works out what gravity adds to the speed of its particles in this frame.
void FXPDLTwister::RS_startUpdate(float seconds)
{
    for (int i = 0; i < number_of_rings; i++)
        rings[i].RS_update(seconds);
    RS_updateRingMatrices();
    fall.RS_set(0.0f, gravity * seconds, 0.0f);
}

// Works out how big the particles of a twister are in a view: smaller far away, so that they do not cover each other.
void FXPDLTwister::RS_updateView(int view)
{
    PDLViewDetail *detail = &view_details[view];
    ViewCamera *camera = RS_viewGet(view)->camera;
    float distance = RS_estimateSqrt(RS_vec3DistanceSquared(&transform.position, &camera->draw_position) * camera->distance_factor_squared);

    if (distance < 10.0f)
        detail->scale = 1.0f;
    else if (distance > 250.0f)
        detail->scale = 0.25f;
    else {
        distance = 1.0f - powf((distance - 10.0f) * (1.0f / 240.0f), 0.25f);
        distance = RS_clamp(distance, 0.25f, 1.0f);
        detail->scale = distance;
    }
}

// Sets how strong a twister is, if it is still there.
void RS_twisterSetStrength(int effect, float strength)
{
    FXPDLTwister *twister = (FXPDLTwister *)PDLManager::RS_getPtrById(effect);

    if (twister)
        twister->strength = strength;
}

extern "C" {

// Loads the texture of the twisters and works out their table of sines.
void RS_fxTwistersInit()
{
    RS_memClear(&twister_globals, sizeof(twister_globals));
    RS_textureInitFromFile(&twister_globals.texture, 0, RS_packagesFindFile("SFXDustStreak", 0), 0, 0, 0.0f);
    twister_globals.sines = (float *)RS_memAlloc(TwisterGlobals::SINE_COUNT * sizeof(float), 0);
    for (int i = 0; i < TwisterGlobals::SINE_COUNT; i++)
        twister_globals.sines[i] = RS_sin(i * 0.008726646f);
}

// Frees what the twisters share.
void RS_fxTwistersFree()
{
    RS_memFree(twister_globals.sines);
    RS_textureCacheRemoveAllTextures();
    RS_memClear(&twister_globals, sizeof(twister_globals));
}

}
