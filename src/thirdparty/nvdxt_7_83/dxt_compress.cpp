/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of dxt_compress.obj (DXT colour / alpha block coder, nvDXTCompression members).  No source of
 * this object is public: reconstructed from the 7.83 object's code (names and parameter types from its symbols).
 */

#include <assert.h>
#include <float.h>
#include <math.h>
#include <string.h>

#include "NV_Common.h"
#include "nvDXTCompression.h"
#include "nvFastDXT.h"
#include "nvProfile.h"


/* the middle value of x, lo, hi (x clamped into [lo, hi]) */
#define CLAMP_MID(x, lo, hi) (((fabs((lo) - (x)) + (lo)) + ((hi) - fabs((hi) - (x)))) * 0.5)


void nvDXTCompression::getAxis(int n, double (*q)[3], double * const axis)
{
    double sp = 0.0;
    double f = 0.0;
    int c = 0;
    int j = 0;
    double s[3][3], t[3][3];
    int i;

    memset(s, 0, sizeof(s));
    memset(t, 0, sizeof(t));

    for (i = 0; i < n; i++)
    {
        s[0][0] += q[i][0] * q[i][0];
        s[0][1] += q[i][0] * q[i][1];
        s[0][2] += q[i][0] * q[i][2];
        s[1][1] += q[i][1] * q[i][1];
        s[1][2] += q[i][1] * q[i][2];
        s[2][2] += q[i][2] * q[i][2];
    }

    for (c = 0; c < 3; c++)
    {
        sp = s[0][0] + s[1][1] + s[2][2];
        f = 3.5 / sp;
        for (i = 0; i < 3; i++)
            for (j = i; j < 3; j++)
                s[i][j] *= f;

        for (j = 0; j < 4; j++)
        {
            t[0][0] = s[0][0] * s[0][0] + s[0][1] * s[0][1] + s[0][2] * s[0][2];
            t[0][1] = s[0][0] * s[0][1] + s[0][1] * s[1][1] + s[0][2] * s[1][2];
            t[0][2] = s[0][0] * s[0][2] + s[0][1] * s[1][2] + s[0][2] * s[2][2];
            t[1][1] = s[0][1] * s[0][1] + s[1][1] * s[1][1] + s[1][2] * s[1][2];
            t[1][2] = s[0][1] * s[0][2] + s[1][1] * s[1][2] + s[1][2] * s[2][2];
            t[2][2] = s[0][2] * s[0][2] + s[1][2] * s[1][2] + s[2][2] * s[2][2];

            s[0][0] = t[0][0] * t[0][0] + t[0][1] * t[0][1] + t[0][2] * t[0][2];
            s[0][1] = t[0][0] * t[0][1] + t[0][1] * t[1][1] + t[0][2] * t[1][2];
            s[0][2] = t[0][0] * t[0][2] + t[0][1] * t[1][2] + t[0][2] * t[2][2];
            s[1][1] = t[0][1] * t[0][1] + t[1][1] * t[1][1] + t[1][2] * t[1][2];
            s[1][2] = t[0][1] * t[0][2] + t[1][1] * t[1][2] + t[1][2] * t[2][2];
            s[2][2] = t[0][2] * t[0][2] + t[1][2] * t[1][2] + t[2][2] * t[2][2];
        }
    }

    i = (s[0][0] > s[1][1]) ? ((s[0][0] > s[2][2]) ? 0 : 2) : ((s[1][1] > s[2][2]) ? 1 : 2);
    f = 1.0 / sqrt(s[i][i]);
    for (j = 0; j < i; j++)
        axis[j] = f * t[j][i];
    for (; j < 3; j++)
        axis[j] = f * t[i][j];
}


void nvDXTCompression::getDiameter(int n, double (*q)[3], double * const axis)
{
    int i, j;
    int i0 = 0, j0 = 0;
    double d, dmax = 0;

    for (i = 0; i < n; i++)
    {
        for (j = i; j < n; j++)
        {
            double dx = q[i][0] - q[j][0];
            double dy = q[i][1] - q[j][1];
            double dz = q[i][2] - q[j][2];

            d = dx * dx + dy * dy + dz * dz;
            if (d > dmax)
            {
                dmax = d;
                i0 = i;
                j0 = j;
            }
        }
    }

    dmax = 1.0 / sqrt(dmax);
    axis[0] = (q[i0][0] - q[j0][0]) * dmax;
    axis[1] = (q[i0][1] - q[j0][1]) * dmax;
    axis[2] = (q[i0][2] - q[j0][2]) * dmax;
}


void nvDXTCompression::sortProjection(int n, double (*q)[3], double * const axis, int * const index, int reverse)
{
    double projection[36];
    int mask[36];
    int i, j, k;

    memset(projection, 0, sizeof(projection));
    memset(mask, 0, sizeof(mask));

    for (i = 0; i < n; i++)
    {
        projection[i] = q[i][0] * axis[0] + q[i][1] * axis[1] + q[i][2] * axis[2];
        mask[i] = 1;
    }

    if (reverse)
    {
        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
                if (mask[j])
                    break;

            for (k = j++; j < n; j++)
                if (mask[j] && projection[j] <= projection[k])
                    k = j;

            mask[k] = 0;
            index[i] = k;
        }
    }
    else
    {
        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
                if (mask[j])
                    break;

            for (k = j++; j < n; j++)
                if (mask[j] && projection[j] < projection[k])
                    k = j;

            mask[k] = 0;
            index[i] = k;
        }
    }
}


int nvDXTCompression::sameOrder(int n, int * const order1, int * const order2)
{
    int i;

    for (i = 0; i < n; i++)
        if (order1[i] != order2[i])
            break;

    if (i < n)
    {
        for (i = 0; i < n; i++)
            if (order1[i] != order2[n - 1 - i])
                break;
    }

    return i == n;
}


double nvDXTCompression::search43Mult(int *levLim, int n, double (*q)[3], double *pMult, int * const idx,
                                      double (* const endPointOut)[3], double * const axis)
{
    double numer = 0.0;
    double denom = 1.0;
    double qs[36][3];
    double mult[36];
    double kq[3][3];
    double k2[3];
    double sK[3];
    int jk[4];
    int i, j, i0, i1, i2, lev, vLev;

    memset(qs, 0, sizeof(qs));
    memset(mult, 0, sizeof(mult));
    memset(kq, 0, sizeof(kq));
    memset(k2, 0, sizeof(k2));
    memset(sK, 0, sizeof(sK));

    lev = 0;
    for (i = 0; i < n; i++)
    {
        for (j = 0; j < 3; j++)
        {
            qs[i][j] = q[idx[i]][j];
            mult[i] = pMult[idx[i]];
        }
    }

    kq[0][0] = kq[0][1] = kq[0][2] = k2[0] = sK[0] = 0.0;
    kq[1][0] = kq[1][1] = kq[1][2] = k2[1] = sK[1] = 0.0;
    kq[2][0] = kq[2][1] = kq[2][2] = k2[2] = sK[2] = 0.0;

    for (i0 = n; ; )
    {
        for (i1 = n; ; )
        {
            for (i2 = n; ; )
            {
                double num_ = -kq[2][0] * kq[2][0] - kq[2][1] * kq[2][1] - kq[2][2] * kq[2][2];

                if (numer * k2[2] >= denom * num_)
                {
                    numer = num_;
                    denom = k2[2];
                    jk[0] = i0;
                    jk[1] = i1;
                    jk[2] = i2;
                }

                if (--i2 < i1 || *levLim < 3)
                    break;

                kq[2][0] += qs[i2][0];
                kq[2][1] += qs[i2][1];
                kq[2][2] += qs[i2][2];
                k2[2] += (5 - 2 * sK[2] - mult[i2]) * mult[i2];
                sK[2] += mult[i2];
                lev = 3;
            }

            if (--i1 < i0)
                break;

            kq[2][0] = kq[1][0] += qs[i1][0];
            kq[2][1] = kq[1][1] += qs[i1][1];
            kq[2][2] = kq[1][2] += qs[i1][2];
            k2[2] = k2[1] += (3 - 2 * sK[1] - mult[i1]) * mult[i1];
            sK[2] = sK[1] += mult[i1];
            lev = 2;
        }

        if (--i0 < 1)
            break;

        kq[2][0] = kq[1][0] = kq[0][0] += qs[i0][0];
        kq[2][1] = kq[1][1] = kq[0][1] += qs[i0][1];
        kq[2][2] = kq[1][2] = kq[0][2] += qs[i0][2];
        k2[2] = k2[1] = k2[0] += (1 - 2 * sK[0] - mult[i0]) * mult[i0];
        sK[2] = sK[1] = sK[0] += mult[i0];
        lev = 1;
    }

    assert(numer < 0);
    if (numer >= 0.0)
    {
        int t = 1;
    }

    jk[3] = n;
    vLev = (jk[0] != jk[1]) + (jk[1] != jk[2]) + (jk[2] != jk[3]);
    if (vLev == 1)
    {
        if (jk[2] == jk[3])
        {
        }
        else if (jk[1] == jk[2])
            jk[2] = jk[3];
        else if (jk[0] == jk[1])
            jk[2] = jk[3] = jk[0];
    }

    kq[2][0] = kq[2][1] = kq[2][2] = sK[2] = k2[2] = 0.0;
    for (lev = i = j = 0; j < 4; j++)
    {
        for (; i < jk[j]; i++)
        {
            sK[2] += j * mult[i];
            k2[2] += (double)j * j * mult[i];
            kq[2][0] += j * qs[i][0];
            kq[2][1] += j * qs[i][1];
            kq[2][2] += j * qs[i][2];
        }
        lev += (jk[j] != n);
    }

    k2[2] -= sK[2] * sK[2];
    {
        double k0 = -sK[2];
        double k1 = lev - sK[2];
        double num_ = -kq[2][0] * kq[2][0] - kq[2][1] * kq[2][1] - kq[2][2] * kq[2][2];

        for (j = 0; j < 3; j++)
        {
            endPointOut[0][j] = (k0 * kq[2][j]) / k2[2];
            endPointOut[1][j] = (k1 * kq[2][j]) / k2[2];
            axis[j] = kq[2][j];
        }

        *levLim = (vLev == 1) ? 1 : lev;
        return (num_ / k2[2]);
    }
}


