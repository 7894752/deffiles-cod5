/* Material templates and preprocessing. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <direct.h>
#include <map>
#include <string>


#include "../material_common/image_assertive.h"
#include "../material_common/utils.h"
#include "../convert_value.h"
#include "../material_common/image.h"

#include "../material_common/parser/parse.h"
#include "../material_common/parser/parse_inline.h"
#include "../material_common/parser/eval.h"
#include "../shared/threadlocal.h"
#include "../shared/buildnumber.h"


void Material_Compile( FILE *fp, const char *text, ConvertValue *cv );

#define MAX_PREPROC_IF_NESTING		256
#define MAX_PREPROC_LOOPS			4
#define MAX_LOOP_SET_ENTRIES		64
#define MAX_MATERIAL_USAGES			256
#define MAX_MATERIAL_LOCALES		32
#define MAX_MATERIAL_TEXT			0x40000
#define MAX_DEFINE_TEXT				0x10000

enum
{
	PREPROC_IF_NONE,
	PREPROC_IF_IF,
	PREPROC_IF_ELSE
};

enum
{
	PREPROC_ACTIVE,
	PREPROC_SKIP,
	PREPROC_SKIP_DONE,
	PREPROC_SKIP_PARENT
};

// where a #loop body starts, restored for every iteration
struct PreprocLoop
{
	char label[256];
	int nesting;
	ParsePosition position;
	char *set[MAX_LOOP_SET_ENTRIES];
	int setCount;
	int setIndex;
	float start;
	float end;
	float step;
	float value;
};

struct MaterialTemplateFile
{
	char *name;
	int size;
	char *text;
	MaterialTemplateFile *next;
};

struct MaterialGlob
{
	int ifLevel;
	int ifState[MAX_PREPROC_IF_NESTING];
	int skip[MAX_PREPROC_IF_NESTING];
	int preprocLoopLevel;
	PreprocLoop loop[MAX_PREPROC_LOOPS];
	const char *sourceName;
	int sourceLine;
};

struct MaterialSharedGlob
{
	char deffilesPath[MAX_PATH];
	char usagePath[MAX_PATH];
	char localePath[MAX_PATH];
	int usageCount;
	char *usageNames[MAX_MATERIAL_USAGES];
	int localeCount;
	char *localeNames[MAX_MATERIAL_LOCALES];
	MaterialTemplateFile *templateFiles;
	bool wroteText;
};

static MaterialSharedGlob sharedGlob;
static CriticalSection sharedGlobCriticalSection;
static ThreadLocal<MaterialGlob> glob;


/*
=============
Material_Error
=============
*/
static void Material_Error( Parse *parse, const char *format, ... )
{
	static char errorText[4096];
	va_list argptr;

	va_start( argptr, format );
	glob.Lock();
	vsprintf( errorText, format, argptr );
	glob.Unlock();
	va_end( argptr );

	if ( parse )
	{
		Parse_FatalError( parse, errorText );
		throw Exception( "" );
	}
	throw Exception( errorText );
}

/*
=============
Material_LoadStringList
=============
*/
static int Material_LoadStringList( const char *filename, char **strings, int count, int maxCount, const char *prefix, char spaceChar )
{
	FILE *fp;
	char line[1024];
	char *text;
	int len;
	char string[1024];
	int charIndex;

	fp = fopen( filename, "rb" );
	if ( !fp )
		throw Exception( va( "missing file '%s'\n", filename ) );

	line[sizeof( line ) - 1] = 0;
	while ( fgets( line, sizeof( line ), fp ) )
	{
		if ( line[sizeof( line ) - 1] )
		{
			fclose( fp );
			throw Exception( va( "line longer than %i characters in '%s'\n", sizeof( text ), filename ) );
		}

		for ( text = line; isspace( *text ); text++ )
			;
		if ( !strncmp( text, "//", 2 ) )
			continue;

		len = strlen( text );
		while ( len && isspace( text[len - 1] ) )
			len--;
		if ( !len )
			continue;
		text[len] = 0;

		if ( !strcmp( text, "<separator>" ) )
			continue;

		if ( count == maxCount )
		{
			fclose( fp );
			throw Exception( va( "%i string limit exceeded in '%s'\n", maxCount, filename ) );
		}

		sprintf( string, "%s%s", prefix, text );
		if ( spaceChar != ' ' )
		{
			for ( charIndex = 0; string[charIndex]; charIndex++ )
			{
				if ( string[charIndex] == ' ' )
					string[charIndex] = spaceChar;
			}
		}
		strings[count++] = _strdup( string );
	}

	fclose( fp );
	return count;
}

/*
=============
Material_FreeStringList
=============
*/
// Dead-code reconstruction (not original source)
void Material_FreeStringList( char **strings, int count )
{
	int index;

	for ( index = 0; index < count; index++ )
	{
		free( strings[index] );
		strings[index] = NULL;
	}
}

