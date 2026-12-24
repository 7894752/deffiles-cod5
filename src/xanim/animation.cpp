// Animation packing and file output.
/*
===========================================================================
Call of Duty: World at War converter tools.

Distributed under the terms in
COPYING (GPL version 3 or later, with id Software's additional terms).
===========================================================================
*/
// Animation export and frame reduction.
#include "../xconverter/xanim.h"
#include <float.h>
#include "../xconverter/com_vector.h"
static inline void WriteByte( FILE *file, int value ) {
    unsigned char b = (unsigned char)value;
    assert( b == value );
    SafeWrite( file, &b, sizeof( b ) );
}

static inline void WriteUnsignedShort( FILE *file, int value ) {
    unsigned short s = (unsigned short)value;
    assert( s == value );
    SafeWrite( file, &s, sizeof( s ) );
}

void MatrixToQuat( float axis[3][3], float quat[4] ) {
	AxisToQuat( axis, quat );
	if ( quat[3] < 0 ) {
		quat[0] *= -1;
		quat[1] *= -1;
		quat[2] *= -1;
		quat[3] *= -1;
	}
}
/*
=============
Quaternion packing

Packs floating point quaternions for the animation file.
Animation keys are stored as four signed 16 bit values per quaternion.
The quaternion is first flipped so that w is not negative, then scaled
to a length of 32767 and rounded to the nearest integer. For the full
quaternion only x, y and z are range checked: w is rebuilt from the
other three components so the packed value stays on the unit sphere.
The two component variant is used for yaw only rotations where
just x and y are written. Both variants assert that every packed
value fits into a short before it is stored.
=============
*/
/*
=============
QuatToShort
=============
*/
static void QuatToShort( float *quat, short *iQuat ) {
	float q[4];
	float S;
	int iQ[4];
	int w, k;
	Vec4Copy( quat, q );
	if ( q[3] < 0 ) {
		q[0] = -q[0];
		q[1] = -q[1];
		q[2] = -q[2];
		q[3] = -q[3];
	}
	S = Vec4LengthSq( q );
	assert( S );
	S = 32767.0f / sqrt( S );

	for ( k = 0; k < 3; k++ ) {
		iQ[k] = (int)floor( S * q[k] + 0.5f );

		assert( iQ[k] == (short) iQ[k] );
		iQuat[k] = (short) iQ[k];
	}

	w = 32767 * 32767 - iQ[0] * iQ[0] - iQ[1] * iQ[1] - iQ[2] * iQ[2];
	if ( w > 0 ) iQ[3] = (int)floor( sqrt( (float)w ) + 0.5f );
	else iQ[3] = 0;

	assert( iQ[3] == (short) iQ[3] );
	iQuat[3] = (short) iQ[3];

}
/*
=============
QuatToShort2
=============
*/
static void QuatToShort2( float *quat, short *iQuat ) {
	float S;
	int iQ, i;
	S = quat[0] * quat[0] + quat[1] * quat[1];
	assert( S );
	S = 32767.0f / sqrt( S );

	for ( i = 0; i < 2; i++ ) {
		iQ = (int)floor( S * quat[i] + 0.5f );

		assert( iQ == (short) iQ );
		iQuat[i] = (short) iQ;
	}
}
/*
=============
Animation::WriteQuatXYZ
=============
*/
void Animation::WriteQuatXYZ( short *iQuat ) {
	short s[3];
	int i;
	s[0] = iQuat[0];
	s[1] = iQuat[1];
	s[2] = iQuat[2];
	if ( iQuat[3] < 0 ) {
		s[0] = -s[0];
		s[1] = -s[1];
		s[2] = -s[2];
	}
		SafeWrite( file, s, sizeof( s ) );
}
void Animation::WriteQuatZ( short *iQuat ) {
		unsigned short s;

		s = iQuat[0];
		if ( iQuat[1] < 0 ) {
			s = -s;
		}
		SafeWrite( file, &s, sizeof( s ) );
	}

// Notetracks are named animation events, such as footsteps or shell ejection.
// The export stores channels of names and frame numbers; the file stores
// one flat list ordered by frame. The count fits in a single byte.
// The channel and frame limits are checked when reading the export.
// Equal frames may fire together, so no stable ordering is needed.
/*
=============
CompareNoteTracks
=============
*/
static int CompareNoteTracks( const void *a, const void *b ) {
	return ( (const noteTrack_t *)a )->frameIndex - ( (const noteTrack_t *)b )->frameIndex;
}
// File layout: byte count, then each zero-terminated name and short frame index.
// The channel name is the event name the game script receives.
// Frame indices are relative to the first frame of the animation.