double nvDXTCompression::searchClipped43Mult(int *levLim, int n, double (*q)[3], double *pMult, int * const idx,
                                             double (* const range)[3], double (* const endPointOut)[3],
                                             double * const axis)
{
    double numer = 0.0;
    double denom = 1.0;
    double qs[36][3];
    double mult[36];
    double kq[3][3];
    double k2[3];
    double sK[3];
    int jk[4];
    int i, j, i0, i1, i2, lev, vLev;

    memset(qs, 0, sizeof(qs));
    memset(mult, 0, sizeof(mult));
    memset(kq, 0, sizeof(kq));
    memset(k2, 0, sizeof(k2));
    memset(sK, 0, sizeof(sK));

    lev = 0;
    for (i = 0; i < n; i++)
    {
        for (j = 0; j < 3; j++)
        {
            qs[i][j] = q[idx[i]][j];
            mult[i] = pMult[idx[i]];
        }
    }

    kq[0][0] = kq[0][1] = kq[0][2] = k2[0] = sK[0] = 0.0;
    kq[1][0] = kq[1][1] = kq[1][2] = k2[1] = sK[1] = 0.0;
    kq[2][0] = kq[2][1] = kq[2][2] = k2[2] = sK[2] = 0.0;

    for (i0 = n; ; )
    {
        for (i1 = n; ; )
        {
            for (i2 = n; ; )
            {
                double k0 = -sK[2];
                double k1 = lev - sK[2];
                double f00 = k0 * k0 + k2[2];
                double f01 = k0 * k1 + k2[2];
                double f11 = k1 * k1 + k2[2];
                double f0011 = f00 * f11;
                double den_ = k2[2] * f0011 * f0011 * lev * lev;
                double num_ = 0.0;

                for (j = 0; j < 3; j++)
                {
                    double x1m = k2[2] * range[0][j];
                    double x1M = k2[2] * range[1][j];
                    double x0 = k0 * kq[2][j];
                    double x1 = k1 * kq[2][j];
                    double x0m = x1m - x0;
                    double x0M = x1M - x0;

                    x1m = (x1m - x1) * f00;
                    x1M = (x1M - x1) * f00;
                    x0 = CLAMP_MID(0.0, x0m, x0M) * f01;
                    x0m *= f0011;
                    x0M *= f0011;
                    x1 = CLAMP_MID(x0, x1m, x1M);
                    x0 = x1 * f01;
                    x1 *= f11;
                    x0 = CLAMP_MID(x0, x0m, x0M);
                    x0m = x0 - x1;
                    x0M = k0 * x1 - k1 * x0;
                    num_ += k2[2] * x0m * x0m + x0M * x0M - kq[2][j] * kq[2][j] * den_;
                }
                den_ *= k2[2];

                if (numer * den_ >= denom * num_)
                {
                    numer = num_;
                    denom = den_;
                    jk[0] = i0;
                    jk[1] = i1;
                    jk[2] = i2;
                }

                if (--i2 < i1 || *levLim < 3)
                    break;

                kq[2][0] += qs[i2][0];
                kq[2][1] += qs[i2][1];
                kq[2][2] += qs[i2][2];
                k2[2] += (5 - 2 * sK[2] - mult[i2]) * mult[i2];
                sK[2] += mult[i2];
                lev = 3;
            }

            if (--i1 < i0)
                break;

            kq[2][0] = kq[1][0] += qs[i1][0];
            kq[2][1] = kq[1][1] += qs[i1][1];
            kq[2][2] = kq[1][2] += qs[i1][2];
            k2[2] = k2[1] += (3 - 2 * sK[1] - mult[i1]) * mult[i1];
            sK[2] = sK[1] += mult[i1];
            lev = 2;
        }

        if (--i0 < 1)
            break;

        kq[2][0] = kq[1][0] = kq[0][0] += qs[i0][0];
        kq[2][1] = kq[1][1] = kq[0][1] += qs[i0][1];
        kq[2][2] = kq[1][2] = kq[0][2] += qs[i0][2];
        k2[2] = k2[1] = k2[0] += (1 - 2 * sK[0] - mult[i0]) * mult[i0];
        sK[2] = sK[1] = sK[0] += mult[i0];
        lev = 1;
    }

    assert(numer < 0);
    if (numer >= 0.0)
    {
        int t = 1;
    }

    jk[3] = n;
    vLev = (jk[0] != jk[1]) + (jk[1] != jk[2]) + (jk[2] != jk[3]);
    if (vLev == 1)
    {
        if (jk[2] == jk[3])
        {
        }
        else if (jk[1] == jk[2])
            jk[2] = jk[3];
        else if (jk[0] == jk[1])
            jk[2] = jk[3] = jk[0];
    }

    kq[2][0] = kq[2][1] = kq[2][2] = sK[2] = k2[2] = 0.0;
    for (lev = i = j = 0; j < 4; j++)
    {
        for (; i < jk[j]; i++)
        {
            sK[2] += j * mult[i];
            k2[2] += (double)j * j * mult[i];
            kq[2][0] += j * qs[i][0];
            kq[2][1] += j * qs[i][1];
            kq[2][2] += j * qs[i][2];
        }
        lev += (jk[j] != n);
    }

    k2[2] -= sK[2] * sK[2];
    {
        double k0 = -sK[2];
        double k1 = lev - sK[2];
        double f00 = k0 * k0 + k2[2];
        double f01 = k0 * k1 + k2[2];
        double f11 = k1 * k1 + k2[2];
        double f0011 = f00 * f11;
        double den_ = k2[2] * f0011 * f0011 * lev * lev;
        double num_ = 0.0;

        for (j = 0; j < 3; j++)
        {
            double x1m = k2[2] * range[0][j];
            double x1M = k2[2] * range[1][j];
            double x0 = k0 * kq[2][j];
            double x1 = k1 * kq[2][j];
            double x0m = x1m - x0;
            double x0M = x1M - x0;

            x1m = (x1m - x1) * f00;
            x1M = (x1M - x1) * f00;
            x0 = CLAMP_MID(0.0, x0m, x0M) * f01;
            x0m *= f0011;
            x0M *= f0011;
            x1 = CLAMP_MID(x0, x1m, x1M);
            x0 = x1 * f01;
            x1 *= f11;
            x0 = CLAMP_MID(x0, x0m, x0M);
            x0m = x0 - x1;
            x0M = k0 * x1 - k1 * x0;
            num_ += k2[2] * x0m * x0m + x0M * x0M - kq[2][j] * kq[2][j] * den_;

            endPointOut[0][j] = (x0 / f0011 + k0 * kq[2][j]) / k2[2];
            endPointOut[1][j] = (x1 / f0011 + k1 * kq[2][j]) / k2[2];
            axis[j] = kq[2][j];
        }

        *levLim = (vLev == 1) ? 1 : lev;
        den_ *= k2[2];
        return (num_ / den_);
    }
}


