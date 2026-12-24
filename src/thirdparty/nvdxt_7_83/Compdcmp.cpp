/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of Compdcmp.obj (channel weights, the .dds header writers, the profile reader).  Written from
 * the /Od twin of this object in the public 7.83 debug library (statement structure, CodeView local names); the June
 * build differs where noted (no kDXT5_NM / k3Dc formats, the June CompressionOptions layout).
 */

#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "PICA2PSErrorMap.h"
#include "NV_Common.h"
#include "nvDXTCompression.h"
#include "dds.h"
#include "nvProfile.h"
#include "pic.h"
#include "zoom.h"
#include "filt.h"

#include <dxtlib/dxtlib.h>
#include <ddraw.h>
#include <dds/nvdxt_options.h>


char *SliderMIPNames[] =
{
    "Blend_Mip_0",
    "Blend_Mip_1",
    "Blend_Mip_2",
    "Blend_Mip_3",
    "Blend_Mip_4",
    "Blend_Mip_5",
    "Blend_Mip_6",
    "Blend_Mip_7",
    "Blend_Mip_8",
    "Blend_Mip_9",
    "Blend_Mip_10",
    "Blend_Mip_11",
    "Blend_Mip_12",
    "Blend_Mip_13",
};

char *SliderSetNames[] =
{
    "Blend_Set_1",
    "Blend_Set_2",
    "Blend_Set_3",
    "Blend_Set_4",
    "Blend_Set_5",
    "Blend_Set_6",
    "Blend_Set_7",
    "Blend_Set_8",
    "Blend_Set_9",
    "Blend_Set_10",
};


inline int calcMaxMipmap(int w, int h)
{
    int n = 0;
    int count = 0;

    count = w > h ? w : h;
    while (count)
    {
        n++;
        count >>= 1;
    }
    return n;
}


void nvDXTCompression::DXTSetWeight(float x, float y, float z)
{
    if (x < 0)
        x = 0;
    if (x > 1)
        x = 1;
    if (y < 0)
        y = 0;
    if (y > 1)
        y = 1;
    if (z < 0)
        z = 0;
    if (z > 1)
        z = 1;

    options->weight[0] = x;
    options->weight[1] = y;
    options->weight[2] = z;
}


void nvDXTCompression::DXTSetWeight()
{
    switch (options->weightType)
    {
    case kGreyScaleWeighting:
        DXTSetWeight(1.0f, 1.0f, 1.0f);
        break;
    case kLuminanceWeighting:
        DXTSetWeight(0.3086f, 0.6094f, 0.0820f);
        break;
    case kTangentSpaceNormalMapWeighting:
        DXTSetWeight(0.4f, 0.4f, 0.2f);
        break;
    }
}


unsigned int nvDXTCompression::GetMipByteSize(unsigned int dwWidth, unsigned int dwHeight, TextureFormats dwEncodeType)
{
    DDS_HEADER descIn;
    memset(&descIn, 0, sizeof(descIn));
    descIn.dwSize = sizeof(descIn);
    descIn.dwWidth = dwWidth;
    descIn.dwHeight = dwHeight;
    descIn.dwFlags = DDSD_WIDTH | DDSD_HEIGHT;
    return DXTCgetEncodeSize(&descIn, dwEncodeType);
}