/*
=============
Material_Init
=============
*/
static bool Material_Init()
{
	char *slash;

	try
	{
		CriticalSectionLock lock( &sharedGlobCriticalSection );

		GetCurrentDirectoryA( sizeof( sharedGlob.deffilesPath ), sharedGlob.deffilesPath );
		slash = strrchr( sharedGlob.deffilesPath, '\\' );
		if ( slash )
			strcpy( slash, "\\deffiles" );
		else
			strcat( sharedGlob.deffilesPath, "\\deffiles" );

		sprintf( sharedGlob.usagePath, "%s/materials/usage.txt", sharedGlob.deffilesPath );
		sprintf( sharedGlob.localePath, "%s/materials/locale.txt", sharedGlob.deffilesPath );

		sharedGlob.usageCount = Material_LoadStringList( sharedGlob.usagePath, sharedGlob.usageNames, 1, MAX_MATERIAL_USAGES, "", ' ' );
		sharedGlob.localeCount = Material_LoadStringList( sharedGlob.localePath, sharedGlob.localeNames, 0, MAX_MATERIAL_LOCALES, "locale_", '_' );
		return true;
	}
	catch ( const char *message )
	{
		printf( "\n\n%s", message );
	}
	return false;
}

/*
=============
Material_LoadTemplateFile
=============
*/
static MaterialTemplateFile *Material_LoadTemplateFile( ConvertValue *import, Parse *parse, const char *templateName, bool addSourceFile )
{
	const char *filename;
	MaterialTemplateFile *file;
	FILE *fp;
	CriticalSectionLock lock( &sharedGlobCriticalSection );

	filename = FindPlatformSpecificFile( import->GetPlatformName(), va( "%s/materials/%s", sharedGlob.deffilesPath, templateName ) );
	for ( file = sharedGlob.templateFiles; file; file = file->next )
	{
		if ( !_stricmp( filename, file->name ) )
		{
			if ( addSourceFile )
				import->AddSourceFile( file->name );
			return file;
		}
	}

	file = new MaterialTemplateFile;
	if ( !file )
		throw Exception( "Out of memory" );
	file->name = _strdup( filename );

	fp = fopen( filename, "rb" );
	if ( !fp )
		Material_Error( parse, "couldn't open '%s'", filename );
	fseek( fp, 0, SEEK_END );
	file->size = ftell( fp );
	file->text = new char[file->size + 1];
	if ( !file->text )
		throw Exception( va( "Out of memory for cached template; can't allocate %i bytes", file->size + 1 ) );
	fseek( fp, 0, SEEK_SET );
	fread( file->text, 1, file->size, fp );
	fclose( fp );
	file->text[file->size] = 0;

	if ( addSourceFile )
		import->AddSourceFile( file->name );

	file->next = sharedGlob.templateFiles;
	sharedGlob.templateFiles = file;
	return file;
}

/*
=============
Material_FreeTemplateFiles
=============
*/
static void Material_FreeTemplateFiles()
{
	MaterialTemplateFile *file;
	CriticalSectionLock lock( &sharedGlobCriticalSection );

	while ( sharedGlob.templateFiles )
	{
		file = sharedGlob.templateFiles;
		sharedGlob.templateFiles = file->next;
		free( file->name );
		delete[] file->text;
	}
}

/*
=============
DllMain
=============
*/
BOOL WINAPI DllMain( HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved )
{
	try
	{
		switch ( fdwReason )
		{
		case DLL_PROCESS_ATTACH:
			if ( !Material_Init() )
				return FALSE;
			break;
		case DLL_PROCESS_DETACH:
			Material_FreeTemplateFiles();
			break;
		}
	}
	catch ( const char *message )
	{
		if ( *message )
		{
			printf( "\nERROR: " );
			printf( va( "%s\n\n", message ) );
		}
		return FALSE;
	}
	catch ( Exception &e )
	{
		printf( "\nERROR: " );
		printf( va( "%s\n\n", e.m_msg ) );
		return FALSE;
	}
	catch ( ... )
	{
		printf( "\nERROR: " );
		printf( "Unhandled exception for\n\n" );
		return FALSE;
	}
	return TRUE;
}

/*
=============
Material_AppendChar
=============
*/
static void Material_AppendChar( char c, char *destText, int *destIndex, int destTextLimit )
{
	assert( destIndex );
	assert( *destIndex >= 0 && *destIndex <= destTextLimit );

	if ( *destIndex == destTextLimit )
		Material_Error( NULL, "buffer overflow: more than %i bytes used", destTextLimit );
	destText[( *destIndex )++] = c;
}

/*
=============
Material_AppendString
=============
*/
static void Material_AppendString( const char *text, char *destText, int *destIndex, int destTextLimit )
{
	for ( ; *text; text++ )
		Material_AppendChar( *text, destText, destIndex, destTextLimit );
}

// '@label@': the gdt value as it is, without the trailing '*' of a default value

