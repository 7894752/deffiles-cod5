/*
===========================================================================
Call of Duty: World at War converter tools.

Converter profiling utilities (converters/material/profile.cpp).
===========================================================================
*/
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../shared/vc8/assertive.h"

static const char *s_profileNames[] = {
	"PROF_TOTAL",
	"PROF_PREPROCESS",
	"PROF_COMPILE",
	"PROF_WRITE_MATERIAL",
	"PROF_IMAGE_LOAD",
	"PROF_CONVERT",
	"PROF_IMAGE_LOAD_CACHE_FILE",
	"PROF_WRITE_REQUIRED_IMAGES",
	"PROF_ASSEMBLE_SOURCE_TEXT",
	"PROF_IMAGE_SAVE_CACHE_FILE",
	"PROF_IMAGE_FREE_ALL",
	"PROF_EXTERNAL",
	"PROF_PARSE_SINGLE_TECHNIQUE",
	"PROF_DX9_PASS",
	"PROF_OGL_PASS",
	"PROF_OGL_WRITE_MATERIAL",
	"PROF_COPY_SOURCE_FILE",
	"PROF_DX9_STAGE",
	"PROF_PARSE_GET_TOKEN",
	"PROF_UPDATE_TARGET_FILE_TIME",
	"PROF_IMAGE_MAP_SOURCE",
	"PROF_IMAGE_SAVE_SOURCE",
	"PROF_PICK_COMPRESSED_SAVE_FORMAT",
	"PROF_PICK_UNCOMPRESSED_SAVE_FORMAT",
	"PROF_IMAGE_SAVE_TARGET_INFO",
	"PROF_IMAGE_TARGET_STILL_VALID",
	"PROF_IMAGE_OPEN_FILE_TO_SAVE",
	"PROF_IMAGE_SAVE",
	"PROF_IMAGE_PERFORM_COMPOSITE",
	"PROF_EVAL_SOLVE",
	"PROF_ASSEMBLE_FILENAME",
	"PROF_DX9_CACHED_COMPILE_FOR_TARGET",
	"PROF_D3DX_COMPILE_SHADER",
	"PROF_D3DX_ASSEMBLE_SHADER",
	"PROF_DX9_COMPILE_FOR_TARGET",
	"PROF_PARSE_CODE_CONSTANT_SOURCE",
	"PROF_DX_PARSE_SAMPLER",
	"PROF_DX_COMPOSITE_TEX_SPEC",
	"PROF_DX_COMPOSITE_TEX_LIST",
	"PROF_DX9_PARSE_CONSTANT_SOURCE",
	"PROF_DX_TEXTURE_FUNCTION",
	"PROF_DX9_PARSE_SHADER_ARGS",
	"PROF_DX9_PARSE_SHADER",
	"PROF_EMIT_STRING_REFERENCE",
	"PROF_EVAL_PREPROCESSOR_CONDITION",
	"PROF_EVAL_PREPROCESSOR_IFDEF",
	"PROF_EVAL_PREPROCESSOR_INCLUDE",
	"PROF_EVAL_PREPROCESSOR_DEFINE",
	"PROF_EVAL_PREPROCESSOR_UNDEFINE",
	"PROF_EVAL_PREPROCESSOR_LOOP",
	"PROF_EVAL_PREPROCESSOR_ENDLOOP",
	"PROF_IMAGE_FIND_EXISTING",
	"PROF_IMAGE_LOAD_INTERNAL",
	"PROF_IMAGE_LOAD_CACHE_FILE_OPEN",
	"PROF_IMAGE_LOAD_CACHE_FILE_READ_AND_CLOSE",
	"PROF_PARSE_UNGET",
	"PROF_FIND_CACHED_TEMPLATE",
	"PROF_FIND_CACHED_TEMPLATE_OPEN",
	"PROF_FIND_CACHED_TEMPLATE_READ_CLOSE",
	"PROF_TRANSLATE_AND_EMIT_STRING",
	"PROF_EVAL_REPLACE_LABELS",
	"PROF_IMAGE_ALLOC",
	"PROF_IMAGE_GENERATE_MIPMAPS",
	"PROF_IMAGE_LOAD_TEXTURE",
	"PROF_CUBE_MAP_FLIP",
	"PROF_IMAGE_SAVE_BITMAP",
	"PROF_IMAGE_SAVE_DXTC",
	"PROF_IMAGE_COMPRESS_DXTC",
	"PROF_NV_DXT_COMPRESS",
};

#define PROF_COUNT (sizeof(s_profileNames) / sizeof(s_profileNames[0]))
#define PROF_DEPTH 16

struct ProfileRecord
{
	__int64 startCycles;
	__int64 totalCycles;
	__int64 selfCycles;
	int index;
	int hitCount;
};

