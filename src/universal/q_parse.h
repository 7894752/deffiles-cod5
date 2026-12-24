/*
===========================================================================
Call of Duty: World at War converter tools.

Script token and matrix parsing.
===========================================================================
*/

#ifndef Q_PARSE_H
#define Q_PARSE_H

struct parseMark_t;

#if defined( LEVEL_EXPORTS ) || defined( TEXTFACTORY_EXPORTS )
extern "C" {
#endif
void Com_BeginParseSession( const char *name );
void Com_EndParseSession( void );
void Com_ResetParseSessions( void );
void Com_SetSpaceDelimited( bool enabled );
void Com_SetKeepStringQuotes( bool enabled );
void Com_SetCSV( int enabled );
void Com_SetParseNegativeNumbers( bool enabled );
int Com_GetCurrentParseLine( void );
void Com_ScriptWarning( const char *fmt, ... );
void Com_UngetToken( void );
const char *Com_Parse( const char **data_p );
const char *Com_ParseOnLine( const char **data_p );
void Com_MatchToken( const char **data_p, const char *match, int warn );
void Com_SkipRestOfLine( const char **data_p );
float Com_ParseFloat( const char **data_p );
int Com_ParseInt( const char **data_p );
void Com_Parse1DMatrix( const char **data_p, int x, float *m );
void Com_Parse2DMatrix( const char **data_p, int y, int x, float *m );
#if defined( LEVEL_EXPORTS ) || defined( TEXTFACTORY_EXPORTS )
}
#endif

void Com_SetScriptErrorPrefix( const char *prefix );
void Com_SetScriptWarningPrefix( const char *prefix );
void Com_ScriptError( const char *fmt, ... );
void Com_ParseSetMark( const char **text, parseMark_t *mark );
void Com_ParseReturnToMark( const char **text, const parseMark_t *mark );
int Com_Compress( char *data_p );
const char *Com_GetLastTokenPos( void );
const int Com_SkipBracedSection( const char **data_p, int startDepth );
const char *Com_ParseRestOfLine( const char **data_p );
void Com_Parse3DMatrix( const char **data_p, int z, int y, int x, float *m );

#endif