/*
=============
Material_AppendLabelValue
=============
*/
static void Material_AppendLabelValue( const char *value, char *destText, int *destIndex, int destTextLimit )
{
	for ( ; *value; value++ )
	{
		if ( *value != '*' || value[1] )
			Material_AppendChar( *value, destText, destIndex, destTextLimit );
	}
}

// '$label$': the gdt value on one line; it must not contain spaces

/*
=============
Material_AppendLabelValueOneLine
=============
*/
static void Material_AppendLabelValueOneLine( const char *value, char *destText, int *destIndex, int destTextLimit )
{
	const char *valueStart;

	valueStart = value;
	while ( *value )
	{
		if ( *value == ' ' )
			Material_Error( NULL, "spaces are not allowed:\n%s\n", valueStart );
		if ( *value == '\n' || *value == '\r' )
		{
			do
			{
				value++;
			}
			while ( *value == '\n' || *value == '\r' );
			if ( !*value )
				return;
			Material_AppendChar( ' ', destText, destIndex, destTextLimit );
		}
		else
		{
			Material_AppendChar( *value, destText, destIndex, destTextLimit );
			value++;
		}
	}
}

/*
=============
Material_IsActive
=============
*/
static bool Material_IsActive()
{
	if ( glob->skip[glob->ifLevel] )
		return false;
	return true;
}

/*
=============
Material_InsertCommas
=============
*/
static void Material_InsertCommas( const char *src, char *dest, int destLimit )
{
	int srcIndex;
	int destIndex;
	int inSpace;

	assert( !isspace( '\0' ) );
	destIndex = 0;
	srcIndex = 0;
	inSpace = 1;
	for ( ;; )
	{
		while ( ( isspace( src[srcIndex] ) != 0 ) == inSpace )
		{
			dest[destIndex] = src[srcIndex];
			if ( !src[srcIndex] )
				return;
			destIndex++;
			srcIndex++;
			if ( destIndex == destLimit )
				Material_Error( NULL, "too many letters to insert commas in string '%s'", src );
		}
		if ( !inSpace )
		{
			dest[destIndex++] = ',';
			if ( destIndex == destLimit )
				Material_Error( NULL, "too many letters to insert commas in string '%s'", src );
		}
		inSpace = !inSpace;
	}
}

/*
=============
Material_ExpandLabel
=============
*/
static const char *Material_ExpandLabel( const char *text, ConvertValue *import, char *destText, int destTextLimit, int *destIndex )
{
	char labelChar;
	bool insertCommas;
	const char *labelEnd;
	unsigned int labelLen;
	char label[256];
	char commaValue[384];
	ConvertValue *value;
	const char *valueStr;

	assert( text );
	assert( import );

	labelChar = *text;
	assert( labelChar == '@' || labelChar == '$' );
	text++;

	insertCommas = ( *text == ',' );
	if ( insertCommas )
		text++;

	labelEnd = text;
	while ( 1 )
	{
		if ( *labelEnd == labelChar )
			break;
		if ( !*labelEnd || ( !isalnum( *labelEnd ) && *labelEnd != '_' ) )
		{
			Material_AppendChar( labelChar, destText, destIndex, destTextLimit );
			if ( insertCommas )
				text--;
			return text;
		}
		labelEnd++;
	}

	labelLen = labelEnd - text;
	if ( labelLen >= sizeof( label ) )
		Material_Error( NULL, "label is longer than %i characters -- this is a template error", sizeof( label ) );
	memcpy( label, text, labelLen );
	label[labelLen] = 0;

	value = import->GetValue( label );
	if ( !value )
		Material_Error( NULL, "template label '%s' not found in the gdt", label );

	valueStr = value->GetString();
	if ( insertCommas )
	{
		Material_InsertCommas( valueStr, commaValue, sizeof( commaValue ) );
		valueStr = commaValue;
	}

	if ( labelChar == '$' )
		Material_AppendLabelValueOneLine( valueStr, destText, destIndex, destTextLimit );
	else
		Material_AppendLabelValue( valueStr, destText, destIndex, destTextLimit );
	return labelEnd + 1;
}

/*
=============
Material_ExpandLabels
=============
*/
static char *Material_ExpandLabels( ConvertValue *import, const char *sourceText, int sourceTextSize )
{
	int destTextLimit;
	char *destText;
	int destIndex;

	assert( sourceText );
	assert( import );
	assert( sourceTextSize > 0 );

	destTextLimit = sourceTextSize * 20 + 1024;
	destText = new char[destTextLimit];
	if ( !destText )
		Material_Error( NULL, "error allocating %i bytes", destTextLimit );

	destIndex = 0;
	while ( *sourceText )
	{
		if ( *sourceText == '@' || *sourceText == '$' )
		{
			sourceText = Material_ExpandLabel( sourceText, import, destText, destTextLimit, &destIndex );
		}
		else
		{
			Material_AppendChar( *sourceText, destText, &destIndex, destTextLimit );
			sourceText++;
		}
	}
	Material_AppendChar( 0, destText, &destIndex, destTextLimit );
	return destText;
}