/*
=============
Animation::WriteNotetracks
=============
*/
void Animation::WriteNotetracks( bool bAdditive ) {
    noteTrack_t noteTracks[MAX_NOTETRACK];
    noteTrack_t *noteTrack;
    NotetrackChannel *channel;
    int totalNotetracks;
    int i, j;
    totalNotetracks = 0;
    for ( i = 0; i < numChannels; i++ ) {
        channel = &channels[i];
        for ( j = 0; j < channel->numFrames; j++ ) {
            assert( totalNotetracks < MAX_NOTETRACK );
            noteTrack = &noteTracks[totalNotetracks];
            strcpy( noteTrack->name, channel->name );
            noteTrack->frameIndex = channel->frames[j];
            if ( bAdditive )
                noteTrack->frameIndex--;
            if ( noteTrack->frameIndex < 0 )
                printf( "*** WARNING: ignoring notetrack '%s'. First frame of additive animation is not used in game.\n", channel->name );
            else
                totalNotetracks++;
        }
    }
    qsort( noteTracks, totalNotetracks, sizeof( noteTrack_t ), CompareNoteTracks );
    WriteByte( file, totalNotetracks );
    for ( i = 0; i < totalNotetracks; i++ ) {
        noteTrack = &noteTracks[i];
        SafeWrite( file, noteTrack->name, strlen( noteTrack->name ) + 1 );
        WriteUnsignedShort( file, noteTrack->frameIndex );
    }
}
// Writes the rotation of one bone for every frame. 
// A frame only needs to be stored if the rotation cannot be interpolated from
// its neighbours within the tolerance, so the frames are reduced to a list of
// keys.  Returns true if the keys only turn around the z axis; the loader gets
// a bit for that and the keys then take 2 bytes instead of 6.
//
// The rotations are first quantized to 16 bit (QuatToShort), because the file
// stores them that way and neighbouring frames are compared on the quantized
// values.  The tolerance is rotationThreshold, an angle in degrees, converted into
// the measure that QuatRatioEigenTrace returns.  _quatFrames is modified: the
// signs are flipped so that consecutive rotations are never on opposite sides.
//
/*
=============
Animation::WriteQuatFrames
=============
*/
bool Animation::WriteQuatFrames( float (*_quatFrames)[4], bool bKeepIdentity, int numloopframes ) {
	float tolerance;
	short (*_sQuatFrames)[4];
	short (*quatKeys)[4];
	short *key, *newKey, *cur;
	void *quatIndices;
	bool bByteIndices;
	unsigned short numQuatIndices;
	float quat[4];
	float frac;
	int frame, end, i;
	tolerance = AngleEigenTrace( rotationThreshold );
	_sQuatFrames = (short (*)[4])alloca( numloopframes * sizeof( short[4] ) );
	for ( i = 0; i < numloopframes; i++ ) {
		QuatToShort( _quatFrames[i], _sQuatFrames[i] );
		assert( _quatFrames[i][3] >= 0 );
		assert( _sQuatFrames[i][3] >= 0 );
	}

	// keep neighbouring rotations on the same hemisphere
	for ( i = 1; i < numloopframes; i++ ) {
		cur = _sQuatFrames[i];
		key = _sQuatFrames[i - 1];
		int dot = key[0] * cur[0] + key[1] * cur[1] + key[2] * cur[2] + key[3] * cur[3];
		if ( dot < 0 ) {
			// flip both the quantized and the float rotation
			cur[0] = -cur[0];
			cur[1] = -cur[1];
			cur[2] = -cur[2];
			cur[3] = -cur[3];
			float *fcur = _quatFrames[i];
			fcur[0] = -fcur[0];
			fcur[1] = -fcur[1];
			fcur[2] = -fcur[2];
			fcur[3] = -fcur[3];
			// (the float rotation is used for the interpolation error below)
		}
	}

	// Key reduction.  The keys are a list of frames; everything between two
	// neighbouring keys is rebuilt by the loader with a normalized linear
	// interpolation (nlerp) of the two rotations.
	//
	// Starting at a key, look for the farthest frame that can be the next key:
	// every frame in between has to be within the tolerance of the nlerp.
	// End keys must share a hemisphere to avoid the long interpolation.
	//
	// The first frame is always a key.  The index of every key is kept in a
	// separate list so that the loader knows which frames are keyed:
	//	quatKeys[]	the quantized key rotations
	//	quatIndices[]	their frame numbers
	//
	bByteIndices = numloopframes <= 256;
	if ( bByteIndices ) quatIndices = alloca( numloopframes );
	else quatIndices = alloca( numloopframes * 2 );
	quatKeys = (short (*)[4])alloca( numloopframes * sizeof( short[4] ) );

	numQuatIndices = 0;
	frame = 0;
	quatKeys[0][0] = _sQuatFrames[0][0];
	quatKeys[0][1] = _sQuatFrames[0][1];
	quatKeys[0][2] = _sQuatFrames[0][2];
	quatKeys[0][3] = _sQuatFrames[0][3];
	if ( bByteIndices ) {
		( (unsigned char *)quatIndices )[0] = 0;
	} else {
		( (unsigned short *)quatIndices )[0] = 0;
	}

	if ( frame < numloopframes - 1 ) {
		key = _sQuatFrames[0];
		do {
			// extend the segment while every frame inside it stays close to the interpolation
			for ( end = frame + 2; end < numloopframes; end++ ) {
				int dot = _sQuatFrames[end][0] * key[0];
				dot += _sQuatFrames[end][1] * key[1];
				dot += _sQuatFrames[end][2] * key[2];
				dot += _sQuatFrames[end][3] * key[3];
				if ( dot <= 0 ) {
					break;
				}
				for ( i = frame + 1; i < end; i++ ) {
					frac = (float)( i - frame ) / (float)( end - frame );
					quat[0] = _quatFrames[frame][0] + ( _quatFrames[end][0] - _quatFrames[frame][0] ) * frac;
					quat[1] = _quatFrames[frame][1] + ( _quatFrames[end][1] - _quatFrames[frame][1] ) * frac;
					quat[2] = _quatFrames[frame][2] + ( _quatFrames[end][2] - _quatFrames[frame][2] ) * frac;
					quat[3] = _quatFrames[frame][3] + ( _quatFrames[end][3] - _quatFrames[frame][3] ) * frac;
					Vec4Normalize( quat );
					if ( QuatRatioEigenTrace( quat, _quatFrames[i] ) >= tolerance ) {
						goto nextKey;
					}
				}
			}
nextKey:
			numQuatIndices++;
			frame = end - 1;
			newKey = quatKeys[numQuatIndices];

			key = _sQuatFrames[frame];
			newKey[0] = key[0];
			newKey[1] = key[1];
			newKey[2] = key[2];
			newKey[3] = key[3];
			if ( bByteIndices ) {
				( (unsigned char *)quatIndices )[numQuatIndices] = (unsigned char)frame;
			} else {
				( (unsigned short *)quatIndices )[numQuatIndices] = (unsigned short)frame;
			}
		} while ( frame < numloopframes - 1 );

	}

	if ( !bKeepIdentity ) {
		for ( i = 0; i <= numQuatIndices; i++ ) {
			short *q = quatKeys[i];
			if ( q[0] != 0 || q[1] != 0 || q[2] != 0 ) {
				break;
			}
		}
		if ( i > numQuatIndices ) {
			// no rotation at all
			WriteUnsignedShort( file, 0 );
			return true;
		}
	}

	if ( numQuatIndices == 0 ) {
		WriteUnsignedShort( file, 1 );
		if ( quatKeys[0][0] == 0 && quatKeys[0][1] == 0 ) {
			WriteQuatZ( &quatKeys[0][2] );
			return true;
		}
		WriteQuatXYZ( quatKeys[0] );
		return false;
	}
	if ( numQuatIndices == 1 && quatKeys[0][0] == quatKeys[1][0] && quatKeys[0][1] == quatKeys[1][1] &&
		 quatKeys[0][2] == quatKeys[1][2] && quatKeys[0][3] == quatKeys[1][3] ) {
		WriteUnsignedShort( file, 1 );
		if ( quatKeys[0][0] == 0 && quatKeys[0][1] == 0 ) {
			WriteQuatZ( &quatKeys[0][2] );
			return true;
		}
		WriteQuatXYZ( quatKeys[0] );
		return false;
	}
	{
		// File layout of the rotation of one bone:
		//
		// short: number of keys, 0 for no rotation.
		// When there are fewer keys than frames, the frame numbers follow:
		// a byte per key for short animations, otherwise a short per key.
		//
		// The keys follow their frame numbers.  If all the rotations are
		// around z, each key is a single short; otherwise it is short[3].
		// The w component is implied by the other three components.
		//
		// A single key never has a frame number.  The caller records the
		// rotation encoding in a bit field alongside the bone names.
		//
		// The reduction count excludes the first key; include it in the file.
		// Index data is omitted when every frame is still a key.
		numQuatIndices++;
		WriteUnsignedShort( file, numQuatIndices );
	assert( numQuatIndices <= numloopframes );
		if ( numQuatIndices < numloopframes ) {
			if ( bByteIndices ) {
				SafeWrite( file, quatIndices, numQuatIndices );
			} else {
				SafeWrite( file, quatIndices, numQuatIndices * 2 );
			}
		}
		bool bZOnly = true;
		for ( i = 0; i < numQuatIndices; i++ ) {
			if ( quatKeys[i][0] != 0 || quatKeys[i][1] != 0 ) {
				bZOnly = false;
			}
		}
		if ( !bZOnly ) {
			for ( i = 0; i < numQuatIndices; i++ )
				WriteQuatXYZ( quatKeys[i] );
		} else {
			for ( i = 0; i < numQuatIndices; i++ )
				WriteQuatZ( &quatKeys[i][2] );
			return true;
		}
	}
	return false;
}

