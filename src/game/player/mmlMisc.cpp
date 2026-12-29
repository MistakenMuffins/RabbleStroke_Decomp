// The classes mmlFilter, mmlFilterVector and mmlFilterScalar.

class type_info;
#pragma implementation "mmlFilter"
#pragma implementation "mmlFilterVector"
#pragma implementation "mmlFilterScalar"

#include "data/sha1.h"
#include "hud/target_computer.h"
#include "math_asm.h"
#include "models/model.h"
#include "player/input.h"
#include "player/mml_misc.h"
#include "tiles/tile_map.h"

union CHAR64LONG16 {
    unsigned char c[64];
    u32 l[16];
};

#define rol(value, bits) (((value) << (bits)) | ((value) >> (32 - (bits))))

// The next word of the message: the first 16 are the block itself, the others are mixed from earlier ones.
#define blk0(i) block->l[i]

#define blk(i) (block->l[i & 15] = rol(block->l[(i + 13) & 15] ^ block->l[(i + 8) & 15] ^ block->l[(i + 2) & 15] ^ block->l[i & 15], 1))

// One step. R0 and R1 are the first round, R2 to R4 the other three.
#define R0(v, w, x, y, z, i) z += ((w & (x ^ y)) ^ y) + blk0(i) + 0x5A827999 + rol(v, 5); w = rol(w, 30);

#define R1(v, w, x, y, z, i) z += ((w & (x ^ y)) ^ y) + blk(i) + 0x5A827999 + rol(v, 5); w = rol(w, 30);
#define R2(v, w, x, y, z, i) z += (w ^ x ^ y) + blk(i) + 0x6ED9EBA1 + rol(v, 5); w = rol(w, 30);
#define R3(v, w, x, y, z, i) z += (((w | x) & y) | (w & x)) + blk(i) + 0x8F1BBCDC + rol(v, 5); w = rol(w, 30);
#define R4(v, w, x, y, z, i) z += (w ^ x ^ y) + blk(i) + 0xCA62C1D6 + rol(v, 5); w = rol(w, 30);

enum { PASSWORD_BUFFER_SIZE = 1024, PASSWORD_ROUND_COUNT = 1000 };

// Hashes one block of 64 bytes: the core of SHA-1. The four rounds of 20 steps are written out, as in Steve Reid's SHA-1.
void SHA1Transform(u32 state[5], const unsigned char buffer[64])
{
    u32 a, b, c, d, e;
    CHAR64LONG16 *block;
    static unsigned char workspace[64];

    block = (CHAR64LONG16 *)workspace;
    __builtin_memcpy(block, buffer, 64);

    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];

    R0(a, b, c, d, e, 0); R0(e, a, b, c, d, 1); R0(d, e, a, b, c, 2); R0(c, d, e, a, b, 3);
    R0(b, c, d, e, a, 4); R0(a, b, c, d, e, 5); R0(e, a, b, c, d, 6); R0(d, e, a, b, c, 7);
    R0(c, d, e, a, b, 8); R0(b, c, d, e, a, 9); R0(a, b, c, d, e, 10); R0(e, a, b, c, d, 11);
    R0(d, e, a, b, c, 12); R0(c, d, e, a, b, 13); R0(b, c, d, e, a, 14); R0(a, b, c, d, e, 15);
    R1(e, a, b, c, d, 16); R1(d, e, a, b, c, 17); R1(c, d, e, a, b, 18); R1(b, c, d, e, a, 19);
    R2(a, b, c, d, e, 20); R2(e, a, b, c, d, 21); R2(d, e, a, b, c, 22); R2(c, d, e, a, b, 23);
    R2(b, c, d, e, a, 24); R2(a, b, c, d, e, 25); R2(e, a, b, c, d, 26); R2(d, e, a, b, c, 27);
    R2(c, d, e, a, b, 28); R2(b, c, d, e, a, 29); R2(a, b, c, d, e, 30); R2(e, a, b, c, d, 31);
    R2(d, e, a, b, c, 32); R2(c, d, e, a, b, 33); R2(b, c, d, e, a, 34); R2(a, b, c, d, e, 35);
    R2(e, a, b, c, d, 36); R2(d, e, a, b, c, 37); R2(c, d, e, a, b, 38); R2(b, c, d, e, a, 39);
    R3(a, b, c, d, e, 40); R3(e, a, b, c, d, 41); R3(d, e, a, b, c, 42); R3(c, d, e, a, b, 43);
    R3(b, c, d, e, a, 44); R3(a, b, c, d, e, 45); R3(e, a, b, c, d, 46); R3(d, e, a, b, c, 47);
    R3(c, d, e, a, b, 48); R3(b, c, d, e, a, 49); R3(a, b, c, d, e, 50); R3(e, a, b, c, d, 51);
    R3(d, e, a, b, c, 52); R3(c, d, e, a, b, 53); R3(b, c, d, e, a, 54); R3(a, b, c, d, e, 55);
    R3(e, a, b, c, d, 56); R3(d, e, a, b, c, 57); R3(c, d, e, a, b, 58); R3(b, c, d, e, a, 59);
    R4(a, b, c, d, e, 60); R4(e, a, b, c, d, 61); R4(d, e, a, b, c, 62); R4(c, d, e, a, b, 63);
    R4(b, c, d, e, a, 64); R4(a, b, c, d, e, 65); R4(e, a, b, c, d, 66); R4(d, e, a, b, c, 67);
    R4(c, d, e, a, b, 68); R4(b, c, d, e, a, 69); R4(a, b, c, d, e, 70); R4(e, a, b, c, d, 71);
    R4(d, e, a, b, c, 72); R4(c, d, e, a, b, 73); R4(b, c, d, e, a, 74); R4(a, b, c, d, e, 75);
    R4(e, a, b, c, d, 76); R4(d, e, a, b, c, 77); R4(c, d, e, a, b, 78); R4(b, c, d, e, a, 79);

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