/*
=============
Material_EvalCondition
=============
*/
static bool Material_EvalCondition( Parse *parse )
{
	float value;

	assert( parse );

	try
	{
		if ( !Parse_EvalNumber( parse, &value ) )
			Material_Error( parse, "could not evaluate preprocessor condition" );
	}
	catch ( EvalException &e )
	{
		Material_Error( parse, "%s", e.m_msg );
	}
	return value != 0.0f;
}

/*
=============
Material_PushIf
=============
*/
static void Material_PushIf( bool condition )
{
	glob->ifLevel++;
	if ( glob->ifLevel > MAX_PREPROC_IF_NESTING )
		throw Exception( va( "max preprocessor #if nesting exceeded" ) );

	glob->ifState[glob->ifLevel] = PREPROC_IF_IF;
	if ( !glob->skip[glob->ifLevel - 1] )
		glob->skip[glob->ifLevel] = !condition;
	else
		glob->skip[glob->ifLevel] = PREPROC_SKIP_PARENT;
}

/*
=============
Material_IsDefined
=============
*/
static bool Material_IsDefined( Parser *parse )
{
	TokenBuffer<256> token;
	int type;

	parse->SetExpandDefines( false );
	type = parse->GetTokenOnLine( token );
	parse->SetExpandDefines( true );
	if ( type != TOKEN_NAME )
		parse->ErrorExpected( "an identifier", token->text );
	return parse->IsSymbolDefined( token->text );
}

/*
=============
Material_FreeIncludeText
=============
*/
static void Material_FreeIncludeText( Parse *parseInfo )
{
	assert( parseInfo );
	delete[] parseInfo->start;
}

/*
=============
Material_Include
=============
*/
static void Material_Include( ConvertValue *import, Parser *parse )
{
	TokenBuffer<256> token;
	MaterialTemplateFile *file;
	char *text;

	assert( parse );

	Parse_ExpectTokenType( &parse->m_info, &token, TOKEN_STRING );
	if ( !Material_IsActive() )
		return;
	file = Material_LoadTemplateFile( import, &parse->m_info, token.text, true );
	sanityCheck( file );
	text = Material_ExpandLabels( import, file->text, file->size );
	parse->PushText( file->name, text, Material_FreeIncludeText );
}

/*
=============
Material_AppendText
=============
*/
int Material_AppendText( const char *textFrom, int lenFrom, char *textTo, int lenTo, int textToSize )
{
	int lenTotal;

	lenTotal = lenFrom + lenTo;
	if ( lenTotal >= textToSize )
		throw Exception( va( "text buffer overflow: %i > %i", lenTotal, textToSize ) );
	assert( textFrom[lenFrom] == '\0' );
	memcpy( textTo + lenTo, textFrom, lenFrom + 1 );
	return lenTotal;
}

/*
=============
Material_AppendTokenText
=============
*/
int Material_AppendTokenText( const Token *token, char *text, int len, int textSize )
{
	if ( len )
		len = Material_AppendText( " ", 1, text, len, textSize );
	if ( token->type == TOKEN_STRING )
	{
		len = Material_AppendText( "\"", 1, text, len, textSize );
		len = Material_AppendText( token->text, token->len, text, len, textSize );
		return Material_AppendText( "\"", 1, text, len, textSize );
	}
	return Material_AppendText( token->text, token->len, text, len, textSize );
}

/*
=============
Material_ReadRestOfLine
=============
*/
static int Material_ReadRestOfLine( Parse *parse, char *text, int textSize )
{
	TokenBuffer<256> token;
	int len;

	len = 0;
	*text = 0;
	while ( Parse_GetToken( parse, &token, false ) != TOKEN_EOF )
		len = Material_AppendTokenText( &token, text, len, textSize );
	return len;
}

/*
=============
Material_Define
=============
*/
static void Material_Define( Parse *parse )
{
	TokenBuffer<256> name;
	TokenBuffer<256> token;
	int type;
	char text[MAX_DEFINE_TEXT];

	assert( parse );

	if ( !Material_IsActive() )
	{
		Parse_SkipRestOfLine( parse );
		return;
	}

	parse->expandDefines = false;
	type = Parse_GetToken( parse, &name, false );
	parse->expandDefines = true;
	if ( type != TOKEN_NAME )
		Parse_ErrorExpected( parse, "an identifier", name.text );
	if ( Parse_IsSymbolDefined( parse, name.text ) )
		Parse_Error( parse, va( "symbol '%s' already defined", name.text ) );

	Material_ReadRestOfLine( parse, text, sizeof( text ) );
	Parse_DefineSymbol( parse, name.text, text );
}

/*
=============
Material_Undef
=============
*/
static void Material_Undef( Parser *parse )
{
	TokenBuffer<256> token;

	assert( parse );

	if ( !Material_IsActive() )
	{
		Parse_SkipRestOfLine( &parse->m_info );
		return;
	}

	parse->m_info.expandDefines = false;
	Parse_GetToken( &parse->m_info, &token, false );
	parse->m_info.expandDefines = true;
	if ( token.type != TOKEN_NAME )
		Parse_ErrorExpected( &parse->m_info, "an identifier", token.text );
	parse->UndefineSymbol( token.text );
	if ( Parse_GetToken( &parse->m_info, &token, false ) != TOKEN_EOF )
		Parse_ErrorExpected( &parse->m_info, "no more symbols on line", token.text );
}

