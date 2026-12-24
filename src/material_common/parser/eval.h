/*
===========================================================================
Call of Duty: World at War converter tools.

Material template tokenizer and expressions.
===========================================================================
*/

#ifndef EVAL_H
#define EVAL_H

#include "../exceptions.h"

#define MAX_EVAL_STACK		1024

class EvalException : public Exception
{
public:

	/*
	=============
	EvalException::EvalException
	=============
	*/
	EvalException( const char *msg ) : Exception( msg ) {}
};

struct EvalValue
{
	int type;
	union
	{
		int intValue;
		double floatValue;
		char *stringValue;
	};
};

class Eval
{
public:

	/*
	=============
	Eval::Eval
	=============
	*/
	Eval() : m_opStackPos( 0 ), m_valStackPos( 0 ), m_parenDepth( 0 ), m_expectValue( false ) {}

	bool PushInt( int value );
	bool PushFloat( double value );
	bool PushString( const char *value );
	bool PushOperator( int op );
	bool IsIncomplete();
	EvalValue GetResult();

private:
	bool CanPushValue();
	bool IsExpectingValue();
	void ConvertToFloat();
	void MatchTypes();
	void ConvertToInt();
	void ConvertToBool();
	struct GfxImage *GetImageArgument();
	bool ApplyOperator();

	int m_opStack[MAX_EVAL_STACK];
	EvalValue m_valStack[MAX_EVAL_STACK];
	int m_opStackPos;
	int m_valStackPos;
	int m_parenDepth;
	bool m_expectValue;
};

#endif
