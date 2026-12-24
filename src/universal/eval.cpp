#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "eval.h"

char g_precedence[TOKEN_OPERATOR_COUNT] =
{
    99, 0, 3, 2, 11, 11, 13, 13, 12, 12, 12, 10, 10, 13, 7, 5, 6, 13, 2, 1, 8, 8, 9, 9, 9, 9
};

bool g_rightToLeft[TOKEN_OPERATOR_COUNT] =
{
    false, false, true, true, false, false, true, true, false, false, false, false, false, true, false, false, false, true, false, false, false, false, false, false, false, false
};

int g_operandsNeeded[TOKEN_OPERATOR_COUNT] =
{
    1, -1, 2, 0, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1
};

static void Eval_MatchTypes( Eval *eval )
{
	if ( eval->valStackPos < 2 )
		throw "missing operand (for example, 'a + ' or ' / b')";
	if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_STRING || eval->valStack[eval->valStackPos - 1].type == TOKEN_STRING )
		throw "operation not valid on strings";
	if ( eval->valStack[eval->valStackPos - 2].type != eval->valStack[eval->valStackPos - 1].type )
	{
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_INTEGER )
		{
			eval->valStack[eval->valStackPos - 2].floatValue = eval->valStack[eval->valStackPos - 2].intValue;
			eval->valStack[eval->valStackPos - 2].type = TOKEN_FLOAT;
		}
		else
		{
			eval->valStack[eval->valStackPos - 1].floatValue = eval->valStack[eval->valStackPos - 1].intValue;
			eval->valStack[eval->valStackPos - 1].type = TOKEN_FLOAT;
		}
	}
}

static void Eval_ConvertToInt( Eval *eval )
{
	if ( eval->valStackPos < 2 )
		throw "missing operand (for example, 'a + ' or ' / b')";
	if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_STRING || eval->valStack[eval->valStackPos - 1].type == TOKEN_STRING )
		throw "operation not valid on strings";
	if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
	{
		eval->valStack[eval->valStackPos - 2].intValue = (int)eval->valStack[eval->valStackPos - 2].floatValue;
		eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
	}
	if ( eval->valStack[eval->valStackPos - 1].type == TOKEN_FLOAT )
	{
		eval->valStack[eval->valStackPos - 1].intValue = (int)eval->valStack[eval->valStackPos - 1].floatValue;
		eval->valStack[eval->valStackPos - 1].type = TOKEN_INTEGER;
	}
}

static void Eval_ConvertToBool( Eval *eval )
{
	if ( eval->valStackPos < 2 )
		throw "missing operand (for example, 'a + ' or ' / b')";
	if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_STRING || eval->valStack[eval->valStackPos - 1].type == TOKEN_STRING )
		throw "operation not valid on strings";
	if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
	{
		eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].floatValue != 0.0;
		eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
	}
	else
	{
		eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].intValue != 0;
	}
	if ( eval->valStack[eval->valStackPos - 1].type == TOKEN_FLOAT )
	{
		eval->valStack[eval->valStackPos - 1].intValue = eval->valStack[eval->valStackPos - 1].floatValue != 0.0;
		eval->valStack[eval->valStackPos - 1].type = TOKEN_INTEGER;
	}
	else
	{
		eval->valStack[eval->valStackPos - 1].intValue = eval->valStack[eval->valStackPos - 1].intValue != 0;
	}
}

