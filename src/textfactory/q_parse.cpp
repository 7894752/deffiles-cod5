/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

/* Script token and matrix parsing. */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <assert.h>
#define assertWithInt(exp, value) assert(exp)
#include "../universal/q_parse.h"
#include "q_shared.h"

#include "../universal/parse_session.h"

void Com_Error( errorParm_t code, const char *fmt, ... );
void Com_Printf( int channel, const char *fmt, ... );

static const char *com_parseSeparators[] = {
	"+=", "-=", "*=", "/=", "&=", "|=",
	"++", "--", "&&", "||", "<=", ">=", "==", "!=",
	NULL
};

// Entry 0 is the base session, the others are pushed by Com_BeginParseSession.
typedef struct ParseThreadInfo {
	parseInfo_t parseInfo[MAX_PARSE_SESSIONS];
	int parseInfoNum;
	const char *tokenPos;
	const char *prevTokenPos;
	char line[MAX_TOKEN_CHARS];
} ParseThreadInfo;

static ParseThreadInfo g_parse = {
	{ { "", 1, false, true, false, false, true, "", "", 1, NULL, "" } }
};

static ParseThreadInfo *Com_GetParseThreadInfo( void ) {
	return &g_parse;
}

/*
===================
Com_BeginParseSession

Push a new parse session. The name is used in script messages.
===================
*/
void Com_BeginParseSession( const char *name ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	int i;
	parseInfo_t *pi;

	if ( parse->parseInfoNum == MAX_PARSE_SESSIONS - 1 ) {
		Com_Printf( 23, "Already parsing:\n" );
		for ( i = 0; i < parse->parseInfoNum; i++ ) {
			Com_Printf( 23, "%i. %s\n", i, parse->parseInfo[i].filename );
		}
		Com_Error( ERR_FATAL, "Com_BeginParseSession: session overflow trying to parse %s\n", name );
	}
	parse->parseInfoNum++;
	pi = &parse->parseInfo[parse->parseInfoNum];
	pi->currentLine = 1;
	pi->spaceDelimited = true;
	pi->errorPrefix = "";
	pi->warningPrefix = "";
	pi->ungetReady = false;
	pi->keepStringQuotes = false;
	pi->csv = false;
	pi->parseNegativeNumbers = false;
	pi->ungetLineSave = 0;
	pi->ungetTokenSave = 0;
	pi->filename = name;
}

/*
===================
Com_EndParseSession

Pop the current parse session.
===================
*/
void Com_EndParseSession( void ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	if ( !parse->parseInfoNum ) {
		Com_Error( ERR_FATAL, "Com_EndParseSession: session underflow" );
	}
	parse->parseInfoNum--;
}

/*
=============
Com_ResetParseSessions

Drop back to the base parse session, for example after an error.
=============
*/
void Com_ResetParseSessions( void ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	parse->parseInfoNum = 0;
}

/*
=============
Com_SetSpaceDelimited

Tokens end at white space only when enabled.
=============
*/
void Com_SetSpaceDelimited( bool enabled ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	parse->parseInfo[parse->parseInfoNum].spaceDelimited = enabled;
}

/*
=============
Com_SetKeepStringQuotes

Keep the quote characters around quoted tokens when enabled.
=============
*/
void Com_SetKeepStringQuotes( bool enabled ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	parse->parseInfo[parse->parseInfoNum].keepStringQuotes = enabled;
}

/*
=============
Com_SetCSV

Parse comma separated values instead of free form tokens.
=============
*/
void Com_SetCSV( int enabled ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	parse->parseInfo[parse->parseInfoNum].csv = enabled;
}

/*
=============
Com_SetParseNegativeNumbers

Treat a leading minus sign as part of a number.
=============
*/
void Com_SetParseNegativeNumbers( bool enabled ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	parse->parseInfo[parse->parseInfoNum].parseNegativeNumbers = enabled;
}

/*
===================
Com_GetCurrentParseLine

Line number the current session is parsing.
===================
*/
int Com_GetCurrentParseLine( void ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	return parse->parseInfo[parse->parseInfoNum].currentLine;
}

/*
=============
Com_SetScriptErrorPrefix

Text printed in front of script errors.
=============
*/
void Com_SetScriptErrorPrefix( const char *prefix ) {
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];

	assert( prefix );
	assertWithInt( parse->parseInfoNum > 0, parse->parseInfoNum );

	pi->errorPrefix = prefix;
}

