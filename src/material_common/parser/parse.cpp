/*
===========================================================================
Call of Duty: World at War converter tools.

Material template tokenizer and expressions.
===========================================================================
*/

// parse.cpp - the material template tokenizer: text stack (includes / define expansion), #define symbols, C-like
// tokens with optional expression evaluation, error reporting and typed token readers.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "assertive.h"
#include "../../common/round.h"
#include "../../shared/utils.h"
#include "../../shared/format_limits.h"
#include "parse.h"
#include "eval.h"

#define M_E			2.71828182845904523536
#define M_PI		3.14159265358979323846f

static const char *s_tokenNames[TOKEN_TYPE_COUNT] =
{
	"<<error>>",
	"<<end-of-file>>",
	"sin",
	"cos",
	"tan",
	"asin",
	"acos",
	"atan",
	"floor",
	"ceil",
	"round",
	"sgn",
	"abs",
	"sqrt",
	"ln",
	"exp",
	"imageWidth",
	"imageHeight",
	"_",
	";",
	":",
	"?",
	".",
	",",
	"->",
	"[",
	"]",
	"(",
	")",
	"{",
	"}",
	"++",
	"--",
	"+",
	"-",
	"+",
	"-",
	"*",
	"/",
	"%",
	"<<",
	">>",
	"+=",
	"-=",
	"*=",
	"/=",
	"%=",
	"<<=",
	">>=",
	"&=",
	"|=",
	"^=",
	"~",
	"&",
	"|",
	"^",
	"!",
	"&&",
	"||",
	"^^",
	"=",
	"==",
	"!=",
	"<",
	"<=",
	">",
	">=",
	"<<unknown operator>>",
	"a character constant",
	"a string literal",
	"a generic token",
	"an integer",
	"a floating point number",
	"an identifier",
	"a built-in function",
	"an operator",
	"a number",
};

/*
=============
Parse_PushText
=============
*/
bool Parse_PushText( Parse *parse, const char *name, const char *text, ParseCallback callback )
{
	assert( parse );
	assert( text );
	sanityCheck( parse->nesting < ARRAY_COUNT( parse->stack ) );

	if ( parse->nesting == ARRAY_COUNT( parse->stack ) - 1 )
	{
		if ( parse->useExceptions )
			throw ParseIncludeOverflowException( va( "%i or more nested includes trying to include %s", ARRAY_COUNT( parse->stack ), name ) );
		return false;
	}

	parse->stack[parse->nesting].name = parse->name;
	parse->stack[parse->nesting].start = parse->start;
	parse->stack[parse->nesting].text = parse->text;
	parse->stack[parse->nesting].callback = callback;
	parse->nesting++;

	parse->name = name;
	parse->start = text;
	parse->text = text;
	parse->atLineStart = true;
	return true;
}

/*
=============
Parse_PopText
=============
*/
void Parse_PopText( Parse *parse )
{
	ParseStackEntry *entry;

	assert( parse );
	assert( parse->nesting > 0 );

	parse->nesting--;
	entry = &parse->stack[parse->nesting];
	if ( entry->callback )
		entry->callback( parse );

	parse->name = entry->name;
	parse->start = entry->start;
	parse->text = entry->text;
	parse->atLineStart = true;
}

/*
=============
Parse_FindSymbol
=============
*/
static ParseSymbol *Parse_FindSymbol( Parse *parse, const char *name )
{
	ParseSymbol *symbol;

	for ( symbol = parse->defineList; symbol; symbol = symbol->next )
	{
		if ( !strcmp( name, symbol->name ) )
			return symbol;
	}
	return NULL;
}

/*
=============
Parse_FreeSymbol
=============
*/
static void Parse_FreeSymbol( ParseSymbol *symbol )
{
	assert( symbol );
	assert( symbol->name );
	assert( symbol->text );
	assert( symbol->text == symbol->name + strlen( symbol->name ) + 1 );

	delete[] symbol->name;
}

/*
=============
Parse_IsSymbolDefined
=============
*/
bool Parse_IsSymbolDefined( Parse *parse, const char *name )
{
	return Parse_FindSymbol( parse, name ) != NULL;
}

/*
=============
Parse_DefineSymbol
=============
*/
void Parse_DefineSymbol( Parse *parse, const char *name, const char *text )
{
	int nameLength;
	int textLength;
	ParseSymbol *symbol;

	assert( parse );
	assert( name );
	assert( text );
	assert( !Parse_IsSymbolDefined( parse, name ) );

	nameLength = strlen( name );
	assert( nameLength > 0 );
	textLength = strlen( text );

	symbol = new ParseSymbol;
	if ( !symbol )
		throw Exception( "Out of memory" );
	symbol->name = new char[nameLength + textLength + 2];
	if ( !symbol->name )
		throw Exception( "Out of memory" );
	memcpy( symbol->name, name, nameLength + 1 );
	symbol->text = symbol->name + nameLength + 1;
	memcpy( symbol->text, text, textLength + 1 );

	symbol->next = parse->defineList;
	parse->defineList = symbol;
}

/*
=============
Parse_UndefineSymbol
=============
*/
void Parse_UndefineSymbol( Parse *parse, const char *name )
{
	ParseSymbol **link;
	ParseSymbol *symbol;

	assert( parse );
	assert( name );

	link = &parse->defineList;
	for ( symbol = parse->defineList; symbol; symbol = symbol->next )
	{
		if ( !strcmp( name, symbol->name ) )
		{
			*link = symbol->next;
			Parse_FreeSymbol( symbol );
			delete symbol;
			return;
		}
		link = &symbol->next;
	}
}

