/*
===========================================================================
Call of Duty: World at War converter tools.

Growable output buffer and pointer fixups.
===========================================================================
*/

#include <string>
#include <string.h>

#include "../shared/vc8/assertive.h"
#include "../shared/utils.h"
#include "../shared/format_limits.h"
#include "exceptions.h"
#include "filebuffer.h"

CriticalSection fileCriticalSection;

/*
=============
FileBuffer_Init
=============
*/
void FileBuffer_Init( FileBuffer *fbuf )
{
	assert( fbuf );

	fbuf->fixupCount = 0;
	fbuf->bigEndian = false;
	fbuf->sizeLimit = 0;
	fbuf->sizeUsed = 0;
	fbuf->data = NULL;
}

/*
=============
FileBuffer_Free
=============
*/
void FileBuffer_Free( FileBuffer *fbuf )
{
	delete[] fbuf->data;
	fbuf->data = NULL;
}

/*
=============
FileBuffer_Clear
=============
*/
void FileBuffer_Clear( FileBuffer *fbuf )
{
	assert( fbuf->fixupCount == 0 );
	fbuf->sizeUsed = 0;
}

/*
=============
FileBuffer_Copy
=============
*/
// Dead-code reconstruction (not original source)
void FileBuffer_Copy( FileBuffer *dest, const FileBuffer *src )
{
	FileBuffer_Clear( dest );
	dest->bigEndian = src->bigEndian;
	FileBuffer_AppendData( dest, src->data, src->sizeUsed );
}

/*
=============
FileBuffer_Grow
=============
*/
static void FileBuffer_Grow( FileBuffer *fbuf, int sizeToAdd )
{
	int sizeNeeded;
	int sizeTotal;

	assert( fbuf );

	sizeNeeded = fbuf->sizeUsed + sizeToAdd;
	if ( sizeNeeded <= fbuf->sizeLimit )
		return;

	sizeTotal = sizeNeeded + FILEBUFFER_GROW_SIZE - 1;
	sizeTotal &= ~( FILEBUFFER_GROW_SIZE - 1 );
	sanityCheck( sizeTotal > 0 );
	sanityCheck( sizeTotal >= fbuf->sizeUsed + sizeToAdd );

	char *newData = new char[sizeTotal];
	if ( !newData )
		throw Exception( va( "Out of memory; can't alloc %i bytes to grow buffer from %i bytes", sizeTotal, fbuf->sizeLimit ) );

	if ( fbuf->data )
	{
		memcpy( newData, fbuf->data, fbuf->sizeUsed );
		delete[] fbuf->data;
	}

	fbuf->sizeLimit = sizeTotal;
	fbuf->data = newData;
}

/*
=============
FileBuffer_AppendData
=============
*/
void FileBuffer_AppendData( FileBuffer *fbuf, const void *data, int dataSize )
{
	assert( fbuf );

	FileBuffer_Grow( fbuf, dataSize );
	sanityCheck( fbuf->data );
	sanityCheck( fbuf->sizeLimit >= fbuf->sizeUsed + dataSize );

	memcpy( fbuf->data + fbuf->sizeUsed, data, dataSize );
	fbuf->sizeUsed += dataSize;
}

/*
=============
FileBuffer_WriteByte
=============
*/
void FileBuffer_WriteByte( FileBuffer *fbuf, unsigned char value )
{
	FileBuffer_AppendData( fbuf, &value, sizeof( value ) );
}

/*
=============
FileBuffer_WriteShort
=============
*/
void FileBuffer_WriteShort( FileBuffer *fbuf, short value )
{
	unsigned char bytes[2];

	assert( fbuf );
	assert( (fbuf->sizeUsed & 1) == 0 );

	if ( fbuf->bigEndian )
	{
		bytes[0] = (unsigned char)( value >> 8 );
		bytes[1] = (unsigned char)value;
	}
	else
	{
		bytes[0] = (unsigned char)value;
		bytes[1] = (unsigned char)( value >> 8 );
	}

	FileBuffer_AppendData( fbuf, bytes, sizeof( bytes ) );
}

/*
=============
FileBuffer_WriteLong
=============
*/
void FileBuffer_WriteLong( FileBuffer *fbuf, int value )
{
	unsigned char bytes[4];

	assert( fbuf );
	assert( (fbuf->sizeUsed & 3) == 0 );

	if ( fbuf->bigEndian )
	{
		bytes[0] = (unsigned char)( value >> 24 );
		bytes[1] = (unsigned char)( value >> 16 );
		bytes[2] = (unsigned char)( value >> 8 );
		bytes[3] = (unsigned char)value;
	}
	else
	{
		bytes[0] = (unsigned char)value;
		bytes[1] = (unsigned char)( value >> 8 );
		bytes[2] = (unsigned char)( value >> 16 );
		bytes[3] = (unsigned char)( value >> 24 );
	}

	FileBuffer_AppendData( fbuf, bytes, sizeof( bytes ) );
}