// Same reduction for the translation of a bone.  Keys are dropped as long as
// the interpolated position stays within translationThreshold of the real one.
//
// Unlike the rotation there is no hemisphere test: a position can simply be
// interpolated linearly.  The distance is compared squared, so the tolerance
// is squared once up front.
//
// File layout of the translation of one bone:
//
//	short	number of keys, 0 if the bone never leaves the origin
//	then, only if there are keys on less frames than the animation has:
//		byte or short	frame number of every key (byte if numframes <= 256)
//	then float[3] for every key
//
// Two keys that are closer than the tolerance are merged into their average
// and written as a single key.

/*
=============
Animation::WriteTransFrames
=============
*/
struct TranslationBounds {
    float mins[3];
    float maxs[3];
    float size[3];
};

static void PackTranslationBytes( const TranslationBounds *bounds, const float *trans, unsigned char *packed )
{
    int i;
    for ( i = 0; i < 3; i++ ) {
        if ( bounds->size[i] )
            packed[i] = (unsigned char)((trans[i] - bounds->mins[i]) / bounds->size[i] * 255.0 + 0.5);
        else
            packed[i] = 0;
    }
}

static void UnpackTranslationBytes( const unsigned char *packed, const TranslationBounds *bounds, float *trans )
{
    int i;
    for ( i = 0; i < 3; i++ )
        trans[i] = packed[i] * bounds->size[i] * (1.0f / 255.0f) + bounds->mins[i];
}

static void PackTranslationShorts( const TranslationBounds *bounds, const float *trans, unsigned short *packed )
{
    int i;
    for ( i = 0; i < 3; i++ ) {
        if ( bounds->size[i] )
            packed[i] = (unsigned short)((trans[i] - bounds->mins[i]) / bounds->size[i] * 65535.0 + 0.5);
        else
            packed[i] = 0;
    }
}

static void UnpackTranslationShorts( const unsigned short *packed, const TranslationBounds *bounds, float *trans )
{
    int i;
    for ( i = 0; i < 3; i++ )
        trans[i] = packed[i] * bounds->size[i] * (1.0f / 65535.0f) + bounds->mins[i];
}

