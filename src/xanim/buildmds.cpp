// Model hierarchy and animation export loading.
#include "../xconverter/xanim.h"
#include "../xconverter/script.h"
#include "../universal/q_parse.h"
#include "../xconverter/com_vector.h"
#include <wchar.h>
#include <ctype.h>
#include <algorithm>

void MatrixToQuat( float axis[3][3], float quat[4] );

ThreadLocal<ConvertValue> g_cv;
QuatBoneList g_quatBoneList[QUAT_BONE_LIST_SIZE];
QuatBoneEntry g_quatBoneEntries[QUAT_BONE_ENTRY_SIZE];
int g_quatBoneListSize = 0;
int g_quatBoneEntrySize = 0;
int g_quatBoneGroupStart = 0;

/* Dead-code reconstruction (not original source): unreferenced in xanim.dll; the converter of the calling thread, as set by Convert. */
ConvertValue *GetConvertValue() {
	return g_cv.Find();
}

Animation::Animation() {
		skinDir = 0;
		surfsFile = 0;
		Init();
	}

Animation::~Animation() {
		Free();
	}

void Animation::LoadModel( const char *filename ) {
	Script script;
	script.LoadFile( filename );
	script.MatchToken( "MODEL", true );
	script.MatchToken( "VERSION", true );
	int version = script.GetInteger( false );
	if ( version != 6 ) {
		script.Error( "Expecting version %d but found version %d.\n", 6, version );
	}
	LoadBones( script );
	LoadBasePose( script );
}

void Animation::Init() {
		memset( &model, 0, sizeof( AnimationData ) );
		numControllers = 0;
		numStabilizers = 0;
	}

static void FreeSurface( ModelSurface *surface ) {
    if ( surface->tris ) {
        delete [] surface->tris;
        surface->tris = 0;
    }
    if ( surface->verts ) {
        delete [] surface->verts;
        surface->verts = 0;
    }
}
void Animation::Free() {
	int i;
	ModelSurface *surface;

	for ( i = 0; i < model.numframes; i++ ) {
		delete [] model.frames[i].bones;
	}
	delete [] model.nodeFrames;
	delete [] model.vertRemap;
	delete [] model.verts;
	delete [] model.vertsSaved;
	delete [] model.faces;
	delete [] model.frames;
	delete [] model.bones;
	delete [] model.fileToModel;
	surface = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surface++ ) {
		FreeSurface( surface );
	}
	delete [] model.surfaces;
	delete [] model.objectNames;
	delete [] model.materialNames;
	delete [] model.animToModel;
	memset( &model, 0, sizeof( AnimationData ) );
}

/* Dead-code reconstruction (not original source): unreferenced in xanim.dll; the bone controller list parser that
   matches LoadBoneStabilizers below (the animation converter passes no controllers). */
void Animation::LoadBoneControllers( const char *text ) {
    const char *token;
    numControllers = 0;
    const char *cursor = text;
    token = Com_Parse( &cursor );
    while ( cursor ) {
        if ( numControllers >= MAX_BONE_CONTROLLERS ) {
            Error( "maximum bone controllers exceeded" );
        }
        strcpy( controllerBone[numControllers], token );
        _strlwr( controllerBone[numControllers] );
        token = Com_Parse( &cursor );
        if ( !cursor ) {
            Error( "no bone controller name specified for %s", controllerBone[numControllers] );
        }
        strcpy( controllerName[numControllers], token );
        _strlwr( controllerName[numControllers] );
        numControllers++;
        token = Com_Parse( &cursor );
    }
}

void Animation::LoadBoneStabilizers( const char *text ) {
    const char *token;
    numStabilizers = 0;
    const char *cursor = text;
    token = Com_Parse( &cursor );
    while ( cursor ) {
        if ( numStabilizers >= MAX_BONE_STABILIZERS ) {
            Error( "maximum bone stabilizers exceeded" );
        }
        strcpy( stabilizerBone[numStabilizers], token );
        _strlwr( stabilizerBone[numStabilizers] );
        token = Com_Parse( &cursor );
        if ( !cursor ) {
            Error( "no bone stabilizer name specified for %s", stabilizerBone[numStabilizers] );
        }
        strcpy( stabilizerName[numStabilizers], token );
        _strlwr( stabilizerName[numStabilizers] );
        numStabilizers++;
        token = Com_Parse( &cursor );
    }
}

