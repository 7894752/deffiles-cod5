/* C++ parser state and lifetime. */
#ifndef PARSE_INLINE_H
#define PARSE_INLINE_H

class Parser
{
public:

	/*
	=============
	Parser::Parser
	=============
	*/
	Parser() { Parse_Init( &m_info ); }

	/*
	=============
	Parser::~Parser
	=============
	*/
	~Parser() { Parse_Shutdown( &m_info ); }

	void SetName( const char *name );
	void SetText( const char *text );
	bool PushText( const char *name, const char *text, ParseCallback callback );
	void PopText();
	bool IsSymbolDefined( const char *name );
	void DefineSymbol( const char *name, const char *text );
	void UndefineSymbol( const char *name );
	void UndefineAllSymbols();
	int GetNesting();
	void ResetSettings();
	void Rewind();
	int AtEnd();
	void SetRawWords( bool value );
	void SetAllowComments( bool value );
	void SetExpandDefines( bool value );
	void SetEvaluate( bool value );
	void SetAllowFunctions( bool value );
	void SetAllowConstants( bool value );
	void SetAllowEscapes( bool value );
	void SetUseExceptions( int value );
	int GetToken( Token *token );
	int GetTokenOnLine( Token *token );
	bool ExpectTokenType( Token *token, int type );
	bool ExpectName( const char *match );
	bool ReadInteger( int *integer_out );
	bool ReadIntegerNoEval( int *integer_out );
	bool EvalInteger( int *integer_out );
	bool ReadNumber( float *number_out );
	bool ReadNumberNoEval( float *number_out );
	bool EvalNumber( float *number_out );
	bool ReadString( Token *token );
	bool ReadColorBytes( unsigned char *color_out, int componentCount );
	bool ReadColor( float *color_out, int componentCount );
	bool ReadVector( float *vector_out, int componentCount );
	bool SkipBracedSection( int maxNesting );
	void SkipRestOfLine();
	void UngetToken();
	bool GetTokenPosition( ParseSourcePosition *position );
	void Warning( const char *msg );
	void Error( const char *msg );
	void ErrorExpected( const char *expected, const char *found );
	void FatalError( const char *msg );
	ParsePosition GetPosition() const;
	void RestorePosition( ParsePosition pos );

	Parse m_info;
};

/*
=============
Parser::SetName
=============
*/
inline void Parser::SetName( const char *name )
{
	assert( m_info.nesting == 0 );
	m_info.name = name;
}

/*
=============
Parser::SetText
=============
*/
inline void Parser::SetText( const char *text )
{
	m_info.start = text;
	m_info.nesting = 0;
	Rewind();
}

/*
=============
Parser::PushText
=============
*/
inline bool Parser::PushText( const char *name, const char *text, ParseCallback callback )
{
	return Parse_PushText( &m_info, name, text, callback );
}

/*
=============
Parser::PopText
=============
*/
inline void Parser::PopText()
{
	Parse_PopText( &m_info );
}

/*
=============
Parser::IsSymbolDefined
=============
*/
inline bool Parser::IsSymbolDefined( const char *name )
{
	return Parse_IsSymbolDefined( &m_info, name );
}

/*
=============
Parser::DefineSymbol
=============
*/
inline void Parser::DefineSymbol( const char *name, const char *text )
{
	Parse_DefineSymbol( &m_info, name, text );
}

/*
=============
Parser::UndefineSymbol
=============
*/
inline void Parser::UndefineSymbol( const char *name )
{
	Parse_UndefineSymbol( &m_info, name );
}

/*
=============
Parser::UndefineAllSymbols
=============
*/
inline void Parser::UndefineAllSymbols()
{
	Parse_UndefineAllSymbols( &m_info );
}

/*
=============
Parser::GetNesting
=============
*/
inline int Parser::GetNesting()
{
	return m_info.nesting;
}

/*
=============
Parser::ResetSettings
=============
*/
inline void Parser::ResetSettings()
{
	m_info.rawWords = false;
	m_info.allowComments = true;
	m_info.expandDefines = true;
	m_info.evaluate = true;
	m_info.allowFunctions = true;
	m_info.allowConstants = true;
	m_info.allowEscapes = true;
	m_info.useExceptions = 0;
}

/*
=============
Parser::Rewind
=============
*/
inline void Parser::Rewind()
{
	assert( m_info.nesting == 0 );
	assert( m_info.defineList == NULL );
	m_info.text = m_info.start;
	m_info.unget.text = NULL;
	m_info.status = 0;
	ResetSettings();
}

/*
=============
Parser::AtEnd
=============
*/
inline int Parser::AtEnd()
{
	return !m_info.text || !*m_info.text;
}

/*
=============
Parser::SetRawWords
=============
*/
inline void Parser::SetRawWords( bool value )
{
	m_info.rawWords = value;
}

/*
=============
Parser::SetAllowComments
=============
*/
inline void Parser::SetAllowComments( bool value )
{
	m_info.allowComments = value;
}

/*
=============
Parser::SetExpandDefines
=============
*/
inline void Parser::SetExpandDefines( bool value )
{
	m_info.expandDefines = value;
}

/*
=============
Parser::SetEvaluate
=============
*/
inline void Parser::SetEvaluate( bool value )
{
	m_info.evaluate = value;
}