void Animation::WriteTransFrames( float (*trans)[3], int numloopframes )
{
    float toleranceSq;
    TranslationBounds bounds;
    void *transKeys;
    void *transIndices;
    bool bByteIndices, bByteTrans;
    unsigned short numTransIndices;
    unsigned short packed[3];
    float baseTrans[3], endTrans[3], interpolatedTrans[3], outTrans[3];
    float frac;
    int frame, end, i;

    toleranceSq = translationThreshold * translationThreshold;
    bByteIndices = numloopframes <= 256;
    if ( bByteIndices ) transIndices = alloca( numloopframes );
    else transIndices = alloca( numloopframes * 2 );

    Vec3Set( bounds.mins, FLT_MAX, FLT_MAX, FLT_MAX );
    Vec3Set( bounds.maxs, -FLT_MAX, -FLT_MAX, -FLT_MAX );
    for ( i = 0; i < numloopframes; i++ ) {
        bounds.mins[0] = I_fmin( bounds.mins[0], trans[i][0] );
        bounds.mins[1] = I_fmin( bounds.mins[1], trans[i][1] );
        bounds.mins[2] = I_fmin( bounds.mins[2], trans[i][2] );
        bounds.maxs[0] = I_fmax( bounds.maxs[0], trans[i][0] );
        bounds.maxs[1] = I_fmax( bounds.maxs[1], trans[i][1] );
        bounds.maxs[2] = I_fmax( bounds.maxs[2], trans[i][2] );
    }
    Vec3Sub( bounds.maxs, bounds.mins, bounds.size );
    bByteTrans = Vec3Length( bounds.size ) < translationThreshold * 255.0 * 2;
    if ( bByteTrans ) transKeys = alloca( numloopframes * 3 );
    else transKeys = alloca( numloopframes * 6 );

    numTransIndices = 0;
    frame = 0;
    if ( bByteIndices ) ((unsigned char *)transIndices)[0] = 0;
    else ((unsigned short *)transIndices)[0] = 0;
    if ( bByteTrans )
        PackTranslationBytes( &bounds, trans[0], (unsigned char *)transKeys );
    else
        PackTranslationShorts( &bounds, trans[0], (unsigned short *)transKeys );

    while ( frame < numloopframes - 1 ) {
        if ( bByteTrans ) {
            PackTranslationBytes( &bounds, trans[frame], (unsigned char *)packed );
            UnpackTranslationBytes( (unsigned char *)packed, &bounds, baseTrans );
        } else {
            PackTranslationShorts( &bounds, trans[frame], packed );
            UnpackTranslationShorts( packed, &bounds, baseTrans );
        }
        for ( end = frame + 2; end < numloopframes; end++ ) {
            if ( bByteTrans ) {
                PackTranslationBytes( &bounds, trans[end], (unsigned char *)packed );
                UnpackTranslationBytes( (unsigned char *)packed, &bounds, endTrans );
            } else {
                PackTranslationShorts( &bounds, trans[end], packed );
                UnpackTranslationShorts( packed, &bounds, endTrans );
            }
            for ( i = frame + 1; i < end; i++ ) {
                frac = (float)(i - frame) / (float)(end - frame);
                Vec3Lerp( baseTrans, endTrans, frac, interpolatedTrans );
                if ( Vec3DistanceSq( interpolatedTrans, trans[i] ) >= toleranceSq )
                    goto nextTransKey;
            }
        }
nextTransKey:
        numTransIndices++;
        frame = end - 1;
        if ( bByteIndices )
            ((unsigned char *)transIndices)[numTransIndices] = (unsigned char)frame;
        else
            ((unsigned short *)transIndices)[numTransIndices] = (unsigned short)frame;
        if ( bByteTrans )
            PackTranslationBytes( &bounds, trans[frame], (unsigned char *)transKeys + numTransIndices * 3 );
        else
            PackTranslationShorts( &bounds, trans[frame], (unsigned short *)transKeys + numTransIndices * 3 );
    }

    for ( i = 0; i <= numTransIndices; i++ ) {
        if ( bByteTrans )
            UnpackTranslationBytes( (unsigned char *)transKeys + i * 3, &bounds, outTrans );
        else
            UnpackTranslationShorts( (unsigned short *)transKeys + i * 3, &bounds, outTrans );
        if ( Vec3LengthSq( outTrans ) >= toleranceSq )
            break;
    }
    if ( i > numTransIndices ) {
        WriteUnsignedShort( file, 0 );
        return;
    }
    if ( numTransIndices == 0 || Vec3LengthSq( bounds.size ) < toleranceSq * 4.0 ) {
        WriteUnsignedShort( file, 1 );
        Vec3Add( bounds.mins, bounds.maxs, outTrans );
        Vec3Scale( outTrans, 0.5f, outTrans );
        SafeWrite( file, outTrans, sizeof( outTrans ) );
        return;
    }
    numTransIndices++;
    WriteUnsignedShort( file, numTransIndices );
    assert( numTransIndices <= numloopframes );
    if ( numTransIndices < numloopframes ) {
        if ( bByteIndices )
            SafeWrite( file, transIndices, numTransIndices );
        else
            SafeWrite( file, transIndices, numTransIndices * 2 );
    }
    WriteByte( file, bByteTrans );
    SafeWrite( file, bounds.mins, sizeof( bounds.mins ) );
    SafeWrite( file, bounds.size, sizeof( bounds.size ) );
    if ( bByteTrans )
        SafeWrite( file, transKeys, numTransIndices * 3 );
    else
        SafeWrite( file, transKeys, numTransIndices * 6 );
}