void Animation::SetBoneWriteOffset( Bone *bone, int force ) {
    bone->writeOffset = useBones;
    if ( !force ) {
        for ( int parent = bone->parent; parent >= 0; parent = model.bones[parent].parent ) {
            if ( !strcmp( model.bones[parent].name, "j_gun" ) ) {
                bone->writeOffset = 1;
            }
        }
    }
}

void Animation::LoadBones( Script &script ) {
	int i, j, k;
	int parent, number;
	Bone *bone;
	char name[MODEL_NAME_LEN];
	script.MatchToken( "NUMBONES", true );
	model.numFileBones = script.GetInteger( false );
	model.numbones = numStabilizers + numControllers + model.numFileBones;
	if ( model.numbones > MAX_BONES ) {
		script.Error( "Too many bones in model.  Numbones (including bone controllers & bone stabilizers) cannot exceed %d.", MAX_BONES );
	}
	model.bones = new Bone[model.numbones];
	model.fileToModel = new int[model.numFileBones];
	for ( i = 0; i < model.numFileBones; i++ ) {
		model.fileToModel[i] = i;
	}
	memset( controllerUsed, 0, sizeof( controllerUsed ) );
	memset( stabilizerUsed, 0, sizeof( stabilizerUsed ) );
	bone = model.bones;
	for ( i = 0; i < model.numFileBones; i++, bone++ ) {
		script.MatchToken( "BONE", true );
		number = script.GetInteger( false );
		if ( number != i ) {
			script.Error( "Bone number %i out of sync", number );
		}
		parent = script.GetInteger( false );
		if ( parent < -1 || parent >= model.numFileBones ) {
			script.Error( "Parent bone out of range for bone %i", number );
		}
		if ( parent != -1 ) {
			parent = model.fileToModel[parent];
		}
		strncpy( name, script.GetString( false ), MODEL_NAME_LEN - 1 );
		_strlwr( name );
		for ( j = 0; j < numStabilizers; j++ ) {
			if ( !_stricmp( name, stabilizerBone[j] ) ) {
				if ( parent == -1 ) {
					script.Error( "Bone stabilizers not allowed on root bone %s", stabilizerBone[j] );
				}
				bone->fileIndex = model.fileToModel[i];
				bone->set = false;
				bone->parent = parent;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, stabilizerName[j], MODEL_NAME_LEN - 1 );
				bone->stabilizer = 1;
				stabilizerUsed[j] = 1;
				SetBoneWriteOffset( bone, useBones );
				for ( k = i; k < model.numFileBones; k++ ) {
					model.fileToModel[k]++;
				}
				parent = bone->fileIndex;
				bone++;
				for ( k = j + 1; k < numStabilizers; k++ ) {
					if ( !_stricmp( bone->name, stabilizerBone[k] ) ) {
						script.Error( "More than one bone stabilizers on %s", stabilizerBone[k] );
					}
				}
				break;
			}
		}
		bone->fileIndex = model.fileToModel[i];
		bone->set = false;
		bone->parent = parent;
		bone->stabilizer = 0;
		memset( bone->name, 0, MODEL_NAME_LEN );
		strncpy( bone->name, name, MODEL_NAME_LEN - 1 );
		SetBoneWriteOffset( bone, useBones );
		for ( j = 0; j < numControllers; j++ ) {
			if ( !_stricmp( bone->name, controllerBone[j] ) ) {
				for ( k = i; k < model.numFileBones; k++ ) {
					model.fileToModel[k]++;
				}
				bone++;
				bone->fileIndex = model.fileToModel[i];
				bone->set = false;
				bone->parent = bone->fileIndex - 1;
				
				assert( (bone->parent >= 0) && (bone->parent < model.numbones) );

				bone->stabilizer = 0;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, controllerName[j], MODEL_NAME_LEN - 1 );
				_strlwr( bone->name );
				SetBoneWriteOffset( bone, useBones );
				controllerUsed[j] = 1;
				for ( k = j + 1; k < numControllers; k++ ) {
					if ( !_stricmp( bone->name, controllerBone[k] ) ) {
						script.Error( "More than one bone controller on %s", controllerBone[k] );
					}
				}
				break;
			}
		}
	}

	// Every requested helper must name an exported bone.
	for ( i = 0; i < numControllers; i++ ) {
		if ( !controllerUsed[i] ) {
			Error( "bone '%s' for bone controller '%s' not found", controllerBone[i], controllerName[i] );
		}
	}

	for ( i = 0; i < numStabilizers; i++ ) {
		if ( !stabilizerUsed[i] ) {
			Error( "bone '%s' for bone stabilizer '%s' not found", stabilizerBone[i], stabilizerName[i] );
		}
	}

	// Controllers and stabilizers also participate in name lookup.
	// Reject collisions after all of them have been inserted.
	bone = model.bones;
	for ( i = 0; i < model.numbones; i++, bone++ ) {
		for ( j = i + 1; j < model.numbones; j++ ) {
			if ( !_stricmp( bone->name, model.bones[j].name ) ) {
				Error( "duplicate bone '%s'", bone->name );
			}
		}
	}
}