// Ends a hash: a bit 1, zeros up to the end of a block, and the length in bits. Then the state is the result, the highest byte of each word first.
void SHA1Final(unsigned char digest[SHA1_DIGEST_SIZE], SHA1_CTX *context)
{
    unsigned int i;
    unsigned char finalcount[8];

    for (i = 0; i < 8; i++)
        finalcount[i] = (unsigned char)((context->count[i >= 4 ? 0 : 1] >> ((3 - (i & 3)) * 8)) & 255);
    SHA1Update(context, (const unsigned char *)"\200", 1);
    while ((context->count[0] & 504) != 448)
        SHA1Update(context, (const unsigned char *)"\0", 1);
    SHA1Update(context, finalcount, 8);
    if (digest) {
        for (i = 0; i < SHA1_DIGEST_SIZE; i++)
            digest[i] = (unsigned char)((context->state[i >> 2] >> ((3 - (i & 3)) * 8)) & 255);
    }
}

// Hashes a password so that it is slow to guess: it goes into 1024 bytes of zeros, these are hashed 1000 times, and each time
// the result is written into them behind the password and the earlier results.
unsigned char *RS_hashPassword(const char *password, int length)
{
    static unsigned char digest[SHA1_DIGEST_SIZE];
    SHA1_CTX context;
    unsigned char *buffer = (unsigned char *)RS_memAlloc(PASSWORD_BUFFER_SIZE, 0);

    RS_memClear(buffer, PASSWORD_BUFFER_SIZE);
    RS_memCopy(buffer, password, length);
    for (int round = 0; round < PASSWORD_ROUND_COUNT; round++) {
        SHA1Init(&context);
        SHA1Update(&context, buffer, PASSWORD_BUFFER_SIZE);
        SHA1Final(digest, &context);
        for (int i = 0; i < SHA1_DIGEST_SIZE; i++, length = (length + 1) % PASSWORD_BUFFER_SIZE)
            buffer[length] = digest[i];
    }
    RS_memFree(buffer);
    return digest;
}

// Makes the circle that a stick can reach a square: from a fifth of the way on, a diagonal gets up to 1.8 times as long.
void RS_stickCircleToSquare(float *x, float *y)
{
    float height = RS_abs(*y);
    float width = RS_abs(*x);
    height = RS_clamp(height, 0.0f, 1.0f);
    width = RS_clamp(width, 0.0f, 1.0f);
    float length = RS_sqrt(width * width + height * height);

    if (!RS_isNearZero(length)) {
        // How much longer it gets. For a diagonal, the difference is 0; along the axes it is 1. Nothing changes near the middle.
        float scale = 1.0f - RS_abs(width / length - height / length);
        float amount = RS_clamp((length - 0.2f) * 2.0f, 0.0f, 1.0f);
        scale *= 0.8f;
        scale = 1.0f + scale * amount;
        width *= scale;
        height *= scale;
        width = RS_clamp(width, 0.0f, 1.0f);
        height = RS_clamp(height, 0.0f, 1.0f);
        if (*x < 0.0f)
            width = -width;
        if (*y < 0.0f)
            height = -height;
        *x = width;
        *y = height;
    }
}

inline float RS_twiceSquare(float t) { return 2.0f * t * t; }

// Slow at both ends.
inline float RS_sineInOut(float t) { return (sinf(t * 3.1415927f + -1.5707964f) + 1.0f) * 0.5f; }

inline float RS_smooth(float t) { return (3.0f - 2.0f * t) * t * t; }

inline float RS_squareInOut(float t)
{
    return t <= 0.5f ? 2.0f * t * t : 1.0f - 2.0f * (1.0f - t) * (1.0f - t);
}

// The same once more, only with another test in the middle.
inline float RS_squareInOut2(float t) { return t < 0.5f ? 2.0f * t * t : 1.0f - 2.0f * (1.0f - t) * (1.0f - t); }

// Puts a value on a curve: limits it to a range, makes it 0 to 1, bends it, and scales it back to the range if that is wanted. Most values of the
// players' sticks go through here.
float RS_responseCurve(int curve, float value, float low, float high, int keeps_range)
{
    float t = RS_abs(value);
    int is_negative = value < 0.0f;

    t = RS_clamp(t, low, high);
    t -= low;
    t /= high - low;
    switch (curve) {
    case RESPONSE_LINEAR:
        break;
    case RESPONSE_SQUARE:
        t *= t;
        break;
    case RESPONSE_SINE:
        t *= RS_sineInOut(t);
        break;
    case RESPONSE_SMOOTH:
        t = RS_smooth(t);
        break;
    case RESPONSE_SQUARE_IN_OUT:
        t = RS_squareInOut(t);
        break;
    case RESPONSE_ROOT:
        t = RS_sqrt(t);
        break;
    case RESPONSE_SQUARE_IN_OUT_2:
        if (t < 0.5f)
            t = RS_twiceSquare(t);
        else
            t = 1.0f - RS_twiceSquare(1.0f - t);
        break;
    case RESPONSE_SINE_OUT:
        t = sinf(t * 1.5707964f);
        if (t > 1.0f)
            t = 1.0f;
        break;
    case RESPONSE_FIRST_FIFTH:
        if (t <= 0.2f)
            t *= 4.5f;
        else
            t = (t - 0.2f) * 0.125f + 0.9f;
        break;
    }
    if (keeps_range)
        t = t * (high - low) + low;
    if (is_negative)
        t = -t;
    return t;
}

