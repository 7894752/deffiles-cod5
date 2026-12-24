/* nvDXTCompression.h: the library's internal compressor class and the palette code book (reconstruction) */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency source
 * reconstruction.  The class names, member function names and signatures come from the 7.83 library objects' symbols
 * (palette.obj, wu.obj, fp.obj, pal_*.obj); the June build differs where noted.  Data member names are not in any public
 * file and are descriptive guesses; their offsets are measured from the code.  Members are added as their objects are
 * reconstructed.
 */

#ifndef NVDXTCOMPRESSION_H
#define NVDXTCOMPRESSION_H

#include <dds/tPixel.h>
#include <dds/ddsTypes.h>
#include "nvSharpen.h"

#define MAX_PIXEL_PER_BLOCK 36
#define MAX_ALPHA_LEVELS 8

/* one colour block of the DXT coder: filled by dxt_interface.obj, coded by dxt_compress.obj (best fit) or fastDXTC.obj
   (fast fit).  The member names are not in any public file (descriptive guesses); offsets measured from the code. */
class RGBBlock
{
public:
    RGBBlock()
    {
        bTransparent = false;
        quality = kQualityHighest;
        for (int i = 0; i < MAX_PIXEL_PER_BLOCK; i++)
            index[i] = -1;
        blockSize = 16.0;
    }

    TextureFormats format;                      /* +0x000 */
    bool bTransparent;                          /* +0x004: a pixel below the alpha reference (index -1) */
    int n;                                      /* +0x008: pixels in the block */
    double colors[MAX_PIXEL_PER_BLOCK][3];      /* +0x010: rgb, 0..1 */
    double mult[MAX_PIXEL_PER_BLOCK];           /* +0x370: not read or written by the 7.83 code */
    double blockSize;                           /* +0x490 */
    double weight[3];                           /* +0x498: channel weights */
    bool bForceFourColors;                      /* +0x4B0: no 3-colour (transparent) DXT1 mode */
    QualitySetting quality;                     /* +0x4B4 */
    int nColors;                                /* +0x4B8: 3 or 4 */
    int endPoint[2][3];                         /* +0x4BC: 5:6:5 end points */
    int index[MAX_PIXEL_PER_BLOCK];             /* +0x4D4 */
};

/* one alpha (DXT5) block of the coder (names guessed as above) */
class AlphaBlock
{
public:
    AlphaBlock()
    {
        quality = kQualityHighest;
    }

    int n;                                      /* +0x000: pixels in the block */
    float alpha[MAX_PIXEL_PER_BLOCK];           /* +0x004: 0..1 */
    int enforceZero;                            /* +0x094: keep alpha 0 exact */
    int enforceOne;                             /* +0x098: keep alpha 1 exact */
    int level;                                  /* +0x09C: 6 or 8 interpolated levels */
    int endPoint[2];                            /* +0x0A0 */
    int index[MAX_PIXEL_PER_BLOCK];             /* +0x0A8 */
    QualitySetting quality;                     /* +0x138 */
};

/* palette / vector-quantiser code book (inline ctor as in the 7.83 palette.obj and fp.obj; no user destructor: the
   ??1nvCodeData COMDATs of both 7.83 debug objects only destroy the codes vector) */
class nvCodeData
{
public:
    nvCodeData()
    {
        codes.clear();
        type = 0;
        vectorWidth = 0;
        vectorHeight = 0;
        nComponents = 0;
        nCodes = 0;
    }

    int type;                   /* +0x00 */
    int vectorWidth;            /* +0x04: pixels per code vector, x */
    int vectorHeight;           /* +0x08 */
    int nComponents;            /* +0x0C: 3 = rgb, 4 = rgba */
    int nCodes;                 /* +0x10: palette size */
    nvVector<int> codes;        /* +0x14: nCodes * nComponents values */
};

#include "nvNormalMapInterface.h"
#include <dds/ConvertColor.h>

class nvVQData;
class nvCodeBook;
struct CompressionOptions;
struct DDS_HEADER;
class imgdes;
enum _D3DFORMAT;
struct tagPALETTEENTRY;

struct nvDXTBase1 {};

class nvDXTCompression : public nvNormalMapInterface, public nvDXTBase1, public nvColorConvert
{
public:
    /* inline in the 7.83 header (COMDATs of dxtlib.obj; bodies from its /Od twin) */
    void Initialize(CompressionOptions *_options)
    {
        options = _options;
    }
    nvDXTCompression()
    {
        bRescaling = false;
        bHasAlpha = false;
        bAlphaBorder = false;
        bTransparent = false;
        options = 0;
    }
    /* palette conversion (wu.obj, palette.obj).  June 2005: the palette size is a parameter (the options carry no
       paletteSize yet; 7.83 reads options->paletteSize instead) */
    unsigned char *ConvertToIndexed(RGBAImage &srcImage, nvCodeData &codeData, int alphaBits, int colorBits, bool bDither,
                                    bool bAlpha, int paletteSize);
    unsigned char *ConvertToIndexed32F(fpImage &srcImage, nvCodeData &codeData, int alphaBits, int colorBits, bool bDither,
                                       bool bAlpha, int paletteSize);
    unsigned char *ConvertToIndexedWithAlpha(RGBAImage &srcImage, nvCodeData &codeData, bool bDither, int paletteSize);
    unsigned char *ConvertToIndexedMIP(RGBAImage &image, nvCodeData &cmp_data, int alpha_bits, int dither_bits,
                                       bool dither, bool includeAlpha, int paletteSize);
    unsigned char *ConvertToIndexedMIP32F(fpImage &image, nvCodeData &cmp_data, int alpha_bits, int dither_bits,
                                          bool dither, bool ignoreAlpha, int paletteSize);