void Animation::LoadParts( Script &script, const char *nodeName ) {
	int i, j, k, partNumber, bonenum;
	char *partName;
	Bone *bone;

	// Parts are listed independently of the model skeleton. A part which is
	// absent from the model can still be selected as the motion node.

	script.MatchToken( "NUMPARTS", true );
	model.numNodeParts = script.GetInteger( false );
	model.numParts = numStabilizers + model.numNodeParts;
	for ( i = 0; i < model.numbones; i++ ) {
		model.bones[i].used = false;
	}
	model.animToModel = new short[model.numParts];
	model.nodePart = -1;

	// Resolve the exported part names before adding stabilizer parts.

	for ( i = 0; i < model.numNodeParts; i++ ) {
		script.MatchToken( "PART", true );
		partNumber = script.GetInteger( false );
		if ( partNumber != i ) {
			script.Error( "Part number out of sync" );
		}
		model.animToModel[partNumber] = -1;
		partName = script.GetString( false );
		bone = model.bones;
		for ( j = 0; j < model.numbones; j++, bone++ ) {
			if ( !_stricmp( partName, bone->name ) ) {
				if ( bone->used ) {
					script.Error( "Duplicate part \"%s\" in animation export.", partName );
				}
				bone->used = true;
				model.animToModel[partNumber] = j;
				break;
			}
		}

		// The motion node must remain separate from the model hierarchy.
		if ( nodeName[0] ) {
			if ( !_stricmp( partName, nodeName ) ) {
				if ( j != model.numbones ) {
					script.Error( "Node part \"%s\" cannot be in the model.", nodeName );
				}
				if ( model.nodePart != -1 ) {
					script.Error( "Duplicate node part \"%s\" in animation export.", partName );
				}
				model.nodePart = partNumber;
			}
		}
	}

	// Stabilizers use their generated bone names, rather than exported parts.
	// They are appended to the part-to-bone map in stabilizer order.

	for ( k = 0; i < model.numParts && k < numStabilizers; i++, k++ ) {
		model.animToModel[i] = -1;
		partName = stabilizerName[k];
		bone = model.bones;
		for ( j = 0; j < model.numbones; j++, bone++ ) {
			if ( !_stricmp( partName, bone->name ) ) {
				if ( bone->used ) {
					script.Error( "Duplicate bone stabilizer part \"%s\" in animation export.", partName );
				}
				bone->used = true;
				model.animToModel[i] = j;
				break;
			}
		}
	}

	if ( nodeName[0] && model.nodePart == -1 ) {
		Error( "Node part \"%s\" not found.", nodeName );
	}

	// Reparent animated bones to their nearest animated ancestor before
	// compacting the table; intermediate unused bones will disappear.

	for ( i = 0; i < model.numbones; i++ ) {
		bone = &model.bones[i];
		while ( bone->parent != -1 && !model.bones[bone->parent].used ) {
			bone->parent = model.bones[bone->parent].parent;
		}
	}

	// Shift the remaining bones and repair both parent and part indices
	// whenever an unused bone is removed.

	for ( bonenum = 0; bonenum < model.numbones; bonenum++ ) {
		if ( !model.bones[bonenum].used ) {
			for ( j = bonenum + 1; j < model.numbones; j++ ) {

				bone = &model.bones[j];

				assert( bone->parent != bonenum );
				if ( bone->parent > bonenum ) {
					bone->parent--;
				}
				model.bones[j - 1] = *bone;
			}

			for ( i = 0; i < model.numParts; i++ ) {
				
				assert( model.animToModel[i] != bonenum );
				if ( model.animToModel[i] > bonenum ) {
					model.animToModel[i]--;
				}
			}
			model.numbones--;
		}
	}
}