// Where the edge of the octagon is in the direction of (x, y), between the x axis and the diagonal. corner: how wide the octagon is at its corners
// on the diagonal; rest: 1 - corner. Returns how far away that is.
inline float RS_findOctagonEdge(float x, float y, float corner, float rest, float *edge_x)
{
    float edge_y = corner / (x / y * corner + rest);
    *edge_x = corner / (y / x * rest + corner);
    return RS_sqrt(*edge_x * *edge_x + edge_y * edge_y);
}

// Corrects the octagon that a stick can reach: from the shape that sticks have to the one that is wanted (stick_octagon_corner), the more the further
// the stick is pushed (stick_octagon_exponent).
void RS_stickCorrectOctagon(float *x, float *y)
{
    float corner = stick_octagon_corner;
    float exponent = stick_octagon_exponent;

    if (*x == 0.0f || *y == 0.0f) {
        *x = RS_clamp(*x, -1.0f, 1.0f);
        *y = RS_clamp(*y, -1.0f, 1.0f);
    } else {
        int is_left = *x < 0.0f;
        int is_down = *y < 0.0f;
        *x = RS_abs(*x);
        *y = RS_abs(*y);
        int is_swapped = *y > *x;
        if (is_swapped) {
            float old_x = *x;
            *x = *y;
            *y = old_x;
        }

        float real_x;
        float real_length = RS_findOctagonEdge(*x, *y, 19.0f / 36.0f, 1.0f - 19.0f / 36.0f, &real_x);
        float wanted_x;
        float wanted_length = RS_findOctagonEdge(*x, *y, corner, 1.0f - corner, &wanted_x);
        float scale = powf(RS_sqrt(*x * *x + *y * *y) / real_length, exponent);
        scale = (wanted_length / real_length - 1.0f) * scale + 1.0f;
        *x *= scale;
        *y *= scale;
        if (*x > wanted_x) {
            scale = wanted_length / RS_sqrt(*x * *x + *y * *y);
            *x *= scale;
            *y *= scale;
        }

        if (is_swapped) {
            float old_x = *x;
            *x = *y;
            *y = old_x;
        }
        if (is_down)
            *y = -*y;
        if (is_left)
            *x = -*x;
    }
}

// Takes a matrix apart: its position, and how it is turned as three angles in degrees (x: heading, y: pitch, z: roll). RS_mtxSetAngles is the opposite.
void RS_mtxGetPositionAndAngles(Matrix34 matrix, Vec3 *position, Vec3 *angles)
{
    Vec3 right;
    Vec3 flat; // where it points, from above
    Vec3 side; // at right angles to that, level
    Transform transform;

    angles->RS_clear();
    position->u.values[0] = matrix[0][3];
    position->u.values[1] = matrix[1][3];
    position->u.values[2] = matrix[2][3];
    RS_transformFromMtx(&transform, matrix);

    right.u.values[0] = matrix[0][0];
    right.u.values[1] = matrix[1][0];
    right.u.values[2] = matrix[2][0];
    flat.u.values[0] = transform.rotation[2].u.values[0];
    flat.u.values[1] = 0.0f;
    flat.u.values[2] = transform.rotation[2].u.values[2];
    float flat_length = RS_length(flat);

    if (flat_length < 0.001f) {
        // It points straight up or down, so there is no heading.
        float angle = RS_toDegrees(RS_acos(-right.u.values[0]));
        if ((right.u.values[2] > 0.0f) == (transform.rotation[2].u.values[1] > 0.0f))
            angle = -angle;
        angles->u.values[2] = angle;
        angles->u.values[0] = 0.0f;
    } else {
        float angle = RS_toDegrees(RS_acos(flat.u.values[2] / flat_length));
        if (transform.rotation[2].u.values[0] > 0.0f)
            angle = -angle;
        angles->u.values[0] = angle;
    }

    if (flat_length < 0.001f) {
        angles->u.values[1] = 90.0f;
    } else {
        float cosine = flat.RS_dot(transform.rotation[2]) / flat_length;
        if (cosine >= 1.0f)
            angles->u.values[1] = 0.0f;
        else
            angles->u.values[1] = RS_toDegrees(RS_acos(cosine));
    }
    if (transform.rotation[2].u.values[1] < 0.0f)
        angles->u.values[1] = -angles->u.values[1];

    side.u.values[0] = flat.u.values[2];
    side.u.values[1] = 0.0f;
    side.u.values[2] = -flat.u.values[0];
    float side_length = RS_length(side);
    if (flat_length >= 0.001f && side_length >= 0.001f) {
        float cosine = side.RS_dot(right) / side_length;
        if (cosine >= 1.0f)
            angles->u.values[2] = 0.0f;
        else if (cosine <= -1.0f)
            angles->u.values[2] = 180.0f;
        else
            angles->u.values[2] = RS_toDegrees(RS_acos(cosine));
        if (right.u.values[1] > 0.0f)
            angles->u.values[2] = -angles->u.values[2];
    }
}