/* one pixel of the 4- and 3-level error sums of roundMult (the unrolled switch below): twice the smallest squared error
   of the pixel over the levels, min(x, y) * 2 = x + y - |x - y| */
#define ROUND_ERROR4(k) \
    a = p0[4 * (k) + 0] + p1[4 * (k) + 0] + p2[4 * (k) + 0]; \
    b = p0[4 * (k) + 1] + p1[4 * (k) + 1] + p2[4 * (k) + 1]; \
    c = a + b - fabs(a - b); \
    a = p0[4 * (k) + 2] + p1[4 * (k) + 2] + p2[4 * (k) + 2]; \
    b = p0[4 * (k) + 3] + p1[4 * (k) + 3] + p2[4 * (k) + 3]; \
    d += (a = a + b - fabs(a - b)) + c - fabs(a - c);

#define ROUND_ERROR3(k) \
    a = p0[3 * (k) + 0] + p1[3 * (k) + 0] + p2[3 * (k) + 0]; \
    b = p0[3 * (k) + 1] + p1[3 * (k) + 1] + p2[3 * (k) + 1]; \
    c = a + b - fabs(a - b); \
    d += (a = 2 * (p0[3 * (k) + 2] + p1[3 * (k) + 2] + p2[3 * (k) + 2])) + c - fabs(a - c);


double nvDXTCompression::roundMult(int nColors, int n, double (*q)[3], double *pMult, double * const weight,
                                   double (* const endPointIn)[3], int (* const endPointOut)[3], int * const index,
                                   double blockSize)
{
    double m = 0.0;
    double cf = 0.0;
    int bitNum[3] = { 5, 6, 5 };
    double ramp[3][4][4];
    double rampVal[3][4][MAX_PIXEL_PER_BLOCK][4];
    int iRamp[3][4][4];
    int i, j, k, c, i0, j0, lSB;
    double *p0, *p1, *p2;
    double a, b, d;

    memset(rampVal, 0, sizeof(rampVal));
    memset(ramp, 0, sizeof(ramp));

    assert(nColors == 3 || nColors == 4);

    for (i = 0; i < 3; i++)
    {
        lSB = 1 << (8 - bitNum[i]);
        assert(weight[i] != 0);
        for (j = 0; j < 2; j++)
        {
            if (weight[i] != 0.0)
                cf = endPointIn[j][i] / weight[i] * 255.0;
            else
                cf = 0.0;

            c = (int)floor(cf);
            c = (c < 0) ? 0 : ((c < 256) ? c : 256 - lSB);
            c &= 256 - lSB;
            if ((c >> bitNum[i]) + c > cf)
                c = (c - lSB < 0) ? c : c - lSB;
            iRamp[i][0][j] = iRamp[i][j + 1][j] = (c >> bitNum[i]) + c;

            c = (c + lSB < 256) ? c + lSB : c;
            iRamp[i][2 - j][j] = iRamp[i][3][j] = (c >> bitNum[i]) + c;
        }
    }

    assert(n <= MAX_PIXEL_PER_BLOCK);

    if (nColors == 3)
    {
        for (i = 0; i < 3; i++)
        {
            for (j = 0; j < 4; j++)
            {
                double *p;

                iRamp[i][j][2] = (iRamp[i][j][0] + iRamp[i][j][1]) / 2;
                for (k = 0; k < 3; k++)
                    ramp[i][j][k] = iRamp[i][j][k] * weight[i] / 255.0;

                p = rampVal[i][j][0];
                for (k = 0; k < n; k++)
                {
                    *p++ = (q[k][i] - ramp[i][j][0]) * pMult[k] * (q[k][i] - ramp[i][j][0]);
                    *p++ = (q[k][i] - ramp[i][j][1]) * pMult[k] * (q[k][i] - ramp[i][j][1]);
                    *p++ = (q[k][i] - ramp[i][j][2]) * pMult[k] * (q[k][i] - ramp[i][j][2]);
                }
            }
        }
    }
    else if (nColors == 4)
    {
        for (i = 0; i < 3; i++)
        {
            for (j = 0; j < 4; j++)
            {
                double *p;

                iRamp[i][j][2] = (2 * iRamp[i][j][0] + iRamp[i][j][1] + 1) / 3;
                iRamp[i][j][3] = (iRamp[i][j][0] + 2 * iRamp[i][j][1] + 1) / 3;
                for (k = 0; k < 4; k++)
                    ramp[i][j][k] = iRamp[i][j][k] * weight[i] / 255.0;

                p = rampVal[i][j][0];
                for (k = 0; k < n; k++)
                {
                    *p++ = (q[k][i] - ramp[i][j][0]) * pMult[k] * (q[k][i] - ramp[i][j][0]);
                    *p++ = (q[k][i] - ramp[i][j][1]) * pMult[k] * (q[k][i] - ramp[i][j][1]);
                    *p++ = (q[k][i] - ramp[i][j][2]) * pMult[k] * (q[k][i] - ramp[i][j][2]);
                    *p++ = (q[k][i] - ramp[i][j][3]) * pMult[k] * (q[k][i] - ramp[i][j][3]);
                }
            }
        }
    }

    if (nColors == 4)
    {
        m = (weight[0] * weight[0] + weight[1] * weight[1] + weight[2] * weight[2]) * 2 * blockSize;
        i0 = -1;
        for (i = 0; i < 64; i++)
        {
            double a, b, c;
            double *p0 = rampVal[0][i & 3][0];
            double *p1 = rampVal[1][(i >> 2) & 3][0];
            double *p2 = rampVal[2][i >> 4][0];
            double d = 0.0;

            switch (n)
            {
            case 36:
                ROUND_ERROR4(35)
            case 35:
                ROUND_ERROR4(34)
            case 34:
                ROUND_ERROR4(33)
            case 33:
                ROUND_ERROR4(32)
            case 32:
                ROUND_ERROR4(31)
            case 31:
                ROUND_ERROR4(30)
            case 30:
                ROUND_ERROR4(29)
            case 29:
                ROUND_ERROR4(28)
            case 28:
                ROUND_ERROR4(27)
            case 27:
                ROUND_ERROR4(26)
            case 26:
                ROUND_ERROR4(25)
            case 25:
                ROUND_ERROR4(24)
            case 24:
                ROUND_ERROR4(23)
            case 23:
                ROUND_ERROR4(22)
            case 22:
                ROUND_ERROR4(21)
            case 21:
                ROUND_ERROR4(20)
            case 20:
                ROUND_ERROR4(19)
            case 19:
                ROUND_ERROR4(18)
            case 18:
                ROUND_ERROR4(17)
            case 17:
                ROUND_ERROR4(16)
            case 16:
                ROUND_ERROR4(15)
            case 15:
                ROUND_ERROR4(14)
            case 14:
                ROUND_ERROR4(13)
            case 13:
                ROUND_ERROR4(12)
            case 12:
                ROUND_ERROR4(11)
            case 11:
                ROUND_ERROR4(10)
            case 10:
                ROUND_ERROR4(9)
            case 9:
                ROUND_ERROR4(8)
            case 8:
                ROUND_ERROR4(7)
            case 7:
                ROUND_ERROR4(6)
            case 6:
                ROUND_ERROR4(5)
            case 5:
                ROUND_ERROR4(4)
            case 4:
                ROUND_ERROR4(3)
            case 3:
                ROUND_ERROR4(2)
            case 2:
                ROUND_ERROR4(1)
            case 1:
                ROUND_ERROR4(0)
            }

            if (d < m)
            {
                m = d;
                i0 = i;
            }
        }
    }
    else if (nColors == 3)
    {
        m = (weight[0] * weight[0] + weight[1] * weight[1] + weight[2] * weight[2]) * 2 * blockSize;
        i0 = -1;
        for (i = 0; i < 64; i++)
        {
            double a, b, c;
            double *p0 = rampVal[0][i & 3][0];
            double *p1 = rampVal[1][(i >> 2) & 3][0];
            double *p2 = rampVal[2][i >> 4][0];
            double d = 0.0;

            switch (n)
            {
            case 36:
                ROUND_ERROR3(35)
            case 35:
                ROUND_ERROR3(34)
            case 34:
                ROUND_ERROR3(33)
            case 33:
                ROUND_ERROR3(32)
            case 32:
                ROUND_ERROR3(31)
            case 31:
                ROUND_ERROR3(30)
            case 30:
                ROUND_ERROR3(29)
            case 29:
                ROUND_ERROR3(28)
            case 28:
                ROUND_ERROR3(27)
            case 27:
                ROUND_ERROR3(26)
            case 26:
                ROUND_ERROR3(25)
            case 25:
                ROUND_ERROR3(24)
            case 24:
                ROUND_ERROR3(23)
            case 23:
                ROUND_ERROR3(22)
            case 22:
                ROUND_ERROR3(21)
            case 21:
                ROUND_ERROR3(20)
            case 20:
                ROUND_ERROR3(19)
            case 19:
                ROUND_ERROR3(18)
            case 18:
                ROUND_ERROR3(17)
            case 17:
                ROUND_ERROR3(16)
            case 16:
                ROUND_ERROR3(15)
            case 15:
                ROUND_ERROR3(14)
            case 14:
                ROUND_ERROR3(13)
            case 13:
                ROUND_ERROR3(12)
            case 12:
                ROUND_ERROR3(11)
            case 11:
                ROUND_ERROR3(10)
            case 10:
                ROUND_ERROR3(9)
            case 9:
                ROUND_ERROR3(8)
            case 8:
                ROUND_ERROR3(7)
            case 7:
                ROUND_ERROR3(6)
            case 6:
                ROUND_ERROR3(5)
            case 5:
                ROUND_ERROR3(4)
            case 4:
                ROUND_ERROR3(3)
            case 3:
                ROUND_ERROR3(2)
            case 2:
                ROUND_ERROR3(1)
            case 1:
                ROUND_ERROR3(0)
            }

            if (d < m)
            {
                m = d;
                i0 = i;
            }
        }
    }

    j0 = -1;
    p0 = ramp[0][i0 & 3];
    p1 = ramp[1][(i0 >> 2) & 3];
    p2 = ramp[2][i0 >> 4];
    a = 0.0;
    b = 0.0;
    d = 0.0;

    assert(i0 != -1);

    for (i = 0; i < 3; i++)
        for (j = 0; j < 2; j++)
            endPointOut[j][i] = iRamp[i][(i0 >> (i << 1)) & 3][j] >> (8 - bitNum[i]);

    if (nColors == 0 || n == 0)
    {
        int t = 1;
    }

    d = 0.0;
    for (i = 0; i < n; i++)
    {
        b = (weight[0] * weight[0] + weight[1] * weight[1] + weight[2] * weight[2]) * 2;
        j0 = -1;
        for (j = 0; j < nColors; j++)
        {
            a = ((q[i][0] - p0[j]) * (q[i][0] - p0[j]) + (q[i][1] - p1[j]) * (q[i][1] - p1[j]) +
                 (q[i][2] - p2[j]) * (q[i][2] - p2[j])) * pMult[i];
            if (a < b)
            {
                b = a;
                j0 = j;
            }
        }
        d += b;
        assert(j0 != -1);
        index[i] = j0;
    }

    for (i = n; i < MAX_PIXEL_PER_BLOCK; i++)
        index[i] = -1;

    return d;
}