void Animation::LoadFrames( Script &script ) {
	int i, j, number, framerate, numframes, boneIndex, nodeBone;
	BoneFrame *bone, *parentBone, dummy;
	vec3_t offset, scale, axis[3];

	nodeBone = -1;
	if ( numStabilizers ) {
		for ( i = 0; i < model.numbones; i++ ) {
			if ( !_stricmp( model.bones[i].name, "tag_origin" ) ) {
				nodeBone = i;
				break;
			}
		}
		if ( nodeBone < 0 ) {
			script.Error( "Model does not have a tag_origin bone" );
		}
	}

	script.MatchToken( "FRAMERATE", true );
	framerate = script.GetInteger( false );
	if ( framerate <= 0 ) {
		script.Error( "Framerate must be positive (using %d).", framerate );
	}
	script.MatchToken( "NUMFRAMES", true );
	numframes = script.GetInteger( false );
	if ( numframes <= 0 ) {
		script.Error( "numframes must be positive" );
	}
	model.numframes = numframes;
	model.framerate = framerate;
	printf( "framerate: %d\n", framerate );

	if ( model.frames ) {
		delete [] model.frames;
	}
	model.frames = new Frame[numframes];
	model.nodeFrames = new BoneFrame[numframes];

	for ( i = 0; i < numframes; i++ ) {
		model.frames[i].bones = new BoneFrame[model.numbones];
		script.MatchToken( "FRAME", true );
		model.frames[i].number = script.GetInteger( false );
		for ( j = 0; j < model.numNodeParts; j++ ) {
			script.MatchToken( "PART", true );
			number = script.GetInteger( false );
			if ( number != j ) {
				script.Error( "Bone number out of sync" );
			}
			script.MatchToken( "OFFSET", true );
			script.GetVector( offset, false );
			script.MatchToken( "SCALE", true );
			script.GetVector( scale, false );
			script.MatchToken( "X", true );
			script.GetVector( axis[0], false );
			script.MatchToken( "Y", true );
			script.GetVector( axis[1], false );
			script.MatchToken( "Z", true );
			script.GetVector( axis[2], false );

			boneIndex = model.animToModel[j];
			if ( boneIndex >= 0 ) {
				bone = &model.frames[i].bones[boneIndex];
			} else if ( j == model.nodePart ) {
				bone = &model.nodeFrames[i];
			} else {
				bone = &dummy;
			}
			VectorCopy( offset, bone->offset );
			VectorCopy( scale, bone->scale );
			VectorCopy( axis[0], bone->axis[0] );
			VectorCopy( axis[1], bone->axis[1] );
			VectorCopy( axis[2], bone->axis[2] );
		}
		for ( ; j < model.numParts; j++ ) {
			bone = &model.frames[i].bones[model.animToModel[j]];
			boneIndex = model.bones[model.animToModel[j]].parent;
			if ( boneIndex < 0 ) {
				script.Error( "Animation does not have a tag_origin bone in it" );
			}
			parentBone = &model.frames[i].bones[boneIndex];
			VectorCopy( parentBone->offset, bone->offset );
			VectorCopy( parentBone->scale, bone->scale );
			parentBone = &model.frames[i].bones[nodeBone];
			VectorCopy( parentBone->axis[0], bone->axis[0] );
			VectorCopy( parentBone->axis[1], bone->axis[1] );
			VectorCopy( parentBone->axis[2], bone->axis[2] );
		}
	}
}