// How a matrix is turned, as angles in degrees: x is the pitch and z the roll; y is always 0.
void RS_mtxGetPitchAndRoll(Matrix34 matrix, Vec3 *angles)
{
    Transform transform;
    RS_transformFromMtx(&transform, matrix);

    // The upright axes for the way that it points.
    Vec3 up;
    Vec3 side;
    up.RS_set(0.0f, 1.0f, 0.0f);
    RS_vec3Cross(&side, &up, &transform.rotation[2]);
    RS_vec3Normalize(&side);
    RS_vec3Cross(&up, &transform.rotation[2], &side);
    RS_vec3Normalize(&up);

    float sine = transform.rotation[0].RS_dot(up);
    float roll = RS_wrapDegrees(fn_8003D55C(sine) * 57.295776f);
    if (transform.rotation[1].u.values[1] < 0.0f)
        roll = (sine > 0.0f ? 180.0f : -180.0f) - roll; // upside down

    float cosine;
    if (RS_abs(transform.rotation[2].u.values[1]) < 0.99f) {
        Vec3 flat;
        flat.RS_set(transform.rotation[2].u.values[0], 0.0f, transform.rotation[2].u.values[2]);
        RS_vec3Normalize(&flat);
        cosine = flat.RS_dot(transform.rotation[2]);
    } else {
        cosine = 0.0f;
    }
    float pitch = RS_wrapDegrees(RS_toDegrees(RS_acos(cosine)));
    if (transform.rotation[2].u.values[1] > 0.0f)
        pitch = -pitch;
    angles->u.values[0] = pitch;
    angles->u.values[2] = roll;
    angles->u.values[1] = 0.0f;
}

template <class T> inline void RS_swap(T &a, T &b)
{
    T old = a;
    a = b;
    b = old;
}

// Finds the one turn that makes the rotation of one transform into that of another: the axis is at right angles to the ways of all three
// axes of the rotation, so the two that move the most give it. Returns the angle in degrees; 0 if both are the same, then the axis isn't set.
float RS_transformFindTurnBetween(const Transform *from, const Transform *to, Vec3 *axis)
{
    Vec3 from_axes[3];
    Vec3 to_axes[3];
    Vec3 ways[3];
    float lengths[3]; // UNUSED: never read
    float sorted_lengths[3];
    int order[3]; // the axes, the one that moves the most first

    from_axes[0] = from->rotation[0];
    from_axes[1] = from->rotation[1];
    from_axes[2] = from->rotation[2];
    to_axes[0] = to->rotation[0];
    to_axes[1] = to->rotation[1];
    to_axes[2] = to->rotation[2];

    for (unsigned int i = 0; i < 3; i++) {
        ways[i].RS_setDifference(to_axes[i], from_axes[i]);
        lengths[i] = RS_vec3Length(&ways[i]);
        sorted_lengths[i] = lengths[i];
        order[i] = i;
    }

    int has_swapped;
    do {
        has_swapped = 0;
        for (unsigned int i = 0; i < 2; i++) {
            if (sorted_lengths[i] < sorted_lengths[i + 1]) {
                has_swapped = 1;
                RS_swap(sorted_lengths[i], sorted_lengths[i + 1]);
                RS_swap(order[i], order[i + 1]);
            }
        }
    } while (has_swapped);

    if (RS_isNearZero(sorted_lengths[0]))
        return 0.0f;

    int first = order[0];
    int second = order[1];
    Vec3 from_first = from_axes[first];
    Vec3 to_first = to_axes[first];
    Vec3 from_second = from_axes[second]; // UNUSED: this one and the next are never read
    Vec3 to_second = to_axes[second];
    Vec3 way_first = ways[first];
    Vec3 way_second = ways[second];

    RS_vec3Cross(axis, &way_first, &way_second);
    RS_vec3Normalize(axis);

    // The angle between the two as seen along the axis.
    Vec3 along;
    along.RS_setScaled(*axis, to_first.RS_dot(*axis));
    Vec3 from_flat;
    from_flat.RS_setDifference(from_first, along);
    Vec3 to_flat;
    to_flat.RS_setDifference(to_first, along);
    RS_vec3Normalize(&from_flat);
    RS_vec3Normalize(&to_flat);
    float angle = RS_toDegrees(RS_acos(from_flat.RS_dot(to_flat)));

    Vec3 turn;
    RS_vec3Cross(&turn, &from_first, &way_first);
    if (turn.RS_dot(*axis) > 0.0f)
        axis->RS_setNegative(*axis);
    return angle;
}

// Turns a transform by a part of the way to another one: t is 0 for the start and 1 for the end.
void RS_rotationBlendTurnPart(RotationBlend *blend, const Transform *from, const Transform *to, Transform *result, float t)
{
    if (!result)
        result = (Transform *)from;
    t = RS_clamp(t, 0.0f, 1.0f);

    Vec3 axis;
    float angle = RS_getBlendTurn(blend, from, to, &axis);
    if (RS_isNearZero(angle)) {
        RS_copyRotation(result, to);
    } else {
        // It starts at the end and turns back.
        RS_copyRotation(result, to);
        RS_transformRotateAxisDeg(result, &axis, angle * (1.0f - t));
    }
}