// Rotation around the z axis only: every frame is a (z, w) pair. 
// This is the cheap case for a bone that only turns about the vertical axis
// (doors, turrets, wheels).  Such a rotation is described by two numbers
// instead of four, so everything is done on pairs: the pairs are normalized
// and quantized like a full quaternion, but x and y are known to be zero.
// The reduction itself is the one of WriteQuatFrames; for the error measure
// the pair is widened to a real quaternion (0, 0, z, w) so that the same
// QuatRatioEigenTrace can be used.
//
// File layout of the rotation of one bone:
//
//	short	number of keys, 0 for "no rotation"
//	then, only if there are keys on less frames than the animation has:
//		byte or short	frame number of every key (byte if numframes <= 256)
//	then short z for every key (the sign is carried by w, which is dropped)
//
// The caller has already decided that the bone is z only.
/*
=============
Animation::WriteQuatFrames2D
=============
*/
void Animation::WriteQuatFrames2D( float (*_quatFrames)[2], int numloopframes ) {
	float tolerance;
	short (*_sQuatFrames)[2];
	short (*quatKeys)[2];
	short *key, *newKey;
	void *quatIndices;
	bool bByteIndices;
	unsigned short numQuatIndices;
	float quat2[2];
	float quatA[4], quatB[4];
	float frac;
	int frame, end, i;
	tolerance = AngleEigenTrace( rotationThreshold );
	_sQuatFrames = (short (*)[2])alloca( numloopframes * sizeof( short[2] ) );
	for ( i = 0; i < numloopframes; i++ ) {
		QuatToShort2( _quatFrames[i], _sQuatFrames[i] );
	}
	assert( _quatFrames[0][1] >= 0 );
	assert( _sQuatFrames[0][1] >= 0 );

	// keep neighbouring rotations on the same hemisphere
	for ( i = 1; i < numloopframes; i++ ) {
		short *cur = _sQuatFrames[i];
		short *prev = _sQuatFrames[i - 1];
		int dot = prev[0] * cur[0] + prev[1] * cur[1];
		if ( dot < 0 ) {
			cur[0] = -cur[0];
			cur[1] = -cur[1];
			float *fcur = _quatFrames[i];
			fcur[0] = -fcur[0];
			fcur[1] = -fcur[1];
		}
	}

	// Starting at a key, find the farthest possible next key such that each frame in
	// between stays within tolerance after interpolation and normalization.
	//
	// The first frame is always a key.  Per key the frame number and the
	// quantized pair are kept:
	//	numQuatIndices	number of keys, not counting the first one
	//	quatKeys[]	the quantized key pairs
	//	quatIndices[]	their frame numbers, bytes if numloopframes <= 256
	//
	// A key is accepted while the frames in between stay within the tolerance
	// and the dot product with the key is positive.  A negative dot product
	// can not happen after the sign fixup above, but a pair that is
	// perpendicular to the key (dot product of exactly zero) can, and then
	// the interpolation would pass through the zero vector.  Stop there.
	//
	// Measuring the error:
	//	quatA	the interpolated pair, as (0, 0, z, w)
	//	quatB	the real pair of the frame in between, as (0, 0, z, w)
	//	QuatRatioEigenTrace( quatA, quatB ) is compared with the tolerance.
	bByteIndices = numloopframes <= 256;
	if ( bByteIndices ) quatIndices = alloca( numloopframes );
	else quatIndices = alloca( numloopframes * 2 );
	quatKeys = (short (*)[2])alloca( numloopframes * sizeof( short[2] ) );

	numQuatIndices = 0;
	frame = 0;
	newKey = quatKeys[0];
	newKey[0] = _sQuatFrames[0][0];
	newKey[1] = _sQuatFrames[0][1];
	if ( bByteIndices ) {
		( (unsigned char *)quatIndices )[0] = 0;
	} else {
		( (unsigned short *)quatIndices )[0] = 0;
	}

	// The first frame is already a key; reduce only if another frame exists.
	if ( frame < numloopframes - 1 ) {
		key = _sQuatFrames[0];
		do {
			for ( end = frame + 2; end < numloopframes; end++ ) {
				if ( _sQuatFrames[end][0] * key[0] + _sQuatFrames[end][1] * key[1] <= 0 ) {
					break;
				}
				for ( i = frame + 1; i < end; i++ ) {
					frac = (float)( i - frame ) / (float)( end - frame );
					quat2[0] = _quatFrames[frame][0] + ( _quatFrames[end][0] - _quatFrames[frame][0] ) * frac;
					quat2[1] = _quatFrames[frame][1] + ( _quatFrames[end][1] - _quatFrames[frame][1] ) * frac;
					Vec2Normalize( quat2 );
					quatA[0] = 0;
					quatA[1] = 0;
					Vec2Copy( quat2, &quatA[2] );
					// the frame in between, widened the same way
					quatB[0] = 0;
					quatB[1] = 0;
					quatB[2] = _quatFrames[i][0];
					quatB[3] = _quatFrames[i][1];
					if ( QuatRatioEigenTrace( quatA, quatB ) >= tolerance ) {
						goto nextKey;
					}
				}
			}
	nextKey:
			numQuatIndices++;
			frame = end - 1;
			newKey = quatKeys[numQuatIndices];

			key = _sQuatFrames[frame];
			newKey[0] = key[0];
			newKey[1] = key[1];
			if ( bByteIndices ) {
				( (unsigned char *)quatIndices )[numQuatIndices] = (unsigned char)frame;
			} else {
				( (unsigned short *)quatIndices )[numQuatIndices] = (unsigned short)frame;
			}
		} while ( frame < numloopframes - 1 );
	}

	for ( i = 0; i <= numQuatIndices; i++ ) {
		if ( quatKeys[i][0] != 0 ) {
			break;
		}
	}
	if ( i > numQuatIndices ) {
		WriteUnsignedShort( file, 0 );
		return;
	}

	if ( numQuatIndices == 0 ) {
		WriteUnsignedShort( file, 1 );
		WriteQuatZ( quatKeys[0] );
		return;
	}

	if ( numQuatIndices == 1 && quatKeys[0][0] == quatKeys[1][0] && quatKeys[0][1] == quatKeys[1][1] ) {
		WriteUnsignedShort( file, numQuatIndices );
		WriteQuatZ( quatKeys[0] );
		return;
	}

	// Every key is written as a single short.  A rotation around z is
	// (0, 0, sin(a/2), cos(a/2)); with w dropped and its sign folded
	// into z, one short per key is all the loader needs.
	//
	// The count includes the first key, which is not in numQuatIndices yet.
	// (A bone with exactly one key is handled above and never gets here.)
	numQuatIndices++;
	WriteUnsignedShort( file, numQuatIndices );
	assert( numQuatIndices <= numloopframes );
	if ( numQuatIndices < numloopframes ) {
		if ( bByteIndices ) {
			SafeWrite( file, quatIndices, numQuatIndices );
		} else {
			SafeWrite( file, quatIndices, numQuatIndices * 2 );
		}
	}
	for ( i = 0; i < numQuatIndices; i++ ) {
		WriteQuatZ( quatKeys[i] );
	}
}