/*
=============
Parser::SetAllowFunctions
=============
*/
inline void Parser::SetAllowFunctions( bool value )
{
	m_info.allowFunctions = value;
}

/*
=============
Parser::SetAllowConstants
=============
*/
inline void Parser::SetAllowConstants( bool value )
{
	m_info.allowConstants = value;
}

/*
=============
Parser::SetAllowEscapes
=============
*/
inline void Parser::SetAllowEscapes( bool value )
{
	m_info.allowEscapes = value;
}

/*
=============
Parser::SetUseExceptions
=============
*/
inline void Parser::SetUseExceptions( int value )
{
	m_info.useExceptions = value;
}

/*
=============
Parser::GetToken
=============
*/
inline int Parser::GetToken( Token *token )
{
	return Parse_GetToken( &m_info, token, true );
}

/*
=============
Parser::GetTokenOnLine
=============
*/
inline int Parser::GetTokenOnLine( Token *token )
{
	return Parse_GetToken( &m_info, token, false );
}

/*
=============
Parser::ExpectTokenType
=============
*/
inline bool Parser::ExpectTokenType( Token *token, int type )
{
	return Parse_ExpectTokenType( &m_info, token, type );
}

/*
=============
Parser::ExpectName
=============
*/
inline bool Parser::ExpectName( const char *match )
{
	return Parse_ExpectName( &m_info, match );
}

/*
=============
Parser::ReadInteger
=============
*/
inline bool Parser::ReadInteger( int *integer_out )
{
	return Parse_ReadInteger( &m_info, integer_out );
}

/*
=============
Parser::ReadIntegerNoEval
=============
*/
inline bool Parser::ReadIntegerNoEval( int *integer_out )
{
	return Parse_ReadIntegerNoEval( &m_info, integer_out );
}

/*
=============
Parser::EvalInteger
=============
*/
inline bool Parser::EvalInteger( int *integer_out )
{
	return Parse_EvalInteger( &m_info, integer_out );
}

/*
=============
Parser::ReadNumber
=============
*/
inline bool Parser::ReadNumber( float *number_out )
{
	return Parse_ReadNumber( &m_info, number_out );
}

/*
=============
Parser::ReadNumberNoEval
=============
*/
inline bool Parser::ReadNumberNoEval( float *number_out )
{
	return Parse_ReadNumberNoEval( &m_info, number_out );
}

/*
=============
Parser::EvalNumber
=============
*/
inline bool Parser::EvalNumber( float *number_out )
{
	return Parse_EvalNumber( &m_info, number_out );
}

/*
=============
Parser::ReadString
=============
*/
inline bool Parser::ReadString( Token *token )
{
	return Parse_ReadString( &m_info, token );
}

/*
=============
Parser::ReadColorBytes
=============
*/
inline bool Parser::ReadColorBytes( unsigned char *color_out, int componentCount )
{
	return Parse_ReadColorBytes( &m_info, color_out, componentCount );
}

/*
=============
Parser::ReadColor
=============
*/
inline bool Parser::ReadColor( float *color_out, int componentCount )
{
	return Parse_ReadColor( &m_info, color_out, componentCount );
}

/*
=============
Parser::ReadVector
=============
*/
inline bool Parser::ReadVector( float *vector_out, int componentCount )
{
	return Parse_ReadVector( &m_info, vector_out, componentCount );
}

/*
=============
Parser::SkipBracedSection
=============
*/
inline bool Parser::SkipBracedSection( int maxNesting )
{
	return Parse_SkipBracedSection( &m_info, maxNesting );
}

/*
=============
Parser::SkipRestOfLine
=============
*/
inline void Parser::SkipRestOfLine()
{
	Parse_SkipRestOfLine( &m_info );
}

/*
=============
Parser::UngetToken
=============
*/
inline void Parser::UngetToken()
{
	Parse_UngetToken( &m_info );
}

/*
=============
Parser::GetTokenPosition
=============
*/
inline bool Parser::GetTokenPosition( ParseSourcePosition *position )
{
	return Parse_GetTokenPosition( &m_info, position );
}

/*
=============
Parser::Warning
=============
*/
inline void Parser::Warning( const char *msg )
{
	Parse_Warning( &m_info, msg );
}

/*
=============
Parser::Error
=============
*/
inline void Parser::Error( const char *msg )
{
	Parse_Error( &m_info, msg );
}

/*
=============
Parser::ErrorExpected
=============
*/
inline void Parser::ErrorExpected( const char *expected, const char *found )
{
	Parse_ErrorExpected( &m_info, expected, found );
}

/*
=============
Parser::FatalError
=============
*/
inline void Parser::FatalError( const char *msg )
{
	Parse_FatalError( &m_info, msg );
}

/*
=============
Parser::GetPosition
=============
*/
inline ParsePosition Parser::GetPosition() const
{
	ParsePosition pos;
	pos.text = m_info.text;
	pos.unget = m_info.unget;
	pos.atLineStart = m_info.atLineStart;
	return pos;
}

/*
=============
Parser::RestorePosition
=============
*/
inline void Parser::RestorePosition( ParsePosition pos )
{
	m_info.text = pos.text;
	m_info.unget = pos.unget;
	m_info.atLineStart = pos.atLineStart;
}

#endif