// Profiler timing records and call stack.
struct ProfileGlobals
{
	int stack[PROF_DEPTH];
	DWORD startTime;
	int totalTime;
	ProfileRecord records[PROF_COUNT];
};

struct ProfileDepthState
{
	int depth;
	__int64 pauseCycles;
};

static ProfileGlobals s_profile;
static ProfileDepthState s_profileDepth;
#define g_prof_stack (s_profile.stack)
#define s_profileStartTime (s_profile.startTime)
#define s_profileTotalTime (s_profile.totalTime)
#define s_profileRecords (s_profile.records)
#define g_prof_depth (s_profileDepth.depth)

/*
=============
Profile_Compare
=============
*/
static int __cdecl Profile_Compare( const void *a, const void *b )
{
	const ProfileRecord *pa = (const ProfileRecord *)a;
	const ProfileRecord *pb = (const ProfileRecord *)b;
	return pa->selfCycles >= pb->selfCycles ? 1 : -1;
}

/*
=============
Profile_WriteToFile
=============
*/
static void Profile_WriteToFile( FILE *f )
{
	ProfileRecord sorted[PROF_COUNT];
	__int64 totalCycles;
	int i;

	fprintf( f, "profile:\nname,self,total,hit count,avg self,avg total\n" );
	totalCycles = s_profileRecords[0].totalCycles;
	memcpy( sorted, s_profileRecords, sizeof( sorted ) );
	qsort( sorted, PROF_COUNT, sizeof( ProfileRecord ), Profile_Compare );
	for ( i = 0; i < (int)PROF_COUNT; i++ )
	{
		float selfSec = (float)(sorted[i].selfCycles * 0.001f * (float)s_profileTotalTime / (float)totalCycles);
		float totalSec = (float)(sorted[i].totalCycles * 0.001f * (float)s_profileTotalTime / (float)totalCycles);
		int hits = sorted[i].hitCount;
		float avgSelf = selfSec / (float)hits;
		float avgTotal = totalSec / (float)hits;
		fprintf( f, "%s, %6.3f, %6.3f, %i, %6.3f, %6.3f\n",
			s_profileNames[sorted[i].index],
			(double)selfSec, (double)totalSec,
			hits,
			(double)avgSelf, (double)avgTotal );
	}
	fprintf( f, "total, %6.3f\n", (double)s_profileTotalTime * 0.001f );
}

/*
=============
Profile_Dump
=============
*/
void Profile_Dump()
{
	FILE *f;

	Profile_WriteToFile( stdout );
	f = fopen( "material converter profile output.csv", "w" );
	if ( f )
	{
		Profile_WriteToFile( f );
		fclose( f );
	}
	else
	{
		printf( "Couldn't save material converter profile output!\n" );
	}
}

/*
=============
Profile_ReadCycles
=============
*/
static __int64 Profile_ReadCycles()
{
	unsigned int lowPart, highPart;
	__asm
	{
		push eax
		push edx
		rdtsc
		mov lowPart, eax
		mov highPart, edx
		pop edx
		pop eax
	}
	return (__int64)highPart * 0x100000000I64 + lowPart;
}

/*
=============
Profile_Begin
=============
*/
void Profile_Begin( int profIdx )
{
	assert( g_prof_depth < PROF_DEPTH );
	g_prof_stack[g_prof_depth++] = profIdx;
	s_profileRecords[profIdx].startCycles = Profile_ReadCycles();
	s_profileRecords[profIdx].hitCount++;
}

/*
=============
Profile_End
=============
*/
void Profile_End()
{
	__int64 cycles = Profile_ReadCycles();
	assert( g_prof_depth > 0 );
	int profIdx = g_prof_stack[--g_prof_depth];
	__int64 delta = cycles - s_profileRecords[profIdx].startCycles;
	s_profileRecords[profIdx].totalCycles += delta;
	s_profileRecords[profIdx].selfCycles += delta;
	if ( g_prof_depth )
	{
		int parent = g_prof_stack[g_prof_depth - 1];
		s_profileRecords[parent].selfCycles -= delta;
	}
}

/*
=============
Profile_Reset
=============
*/
void Profile_Reset()
{
	memset( s_profileRecords, 0, sizeof( s_profileRecords ) );
	g_prof_depth = 0;
	for ( int i = 0; i < (int)PROF_COUNT; i++ )
		s_profileRecords[i].index = i;
	s_profileTotalTime = 0;
	s_profileStartTime = timeGetTime();
	Profile_Begin( 0 );
}

/*
=============
Profile_Finish
=============
*/
void Profile_Finish()
{
	Profile_End();
	assert( !g_prof_depth );
	s_profileTotalTime += timeGetTime() - s_profileStartTime;
}