/*
=============
Parse_UndefineAllSymbols
=============
*/
void Parse_UndefineAllSymbols( Parse *parse )
{
	ParseSymbol *symbol;

	assert( parse );

	while ( parse->defineList )
	{
		symbol = parse->defineList;
		parse->defineList = symbol->next;
		Parse_FreeSymbol( symbol );
		delete symbol;
	}
}

/*
=============
Parse_EndDefine
=============
*/
static void Parse_EndDefine( Parse *parse )
{
}

/*
=============
Parse_ExpandDefine
=============
*/
static bool Parse_ExpandDefine( Parse *parse, const char *name )
{
	ParseSymbol *symbol;

	if ( !parse->expandDefines )
		return false;
	symbol = Parse_FindSymbol( parse, name );
	if ( !symbol )
		return false;
	return Parse_PushText( parse, symbol->name, symbol->text, Parse_EndDefine );
}

/*
=============
Parse_TerminateToken
=============
*/
static inline void Parse_TerminateToken( Token *token )
{
	token->text[token->len] = 0;
}

/*
=============
Parse_AddChar
=============
*/
static inline void Parse_AddChar( Token *token, char c )
{
	if ( token->len < token->maxLen )
	{
		token->text[token->len] = c;
		token->len++;
	}
}

/*
=============
Parse_CopyChar
=============
*/
void Parse_CopyChar( Parse *parse, Token *token )
{
	Parse_AddChar( token, *parse->text++ );
}

/*
=============
Parse_UncopyChar
=============
*/
void Parse_UncopyChar( Parse *parse, Token *token )
{
	token->len--;
	parse->text--;
}

/*
=============
Parse_FinishOperator
=============
*/
int Parse_FinishOperator( Parse *parse, Token *token, int type )
{
	Parse_CopyChar( parse, token );
	token->text[token->len] = 0;
	return type;
}

/*
=============
Parse_ReadHexDigit
=============
*/
bool Parse_ReadHexDigit( Parse *parse, int *value )
{
	if ( *parse->text >= '0' && *parse->text <= '9' )
	{
		*value <<= 4;
		*value += *parse->text++ - '0';
		return true;
	}
	if ( *parse->text >= 'A' && *parse->text <= 'F' )
	{
		*value <<= 4;
		*value += *parse->text++ - 'A' + 10;
		return true;
	}
	if ( *parse->text >= 'a' && *parse->text <= 'f' )
	{
		*value <<= 4;
		*value += *parse->text++ - 'a' + 10;
		return true;
	}
	return false;
}

/*
=============
Parse_ReadRawWord
=============
*/
int Parse_ReadRawWord( Parse *parse, Token *token )
{
	while ( *parse->text > ' ' && *parse->text != ';' )
		Parse_CopyChar( parse, token );

	if ( !token->len && *parse->text == ';' )
		Parse_CopyChar( parse, token );

	token->text[token->len] = 0;
	return token->len > 0 ? TOKEN_GENERIC : TOKEN_EOF;
}

/*
=============
Parse_ReadName
=============
*/
int Parse_ReadName( Parse *parse, Token *token )
{
	Parse_CopyChar( parse, token );
	while ( *parse->text >= '0' && *parse->text <= 'z' && ( *parse->text <= '9' || ( *parse->text >= 'A' && ( *parse->text <= 'Z' || *parse->text == '_' || *parse->text >= 'a' ) ) ) )
		Parse_CopyChar( parse, token );
	Parse_TerminateToken( token );

	if ( parse->allowFunctions )
	{
		switch ( token->len )
		{
		case 2:
			if ( !_stricmp( token->text, "ln" ) )
				return TOKEN_LN;
			break;
		case 3:
			if ( !_stricmp( token->text, "exp" ) )
				return TOKEN_EXP;
			if ( !_stricmp( token->text, "sin" ) )
				return TOKEN_SIN;
			if ( !_stricmp( token->text, "cos" ) )
				return TOKEN_COS;
			if ( !_stricmp( token->text, "tan" ) )
				return TOKEN_TAN;
			if ( !_stricmp( token->text, "sgn" ) )
				return TOKEN_SGN;
			if ( !_stricmp( token->text, "abs" ) )
				return TOKEN_ABS;
			break;
		case 4:
			if ( !_stricmp( token->text, "asin" ) )
				return TOKEN_ASIN;
			if ( !_stricmp( token->text, "acos" ) )
				return TOKEN_ACOS;
			if ( !_stricmp( token->text, "atan" ) )
				return TOKEN_ATAN;
			if ( !_stricmp( token->text, "ceil" ) )
				return TOKEN_CEIL;
			if ( !_stricmp( token->text, "sqrt" ) )
				return TOKEN_SQRT;
			break;
		case 5:
			if ( !_stricmp( token->text, "floor" ) )
				return TOKEN_FLOOR;
			if ( !_stricmp( token->text, "round" ) )
				return TOKEN_ROUND;
			break;
		default:
			if ( !_stricmp( token->text, "imageWidth" ) )
				return TOKEN_IMAGE_WIDTH;
			if ( !_stricmp( token->text, "imageHeight" ) )
				return TOKEN_IMAGE_HEIGHT;
			break;
		}
	}

	if ( !parse->allowConstants )
		return TOKEN_NAME;

	if ( !_stricmp( token->text, "true" ) )
	{
		strcpy( token->text, "1" );
		token->intValue = 1;
		return TOKEN_INTEGER;
	}
	if ( !_stricmp( token->text, "false" ) )
	{
		strcpy( token->text, "0" );
		token->intValue = 0;
		return TOKEN_INTEGER;
	}
	if ( !_stricmp( token->text, "e" ) )
	{
		sprintf( token->text, "%.*lf", max( 14, token->maxLen - 3 ), M_E );
		token->floatValue = M_E;
		return TOKEN_FLOAT;
	}
	if ( !_stricmp( token->text, "pi" ) )
	{
		sprintf( token->text, "%.*lf", max( 14, token->maxLen - 3 ), M_PI );
		token->floatValue = M_PI;
		return TOKEN_FLOAT;
	}
	return TOKEN_NAME;
}