double nvDXTCompression::allSame(RGBBlock *block, int *nColors, int n, double (*q)[3], int (* const endPointOut)[3],
                                 int * const index)
{
    struct gridPoint_
    {
        bool valid;
        unsigned char endPoint[2];
    };

    static int initFlag = 0;
    static int intCoeff[3][4] = { { 1, 0, 0, 1 }, { 1, 1, 0, 2 }, { 1, 2, 1, 3 } };
    static gridPoint_ grid[256][3][3];

    double colorError[3];
    int channelValue[3][3];
    int i, j, k, l, m;

    memset(colorError, 0, sizeof(colorError));

    int bitNum[3] = { 5, 6, 5 };

    assert(*nColors == 3 || *nColors == 4);

    if (!initFlag)
    {
        int p0, p1, p;

        initFlag = 1;
        for (l = 0; l < 3; l++)
        {
            for (i = (1 << bitNum[l]) - 1; i >= 0; i--)
            {
                for (j = (1 << bitNum[l]) - 1; j >= 0; j--)
                {
                    p0 = (i << (8 - bitNum[l])) | (i >> (2 * bitNum[l] - 8));
                    p1 = (j << (8 - bitNum[l])) | (j >> (2 * bitNum[l] - 8));
                    for (k = 0; k < 3; k++)
                    {
                        p = (intCoeff[k][0] * p0 + intCoeff[k][1] * p1 + intCoeff[k][2]) / intCoeff[k][3];
                        if (!grid[p][l][k].valid ||
                            abs(grid[p][l][k].endPoint[1] - grid[p][l][k].endPoint[0]) > abs(p1 - p0))
                        {
                            grid[p][l][k].valid = true;
                            grid[p][l][k].endPoint[0] = i << (8 - bitNum[l]);
                            grid[p][l][k].endPoint[1] = j << (8 - bitNum[l]);
                        }
                    }
                }
            }
        }
    }

    for (j = 0; j < *nColors - 1; j++)
    {
        int delta;
        double error[2];
        int cTopBot[2];

        colorError[j] = 0.0;
        for (i = 0; i < 3; i++)
        {
            int c;

            c = (int)floor(q[0][i] * 255.0 / block->weight[i] + 0.5);
            c = (c < 0) ? 0 : ((c < 256) ? c : 255);

            delta = 1;
            for (l = 0; l < 2; l++, delta = -delta)
            {
                k = c;
                if (!grid[k][i][j].valid || (q[0][i] * 255.0 / block->weight[i] - c) * delta > 0.0)
                    for (k = ((k = c + delta) < 0) ? 0 : ((k < 256) ? k : 255); !grid[k][i][j].valid; k += delta)
                        ;

                error[l] = 0.0;
                for (m = 0; m < n; m++)
                {
                    double d;

                    error[l] += (d = k * block->weight[i] - q[m][i] * 255.0) * d;
                }
                cTopBot[l] = k;
            }

            if (error[0] < error[1])
            {
                colorError[j] += error[0];
                channelValue[i][j] = cTopBot[0];
            }
            else if (error[0] > error[1])
            {
                colorError[j] += error[1];
                channelValue[i][j] = cTopBot[1];
            }
            else
            {
                colorError[j] += error[1];
                channelValue[i][j] = (c & 1) ? cTopBot[0] : cTopBot[1];
            }
        }
    }

    if (*nColors == 4)
    {
        if (block->bForceFourColors)
            j = (colorError[0] <= colorError[2]) ? 0 : 2;
        else
            j = (colorError[0] <= colorError[1]) ? ((colorError[0] <= colorError[2]) ? 0 : 2)
                                                 : ((colorError[1] <= colorError[2]) ? 1 : 2);
    }
    else if (*nColors == 3)
        j = (colorError[0] <= colorError[1]) ? 0 : 1;

    for (i = 0; i < 3; i++)
        for (k = 0; k < 2; k++)
            endPointOut[k][i] = grid[channelValue[i][j]][i][j].endPoint[k] >> (8 - bitNum[i]);

    for (i = 0; i < n; i++)
        index[i] = j + 1;

    if (j)
        *nColors = j + 2;

    return colorError[j];
}