// Turns a transform towards the rotation of another one, by so many degrees at most.
void RS_rotationBlendTurnTowards(RotationBlend *blend, Transform *from, const Transform *to, Transform *result, float max_angle)
{
    if (!result)
        result = from;

    Vec3 axis;
    float angle = RS_getBlendTurn(blend, from, to, &axis);
    if (RS_isNearZero(angle)) {
        RS_copyRotation(result, to);
    } else {
        float low = 0.0f;
        float t = 0.0f;
        if (!RS_isNearZero(angle)) {
            t = max_angle / angle;
            t = RS_clamp(t, low, 1.0f);
        }
        // It starts at the end and turns back.
        RS_copyRotation(result, to);
        RS_transformRotateAxisDeg(result, &axis, angle * (1.0f - t));
    }
}

// The heading and the pitch of a direction, in degrees. The heading comes from the x axis if it points steeply up or down, else from the z axis.
void RS_vec3GetPitchAndHeading(const Vec3 *direction, float *pitch, float *heading)
{
    Matrix34 matrix;
    Vec3 flat;

    if (RS_abs(direction->u.values[1]) > 0.7f) {
        flat.RS_set(direction->u.values[0], 0.0f, direction->u.values[2]);
        RS_vec3Normalize(&flat);
        float angle = 90.0f - RS_toDegrees(RS_acos(RS_abs(x_vector.RS_dot(flat))));
        if (direction->u.values[0] < 0.0f)
            angle = -angle;
        *heading = angle;
    } else {
        flat.RS_set(direction->u.values[0], 0.0f, direction->u.values[2]);
        RS_vec3Normalize(&flat);
        float angle = RS_toDegrees(RS_acos(z_vector.RS_dot(flat)));
        if (direction->u.values[0] < 0.0f)
            angle = -angle;
        *heading = angle;
    }

    // What is left when the heading is taken away again is the pitch.
    RS_mtxFromRotY(matrix, -*heading);
    fn_8003E8E0(&flat, matrix, direction);
    RS_vec3Normalize(&flat);
    float angle = RS_toDegrees(RS_acos(z_vector.RS_dot(flat)));
    if (direction->u.values[1] < 0.0f)
        angle = -angle;
    *pitch = angle;
}

// Where a place is, seen from a transform: x and y of angles get how far up or down and how far to the side it is, in degrees.
void RS_transformGetAnglesToPlace(const Transform *place, const Transform *from, Vec3 *angles)
{
    Transform base = *from;
    Vec3 position;
    Vec3 way; // UNUSED: never read
    Matrix34 matrix;
    Matrix34 inverse;
    Vec3 direction;

    angles->RS_clear();
    position = place->position;
    way.RS_setDifference(position, base.position);
    RS_vec3Normalize(&way);
    Mtx43ToMtxScaled(&base, matrix);
    RS_mtxInverse(inverse, matrix);
    PSMTXMultVec(&direction, inverse, &position);
    if (RS_isNear(direction, zero_vector))
        return;

    RS_vec3Normalize(&direction);
    Vec3 flat = direction;
    flat.u.values[1] = 0.0f;
    if (RS_isNear(flat, zero_vector)) {
        angles->u.values[0] = -90.0f;
        if (direction.u.values[1] < 0.0f)
            angles->u.values[0] *= -1.0f;
        return;
    }

    RS_vec3Normalize(&flat);
    angles->u.values[1] = RS_toDegrees(RS_acos(z_vector.RS_dot(flat)));
    if (x_vector.RS_dot(flat) < 0.0f)
        angles->u.values[1] = -angles->u.values[1];
    angles->u.values[0] = RS_toDegrees(RS_acos(direction.u.values[1]));
    float pitch = RS_abs(angles->u.values[0]) - 90.0f;
    if (angles->u.values[0] < 0.0f)
        pitch = -pitch;
    angles->u.values[0] = pitch;
}

// Where a direction points, seen from a transform: x and y of angles get how far up or down and how far to the side, in degrees.
void RS_transformGetAnglesToDirection(const Vec3 *direction, const Transform *from, Vec3 *angles)
{
    Transform base = *from;
    Vec3 world_direction;
    Matrix34 matrix;
    Matrix34 inverse;
    Vec3 local_direction;

    angles->RS_clear();
    world_direction = *direction;
    RS_vec3Normalize(&world_direction);
    Mtx43ToMtxScaled(&base, matrix);
    RS_mtxInverse(inverse, matrix);
    fn_8003E8E0(&local_direction, inverse, &world_direction);
    if (RS_isNear(local_direction, zero_vector))
        return;

    RS_vec3Normalize(&local_direction);
    Vec3 flat = local_direction;
    flat.u.values[1] = 0.0f;
    if (RS_isNear(flat, zero_vector)) {
        angles->u.values[0] = -90.0f;
        if (local_direction.u.values[1] < 0.0f)
            angles->u.values[0] *= -1.0f;
        return;
    }

    RS_vec3Normalize(&flat);
    angles->u.values[1] = RS_toDegrees(RS_acos(z_vector.RS_dot(flat)));
    if (x_vector.RS_dot(flat) < 0.0f)
        angles->u.values[1] = -angles->u.values[1];
    angles->u.values[0] = RS_toDegrees(RS_acos(local_direction.u.values[1]));
    float pitch = RS_abs(angles->u.values[0]) - 90.0f;
    if (angles->u.values[0] < 0.0f)
        pitch = -pitch;
    angles->u.values[0] = pitch;
}