/*
=============
Parse_ReadQuotedString
=============
*/
int Parse_ReadQuotedString( Parse *parse, Token *token )
{
	char quote;
	int value;

	assert( token->len == 0 );

	quote = *parse->text++;
	while ( *parse->text != quote )
	{
		if ( parse->allowEscapes && *parse->text == '\\' )
		{
			parse->text += 2;
			switch ( parse->text[-1] )
			{
			case 'a':
				Parse_AddChar( token, '\a' );
				continue;
			case 'b':
				Parse_AddChar( token, '\b' );
				continue;
			case 'f':
				Parse_AddChar( token, '\f' );
				continue;
			case 'n':
				Parse_AddChar( token, '\n' );
				continue;
			case 'r':
				Parse_AddChar( token, '\r' );
				continue;
			case 't':
				Parse_AddChar( token, '\t' );
				continue;
			case 'v':
				Parse_AddChar( token, '\v' );
				continue;
			case '\\':
				Parse_AddChar( token, '\\' );
				continue;
			case '\'':
				Parse_AddChar( token, '\'' );
				continue;
			case '\"':
				Parse_AddChar( token, '\"' );
				continue;
			case '?':
				Parse_AddChar( token, '\?' );
				continue;
			case '\n':
				continue;
			case '\r':
				if ( *parse->text == '\n' )
					parse->text++;
				continue;
			case 'x':
				value = 0;
				if ( !Parse_ReadHexDigit( parse, &value ) )
				{
					Parse_Warning( parse, va( "invalid hex constant \\%c%c ignored", parse->text[-1], parse->text[0] ) );
					parse->text -= 2;
					break;
				}
				Parse_ReadHexDigit( parse, &value );
				Parse_AddChar( token, (char)value );
				continue;
			default:
				parse->text -= 2;
				break;
			}
		}
		else if ( !*parse->text )
		{
			token->text[token->len] = 0;
			Parse_Error( parse, "unexpected end-of-text in string literal" );
			return TOKEN_ERROR;
		}
		else if ( *parse->text == '\n' )
		{
			token->text[token->len] = 0;
			Parse_Error( parse, "newline in string literal" );
			return TOKEN_ERROR;
		}
		Parse_CopyChar( parse, token );
	}
	parse->text++;
	token->text[token->len] = 0;
	return quote == '\'' ? TOKEN_CHARACTER : TOKEN_STRING;
}

/*
=============
Parse_ReadHexNumber
=============
*/
int Parse_ReadHexNumber( Parse *parse, Token *token )
{
	char c;

	assert( token->len == 0 );
	assert( parse->text[0] == '0' && ( parse->text[1] == 'x' || parse->text[1] == 'X' ) );

	Parse_CopyChar( parse, token );
	Parse_CopyChar( parse, token );
	token->intValue = 0;
	c = *parse->text;
	if ( !Parse_ReadHexDigit( parse, &token->intValue ) )
	{
		Parse_Error( parse, "invalid hex number" );
		token->text[token->len] = 0;
		return TOKEN_INTEGER;
	}
	do
	{
		Parse_AddChar( token, c );
		c = *parse->text;
	}
	while ( Parse_ReadHexDigit( parse, &token->intValue ) );
	token->text[token->len] = 0;
	return TOKEN_INTEGER;
}

/*
=============
Parse_ReadBinaryNumber
=============
*/
int Parse_ReadBinaryNumber( Parse *parse, Token *token )
{
	assert( token->len == 0 );
	assert( parse->text[0] == '0' && (parse->text[1] == 'b' || parse->text[1] == 'B') );

	Parse_CopyChar( parse, token );
	Parse_CopyChar( parse, token );
	token->intValue = 0;
	if ( *parse->text != '0' && *parse->text != '1' )
	{
		Parse_Error( parse, va( "invalid binary number; expected '0' or '1' after '0%c' instead of '%c'", parse->text[-1], parse->text[0] ) );
		token->text[token->len] = 0;
		return TOKEN_INTEGER;
	}
	do
	{
		token->intValue <<= 1;
		token->intValue |= *parse->text - '0';
		Parse_CopyChar( parse, token );
	}
	while ( *parse->text == '0' || *parse->text == '1' );
	token->text[token->len] = 0;
	return TOKEN_INTEGER;
}

/*
=============
Parse_ReadNumber
=============
*/
int Parse_ReadNumber( Parse *parse, Token *token, bool negative )
{
	double fraction;
	double scale;
	float exponent;
	float exponentSign;

	token->intValue = 0;
	while ( *parse->text >= '0' && *parse->text <= '9' )
	{
		token->intValue *= 10;
		token->intValue += *parse->text - '0';
		Parse_CopyChar( parse, token );
	}

	if ( *parse->text != '.' )
	{
		token->text[token->len] = 0;
		if ( negative )
			token->intValue = -token->intValue;
		return TOKEN_INTEGER;
	}

	token->floatValue = token->intValue;
	Parse_CopyChar( parse, token );
	fraction = 0.0;
	scale = 1.0;
	while ( *parse->text >= '0' && *parse->text <= '9' )
	{
		scale *= 10.0;
		fraction = fraction * 10.0 + ( *parse->text - '0' );
		Parse_CopyChar( parse, token );
	}
	token->floatValue += fraction / scale;

	if ( *parse->text == 'e' || *parse->text == 'E' )
	{
		Parse_CopyChar( parse, token );
		exponentSign = 1.0f;
		exponent = 0.0f;
		if ( *parse->text == '-' )
		{
			exponentSign = -1.0f;
			Parse_CopyChar( parse, token );
		}
		else if ( *parse->text == '+' )
		{
			Parse_CopyChar( parse, token );
		}
		if ( *parse->text < '0' || *parse->text > '9' )
		{
			Parse_Error( parse, "floating point number missing digits in exponent" );
			token->text[token->len] = 0;
			if ( negative )
				token->floatValue = -token->floatValue;
			return TOKEN_FLOAT;
		}
		do
		{
			exponent *= 10.0f;
			exponent += *parse->text - '0';
			Parse_CopyChar( parse, token );
		}
		while ( *parse->text >= '0' && *parse->text <= '9' );
		token->floatValue *= pow( 10.0f, exponent * exponentSign );
	}

	token->text[token->len] = 0;
	if ( negative )
		token->floatValue = -token->floatValue;
	return TOKEN_FLOAT;
}