double nvDXTCompression::mapAndRoundMult(int *nColors, int levelLimit, int n, double (*q)[3], double *pMult,
                                         double * const weight, double (* const endPointIn)[3],
                                         int (* const endPointOut)[3], int * const index, double blockSize)
{
    static int mapNumber[2][3] = { { 2, 0, 0 }, { 6, 2, 0 } };
    static double mapCoeff[2][2][6][2][2] = {
        {
            { { { 2.0, -1.0 }, { 0.0, 1.0 } }, { { 1.0, 0.0 }, { -1.0, 2.0 } } },
            { { { 0.0, 0.0 }, { 0.0, 0.0 } } }
        },
        {
            { { { 1.0, 0.0 }, { 0.0, 1.0 } }, { { 1.0, 0.0 }, { -2.0, 3.0 } }, { { 3.0, -2.0 }, { 0.0, 1.0 } },
              { { 2.0, -1.0 }, { -1.0, 2.0 } }, { { 1.5, -0.5 }, { 0.0, 1.0 } }, { { 1.0, 0.0 }, { -0.5, 1.5 } } },
            { { { 1.5, -0.5 }, { 0.0, 1.0 } }, { { 1.0, 0.0 }, { -0.5, 1.5 } } }
        }
    };

    double colorInVar[2][3];
    double e[2];
    int endPointOutVar[2][2][3];
    int outLevVar[2];
    int indexVar[2][36];
    int i, j, k, l, m;

    memset(colorInVar, 0, sizeof(colorInVar));
    memset(e, 0, sizeof(e));
    memset(endPointOutVar, 0, sizeof(endPointOutVar));
    memset(outLevVar, 0, sizeof(outLevVar));
    memset(indexVar, 0, sizeof(indexVar));

    assert(*nColors > 1);
    assert(levelLimit > 1);
    assert(*nColors <= levelLimit);

    m = 0;
    outLevVar[m] = (*nColors == 4);
    e[m] = roundMult(outLevVar[m] + 3, n, q, pMult, weight, endPointIn, endPointOutVar[m], indexVar[m], blockSize);
    m = 1 - m;

    levelLimit -= 2;
    *nColors -= 2;
    for (i = 0; i < levelLimit; i++)
    {
        for (j = 0; j < mapNumber[i][*nColors]; j++)
        {
            for (k = 0; k < 2; k++)
                for (l = 0; l < 3; l++)
                    colorInVar[k][l] = mapCoeff[i][*nColors][j][k][0] * endPointIn[0][l] +
                                       mapCoeff[i][*nColors][j][k][1] * endPointIn[1][l];

            outLevVar[m] = i;
            e[m] = roundMult(i + 3, n, q, pMult, weight, colorInVar, endPointOutVar[m], indexVar[m], blockSize);
            if (e[m] < e[1 - m])
                m = 1 - m;
        }
    }
    m = 1 - m;

    for (i = 0; i < n; i++)
        index[i] = indexVar[m][i];
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            endPointOut[i][j] = endPointOutVar[m][i][j];

    *nColors = outLevVar[m] + 3;
    return e[m];
}


void nvDXTCompression::CodeRGBBlockQuick(RGBBlock *block, int nLevel)
{
    switch (block->format)
    {
    case kDXT1:
    case kDXT3:
    case kDXT5:
        nvFastDXT::FastEncodeDXT1ForceAlphaOne(block, nLevel);
        break;

    case kDXT1a:
        if (nLevel == 3)
            nvFastDXT::FastEncodeDXT1_3(block);
        else
            nvFastDXT::FastEncodeDXT1_4(block);
        break;
    }
}


void nvDXTCompression::CodeAlphaBlockQuick(AlphaBlock *block)
{
    nvFastDXT::FastEncodeDXT5(block);
}


double nvDXTCompression::rmsError(RGBBlock *block)
{
    int endPointOut[2][3];
    int color[4][3];
    double rms;
    int i;

    for (int k = 0; k < 2; k++)
    {
        int r, g, b;

        r = (block->endPoint[k][0] >> 2) & 7;
        r |= block->endPoint[k][0] << 3;
        g = (block->endPoint[k][1] >> 4) & 3;
        g |= block->endPoint[k][1] << 2;
        b = (block->endPoint[k][2] >> 2) & 7;
        b |= block->endPoint[k][2] << 3;

        endPointOut[k][0] = r;
        endPointOut[k][1] = g;
        endPointOut[k][2] = b;
    }

    color[0][0] = endPointOut[0][0];
    color[0][1] = endPointOut[0][1];
    color[0][2] = endPointOut[0][2];
    color[1][0] = endPointOut[1][0];
    color[1][1] = endPointOut[1][1];
    color[1][2] = endPointOut[1][2];

    if (block->nColors == 3)
    {
        color[2][0] = (color[0][0] + color[1][0]) / 2;
        color[2][1] = (color[0][1] + color[1][1]) / 2;
        color[2][2] = (color[0][2] + color[1][2]) / 2;
        color[3][0] = 0;
        color[3][1] = 0;
        color[3][2] = 0;
    }
    else
    {
        color[2][0] = (2 * color[0][0] + color[1][0]) / 3;
        color[2][1] = (2 * color[0][1] + color[1][1]) / 3;
        color[2][2] = (2 * color[0][2] + color[1][2]) / 3;
        color[3][0] = (color[0][0] + 2 * color[1][0]) / 3;
        color[3][1] = (color[0][1] + 2 * color[1][1]) / 3;
        color[3][2] = (color[0][2] + 2 * color[1][2]) / 3;
    }

    for (i = 0; i < block->n; i++)
    {
        int minj;
        double minR;

        if (block->index[i] == -1)
            continue;
        if (block->nColors == 3 && block->index[i] == 3)
            continue;

        minj = -1;
        minR = FLT_MAX;
        for (int j = 0; j < block->nColors; j++)
        {
            double dr = block->colors[i][0] * 255.0;
            dr -= color[j][0];
            dr *= block->weight[0];
            double dg = block->colors[i][1] * 255.0;
            dg -= color[j][1];
            dg *= block->weight[1];
            double db = block->colors[i][2] * 255.0;
            db -= color[j][2];
            db *= block->weight[2];
            double r = dr * dr + dg * dg + db * db;

            if (r < minR)
            {
                minR = r;
                minj = j;
            }
        }

        if (minj != block->index[i])
            block->index[i] = minj;
    }

    rms = 0.0;
    for (i = 0; i < block->n; i++)
    {
        int d = block->index[i];
        double dr = block->colors[i][0] * 255.0;
        dr -= color[d][0];
        dr *= block->weight[0];
        double dg = block->colors[i][1] * 255.0;
        dg -= color[d][1];
        dg *= block->weight[1];
        double db = block->colors[i][2] * 255.0;
        db -= color[d][2];
        db *= block->weight[2];

        rms += dr * dr + dg * dg + db * db;
    }

    return rms;
}