// Writes an XANIM file.
//
// The .gdf selects the animation type:
//	2	delta: one root's translation and z rotation relative to a node
//	1	relative: like absolute, but the root bone is skipped
//	0	absolute: every bone in the export
//
// File layout:
//
//	short	version (17)
//	short	number of frames
//	short	number of animated bones, not counting the skipped root
//	byte	flags: 1 = looping, 2 = delta
//	byte	animation type
//	short	frame rate
//	delta only:
//		the z rotation of the root for every frame (WriteQuatFrames2D)
//		the translation of the root for every frame (WriteTransFrames)
//	if there are animated bones:
//		bit field, one bit per bone:  the first key of the bone points the
//			other way than the rotation of the bind pose
//		bit field, one bit per bone:  the rotation is around z only
//		the names of the bones, zero terminated
//		per bone the rotation (WriteQuatFrames) and the translation
//			(WriteTransFrames) of every frame
//	the notetracks (WriteNotetracks)
//
// The file omits the repeated last frame of a looping animation.
//
// baseFrames is the bind pose; rotations optionally overrides individual bones.
//

/*
=============
Animation::WriteAnimation
=============
*/

void Animation::BuildBoneFrames( int boneIndex, float (*quatFrames)[4], float (*transFrames)[3], BoneFrame *baseFrames ) {
    Bone *bone = &model.bones[boneIndex];
    int parentIndex = bone->parent;
    float matP[4][3];
    float matC[3][3];
    float negOffset[3];
    BoneFrame *bfCurrent, *bfParent;
    int frame;

    for ( frame = 0; frame < model.numframes; frame++ ) {
        bfCurrent = &model.frames[frame].bones[boneIndex];
        if ( parentIndex >= 0 ) {
            assert( parentIndex < boneIndex );
            bfParent = &model.frames[frame].bones[parentIndex];
        } else {
            bfParent = &baseFrames[bone->fileIndex];
        }
        MatrixTranspose( bfParent->axis, matP );
        Vec3Scale( bfParent->offset, -1.0f, negOffset );
        MatrixTransformVector( negOffset, matP, matP[3] );
        MatrixTransformVector43( bfCurrent->offset, matP, transFrames[frame] );
        MatrixMultiply( bfCurrent->axis, matP, matC );
        MatrixToQuat( matC, quatFrames[frame] );
    }
}

void Animation::BuildAdditiveBoneFrames( int boneIndex, float (*quatFrames)[4], float (*transFrames)[3], BoneFrame *baseFrames ) {
    Bone *bone = &model.bones[boneIndex];
    int parentIndex = bone->parent;
    BoneFrame *bfCurrent, *bfParent;
    float matInvBase[4][3];
    float matBaseParent[4][3];
    float matBase[4][3];
    float matCurrent[4][3];
    float matInvParent[4][3];
    float matRelative[4][3];
    float matDelta[4][3];
    float matBaseTranspose[3][3];
    float negOffset[3];
    int frame;

    bfCurrent = &model.frames[0].bones[boneIndex];
    MatrixTranspose( bfCurrent->axis, matInvBase );
    negOffset[0] = bfCurrent->offset[0] * -1;
    negOffset[1] = bfCurrent->offset[1] * -1;
    negOffset[2] = bfCurrent->offset[2] * -1;
    MatrixTransformVector( negOffset, matInvBase, matInvBase[3] );
    assert( parentIndex < boneIndex );
    if ( parentIndex >= 0 ) {
        bfParent = &model.frames[0].bones[parentIndex];
    } else {
        bfParent = &baseFrames[bone->fileIndex];
    }
    memcpy( matBaseParent, bfParent->axis, sizeof( bfParent->axis ) );
    VectorCopy( bfParent->offset, matBaseParent[3] );
    MatrixMultiply43( matBaseParent, matInvBase, matBase );
    assert( model.numframes > 1 );
    for ( frame = 1; frame < model.numframes; frame++ ) {
        bfCurrent = &model.frames[frame].bones[boneIndex];
        memcpy( matCurrent, bfCurrent->axis, sizeof( bfCurrent->axis ) );
        VectorCopy( bfCurrent->offset, matCurrent[3] );
        if ( parentIndex >= 0 ) {
            bfParent = &model.frames[frame].bones[parentIndex];
        } else {
            bfParent = &baseFrames[bone->fileIndex];
        }
        MatrixTranspose( bfParent->axis, matInvParent );
        negOffset[0] = bfParent->offset[0] * -1;
        negOffset[1] = bfParent->offset[1] * -1;
        negOffset[2] = bfParent->offset[2] * -1;
        MatrixTransformVector( negOffset, matInvParent, matInvParent[3] );
        MatrixMultiply43( matCurrent, matInvParent, matRelative );
        MatrixMultiply43( matRelative, matBase, matDelta );
        MatrixTranspose( matBase, matBaseTranspose );
        MatrixTransformVector( matDelta[3], matBaseTranspose, transFrames[frame - 1] );
        MatrixToQuat( matDelta, quatFrames[frame - 1] );
    }
}