/*
=============
Parse_ReadToken
=============
*/
int Parse_ReadToken( Parse *parse, Token *token, bool crossLines )
{
	char c;
	bool hasSign;
	bool negative;
	int type;

	if ( token->maxLen < 8 )
		return TOKEN_ERROR;

	for ( ;; )
	{
		token->text[0] = 0;
		token->len = 0;
		token->atLineStart = parse->atLineStart;
		parse->atLineStart = false;

		while ( *parse->text <= ' ' )
		{
			if ( !*parse->text )
				break;
			if ( *parse->text == '\n' )
			{
				if ( !crossLines )
					return TOKEN_EOF;
				token->atLineStart = true;
				parse->atLineStart = true;
			}
			parse->text++;
		}

		if ( !*parse->text )
		{
			if ( !parse->nesting )
				return TOKEN_EOF;
			Parse_PopText( parse );
			continue;
		}

		if ( parse->allowComments && *parse->text == '/' )
		{
			parse->text++;
			if ( *parse->text == '*' )
			{
				for ( ;; )
				{
					parse->text++;
					if ( !*parse->text )
					{
						Parse_Error( parse, "Unexpected end-of-text in C-style comment" );
						return TOKEN_EOF;
					}
					if ( parse->text[0] == '*' && parse->text[1] == '/' )
						break;
				}
				parse->text += 2;
				continue;
			}
			if ( *parse->text == '/' )
			{
				for ( ;; )
				{
					if ( *parse->text == '\\' )
						parse->text++;
					if ( !*parse->text )
						return TOKEN_EOF;
					parse->text++;
					if ( *parse->text == '\n' )
						break;
				}
				continue;
			}
			parse->text--;
		}

		parse->unget.text = parse->text;
		parse->unget.atLineStart = token->atLineStart;
		parse->unget.nesting = parse->nesting;

		c = *parse->text;
		if ( c == '\'' || c == '\"' )
			return Parse_ReadQuotedString( parse, token );

		if ( c == '0' )
		{
			c = parse->text[1];
			if ( c == 'x' || c == 'X' )
				return Parse_ReadHexNumber( parse, token );
			if ( c == 'b' || c == 'B' )
				return Parse_ReadBinaryNumber( parse, token );
			return Parse_ReadNumber( parse, token, false );
		}

		if ( parse->rawWords )
			return Parse_ReadRawWord( parse, token );

		hasSign = false;
		negative = false;
		if ( !parse->evaluate && ( c == '-' || c == '+' ) )
		{
			negative = c == '-';
			Parse_CopyChar( parse, token );
			hasSign = true;
		}

		c = *parse->text;
		if ( c >= '0' && c <= '9' )
			return Parse_ReadNumber( parse, token, negative );
		if ( c == '.' )
		{
			if ( parse->text[1] >= '0' && parse->text[1] <= '9' )
				return Parse_ReadNumber( parse, token, negative );
			if ( !hasSign )
				return Parse_FinishOperator( parse, token, TOKEN_DOT );
		}
		if ( hasSign )
		{
			Parse_UncopyChar( parse, token );
		}

		c = *parse->text;
		if ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_' )
		{
			type = Parse_ReadName( parse, token );
			if ( type == TOKEN_NAME && Parse_ExpandDefine( parse, token->text ) )
				continue;
			return type;
		}

		c = *parse->text;
		Parse_CopyChar( parse, token );
		token->text[token->len] = 0;

		switch ( c )
		{
		case ',':
			return TOKEN_COMMA;
		case ';':
			return TOKEN_SEMICOLON;
		case '(':
			return TOKEN_LPAREN;
		case ')':
			return TOKEN_RPAREN;
		case '{':
			return TOKEN_LBRACE;
		case '}':
			return TOKEN_RBRACE;
		case '[':
			return TOKEN_LBRACKET;
		case ']':
			return TOKEN_RBRACKET;
		case '+':
			if ( *parse->text == '+' )
				return Parse_FinishOperator( parse, token, TOKEN_INCREMENT );
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_ADD_ASSIGN );
			return TOKEN_ADD;
		case '-':
			if ( *parse->text == '-' )
				return Parse_FinishOperator( parse, token, TOKEN_DECREMENT );
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_SUBTRACT_ASSIGN );
			return TOKEN_SUBTRACT;
		case '*':
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_MULTIPLY_ASSIGN );
			return TOKEN_MULTIPLY;
		case '/':
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_DIVIDE_ASSIGN );
			return TOKEN_DIVIDE;
		case '%':
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_MODULUS_ASSIGN );
			return TOKEN_MODULUS;
		case '<':
			if ( *parse->text == '<' )
			{
				Parse_CopyChar( parse, token );
				if ( *parse->text == '=' )
					return Parse_FinishOperator( parse, token, TOKEN_SHIFT_LEFT_ASSIGN );
				token->text[token->len] = 0;
				return TOKEN_SHIFT_LEFT;
			}
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_LESS_EQUAL );
			return TOKEN_LESS;
		case '>':
			if ( *parse->text == '>' )
			{
				Parse_CopyChar( parse, token );
				if ( *parse->text == '=' )
					return Parse_FinishOperator( parse, token, TOKEN_SHIFT_RIGHT_ASSIGN );
				token->text[token->len] = 0;
				return TOKEN_SHIFT_RIGHT;
			}
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_GREATER_EQUAL );
			return TOKEN_GREATER;
		case '=':
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_EQUAL );
			return TOKEN_ASSIGN;
		case '&':
			if ( *parse->text == '&' )
				return Parse_FinishOperator( parse, token, TOKEN_LOGICAL_AND );
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_AND_ASSIGN );
			return TOKEN_BIT_AND;
		case '|':
			if ( *parse->text == '|' )
				return Parse_FinishOperator( parse, token, TOKEN_LOGICAL_OR );
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_OR_ASSIGN );
			return TOKEN_BIT_OR;
		case '^':
			if ( *parse->text == '^' )
				return Parse_FinishOperator( parse, token, TOKEN_LOGICAL_XOR );
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_XOR_ASSIGN );
			return TOKEN_BIT_XOR;
		case '!':
			if ( *parse->text == '=' )
				return Parse_FinishOperator( parse, token, TOKEN_NOT_EQUAL );
			if ( *parse->text != '@' )
				return TOKEN_LOGICAL_NOT;
			if ( parse->text[1] == '\"' )
			{
				parse->text++;
				token->len = 0;
				type = Parse_ReadQuotedString( parse, token );
				if ( type != TOKEN_STRING )
					return type;
				if ( token->len >= sizeof( parse->sourceName ) )
				{
					Parse_Error( parse, va( "filename '%s' too long (%i > %i)", token->text, token->len, sizeof( parse->sourceName ) - 1 ) );
					return TOKEN_ERROR;
				}
				strcpy( parse->sourceName, token->text );
				continue;
			}
			if ( parse->text[1] < '0' || parse->text[1] > '9' )
				return TOKEN_LOGICAL_NOT;
			parse->text++;
			token->len = 0;
			type = Parse_ReadNumber( parse, token, false );
			if ( type != TOKEN_INTEGER )
				return type;
			parse->sourceLine = token->intValue;
			continue;
		case '~':
			return TOKEN_BIT_NOT;
		case '?':
			return TOKEN_QUESTION;
		case ':':
			if ( *parse->text == ':' )
				return Parse_FinishOperator( parse, token, TOKEN_SCOPE );
			return TOKEN_COLON;
		default:
			return TOKEN_UNKNOWN_OPERATOR;
		}
	}
}