void nvDXTCompression::CodeRGBBlock(RGBBlock *block, int inLevel)
{
    int i, j;

    for (i = 0; i < block->n; i++)
        for (int j = 0; j < 3; j++)
        {
            if (block->colors[i][j] < 0.0)
                block->colors[i][j] = 0.0;
            if (block->colors[i][j] > 1.0)
                block->colors[i][j] = 1.0;
        }

    for (j = 0; j < 3; j++)
    {
        if (block->weight[j] < 0.0)
            block->weight[j] = 0.0;
        if (block->weight[j] > 1.0)
            block->weight[j] = 1.0;
    }

    int goof4[4] = { 0, 3, 1, 2 };
    int goof3[4] = { 0, 2, 1 };
    double nRec = 0.0;
    int nNoRep = 0;
    int indexLogEnd = 0;
    int indexLogFull = 0;
    int sameIndex = 0;
    int m = 0;
    int count = 0;
    int clipFlag = 0;
    double q[MAX_PIXEL_PER_BLOCK][3];
    double qC[MAX_PIXEL_PER_BLOCK][3];
    double gC[3];
    double qNoRep[MAX_PIXEL_PER_BLOCK][3];
    double pMult[MAX_PIXEL_PER_BLOCK];
    double range[2][3];
    double axis[3];
    double e[2];
    double endPointOut[2][2][3];
    int indexMult[MAX_PIXEL_PER_BLOCK];
    int outIndexMult[MAX_PIXEL_PER_BLOCK];
    int index[16][MAX_PIXEL_PER_BLOCK];
    int indexStore[2][MAX_PIXEL_PER_BLOCK];
    int levelLimit[2];
    double qCNoRep[MAX_PIXEL_PER_BLOCK][3];
    bool bAllSame;
    int l, n;

    memset(q, 0, sizeof(q));
    memset(qC, 0, sizeof(qC));
    memset(gC, 0, sizeof(gC));
    memset(qNoRep, 0, sizeof(qNoRep));
    memset(pMult, 0, sizeof(pMult));
    memset(range, 0, sizeof(range));
    memset(axis, 0, sizeof(axis));
    memset(e, 0, sizeof(e));
    memset(endPointOut, 0, sizeof(endPointOut));
    memset(indexMult, 0, sizeof(indexMult));
    memset(outIndexMult, 0, sizeof(outIndexMult));
    memset(index, 0, sizeof(index));
    memset(indexStore, 0, sizeof(indexStore));
    memset(levelLimit, 0, sizeof(levelLimit));

    assert(block != NULL);

    n = block->n;
    if (n == 0)
        return;

    nRec = 1.0 / n;

    if (block->bForceFourColors)
        block->nColors = 4;

    bAllSame = true;
    for (j = 0; j < 3; j++)
    {
        gC[j] = 0.0;
        for (i = 0; i < n; i++)
        {
            bAllSame &= (block->colors[i][j] == block->colors[0][j]);
            gC[j] += (q[i][j] = block->colors[i][j] * block->weight[j]);
        }
    }

    if (bAllSame)
    {
        levelLimit[0] = inLevel;
        allSame(block, levelLimit, n, q, block->endPoint, block->index);
        block->nColors = levelLimit[0];
        return;
    }

    for (j = 0; j < 3; j++)
    {
        gC[j] /= n;
        for (i = 0; i < n; i++)
            qC[i][j] = q[i][j] - gC[j];
        range[0][j] = -gC[j];
        range[1][j] = block->weight[j] - gC[j];
    }

    for (i = 0; i < MAX_PIXEL_PER_BLOCK; i++)
        for (j = 0; j < 3; j++)
        {
            qNoRep[i][j] = 0.0;
            qCNoRep[i][j] = 0.0;
        }

    for (nNoRep = i = 0; i < n; i++)
    {
        for (j = 0; j < nNoRep; j++)
            if (qNoRep[j][0] == q[i][0] && qNoRep[j][1] == q[i][1] && qNoRep[j][2] == q[i][2])
                break;

        if (j == nNoRep)
        {
            qNoRep[j][0] = q[i][0];
            qNoRep[j][1] = q[i][1];
            qNoRep[j][2] = q[i][2];
            qCNoRep[j][0] = qC[i][0];
            qCNoRep[j][1] = qC[i][1];
            qCNoRep[j][2] = qC[i][2];
            pMult[j] = 1.0;
            nNoRep++;
        }
        else
        {
            qCNoRep[j][0] += qC[i][0];
            qCNoRep[j][1] += qC[i][1];
            qCNoRep[j][2] += qC[i][2];
            pMult[j] += 1.0;
        }
        indexMult[i] = j;
    }

    for (i = 0; i < nNoRep; i++)
    {
        pMult[i] *= nRec;
        qCNoRep[i][0] *= nRec;
        qCNoRep[i][1] *= nRec;
        qCNoRep[i][2] *= nRec;
    }

    if (nNoRep == 1)
    {
        for (j = 0; j < 3; j++)
            for (int i = 0; i < n; i++)
                q[i][j] = block->colors[i][j] * block->weight[j];

        levelLimit[0] = inLevel;
        allSame(block, levelLimit, n, q, block->endPoint, block->index);
        block->nColors = levelLimit[0];
        return;
    }

    if (nNoRep == 2)
    {
        if (block->bForceFourColors)
            block->nColors = 4;
        else
            block->nColors = 2;

        mapAndRoundMult(&block->nColors, inLevel, nNoRep, qNoRep, pMult, block->weight, qNoRep, block->endPoint,
                        outIndexMult, block->blockSize);

        for (i = 0; i < n; i++)
        {
            int n = outIndexMult[indexMult[i]];
            block->index[i] = outIndexMult[indexMult[i]];
        }
        return;
    }

    indexLogFull = indexLogEnd = 0;
    getAxis(n, qC, axis);
    sortProjection(nNoRep, qNoRep, axis, index[0], 0);

    for (i = 0; i < 2; i++)
    {
        count = 16;
        do
        {
            levelLimit[i] = inLevel - 1;
            if (i + count - 1 != 16)
            {
                e[i] = search43Mult(&levelLimit[i], nNoRep, qCNoRep, pMult, index[indexLogEnd], endPointOut[i], axis);
                m = i;
            }
            else
                getDiameter(nNoRep, qNoRep, axis);

            indexLogEnd = (indexLogEnd + 1) % 16;
            indexLogFull |= (indexLogEnd == 0);

            for (l = 0; l < 2; l++)
            {
                sortProjection(nNoRep, qNoRep, axis, index[indexLogEnd], l);

                for (j = indexLogEnd - 1; j >= 0; j--)
                {
                    sameIndex = sameOrder(nNoRep, index[j], index[indexLogEnd]);
                    if (sameIndex)
                        break;
                }

                if (!sameIndex && indexLogFull)
                {
                    for (j = indexLogEnd + 1; j < 16; j++)
                    {
                        sameIndex = sameOrder(nNoRep, index[j], index[indexLogEnd]);
                        if (sameIndex)
                            break;
                    }
                }

                if (!sameIndex || !count)
                    break;
            }
        } while (count-- && !sameIndex);

        for (j = 0; j < nNoRep; j++)
            indexStore[i][j] = index[indexLogEnd][j];
    }

    if (m == 1)
        m = (e[0] < e[1]) ? 0 : 1;

    if (m == 0)
    {
        int t = 1;
    }

    clipFlag = 0;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            clipFlag = clipFlag || endPointOut[m][i][j] < range[0][j] || endPointOut[m][i][j] > range[1][j];

    if (clipFlag)
    {
        for (i = 0; i < nNoRep; i++)
            index[0][i] = indexStore[m][i];

        count = 8;
        indexLogFull = indexLogEnd = 0;
        do
        {
            levelLimit[m] = inLevel - 1;
            e[m] = searchClipped43Mult(&levelLimit[m], nNoRep, qCNoRep, pMult, index[indexLogEnd], range,
                                       endPointOut[m], axis);

            indexLogEnd = (indexLogEnd + 1) % 16;
            indexLogFull |= (indexLogEnd == 0);

            for (l = 0; l < 2; l++)
            {
                sortProjection(nNoRep, qNoRep, axis, index[indexLogEnd], l);

                for (j = indexLogEnd - 1; j >= 0; j--)
                {
                    sameIndex = sameOrder(nNoRep, index[j], index[indexLogEnd]);
                    if (sameIndex)
                        break;
                }

                if (!sameIndex && indexLogFull)
                {
                    for (j = indexLogEnd + 1; j < 16; j++)
                    {
                        sameIndex = sameOrder(nNoRep, index[j], index[indexLogEnd]);
                        if (sameIndex)
                            break;
                    }
                }

                if (!sameIndex)
                    break;
            }
        } while (count-- && !sameIndex);
    }

    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            endPointOut[1 - m][i][j] = endPointOut[m][i][j] + gC[j];

    block->nColors = levelLimit[m] + 1;
    if (block->bForceFourColors)
        block->nColors = 4;

    mapAndRoundMult(&block->nColors, inLevel, nNoRep, qNoRep, pMult, block->weight, endPointOut[1 - m],
                    block->endPoint, outIndexMult, block->blockSize);

    if (block->bForceFourColors && block->nColors == 3)
        block->nColors = 4;

    for (i = 0; i < n; i++)
        block->index[i] = outIndexMult[indexMult[i]];
}