void Animation::SubtractBaseTranslations( int boneIndex, float (*transFrames)[3], BoneFrame *baseFrames ) {
    Bone *bone = &model.bones[boneIndex];
    BoneFrame *bfCurrent = &baseFrames[bone->fileIndex];
    BoneFrame *bfParent = &baseFrames[model.bones[bone->parent].fileIndex];
    float matP[4][3];
    float negOffset[3];
    float baseOffset[3];
    int frame;

    MatrixTranspose( bfParent->axis, matP );
    Vec3Scale( bfParent->offset, -1.0f, negOffset );
    MatrixTransformVector( negOffset, matP, matP[3] );
    MatrixTransformVector43( bfCurrent->offset, matP, baseOffset );
    for ( frame = 0; frame < model.numframes; frame++ ) {
        Vec3Sub( transFrames[frame], baseOffset, transFrames[frame] );
    }
}

/*
=============
Animation::WriteAnimation
=============
*/
void Animation::WriteAnimation( const char *filename, int type, BoneFrame *baseFrames, const BoneRotation *rotations ) {
    char msg[2048];
    float q[4];
    float matP[4][3];
    float matC[3][3];
    float negOffset[3];
    short sQuat[4];
    float (*quatFrames)[4];
    float (*transFrames)[3];
    float (*zQuatFrames)[2];
    unsigned char *rotationBits;
    unsigned char *flagBits;
    const BoneRotation *rotation;
    BoneFrame *bfCurrent, *bfParent;
    Bone *bone;
    unsigned char flags;
    bool bDelta, bSkipRoot, bAdditive, bFlag;
    int rootIndex, firstBone, numRoots, numAnimBones, numframes, numloopframes;
    int numBitBytes, filePos, endPos, parentIndex, bitIndex;
    int i;

    bDelta = type == 2;
    bSkipRoot = type == 2 || type == 1 || type == 6;
    bAdditive = type == 6;
    flags = 0;
    if ( bLoop ) {
        flags = 1;
    }
    if ( bDelta ) {
        flags |= 2;
    } else if ( model.nodePart != -1 ) {
        Error( "cannot specify node if type is not delta." );
    }

    numframes = model.numframes;
    if ( numframes == 0 ) {
        Error( "xanim '%s' has 0 frames.", filename );
    }
    if ( bAdditive ) {
        numframes--;
        if ( numframes == 0 ) {
            Error( "Additive xanim '%s' has only 1 frame.", filename );
        }
    }
    if ( bLoop && numframes > 1 ) {
        numframes--;
    }
    assertWithInt( numframes > 0, numframes );
    if ( bLoop ) {
        numloopframes = numframes + 1;
    } else {
        numloopframes = numframes;
    }

    rootIndex = -1;
    if ( bSkipRoot ) {
        numRoots = 0;
        for ( i = 0; i < model.numbones; i++ ) {
            if ( model.bones[i].used ) {
                if ( model.bones[i].parent < 0 ) {
                    rootIndex = i;
                    numRoots++;
                } else if ( model.bones[i].stabilizer && model.bones[model.bones[i].parent].parent < 0 ) {
                    rootIndex = i;
                    numRoots++;
                }
            }
        }
        if ( bDelta && numRoots != 1 ) {
            sprintf( msg, "Not exactly one root bone for xanim '%s' with delta:\n", filename );
            for ( i = 0; i < model.numbones; i++ ) {
                if ( model.bones[i].used && model.bones[i].parent < 0 ) {
                    strcat( msg, model.bones[i].name );
                    strcat( msg, "\n" );
                }
            }
            Error( msg );
        }
        firstBone = rootIndex + 1;
    } else {
        firstBone = 0;
    }
    numAnimBones = 0;
    for ( i = firstBone; i < model.numbones; i++ ) {
        if ( model.bones[i].used ) {
            numAnimBones++;
        }
    }

    file = SafeOpenWrite( filename );
    WriteUnsignedShort( file, 17 );
    WriteUnsignedShort( file, numframes );
    WriteUnsignedShort( file, numAnimBones );
    WriteByte( file, flags );
    WriteByte( file, type );
    WriteUnsignedShort( file, model.framerate );

    quatFrames = (float (*)[4])alloca( numloopframes * sizeof( float[4] ) );
    transFrames = (float (*)[3])alloca( numloopframes * sizeof( float[3] ) );
    zQuatFrames = (float (*)[2])alloca( numloopframes * sizeof( float[2] ) );
    if ( bDelta ) {
        assert( !bAdditive );
        assert( bSkipRoot );
        assert( rootIndex >= 0 );
        bone = &model.bones[rootIndex];
        if ( !bone->used ) {
            fclose( file );
            Error( "Part '%s' was not animated.", bone->name );
        }
        assert( bone->parent == -1 );
        if ( model.nodePart == -1 ) {
            bfCurrent = &model.frames[0].bones[rootIndex];
            MatrixTranspose( bfCurrent->axis, matP );
            Vec3Scale( bfCurrent->offset, -1.0f, negOffset );
            MatrixTransformVector( negOffset, matP, matP[3] );
        }
        for ( i = 0; i < model.numframes; i++ ) {
            if ( model.nodePart != -1 ) {
                bfCurrent = &model.nodeFrames[i];
                MatrixTranspose( bfCurrent->axis, matP );
                Vec3Scale( bfCurrent->offset, -1.0f, negOffset );
                MatrixTransformVector( negOffset, matP, matP[3] );
            }
            bfCurrent = &model.frames[i].bones[rootIndex];
            MatrixMultiply( bfCurrent->axis, matP, matC );
            MatrixTransformVector43( bfCurrent->offset, matP, transFrames[i] );
            MatrixToQuat( matC, q );
            if ( ( q[0] * q[0] + q[1] * q[1] ) >= ( q[2] * q[2] + q[3] * q[3] ) * 0.001f ) {
                fclose( file );
                Error( "xanim '%s' has bad angle delta on frame %d", filename, model.frames[i].number );
            }
            zQuatFrames[i][0] = q[2];
            zQuatFrames[i][1] = q[3];
        }
        if ( bLoop ) {
            Vec2Copy( zQuatFrames[0], zQuatFrames[numframes] );
        }
        assert( model.numframes <= numloopframes );
        if ( model.numframes < numloopframes ) {
            assertWithInt( model.numframes == 1, model.numframes );
            assertWithInt( numloopframes == 2, numloopframes );
            assert( bLoop );
            Vec3Copy( transFrames[0], transFrames[1] );
        }
        WriteQuatFrames2D( zQuatFrames, numloopframes );
        WriteTransFrames( transFrames, numloopframes );
    }

    if ( numAnimBones ) {
        numBitBytes = ( ( numAnimBones - 1 ) >> 3 ) + 1;
        rotationBits = (unsigned char *)alloca( numBitBytes );
        memset( rotationBits, 0, numBitBytes );
        flagBits = (unsigned char *)alloca( numBitBytes );
        memset( flagBits, 0, numBitBytes );
        filePos = ftell( file );
        SafeWrite( file, rotationBits, numBitBytes );
        SafeWrite( file, flagBits, numBitBytes );

        for ( i = firstBone; i < model.numbones; i++ ) {
            bone = &model.bones[i];
            if ( bone->used ) {
                SafeWrite( file, bone->name, strlen( bone->name ) + 1 );
            }
        }

        bitIndex = 0;
        for ( i = firstBone; i < model.numbones; i++ ) {
            bone = &model.bones[i];
            if ( !bone->used ) {
                continue;
            }
            parentIndex = bone->parent;
            while ( parentIndex >= 0 && !model.bones[parentIndex].used ) {
                parentIndex = model.bones[parentIndex].parent;
            }

            for ( rotation = rotations; rotation; rotation++ ) {
                if ( !_stricmp( bone->name, rotation->name.c_str() ) ) {
                    break;
                }
                if ( !rotation->more ) {
                    rotation = 0;
                    break;
                }
            }
            if ( rotation ) {
                q[0] = rotation->quat[0];
                q[1] = rotation->quat[1];
                q[2] = rotation->quat[2];
                q[3] = rotation->quat[3];
            } else {
                bfCurrent = &baseFrames[bone->fileIndex];
                int baseParent = ( parentIndex >= 0 ) ? model.bones[parentIndex].fileIndex : bone->fileIndex;
                bfParent = &baseFrames[baseParent];
                MatrixTranspose( bfParent->axis, matP );
                MatrixMultiply( bfCurrent->axis, matP, matC );
                MatrixToQuat( matC, q );
            }

            if ( bAdditive ) {
                BuildAdditiveBoneFrames( i, quatFrames, transFrames, baseFrames );
            } else {
                BuildBoneFrames( i, quatFrames, transFrames, baseFrames );
            }
            if ( bLoop ) {
                Vec4Copy( quatFrames[0], quatFrames[numframes] );
            }
            if ( bAdditive ) {
                bFlag = false;
            } else {
                QuatToShort( quatFrames[0], sQuat );
                bFlag = sQuat[0] * q[0] + sQuat[1] * q[1] + sQuat[2] * q[2] + sQuat[3] * q[3] < 0;
                if ( bFlag ) {
                    rotationBits[bitIndex >> 3] |= 1 << ( bitIndex & 7 );
                }
                if ( bone->writeOffset && parentIndex >= 0 ) {
                    SubtractBaseTranslations( i, transFrames, baseFrames );
                }
            }
            if ( bLoop ) {
                Vec3Copy( transFrames[0], transFrames[numframes] );
            }
            if ( WriteQuatFrames( quatFrames, bFlag, numloopframes ) ) {
                flagBits[bitIndex >> 3] |= 1 << ( bitIndex & 7 );
            }
            WriteTransFrames( transFrames, numloopframes );
            bitIndex++;
        }

        endPos = ftell( file );
        fseek( file, filePos, SEEK_SET );
        SafeWrite( file, rotationBits, numBitBytes );
        SafeWrite( file, flagBits, numBitBytes );
        fseek( file, endPos, SEEK_SET );
    }
    WriteNotetracks( bAdditive );
    fclose( file );
}