void nvDXTCompression::writeDXTCbegin(int width, int height, int depth, unsigned long linear_size, TextureFormats fmt,
                                      long (*fileWriteRoutine)(size_t count, void *buffer, void *userData))
{
    DDS_HEADER ddsd;
    unsigned long dwFileHeader;

    dwFileHeader = MAKEFOURCC('D', 'D', 'S', ' ');
    fileWriteRoutine(4, &dwFileHeader, options->user_data);

    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = DDS_HEADER_FLAGS_TEXTURE | DDS_HEADER_FLAGS_LINEARSIZE;
    if (options->mipMapGeneration != kNoMipMaps)
        ddsd.dwFlags |= DDS_HEADER_FLAGS_MIPMAP;

    ddsd.dwWidth = width;
    ddsd.dwHeight = height;
    ddsd.ddpfPixelFormat.dwRGBBitCount = 0;
    ddsd.dwLinearSize = linear_size;

    if (options->textureType == kTextureTypeCube)
        ddsd.ddsCaps.dwCaps2 |= DDS_CUBEMAP_ALLFACES;
    else if (options->textureType == kTextureTypeVolume)
    {
        ddsd.dwFlags |= DDS_HEADER_FLAGS_VOLUME;
        ddsd.ddsCaps.dwCaps2 |= DDS_FLAGS_VOLUME;
        ddsd.dwDepth = depth;
    }

    if (options->mipMapGeneration == kNoMipMaps)
        ddsd.dwMipMapCount = 0;
    else if (options->specifiedMipMaps)
    {
        ddsd.dwMipMapCount = options->specifiedMipMaps;

        int maxmipmaps = calcMaxMipmap(width, height);
        if ((int)ddsd.dwMipMapCount > maxmipmaps)
            ddsd.dwMipMapCount = maxmipmaps;
    }
    else
        ddsd.dwMipMapCount = calcMaxMipmap(width, height);

    ddsd.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
    if (fmt == kDXT3 || fmt == kDXT5)
        ddsd.ddpfPixelFormat.dwFourCC = (fmt == kDXT3) ? MAKEFOURCC('D', 'X', 'T', '3') : MAKEFOURCC('D', 'X', 'T', '5');
    else
        ddsd.ddpfPixelFormat.dwFourCC = MAKEFOURCC('D', 'X', 'T', '1');
    ddsd.ddpfPixelFormat.dwFlags = DDS_FOURCC;

    if (options->mipMapGeneration == kNoMipMaps)
        ddsd.ddsCaps.dwCaps = DDS_SURFACE_FLAGS_TEXTURE;
    else
        ddsd.ddsCaps.dwCaps = DDS_SURFACE_FLAGS_TEXTURE | DDS_SURFACE_FLAGS_MIPMAP;
    if (options->textureType == kTextureTypeCube)
        ddsd.ddsCaps.dwCaps |= DDS_SURFACE_FLAGS_CUBEMAP;

    ddsd.ddsCaps.dwCaps3 = 0;
    ddsd.ddsCaps.dwCaps4 = 0;
    ddsd.dwTextureStage = 0;
    fileWriteRoutine(sizeof(ddsd), &ddsd, options->user_data);
}


void nvDXTCompression::writeDXTCimage(void *pMem, size_t dwSize, long (*fileWriteRoutine)(size_t count, void *buffer, void *userData))
{
    fileWriteRoutine(dwSize, pMem, options->user_data);
}


/* Dead-code reconstruction: not called by the converters; present in the public library object. */
class Globals
{
public:
    unsigned char pad[0x1b44];
    void (*mip_filter_callback)(int, int, void *);
};

void set_mip_filter_callback(Globals *g, void (*cb)(int, int, void *))
{
    g->mip_filter_callback = cb;
}


void nvDXTCompression::MYallocimage(imgdes *image, unsigned long w, unsigned long h, unsigned long planes, int depth)
{
    unsigned int size = w * h * planes * depth / 8;
    image->imageData = new unsigned char[size];
    memset(image->imageData, 0, size);
    image->bytepitch = w * planes * depth / 8;
    image->width = w;
    image->height = h;
    image->bits_per_component = depth;
    image->planes = planes;
}


