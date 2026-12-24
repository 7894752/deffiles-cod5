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
struct BonePose {
	vec3_t origin;
	vec3_t scale;
	vec3_t axis[3];
	int set;
};

struct BonePoses {
	int number;
	BonePose *pose;
};

struct ModelBone {
	int index;
	int parent;
	int reserved;
	char name[MODEL_NAME_LEN];
	bool reservedFlags;
	bool set;
	int classification;
	int stabilizer;
	vec3_t mins;
	vec3_t maxs;
};

struct SurfTri {
	int index[3];
};

struct CollTri {
	float plane[4];
	float svec[4];
	float tvec[4];
};

struct MaterialName {
	char name[MODEL_NAME_LEN];
	bool radialNormals;
	bool copied; // image already copied to the target tree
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