void Animation::AddNotetrack( const char *name, int frame ) {
	int i, j, k;
	NotetrackChannel *channel;

	for ( i = 0; i < numChannels; i++ ) {
		channel = &channels[i];
		if ( !strcmp( name, channel->name ) ) {
			goto found;
		}
	}
	if ( numChannels >= MAX_NOTETRACK_CHANNELS ) {
		Error( "MAX_NOTETRACK_CHANNELS exceeded" );
	}
	channel = &channels[numChannels];
	if ( strlen( name ) >= NOTETRACK_NAME_LEN ) {
		Error( "NOTETRACK_NAME_LEN exceeded" );
	}
	if ( !strcmp( name, "end" ) ) {
		Error( "'end' is not an allowed user specified notetrack" );
	}
	strcpy( channel->name, name );
	channel->numFrames = 0;
	numChannels++;

found:
	for ( j = 0; j < channel->numFrames; j++ ) {
		if ( frame <= channel->frames[j] ) {
			if ( frame == channel->frames[j] ) {
				return;
			}
			break;
		}
	}
	if ( channel->numFrames >= MAX_NOTETRACK_FRAMES ) {
		Error( "MAX_NOTETRACK_FRAMES exceeded" );
	}
	for ( k = channel->numFrames - 1; k >= j; k-- ) {
		channel->frames[k + 1] = channel->frames[k];
	}
	channel->frames[j] = frame;
	channel->numFrames++;
}

int Animation::FindFrame( int number ) {
		int i;

		for ( i = model.numframes - 1; i >= 0; i-- ) {
			if ( model.frames[i].number == number ) {
				break;
			}
		}
		return i;
	}

/* Dead-code reconstruction (not original source): unreferenced in xanim.dll; the shared converter source also reads
   fixed-size binary headers. */
bool SkelModel_ReadHeader( void *header, int size, FILE *file ) {
	return fread( header, size, 1, file ) == 1;
}

static char *TrimWhitespace( char *s ) {
	int len;

	while ( iswspace( *s ) ) {
		s++;
	}
	for ( len = strlen( s ) - 1; len >= 0 && iswspace( s[len] ); len-- ) {
		s[len] = 0;
	}
	return s;
}

void Animation::LoadNotetracks( Script &script ) {
	numChannels = 0;
	script.MatchToken( "NOTETRACKS", true );
	for ( int i = 0; i < model.numNodeParts; i++ ) {
		script.MatchToken( "PART", true );
		if ( script.GetInteger( false ) != i ) {
			script.Error( "Bone number out of sync" );
		}
		script.MatchToken( "NUMTRACKS", true );
		int numTracks = script.GetInteger( false );
		for ( int j = 0; j < numTracks; j++ ) {
			script.MatchToken( "NOTETRACK", true );
			if ( script.GetInteger( false ) != j ) {
				script.Error( "Notetrack number out of sync" );
			}
			script.MatchToken( "NUMKEYS", true );
			int numKeys = script.GetInteger( false );
			for ( int k = 0; k < numKeys; k++ ) {
				script.MatchToken( "FRAME", true );
				int number = script.GetInteger( false );
				char *name = script.GetToken( false );
				int frame = FindFrame( number );
				if ( frame >= 0 ) {
					int len = strlen( name ) + 1;
					char *lowerName = (char *)_alloca( len );
					for ( int n = len - 1; n >= 0; n-- ) {
						lowerName[n] = tolower( name[n] );
					}
					char *trimmed = TrimWhitespace( lowerName );
					AddNotetrack( trimmed, frame );
				}
			}
		}
	}
}