void nvDXTCompression::writeRGBbegin(int width, int height, int depth, unsigned long linear_size, unsigned long Format,
                                     unsigned long D3DFormat,
                                     long (*fileWriteRoutine)(size_t count, void *buffer, void *userData))
{
    DDS_HEADER ddsd;
    unsigned long dwFileHeader;

    dwFileHeader = MAKEFOURCC('D', 'D', 'S', ' ');
    fileWriteRoutine(4, &dwFileHeader, options->user_data);

    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = DDS_HEADER_FLAGS_TEXTURE | DDS_HEADER_FLAGS_LINEARSIZE;
    if (options->mipMapGeneration != kNoMipMaps)
        ddsd.dwFlags |= DDS_HEADER_FLAGS_MIPMAP;

    ddsd.dwWidth = width;
    ddsd.dwHeight = height;
    ddsd.dwLinearSize = linear_size;

    if (options->textureType == kTextureTypeCube)
        ddsd.ddsCaps.dwCaps2 |= DDS_CUBEMAP_ALLFACES;
    else if (options->textureType == kTextureTypeVolume)
    {
        ddsd.dwFlags |= DDS_HEADER_FLAGS_VOLUME;
        ddsd.ddsCaps.dwCaps2 |= DDS_FLAGS_VOLUME;
        ddsd.dwDepth = depth;
    }

    if (options->mipMapGeneration == kNoMipMaps)
        ddsd.dwMipMapCount = 0;
    else if (options->specifiedMipMaps > 0)
    {
        ddsd.dwMipMapCount = options->specifiedMipMaps;

        int maxmipmaps = calcMaxMipmap(width, height);
        if ((int)ddsd.dwMipMapCount > maxmipmaps)
            ddsd.dwMipMapCount = maxmipmaps;
    }
    else
        ddsd.dwMipMapCount = calcMaxMipmap(width, height);

    ddsd.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
    switch (Format)
    {
    case k4444:
        ddsd.ddpfPixelFormat = DDSPF_A4R4G4B4;
        break;
    case k1555:
        ddsd.ddpfPixelFormat = DDSPF_A1R5G5B5;
        break;
    case k565:
        ddsd.ddpfPixelFormat = DDSPF_R5G6B5;
        break;
    case kQ8W8V8U8:
        ddsd.ddpfPixelFormat = DDSPF_Q8W8V8U8;
        break;
    case k8888:
        ddsd.ddpfPixelFormat = DDSPF_A8R8G8B8;
        break;
    case k888:
        ddsd.ddpfPixelFormat = DDSPF_R8G8B8;
        break;
    case k555:
        ddsd.ddpfPixelFormat = DDSPF_R5G5B5;
        break;
    case kV8U8:
        ddsd.ddpfPixelFormat = DDSPF_V8U8;
        break;
    case kCxV8U8:
        ddsd.ddpfPixelFormat = DDSPF_CxV8U8;
        break;
    case k8c:
    case k8a:
        ddsd.ddpfPixelFormat = DDSPF_P8;
        break;
    case k4c:
    case k4a:
        ddsd.ddpfPixelFormat = DDSPF_P4;
        break;
    case kA8:
        ddsd.ddpfPixelFormat = DDSPF_A8;
        break;
    case kA8L8:
        ddsd.ddpfPixelFormat = DDSPF_A8L8;
        break;
    case kL8:
        ddsd.ddpfPixelFormat = DDSPF_L8;
        break;
    case kR32F:
        ddsd.ddpfPixelFormat = DDSPF_R32F;
        break;
    case kR16F:
        ddsd.ddpfPixelFormat = DDSPF_R16F;
        break;
    case kA32B32G32R32F:
        ddsd.ddpfPixelFormat = DDSPF_A32B32G32R32F;
        break;
    case kA16B16G16R16F:
        ddsd.ddpfPixelFormat = DDSPF_A16B16G16R16F;
        break;
    }

    if (options->mipMapGeneration == kNoMipMaps)
        ddsd.ddsCaps.dwCaps = DDS_SURFACE_FLAGS_TEXTURE;
    else
        ddsd.ddsCaps.dwCaps = DDS_SURFACE_FLAGS_TEXTURE | DDS_SURFACE_FLAGS_MIPMAP;
    if (options->textureType == kTextureTypeCube)
        ddsd.ddsCaps.dwCaps |= DDS_SURFACE_FLAGS_CUBEMAP;

    ddsd.ddsCaps.dwCaps3 = 0;
    ddsd.ddsCaps.dwCaps4 = 0;
    ddsd.dwTextureStage = 0;
    fileWriteRoutine(sizeof(ddsd), &ddsd, options->user_data);
}