/*
=============
FileBuffer_WriteFloat
=============
*/
void FileBuffer_WriteFloat( FileBuffer *fbuf, float value )
{
	FileBuffer_WriteLong( fbuf, *(int *)&value );
}

/*
=============
FileBuffer_WriteFloats
=============
*/
void FileBuffer_WriteFloats( FileBuffer *fbuf, const float *values, int channelCount )
{
	int channelIndex;

	assert( channelCount > 0 );

	for ( channelIndex = 0; channelIndex != channelCount; channelIndex++ )
	{
		FileBuffer_WriteFloat( fbuf, values[channelIndex] );
	}
}

/*
=============
FileBuffer_WriteString
=============
*/
void FileBuffer_WriteString( FileBuffer *fbuf, const char *string )
{
	FileBuffer_AppendData( fbuf, string, strlen( string ) + 1 );
}

/*
=============
FileBuffer_WritePointer
=============
*/
void FileBuffer_WritePointer( FileBuffer *fbuf, const void *pointer )
{
	assert( fbuf );

	if ( pointer )
	{
		if ( fbuf->fixupCount >= ARRAY_COUNT( fbuf->fixups ) )
			throw Exception( va( "too many pointers to fix... more than %i", ARRAY_COUNT( fbuf->fixups ) ) );
		fbuf->fixups[fbuf->fixupCount].offset = fbuf->sizeUsed;
		fbuf->fixups[fbuf->fixupCount].pointer = pointer;
		fbuf->fixupCount++;
	}

	FileBuffer_WriteLong( fbuf, 0 );
}

/*
=============
FileBuffer_DiscardPointer
=============
*/
// Dead-code reconstruction (not original source)
void FileBuffer_DiscardPointer( FileBuffer *fbuf, const void *pointer )
{
	int fixupIndex;

	for ( fixupIndex = 0; fixupIndex < fbuf->fixupCount; )
	{
		if ( fbuf->fixups[fixupIndex].pointer != pointer )
		{
			fixupIndex++;
		}
		else
		{
			fbuf->fixupCount--;
			fbuf->fixups[fixupIndex] = fbuf->fixups[fbuf->fixupCount];
		}
	}
}

/*
=============
FileBuffer_ResolvePointer
=============
*/
void FileBuffer_ResolvePointer( FileBuffer *fbuf, const void *pointer )
{
	int sizeUsed;
	int fixupIndex;

	sizeUsed = fbuf->sizeUsed;
	for ( fixupIndex = 0; fixupIndex < fbuf->fixupCount; )
	{
		if ( fbuf->fixups[fixupIndex].pointer != pointer )
		{
			fixupIndex++;
		}
		else
		{
			fbuf->sizeUsed = fbuf->fixups[fixupIndex].offset;
			FileBuffer_WriteLong( fbuf, sizeUsed );
			fbuf->fixupCount--;
			fbuf->fixups[fixupIndex] = fbuf->fixups[fbuf->fixupCount];
		}
	}
	fbuf->sizeUsed = sizeUsed;
}

/*
=============
FileBuffer_AppendBuffer
=============
*/
// Dead-code reconstruction (not original source)
void FileBuffer_AppendBuffer( FileBuffer *fbuf, const FileBuffer *other )
{
	FileBuffer_AppendData( fbuf, other->data, other->sizeUsed );
}

/*
=============
FileBuffer_WriteToFile
=============
*/
void FileBuffer_WriteToFile( FileBuffer *fbuf, const char *filename, FILE *fp )
{
	CriticalSectionLock lock( &fileCriticalSection );

	assert( fbuf );
	assert( fbuf->fixupCount == 0 );

	if ( fwrite( fbuf->data, 1, fbuf->sizeUsed, fp ) != fbuf->sizeUsed )
		throw Exception( va( "error writing '%s'", filename ) );
}

/*
=============
FileBuffer_WriteToFile
=============
*/
void FileBuffer_WriteToFile( FileBuffer *fbuf, const char *filename )
{
	FILE *fp = fopen( filename, "wb" );
	if ( !fp )
		throw Exception( va( "unable to open '%s' for writing", filename ) );
	FileBuffer_WriteToFile( fbuf, filename, fp );
	fclose( fp );
}
