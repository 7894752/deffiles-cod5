/*
===========================================================================
Call of Duty: World at War converter tools.

Growable output buffer and pointer fixups.
===========================================================================
*/

#ifndef FILEBUFFER_H
#define FILEBUFFER_H

#include <stdio.h>

#include "../shared/threadlocal.h"

#define FILEBUFFER_GROW_SIZE	0x2000
#define MAX_FILEBUFFER_FIXUPS	4096

struct FileBufferFixup
{
	const void *pointer;
	int offset;
};

struct FileBuffer
{
	bool bigEndian;
	int sizeUsed;
	int sizeLimit;
	char *data;
	int fixupCount;
	FileBufferFixup fixups[MAX_FILEBUFFER_FIXUPS];
};

extern CriticalSection fileCriticalSection;

void FileBuffer_Init( FileBuffer *fbuf );
void FileBuffer_Free( FileBuffer *fbuf );
void FileBuffer_Clear( FileBuffer *fbuf );
void FileBuffer_AppendData( FileBuffer *fbuf, const void *data, int dataSize );
void FileBuffer_WriteByte( FileBuffer *fbuf, unsigned char value );
void FileBuffer_WriteShort( FileBuffer *fbuf, short value );
void FileBuffer_WriteLong( FileBuffer *fbuf, int value );
void FileBuffer_WriteFloat( FileBuffer *fbuf, float value );
void FileBuffer_WriteFloats( FileBuffer *fbuf, const float *values, int channelCount );
void FileBuffer_WriteString( FileBuffer *fbuf, const char *string );
void FileBuffer_WritePointer( FileBuffer *fbuf, const void *pointer );
void FileBuffer_ResolvePointer( FileBuffer *fbuf, const void *pointer );
void FileBuffer_WriteToFile( FileBuffer *fbuf, const char *filename, FILE *fp );

void FileBuffer_WriteToFile( FileBuffer *fbuf, const char *filename );

#endif