/*
=============
Com_SetScriptWarningPrefix

Text printed in front of script warnings.
=============
*/
void Com_SetScriptWarningPrefix( const char *prefix ) {
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];

	assert( prefix );
	assertWithInt( parse->parseInfoNum > 0, parse->parseInfoNum );

	pi->warningPrefix = prefix;
}

/*
===================
Com_ScriptError

Prints the script name and line number in the message
===================
*/
void Com_ScriptError( const char *msg, ... ) {
	ParseThreadInfo *parse;
	parseInfo_t *pi;
	va_list argptr;
	char string[4096];

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	va_start( argptr, msg );
	_vsnprintf( string, sizeof( string ), msg, argptr );
	va_end( argptr );
	if ( parse->parseInfoNum ) {
		Com_Error( ERR_DROP, "%sFile %s, line %i: %s", pi->errorPrefix, pi->filename, pi->currentLine, string );
	} else {
		Com_Error( ERR_DROP, "%s", string );
	}
}

/*
=============
Com_ScriptWarning
=============
*/
void Com_ScriptWarning( const char *msg, ... ) {
	ParseThreadInfo *parse;
	parseInfo_t *pi;
	va_list argptr;
	char string[4096];

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	va_start( argptr, msg );
	_vsnprintf( string, sizeof( string ), msg, argptr );
	va_end( argptr );
	if ( parse->parseInfoNum ) {
		Com_Printf( 23, "%sFile %s, line %i: %s", pi->warningPrefix, pi->filename, pi->currentLine, string );
	} else {
		Com_Printf( 23, "%s", string );
	}
}

/*
===================
Com_UngetToken

Calling this will make the next Com_Parse return
the current token instead of advancing the pointer
===================
*/
void Com_UngetToken( void ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	if ( parse->parseInfo[parse->parseInfoNum].ungetReady ) {
		Com_ScriptError( "UngetToken called twice" );
	}
	parse->parseInfo[parse->parseInfoNum].ungetReady = true;
	parse->tokenPos = parse->prevTokenPos;
}

/*
=============
Com_ParseSetMark

Remember the parse position so it can be restored later.
=============
*/
void Com_ParseSetMark( const char **text, parseMark_t *mark ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	assert( text );
	assert( mark );
	mark->currentLine = parse->parseInfo[parse->parseInfoNum].currentLine;
	mark->data = *text;
	mark->ungetReady = parse->parseInfo[parse->parseInfoNum].ungetReady;
	mark->ungetLineSave = parse->parseInfo[parse->parseInfoNum].ungetLineSave;
	mark->ungetTokenSave = parse->parseInfo[parse->parseInfoNum].ungetTokenSave;
}

/*
=============
Com_ParseReturnToMark

Go back to a position saved by Com_ParseSetMark.
=============
*/
void Com_ParseReturnToMark( const char **text, const parseMark_t *mark ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	assert( text );
	assert( mark );
	parse->parseInfo[parse->parseInfoNum].currentLine = mark->currentLine;
	*text = mark->data;
	parse->parseInfo[parse->parseInfoNum].ungetReady = mark->ungetReady;
	parse->parseInfo[parse->parseInfoNum].ungetLineSave = mark->ungetLineSave;
	parse->parseInfo[parse->parseInfoNum].ungetTokenSave = mark->ungetTokenSave;
}

/*
==============
SkipWhitespace

Skip spaces and count line breaks. Return NULL at the end of the input.
==============
*/
static const char *SkipWhitespace( const char *data, int *hasNewLines ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	int c;
	parseInfo_t *pi;

	pi = &parse->parseInfo[parse->parseInfoNum];
	c = *data;
	if ( c > ' ' ) {
		return data;
	}
	do {
		if ( !c ) {
			return NULL;
		}
		if ( c == '\n' ) {
			pi->currentLine++;
			*hasNewLines = 1;
		}
		c = *++data;
	} while ( c <= ' ' );
	return data;
}

