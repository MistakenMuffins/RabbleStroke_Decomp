// powf: x^y = 2^(y * log2(x)). The logarithm and its product with y are kept in two numbers each (t1 + t2, p_h + p_l), because one float is not
// exact enough.

#include "fdlibm.h"

extern "C" {

static const float bp[] = { 1.0f, 1.5f };
static const float dp_h[] = { 0.0f, 5.84960938e-01f };
static const float dp_l[] = { 0.0f, 1.56322085e-06f };
static const float zero = 0.0f;
static const float one = 1.0f;
static const float two = 2.0f;
static const float two24 = 16777216.0f;
static const float huge = 1.0e30f;
static const float tiny = 1.0e-30f;
// polynomial for (3/2) * (log(x) - 2s - 2/3 * s^3)
static const float L1 = 6.0000002384e-01f;
static const float L2 = 4.2857143283e-01f;
static const float L3 = 3.3333334327e-01f;
static const float L4 = 2.7272811532e-01f;
static const float L5 = 2.3066075146e-01f;
static const float L6 = 2.0697501302e-01f;
static const float P1 = 1.6666667163e-01f;
static const float P2 = -2.7777778450e-03f;
static const float P3 = 6.6137559770e-05f;
static const float P4 = -1.6533901999e-06f;
static const float P5 = 4.1381369442e-08f;
static const float lg2 = 6.9314718246e-01f;
static const float lg2_h = 6.93145752e-01f;
static const float lg2_l = 1.42860654e-06f;
static const float ovt = 4.2995665694e-08f; // -(128 - log2(largest number))
static const float cp = 9.6179670095e-01f; // 2 / (3 ln 2)
static const float cp_h = 9.6179199219e-01f;
static const float cp_l = 4.7017383622e-06f;
static const float ivln2 = 1.4426950216e+00f; // 1 / ln 2
static const float ivln2_h = 1.4426879883e+00f;
static const float ivln2_l = 7.0526075433e-06f;

float powf(float x, float y)
{
    float z, ax, z_h, z_l, p_h, p_l;
    float y1, t1, t2, r, s, t, u, v, w;
    int i, j, k, yisint, n;
    int hx, hy, ix, iy, is;

    GET_FLOAT_WORD(hx, x);
    GET_FLOAT_WORD(hy, y);
    ix = hx & 0x7fffffff;
    iy = hy & 0x7fffffff;

    if (iy == 0) // x^0
        return one;

    if (ix > 0x7f800000 || iy > 0x7f800000) // not a number
        return x + y;

    // For a negative x: is y a whole number? 0: no, 1: an odd one, 2: an even one
    yisint = 0;
    if (hx < 0) {
        if (iy >= 0x4b800000)
            yisint = 2;
        else if (iy >= 0x3f800000) {
            k = (iy >> 23) - 0x7f;
            j = iy >> (23 - k);
            if ((j << (23 - k)) == iy)
                yisint = 2 - (j & 1);
        }
    }

    if (iy == 0x7f800000) { // y is infinite
        if (ix == 0x3f800000)
            return y - y;
        else if (ix > 0x3f800000)
            return (hy >= 0) ? y : zero;
        else
            return (hy < 0) ? -y : zero;
    }
    if (iy == 0x3f800000) { // y is 1 or -1
        if (hy < 0)
            return one / x;
        else
            return x;
    }
    if (hy == 0x40000000) // y is 2
        return x * x;
    if (hy == 0x3f000000) { // y is 0.5
        if (hx >= 0)
            return fn_7F62A690(x);
    }

    ax = fn_7F62AA74(x);
    if (ix == 0x7f800000 || ix == 0 || ix == 0x3f800000) { // x is 0, infinite, 1 or -1
        z = ax;
        if (hy < 0)
            z = one / z;
        if (hx < 0) {
            if (((ix - 0x3f800000) | yisint) == 0)
                z = (z - z) / (z - z);
            else if (yisint == 1)
                z = -z;
        }
        return z;
    }

    // A root of a negative number
    if (((((u32)hx >> 31) - 1) | yisint) == 0)
        return (x - x) / (x - x);

    if (iy > 0x4d000000) { // |y| > 2^27
        if (ix < 0x3f7ffff8) // too large or too small if x is not very near 1
            return (hy < 0) ? huge * huge : tiny * tiny;
        if (ix > 0x3f800007)
            return (hy > 0) ? huge * huge : tiny * tiny;
        // a short series for log(x) is enough
        t = x - 1;
        w = (t * t) * (0.5f - t * (0.333333333333f - t * 0.25f));
        u = ivln2_h * t;
        v = t * ivln2_l - w * ivln2;
        t1 = u + v;
        GET_FLOAT_WORD(is, t1);
        SET_FLOAT_WORD(t1, is & 0xfffff000);
        t2 = v - (t1 - u);
    } else {
        float s2, s_h, s_l, t_h, t_l;
        n = 0;
        if (ix < 0x00800000) { // x is smaller than normal numbers
            ax *= two24;
            n -= 24;
            GET_FLOAT_WORD(ix, ax);
        }
        n += ((ix) >> 23) - 0x7f;
        j = ix & 0x007fffff;
        ix = j | 0x3f800000;
        if (j <= 0x1cc471) // |x| < sqrt(3/2)
            k = 0;
        else if (j < 0x5db3d7) // |x| < sqrt(3)
            k = 1;
        else {
            k = 0;
            n += 1;
            ix -= 0x00800000;
        }
        SET_FLOAT_WORD(ax, ix);

        // s = s_h + s_l = (x - 1) / (x + 1) or (x - 1.5) / (x + 1.5)
        u = ax - bp[k];
        v = one / (ax + bp[k]);
        s = u * v;
        s_h = s;
        GET_FLOAT_WORD(is, s_h);
        SET_FLOAT_WORD(s_h, is & 0xfffff000);
        SET_FLOAT_WORD(t_h, ((ix >> 1) | 0x20000000) + 0x0040000 + (k << 21));
        t_l = ax - (t_h - bp[k]);
        s_l = v * ((u - s_h * t_h) - s_h * t_l);
        // log(ax)
        s2 = s * s;
        r = s2 * s2 * (L1 + s2 * (L2 + s2 * (L3 + s2 * (L4 + s2 * (L5 + s2 * L6)))));
        r += s_l * (s_h + s);
        s2 = s_h * s_h;
        t_h = 3.0f + s2 + r;
        GET_FLOAT_WORD(is, t_h);
        SET_FLOAT_WORD(t_h, is & 0xfffff000);
        t_l = r - ((t_h - 3.0f) - s2);
        u = s_h * t_h;
        v = s_l * t_h + t_l * s;
        p_h = u + v;
        GET_FLOAT_WORD(is, p_h);
        SET_FLOAT_WORD(p_h, is & 0xfffff000);
        p_l = v - (p_h - u);
        z_h = cp_h * p_h;
        z_l = cp_l * p_h + p_l * cp + dp_l[k];
        // log2(ax) = n + dp_h + z_h + z_l
        t = (float)n;
        t1 = (((z_h + z_l) + dp_h[k]) + t);
        GET_FLOAT_WORD(is, t1);
        SET_FLOAT_WORD(t1, is & 0xfffff000);
        t2 = z_l - (((t1 - t) - dp_h[k]) - z_h);
    }

    s = one; // sign of the result
    if (((((u32)hx >> 31) - 1) | (yisint - 1)) == 0)
        s = -one;

    // p_h + p_l = y * (t1 + t2)
    GET_FLOAT_WORD(is, y);
    SET_FLOAT_WORD(y1, is & 0xfffff000);
    p_l = (y - y1) * t1 + y * t2;
    p_h = y1 * t1;
    z = p_l + p_h;
    GET_FLOAT_WORD(j, z);
    if (j > 0x43000000) // z > 128
        return s * huge * huge;
    else if (j == 0x43000000) {
        if (p_l + ovt > z - p_h)
            return s * huge * huge;
    } else if ((j & 0x7fffffff) > 0x43160000) // z < -150
        return s * tiny * tiny;
    else if (j == 0xc3160000) {
        if (p_l <= z - p_h)
            return s * tiny * tiny;
    }

    // 2^(p_h + p_l)
    i = j & 0x7fffffff;
    k = (i >> 23) - 0x7f;
    n = 0;
    if (i > 0x3f000000) { // |z| > 0.5: n is the nearest whole number
        n = j + (0x00800000 >> (k + 1));
        k = ((n & 0x7fffffff) >> 23) - 0x7f;
        SET_FLOAT_WORD(t, n & ~(0x007fffff >> k));
        n = ((n & 0x007fffff) | 0x00800000) >> (23 - k);
        if (j < 0)
            n = -n;
        p_h -= t;
    }
    t = p_l + p_h;
    GET_FLOAT_WORD(is, t);
    SET_FLOAT_WORD(t, is & 0xfffff000);
    u = t * lg2_h;
    v = (p_l - (t - p_h)) * lg2 + t * lg2_l;
    z = u + v;
    w = v - (z - u);
    t = z * z;
    t1 = z - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))));
    r = (z * t1) / (t1 - two) - (w + z * w);
    z = one - (r - z);
    GET_FLOAT_WORD(j, z);
    j += (n << 23);
    if ((j >> 23) <= 0)
        z = fn_7F62AD6C(z, n); // smaller than normal numbers
    else
        SET_FLOAT_WORD(z, j);
    return s * z;
}

}