/*
=============
Parse_GetToken
=============
*/
int Parse_GetToken( Parse *parse, Token *token, bool crossLines )
{
	ParseUnget unget;
	const char *exprText;
	int type;
	bool pushed;
	EvalValue result;

	try
	{
		if ( !parse->evaluate )
		{
			token->type = Parse_ReadToken( parse, token, crossLines );
			return token->type;
		}

		Eval eval;
		unget.text = parse->text;
		unget.nesting = parse->nesting;
		unget.atLineStart = parse->atLineStart;
		exprText = NULL;
		for ( ;; )
		{
			type = Parse_ReadToken( parse, token, crossLines );
			if ( type <= TOKEN_EOF )
				break;
			if ( type < TOKEN_UNKNOWN_OPERATOR )
				pushed = eval.PushOperator( type );
			else if ( type == TOKEN_INTEGER )
				pushed = eval.PushInt( token->intValue );
			else if ( type == TOKEN_FLOAT )
				pushed = eval.PushFloat( token->floatValue );
			else if ( type == TOKEN_STRING )
				pushed = eval.PushString( token->text );
			else
				break;
			if ( !pushed )
				break;
			if ( !exprText && parse->unget.nesting <= unget.nesting )
				unget = parse->unget;
			exprText = parse->text;
		}

		if ( !exprText )
		{
			token->type = type;
			return type;
		}

		Parse_UngetToken( parse );
		parse->unget = unget;

		if ( type == TOKEN_NAME && parse->expandDefines && eval.IsIncomplete() )
			throw EvalException( va( "incomplete expression; '%s' may be an undefined symbol", token->text ) );

		result = eval.GetResult();
		token->type = result.type;
		switch ( result.type )
		{
		case TOKEN_STRING:
			strncpy( token->text, result.stringValue, token->maxLen );
			token->text[token->maxLen - 1] = 0;
			token->len = strlen( token->text );
			free( result.stringValue );
			break;
		case TOKEN_INTEGER:
			token->intValue = result.intValue;
			token->len = sprintf( token->text, "%i", result.intValue );
			break;
		case TOKEN_FLOAT:
			token->floatValue = result.floatValue;
			token->len = sprintf( token->text, "%.7lg", result.floatValue );
			break;
		default:
			sanityCheckFail( "unhandled case" );
			break;
		}
	}
	catch ( ParseException &e )
	{
		token->type = TOKEN_ERROR;
		token->len = 0;
		token->text[0] = 0;
		if ( parse->useExceptions == 2 )
			throw;
		Parse_Error( parse, e.m_msg );
	}
	catch ( EvalException &e )
	{
		parse->status = 4;
		token->type = TOKEN_ERROR;
		token->len = 0;
		token->text[0] = 0;
		if ( parse->useExceptions == 2 )
			throw;
		Parse_Error( parse, e.m_msg );
	}
	return token->type;
}