// Whether an object is in a cone. It compares squares that keep their sign, so that it only needs a square root for the distance that it gives back.
int RS_objectIsInAimCone(int handle, const Vec3 *start, const Vec3 *direction, float min_squared, float length_squared, const Vec3 *line,
                         float max_cosine, float *distance, float min_cosine, int is_flat)
{
    Vec3 way;
    Vec3 place;

    if (RS_handleToObject(handle)) {
        RS_findAimPoint(handle, start, direction, &place);
        if (is_flat)
            place.u.values[1] = 0.0f;
        way.RS_setDifference(place, *start);
        float distance_squared = way.RS_lengthSquared();
        if (distance_squared < length_squared && distance_squared >= min_squared) {
            float along_squared = RS_signedSquare(line->RS_dot(way));
            float low = RS_signedSquare(min_cosine, distance_squared, length_squared);
            float high = RS_signedSquare(max_cosine, distance_squared, length_squared);
            if (along_squared >= low && along_squared <= high) {
                *distance = RS_sqrt(distance_squared);
                return 1;
            }
        }
    }
    *distance = -1.0f;
    return 0;
}

// Whether an object is in a cone, after it was moved into a plane through the start. Compares squares like RS_objectIsInAimCone.
int RS_objectIsInAimConeOnPlane(int handle, const Vec3 *start, const Vec3 *direction, float min_squared, float length_squared, const Vec3 *line,
                                float max_cosine, float *distance, float min_cosine, const Vec3 *plane_normal)
{
    Vec3 way;
    Vec3 place;

    if (RS_handleToObject(handle)) {
        RS_findAimPoint(handle, start, direction, &place);
        RS_vec3ProjectOnPlane(&place, &place, plane_normal, start);
        way.RS_setDifference(place, *start);
        float distance_squared = way.RS_lengthSquared();
        if (distance_squared < length_squared && distance_squared >= min_squared) {
            float along_squared = RS_signedSquare(line->RS_dot(way));
            float low = RS_signedSquare(min_cosine, distance_squared, length_squared);
            float high = RS_signedSquare(max_cosine, distance_squared, length_squared);
            if (along_squared >= low && along_squared <= high) {
                *distance = RS_sqrt(distance_squared);
                return 1;
            }
        }
    }
    *distance = -1.0f;
    return 0;
}

// Whether nothing is in the way from a place to the point to aim at on an object. The player and the object itself do not count.
int RS_objectIsAimClear(const Vec3 *start, const Vec3 *line, int player_handle, int handle)
{
    GroundHit hit;
    Vec3 place;
    Vec3 way;
    int hidden_handles[2];

    if (!RS_handleToObject(handle))
        return 0;
    RS_findAimPoint(handle, start, line, &place);
    way.RS_setDifference(place, *start);
    if (RS_isNear(way, zero_vector))
        return 1;

    float length = RS_vec3Normalize(&way);
    int types[1] = {GRP_DESTRUCTIBLE};
    int hidden_count = 0;
    if (player_handle != NO_HANDLE)
        hidden_handles[hidden_count++] = player_handle;
    hidden_handles[hidden_count++] = handle;
    return !RS_collideRay(start, &way, length, 28, &hit, types, 1, hidden_handles, hidden_count);
}