/*
=============
Material_PopLoop
=============
*/
static void Material_PopLoop()
{
	assert( glob->preprocLoopLevel > 0 );
	glob->preprocLoopLevel--;
}

/*
=============
Material_NextLoopValue
=============
*/
static void Material_NextLoopValue( Parser *parse, PreprocLoop *loop )
{
	float value;

	value = loop->step + loop->value;
	loop->value = value;
	if ( loop->step > 0.0f ? value > loop->end : value < loop->end )
		Material_PopLoop();
	else
	{
		parse->DefineSymbol( loop->label, va( "%g", value ) );
		parse->RestorePosition( loop->position );
	}
}

/*
=============
Material_NextLoopSetEntry
=============
*/
static void Material_NextLoopSetEntry( Parser *parse, PreprocLoop *loop )
{
	int setIndex;

	loop->setIndex++;
	if ( loop->setIndex == loop->setCount )
	{
		for ( setIndex = 0; setIndex < loop->setCount; setIndex++ )
			delete[] loop->set[setIndex];
		Material_PopLoop();
		return;
	}
	parse->DefineSymbol( loop->label, loop->set[loop->setIndex] );
	parse->RestorePosition( loop->position );
}

/*
=============
Material_ContinueLoop
=============
*/
static void Material_ContinueLoop( Parser *parse, PreprocLoop *loop )
{
	assert( parse );
	assert( loop );
	assert( glob->preprocLoopLevel > 0 );
	assert( loop == &glob->loop[glob->preprocLoopLevel - 1] );

	if ( loop->setCount )
		Material_NextLoopSetEntry( parse, loop );
	else
		Material_NextLoopValue( parse, loop );
}

/*
=============
Material_StartLoop
=============
*/
static void Material_StartLoop( Parser *parse, PreprocLoop *loop )
{
	loop->position = parse->GetPosition();
	loop->nesting = parse->GetNesting();

	Material_ContinueLoop( parse, loop );
	if ( !parse->IsSymbolDefined( loop->label ) )
		parse->Error( "'#loop' must always have at least one iteration" );
}

/*
=============
Material_AddLoopSetEntry
=============
*/
static void Material_AddLoopSetEntry( PreprocLoop *loop, const char *text, int len )
{
	if ( loop->setCount >= ARRAY_COUNT( loop->set ) )
		throw Exception( va( "loop '%s' has more than %i set entries", loop->label, ARRAY_COUNT( loop->set ) ) );

	loop->set[loop->setCount] = new char[len + 1];
	if ( !loop->set[loop->setCount] )
		throw Exception( va( "Out of memory for cached template; can't allocate %i bytes", len + 1 ) );
	memcpy( loop->set[loop->setCount], text, len + 1 );
	loop->setCount++;
}

/*
=============
Material_ParseLoopRange
=============
*/
static void Material_ParseLoopRange( Parser *parse, PreprocLoop *loop )
{
	TokenBuffer<256> token;

	parse->EvalNumber( &loop->start );
	parse->ExpectName( "to" );
	parse->EvalNumber( &loop->end );
	Parse_GetToken( &parse->m_info, &token, true );
	if ( token.type == TOKEN_NAME && !strcmp( token.text, "step" ) )
	{
		Parse_EvalNumber( &parse->m_info, &loop->step );
	}
	else
	{
		Parse_UngetToken( &parse->m_info );
		loop->step = 1.0f;
	}
	loop->value = loop->start - loop->step;
	Material_StartLoop( parse, loop );
}

/*
=============
Material_ParseLoopSet
=============
*/
static void Material_ParseLoopSet( Parser *parse, PreprocLoop *loop )
{
	TokenBuffer<256> token;
	char text[MAX_DEFINE_TEXT];
	int len;
	int type;

	loop->setCount = 0;
	for ( ;; )
	{
		len = 0;
		for ( ;; )
		{
			type = Parse_GetToken( &parse->m_info, &token, false );
			if ( type == TOKEN_EOF )
			{
				Parse_ErrorExpected( &parse->m_info, "',' or ')'", token.text );
			}
			else if ( type == TOKEN_COMMA )
			{
				break;
			}
			else if ( type == TOKEN_RPAREN )
			{
				Material_AddLoopSetEntry( loop, text, len );
				loop->setIndex = -1;
				Material_StartLoop( parse, loop );
				return;
			}
			len = Material_AppendTokenText( &token, text, len, sizeof( text ) );
		}
		Material_AddLoopSetEntry( loop, text, len );
	}
}