    /* palette vector quantiser (pal_Vqinit.obj, pal_Vq.obj, pal_Vqexp.obj) */
    nvCodeBook vq_rd_codes(nvCodeData *code);
    int vq(nvCodeData *code, unsigned char *image, nvVQData *data, long cols, long rows);
    int vqcmap(nvCodeData *cmap, nvCodeData *in, nvCodeData *out);
    int vqexp(nvCodeData *code, nvVQData *data, unsigned char *out);
    void vqinit(unsigned char *image, nvCodeData *codeData, long rows, long cols, long depth, long blockWidth,
                long blockHeight, long codebookLength);

    /* DXT block coder (dxt_compress.obj): the colour line fit and end point quantiser */
    void getAxis(int n, double (*q)[3], double * const axis);
    void getDiameter(int n, double (*q)[3], double * const axis);
    void sortProjection(int n, double (*q)[3], double * const axis, int * const index, int reverse);
    int sameOrder(int n, int * const order1, int * const order2);
    double search43Mult(int *levLim, int n, double (*q)[3], double *w, int * const order, double (* const ep)[3],
                        double * const sum);
    double searchClipped43Mult(int *levLim, int n, double (*q)[3], double *pMult, int * const idx,
                               double (* const range)[3], double (* const endPointOut)[3], double * const axis);
    double roundMult(int nColors, int n, double (*q)[3], double *w, double * const weight, double (* const ep)[3],
                     int (* const epInt)[3], int * const index, double limit);
    double mapAndRoundMult(int *nColors, int levelLimit, int n, double (*q)[3], double *w, double * const weight,
                           double (* const ep)[3], int (* const epInt)[3], int * const index, double limit);
    double allSame(RGBBlock *block, int *nColors, int n, double (*q)[3], int (* const endPointOut)[3], int * const index);
    void CodeRGBBlockQuick(RGBBlock *block, int nLevel);
    void CodeAlphaBlockQuick(AlphaBlock *block);
    double rmsError(RGBBlock *block);
    void CodeRGBBlock(RGBBlock *block, int inLevel);
    double quantizeAlpha(int level, int n, double * const alpha, int * const endPointOut, int * const index);
    void CodeRGBBlock(RGBBlock *block);
    void CodeAlphaBlock(AlphaBlock *b);

    /* DXT encoder interface (dxt_interface.obj) and .dds writer (Compdcmp.obj, fp.obj), as called by fp.obj */
    unsigned int getNrOfShifts(unsigned int dwMask)
    {
        unsigned int n = 0;

        assert(dwMask);
        while ((dwMask & 1) == 0)
        {
            dwMask >>= 1;
            n++;
        }
        return n;
    }
    void DXTCsetAlphaReference(int alphaRef);
    void GetTexel(unsigned long *ptr, int width, int height, int x, int y, int &err, unsigned long &texel);
    unsigned int DXTCgetDecodeSize(DDS_HEADER *lpDesc);
    void GetTexel(fpImage *ptr, int width, int height, int x, int y, int &err, fpPixel &texel);
    void AddTexel(fpImage &buf, int y, int x, fpPixel &texel, int &err);
    unsigned long DXTCgetEncodeSize(unsigned long dwWidth, unsigned long dwHeight, TextureFormats dwEncodeType);
    unsigned int DXTCgetEncodeSize(DDS_HEADER *lpDesc, TextureFormats dwEncodeType);
    void DXTCencode32F(DDS_HEADER *lpSrc, DDS_HEADER *lpDest, unsigned char *lpDestBufIn, TextureFormats dwEncodeType,
                       int buffer_size);

    /* channel weights and .dds header writers (Compdcmp.obj) */
    void DXTSetWeight(float x, float y, float z);
    void DXTSetWeight();
    void writeDXTCbegin(int width, int height, int depth, unsigned long linear_size, TextureFormats fmt,
                        long (*fileWriteRoutine)(size_t count, void *buffer, void *userData));
    void writeDXTCimage(void *pMem, size_t dwSize, long (*fileWriteRoutine)(size_t count, void *buffer, void *userData));
    void writeRGBbegin(int width, int height, int depth, unsigned long linear_size, unsigned long Format,
                       unsigned long D3DFormat, long (*fileWriteRoutine)(size_t count, void *buffer, void *userData));
    void writeRGBimage(void *pMem, size_t dwSize, long (*fileWriteRoutine)(size_t count, void *buffer, void *userData));