// The nearest object in a cone that is easy to aim at and that nothing hides, or -1.
int RS_objectFindNearestInCone(int player_handle, int, const Vec3 *place, const Vec3 *direction, float min_range, float range, float angle,
                               const int *types, int is_flat)
{
    Vec3 way = *direction;

    if (is_flat)
        way.u.values[1] = 0.0f;
    if (RS_isNear(way, zero_vector))
        return NO_HANDLE;

    RS_vec3Normalize(&way);
    int nearest = NO_HANDLE;
    Vec3 line;
    line.RS_setScaled(way, range);
    float length_squared = line.RS_lengthSquared();
    float min_squared = min_range * min_range;
    float max_cosine = 1.0f;
    float min_cosine = RS_cos(RS_toRadians(angle));
    Vec3 start;
    ObjectIterator iterator;
    float distance = 0.0f;
    float nearest_distance = 999999.0f;
    start = *place;
    if (is_flat)
        start.u.values[1] = 0.0f;

    for (int i = 0; types[i] != OBJECT_TYPE_COUNT; i++) {
        for (int handle = RS_objectIterFirst(types[i], &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            if (RS_objectIsInAimCone(handle, &start, &way, min_squared, length_squared, &line, max_cosine, &distance, min_cosine, is_flat)
                && distance < nearest_distance && RS_objectIsAimClear(place, direction, player_handle, handle)) {
                nearest_distance = distance;
                nearest = handle;
            }
        }
    }
    return nearest;
}

// The nearest object in a cone that is easy to aim at and that nothing hides, or -1; seen in a plane through
// the place, instead of from above as in RS_objectFindNearestInCone.
int RS_objectFindNearestInConeOnPlane(int player_handle, int, const Vec3 *place, const Vec3 *direction, float min_range, float range, float angle,
                                      const int *types, const Vec3 *plane_normal)
{
    Vec3 way = *direction;

    if (RS_isNear(way, zero_vector))
        return NO_HANDLE;

    RS_vec3Normalize(&way);
    int nearest = NO_HANDLE;
    Vec3 line;
    line.RS_setScaled(way, range);
    float length_squared = line.RS_lengthSquared();
    float min_squared = min_range * min_range;
    float max_cosine = 1.0f;
    float min_cosine = RS_cos(RS_toRadians(angle));
    Vec3 start;
    ObjectIterator iterator;
    float distance = 0.0f;
    float nearest_distance = 999999.0f;
    start = *place;

    for (int i = 0; types[i] != OBJECT_TYPE_COUNT; i++) {
        for (int handle = RS_objectIterFirst(types[i], &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
            if (RS_objectIsInAimConeOnPlane(handle, &start, direction, min_squared, length_squared, &line, max_cosine, &distance, min_cosine,
                                            plane_normal) && distance < nearest_distance && RS_objectIsAimClear(place,
                                                direction, player_handle, handle)) {
                nearest_distance = distance;
                nearest = handle;
            }
        }
    }
    return nearest;
}

// Tells the average of a filter for vectors over about so many seconds: between the two averages whose times are next to it, the input
// itself counting as one without any time.
void mmlFilterVector::RS_getAverage(float time, Vec3 &result)
{
    Vec3 average;

    if (time < times[0]) {
        Vec3 from = input;
        Vec3 to = averages[0];
        float fraction = time / times[0];
        average.u.values[0] = RS_interpolate(from.u.values[0], to.u.values[0], fraction);
        average.u.values[1] = RS_interpolate(from.u.values[1], to.u.values[1], fraction);
        average.u.values[2] = RS_interpolate(from.u.values[2], to.u.values[2], fraction);
    } else if (time >= times[FILTER_AVERAGE_COUNT - 1]) {
        average = averages[FILTER_AVERAGE_COUNT - 1];
    } else {
        unsigned int i;
        for (i = 1; i < FILTER_AVERAGE_COUNT; i++) {
            if (time < times[i])
                break;
        }
        float fraction = (time - *(times + i - 1)) / (times[i] - *(times + i - 1));
        Vec3 from = averages[i - 1];
        Vec3 to = averages[i];
        average.u.values[0] = RS_interpolate(from.u.values[0], to.u.values[0], fraction);
        average.u.values[1] = RS_interpolate(from.u.values[1], to.u.values[1], fraction);
        average.u.values[2] = RS_interpolate(from.u.values[2], to.u.values[2], fraction);
    }
    result = average;
}

// The height of the ground at a place: that of the landscape, or of water if that is higher and may count, and that of the objects that count as
// ground if there is one right below the place. Returns 0 if there is none.
int RS_groundFindHeight(const Vec3 *place, float *height, GroundHit *hit, int ignores_water)
{
    Vec3 up = y_vector;
    float length = 5000.0f;
    float ground_height;
    float water_height;
    Vec3 ground_normal;
    Vec3 water_normal;
    Vec3 direction;
    Vec3 start;
    Vec3 position;
    GroundHit object_hit;
    float offset = 0.0f;
    int is_found = 0;

    if (RS_landscapeGetHeights(place->u.values[0], place->u.values[2], &ground_height, &water_height, &ground_normal, &water_normal)) {
        if (!ignores_water && water_height > ground_height) {
            ground_height = water_height;
            ground_normal = water_normal;
        }
        position.RS_set(place->u.values[0], ground_height, place->u.values[2]);
        if (hit)
            hit->RS_setGround(position, ground_normal, 0.0f, 3, 1, hit_source.landscape_handle);
        *height = ground_height;
        offset = RS_pebblesGetHeight(&position);
        *height += offset;
        is_found = 1;
    }

    start.RS_setAlong(*place, up, 0.1f);
    direction.RS_setScaled(up, -1.0f);
    int types[2] = {GRP_WALKABLE, GRP_DEAD_CHARACTERS};
    int flags = 10270;
    if (ignores_water)
        flags = 10254;
    if (RS_collideRay(&start, &direction, length, flags, &object_hit, types, 2, 0, 0)) {
        if (is_found && !ignores_water) {
            // The landscape or the water once more.
            if (object_hit.kind == HIT_KIND_LANDSCAPE)
                return 1;
            if (object_hit.kind == HIT_KIND_WATER)
                return 1;
        }
        if (hit)
            *hit = object_hit;
        const Vec3 *found = &object_hit.position;
        *height = found->RS_dot(up) + offset;
        return 1;
    }
    return is_found;
}

// The height of the ground at a place. If there is none, it looks half a unit above it and to all four sides. If that finds nothing either, the
// place itself counts as the ground.
float RS_groundFindHeightNear(const Vec3 *place, GroundHit *hit, int ignores_water)
{
    float height;
    Vec3 other;

    if (RS_groundFindHeight(place, &height, hit, ignores_water))
        return height;
    other = *place;
    other.u.values[1] += 0.5f;
    if (RS_groundFindHeight(&other, &height, hit, ignores_water))
        return height;
    other = *place;
    other.u.values[0] += 0.5f;
    if (RS_groundFindHeight(&other, &height, hit, ignores_water))
        return height;
    other = *place;
    other.u.values[0] -= 0.5f;
    if (RS_groundFindHeight(&other, &height, hit, ignores_water))
        return height;
    other = *place;
    other.u.values[2] += 0.5f;
    if (RS_groundFindHeight(&other, &height, hit, ignores_water))
        return height;
    other = *place;
    other.u.values[2] -= 0.5f;
    if (RS_groundFindHeight(&other, &height, hit, ignores_water))
        return height;

    height = place->u.values[1];
    Vec3 up = y_vector;
    if (hit) {
        Vec3 position;
        position.RS_set(place->u.values[0], height, place->u.values[2]);
        hit->RS_setGround(position, y_vector);
        hit->RS_setPlace(position);
        hit->fraction = 1.0f;
        hit->RS_setNormal(up);
    }
    return height;
}

inline float RS_roundToWhole(float value)
{
    if (value >= 0.0f)
        return (int)(value + 0.5);
    return -(int)(0.5 - value);
}

// A wave for something that sways, in steps: the first four odd waves (1, 3, 5 and 7 times as fast) added up, each rounded to an eighth.
// BUG: i ^ 2 is not the square of i, it flips a bit. With the square this would be close to a triangle; as it is, the wave that is 3 times as fast
// counts the most.
float RS_steppedWave(float time, float frequency)
{
    if (RS_isNearZero(frequency))
        return 0.0f;

    unsigned int steps = 18; // from one end to the other, and two more
    unsigned int waves = 4;
    float period = 1.0f / frequency;
    float height = steps * 0.5f - 1.0f;
    float speed = 6.2831855f / period;
    int sum = 0;
    for (unsigned int i = 1; i < waves * 2; i += 2) {
        float weight = 1.0f / (i ^ 2);
        sum += (int)RS_roundToWhole(weight * sinf(i * speed * time) * height);
    }
    return sum / height;
}

// Makes a rotation of three angles in degrees. It does not touch the position in the matrix.
void RS_mtxSetAngles(Matrix34 result, float heading, float pitch, float roll)
{
    heading = RS_toRadians(heading);
    float cos_x = cosf(heading);
    float sin_x = sinf(heading);
    pitch = RS_toRadians(pitch);
    float cos_y = cosf(pitch);
    float sin_y = sinf(pitch);
    roll = RS_toRadians(roll);
    float cos_z = cosf(roll);
    float sin_z = sinf(roll);

    result[0][0] = cos_x * cos_z - sin_x * sin_z * sin_y;
    result[2][0] = cos_x * sin_z * sin_y + sin_x * cos_z;
    result[1][0] = -sin_z * cos_y;
    result[0][2] = -sin_x * cos_y;
    result[1][2] = sin_y;
    result[2][2] = cos_x * cos_y;
    result[0][1] = sin_x * cos_z * sin_y + cos_x * sin_z;
    result[1][1] = cos_z * cos_y;
    result[2][1] = sin_x * sin_z - cos_x * cos_z * sin_y;
}

// Where to aim at an object.
int RS_objectGetAimPoint(int handle, const Vec3 *start, const Vec3 *line, Vec3 *result)
{
    return RS_findAimPoint(handle, start, line, result);
}

// Works out how much of each average stays in a step of a filter, from the step's length: a tenth is left after its whole time.
void mmlFilter::RS_setStep(float seconds)
{
    for (unsigned int i = 0; i < FILTER_AVERAGE_COUNT; i++)
        old_shares[i] = powf(0.1f, seconds / times[i]);
}

// Gives a filter for vectors its first values: input and averages are 0, and each average takes a second.
void mmlFilterVector::RS_reset()
{
    input.RS_clear();
    for (int i = 0; i < FILTER_AVERAGE_COUNT; i++) {
        averages[i].RS_clear();
        old_shares[i] = 0.0f;
        times[i] = 1.0f;
    }
}

// Moves the averages of a filter for vectors towards the input.
void mmlFilterVector::RS_update(float)
{
    for (int i = 0; i < FILTER_AVERAGE_COUNT; i++) {
        float old_share = old_shares[i];
        averages[i].u.values[0] = averages[i].u.values[0] * old_share + input.u.values[0] * (1.0f - old_share);
        averages[i].u.values[1] = averages[i].u.values[1] * old_share + input.u.values[1] * (1.0f - old_share);
        averages[i].u.values[2] = averages[i].u.values[2] * old_share + input.u.values[2] * (1.0f - old_share);
    }
}

// Gives a filter for vectors the value after a step, and brings its averages up to date.
void mmlFilterVector::RS_addInput(float seconds, const Vec3 &new_input)
{
    input = new_input;
    RS_setStep(seconds);
    RS_update(seconds);
}

// Gives a filter for numbers its first values: input and averages are 0, and each average takes a second.
void mmlFilterScalar::RS_reset()
{
    input = 0.0f;
    for (int i = 0; i < FILTER_AVERAGE_COUNT; i++) {
        averages[i] = 0.0f;
        old_shares[i] = 0.0f;
        times[i] = 1.0f;
    }
}

// Moves the averages of a filter for numbers towards the input.
void mmlFilterScalar::RS_update(float)
{
    for (int i = 0; i < FILTER_AVERAGE_COUNT; i++)
        averages[i] = averages[i] * old_shares[i] + input * (1.0f - old_shares[i]);
}

// Gives a filter for numbers the value after a step, and brings its averages up to date.
void mmlFilterScalar::RS_addInput(float seconds, const float &new_input)
{
    input = new_input;
    RS_setStep(seconds);
    RS_update(seconds);
}

// Tells the average of a filter for numbers over about so many seconds: between the two averages whose times are next to it, the input
// itself counting as one without any time.
void mmlFilterScalar::RS_getAverage(float time, float &result)
{
    float average;

    if (time < times[0]) {
        average = RS_interpolate(input, averages[0], time / times[0]);
    } else if (time >= times[FILTER_AVERAGE_COUNT - 1]) {
        average = averages[FILTER_AVERAGE_COUNT - 1];
    } else {
        unsigned int i;
        for (i = 1; i < FILTER_AVERAGE_COUNT; i++) {
            if (time < times[i])
                break;
        }
        float fraction = (time - *(times + i - 1)) / (times[i] - *(times + i - 1));
        average = RS_interpolate(averages[i - 1], averages[i], fraction);
    }
    result = average;
}
