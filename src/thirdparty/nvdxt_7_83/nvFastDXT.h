/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction: the fast DXT1 / DXT5 block encoder of fastDXTC.obj (class nvFastDXT, all members static).  Member
 * names and signatures from the 7.83 objects' symbols (private helpers are 'C' = private static); __GLcolor is the float
 * RGBA colour of the encoder (16 bytes, r g b a).  Members are added as they are reconstructed.
 */

#ifndef NVFASTDXT_H
#define NVFASTDXT_H


class __GLcolor
{
public:
    float r, g, b, a;
};


class RGBBlock;
class AlphaBlock;


class nvFastDXT
{
public:
    static void FastEncodeDXT1AllPixelsSame(RGBBlock *block);
    static void FastEncodeDXT1_3(RGBBlock *block);
    static void FastEncodeDXT1_4(RGBBlock *block);
    static void FastEncodeDXT1ForceAlphaOne(RGBBlock *block, int nLevel);
    static void FastEncodeDXT5(AlphaBlock *block);

private:
    static void Square3x3SymmetricMatrix(float (* const a)[3], float (* const b)[3]);
    static void UnpackRGB565Color(unsigned short c, __GLcolor *color);
    static void RoundTwoComponents(float f0, float f1, unsigned short *i0, unsigned short *i1);
    static void PackTwoColors(const __GLcolor *color0, const __GLcolor *color1, unsigned short *packed0,
                              unsigned short *packed1);
    static void ClipExtrema(RGBBlock *block, __GLcolor *lower, __GLcolor *upper);
    static void QuantizeExtrema(RGBBlock *block, __GLcolor *fcolor0, __GLcolor *fcolor1);
    static unsigned int computeBlockIndex(int width, int height, int depth, int img, int row, int col);
};


/* x clamped into [0, 1] */
#define CLAMP01(x) (((x) >= 0.0f) ? (((x) > 1.0f) ? 1.0f : (x)) : 0.0f)

inline void nvFastDXT::PackTwoColors(const __GLcolor *color0, const __GLcolor *color1, unsigned short *packed0,
                              unsigned short *packed1)
{
    float r0, g0, b0, r1, g1, b1;
    unsigned short ir0, ig0, ib0, ir1, ig1, ib1;

    r0 = CLAMP01(color0->r) * 31.0f;
    g0 = CLAMP01(color0->g) * 63.0f;
    b0 = CLAMP01(color0->b) * 31.0f;
    r1 = CLAMP01(color1->r) * 31.0f;
    g1 = CLAMP01(color1->g) * 63.0f;
    b1 = CLAMP01(color1->b) * 31.0f;

    RoundTwoComponents(r0, r1, &ir0, &ir1);
    RoundTwoComponents(g0, g1, &ig0, &ig1);
    RoundTwoComponents(b0, b1, &ib0, &ib1);

    *packed0 = (ir0 << 11) & 0xf800;
    *packed0 |= (ig0 << 5) & 0x7e0;
    *packed0 |= ib0 & 0x1f;
    *packed1 = (ir1 << 11) & 0xf800;
    *packed1 |= (ig1 << 5) & 0x7e0;
    *packed1 |= ib1 & 0x1f;
}

inline void nvFastDXT::Square3x3SymmetricMatrix(float (* const a)[3], float (* const b)[3])
{
    b[0][0] = a[0][0] * a[0][0] + a[0][1] * a[0][1] + a[0][2] * a[0][2];
    b[0][1] = a[0][0] * a[0][1] + a[0][1] * a[1][1] + a[0][2] * a[1][2];
    b[0][2] = a[0][0] * a[0][2] + a[0][1] * a[1][2] + a[0][2] * a[2][2];
    b[1][1] = a[0][1] * a[0][1] + a[1][1] * a[1][1] + a[1][2] * a[1][2];
    b[1][2] = a[0][1] * a[0][2] + a[1][1] * a[1][2] + a[1][2] * a[2][2];
    b[2][2] = a[0][2] * a[0][2] + a[1][2] * a[1][2] + a[2][2] * a[2][2];
}

inline void nvFastDXT::UnpackRGB565Color(unsigned short c, __GLcolor *color)
{
    color->r = (unsigned char)((c >> 11) & 0x1f) / 31.0f;
    color->g = (unsigned char)((c >> 5) & 0x3f) / 63.0f;
    color->b = (unsigned char)(c & 0x1f) / 31.0f;
    color->a = 1.0f;
}

#undef CLAMP01

#endif