static bool Eval_ApplyOperator( Eval *eval )
{
	int choice;
	double quotient;

	if ( !eval->opStackPos )
		return false;

	eval->opStackPos--;
	if ( eval->opStack[eval->opStackPos] == TOKEN_LPAREN )
		return true;
	if ( eval->opStack[eval->opStackPos] == TOKEN_QUESTION )
		throw "found '?' with no following ':' in expression of type 'a ? b : c'";
	if ( !eval->valStackPos )
		throw "missing operand (for example, 'a + ' or ' / b')";

	switch ( eval->opStack[eval->opStackPos] )
	{
	case TOKEN_NEGATE:
		if ( eval->valStack[eval->valStackPos - 1].type == TOKEN_INTEGER )
			eval->valStack[eval->valStackPos - 1].intValue = -eval->valStack[eval->valStackPos - 1].intValue;
		else if ( eval->valStack[eval->valStackPos - 1].type == TOKEN_FLOAT )
			eval->valStack[eval->valStackPos - 1].floatValue = -eval->valStack[eval->valStackPos - 1].floatValue;
		else
			throw "cannot negate strings";
		break;
	case TOKEN_LOGICAL_NOT:
		if ( eval->valStack[eval->valStackPos - 1].type == TOKEN_FLOAT )
			eval->valStack[eval->valStackPos - 1].intValue = eval->valStack[eval->valStackPos - 1].floatValue == 0.0;
		else if ( eval->valStack[eval->valStackPos - 1].type == TOKEN_INTEGER )
			eval->valStack[eval->valStackPos - 1].intValue = !eval->valStack[eval->valStackPos - 1].intValue;
		else
			throw "cannot logical invert strings";
		eval->valStack[eval->valStackPos - 1].type = TOKEN_INTEGER;
		break;
	case TOKEN_BIT_NOT:
		if ( eval->valStack[eval->valStackPos - 1].type == TOKEN_FLOAT )
		{
			eval->valStack[eval->valStackPos - 1].intValue = (int)eval->valStack[eval->valStackPos - 1].floatValue;
			eval->valStack[eval->valStackPos - 1].type = TOKEN_INTEGER;
		}
		else if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_STRING )
		{
			throw "cannot bitwise invert strings";
		}
		eval->valStack[eval->valStackPos - 1].intValue = ~eval->valStack[eval->valStackPos - 1].intValue;
		break;
	case TOKEN_PLUS:
		break;
	case TOKEN_ADD:
		if ( eval->valStackPos >= 2 && eval->valStack[eval->valStackPos - 2].type == TOKEN_STRING && eval->valStack[eval->valStackPos - 1].type == TOKEN_STRING )
		{
			int length[2];
			length[0] = strlen( eval->valStack[eval->valStackPos - 2].stringValue );
			length[1] = strlen( eval->valStack[eval->valStackPos - 1].stringValue );
			char *string = (char *)malloc( length[0] + length[1] + 1 );
			memcpy( string, eval->valStack[eval->valStackPos - 2].stringValue, length[0] );
			memcpy( string + length[0], eval->valStack[eval->valStackPos - 1].stringValue, length[1] + 1 );
			free( eval->valStack[eval->valStackPos - 2].stringValue );
			free( eval->valStack[eval->valStackPos - 1].stringValue );
			eval->valStack[eval->valStackPos - 2].stringValue = string;
			eval->valStackPos--;
			break;
		}
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
			eval->valStack[eval->valStackPos - 2].floatValue += eval->valStack[eval->valStackPos - 1].floatValue;
		else
			eval->valStack[eval->valStackPos - 2].intValue += eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_SUBTRACT:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
			eval->valStack[eval->valStackPos - 2].floatValue -= eval->valStack[eval->valStackPos - 1].floatValue;
		else
			eval->valStack[eval->valStackPos - 2].intValue -= eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_MULTIPLY:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
			eval->valStack[eval->valStackPos - 2].floatValue *= eval->valStack[eval->valStackPos - 1].floatValue;
		else
			eval->valStack[eval->valStackPos - 2].intValue *= eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_DIVIDE:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
		{
			if ( eval->valStack[eval->valStackPos - 1].floatValue == 0.0 )
				throw "divide by zero";
			eval->valStack[eval->valStackPos - 2].floatValue /= eval->valStack[eval->valStackPos - 1].floatValue;
		}
		else
		{
			if ( !eval->valStack[eval->valStackPos - 1].intValue )
				throw "divide by zero";
			eval->valStack[eval->valStackPos - 2].intValue /= eval->valStack[eval->valStackPos - 1].intValue;
		}
		eval->valStackPos--;
		break;
	case TOKEN_MODULUS:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
		{
			if ( eval->valStack[eval->valStackPos - 1].floatValue == 0.0 )
				throw "divide by zero";
			quotient = floor( eval->valStack[eval->valStackPos - 2].floatValue / eval->valStack[eval->valStackPos - 1].floatValue );
			eval->valStack[eval->valStackPos - 2].floatValue = eval->valStack[eval->valStackPos - 2].floatValue - quotient * eval->valStack[eval->valStackPos - 1].floatValue;
		}
		else
		{
			if ( !eval->valStack[eval->valStackPos - 1].intValue )
				throw "divide by zero";
			eval->valStack[eval->valStackPos - 2].intValue %= eval->valStack[eval->valStackPos - 1].intValue;
		}
		eval->valStackPos--;
		break;
	case TOKEN_SHIFT_LEFT:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
			eval->valStack[eval->valStackPos - 2].floatValue *= pow( 2.0, eval->valStack[eval->valStackPos - 1].floatValue );
		else
			eval->valStack[eval->valStackPos - 2].intValue <<= eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_SHIFT_RIGHT:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
			eval->valStack[eval->valStackPos - 2].floatValue *= pow( 2.0, -eval->valStack[eval->valStackPos - 1].floatValue );
		else
			eval->valStack[eval->valStackPos - 2].intValue >>= eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_BIT_AND:
		Eval_ConvertToInt( eval );
		eval->valStack[eval->valStackPos - 2].intValue &= eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_BIT_OR:
		Eval_ConvertToInt( eval );
		eval->valStack[eval->valStackPos - 2].intValue |= eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_BIT_XOR:
		Eval_ConvertToInt( eval );
		eval->valStack[eval->valStackPos - 2].intValue ^= eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_LOGICAL_AND:
		Eval_ConvertToBool( eval );
		eval->valStack[eval->valStackPos - 2].intValue &= eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_LOGICAL_OR:
		Eval_ConvertToBool( eval );
		eval->valStack[eval->valStackPos - 2].intValue |= eval->valStack[eval->valStackPos - 1].intValue;
		eval->valStackPos--;
		break;
	case TOKEN_EQUAL:
		if ( eval->valStackPos >= 2 && eval->valStack[eval->valStackPos - 2].type == TOKEN_STRING && eval->valStack[eval->valStackPos - 1].type == TOKEN_STRING )
		{
			bool equal = !_stricmp( eval->valStack[eval->valStackPos - 2].stringValue, eval->valStack[eval->valStackPos - 1].stringValue );
			free( eval->valStack[eval->valStackPos - 2].stringValue );
			free( eval->valStack[eval->valStackPos - 1].stringValue );
			eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
			eval->valStack[eval->valStackPos - 2].intValue = equal;
			eval->valStackPos--;
			break;
		}
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].floatValue == eval->valStack[eval->valStackPos - 1].floatValue;
			eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].intValue == eval->valStack[eval->valStackPos - 1].intValue;
		}
		eval->valStackPos--;
		break;
	case TOKEN_NOT_EQUAL:
		if ( eval->valStackPos >= 2 && eval->valStack[eval->valStackPos - 2].type == TOKEN_STRING && eval->valStack[eval->valStackPos - 1].type == TOKEN_STRING )
		{
			bool equal = !_stricmp( eval->valStack[eval->valStackPos - 2].stringValue, eval->valStack[eval->valStackPos - 1].stringValue );
			free( eval->valStack[eval->valStackPos - 2].stringValue );
			free( eval->valStack[eval->valStackPos - 1].stringValue );
			eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
			eval->valStack[eval->valStackPos - 2].intValue = !equal;
			eval->valStackPos--;
			break;
		}
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].floatValue != eval->valStack[eval->valStackPos - 1].floatValue;
			eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].intValue != eval->valStack[eval->valStackPos - 1].intValue;
		}
		eval->valStackPos--;
		break;
	case TOKEN_LESS:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].floatValue < eval->valStack[eval->valStackPos - 1].floatValue;
			eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].intValue < eval->valStack[eval->valStackPos - 1].intValue;
		}
		eval->valStackPos--;
		break;
	case TOKEN_LESS_EQUAL:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].floatValue <= eval->valStack[eval->valStackPos - 1].floatValue;
			eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].intValue <= eval->valStack[eval->valStackPos - 1].intValue;
		}
		eval->valStackPos--;
		break;
	case TOKEN_GREATER:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].floatValue > eval->valStack[eval->valStackPos - 1].floatValue;
			eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].intValue > eval->valStack[eval->valStackPos - 1].intValue;
		}
		eval->valStackPos--;
		break;
	case TOKEN_GREATER_EQUAL:
		Eval_MatchTypes( eval );
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_FLOAT )
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].floatValue >= eval->valStack[eval->valStackPos - 1].floatValue;
			eval->valStack[eval->valStackPos - 2].type = TOKEN_INTEGER;
		}
		else
		{
			eval->valStack[eval->valStackPos - 2].intValue = eval->valStack[eval->valStackPos - 2].intValue >= eval->valStack[eval->valStackPos - 1].intValue;
		}
		eval->valStackPos--;
		break;
	case TOKEN_COLON:
		if ( eval->valStackPos < 3 )
			throw "missing operand (for example, 'a + ' or ' / b')";
		if ( eval->valStack[eval->valStackPos - 3].type == TOKEN_FLOAT )
			choice = eval->valStack[eval->valStackPos - 3].floatValue != 0.0 ? -2 : -1;
		else if ( eval->valStack[eval->valStackPos - 3].type == TOKEN_INTEGER )
			choice = eval->valStack[eval->valStackPos - 3].intValue != 0 ? -2 : -1;
		else
			throw "can only switch on numbers";
		if ( eval->valStack[eval->valStackPos - 2].type == TOKEN_STRING && eval->valStack[eval->valStackPos - 1].type == TOKEN_STRING )
			free( eval->valStack[eval->valStackPos + 1 - choice].stringValue );
		else
			Eval_MatchTypes( eval );
		eval->valStack[eval->valStackPos - 3] = eval->valStack[eval->valStackPos + choice];
		eval->valStackPos -= 2;
		eval->opStackPos--;
		break;
	default:
		return false;
	}
	return true;
}

