/*
===========================================================================
Call of Duty: World at War converter tools.

Material expression evaluator.
===========================================================================
*/

// eval.cpp - operator-precedence evaluation of the expressions the template tokenizer returns as single tokens.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "assertive.h"
#include "../../shared/utils.h"
#include "../../shared/format_limits.h"
#include "../image.h"
#include "parse.h"
#include "eval.h"

#define M_PI		3.14159265358979323846f

// binding strength of every operator token (negative = not an operator inside an expression)
char g_precedence[TOKEN_CHARACTER] =
{
	-1, -1, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
	15, 15, -1, -1, 3, 2, -1, -1, -1, -1, -1, 99, 0, -1, -1, -1,
	-1, 13, 13, 15, 15, 14, 14, 14, 12, 12, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 15, 9, 7, 8, 15, 6, 4, 5, 1, 10, 10, 11,
	11, 11, 11, 11,
};

// operators that group right to left
bool g_rightToLeft[TOKEN_CHARACTER] =
{
	false, false, true, true, true, true, true, true, true, true, true, true, true, true, true, true,
	true, true, false, false, true, true, false, false, false, false, false, false, false, false, false, false,
	false, false, false, true, true, false, false, false, false, false, false, false, false, false, false, false,
	false, false, false, false, true, false, false, false, true, false, false, false, false, false, false, false,
	false, false, false, false,
};

// values an operator needs beyond the one it leaves on the stack
int g_operandsNeeded[TOKEN_CHARACTER] =
{
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 1, 0, 0, 1, 1, 1, 1, 1, 0, 1, -1, 1, -1, 0,
	0, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 0,
};

/*
=============
Eval::CanPushValue
=============
*/
bool Eval::CanPushValue()
{
	if ( !m_valStackPos )
		return true;
	if ( m_valStackPos == MAX_EVAL_STACK )
		throw EvalException( va( "evaluation stack overflow - expression is too complex" ) );
	return m_expectValue;
}

/*
=============
Eval::IsExpectingValue
=============
*/
bool Eval::IsExpectingValue()
{
	if ( !m_valStackPos )
		return true;
	return m_expectValue;
}

/*
=============
Eval::PushInt
=============
*/
bool Eval::PushInt( int value )
{
	if ( !CanPushValue() )
		return false;
	m_valStack[m_valStackPos].type = TOKEN_INTEGER;
	m_valStack[m_valStackPos].intValue = value;
	m_valStackPos++;
	m_expectValue = false;
	return true;
}

/*
=============
Eval::PushFloat
=============
*/
bool Eval::PushFloat( double value )
{
	if ( !CanPushValue() )
		return false;
	m_valStack[m_valStackPos].type = TOKEN_FLOAT;
	m_valStack[m_valStackPos].floatValue = value;
	m_valStackPos++;
	m_expectValue = false;
	return true;
}

/*
=============
Eval::PushString
=============
*/
bool Eval::PushString( const char *value )
{
	if ( !CanPushValue() )
		return false;
	m_valStack[m_valStackPos].type = TOKEN_STRING;
	m_valStack[m_valStackPos].stringValue = _strdup( value );
	m_valStackPos++;
	m_expectValue = false;
	return true;
}

/*
=============
Eval_CopyValue
=============
*/
// Dead-code reconstruction (not original source)
void Eval_CopyValue( EvalValue *dest, const EvalValue *src )
{
	*dest = *src;
	if ( src->type == TOKEN_STRING )
		dest->stringValue = _strdup( src->stringValue );
}

/*
=============
Eval_FreeValue
=============
*/
// Dead-code reconstruction (not original source)
void Eval_FreeValue( EvalValue *value )
{
	if ( value->type == TOKEN_STRING )
		free( value->stringValue );
	value->type = TOKEN_ERROR;
}

