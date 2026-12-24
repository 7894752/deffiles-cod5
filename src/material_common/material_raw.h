/* Raw material records stored in the serialized asset. */
#ifndef MATERIAL_RAW_H
#define MATERIAL_RAW_H

struct MaterialInfoRaw
{
	unsigned name;
	unsigned refImageName;
	unsigned char gameFlags;
	char sortKey;
	unsigned char textureAtlasRowCount;
	unsigned char textureAtlasColumnCount;
	float maxDeformMove;
	unsigned char cameraRegion;
	unsigned char usage;
	unsigned short stateFlags;
	int locale;
	short width;
	short height;
	float tessSize;
	int surfaceFlags;
	int contents;
};

struct MaterialRaw
{
	MaterialInfoRaw info;
	unsigned stateBits[2];
	unsigned short textureCount;
	unsigned short constantCount;
	unsigned techniqueSet;
	unsigned textureTable;
	unsigned constantTable;
};

struct MaterialTextureDef
{
	unsigned name;
	unsigned char samplerState;
	unsigned char semantic;
	unsigned data;
};

#endif