/*
=============
Parse_ExpectTokenType
=============
*/
bool Parse_ExpectTokenType( Parse *parse, Token *token, int type )
{
	int found;
	const char *name;

	assert( token );
	assertWithInt( type >= TOKEN_ERROR, type );

	found = Parse_GetToken( parse, token, true );
	if ( found == type )
		return true;
	if ( type == TOKEN_ANY_FUNCTION )
	{
		if ( found >= TOKEN_FIRST_FUNCTION && found < TOKEN_FIRST_OPERATOR - 2 )
			return true;
	}
	else if ( type == TOKEN_ANY_OPERATOR )
	{
		if ( found >= TOKEN_FIRST_OPERATOR && found < TOKEN_CHARACTER )
			return true;
	}
	else if ( type == TOKEN_ANY_NUMBER )
	{
		if ( found >= TOKEN_INTEGER && found < TOKEN_NAME )
			return true;
	}

	name = s_tokenNames[type];
	if ( ( name[0] | 0x20 ) >= 'a' && ( name[0] | 0x20 ) <= 'z' )
		Parse_Error( parse, va( "expected %s, but found '%s' instead\n", name, token->text ) );
	else
		Parse_Error( parse, va( "expected '%s', but found '%s' instead\n", name, token->text ) );
	return false;
}

/*
=============
Parse_ExpectName
=============
*/
bool Parse_ExpectName( Parse *parse, const char *match )
{
	TokenBuffer<256> token;

	assert( match );

	if ( Parse_GetToken( parse, &token, true ) == TOKEN_NAME && !strcmp( token.text, match ) )
		return true;

	Parse_Error( parse, va( "expected '%s', but found '%s' instead\n", match, token.text ) );
	return false;
}

/*
=============
Parse_ReadInteger
=============
*/
bool Parse_ReadInteger( Parse *parse, int *integer_out )
{
	TokenBuffer<256> token;
	bool result;

	assert( integer_out );

	result = Parse_ExpectTokenType( parse, &token, TOKEN_INTEGER );
	*integer_out = token.intValue;
	return result;
}

/*
=============
Parse_ReadIntegerNoEval
=============
*/
bool Parse_ReadIntegerNoEval( Parse *parse, int *integer_out )
{
	TokenBuffer<256> token;
	bool evaluate;
	bool result;

	assert( integer_out );

	evaluate = parse->evaluate;
	parse->evaluate = false;
	result = Parse_ExpectTokenType( parse, &token, TOKEN_INTEGER );
	parse->evaluate = evaluate;
	*integer_out = token.intValue;
	return result;
}

/*
=============
Parse_EvalInteger
=============
*/
bool Parse_EvalInteger( Parse *parse, int *integer_out )
{
	TokenBuffer<256> token;
	bool evaluate;
	bool result;

	assert( integer_out );

	evaluate = parse->evaluate;
	parse->evaluate = true;
	result = Parse_ExpectTokenType( parse, &token, TOKEN_INTEGER );
	parse->evaluate = evaluate;
	*integer_out = token.intValue;
	return result;
}

/*
=============
Parse_ReadNumber
=============
*/
bool Parse_ReadNumber( Parse *parse, float *number_out )
{
	TokenBuffer<256> token;
	bool result;

	assert( number_out );

	result = Parse_ExpectTokenType( parse, &token, TOKEN_ANY_NUMBER );
	if ( token.type == TOKEN_FLOAT )
		*number_out = token.floatValue;
	else
		*number_out = token.intValue;
	return result;
}

/*
=============
Parse_ReadNumberNoEval
=============
*/
bool Parse_ReadNumberNoEval( Parse *parse, float *number_out )
{
	TokenBuffer<256> token;
	bool evaluate;
	bool result;

	assert( number_out );

	evaluate = parse->evaluate;
	parse->evaluate = false;
	result = Parse_ExpectTokenType( parse, &token, TOKEN_ANY_NUMBER );
	parse->evaluate = evaluate;
	if ( token.type == TOKEN_FLOAT )
		*number_out = token.floatValue;
	else
		*number_out = token.intValue;
	return result;
}

/*
=============
Parse_EvalNumber
=============
*/
bool Parse_EvalNumber( Parse *parse, float *number_out )
{
	TokenBuffer<256> token;
	bool evaluate;
	bool result;

	assert( number_out );

	evaluate = parse->evaluate;
	parse->evaluate = true;
	result = Parse_ExpectTokenType( parse, &token, TOKEN_ANY_NUMBER );
	parse->evaluate = evaluate;
	if ( token.type == TOKEN_FLOAT )
		*number_out = token.floatValue;
	else
		*number_out = token.intValue;
	return result;
}

/*
=============
Parse_ReadString
=============
*/
bool Parse_ReadString( Parse *parse, Token *token )
{
	bool evaluate;
	bool result;

	assert( token );

	evaluate = parse->evaluate;
	parse->evaluate = true;
	result = Parse_ExpectTokenType( parse, token, TOKEN_STRING );
	parse->evaluate = evaluate;
	return result;
}

/*
=============
Parse_ReadColorBytes
=============
*/
bool Parse_ReadColorBytes( Parse *parse, unsigned char *color_out, int componentCount )
{
	TokenBuffer<256> token;
	bool evaluate;
	int componentIndex;

	assert( color_out );
	assert( componentCount > 0 );

	evaluate = parse->evaluate;
	parse->evaluate = false;
	if ( !Parse_ExpectTokenType( parse, &token, TOKEN_LPAREN ) )
	{
		parse->evaluate = evaluate;
		return false;
	}
	parse->evaluate = evaluate;

	for ( componentIndex = 0; ; )
	{
		if ( !Parse_ExpectTokenType( parse, &token, TOKEN_ANY_NUMBER ) )
			return false;
		if ( token.type == TOKEN_FLOAT )
			color_out[componentIndex] = max( 0, min( 255, RoundToInt( (float)(token.floatValue * 255.0) ) ) );
		else
			color_out[componentIndex] = max( 0, min( 255, token.intValue * 255 ) );
		componentIndex++;
		if ( componentIndex == componentCount )
			break;
		if ( !Parse_ExpectTokenType( parse, &token, TOKEN_COMMA ) )
			return false;
	}

	return Parse_ExpectTokenType( parse, &token, TOKEN_RPAREN );
}