/*
=============
Eval::PushOperator
=============
*/
bool Eval::PushOperator( int op )
{
	char precedence;
	bool lowerPrecedence;
	bool sameGroup;

	if ( g_precedence[op] < 0 )
		return false;

	if ( op == TOKEN_RPAREN )
	{
		if ( !m_parenDepth )
			return false;
	}
	else if ( op == TOKEN_LPAREN )
	{
		if ( m_valStackPos && !m_expectValue )
			return false;
		m_parenDepth++;
	}
	else if ( op == TOKEN_ADD )
	{
		if ( IsExpectingValue() )
			op = TOKEN_PLUS;
	}
	else if ( op == TOKEN_SUBTRACT )
	{
		if ( IsExpectingValue() )
			op = TOKEN_NEGATE;
	}
	else
	{
		assert( op >= 0 && op < ARRAY_COUNT( g_precedence ) );
	}

	precedence = g_precedence[op];
	while ( m_opStackPos > 0 )
	{
		lowerPrecedence = g_precedence[m_opStack[m_opStackPos - 1]] > precedence;
		sameGroup = g_precedence[m_opStack[m_opStackPos - 1]] == precedence && !g_rightToLeft[m_opStack[m_opStackPos - 1]];
		if ( !lowerPrecedence && !sameGroup )
			break;
		if ( m_opStack[m_opStackPos - 1] == TOKEN_LPAREN )
		{
			if ( op != TOKEN_RPAREN )
				break;
			m_parenDepth--;
			m_opStackPos--;
			m_expectValue = false;
			return true;
		}
		if ( !ApplyOperator() )
			return false;
	}

	if ( op == TOKEN_COLON )
	{
		if ( !m_parenDepth )
			return false;
		if ( !m_opStackPos || m_opStack[m_opStackPos - 1] != TOKEN_QUESTION )
			throw EvalException( va( "found ':' without preceding '?' in expression of type 'a ? b : c'" ) );
	}

	if ( m_opStackPos == MAX_EVAL_STACK )
		throw EvalException( va( "evaluation stack overflow - expression is too complex" ) );
	m_opStack[m_opStackPos] = op;
	m_opStackPos++;
	m_expectValue = true;
	return true;
}

/*
=============
Eval::GetResult
=============
*/
EvalValue Eval::GetResult()
{
	try
	{
		if ( m_parenDepth )
			throw EvalException( va( "missing ')'" ) );
		while ( ApplyOperator() )
			;
		assert( m_opStackPos == 0 );
		if ( m_valStackPos > 1 )
			throw EvalException( va( "extra operand (for example, 'a b +')" ) );
	}
	catch ( Exception &e )
	{
		while ( m_valStackPos > 0 )
		{
			m_valStackPos--;
			if ( m_valStack[m_valStackPos].type == TOKEN_STRING )
				free( m_valStack[m_valStackPos].stringValue );
		}
		m_opStackPos = 0;
		throw e;
	}
	return m_valStack[0];
}

/*
=============
Eval_ValueToFloat
=============
*/
// Dead-code reconstruction (not original source)
double Eval_ValueToFloat( const EvalValue *value )
{
	if ( value->type == TOKEN_INTEGER )
		return value->intValue;
	return value->floatValue;
}

/*
=============
Eval::ConvertToFloat
=============
*/
void Eval::ConvertToFloat()
{
	assert( m_valStackPos >= 1 );
	if ( m_valStack[m_valStackPos - 1].type == TOKEN_STRING )
		throw EvalException( "operation not valid on strings" );
	if ( m_valStack[m_valStackPos - 1].type != TOKEN_FLOAT )
	{
		m_valStack[m_valStackPos - 1].floatValue = m_valStack[m_valStackPos - 1].intValue;
		m_valStack[m_valStackPos - 1].type = TOKEN_FLOAT;
	}
}

/*
=============
Eval_ValuesEqual
=============
*/
// Dead-code reconstruction (not original source)
bool Eval_ValuesEqual( const EvalValue *a, const EvalValue *b )
{
	if ( a->type != b->type )
		return false;
	if ( a->type == TOKEN_STRING )
		return !_stricmp( a->stringValue, b->stringValue );
	if ( a->type == TOKEN_FLOAT )
		return a->floatValue == b->floatValue;
	return a->intValue == b->intValue;
}

