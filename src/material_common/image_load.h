/* Shared image loader limits, conversion state and Targa record. */

#ifndef CONVERTER_IMAGE_LOAD_H
#define CONVERTER_IMAGE_LOAD_H

#define MAX_LOADED_IMAGES		64
#define MAX_CACHED_IMAGES		64
#define MAX_KNOWN_FILES			1024
#define MAX_JPEG_SIZE			0x8000
#define MAX_DDS_SIZE			0x8000
#define MAX_IWI_NAME			42			// file name length limit of the .iwi written for an image
#define IMAGE_CUBEMAP_HIGH_MIP_SIZE	64

#define IMAGE_CACHE_VERSION		9
#define IMAGE_INPUT_VERSION		6

struct CachedImage
{
	GfxImage image;
	GfxImage *loaded;
	bool isValidated;
};

struct ImageLoadGlobals
{
	ImageLoadGlobals() { anyChanged = false; loadedImageCount = 0; cachedImageCount = 0; knownFileCount = 0; cubeMapDirsInitialized = false; }

	ImageInput imageInput;
	bool anyChanged;
	int loadedImageCount;
	GfxImage *loadedImages[MAX_LOADED_IMAGES];
	int cachedImageCount;
	CachedImage cachedImages[MAX_CACHED_IMAGES];
	int knownFileCount;
	char knownFiles[MAX_KNOWN_FILES][MAX_PATH];
	bool knownFileChanged[MAX_KNOWN_FILES];
	/* Legacy cubemap direction table retained in ImageLoadGlobals after
	   cubemap filtering moved to r_cubemap_utils.cpp. */
	float cubeMapDirs[6][IMAGE_CUBEMAP_HIGH_MIP_SIZE][IMAGE_CUBEMAP_HIGH_MIP_SIZE][3];
	bool cubeMapDirsInitialized;
	char sourcePath[MAX_PATH];
};

typedef struct _TargaHeader
{
	unsigned char	id_length, colormap_type, image_type;
	unsigned short	colormap_index, colormap_length;
	unsigned char	colormap_size;
	unsigned short	x_origin, width, height;
	unsigned char	pixel_size, attributes;
} TargaHeader;

#endif