void nvDXTCompression::CodeAlphaBlock(AlphaBlock *b)
{
    if (b->quality == kQualityFastest)
    {
        CodeAlphaBlockQuick(b);
        return;
    }

    int newLevel[5] = { 8, 6, 6, 6, 6 };
    double e[5];
    double alphaFiltered[5][MAX_PIXEL_PER_BLOCK];
    int index[5][MAX_PIXEL_PER_BLOCK];
    int nFiltered[5];
    int endPointOut[5][2];

    memset(e, 0, sizeof(e));
    memset(alphaFiltered, 0, sizeof(alphaFiltered));
    memset(index, 0, sizeof(index));
    memset(nFiltered, 0, sizeof(nFiltered));
    memset(endPointOut, 0, sizeof(endPointOut));

    int zeroMask[5] = { 0, 0, 1, 0, 1 };
    int oneMask[5] = { 0, 0, 0, 1, 1 };
    int mask[5];
    int enforceZero, enforceOne;
    int i, j, k;

    for (i = 0; i < 5; i++)
        nFiltered[i] = 0;

    for (i = 0; i < b->n; i++)
    {
        alphaFiltered[0][nFiltered[0]++] = b->alpha[i];
        alphaFiltered[1][nFiltered[1]++] = b->alpha[i];
        if (b->alpha[i] != 0.0)
            alphaFiltered[2][nFiltered[2]++] = b->alpha[i];
        if (b->alpha[i] != 1.0)
            alphaFiltered[3][nFiltered[3]++] = b->alpha[i];
        if (b->alpha[i] != 0.0 && b->alpha[i] != 1.0)
            alphaFiltered[4][nFiltered[4]++] = b->alpha[i];
    }

    enforceZero = b->enforceZero && nFiltered[0] != nFiltered[2];
    enforceOne = b->enforceOne && nFiltered[0] != nFiltered[3];

    mask[0] = 1;
    mask[1] = 1;
    mask[2] = (nFiltered[2] != nFiltered[1]);
    mask[3] = (nFiltered[3] != nFiltered[1]);
    mask[4] = (nFiltered[4] != nFiltered[1]);

    for (i = 0; i < 5; i++)
    {
        if (mask[i])
        {
            e[i] = quantizeAlpha(newLevel[i], nFiltered[i], alphaFiltered[i], endPointOut[i], index[i]);
            mask[i] = 1;
            if (enforceZero && !zeroMask[i])
                mask[i] &= (endPointOut[i][0] == 0 || endPointOut[i][1] == 0);
            if (enforceOne && !oneMask[i])
                mask[i] &= (endPointOut[i][0] == 1 || endPointOut[i][1] == 1);
        }
    }

    for (i = 0; i < 5; i++)
        if (mask[i])
            break;

    for (k = i++; i < 5; i++)
        if (mask[i] && e[i] < e[k])
            k = i;

    b->level = newLevel[k];
    b->endPoint[0] = endPointOut[k][0];
    b->endPoint[1] = endPointOut[k][1];

    for (i = j = 0; i < b->n; i++)
    {
        if (b->alpha[i] == 0.0 && zeroMask[k])
            b->index[i] = 6;
        else if (b->alpha[i] == 1.0 && oneMask[k])
            b->index[i] = 7;
        else
            b->index[i] = index[k][j++];
    }
}


double nvDXTCompression::quantizeAlpha(int level, int n, double * const alpha, int * const endPointOut,
                                       int * const index)
{
    double qS = 0.0;
    double kS = 0.0;
    double kq = 0.0;
    double k2 = 0.0;
    double e = 0.0;
    double num = 0.0;
    double den = 0.0;
    double nD = 0.0;
    double nR = 0.0;
    double binBoundary[MAX_ALPHA_LEVELS - 1];
    double alphaCentered[MAX_PIXEL_PER_BLOCK];
    double endPoint[2];
    double endPoint_[2];
    int cluster[MAX_ALPHA_LEVELS];
    int clusterEnd[2][MAX_ALPHA_LEVELS];
    int newAlpha[MAX_ALPHA_LEVELS];
    int i, j, k, l;

    memset(binBoundary, 0, sizeof(binBoundary));
    memset(alphaCentered, 0, sizeof(alphaCentered));
    memset(endPoint, 0, sizeof(endPoint));
    memset(endPoint_, 0, sizeof(endPoint_));
    memset(endPoint_, 0, sizeof(endPoint_));
    memset(cluster, 0, sizeof(cluster));
    memset(clusterEnd, 0, sizeof(clusterEnd));
    memset(newAlpha, 0, sizeof(newAlpha));

    int count = 64;
    int nClusters, stable;

    assert(level > 1 && level <= MAX_ALPHA_LEVELS);

    if (n == 0)
        return 0.0;

    nD = n;
    nR = 1.0 / nD;

    qS = endPoint[0] = endPoint[1] = alpha[0];
    index[0] = 0;
    for (i = 1; i < n; i++)
    {
        if (endPoint[0] > alpha[i])
            endPoint[0] = alpha[i];
        if (endPoint[1] < alpha[i])
            endPoint[1] = alpha[i];
        qS += alpha[i];
        index[0] = 0;
    }
    qS *= nR;

    for (i = 0; i < n; i++)
        alphaCentered[i] = alpha[i] - qS;
    endPoint[0] -= qS;
    endPoint[1] -= qS;

    do
    {
        stable = 1;
        for (i = 0; i < level - 1; i++)
        {
            binBoundary[i] = (endPoint[1] - endPoint[0]) / (level - 1) * (i + 0.5) + endPoint[0];
            cluster[i] = 0;
        }
        cluster[level - 1] = 0;

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < level - 1; j++)
                if (alphaCentered[i] < binBoundary[j])
                    break;
            cluster[j]++;
            stable &= (index[i] == j);
            index[i] = j;
        }

        nClusters = 0;
        for (j = 0; j < level; j++)
            nClusters += (cluster[j] != 0);
        if (nClusters == 1)
            break;

        kq = kS = k2 = 0.0;
        for (i = 0; i < n; i++)
        {
            kq += index[i] * alphaCentered[i];
            kS += index[i];
            k2 += (double)index[i] * index[i];
        }
        kS *= nR;
        k2 -= nD * kS * kS;

        {
            double k0 = -kS;
            double k1 = level - 1.0 - kS;
            double f00 = nD * k0 * k0 + k2;
            double f01 = nD * k0 * k1 + k2;
            double f11 = nD * k1 * k1 + k2;
            double f0011 = f00 * f11;
            double den_ = k2 * f0011 * f0011 * (level - 1.0) * (level - 1.0);
            double num_ = 0.0;

            {
                double x0, x1, x0m, x0M;
                double x1m = -qS * k2;
                double x1M = (1.0 - qS) * k2;

                x0 = k0 * kq;
                x1 = k1 * kq;
                x0m = x1m - x0;
                x0M = x1M - x0;

                x1m = (x1m - x1) * f00;
                x1M = (x1M - x1) * f00;
                x0 = CLAMP_MID(0.0, x0m, x0M) * f01;
                x0m *= f0011;
                x0M *= f0011;
                x0 = (x1 = CLAMP_MID(x0, x1m, x1M)) * f01;
                x1 *= f11;
                x0m = (x0 = CLAMP_MID(x0, x0m, x0M)) - x1;
                x0M = k0 * x1 - k1 * x0;
                num = k2 * x0m * x0m + nD * x0M * x0M - kq * kq * den_;
                den = den_ * k2;

                endPoint_[0] = endPoint[0];
                endPoint_[1] = endPoint[1];
                endPoint[0] = (x0 / f0011 + k0 * kq) / k2;
                endPoint[1] = (x1 / f0011 + k1 * kq) / k2;
            }
        }

        if (!count--)
            break;

        if (stable)
        {
            for (j = 0; j < level; j++)
                clusterEnd[0][j] = -1;

            for (i = 0; i < n; i++)
            {
                j = index[i];
                if (clusterEnd[0][j] == -1)
                {
                    clusterEnd[1][j] = i;
                    clusterEnd[0][j] = i;
                }
                else
                {
                    if (alphaCentered[clusterEnd[0][j]] > alphaCentered[i])
                        clusterEnd[0][j] = i;
                    if (alphaCentered[clusterEnd[1][j]] < alphaCentered[i])
                        clusterEnd[1][j] = i;
                }
            }

            for (l = 0; l < 2; l++)
            {
                double f;
                double kST = (f = (l == 0) ? 1.0 : -1.0) * nR + kS;
                double k2T_0 = k2 + 1.0 - f * 2 * kS - nR;

                for (j = l; j < level + l - 1; j++)
                {
                    if (cluster[j] && (cluster[j] > 1 || nClusters > 2))
                    {
                        double kqT = f * alphaCentered[clusterEnd[1 - l][j]] + kq;
                        double k2T = f * 2 * j + k2T_0;
                        double k0 = -kST;
                        double k1 = level - 1.0 - kST;
                        double f00 = nD * k0 * k0 + k2T;
                        double f01 = nD * k0 * k1 + k2T;
                        double f11 = nD * k1 * k1 + k2T;
                        double f0011 = f00 * f11;
                        double den_ = k2T * f0011 * f0011 * (level - 1.0) * (level - 1.0);
                        double num_;
                        double x0, x1, x0m, x0M;
                        double x1m = -qS * k2T;
                        double x1M = (1.0 - qS) * k2T;

                        x0 = k0 * kqT;
                        x1 = k1 * kqT;
                        x0m = x1m - x0;
                        x0M = x1M - x0;

                        x1m = (x1m - x1) * f00;
                        x1M = (x1M - x1) * f00;
                        x0 = CLAMP_MID(0.0, x0m, x0M) * f01;
                        x0m *= f0011;
                        x0M *= f0011;
                        x0 = (x1 = CLAMP_MID(x0, x1m, x1M)) * f01;
                        x1 *= f11;
                        x0m = (x0 = CLAMP_MID(x0, x0m, x0M)) - x1;
                        x0M = k0 * x1 - k1 * x0;
                        num_ = k2T * x0m * x0m + nD * x0M * x0M - kqT * kqT * den_;
                        den_ *= k2T;

                        if (num * den_ > num_ * den)
                        {
                            endPoint[0] = (x0 / f0011 + k0 * kqT) / k2T;
                            endPoint[1] = (x1 / f0011 + k1 * kqT) / k2T;
                            num = num_;
                            den = den_;
                            stable = 0;
                            break;
                        }
                    }
                }

                if (!stable)
                    break;
            }
        }
    } while (!stable);

    for (i = 0; i < 2; i++)
    {
        newAlpha[i] = (int)floor((qS + endPoint[i]) * 255.0 + 0.5);
        newAlpha[i] = (newAlpha[i] < 0) ? 0 : ((newAlpha[i] > 255) ? 255 : newAlpha[i]);
    }

    for (i = 2; i < level; i++)
        newAlpha[i] = ((level - i) * newAlpha[0] + (i - 1) * newAlpha[1] + (level - 2) / 2) / (level - 1);

    endPointOut[0] = newAlpha[0];
    endPointOut[1] = newAlpha[1];

    e = 0.0;
    for (i = 0; i < n; i++)
    {
        k = 0;
        for (j = 1; j < level; j++)
            if (fabs(newAlpha[j] - alpha[i] * 255.0) < fabs(newAlpha[k] - alpha[i] * 255.0))
                k = j;

        index[i] = k;
        e += (newAlpha[k] - alpha[i] * 255.0) * (newAlpha[k] - alpha[i] * 255.0);
    }

    return e;
}