/*
=============
Eval::MatchTypes
=============
*/
void Eval::MatchTypes()
{
	if ( m_valStackPos < 2 )
		throw EvalException( va( "missing operand (for example, 'a + ' or ' / b')" ) );
	if ( m_valStack[m_valStackPos - 2].type == TOKEN_STRING || m_valStack[m_valStackPos - 1].type == TOKEN_STRING )
		throw EvalException( "operation not valid on strings" );
	if ( m_valStack[m_valStackPos - 2].type != m_valStack[m_valStackPos - 1].type )
	{
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_INTEGER )
		{
			m_valStack[m_valStackPos - 2].floatValue = m_valStack[m_valStackPos - 2].intValue;
			m_valStack[m_valStackPos - 2].type = TOKEN_FLOAT;
		}
		else
		{
			m_valStack[m_valStackPos - 1].floatValue = m_valStack[m_valStackPos - 1].intValue;
			m_valStack[m_valStackPos - 1].type = TOKEN_FLOAT;
		}
	}
}

/*
=============
Eval::ConvertToInt
=============
*/
void Eval::ConvertToInt()
{
	if ( m_valStackPos < 2 )
		throw EvalException( va( "missing operand (for example, 'a + ' or ' / b')" ) );
	if ( m_valStack[m_valStackPos - 2].type == TOKEN_STRING || m_valStack[m_valStackPos - 1].type == TOKEN_STRING )
		throw EvalException( "operation not valid on strings" );
	if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
	{
		m_valStack[m_valStackPos - 2].intValue = (int)m_valStack[m_valStackPos - 2].floatValue;
		m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
	}
	if ( m_valStack[m_valStackPos - 1].type == TOKEN_FLOAT )
	{
		m_valStack[m_valStackPos - 1].intValue = (int)m_valStack[m_valStackPos - 1].floatValue;
		m_valStack[m_valStackPos - 1].type = TOKEN_INTEGER;
	}
}

/*
=============
Eval::ConvertToBool
=============
*/
void Eval::ConvertToBool()
{
	if ( m_valStackPos < 2 )
		throw EvalException( va( "missing operand (for example, 'a + ' or ' / b')" ) );
	if ( m_valStack[m_valStackPos - 2].type == TOKEN_STRING || m_valStack[m_valStackPos - 1].type == TOKEN_STRING )
		throw EvalException( "operation not valid on strings" );
	if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
	{
		m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].floatValue != 0.0;
		m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
	}
	else
	{
		m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].intValue != 0;
	}
	if ( m_valStack[m_valStackPos - 1].type == TOKEN_FLOAT )
	{
		m_valStack[m_valStackPos - 1].intValue = m_valStack[m_valStackPos - 1].floatValue != 0.0;
		m_valStack[m_valStackPos - 1].type = TOKEN_INTEGER;
	}
	else
	{
		m_valStack[m_valStackPos - 1].intValue = m_valStack[m_valStackPos - 1].intValue != 0;
	}
}

/*
=============
Eval::IsIncomplete
=============
*/
bool Eval::IsIncomplete()
{
	int opIndex;
	int valuesNeeded;

	valuesNeeded = 1;
	for ( opIndex = 0; opIndex < m_opStackPos; opIndex++ )
		valuesNeeded += g_operandsNeeded[m_opStack[opIndex]];
	if ( valuesNeeded != m_valStackPos )
		return true;
	return false;
}

/*
=============
Eval::GetImageArgument
=============
*/
GfxImage *Eval::GetImageArgument()
{
	GfxImage *image;

	if ( m_valStack[m_valStackPos - 1].type != TOKEN_STRING )
		throw EvalException( "imageWidth requires a single argument of a texture name" );
	image = Image_FindExisting( NULL, m_valStack[m_valStackPos - 1].stringValue, MAPTYPE_2D, false, 0, 0 );
	if ( !image )
		throw EvalException( "imageWidth refers to image '%s' that wasn't already used in the textureTable." );
	return image;
}

