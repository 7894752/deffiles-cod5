/* Distributed under the terms in COPYING (GPL version 3 or later, with id Software's additional terms). */

#ifndef CONVERTER_SKELMODEL_TYPES_H
#define CONVERTER_SKELMODEL_TYPES_H

#include "../xconverter/model_limits.h"

typedef float vec3_t[3];

struct Blend {
	int bone;
	float weight;
};

// Index group produced by the triangle strip and triangle list generators.
typedef struct triangleIndexGroup_s {
	unsigned int numIndices;
	unsigned short *indices;
} triangleIndexGroup_t;

// Vertex of the source model.
struct ModelVert {
	int numbones;
	Blend blend[MAX_VERT_BLENDS];
	vec3_t pos;
	float minEdgeLength;
	float maxEdgeLength;
	bool merged;
};

// Bone pose as read from the BONE block.
struct BoneFrame {
	vec3_t            offset;
	vec3_t            scale;
	vec3_t            axis[3];
	int               set;
};

typedef BoneFrame BonePose;

struct Frame {
	int               number;
	BoneFrame         *bones;
};

typedef Frame BonePoses;

struct Bone {
	int               fileIndex;                           // index of this bone in the export file
	int               writeOffset;
	int               parent;
	int               reserved;
	char              name[MODEL_NAME_LEN];
	bool              used;                                // referenced by a part
	bool              set;
	int               classification;
	int               stabilizer;                          // created for a bone stabilizer
	vec3_t            mins;
	vec3_t            maxs;
};

typedef Bone ModelBone;

struct SurfTri {
    int index[3];
    int originalIndex;
    int boneIndex;
};

struct FaceCorner {
	int index; // vertex index
	vec3_t normal;
	float color[4];
	float st[2];
	FaceCorner *prev; // ring of corners sharing a vertex
	FaceCorner *next;
};

struct ModelFace {
	int object;
	int material;
	int unused;
	FaceCorner corners[3];
	vec3_t tangent;
	vec3_t binormal;
	bool bUsed;
	int loadIndex; // first triangle index in the surface, -1 when culled
};

struct SurfVert {
	int index; // model vertex
	int bone;
	vec3_t pos;
	vec3_t normal;
	unsigned char color[4];
	float st[2];
	vec3_t tangent;
	vec3_t binormal;
	int deformingOnly; // No rigid triangle references this surface vertex.
};

struct ModelSurface {
    int material;
    int numtris;
    int numverts;
    int maxnumtris;
    int maxnumverts;
    int numUniqueVerts;
    int boneIndex;
    int state;
    SurfTri *tris;
    SurfVert *verts;
    int ResolveVertexBones();
};

struct CollTri {
	float plane[4];
	float svec[4];
	float tvec[4];
};

// Material-properties file: the twelve-byte properties record followed by its CRC.
struct MaterialHeader {
    unsigned short toolFlags;
    unsigned short isFoliage;
    int contents;
    int surfaceFlags;
    unsigned int crc;
};

struct MaterialName {
    char name[MODEL_NAME_LEN];
    const char *selectedName;
    MaterialHeader properties;
    bool radialNormals;
    bool copied;
};

// Filename and switch distance of one model level of detail.
struct ModelLod {
	char filename[MAX_LOD_NAME_LEN];
	float distance;
};

// Surface (skin) names of one LOD.
struct SurfaceNames {
	int num;
	char *names[MAX_SURFACES];
};

// Bone hierarchy of the model, reported back to the converter for the next LOD.
struct BoneNames {
	int parents[MAX_BONES];
	char names[MAX_BONES][MODEL_NAME_LEN];
	int count;
};

// Hit location classification of a bone, loaded from source_data/partclassification.csv
struct PartClassification {
	char name[1024];
	int classification;
};

#endif
