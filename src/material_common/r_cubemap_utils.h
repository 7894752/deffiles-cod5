#ifndef MATERIAL_R_CUBEMAP_UTILS_H
#define MATERIAL_R_CUBEMAP_UTILS_H

void R_OrientCubemapFaces( unsigned int *pixels[6], int size );
void Image_InitCubeMapDirs();
void Image_GenerateCubeMip( unsigned char *outPixels, int size, unsigned char *sourcePixels[6][15], int sourceSize, int face );
void Image_StitchCubeMapMipmap( unsigned char *pixels[6][15], int mipLevel, int size );

#endif