/*
=============
Com_Compress

Strip comments from a string and return the new length.
=============
*/
int Com_Compress( char *data_p ) {
	char    *datai, *datao;
	char c;
	int size;

	size = 0;
	datao = datai = data_p;
	if ( datai ) {
		while ( ( c = *datai ) != 0 ) {
			if ( c == '\r' || c == '\n' ) {
				*datao++ = c;
				datai++;
				size++;
			} else if ( c == '/' && datai[1] == '/' ) {
				while ( *datai && *datai != '\n' ) {
					datai++;
				}
			} else if ( c == '/' && datai[1] == '*' ) {
				if ( *datai ) {
					while ( *datai && ( *datai != '*' || datai[1] != '/' ) ) {
						datai++;
					}
					if ( *datai ) {
						datai += 2;
					}
				}
			} else {
				*datao++ = c;
				datai++;
				size++;
			}
		}
	}
	*datao = 0;
	return size;
}

/*
=============
Com_GetLastTokenPos

Position of the last token returned by the parser.
=============
*/
const char *Com_GetLastTokenPos( void ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	return parse->tokenPos;
}

/*
=============
Com_ParseCSV

Read one comma separated field.
=============
*/
static char *Com_ParseCSV( const char **data_p, int allowLineBreaks ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	parseInfo_t *pi;
	const char *data;
	unsigned len;

	pi = &parse->parseInfo[parse->parseInfoNum];
	len = 0;
	data = *data_p;
	pi->token[0] = 0;

	if ( !allowLineBreaks ) {
		if ( *data == '\r' || *data == '\n' ) {
			return pi->token;
		}
	} else {
		while ( *data == '\r' || *data == '\n' ) {
			data++;
		}
	}

	parse->prevTokenPos = parse->tokenPos;
	parse->tokenPos = data;

	while ( *data && *data != ',' && *data != '\n' ) {
		if ( *data == '\r' ) {
		} else if ( *data != '"' ) {
			if ( len < MAX_TOKEN_CHARS - 1 ) {
				pi->token[len++] = *data;
			}
		} else {
			data++;
			for ( ;; ) {
				if ( *data == '"' ) {
					if ( data[1] != '"' ) {
						break;
					}
					if ( len < MAX_TOKEN_CHARS - 1 ) {
						pi->token[len++] = '"';
					}
					data += 2;
				} else {
					if ( len < MAX_TOKEN_CHARS - 1 ) {
						pi->token[len++] = *data;
					}
					data++;
				}
			}
		}
		data++;
	}

	if ( *data ) {
		if ( *data != '\n' ) {
			data++;
		}
		if ( !*data && !len ) {
			data = NULL;
		}
		*data_p = data;
	} else {
		if ( !len ) {
			data = NULL;
		}
		*data_p = data;
	}

	pi->token[len] = 0;
	return pi->token;
}
/*
==============
Com_ParseExt

Parse a token out of a string. Return an empty string at end of input,
or at a line break when allowLineBreaks is zero.
==============
*/
static char *Com_ParseExt( const char **data_p, int allowLineBreaks )
{
	char c;
	int len;
	int hasNewLines;
	const char *data;
	const char **punc;
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	hasNewLines = false;
	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	assert( data_p );
	data = *data_p;
	len = 0;
	pi->token[0] = 0;

	// make sure incoming data is valid
	if ( !data )
	{
		*data_p = NULL;
		return pi->token;
	}

	// backup the session data so we can unget easily
	pi->ungetLineSave = pi->currentLine;
	pi->ungetTokenSave = *data_p;

	if ( pi->csv )
		return Com_ParseCSV( data_p, allowLineBreaks );

	while ( 1 )
	{
		// skip whitespace
		data = SkipWhitespace( data, &hasNewLines );
		if ( !data )
		{
			*data_p = NULL;
			return pi->token;
		}
		if ( hasNewLines && !allowLineBreaks )
			return pi->token;

		c = *data;

		// skip double slash comments
		if ( c == '/' && data[1] == '/' )
		{
			while ( *data && *data != '\n' )
				data++;
		}
		// skip /* */ comments
		else if ( c == '/' && data[1] == '*' )
		{
			while ( *data && ( *data != '*' || data[1] != '/' ) )
			{
				if ( *data == '\n' )
					pi->currentLine++;
				data++;
			}
			if ( *data )
				data += 2;
		}
		else
		{
			break;
		}
	}

	parse->prevTokenPos = parse->tokenPos;
	parse->tokenPos = data;

	// handle quoted strings
	if ( c == '\"' )
	{
		if ( pi->keepStringQuotes )
			pi->token[len++] = c;
		data++;
		while ( 1 )
		{
			c = *data++;
			if ( c == '\\' && ( *data == '\"' || *data == '\\' ) )
			{
				c = *data++;
			}
			else if ( c == '\"' || !c )
			{
				if ( pi->keepStringQuotes )
					pi->token[len++] = '\"';
				pi->token[len] = 0;
				*data_p = data;
				return pi->token;
			}
			else if ( *data == '\n' )
			{
				pi->currentLine++;
			}
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = c;
		}
	}

	if ( pi->spaceDelimited )
	{
		do
		{
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = c;
			data++;
			c = *data;
		}
		while ( c > ' ' );

		if ( len == MAX_TOKEN_CHARS )
			len = 0;
		pi->token[len] = 0;
		*data_p = data;
		return pi->token;
	}

	// check for a number
	if ( ( c >= '0' && c <= '9' ) || ( pi->parseNegativeNumbers && c == '-' && data[1] >= '0' && data[1] <= '9' ) ||
		( c == '.' && data[1] >= '0' && data[1] <= '9' ) )
	{
		do
		{
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = c;
			data++;
			c = *data;
		}
		while ( ( c >= '0' && c <= '9' ) || c == '.' );

		// parse the exponent
		if ( c == 'e' || c == 'E' )
		{
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = c;
			data++;
			c = *data;

			if ( c == '-' || c == '+' )
			{
				if ( len < MAX_TOKEN_CHARS - 1 )
					pi->token[len++] = c;
				data++;
				c = *data;
			}

			do
			{
				if ( len < MAX_TOKEN_CHARS - 1 )
					pi->token[len++] = c;
				data++;
				c = *data;
			}
			while ( c >= '0' && c <= '9' );
		}

		if ( len == MAX_TOKEN_CHARS )
			len = 0;
		pi->token[len] = 0;
		*data_p = data;
		return pi->token;
	}

	// check for a regular word
	if ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_' || c == '/' || c == '\\' )
	{
		do
		{
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = c;
			data++;
			c = *data;
		}
		while ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_' || ( c >= '0' && c <= '9' ) );

		if ( len == MAX_TOKEN_CHARS )
			len = 0;
		pi->token[len] = 0;
		*data_p = data;
		return pi->token;
	}

	// check for multi-character com_parseSeparators token
	for ( punc = com_parseSeparators; *punc; punc++ )
	{
		int l;
		int j;

		l = I_strlen( *punc );
		for ( j = 0; j < l; j++ )
		{
			if ( data[j] != ( *punc )[j] )
				break;
		}
		if ( j == l )
		{
			// a valid multi-character com_parseSeparators
			memcpy( pi->token, *punc, l );
			pi->token[l] = 0;
			data += l;
			*data_p = data;
			return pi->token;
		}
	}

	// single character com_parseSeparators
	pi->token[0] = *data;
	pi->token[1] = 0;
	data++;
	*data_p = data;
	return pi->token;
}