void nvDXTCompression::writeRGBimage(void *pMem, size_t dwSize,
                                     long (*fileWriteRoutine)(size_t count, void *buffer, void *userData))
{
    fileWriteRoutine(dwSize, pMem, options->user_data);
}




HRESULT nvProfile::ReadParametersFromProfile(CompressionOptions &options, char *filename)
{
    int j;
    FILE *fp;
    int i;
    char line[1000];
    char command[1000];

    fp = fopen(filename, "r");
    if (fp == 0)
        return -1;

    SetDefaultParameterValues(options);
    while (fgets(line, 1000, fp))
    {
        char *data;

        if (line[0] == '#')
            continue;

        strcpy(command, line);
        data = strchr(command, ' ');
        if (data == 0)
            continue;
        *data = 0;

        data = strchr(line, ' ');
        while (*data == ' ')
        {
            if (*data == 0)
                break;
            data++;
        }

        if (strcmp(command, "g_custom_filter_dev") == 0)
            options.custom_filter_data.div = atof(data);
        if (strcmp(command, "g_custom_filter_bias") == 0)
            options.custom_filter_data.bias = atof(data);
        if (strcmp(command, "g_unsharp_radius") == 0)
            options.unsharp_data.radius = atof(data);
        if (strcmp(command, "g_unsharp_amount") == 0)
            options.unsharp_data.amount = atof(data);
        if (strcmp(command, "g_unsharp_threshold") == 0)
            options.unsharp_data.threshold = atof(data);
        if (strcmp(command, "g_xsharp_strength") == 0)
            options.xsharp_data.strength = atof(data);
        if (strcmp(command, "g_xsharp_threshold") == 0)
            options.xsharp_data.threshold = atof(data);
        if (strcmp(command, "g_quality") == 0)
            options.quality = (QualitySetting)atoi(data);
        if (strcmp(command, "g_b_error_diffusion") == 0)
            options.bErrorDiffusion = atoi(data);
        if (strcmp(command, "g_user_specified_fading_amounts") == 0)
            options.bUserSpecifiedFadingAmounts = atoi(data);
        if (strcmp(command, "g_texture_format") == 0)
            options.textureFormat = (TextureFormats)atoi(data);
        if (strcmp(command, "g_weighttype") == 0)
            options.weightType = (CompressionWeighting)atoi(data);
        if (strcmp(command, "g_texturemap_type") == 0)
            options.textureType = (TextureTypes)atoi(data);
        if (strcmp(command, "g_mip_map_type") == 0)
            options.mipMapGeneration = (MipMapGeneration)atoi(data);
        if (strcmp(command, "g_specified_mip_maps") == 0)
            options.specifiedMipMaps = atoi(data);
        if (strcmp(command, "g_b_binary_alpha") == 0)
            options.bBinaryAlpha = atoi(data);
        if (strcmp(command, "g_b_alpha_border") == 0)
            options.bAlphaBorder = atoi(data);
        if (strcmp(command, "g_b_border") == 0)
            options.bBorder = atoi(data);
        if (strcmp(command, "g_border_color") == 0)
            options.borderColor.u = atoi(data);
        if (strcmp(command, "g_mip_filter_type") == 0)
            options.mipFilterType = (MipFilterTypes)atoi(data);
        if (strcmp(command, "g_b_fade_color") == 0)
            options.bFadeColor = atoi(data);
        if (strcmp(command, "g_b_fade_alpha") == 0)
            options.bFadeAlpha = atoi(data);
        if (strcmp(command, "g_fade_to_color") == 0)
            options.fadeToColor.u = atoi(data);
        if (strcmp(command, "g_fade_to_delay") == 0)
            options.fadeToDelay = atoi(data);
        if (strcmp(command, "g_fade_amount") == 0)
            options.fadeAmount = atoi(data);
        if (strcmp(command, "g_binary_alpha_threshold") == 0)
            options.alphaThreshold = atoi(data);
        if (strcmp(command, "g_b_dither_color") == 0)
            options.bDitherColor = atoi(data);
        if (strcmp(command, "g_b_dither_mip0") == 0)
            options.bDitherMip0 = atoi(data);
        if (strcmp(command, "g_sharpen_method") == 0)
            options.sharpenFilterType = (SharpenFilterTypes)atoi(data);
        if (strcmp(command, "g_filter_gamma") == 0)
            options.filterGamma = atof(data);
        if (strcmp(command, "g_enable_filter_gamma") == 0)
            options.bEnableFilterGamma = atoi(data);
        if (strcmp(command, "g_filter_width") == 0)
            options.filterWidth = atof(data);
        if (strcmp(command, "g_override_filter_width") == 0)
            options.bOverrideFilterWidth = atoi(data);
        if (strcmp(command, "g_filter_blur") == 0)
            options.filterBlur = atof(data);
        if (strcmp(command, "g_normal_map_conversion") == 0)
            options.normalMap.bEnableNormalMapConversion = atoi(data);
        if (strcmp(command, "g_normalmap_cnv") == 0)
            options.normalMap.heightConversionMethod = (HeightConversionMethods)atoi(data);
        if (strcmp(command, "g_normalmap_filter") == 0)
            options.normalMap.filterKernel = (NormalMapFilters)atoi(data);
        if (strcmp(command, "g_normalmap_alpha") == 0)
            options.normalMap.alphaResult = (AlphaResult)atoi(data);
        if (strcmp(command, "g_normalmap_bwrap") == 0)
            options.normalMap.bWrap = atoi(data);
        if (strcmp(command, "g_normalmap_binvertx") == 0)
            options.normalMap.bInvertX = atoi(data);
        if (strcmp(command, "g_normalmap_binverty") == 0)
            options.normalMap.bInvertY = atoi(data);
        if (strcmp(command, "g_normalmap_bAddHeightMap") == 0)
            options.normalMap.bAddHeightMap = atoi(data);
        if (strcmp(command, "g_normalmap_bNormalMapSwapRGB") == 0)
            options.normalMap.bNormalMapSwapRGB = atoi(data);
        if (strcmp(command, "g_normalmap_scale") == 0)
            options.normalMap.scale = atof(data);
        if (strcmp(command, "g_normalmap_minz") == 0)
            options.normalMap.minz = atoi(data);

        if (strcmp(command, "g_busebackgroundimage") == 0)
            bUseBackgroundImage = atoi(data);
        if (strcmp(command, "g_backgroundfilename") == 0)
            strcpy(backgroundFileName, data);
        if (strcmp(command, "g_blightenable") == 0)
            bLightEnable = atoi(data);
        if (strcmp(command, "g_bshowdifferences") == 0)
            bShowDifferences = atoi(data);
        if (strcmp(command, "g_bshowfiltering") == 0)
            bShowFiltering = atoi(data);
        if (strcmp(command, "g_bshowmipmapping") == 0)
            bShowMipMapping = atoi(data);
        if (strcmp(command, "g_bshowanisotropic") == 0)
            bShowAnisotropic = atoi(data);
        if (strcmp(command, "g_clearcolor") == 0)
            clearColor.u = atoi(data);
        if (strcmp(command, "g_bviewdxt1") == 0)
            bViewDXT1 = atoi(data);
        if (strcmp(command, "g_bviewdxt2") == 0)
            bViewDXT2 = atoi(data);
        if (strcmp(command, "g_bviewdxt3") == 0)
            bViewDXT3 = atoi(data);
        if (strcmp(command, "g_bviewdxt5") == 0)
            bViewDXT5 = atoi(data);
        if (strcmp(command, "g_bviewa4r4g4b4") == 0)
            bViewA4R4G4B4 = atoi(data);
        if (strcmp(command, "g_bviewa1r5g5b5") == 0)
            bViewA1R5G5B5 = atoi(data);
        if (strcmp(command, "g_bviewr5g6b5") == 0)
            bViewR5G6B5 = atoi(data);
        if (strcmp(command, "g_bviewa8r8g8b8") == 0)
            bViewA8R8G8B8 = atoi(data);
        if (strcmp(command, "g_balphablending") == 0)
            bAlphaBlending = atoi(data);
        if (strcmp(command, "g_buserspecifiedfadingamounts") == 0)
            options.bUserSpecifiedFadingAmounts = atoi(data);
        if (strcmp(command, "g_user_fading_set") == 0)
            options.userFadingSet = atoi(data);
        if (strcmp(command, "g_bpreviewdisablemipmaps") == 0)
            bPreviewDisableMipMaps = atoi(data);
        if (strcmp(command, "g_read_depth") == 0)
            readDepth = atoi(data);
        if (strcmp(command, "g_load_mip_maps") == 0)
            bLoadMipMaps = atoi(data);

        for (i = 0; i < MAX_MIP_MAPS; i++)
        {
            char buff[1000];

            sprintf(buff, "%s_%s", SliderSetNames[options.userFadingSet], SliderMIPNames[i]);
            if (strcmp(command, buff) == 0)
                options.userFadingAmounts[i] = atof(data);
        }

        for (i = 0; i < 5; i++)
        {
            for (j = 0; j < 5; j++)
            {
                char buff[1000];

                sprintf(buff, "CustomFilter_%1d%1d", i, j);
                if (strcmp(command, buff) == 0)
                    options.custom_filter_data.filter[i][j] = atof(data);
            }
        }

        for (i = 0; i < MAX_MIP_MAPS; i++)
        {
            char buff[1000];

            sprintf(buff, "SharpeningPassMIP_%d", i);
            if (strcmp(command, buff) == 0)
                options.sharpening_passes_per_mip_level[i] = atoi(data);
        }
    }

    fclose(fp);
    strcpy(profileFileName, filename);
    return 0;
}


