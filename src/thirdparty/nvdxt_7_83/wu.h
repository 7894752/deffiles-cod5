/* wu.h: class nvWu - Xiaolin Wu's color quantizer as NVIDIA's C++ class */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency source reconstruction.  Base text: Xiaolin Wu,
 * "C Implementation of Wu's Color Quantizer (v. 2)" (Graphics Gems II), cq.c.
 * NVIDIA turned main()'s locals and the file globals into members (layout from the 7.83 object: cube at +0, tag +0x1C00,
 * lut_r/g/b +0x1C04, next +0x1F04, weight +0x1F08, k +0x1F0C, vv +0x1F10, temp +0x2710, m2 +0x2718, wt/mr/mg/mb from
 * +0x48A20, Ir/Ig/Ib +0xD5030, size +0xD503C, K +0xD5040, Qadd +0xD5044) and keeps the variance in doubles.
 */

#ifndef WU_HDR
#define WU_HDR

#include <dds/tPixel.h>

#define MAXCOLOR	256
#define	RED	0
#define	GREEN	1
#define BLUE	2

struct box {
    int r0;			 /* min value, exclusive */
    int r1;			 /* max value, inclusive */
    int g0;
    int g1;
    int b0;
    int b1;
    int vol;
};

class nvWu {
public:
    ~nvWu()
    {
        if (Qadd)
            delete [] Qadd;
        Qadd = 0;
    }

    void Hist3d(long *vwt, long *vmr, long *vmg, long *vmb, double *m2);
    void M3d(long *vwt, long *vmr, long *vmg, long *vmb, double *m2);
    long Vol(box *cube, int (&mmt)[33][33][33]);
    long Bottom(box *cube, unsigned char dir, int (&mmt)[33][33][33]);
    long Top(box *cube, unsigned char dir, int pos, int (&mmt)[33][33][33]);
    double Var(box *cube);
    double Maximize(box *cube, unsigned char dir, int first, int last, int *cut,
                    long whole_r, long whole_g, long whole_b, long whole_w);
    int Cut(box *set1, box *set2);
    void nvMark(box *cube, int label, unsigned char *tag);
    void MakePalette(RGBAImage &srcImage, bool bAlpha, int alphaBits, int colorBits, bool bDither, int nColors);

    box cube[MAXCOLOR];
    unsigned char *tag;
    unsigned char lut_r[MAXCOLOR], lut_g[MAXCOLOR], lut_b[MAXCOLOR];
    int next;
    long weight;
    int k;
    double vv[MAXCOLOR], temp;

    /* Histogram is in elements 1..HISTSIZE along each axis,
     * element 0 is for base or marginal value
     * NB: these must start out 0!
     */
    double m2[33][33][33];
    int wt[33][33][33], mr[33][33][33], mg[33][33][33], mb[33][33][33];
    unsigned char *Ir, *Ig, *Ib;
    int size;			/* image size */
    int K;			/* color look-up table size */
    unsigned short *Qadd;
};

void DiffuseError3(RGBAImage &image, long rBits, long gBits, long bBits);
void DiffuseError4(RGBAImage &image, long aBits, long rBits, long gBits, long bBits);

#endif