int CodeRGBBlockCount = 0;

void nvDXTCompression::CodeRGBBlock(RGBBlock *block)
{
    CodeRGBBlockCount++;

    if (block->quality == kQualityFastest)
    {
        CodeRGBBlockQuick(block, 4);
        if (block->bForceFourColors)
            return;

        RGBBlock block4;
        memcpy(&block4, block, sizeof(RGBBlock));
        double v4 = rmsError(block);

        CodeRGBBlockQuick(block, 3);
        double v3 = rmsError(block);

        if (v3 <= v4)
            return;
        memcpy(block, &block4, sizeof(RGBBlock));
    }
    else if (block->bForceFourColors)
    {
        RGBBlock block4quick;

        CodeRGBBlockQuick(block, 4);
        if (block->quality == kQualityNormal)
            return;

        memcpy(&block4quick, block, sizeof(RGBBlock));
        double v4quick = rmsError(block);

        CodeRGBBlock(block, 4);
        double v4 = rmsError(block);

        if (v4 <= v4quick)
            return;
        memcpy(block, &block4quick, sizeof(RGBBlock));
    }
    else if (block->n < 16)
    {
        CodeRGBBlock(block, 3);
        if (block->quality == kQualityNormal)
            return;

        double v3 = rmsError(block);
        RGBBlock block3;
        memcpy(&block3, block, sizeof(RGBBlock));

        CodeRGBBlockQuick(block, 3);
        double v3quick = rmsError(block);

        if (v3 <= v3quick)
        {
            memcpy(block, &block3, sizeof(RGBBlock));
            return;
        }
    }
    else
    {
        RGBBlock block3;
        RGBBlock block4;
        RGBBlock block3quick;
        RGBBlock block4quick;

        CodeRGBBlock(block, 4);
        memcpy(&block4, block, sizeof(RGBBlock));
        double v4 = rmsError(block);

        CodeRGBBlock(block, 3);
        memcpy(&block3, block, sizeof(RGBBlock));
        double v3 = rmsError(block);

        double v3quick = FLT_MAX;
        double v4quick = FLT_MAX;

        if (block->quality == kQualityHighest)
        {
            CodeRGBBlockQuick(block, 3);
            memcpy(&block3quick, block, sizeof(RGBBlock));
            v3quick = rmsError(block);

            CodeRGBBlockQuick(block, 4);
            memcpy(&block4quick, block, sizeof(RGBBlock));
            v4quick = rmsError(block);
        }

        if (v4 <= v4quick && v4 <= v3 && v4 <= v3quick)
            memcpy(block, &block4, sizeof(RGBBlock));
        else if (v3 <= v4quick && v3 <= v4 && v3 <= v3quick)
            memcpy(block, &block3, sizeof(RGBBlock));
        else if (v4quick <= v3 && v4quick <= v4 && v4quick <= v3quick)
            memcpy(block, &block4quick, sizeof(RGBBlock));
        else if (v3quick <= v3 && v3quick <= v4 && v3quick <= v4quick)
            memcpy(block, &block3quick, sizeof(RGBBlock));
        else
            assert(0);
    }
}


/* June 2005 nvProfile::SetDefaultParameterValues: the 7.83 text (its /Od twin is
   the last function of the 7.83 debug dxt_compress.obj) without the 7.83-only parts - the duplicate profile-flag block
   in front of SetDefaultOptions, the output scale / bias / wrap / luminance defaults (the June options have none) - and
   with the June fade factor `* 0.01f` (7.83: `/ 100.0f`; light / material multiply by a 0.01f constant). */
void nvProfile::SetDefaultParameterValues(CompressionOptions &options)
{
    float alpha;

    options.SetDefaultOptions();
    options.fadeAmount = 15;

    options.custom_filter_data.div = 3;
    options.custom_filter_data.bias = 0;
    options.unsharp_data.radius = 5.0;
    options.unsharp_data.amount = 0.5;
    options.unsharp_data.threshold = 0;
    options.xsharp_data.strength = 255;
    options.xsharp_data.threshold = 255;

    options.quality = kQualityHighest;
    options.bErrorDiffusion = false;
    options.bUserSpecifiedFadingAmounts = false;
    options.textureFormat = options.textureFormat;
    options.weightType = kLuminanceWeighting;
    options.textureType = kTextureType2D;
    options.mipMapGeneration = kGenerateMipMaps;
    options.specifiedMipMaps = 0;
    options.bBinaryAlpha = false;
    options.bAlphaBorder = false;
    options.bBorder = false;
    options.borderColor.u = 0;
    options.mipFilterType = kMipFilterTriangle;
    options.bFadeColor = false;
    options.bFadeAlpha = false;
    options.fadeToColor.u = 0x808080;
    options.fadeToDelay = 0;
    options.alphaThreshold = 128;
    options.bDitherColor = false;
    options.bDitherMip0 = false;
    options.sharpenFilterType = kSharpenFilterNone;
    options.filterGamma = 2.2f;
    options.bEnableFilterGamma = false;
    options.filterWidth = 10.0f;
    options.bOverrideFilterWidth = false;
    options.filterBlur = 1.0f;

    options.normalMap.bEnableNormalMapConversion = false;
    options.normalMap.heightConversionMethod = kAlphaChannel;
    options.normalMap.filterKernel = kFilter4x;
    options.normalMap.alphaResult = kAlphaHeight;
    options.normalMap.bWrap = false;
    options.normalMap.bInvertX = false;
    options.normalMap.bInvertY = false;
    options.normalMap.bAddHeightMap = false;
    options.normalMap.bNormalMapSwapRGB = false;
    options.normalMap.scale = 2.2f;
    options.normalMap.minz = 0;

    bUseBackgroundImage = false;
    strcpy(backgroundFileName, "");
    bLightEnable = false;
    bShowDifferences = false;
    bShowFiltering = false;
    bShowMipMapping = true;
    bShowAnisotropic = true;
    clearColor.u = 0;
    bViewDXT1 = true;
    bViewDXT2 = true;
    bViewDXT3 = true;
    bViewDXT5 = true;
    bViewA4R4G4B4 = true;
    bViewA1R5G5B5 = true;
    bViewR5G6B5 = true;
    bViewA8R8G8B8 = true;
    bAlphaBlending = false;
    options.bUserSpecifiedFadingAmounts = false;
    options.userFadingSet = 0;
    bPreviewDisableMipMaps = false;
    readDepth = 3000;
    bLoadMipMaps = false;

    alpha = 1.0f - options.fadeAmount * 0.01f;
    options.userFadingAmounts[0] = 1.0f;
    for (int i = 1; i < MAX_MIP_MAPS; i++)
        options.userFadingAmounts[i] = alpha * options.userFadingAmounts[i - 1];

    strcpy(profileFileName, "<no profile loaded>");
}
