/* Distributed under the terms in COPYING (GPL version 3 or later, with id Software's additional terms). */

#ifndef CONVERTER_ANIMATIONDATA_H
#define CONVERTER_ANIMATIONDATA_H

// Bone hierarchy, animation frames and export options.

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include "skelmodel_types.h"

class Script;

#define MAX_NOTETRACK_CHANNELS	256
#define MAX_NOTETRACK_FRAMES	32
#define NOTETRACK_NAME_LEN		128

#define VectorCopy( a, b )	( ( b )[0] = ( a )[0], ( b )[1] = ( a )[1], ( b )[2] = ( a )[2] )
#define AxisCopy(a,b) ( VectorCopy((a)[0],(b)[0]), VectorCopy((a)[1],(b)[1]), VectorCopy((a)[2],(b)[2]) )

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

struct BoneFrame {
	vec3_t            offset;
	vec3_t            scale;
	vec3_t            axis[3];
	int               set;
};

struct Frame {
	int               number;
	BoneFrame         *bones;
};

struct NotetrackChannel {
	char              name[NOTETRACK_NAME_LEN];
	int               frames[MAX_NOTETRACK_FRAMES];
	int               numFrames;
};

struct ModelFace;
struct SurfVert;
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
};

struct AnimationData {
	char              name[MODEL_NAME_LEN];
	int               framerate;
	int               numverts;
	int               numSourceVerts;
	int               numfaces;
	int               numParts;                            // node parts plus bone stabilizer parts
	int               numNodeParts;
	int               numbones;                            // including controllers and stabilizers
	int               numFileBones;
	int               numframes;
	int               numsurfaces;
	int               maxsurfaces;
	int               numObjects;
	int               numMaterials;
	int               unusedFaces;
	int               *vertRemap;
	ModelVert         *verts;
	ModelVert         *vertsSaved;
	ModelFace         *faces;
	Frame             *frames;
	Bone              *bones;
	ModelSurface      *surfaces;
	char              (*objectNames)[MODEL_NAME_LEN];
	MaterialName      *materialNames;
	int               nodePart;
	BoneFrame         *nodeFrames;
	short             *animToModel;                        // part index -> model bone
	int               *fileToModel;                        // export file bone -> model bone
	int               spare;                               // reserved

};

// Byte order wrappers around the swap function pointers (q_shared.cpp).
#include "../xconverter/model_byteorder.h"
#define LittleFloat LittleFloatWrite_Util
extern "C" void SafeWrite( FILE *f, const void *buffer, int count );

struct BoneRotation {
	std::string       name;
	float             quat[4];
	bool              more;
};

class Animation {
public:

	/*
	=============
	Animation::Animation
	=============
	*/
	Animation();

	/*
	=============
	Animation::~Animation
	=============
	*/
	~Animation();

	/*
	=============
	Animation::Init
	=============
	*/
	void Init();
	void	Free();
	void	LoadBoneControllers( const char *text );
	void	LoadBoneStabilizers( const char *text );
	void SetBoneWriteOffset( Bone *bone, int force );
	void	LoadBones( Script &script );
	void	LoadParts( Script &script, const char *nodeName );
	void	LoadFrames( Script &script );
	void	AddNotetrack( const char *name, int frame );

	/*
	=============
	Animation::FindFrame
	=============
	*/
	int FindFrame( int number );
	void	LoadNotetracks( Script &script );
	void	LoadNotetrackFile( const char *filename );
	void	LoadBasePose( Script &script );
	void	CopyBasePose( const Animation &src );
	void	LoadModel( const char *filename );
	void	LoadAnimation( const char *filename, const char *nodeName, const char *notetrackFilename );

	// Animation export writer.

	/*
	=============
	Animation::WriteQuatZ
	=============
	*/
	void	WriteQuatZ( short *iQuat );

	/*
	=============
	Animation::WriteShort
	=============
	*/
	void	WriteShort( short s ) {
		s = LittleShort( s );
		SafeWrite( file, &s, sizeof( s ) );
	}

	/*
	=============
	Animation::WriteVec3
	=============
	*/
	void	WriteVec3( float *v ) {
		int out[3];

		out[0] = LittleFloat( v[0] );
		out[1] = LittleFloat( v[1] );
		out[2] = LittleFloat( v[2] );
		SafeWrite( file, out, sizeof( out ) );
	}
	void	WriteQuatXYZ( short *iQuat );
	void	WriteNotetracks( bool bAdditive );
	bool	WriteQuatFrames( float (*_quatFrames)[4], bool bKeepIdentity, int numframes );
	void	WriteTransFrames( float (*trans)[3], int numframes );
	void	WriteQuatFrames2D( float (*_quatFrames)[2], int numframes );
	void BuildBoneFrames( int boneIndex, float (*quatFrames)[4], float (*transFrames)[3], BoneFrame *baseFrames );
	void BuildAdditiveBoneFrames( int boneIndex, float (*quatFrames)[4], float (*transFrames)[3], BoneFrame *baseFrames );
	void SubtractBaseTranslations( int boneIndex, float (*transFrames)[3], BoneFrame *baseFrames );
	void	WriteAnimation( const char *filename, int type, BoneFrame *baseFrames, const BoneRotation *rotations );

	AnimationData	model;
	FILE              *file;
	const char        *sourceDir;
	const char        *skinDir;
	const char        *surfsFile;
	vec3_t            radialOrigin;
	bool              radialNormals;
	bool              bLoop;
	bool              useBones;
	float             rotationThreshold;
	float             translationThreshold;
	NotetrackChannel  channels[MAX_NOTETRACK_CHANNELS];
	int               numChannels;
	int               numControllers;
	char              controllerBone[MAX_BONE_CONTROLLERS][MODEL_NAME_LEN];
	char              controllerName[MAX_BONE_CONTROLLERS][MODEL_NAME_LEN];
	int               controllerUsed[MAX_BONE_CONTROLLERS];
	int               numStabilizers;
	char              stabilizerBone[MAX_BONE_STABILIZERS][MODEL_NAME_LEN];
	char              stabilizerName[MAX_BONE_STABILIZERS][MODEL_NAME_LEN];
	int               stabilizerUsed[MAX_BONE_STABILIZERS];
};

extern "C" char com_token[];
extern "C" char *strlower( char *s );
extern "C" void Error( const char *fmt, ... );
void		*Z_Malloc( int size );
void		Z_Free( void *ptr );

struct AnimationOptions {
	char              modelFilename[1024];
	char              animFilename[1024];
	char              notetrackFilename[1024];
	char              outputFilename[1024];
	bool              looping;
	bool              useBones;
	int               type;
	char              node[1024];
	float             rotationThreshold;
	float             translationThreshold;
	char              stabilizers[2048];
};

void ConvertAnimation( AnimationOptions *options );
void LoadQuatBones( const char *filename, bool first );

typedef BoneRotation QuatBoneEntry;

struct QuatBoneList {
	QuatBoneEntry     *bones;
	std::string       filename;
};

extern QuatBoneEntry g_quatBoneEntries[QUAT_BONE_ENTRY_SIZE];
extern QuatBoneList g_quatBoneList[QUAT_BONE_LIST_SIZE];
extern int g_quatBoneListSize;
extern int g_quatBoneEntrySize;
extern int g_quatBoneGroupStart;
extern int littleEndian;
#include "../shared/threadlocal.h"

class ConvertValue;
extern ThreadLocal<ConvertValue> g_cv;

#endif