/*
=============
Material_Loop
=============
*/
static void Material_Loop( Parser *parse )
{
	TokenBuffer<256> labelToken;
	TokenBuffer<256> token;
	Token *label;
	PreprocLoop *loop;
	int type;

	if ( !Material_IsActive() )
	{
		Parse_SkipRestOfLine( &parse->m_info );
		return;
	}

	if ( glob->preprocLoopLevel == MAX_PREPROC_LOOPS )
		Parse_Error( &parse->m_info, va( "max nested preprocessor loops (%i) exceeded", MAX_PREPROC_LOOPS ) );
	loop = &glob->loop[glob->preprocLoopLevel];
	memset( loop, 0, sizeof( *loop ) );
	glob->preprocLoopLevel++;

	label = &labelToken;
	if ( Parse_GetToken( &parse->m_info, label, false ) != TOKEN_NAME )
		Parse_ErrorExpected( &parse->m_info, "an identifier", label->text );
	if ( Parse_IsSymbolDefined( &parse->m_info, label->text ) )
		Parse_Error( &parse->m_info, va( "symbol '%s' already defined", label->text ) );
	assert( label->len < sizeof( loop->label ) );
	strcpy( loop->label, label->text );

	type = Parse_GetToken( &parse->m_info, &token, true );
	if ( type == TOKEN_ASSIGN )
		Material_ParseLoopRange( parse, loop );
	else if ( type == TOKEN_LPAREN )
		Material_ParseLoopSet( parse, loop );
	else
		Parse_ErrorExpected( &parse->m_info, "'=' or '('", label->text );
}

/*
=============
Material_EndLoop
=============
*/
static void Material_EndLoop( Parser *parse )
{
	TokenBuffer<256> token;
	PreprocLoop *loop;

	if ( !Material_IsActive() )
	{
		Parse_SkipRestOfLine( &parse->m_info );
		return;
	}

	if ( !glob->preprocLoopLevel )
		Parse_Error( &parse->m_info, "'#endloop' without a matching '#loop'" );
	loop = &glob->loop[glob->preprocLoopLevel - 1];
	if ( loop->nesting != parse->m_info.nesting )
		Parse_Error( &parse->m_info, "'#endloop' is not in the same source file as its matching '#loop'" );
	Parse_UndefineSymbol( &parse->m_info, loop->label );
	Material_ContinueLoop( parse, loop );
}

/*
=============
Material_Directive
=============
*/
static void Material_Directive( ConvertValue *import, Parser *parse )
{
	TokenBuffer<256> token;
	bool condition;

	assert( parse );

	Parse_ExpectTokenType( &parse->m_info, &token, TOKEN_NAME );
	if ( !strcmp( token.text, "if" ) )
	{
		condition = false;
		if ( Material_IsActive() )
			condition = Material_EvalCondition( &parse->m_info );
		else
			parse->SkipRestOfLine();
		Material_PushIf( condition );
	}
	else if ( !strcmp( token.text, "ifdef" ) )
	{
		condition = false;
		if ( Material_IsActive() )
			condition = Material_IsDefined( parse );
		else
			parse->SkipRestOfLine();
		Material_PushIf( condition );
	}
	else if ( !strcmp( token.text, "ifndef" ) )
	{
		condition = false;
		if ( Material_IsActive() )
			condition = !Material_IsDefined( parse );
		else
			parse->SkipRestOfLine();
		Material_PushIf( condition );
	}
	else if ( !strcmp( token.text, "elif" ) )
	{
		if ( glob->ifState[glob->ifLevel] != PREPROC_IF_IF )
			Material_Error( &parse->m_info, "#elif without preceding #if / #elif" );
		condition = Material_EvalCondition( &parse->m_info );
		if ( !glob->skip[glob->ifLevel] )
			glob->skip[glob->ifLevel] = PREPROC_SKIP_DONE;
		else if ( condition && glob->skip[glob->ifLevel] == PREPROC_SKIP )
			glob->skip[glob->ifLevel] = PREPROC_ACTIVE;
	}
	else if ( !strcmp( token.text, "else" ) )
	{
		if ( glob->ifState[glob->ifLevel] != PREPROC_IF_IF )
			Material_Error( &parse->m_info, "#else without preceding #if / #elif" );
		glob->ifState[glob->ifLevel] = PREPROC_IF_ELSE;
		if ( glob->skip[glob->ifLevel] == PREPROC_SKIP )
			glob->skip[glob->ifLevel] = PREPROC_ACTIVE;
		else
			glob->skip[glob->ifLevel] = PREPROC_SKIP_PARENT;
	}
	else if ( !strcmp( token.text, "endif" ) )
	{
		if ( !glob->ifState[glob->ifLevel] )
			Material_Error( &parse->m_info, "#endif without #if" );
		glob->ifState[glob->ifLevel] = PREPROC_IF_NONE;
		glob->ifLevel--;
	}
	else if ( !strcmp( token.text, "error" ) )
	{
		parse->m_info.allowEscapes = true;
		parse->GetToken( &token );
		parse->m_info.allowEscapes = false;
		if ( Material_IsActive() )
			Material_Error( NULL, "%s", token.text );
		parse->SkipRestOfLine();
	}
	else if ( !strcmp( token.text, "include" ) )
	{
		Material_Include( import, parse );
	}
	else if ( !strcmp( token.text, "define" ) )
	{
		Material_Define( &parse->m_info );
	}
	else if ( !strcmp( token.text, "undef" ) )
	{
		Material_Undef( parse );
	}
	else if ( !strcmp( token.text, "loop" ) )
	{
		Material_Loop( parse );
	}
	else if ( !strcmp( token.text, "endloop" ) )
	{
		Material_EndLoop( parse );
	}
	else
	{
		Material_Error( &parse->m_info, "Unknown preprocessor directive '%s'", token.text );
	}
}