void nvDXTCompression::CombineFaces( RGBAImage *imIn0, RGBAImage *imIn1, RGBAImage *imOut )
{
    rgba_t *src0 = imIn0->pixels();
    rgba_t *src1 = imIn1->pixels();
    rgba_t *dst = imOut->pixels();
    for (unsigned int i = 0; i < imIn0->width() * imIn0->height(); i++)
    {
        dst->r = (src0->r + src1->r) / 2U;
        dst->g = (src0->g + src1->g) / 2U;
        dst->b = (src0->b + src1->b) / 2U;
        dst->a = (src0->a + src1->a) / 2U;
        dst++;
        src0++;
        src1++;
    }
}

void nvDXTCompression::readRGBAImage( RGBAImage &dstImage, RGBAImage &srcImage, unsigned long offset )
{
    offset *= 4;
    unsigned char *row = (unsigned char *)srcImage.pixels() + offset;
    unsigned int idx = 0;

    for (unsigned int y = 0; y < dstImage.height(); y++)
    {
        unsigned char *p = row;
        for (unsigned int x = 0; x < dstImage.width(); x++)
        {
            dstImage[idx].r = *p++;
            dstImage[idx].g = *p++;
            dstImage[idx].b = *p++;
            dstImage[idx].a = *p++;

            if (options->bAlphaBorder)
            {
                if (x == 0 || y == 0 || x == dstImage.width() - 1 || y == dstImage.height() - 1)
                    dstImage[idx].a = 0;
            }
            if (options->bBorder)
            {
                if (x == 0 || y == 0 || x == dstImage.width() - 1 || y == dstImage.height() - 1)
                {
                    dstImage[idx].r = options->borderColor.r;
                    dstImage[idx].g = options->borderColor.g;
                    dstImage[idx].b = options->borderColor.b;
                }
            }
            if (options->bBinaryAlpha)
            {
                if (dstImage[idx].a <= options->alphaThreshold)
                    dstImage[idx].a = 0;
                else
                    dstImage[idx].a = 255;
            }
            idx++;
        }
        row += srcImage.width() * 4;
    }
}