/*
=============
Eval::ApplyOperator
=============
*/
bool Eval::ApplyOperator()
{
	int choice;
	double quotient;

	if ( !m_opStackPos )
		return false;

	m_opStackPos--;
	if ( m_opStack[m_opStackPos] == TOKEN_LPAREN )
		return true;
	if ( m_opStack[m_opStackPos] == TOKEN_QUESTION )
		throw EvalException( va( "found '?' with no following ':' in expression of type 'a ? b : c'" ) );
	if ( !m_valStackPos )
		throw EvalException( va( "missing operand (for example, 'a + ' or ' / b')" ) );

	switch ( m_opStack[m_opStackPos] )
	{
	case TOKEN_NEGATE:
		if ( m_valStack[m_valStackPos - 1].type == TOKEN_INTEGER )
			m_valStack[m_valStackPos - 1].intValue = -m_valStack[m_valStackPos - 1].intValue;
		else if ( m_valStack[m_valStackPos - 1].type == TOKEN_FLOAT )
			m_valStack[m_valStackPos - 1].floatValue = -m_valStack[m_valStackPos - 1].floatValue;
		else
			throw EvalException( "cannot negate strings" );
		break;
	case TOKEN_LOGICAL_NOT:
		if ( m_valStack[m_valStackPos - 1].type == TOKEN_FLOAT )
			m_valStack[m_valStackPos - 1].intValue = m_valStack[m_valStackPos - 1].floatValue == 0.0;
		else if ( m_valStack[m_valStackPos - 1].type == TOKEN_INTEGER )
			m_valStack[m_valStackPos - 1].intValue = !m_valStack[m_valStackPos - 1].intValue;
		else
			throw EvalException( "cannot logical invert strings" );
		m_valStack[m_valStackPos - 1].type = TOKEN_INTEGER;
		break;
	case TOKEN_BIT_NOT:
		if ( m_valStack[m_valStackPos - 1].type == TOKEN_FLOAT )
		{
			m_valStack[m_valStackPos - 1].intValue = (int)m_valStack[m_valStackPos - 1].floatValue;
			m_valStack[m_valStackPos - 1].type = TOKEN_INTEGER;
		}
		else if ( m_valStack[m_valStackPos - 2].type == TOKEN_STRING )
		{
			throw EvalException( "cannot bitwise invert strings" );
		}
		m_valStack[m_valStackPos - 1].intValue = ~m_valStack[m_valStackPos - 1].intValue;
		break;
	case TOKEN_SIN:
		ConvertToFloat();
		m_valStack[m_valStackPos - 1].floatValue = sin( m_valStack[m_valStackPos - 1].floatValue * M_PI / 180.0 );
		break;
	case TOKEN_COS:
		ConvertToFloat();
		m_valStack[m_valStackPos - 1].floatValue = cos( m_valStack[m_valStackPos - 1].floatValue * M_PI / 180.0 );
		break;
	case TOKEN_TAN:
		ConvertToFloat();
		m_valStack[m_valStackPos - 1].floatValue = tan( m_valStack[m_valStackPos - 1].floatValue * M_PI / 180.0 );
		break;
	case TOKEN_ASIN:
		ConvertToFloat();
		if ( m_valStack[m_valStackPos - 1].floatValue < -1.01f || m_valStack[m_valStackPos - 1].floatValue > 1.01f )
			throw EvalException( va( "tried to take asin of %g", m_valStack[m_valStackPos - 1].floatValue ) );
		if ( m_valStack[m_valStackPos - 1].floatValue < -1.0 )
			m_valStack[m_valStackPos - 1].floatValue = -1.0;
		else if ( m_valStack[m_valStackPos - 1].floatValue > 1.0 )
			m_valStack[m_valStackPos - 1].floatValue = 1.0;
		m_valStack[m_valStackPos - 1].floatValue = asin( m_valStack[m_valStackPos - 1].floatValue ) * ( 180.0f / M_PI );
		break;
	case TOKEN_ACOS:
		ConvertToFloat();
		if ( m_valStack[m_valStackPos - 1].floatValue < -1.01f || m_valStack[m_valStackPos - 1].floatValue > 1.01f )
			throw EvalException( va( "tried to take acos of %g", m_valStack[m_valStackPos - 1].floatValue ) );
		if ( m_valStack[m_valStackPos - 1].floatValue < -1.0 )
			m_valStack[m_valStackPos - 1].floatValue = -1.0;
		else if ( m_valStack[m_valStackPos - 1].floatValue > 1.0 )
			m_valStack[m_valStackPos - 1].floatValue = 1.0;
		m_valStack[m_valStackPos - 1].floatValue = acos( m_valStack[m_valStackPos - 1].floatValue ) * ( 180.0f / M_PI );
		break;
	case TOKEN_ATAN:
		ConvertToFloat();
		m_valStack[m_valStackPos - 1].floatValue = atan( m_valStack[m_valStackPos - 1].floatValue ) * ( 180.0f / M_PI );
		break;
	case TOKEN_FLOOR:
		ConvertToFloat();
		m_valStack[m_valStackPos - 1].intValue = (int)floor( m_valStack[m_valStackPos - 1].floatValue );
		m_valStack[m_valStackPos - 1].type = TOKEN_INTEGER;
		break;
	case TOKEN_CEIL:
		ConvertToFloat();
		m_valStack[m_valStackPos - 1].intValue = (int)ceil( m_valStack[m_valStackPos - 1].floatValue );
		m_valStack[m_valStackPos - 1].type = TOKEN_INTEGER;
		break;
	case TOKEN_ROUND:
		ConvertToFloat();
		m_valStack[m_valStackPos - 1].intValue = (int)floor( m_valStack[m_valStackPos - 1].floatValue + 0.5 );
		m_valStack[m_valStackPos - 1].type = TOKEN_INTEGER;
		break;
	case TOKEN_SGN:
		ConvertToFloat();
		if ( m_valStack[m_valStackPos - 1].floatValue < 0.0 )
			m_valStack[m_valStackPos - 1].intValue = -1;
		else if ( m_valStack[m_valStackPos - 1].floatValue > 0.0 )
			m_valStack[m_valStackPos - 1].intValue = 1;
		else
			m_valStack[m_valStackPos - 1].intValue = 0;
		m_valStack[m_valStackPos - 1].type = TOKEN_INTEGER;
		break;
	case TOKEN_ABS:
		ConvertToFloat();
		if ( m_valStack[m_valStackPos - 1].floatValue < 0.0 )
		{
			m_valStack[m_valStackPos - 1].floatValue = -m_valStack[m_valStackPos - 1].floatValue;
			break;
		}
		// Fall through.
	case TOKEN_PLUS:
		break;
	case TOKEN_SQRT:
		ConvertToFloat();
		if ( m_valStack[m_valStackPos - 1].floatValue < -0.01f )
			throw EvalException( va( "tried to take sqrt of %g", m_valStack[m_valStackPos - 1].floatValue ) );
		if ( m_valStack[m_valStackPos - 1].floatValue < 0.0 )
			m_valStack[m_valStackPos - 1].floatValue = 0.0;
		else
			m_valStack[m_valStackPos - 1].floatValue = sqrt( m_valStack[m_valStackPos - 1].floatValue );
		break;
	case TOKEN_LN:
		ConvertToFloat();
		if ( m_valStack[m_valStackPos - 1].floatValue <= 0.0 )
			throw EvalException( va( "tried to take ln of %g", m_valStack[m_valStackPos - 1].floatValue ) );
		m_valStack[m_valStackPos - 1].floatValue = log( m_valStack[m_valStackPos - 1].floatValue );
		break;
	case TOKEN_EXP:
		ConvertToFloat();
		m_valStack[m_valStackPos - 1].floatValue = exp( m_valStack[m_valStackPos - 1].floatValue );
		break;
	case TOKEN_IMAGE_WIDTH:
		m_valStack[m_valStackPos - 1].floatValue = GetImageArgument()->width;
		m_valStack[m_valStackPos - 1].type = TOKEN_FLOAT;
		break;
	case TOKEN_IMAGE_HEIGHT:
		m_valStack[m_valStackPos - 1].floatValue = GetImageArgument()->height;
		m_valStack[m_valStackPos - 1].type = TOKEN_FLOAT;
		break;
	case TOKEN_ADD:
		if ( m_valStackPos >= 2 && m_valStack[m_valStackPos - 2].type == TOKEN_STRING && m_valStack[m_valStackPos - 1].type == TOKEN_STRING )
		{
			int length[2];
			length[0] = strlen( m_valStack[m_valStackPos - 2].stringValue );
			length[1] = strlen( m_valStack[m_valStackPos - 1].stringValue );
			char *string = (char *)malloc( length[0] + length[1] + 1 );
			memcpy( string, m_valStack[m_valStackPos - 2].stringValue, length[0] );
			memcpy( string + length[0], m_valStack[m_valStackPos - 1].stringValue, length[1] + 1 );
			free( m_valStack[m_valStackPos - 2].stringValue );
			free( m_valStack[m_valStackPos - 1].stringValue );
			m_valStack[m_valStackPos - 2].stringValue = string;
			m_valStackPos--;
			break;
		}
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
			m_valStack[m_valStackPos - 2].floatValue += m_valStack[m_valStackPos - 1].floatValue;
		else
			m_valStack[m_valStackPos - 2].intValue += m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_SUBTRACT:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
			m_valStack[m_valStackPos - 2].floatValue -= m_valStack[m_valStackPos - 1].floatValue;
		else
			m_valStack[m_valStackPos - 2].intValue -= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_MULTIPLY:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
			m_valStack[m_valStackPos - 2].floatValue *= m_valStack[m_valStackPos - 1].floatValue;
		else
			m_valStack[m_valStackPos - 2].intValue *= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_DIVIDE:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
		{
			if ( m_valStack[m_valStackPos - 1].floatValue == 0.0 )
				throw EvalException( va( "divide by zero" ) );
			m_valStack[m_valStackPos - 2].floatValue /= m_valStack[m_valStackPos - 1].floatValue;
		}
		else
		{
			if ( !m_valStack[m_valStackPos - 1].intValue )
				throw EvalException( va( "divid by zero" ) );
			m_valStack[m_valStackPos - 2].intValue /= m_valStack[m_valStackPos - 1].intValue;
		}
		m_valStackPos--;
		break;
	case TOKEN_MODULUS:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
		{
			if ( m_valStack[m_valStackPos - 1].floatValue == 0.0 )
				throw EvalException( va( "divid by zero" ) );
			quotient = floor( m_valStack[m_valStackPos - 2].floatValue / m_valStack[m_valStackPos - 1].floatValue );
			m_valStack[m_valStackPos - 2].floatValue = m_valStack[m_valStackPos - 2].floatValue - quotient * m_valStack[m_valStackPos - 1].floatValue;
		}
		else
		{
			if ( !m_valStack[m_valStackPos - 1].intValue )
				throw EvalException( va( "divid by zero" ) );
			m_valStack[m_valStackPos - 2].intValue %= m_valStack[m_valStackPos - 1].intValue;
		}
		m_valStackPos--;
		break;
	case TOKEN_SHIFT_LEFT:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
			m_valStack[m_valStackPos - 2].floatValue *= pow( 2.0, m_valStack[m_valStackPos - 1].floatValue );
		else
			m_valStack[m_valStackPos - 2].intValue <<= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_SHIFT_RIGHT:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
			m_valStack[m_valStackPos - 2].floatValue *= pow( 2.0, -m_valStack[m_valStackPos - 1].floatValue );
		else
			m_valStack[m_valStackPos - 2].intValue >>= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_BIT_AND:
		ConvertToInt();
		m_valStack[m_valStackPos - 2].intValue &= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_BIT_OR:
		ConvertToInt();
		m_valStack[m_valStackPos - 2].intValue |= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_BIT_XOR:
		ConvertToInt();
		m_valStack[m_valStackPos - 2].intValue ^= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_LOGICAL_AND:
		ConvertToBool();
		m_valStack[m_valStackPos - 2].intValue &= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_LOGICAL_OR:
		ConvertToBool();
		m_valStack[m_valStackPos - 2].intValue |= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_LOGICAL_XOR:
		ConvertToBool();
		m_valStack[m_valStackPos - 2].intValue ^= m_valStack[m_valStackPos - 1].intValue;
		m_valStackPos--;
		break;
	case TOKEN_EQUAL:
		if ( m_valStackPos >= 2 && m_valStack[m_valStackPos - 2].type == TOKEN_STRING && m_valStack[m_valStackPos - 1].type == TOKEN_STRING )
		{
			bool equal = !_stricmp( m_valStack[m_valStackPos - 2].stringValue, m_valStack[m_valStackPos - 1].stringValue );
			free( m_valStack[m_valStackPos - 2].stringValue );
			free( m_valStack[m_valStackPos - 1].stringValue );
			m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
			m_valStack[m_valStackPos - 2].intValue = equal;
			m_valStackPos--;
			break;
		}
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].floatValue == m_valStack[m_valStackPos - 1].floatValue;
			m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].intValue == m_valStack[m_valStackPos - 1].intValue;
		}
		m_valStackPos--;
		break;
	case TOKEN_NOT_EQUAL:
		if ( m_valStackPos >= 2 && m_valStack[m_valStackPos - 2].type == TOKEN_STRING && m_valStack[m_valStackPos - 1].type == TOKEN_STRING )
		{
			bool equal = !_stricmp( m_valStack[m_valStackPos - 2].stringValue, m_valStack[m_valStackPos - 1].stringValue );
			free( m_valStack[m_valStackPos - 2].stringValue );
			free( m_valStack[m_valStackPos - 1].stringValue );
			m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
			m_valStack[m_valStackPos - 2].intValue = !equal;
			m_valStackPos--;
			break;
		}
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].floatValue != m_valStack[m_valStackPos - 1].floatValue;
			m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].intValue != m_valStack[m_valStackPos - 1].intValue;
		}
		m_valStackPos--;
		break;
	case TOKEN_LESS:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].floatValue < m_valStack[m_valStackPos - 1].floatValue;
			m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].intValue < m_valStack[m_valStackPos - 1].intValue;
		}
		m_valStackPos--;
		break;
	case TOKEN_LESS_EQUAL:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].floatValue <= m_valStack[m_valStackPos - 1].floatValue;
			m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].intValue <= m_valStack[m_valStackPos - 1].intValue;
		}
		m_valStackPos--;
		break;
	case TOKEN_GREATER:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].floatValue > m_valStack[m_valStackPos - 1].floatValue;
			m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].intValue > m_valStack[m_valStackPos - 1].intValue;
		}
		m_valStackPos--;
		break;
	case TOKEN_GREATER_EQUAL:
		MatchTypes();
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_FLOAT )
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].floatValue >= m_valStack[m_valStackPos - 1].floatValue;
			m_valStack[m_valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			m_valStack[m_valStackPos - 2].intValue = m_valStack[m_valStackPos - 2].intValue >= m_valStack[m_valStackPos - 1].intValue;
		}
		m_valStackPos--;
		break;
	case TOKEN_COLON:
		if ( m_valStackPos < 3 )
			throw EvalException( va( "missing operand (for example, 'a + ' or ' / b')" ) );
		if ( m_valStack[m_valStackPos - 3].type == TOKEN_FLOAT )
			choice = m_valStack[m_valStackPos - 3].floatValue != 0.0 ? -2 : -1;
		else if ( m_valStack[m_valStackPos - 3].type == TOKEN_INTEGER )
			choice = m_valStack[m_valStackPos - 3].intValue != 0 ? -2 : -1;
		else
			throw EvalException( "can only switch on numbers" );
		if ( m_valStack[m_valStackPos - 2].type == TOKEN_STRING && m_valStack[m_valStackPos - 1].type == TOKEN_STRING )
			free( m_valStack[m_valStackPos + 1 - choice].stringValue );
		else
			MatchTypes();
		m_valStack[m_valStackPos - 3] = m_valStack[m_valStackPos + choice];
		m_valStackPos -= 2;
		m_opStackPos--;
		break;
	case TOKEN_ADD_ASSIGN:
	case TOKEN_SUBTRACT_ASSIGN:
	case TOKEN_MULTIPLY_ASSIGN:
	case TOKEN_DIVIDE_ASSIGN:
	case TOKEN_MODULUS_ASSIGN:
	case TOKEN_SHIFT_LEFT_ASSIGN:
	case TOKEN_SHIFT_RIGHT_ASSIGN:
	case TOKEN_AND_ASSIGN:
	case TOKEN_OR_ASSIGN:
	case TOKEN_XOR_ASSIGN:
	case TOKEN_ASSIGN:
		throw EvalException( "assignment not allowed" );
	default:
		assertFail( "unknown operator type" );
		return false;
	}
	return true;
}