/*
=============
Material_Preprocess
=============
*/
static void Material_Preprocess( ConvertValue *import, const char *sourceText, const char *templateName, char *destText, int destTextLimit )
{
	Parser parse;
	TokenBuffer<256> token;
	int destIndex;
	int type;

	assert( sourceText );
	assert( destText );
	assert( destTextLimit > 0 );

	glob->ifLevel = 0;
	glob->ifState[glob->ifLevel] = PREPROC_IF_NONE;
	glob->skip[glob->ifLevel] = PREPROC_ACTIVE;

	parse.SetText( sourceText );
	parse.SetName( templateName );
	parse.SetRawWords( false );
	parse.SetAllowComments( true );
	parse.SetEvaluate( false );
	parse.SetAllowFunctions( false );
	parse.SetAllowConstants( false );
	parse.SetAllowEscapes( false );
	parse.SetUseExceptions( 1 );

	parse.DefineSymbol( "TARGET_PLATFORM", va( "\"%s\"", import->GetPlatformName() ) );

	glob->sourceName = "";
	glob->sourceLine = 0;

	destIndex = 0;
	for ( type = Parse_GetToken( &parse.m_info, &token, true ); type != TOKEN_EOF; type = Parse_GetToken( &parse.m_info, &token, true ) )
	{
		if ( type == TOKEN_UNKNOWN_OPERATOR && token.text[0] == '#' && token.atLineStart )
		{
			Material_Directive( import, &parse );
		}
		else if ( Material_IsActive() )
		{
			if ( type == TOKEN_STRING )
			{
				Material_AppendChar( '"', destText, &destIndex, destTextLimit );
				Material_AppendString( token.text, destText, &destIndex, destTextLimit );
				Material_AppendChar( '"', destText, &destIndex, destTextLimit );
				Material_AppendChar( '\n', destText, &destIndex, destTextLimit );
			}
			else
			{
				Material_AppendString( token.text, destText, &destIndex, destTextLimit );
				Material_AppendChar( '\n', destText, &destIndex, destTextLimit );
			}
		}
	}
	Material_AppendChar( 0, destText, &destIndex, destTextLimit );
}

/*
=============
Material_LoadTemplate
=============
*/
static void Material_LoadTemplate( const char *templateName, ConvertValue *import, char *sourceText, int sourceTextLimit )
{
	MaterialTemplateFile *file;
	char *text;

	assert( templateName );
	assert( import );
	assert( sourceText );
	assert( sourceTextLimit > 0 );

	file = Material_LoadTemplateFile( import, NULL, templateName, false );
	sanityCheck( file );
	text = Material_ExpandLabels( import, file->text, file->size );
	Material_Preprocess( import, text, templateName, sourceText, sourceTextLimit );
	delete[] text;
}

/*
=============
Material_HasUppercase
=============
*/
static inline bool Material_HasUppercase( const char *name )
{
	const char *c;

	for ( c = name; *c; c++ )
	{
		if ( *c >= 'A' && *c <= 'Z' )
			return true;
	}
	return false;
}

/*
=============
Material_CreateDirectories
=============
*/
static void Material_CreateDirectories( std::string path, std::string subdirs )
{
	static std::map<std::string, bool> createdDirs;
	static CriticalSection criticalSection;
	CriticalSectionLock lock( &criticalSection );
	int charIndex;
	int charCount;

	if ( createdDirs.find( path ) == createdDirs.end() )
	{
		createdDirs[path] = true;
		_mkdir( path.c_str() );
	}
	charCount = subdirs.size();
	for ( charIndex = 0; charIndex < charCount; charIndex++ )
	{
		char c = subdirs[charIndex];
		if ( c == '\\' || c == '/' )
		{
			if ( createdDirs.find( path ) == createdDirs.end() )
			{
				createdDirs[path] = true;
				_mkdir( path.c_str() );
			}
			if ( charIndex == charCount - 1 )
				return;
		}
		else if ( c == '.' )
		{
			return;
		}
		path += c;
	}
	if ( createdDirs.find( path ) == createdDirs.end() )
	{
		createdDirs[path] = true;
		_mkdir( path.c_str() );
	}
}