/*
===================
Com_Parse
===================
*/
const char *Com_Parse( const char **data_p ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	parseInfo_t *pi = &parse->parseInfo[parse->parseInfoNum];

	if ( pi->ungetReady ) {
		pi->ungetReady = false;
		*data_p = pi->ungetTokenSave;
		pi->currentLine = pi->ungetLineSave;
	}
	return Com_ParseExt( data_p, 1 );
}

/*
===================
Com_ParseOnLine
===================
*/
const char *Com_ParseOnLine( const char **data_p ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	parseInfo_t *pi = &parse->parseInfo[parse->parseInfoNum];
	if ( pi->ungetReady ) {
		pi->ungetReady = false;
		if ( !pi->spaceDelimited ) {
			return pi->token;
		}
		*data_p = pi->ungetTokenSave;
		pi->currentLine = pi->ungetLineSave;
	}
	return Com_ParseExt( data_p, 0 );
}

/*
==================
Com_MatchToken
==================
*/
void Com_MatchToken( const char **data_p, const char *match, int warn ) {
	const char *token;

	token = Com_Parse( data_p );

	if ( strcmp( token, match ) ) {
		if ( warn ) {
			Com_ScriptWarning( "MatchToken: %s != %s\n", token, match );
		} else {
			Com_ScriptError( "MatchToken: %s != %s\n", token, match );
		}
	}
}