/*
=============
Parse_ReadColor
=============
*/
bool Parse_ReadColor( Parse *parse, float *color_out, int componentCount )
{
	TokenBuffer<256> token;
	bool evaluate;
	int componentIndex;

	assert( color_out );
	assert( componentCount > 0 );

	evaluate = parse->evaluate;
	parse->evaluate = false;
	if ( !Parse_ExpectTokenType( parse, &token, TOKEN_LPAREN ) )
	{
		parse->evaluate = evaluate;
		return false;
	}

	parse->evaluate = true;
	for ( componentIndex = 0; ; )
	{
		if ( !Parse_ExpectTokenType( parse, &token, TOKEN_ANY_NUMBER ) )
		{
			parse->evaluate = evaluate;
			return false;
		}
		if ( token.type == TOKEN_FLOAT )
			color_out[componentIndex] = token.floatValue;
		else
			color_out[componentIndex] = token.intValue;
		componentIndex++;
		if ( componentIndex == componentCount )
			break;
		if ( !Parse_ExpectTokenType( parse, &token, TOKEN_COMMA ) )
		{
			parse->evaluate = evaluate;
			return false;
		}
	}

	parse->evaluate = evaluate;
	return Parse_ExpectTokenType( parse, &token, TOKEN_RPAREN );
}

/*
=============
Parse_ReadVector
=============
*/
bool Parse_ReadVector( Parse *parse, float *vector_out, int componentCount )
{
	TokenBuffer<256> token;
	bool evaluate;
	int componentIndex;

	assert( vector_out );
	assert( componentCount > 0 );

	evaluate = parse->evaluate;
	parse->evaluate = false;
	if ( !Parse_ExpectTokenType( parse, &token, TOKEN_LPAREN ) )
	{
		parse->evaluate = evaluate;
		return false;
	}

	parse->evaluate = true;
	for ( componentIndex = 0; ; )
	{
		if ( !Parse_ExpectTokenType( parse, &token, TOKEN_ANY_NUMBER ) )
		{
			parse->evaluate = evaluate;
			return false;
		}
		if ( token.type == TOKEN_FLOAT )
			vector_out[componentIndex] = token.floatValue;
		else
			vector_out[componentIndex] = token.intValue;
		componentIndex++;
		if ( componentIndex == componentCount )
			break;
		if ( !Parse_ExpectTokenType( parse, &token, TOKEN_COMMA ) )
		{
			parse->evaluate = evaluate;
			return false;
		}
	}

	parse->evaluate = evaluate;
	return Parse_ExpectTokenType( parse, &token, TOKEN_RPAREN );
}

/*
=============
Parse_SkipBracedSection
=============
*/
bool Parse_SkipBracedSection( Parse *parse, int maxNesting )
{
	TokenBuffer<8192> token;
	int type;
	int nesting;

	type = Parse_GetToken( parse, token, true );
	if ( type != TOKEN_LBRACE && ( type != TOKEN_GENERIC || !strcmp( token->text, "{" ) ) )
	{
		parse->status = 1;
		if ( parse->useExceptions )
			throw ParseNoLeftBraceException( va( "missing '{' before %s", token->text ) );
		return false;
	}

	nesting = 1;
	for ( ;; )
	{
		type = Parse_GetToken( parse, token, true );
		if ( type == TOKEN_EOF )
		{
			parse->status = 2;
			if ( parse->useExceptions )
				throw ParseNoRightBraceException( va( "unexpected end-of-file before '}'" ) );
			return false;
		}
		if ( type == TOKEN_RBRACE || ( type == TOKEN_GENERIC && !strcmp( token->text, "}" ) ) )
		{
			nesting--;
			if ( nesting == 0 )
				return true;
		}
		else if ( type == TOKEN_LBRACE || ( type == TOKEN_GENERIC && !strcmp( token->text, "{" ) ) )
		{
			nesting++;
			if ( nesting > maxNesting )
			{
				parse->status = 3;
				if ( parse->useExceptions )
					throw ParseBraceNestingException( va( "max brace nesting (%i) exceeded", maxNesting ) );
				return false;
			}
		}
	}
}

/*
=============
Parse_SkipRestOfLine
=============
*/
void Parse_SkipRestOfLine( Parse *parse )
{
	const char *text;
	assert( parse->text );

	while ( *parse->text )
	{
		text = parse->text;
		if ( *text == '\n' )
			break;
		if ( *text == '\\' )
		{
			if ( text[1] == '\n' )
				parse->text += 2;
			else if ( text[1] == '\r' && text[2] == '\n' )
				parse->text += 3;
			else if ( text[1] == '\\' )
				parse->text += 2;
			else
				parse->text++;
		}
		else
		{
			parse->text++;
		}
	}
	parse->atLineStart = true;
}

/*
=============
Parse_UngetToken
=============
*/
void Parse_UngetToken( Parse *parse )
{
	assert( parse );
	assert( parse->unget.text );

	parse->text = parse->unget.text;
	parse->unget.text = NULL;
	parse->atLineStart = parse->unget.atLineStart;
	while ( parse->nesting > parse->unget.nesting )
		Parse_PopText( parse );
}

/*
=============
Parse_GetLineNumber
=============
*/
int Parse_GetLineNumber( const char *pos, const char *start )
{
	assert( pos );
	assert( start );
	assert( pos >= start );

	int line = 1;
	while ( pos != start )
	{
		pos--;
		if ( *pos == '\n' )
			line++;
	}
	return line;
}

