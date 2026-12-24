/* nvProfile.h: the compression profile (.dpf) settings block of the nvDXT library (reconstruction) */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency source
 * reconstruction.  No public header declares nvProfile; the class name, the member function names and signatures come
 * from the 7.83 library symbols (dxtlib.obj ??0nvProfile / set_default_values, dxt_compress.obj SetDefaultParameterValues,
 * Compdcmp.obj ReadParametersFromProfile), sizeof 0x2820 from the nvDXTcompress32F frames.  The data member names are
 * guesses taken from the profile keywords that load them (g_busebackgroundimage -> bUseBackgroundImage, ...); offsets
 * are measured from the code.  The flags are nvBoolean bytes: ReadParametersFromProfile stores the atoi() result
 * unconverted.
 */

#ifndef NVPROFILE_H
#define NVPROFILE_H

#include <dds/nvdxt_options.h>

class nvProfile
{
public:
    nvProfile()
    {
        set_default_values();
    }

    void set_default_values()
    {
        bUseBackgroundImage = false;
        bPreviewDisableMipMaps = false;
        bLoadMipMaps = false;
        bShowDifferences = false;
        bShowFiltering = false;
        bShowMipMapping = false;
        bShowAnisotropic = false;
        clearColor.r = 0;
        clearColor.g = 0;
        clearColor.b = 0;
        bViewDXT1 = true;
        bViewDXT2 = true;
        bViewDXT3 = true;
        bViewDXT5 = true;
        bViewA4R4G4B4 = true;
        bViewA1R5G5B5 = true;
        bViewR5G6B5 = true;
        bViewA8R8G8B8 = true;
        bAlphaBlending = false;
        reserved1000 = 0;
        readDepth = 3000;
    }

    HRESULT ReadParametersFromProfile(CompressionOptions &options, char *filename);
    void SetDefaultParameterValues(CompressionOptions &options);

    char reserved0[4096];               /* +0x0000: read or written by no 7.83 function */
    int reserved1000;                   /* +0x1000: cleared by set_default_values, read by no 7.83 function */
    int readDepth;                      /* +0x1004: g_read_depth */
    nvBoolean bUseBackgroundImage;      /* +0x1008: g_busebackgroundimage */
    char backgroundFileName[4096];      /* +0x1009: g_backgroundfilename */
    char profileFileName[2048];         /* +0x2009: the file ReadParametersFromProfile read */
    nvBoolean bShowDifferences;         /* +0x2809: g_bshowdifferences */
    nvBoolean bShowFiltering;           /* +0x280A: g_bshowfiltering */
    nvBoolean bShowMipMapping;          /* +0x280B: g_bshowmipmapping */
    nvBoolean bShowAnisotropic;         /* +0x280C: g_bshowanisotropic */
    rgba_t clearColor;                  /* +0x2810: g_clearcolor */
    nvBoolean bLightEnable;             /* +0x2814: g_blightenable */
    nvBoolean bViewDXT1;                /* +0x2815: g_bviewdxt1 */
    nvBoolean bViewDXT2;                /* +0x2816 */
    nvBoolean bViewDXT3;                /* +0x2817 */
    nvBoolean bViewDXT5;                /* +0x2818 */
    nvBoolean bViewA4R4G4B4;            /* +0x2819 */
    nvBoolean bViewA1R5G5B5;            /* +0x281A */
    nvBoolean bViewR5G6B5;              /* +0x281B */
    nvBoolean bViewA8R8G8B8;            /* +0x281C */
    nvBoolean bAlphaBlending;           /* +0x281D: g_balphablending */
    nvBoolean bPreviewDisableMipMaps;   /* +0x281E: g_bpreviewdisablemipmaps */
    nvBoolean bLoadMipMaps;             /* +0x281F: g_load_mip_maps */
};

#endif