/*
=================
Com_SkipBracedSection

The next token should be an open brace.
Skips until a matching close brace is found.
Internal brace depths are properly skipped.
=================
*/
const int Com_SkipBracedSection( const char **data_p, int startDepth ) {
	int found = 0;
	int depth = 0;

	do {
		const char *token = Com_Parse( data_p );
		if ( !token[1] ) {
			if ( token[0] == '{' ) {
				if ( depth == startDepth ) found = 1;
				else depth++;
			} else if ( token[0] == '}' ) depth--;
		}
	} while ( depth && *data_p );
	return found;
}

/*
=================
Com_SkipRestOfLine
=================
*/
void Com_SkipRestOfLine( const char **data_p ) {
    ParseThreadInfo *parse = Com_GetParseThreadInfo();
    parseInfo_t *pi = &parse->parseInfo[parse->parseInfoNum];
    const char *p;
    int c;

    p = *data_p;
    if ( !p ) {
        return;
    }
    while ( ( c = *p ) != 0 ) {
        p++;
        if ( c == '\n' ) {
            pi->currentLine++;
            break;
        }
    }
    *data_p = p;
}

/*
=============
Com_GetArgCountOnLine
=============

*/
int Com_GetArgCountOnLine( const char **data_p ) {
	int count;
	const char *token;
	parseMark_t mark;

	Com_ParseSetMark( data_p, &mark );
	for ( count = 0; ; count++ ) {
		token = Com_ParseOnLine( data_p );
		if ( !*token ) {
			break;
		}
	}
	Com_ParseReturnToMark( data_p, &mark );
	return count;
}

/*
====================
Com_ParseRestOfLine
====================
*/
const char *Com_ParseRestOfLine( const char **data_p ) {
	ParseThreadInfo *parse = Com_GetParseThreadInfo();
	const char *token;

	parse->line[0] = 0;
	while ( 1 ) {
		token = Com_ParseOnLine( data_p );
		if ( !token[0] ) {
			return parse->line;
		}

		if ( parse->line[0] ) {
			I_strncat( parse->line, sizeof( parse->line ), " " );
		}
		I_strncat( parse->line, sizeof( parse->line ), token );
	}
}

/*
=============
Com_ParseFloat
=============
*/
float Com_ParseFloat( const char **data_p ) {
	const char *token;

	token = Com_Parse( data_p );
	if ( !*token ) {
		return 0;
	}
	return atof( token );
}

/*
=============
Com_ParseFloatOnLine
=============

*/
float Com_ParseFloatOnLine( const char **buf_p ) {
	return atof( Com_ParseOnLine( buf_p ) );
}

/*
=============
Com_ParseInt
=============
*/
int Com_ParseInt( const char **data_p ) {
	const char *token;

	token = Com_Parse( data_p );
	if ( !*token ) {
		return 0;
	}
	return atoi( token );
}

/*
=============
Com_ParseIntOnLine
=============

*/
int Com_ParseIntOnLine( const char **buf_p ) {
	return atoi( Com_ParseOnLine( buf_p ) );
}

/*
=============
Com_Parse1DMatrix
=============
*/
void Com_Parse1DMatrix( const char **data_p, int x, float *m ) {
	const char *token;
	int		i;

	Com_MatchToken( data_p, "(", 0 );

	for (i = 0 ; i < x ; i++) {
		token = Com_Parse(data_p);
		m[i] = atof(token);
	}

	Com_MatchToken( data_p, ")", 0 );
}

/*
=============
Com_Parse2DMatrix
=============
*/
void Com_Parse2DMatrix( const char **data_p, int y, int x, float *m ) {
	int		i;

	Com_MatchToken( data_p, "(", 0 );

	for (i = 0 ; i < y ; i++) {
		Com_Parse1DMatrix (data_p, x, m + i * x);
	}

	Com_MatchToken( data_p, ")", 0 );
}

/*
=============
Com_Parse3DMatrix
=============
*/
void Com_Parse3DMatrix( const char **data_p, int z, int y, int x, float *m ) {
	int		i;

	Com_MatchToken( data_p, "(", 0 );

	for (i = 0 ; i < z ; i++) {
		Com_Parse2DMatrix (data_p, y, x, m + i * x*y);
	}

	Com_MatchToken( data_p, ")", 0 );
}

