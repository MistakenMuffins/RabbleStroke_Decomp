// __kernel_rem_pio2f: __kernel_rem_pio2 for floats, with pieces of 8 bits instead of 24. See there.

#include "fdlibm.h"

extern "C" {

static const int init_jk[] = { 4, 7, 9 }; // how many pieces of 2/pi to begin with, for each prec

// pi/2 in pieces of 8 bits
static const float PIo2[] = {
    1.5703125000e+00f,
    4.5776367188e-04f,
    2.5987625122e-05f,
    7.5437128544e-08f,
    6.0026650317e-11f,
    7.3896444519e-13f,
    5.3845816694e-15f,
    5.6378512969e-18f,
    8.3009228831e-20f,
    3.2756352257e-22f,
    6.3331015649e-25f,
};

static const float zero = 0.0f;
static const float one = 1.0f;
static const float two8 = 2.5600000000e+02f;
static const float twon8 = 3.9062500000e-03f;

int fn_7F62C498(float *x, float *y, int e0, int nx, int prec, const int *ipio2)
{
    int jz, jx, jv, jp, jk, carry, n, iq[20], i, j, k, m, q0, ih;
    float z, fw, f[20], fq[20], q[20];

    jk = init_jk[prec];
    jp = jk;

    // The first digits of 2/pi that matter, and the exponent of q[0]
    jx = nx - 1;
    jv = (e0 - 3) / 8;
    if (jv < 0)
        jv = 0;
    q0 = e0 - 8 * (jv + 1);

    j = jv - jx;
    m = jx + jk;
    for (i = 0; i <= m; i++, j++)
        f[i] = (j < 0) ? zero : (float)ipio2[j];

    // q = x * 2/pi
    for (i = 0; i <= jk; i++) {
        for (j = 0, fw = 0.0f; j <= jx; j++)
            fw += x[j] * f[jx + i - j];
        q[i] = fw;
    }

    jz = jk;
recompute:
    // q as whole numbers of 8 bits, the last one first
    for (i = 0, j = jz, z = q[jz]; j > 0; i++, j--) {
        fw = (float)((int)(twon8 * z));
        iq[i] = (int)(z - two8 * fw);
        z = q[j - 1] + fw;
    }

    // The number of quarter turns
    z = fn_7F62AD6C(z, q0);
    z -= 8.0f * fn_7F62CD1C(z * 0.125f);
    n = (int)z;
    z -= (float)n;
    ih = 0;
    if (q0 > 0) { // some of its bits are in iq[jz - 1]
        i = (iq[jz - 1] >> (8 - q0));
        n += i;
        iq[jz - 1] -= i << (8 - q0);
        ih = iq[jz - 1] >> (7 - q0);
    } else if (q0 == 0) {
        ih = iq[jz - 1] >> 8; // BUG: 7 is meant, as above for q0 > 0. A piece has 8 bits, so this is always 0.
    } else if (z >= 0.5f) {
        ih = 2;
    }

    if (ih > 0) { // more than half: take 1 - q, and one quarter turn more
        n += 1;
        carry = 0;
        for (i = 0; i < jz; i++) {
            j = iq[i];
            if (carry == 0) {
                if (j != 0) {
                    carry = 1;
                    iq[i] = 0x100 - j;
                }
            } else {
                iq[i] = 0xff - j;
            }
        }
        if (q0 > 0) {
            switch (q0) {
            case 1:
                iq[jz - 1] &= 0x7f;
                break;
            case 2:
                iq[jz - 1] &= 0x3f;
                break;
            }
        }
        if (ih == 2) {
            z = one - z;
            if (carry != 0)
                z -= fn_7F62AD6C(one, q0);
        }
    }

    // Nothing is left: more digits of 2/pi are needed
    if (z == zero) {
        j = 0;
        for (i = jz - 1; i >= jk; i--)
            j |= iq[i];
        if (j == 0) {
            for (k = 1; iq[jk - k] == 0; k++)
                ;
            for (i = jz + 1; i <= jz + k; i++) {
                f[jx + i] = (float)ipio2[jv + i];
                for (j = 0, fw = 0.0f; j <= jx; j++)
                    fw += x[j] * f[jx + i - j];
                q[i] = fw;
            }
            jz += k;
            goto recompute;
        }
    }

    // Leave out zeros at the end, or split z into pieces of 8 bits
    if (z == 0.0f) {
        jz -= 1;
        q0 -= 8;
        while (iq[jz] == 0) {
            jz--;
            q0 -= 8;
        }
    } else {
        z = fn_7F62AD6C(z, -q0);
        if (z >= two8) {
            fw = (float)((int)(twon8 * z));
            iq[jz] = (int)(z - two8 * fw);
            jz += 1;
            q0 += 8;
            iq[jz] = (int)fw;
        } else {
            iq[jz] = (int)z;
        }
    }

    // Back to floats
    fw = fn_7F62AD6C(one, q0);
    for (i = jz; i >= 0; i--) {
        q[i] = fw * (float)iq[i];
        fw *= twon8;
    }

    // fq = q * pi/2
    for (i = jz; i >= 0; i--) {
        for (fw = 0.0f, k = 0; k <= jp && k <= jz - i; k++)
            fw += PIo2[k] * q[i + k];
        fq[jz - i] = fw;
    }

    // The sum goes to y, in one, two or three numbers
    switch (prec) {
    case 0:
        fw = 0.0f;
        for (i = jz; i >= 0; i--)
            fw += fq[i];
        y[0] = (ih == 0) ? fw : -fw;
        break;
    case 1:
    case 2:
        fw = 0.0f;
        for (i = jz; i >= 0; i--)
            fw += fq[i];
        y[0] = (ih == 0) ? fw : -fw;
        fw = fq[0] - fw;
        for (i = 1; i <= jz; i++)
            fw += fq[i];
        y[1] = (ih == 0) ? fw : -fw;
        break;
    case 3:
        for (i = jz; i > 0; i--) {
            fw = fq[i - 1] + fq[i];
            fq[i] += fq[i - 1] - fw;
            fq[i - 1] = fw;
        }
        for (i = jz; i > 1; i--) {
            fw = fq[i - 1] + fq[i];
            fq[i] += fq[i - 1] - fw;
            fq[i - 1] = fw;
        }
        for (fw = 0.0f, i = jz; i >= 2; i--)
            fw += fq[i];
        if (ih == 0) {
            y[0] = fq[0];
            y[1] = fq[1];
            y[2] = fw;
        } else {
            y[0] = -fq[0];
            y[1] = -fq[1];
            y[2] = -fw;
        }
    }
    return n & 7;
}

}