void Animation::LoadBasePose( Script &script ) {
	int i;
	BoneFrame *originBone = 0;
	model.numframes = 1;
	model.frames = new Frame[1];
	model.frames[0].bones = new BoneFrame[model.numbones];
	for ( i = 0; i < model.numbones; i++ ) {
		model.frames[0].bones[i].set = 0;
	}
	for ( i = 0; i < model.numFileBones; i++ ) {
		script.MatchToken( "BONE", true );
		if ( script.GetInteger( false ) != i ) {
			script.Error( "Bone number out of sync" );
		}
		BoneFrame *bone = &model.frames[0].bones[model.fileToModel[i]];
		bone->set = 1;
		script.MatchToken( "OFFSET", true );
		script.GetVector( bone->offset, false );
		script.MatchToken( "SCALE", true );
		script.GetVector( bone->scale, false );
		script.MatchToken( "X", true );
		script.GetVector( bone->axis[0], false );
		script.MatchToken( "Y", true );
		script.GetVector( bone->axis[1], false );
		script.MatchToken( "Z", true );
		script.GetVector( bone->axis[2], false );
	}
	if ( numStabilizers ) {
		for ( i = 0; i < model.numbones; i++ ) {
			if ( !_stricmp( model.bones[i].name, "tag_origin" ) ) {
				originBone = &model.frames[0].bones[i];
				break;
			}
		}
		if ( !originBone ) {
			script.Error( "Model does not have a tag_origin bone" );
		}
	}
	for ( i = 0; i < model.numbones; i++ ) {
		BoneFrame *bone = &model.frames[0].bones[i];
		if ( !bone->set ) {
			
				assert( i != model.numbones - 1 );
			if ( model.bones[i].stabilizer ) {
				BoneFrame *parent = &model.frames[0].bones[model.bones[i].parent];
				VectorCopy( parent->offset, bone->offset );
				VectorCopy( parent->scale, bone->scale );
				AxisCopy( originBone->axis, bone->axis );
			} else {
				BoneFrame *next = &model.frames[0].bones[i + 1];
				VectorCopy( next->offset, bone->offset );
				VectorCopy( next->scale, bone->scale );
				AxisCopy( next->axis, bone->axis );
			}
		}
	}
}

void Animation::CopyBasePose( const Animation &source ) {
	model.numframes = 1;
	model.numbones = source.model.numbones;
	model.frames = new Frame[1];
	model.frames[0].bones = new BoneFrame[model.numbones];
	for ( int i = 0; i < model.numbones; i++ ) {
		BoneFrame *dest = &model.frames[0].bones[i];
		const BoneFrame *src = &source.model.frames[0].bones[i];
		Vec3Copy( src->offset, dest->offset );
		Vec3Copy( src->scale, dest->scale );
		Vec3Copy( src->axis[0], dest->axis[0] );
		Vec3Copy( src->axis[1], dest->axis[1] );
		Vec3Copy( src->axis[2], dest->axis[2] );
	}
}

/* Dead-code reconstruction (not original source): unreferenced; keeps the shared 1.0 constant at its original position. */
double SkelModel_BiasWeight( double weight ) {
	return weight + 1.0;
}

static void NormalizeFilename( char *out, const char *filename, int count ) {
	assert( count );
	char c;
	do {
		do { c = *filename++; } while ( c == '\\' || c == '/' );
		while ( (unsigned char)c >= ' ' ) {
			*out++ = tolower( c );
			if ( !--count ) {
				Com_Error( ERR_DROP, "Filename '%s' exceeds maximum length of %d", filename, count );
			}
			if ( c == '\\' ) break;
			c = *filename++;
			if ( c == '/' ) c = '\\';
		}
	} while ( c );
	*out = 0;
}

void Animation::LoadNotetrackFile( const char *filename ) {
	std::string note;
	char name[1024];

	if ( !filename[0] ) {
		return;
	}
	Script script;
	script.LoadFile( filename );
	script.MatchToken( "NUMKEYS", true );
	int numKeys = script.GetInteger( false );
	for ( int k = 0; k < numKeys; k++ ) {
		script.MatchToken( "FRAME", true );
		int number = script.GetInteger( false );
		char *token = script.GetToken( false );
		int frame = FindFrame( number );
		if ( frame >= 0 ) {
			note = token;
			std::transform( note.begin(), note.end(), note.begin(), tolower );
			strncpy( name, note.c_str(), sizeof( name ) - 1 );
			AddNotetrack( TrimWhitespace( name ), frame );
		}
	}
}

/* Dead-code reconstruction (not original source): unreferenced in xanim.dll; opens a file next to the export,
   falling back to the given directory. */
FILE *SkelModel_OpenFile( const std::string &directory, const char *name, const char *mode ) {
	char path[1024];
	FILE *file;

	file = fopen( name, mode );
	if ( !file ) {
		I_strncpyz( path, directory.c_str(), sizeof( path ) );
		strncat( path, name, sizeof( path ) - strlen( path ) - 1 );
		file = fopen( path, mode );
	}
	return file;
}