/*
=============
Material_CompileTemplate
=============
*/
static void Material_CompileTemplate( FILE *fp, ConvertValue *cv )
{
	ConvertValue *templateValue;
	char text[MAX_MATERIAL_TEXT];
	FILE *textFile;
	unsigned int charIndex;

	templateValue = cv->GetValue( "template" );
	if ( templateValue->GetPrimType() != CV_STRING )
		throw Exception( "bad or missing 'template' -- this is a gdf error" );
	Material_LoadTemplate( templateValue->GetString(), cv, text, sizeof( text ) );
	if ( cv->GetVerbose() )
	{
		sharedGlob.wroteText = true;
		Material_CreateDirectories( cv->GetTargetDirectory( 0 ), "text" );
		std::string textPath = cv->GetTargetDirectory( 0 );
		textPath += "text\\";
		textPath += cv->GetName();
		textPath += ".mtl";
		for ( charIndex = 0; charIndex < textPath.size(); charIndex++ )
		{
			if ( textPath[charIndex] == '/' )
				textPath[charIndex] = '\\';
		}
		textFile = fopen( textPath.c_str(), "w" );
		if ( textFile )
		{
			fwrite( text, strlen( text ), 1, textFile );
			fclose( textFile );
		}
		else
		{
			printf( "ERROR Cannot open '%s' ERROR(%d)\n", textPath.c_str(), GetLastError() );
			fflush( stdout );
		}
	}
	Material_Compile( fp, text, cv );
}

/*
=============
Convert
=============
*/
int Convert( ConvertValue *cv )
{
	char targetDir[1024];
	char outputPath[1024];
	FILE *fp;

	glob.Create();
	CheckConvertValueVersion( cv );
	Image_SetTargetDirectoryIndex( 1 );
	Image_GetTargetDirectory( cv, 0, targetDir, sizeof( targetDir ) );
	sprintf( outputPath, "%s%s", targetDir, Image_GetNameWithoutDirPrefix( cv ) );
	cv->AddSourceFile( sharedGlob.usagePath );
	cv->AddSourceFile( sharedGlob.localePath );

	fp = NULL;
	try
	{
		if ( !cv->CheckBuildVersion( getBuildVersion() ) )
			throw Exception( "version number for dll does not match converter" );
		if ( Material_HasUppercase( Image_GetNameWithoutDirPrefix( cv ) ) )
			Material_Error( NULL, "Capital letter in material name '%s'", Image_GetNameWithoutDirPrefix( cv ) );
		cv->AddTargetFile( outputPath );
		if ( !cv->IsMultiThreaded() )
			Image_BeginConversion( cv );
		fp = fopen( outputPath, "wb" );
		if ( !fp )
		{
			printf( "Cannot open '%s'\n", outputPath );
			fflush( stdout );
			Image_EndConversion();
			return 1;
		}
		else
		{
			Material_CompileTemplate( fp, cv );
			fclose( fp );
			fflush( stdout );
			Image_WriteCacheDependencies( cv );
			Image_EndConversion();
			glob.Destroy();
			Image_DestroyThreadGlobals();
			return 0;
		}
	}
	catch ( const char *message )
	{
		if ( *message )
		{
			printf( "\nERROR: " );
			printf( va( "%s\n\n", message ) );
		}
	}
	catch ( ParseErrorException & )
	{
	}
	catch ( Exception &e )
	{
		printf( "\nERROR: " );
		printf( va( "%s\n\n", e.m_msg ) );
	}
	catch ( ... )
	{
		printf( "\nERROR: " );
		printf( "Unhandled exception for\n\n" );
	}
	if ( fp )
		fclose( fp );
	fflush( stdout );
	Image_EndConversion();
	glob.Destroy();
	Image_DestroyThreadGlobals();
	return 1;
}

/*
=============
Material_LookupString
=============
*/
static byte Material_LookupString( const char *string, char **table, int tableCount )
{
	int tableIndex;

	assert( static_cast< byte >( tableCount - 1 ) == tableCount - 1 );

	for ( tableIndex = 1; tableIndex < tableCount; tableIndex++ )
	{
		if ( !strcmp( string, table[tableIndex] ) )
			return tableIndex;
	}
	return 0;
}

/*
=============
Material_UsageForName
=============
*/
unsigned char Material_UsageForName( const char *usageName )
{
	return Material_LookupString( usageName, sharedGlob.usageNames, sharedGlob.usageCount );
}

/*
=============
Material_GetLocale
=============
*/
int Material_GetLocale( ConvertValue *cv )
{
	int locale;
	int localeIndex;
	ConvertValue *value;

	locale = 0;
	for ( localeIndex = 0; localeIndex < sharedGlob.localeCount; localeIndex++ )
	{
		value = cv->GetValue( sharedGlob.localeNames[localeIndex] );
		if ( value && value->GetInteger() )
			locale |= 1 << localeIndex;
	}
	return locale;
}

/*
=============
Material_GetDeffilesPath
=============
*/
const char *Material_GetDeffilesPath()
{
	return sharedGlob.deffilesPath;
}