    /* floating point image members (fp.obj) */
    void readFPImage(nvMatrix<fpPixel> &dstImage, nvMatrix<fpPixel> &srcImage, unsigned long offset);
    unsigned char *EncodeDXT1(nvMatrix<fpPixel> &imIn, unsigned long &dwSize);
    unsigned char *EncodeDXT1a(nvMatrix<fpPixel> &imIn, unsigned long &dwSize);
    unsigned char *EncodeDXT3(nvMatrix<fpPixel> &imIn, unsigned long &dwSize);
    unsigned char *EncodeDXT5(nvMatrix<fpPixel> &imIn, unsigned long &dwSize);
    void ScaleAndBias(nvMatrix<fpPixel> &srcImage);
    void ClampToFormat(nvMatrix<fpPixel> &srcImage);
    void CombineFaces( RGBAImage *imIn0, RGBAImage *imIn1, RGBAImage *imOut );
    void readRGBAImage( RGBAImage &dstImage, RGBAImage &srcImage, unsigned long offset );
    void ScaleImage( RGBAImage &imIn );
    void CombineFaces32F(nvMatrix<fpPixel> &imIn0, nvMatrix<fpPixel> &imIn1, nvMatrix<fpPixel> &imOut);
    void ditherImage(nvMatrix<fpPixel> &srcImage);
    void ScaleImage32F(fpImage &imIn);
    void WriteFPFormat(void *&pI, unsigned long textureFormat, fpImage &imIn, int miplevel,
                       unsigned long &size, unsigned char autoGeneratePalette, rgba_t *color_palette,
                       int paletteSize, nvCodeData &codeData,
                       long (*mipMapRoutine)(void *, int, unsigned long, int, int, void *),
                       long (*fileWriteRoutine)(size_t, void *, void *));
    void ProcessAndWriteImage32F(fpImage &imIn, unsigned long textureFormat,
                                 long (*mipMapRoutine)(void *, int, unsigned long, int, int, void *),
                                 long (*fileWriteRoutine)(size_t, void *, void *), bool bIsCompressed,
                                 unsigned long size, int miplevel, float alpha, float beta, float accum_alpha);
    long writeFileVolume32F(fpImage &imIn, long (*mipMapRoutine)(void *, int, unsigned long, int, int, void *),
                            long (*fileWriteRoutine)(size_t, void *, void *));
    long writeFile32F(fpImage &imIn, long (*mipMapRoutine)(void *, int, unsigned long, int, int, void *),
                      long (*fileWriteRoutine)(size_t, void *, void *));

    // The June 2005 revision passes the palette through the synchronous mip decode.
    void DXTCdecode(DDS_HEADER *, DDS_HEADER *, void *, int, _D3DFORMAT, int, tagPALETTEENTRY *);
    void DXTCdecode(DDS_HEADER *, fpImage &, _D3DFORMAT, int, tagPALETTEENTRY *);

    /* .dds reader (ReadDXT.obj / fpReadDXT.obj), as called by dxtlib.obj */
    unsigned int GetMipByteSize(unsigned int dwWidth, unsigned int dwHeight, TextureFormats dwEncodeType);
    void MYallocimage(imgdes *image, unsigned long w, unsigned long h, unsigned long planes, int depth);
    void decodeRGB(unsigned short *color, unsigned int *rgb);
    void decodeRGB(unsigned short *color, fpPixel *frgb);
    void decodeAlpha(unsigned char *alpha, fpPixel *frgb);
    void decodeAlpha(unsigned char *alpha, unsigned int *rgb);
    _D3DFORMAT readDXTC(imgdes &outputImage, long (*fileReadRoutine)(size_t count, void *buffer, void *userData),
                        int readMIPMapCount, void *userData);
    _D3DFORMAT readDXTC(nvMatrix<fpPixel> &outputImage,
                        long (*fileReadRoutine)(size_t count, void *buffer, void *userData), int readMIPMapCount,
                        void *userData);

    /* data members: offsets measured from the 7.83 code (names are guesses: no public header names them).
     * Empty bases nvNormalMapInterface (+0x00), nvDXTBase1 (+0x01), nvColorConvert (+0x02, EBO-overlapped with bTransparent). */
    bool bTransparent;              /* +0x02: decodeRGB saw a 3-colour (transparent) DXT1 block */
    bool bHasAlpha;                 /* +0x03: readDXTC */
    bool bAlphaBorder;              /* +0x04: readDXTC / DXTCdecode */
    bool bRescaling;                /* +0x05: set around the zoom calls of ScaleImage / ScaleImage32F / writeFile32F */
    nvSharpen sharpen;              /* +0x08: FilterImage32F receives this subobject */
    CompressionOptions *options;    /* +0x24 */
};

#endif