bool Eval_PushOperator( Eval *eval, int op )
{
	char precedence;
	bool lowerPrecedence;
	bool sameGroup;

	if ( g_precedence[op] < 0 )
		return false;

	if ( op == TOKEN_RPAREN )
	{
		if ( !eval->parenDepth )
			return false;
	}
	else if ( op == TOKEN_LPAREN )
	{
		if ( eval->valStackPos && !eval->expectValue )
			return false;
		eval->parenDepth++;
	}
	else if ( op == TOKEN_ADD )
	{
		if ( !eval->valStackPos || eval->expectValue )
			op = TOKEN_PLUS;
	}
	else if ( op == TOKEN_SUBTRACT )
	{
		if ( !eval->valStackPos || eval->expectValue )
			op = TOKEN_NEGATE;
	}
	else
	{
		assert( op >= 0 && op < ARRAY_COUNT( g_precedence ) );
	}

	precedence = g_precedence[op];
	while ( eval->opStackPos > 0 )
	{
		lowerPrecedence = g_precedence[eval->opStack[eval->opStackPos - 1]] > precedence;
		sameGroup = g_precedence[eval->opStack[eval->opStackPos - 1]] == precedence && !g_rightToLeft[eval->opStack[eval->opStackPos - 1]];
		if ( !lowerPrecedence && !sameGroup )
			break;
		if ( eval->opStack[eval->opStackPos - 1] == TOKEN_LPAREN )
		{
			if ( op != TOKEN_RPAREN )
				break;
			eval->parenDepth--;
			eval->opStackPos--;
			eval->expectValue = false;
			return true;
		}
		if ( !Eval_ApplyOperator( eval ) )
			return false;
	}

	if ( op == TOKEN_COLON && ( !eval->opStackPos || eval->opStack[eval->opStackPos - 1] != TOKEN_QUESTION ) )
	{
		if ( !eval->parenDepth )
			return false;
		throw "found ':' without preceding '?' in expression of type 'a ? b : c'";
	}

	if ( eval->opStackPos == MAX_EVAL_STACK )
		throw "evaluation stack overflow - expression is too complex";
	eval->opStack[eval->opStackPos] = op;
	eval->opStackPos++;
	eval->expectValue = true;
	return true;
}

