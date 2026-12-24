#ifndef TEXTFACTORY_EVAL_H
#define TEXTFACTORY_EVAL_H

#define MAX_EVAL_STACK 1024
#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

enum EvalValueType
{
    TOKEN_FLOAT,
    TOKEN_INTEGER,
    TOKEN_STRING
};

enum EvalOperator
{
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_COLON,
    TOKEN_QUESTION,
    TOKEN_ADD,
    TOKEN_SUBTRACT,
    TOKEN_PLUS,
    TOKEN_NEGATE,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,
    TOKEN_MODULUS,
    TOKEN_SHIFT_LEFT,
    TOKEN_SHIFT_RIGHT,
    TOKEN_BIT_NOT,
    TOKEN_BIT_AND,
    TOKEN_BIT_OR,
    TOKEN_BIT_XOR,
    TOKEN_LOGICAL_NOT,
    TOKEN_LOGICAL_AND,
    TOKEN_LOGICAL_OR,
    TOKEN_EQUAL,
    TOKEN_NOT_EQUAL,
    TOKEN_LESS,
    TOKEN_LESS_EQUAL,
    TOKEN_GREATER,
    TOKEN_GREATER_EQUAL,
    TOKEN_OPERATOR_COUNT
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

struct Eval
{
    int opStack[MAX_EVAL_STACK];
    EvalValue valStack[MAX_EVAL_STACK];
    int opStackPos;
    int valStackPos;
    int parenDepth;
    bool expectValue;
};

bool Eval_PushInt( Eval *eval, int value );
bool Eval_PushFloat( Eval *eval, double value );
bool Eval_PushString( Eval *eval, const char *value );
bool Eval_PushOperator( Eval *eval, int op );
bool Eval_IsIncomplete( Eval *eval );
EvalValue Eval_GetResult( Eval *eval );

#endif