/*
=============
Parse_GetTokenPosition
=============
*/
bool Parse_GetTokenPosition( Parse *parse, ParseSourcePosition *position )
{
	const char *start;
	if ( !parse->unget.text || !parse->name )
		return false;
	assert( parse->unget.nesting <= parse->nesting );
	if ( parse->unget.nesting == parse->nesting )
	{
		position->name = parse->name;
		start = parse->start;
	}
	else
	{
		position->name = parse->stack[parse->unget.nesting].name;
		start = parse->stack[parse->unget.nesting].start;
	}
	position->line = Parse_GetLineNumber( parse->unget.text, start );
	return true;
}

/*
=============
Parse_PrintMessage
=============
*/
void Parse_PrintMessage( Parse *parse, const char *msgType, const char *msgText )
{
	const char *errorPos;
	const char *textStart;
	const char *lineStart;
	const char *pos;
	int line;

	assert( msgType );
	assert( msgText );

	if ( !parse->name )
	{
		if ( parse->sourceLine )
			printf( "%s (%s line %i) %s", msgType, parse->sourceName, parse->sourceLine, msgText );
		else
			printf( "%s - %s", msgType, msgText );
		if ( msgText[strlen( msgText ) - 1] != '\n' )
			printf( "\n" );
		return;
	}

	// report the position of the last token read
	errorPos = parse->unget.text;
	if ( !errorPos )
	{
		errorPos = parse->text;
		if ( !errorPos )
		{
			printf( "%s (%s) %s", msgType, parse->name, msgText );
			if ( msgText[strlen( msgText ) - 1] != '\n' )
				printf( "\n" );
			return;
		}
		textStart = parse->start;
	}
	else
	{
		assert( parse->unget.nesting <= parse->nesting );
		if ( parse->unget.nesting == parse->nesting )
			textStart = parse->start;
		else
			textStart = parse->stack[parse->unget.nesting].text;
	}

	pos = errorPos;
	lineStart = textStart;
	line = 1;
	while ( pos != textStart )
	{
		pos--;
		if ( *pos == '\n' )
		{
			line++;
			if ( lineStart == textStart )
				lineStart = pos + 1;
		}
	}

	printf( "%s (%s line %i) %s", msgType, parse->name, line, msgText );
	if ( msgText[strlen( msgText ) - 1] != '\n' )
		printf( "\n" );

	for ( pos = lineStart; *pos && *pos != '\n'; pos++ )
		printf( "%c", *pos );
	printf( "\n" );

	for ( ; lineStart != errorPos; lineStart++ )
		printf( "%c", *lineStart > ' ' ? ' ' : *lineStart );

	const char *tokenStart = lineStart;
	for ( ; *lineStart && *lineStart != '\n' && lineStart < parse->text; lineStart++ )
		;
	if ( lineStart == parse->text )
	{
		for ( pos = tokenStart; pos != parse->text; pos++ )
			printf( *pos == '\t' ? "\t" : "^" );
		printf( "\n\n" );
	}
	else
	{
		printf( "^\n\n" );
	}
}

/*
=============
Parse_Warning
=============
*/
void Parse_Warning( Parse *parse, const char *msg )
{
	assert( msg );
	Parse_PrintMessage( parse, "*WARNING*", msg );
}

/*
=============
Parse_Error
=============
*/
void Parse_Error( Parse *parse, const char *msg )
{
	assert( msg );
	Parse_PrintMessage( parse, "**ERROR**", msg );
	parse->status = 5;
	if ( parse->useExceptions )
		throw ParseErrorException( msg );
}

/*
=============
Parse_ErrorExpected
=============
*/
void Parse_ErrorExpected( Parse *parse, const char *expected, const char *found )
{
	assert( expected );
	assert( found );
	Parse_Error( parse, va( "Expected %s, found '%s' instead\n", expected, found ) );
}

/*
=============
Parse_FatalError
=============
*/
void Parse_FatalError( Parse *parse, const char *msg )
{
	assert( msg );
	Parse_PrintMessage( parse, "**FATAL**", msg );
	parse->text = NULL;
	parse->unget.text = NULL;
	if ( parse->useExceptions )
		throw ParseErrorException( msg );
}

/*
=============
Parse_ErrorExpectedToken
=============
*/
// Dead-code reconstruction (not original source)
void Parse_ErrorExpectedToken( Parse *parse, const char *expected, const Token *token )
{
	Parse_ErrorExpected( parse, expected, token->text );
}

/*
=============
Parse_Init
=============
*/
void Parse_Init( Parse *parse )
{
	assert( parse );

	parse->name = NULL;
	parse->start = NULL;
	parse->text = NULL;
	parse->atLineStart = true;
	parse->unget.text = NULL;
	parse->unget.atLineStart = true;
	parse->unget.nesting = 0;
	parse->nesting = 0;
	parse->defineList = NULL;
	parse->rawWords = false;
	parse->allowComments = true;
	parse->expandDefines = true;
	parse->evaluate = false;
	parse->allowFunctions = false;
	parse->allowConstants = false;
	parse->allowEscapes = false;
	parse->useExceptions = 0;
	parse->status = 0;
	parse->sourceName[0] = 0;
	parse->sourceLine = 0;
}

/*
=============
Parse_Shutdown
=============
*/
void Parse_Shutdown( Parse *parse )
{
	Parse_UndefineAllSymbols( parse );
}

/*
=============
Parse_Reset
=============
*/
// Dead-code reconstruction (not original source)
void Parse_Reset( Parse *parse )
{
	Parse_Shutdown( parse );
	Parse_Init( parse );
}