void nvDXTCompression::ScaleImage( RGBAImage &imIn )
{
    Window_box a, b;
    Mapping m;
    int xyflag, yxflag, mono, nocoerce, nchan, square, intscale, keepzeros;
    CRaw apic, bpic;
    bool bUseMapping = false;
    Zoom zoom;
    Filt *xfilt, *yfilt, xf, yf;

    zoom.premultiplied = options->bAlphaModulate;
    int mwidth = NextMip( imIn.width() );
    int mheight = NextMip( imIn.height() );
    bRescaling = true;
    a.x0 = b.x0 = PIC_UNDEFINED;
    a.x1 = b.x1 = PIC_UNDEFINED;
    m.sx = 0.;
    square = 0;
    intscale = 0;
    mono = 0;
    xyflag = 0;
    yxflag = 0;
    nocoerce = 0;
    keepzeros = 0;
    bpic.set_nchan( 4 );
    xfilt = filt_find( options->mipFilterType );
    yfilt = filt_find( options->mipFilterType );
    xf = *xfilt; xfilt = &xf;
    yf = *yfilt; yfilt = &yf;
    if ( options->bOverrideFilterWidth )
    {
        if ( options->filterWidth >= 0 )
        {
            xfilt->supp = options->filterWidth;
            yfilt->supp = options->filterWidth;
        }
        if ( options->filterBlur >= 0 )
        {
            xfilt->blur = options->filterBlur;
            yfilt->blur = options->filterBlur;
        }
    }
    unsigned char *srcData = (unsigned char *)imIn.pixels();
    apic.SetImageData( srcData, imIn.width(), imIn.height(), imIn.width() * 4, 4 );
    if ( xyflag ) zoom.zoom_xy = 1;
    if ( yxflag ) zoom.zoom_xy = 0;
    zoom.zoom_coerce = !nocoerce;
    zoom.zoom_trimzeros = !keepzeros;
    nchan = apic.get_nchan();
    if ( nchan == PIC_UNDEFINED )
    {
        nchan = mono ? 1 : 3;
        apic.set_nchan( nchan );
    }
    bpic.set_nchan( nchan );
    if ( a.x0 == PIC_UNDEFINED ) pic_get_window( &apic, (Window *)&a );
    if ( a.x1 == PIC_UNDEFINED ) zoom.window_box_set_max( &a );
    bRescaling = false;
    b.x0 = 0;
    b.y0 = 0;
    b.nx = mwidth;
    b.ny = mheight;
    zoom.window_box_set_max( &b );
    bpic.CreateImage( b.nx, b.ny, 4 );
    if ( !bUseMapping )
        zoom.zoom_opt( &apic, &a, &bpic, &b, xfilt, yfilt, square, intscale );
    else
        zoom.zoom_continuous( &apic, &a, &bpic, &b, &m, xfilt, yfilt );
    imIn.resize( b.nx, b.ny );
    rgba_t *dstData = (rgba_t *)bpic.data;
    for ( int i = 0; i < b.nx * b.ny; i++ )
        imIn[i] = dstData[i];
    bpic.FreeImage();
}