void LoadQuatBones( const char *filename, bool first ) {
	char normalized[1024];
	float inverse[4][3];
	float axis[3][3];
	Animation *model;
	if ( first ) g_quatBoneGroupStart = g_quatBoneEntrySize;
	
	assert( g_quatBoneListSize < QUAT_BONE_LIST_SIZE );
	NormalizeFilename( normalized, filename, sizeof( normalized ) );
	int i;
	for ( i = 0; i < g_quatBoneListSize; i++ ) {
		if ( !strcmp( g_quatBoneList[i].filename.c_str(), normalized ) ) {
			Error( "duplicate filename '%s'", filename );
		}
	}

	// Each model in a match group shares the same bone rotation table.
	g_quatBoneList[i].filename = normalized;
	g_quatBoneListSize++;
	g_quatBoneList[i].bones = &g_quatBoneEntries[g_quatBoneGroupStart];

	model = 0;

	try {
		model = new Animation;
		model->LoadModel( normalized );
		BoneFrame *basePose = model->model.frames[0].bones;
		for ( int j = 0; j < model->model.numbones; j++ ) {
			Bone *bone = &model->model.bones[j];
			QuatBoneEntry *entry;

			// The first model to name a bone supplies its reference rotation.
			for ( entry = &g_quatBoneEntries[g_quatBoneGroupStart]; entry != &g_quatBoneEntries[g_quatBoneEntrySize]; entry++ ) {
				if ( !_stricmp( bone->name, entry->name.c_str() ) ) goto nextBone;
			}

			// Append new names once, preserving the order of the model skeleton.
			
	assert( g_quatBoneEntrySize < QUAT_BONE_ENTRY_SIZE );
			if ( g_quatBoneGroupStart != g_quatBoneEntrySize ) {
				g_quatBoneEntries[g_quatBoneEntrySize - 1].more = true;
			}
			BoneFrame *pose = &basePose[bone->fileIndex];
            int parentIndex;
            if ( bone->parent >= 0 ) {
                parentIndex = model->model.bones[bone->parent].fileIndex;
            } else {
                parentIndex = bone->fileIndex;
            }
			BoneFrame *parentPose = &basePose[parentIndex];
			MatrixTranspose( parentPose->axis, inverse );
			MatrixMultiply( pose->axis, inverse, axis );
			MatrixToQuat( axis, entry->quat );
			entry->name = bone->name;
			entry->more = false;
			g_quatBoneEntrySize++;
		nextBone:;
		}
		delete model;
	} catch ( char *message ) {
		delete model;
		throw message;
	}
}

void Animation::LoadAnimation( const char *filename, const char *node, const char *notetrackFilename ) {
	Script script;
	memset( model.name, 0, sizeof( model.name ) );
	strncpy( model.name, filename, sizeof( model.name ) - 1 );
	script.LoadFile( filename );
	script.MatchToken( "ANIMATION", true );
	script.MatchToken( "VERSION", true );
	int version = script.GetInteger( false );
	if ( version != 3 ) {
		script.Error( "Expecting version %d but found version %d.\n", 3, version );
	}
	LoadParts( script, node );
	LoadFrames( script );
	LoadNotetracks( script );
	LoadNotetrackFile( notetrackFilename );
}

void ConvertAnimation( AnimationOptions *options ) {
	Animation *animation = 0;
	Animation *basePose = 0;
	Animation *matchModel = 0;
	char filename[1024];
	try {
		animation = new Animation;
		basePose = new Animation;
		animation->bLoop = options->looping;
		animation->useBones = options->useBones;
		animation->rotationThreshold = options->rotationThreshold;
		animation->translationThreshold = options->translationThreshold;
		animation->LoadBoneStabilizers( options->stabilizers );
		animation->LoadModel( options->modelFilename );
		basePose->CopyBasePose( *animation );
		animation->LoadAnimation( options->animFilename, options->node, options->notetrackFilename );
		QuatBoneList *match = 0;
		NormalizeFilename( filename, options->modelFilename, sizeof( filename ) );
		for ( int i = 0; i < g_quatBoneListSize; i++ ) {
			if ( !strcmp( g_quatBoneList[i].filename.c_str(), filename ) ) {
				match = &g_quatBoneList[i];
				break;
			}
		}
		animation->WriteAnimation( options->outputFilename, options->type,
			basePose->model.frames[0].bones, match ? match->bones : 0 );
		delete animation;
		delete basePose;
		delete matchModel;
	} catch ( char *message ) {
		delete animation;
		delete basePose;
		delete matchModel;
		throw message;
	}
}