bool Eval_PushInt( Eval *eval, int value )
{
	if ( eval->valStackPos )
	{
		if ( eval->valStackPos == MAX_EVAL_STACK )
			throw "evaluation stack overflow - expression is too complex";
		if ( !eval->expectValue )
			return false;
	}
	eval->valStack[eval->valStackPos].type = TOKEN_INTEGER;
	eval->valStack[eval->valStackPos].intValue = value;
	eval->valStackPos++;
	eval->expectValue = false;
	return true;
}

bool Eval_PushFloat( Eval *eval, double value )
{
	if ( eval->valStackPos )
	{
		if ( eval->valStackPos == MAX_EVAL_STACK )
			throw "evaluation stack overflow - expression is too complex";
		if ( !eval->expectValue )
			return false;
	}
	eval->valStack[eval->valStackPos].type = TOKEN_FLOAT;
	eval->valStack[eval->valStackPos].floatValue = value;
	eval->valStackPos++;
	eval->expectValue = false;
	return true;
}

bool Eval_PushString( Eval *eval, const char *value )
{
	if ( eval->valStackPos )
	{
		if ( eval->valStackPos == MAX_EVAL_STACK )
			throw "evaluation stack overflow - expression is too complex";
		if ( !eval->expectValue )
			return false;
	}
	eval->valStack[eval->valStackPos].type = TOKEN_STRING;
	eval->valStack[eval->valStackPos].stringValue = _strdup( value );
	eval->valStackPos++;
	eval->expectValue = false;
	return true;
}

bool Eval_IsIncomplete( Eval *eval )
{
	int opIndex;
	int valuesNeeded;

	valuesNeeded = 1;
	for ( opIndex = 0; opIndex < eval->opStackPos; opIndex++ )
		valuesNeeded += g_operandsNeeded[eval->opStack[opIndex]];
	if ( valuesNeeded != eval->valStackPos )
		return true;
	return false;
}

EvalValue Eval_GetResult( Eval *eval )
{
	try
	{
		if ( eval->parenDepth )
			throw "missing ')'";
		while ( Eval_ApplyOperator( eval ) )
			;
		assert( eval->opStackPos == 0 );
		if ( eval->valStackPos > 1 )
			throw "extra operand (for example, 'a b +')";
	}
	catch ( ... )
	{
		while ( eval->valStackPos > 0 )
		{
			eval->valStackPos--;
			if ( eval->valStack[eval->valStackPos].type == TOKEN_STRING )
				free( eval->valStack[eval->valStackPos].stringValue );
		}
		eval->opStackPos = 0;
		throw;
	}
	return eval->valStack[0];
}
