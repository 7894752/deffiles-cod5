#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <setjmp.h>
#include <ctype.h>
#include "../convert_value.h"
#include "../shared/buildnumber.h"
#include <list>
#include <string>
#include <map>
#include <vector>
#include <set>
#include "q_shared.h"
#include "../universal/q_parse.h"
#include "../universal/eval.h"

#define STRING_TABLE_SIZE (1u << 18)

struct Symbol
{
    const char *name;
    const char *value;
    bool flag;
    bool used;
};

struct SymbolTable
{
    unsigned count;
    unsigned capacity;
    Symbol *symbols;
};

struct SourceLocation
{
    std::string file;
    int line;

    SourceLocation( const std::string &name ) : file( name ), line( 1 ) {}
};

typedef std::vector<std::pair<std::string, std::string> > DefineList;
typedef std::map<std::string, DefineList> AutoMapping;

struct Preprocessor
{
    ConvertValue *cv;
    char output[262144];
    unsigned outputLength;
    const char *input;
    bool suppressed;
    int includeDepth;
    std::string includeNames[8];
    const char *includeText[8];
    const char *savedInput[7];
    SymbolTable inputSymbols;
    SymbolTable symbols;
    SymbolTable undefinedSymbols;
    int blankLines;
    int maxBlankLines;
    int conditionalDepth;
    int conditionalType[256];
    int conditionalState[256];
    std::string outputDirectory;
    std::string outputExtension;
    std::vector<std::string> mappingFields;
    AutoMapping mappings;
    const char *templateText;
    std::string templateName;
};

struct CachedOutput
{
    std::string name;
    char *text;
    unsigned length;
    std::list<SourceLocation> sources;
    SymbolTable symbols;
    SymbolTable undefinedSymbols;

    CachedOutput() {}
    CachedOutput( const std::string &sourceName, const char *data, unsigned size,
                  const std::list<SourceLocation> &stack, const SymbolTable *sourceSymbols,
                  const SymbolTable *sourceUndefined );
};

struct CsvState
{
    ConvertValue *cv;
    const char *data[2];
    int nesting;
};

static char *stringHash[STRING_TABLE_SIZE];
static unsigned strCount;
static jmp_buf g_errorJmp;
static SymbolTable fileContents;
static char errorMessage[8192];
static const SymbolTable *comparisonTable;
static std::list<SourceLocation> fileStack;
static std::string currentTemplateName;
static std::map<std::string, CachedOutput> outputCache;

void Com_Error( errorParm_t code, const char *format, ... )
{
    va_list args;
    va_start( args, format );
    _vsnprintf( errorMessage, sizeof( errorMessage ), format, args );
    va_end( args );
    longjmp( g_errorJmp, 1 );
}

void Com_Printf( int channel, const char *format, ... )
{
}

void Com_PrintError( int channel, const char *format, ... )
{
    va_list args;
    va_start( args, format );
    _vsnprintf( errorMessage, sizeof( errorMessage ), format, args );
    va_end( args );
    printf( "Warning: %s\n", errorMessage );
}

static unsigned HashString( const char *text )
{
    unsigned hash = 0;
    for ( ; *text; text++ )
        hash = hash * 33 + *text;
    return hash;
}

static const char *InternString( const char *text )
{
    unsigned index = HashString( text ) & ( STRING_TABLE_SIZE - 1 );
    while ( stringHash[index] )
    {
        if ( !strcmp( text, stringHash[index] ) )
            return stringHash[index];
        index = ( index + 1 ) & ( STRING_TABLE_SIZE - 1 );
    }
    if ( ++strCount > STRING_TABLE_SIZE * 7 / 8 )
        Com_Error( ERR_FATAL, "string table overflow" );
    return stringHash[index] = _strdup( text );
}

static Symbol *FindSymbol( const SymbolTable *table, const char *name )
{
    if ( !table->symbols )
        return NULL;
    unsigned index = HashString( name ) & ( table->capacity - 1 );
    while ( table->symbols[index].name )
    {
        if ( !strcmp( table->symbols[index].name, name ) )
            return &table->symbols[index];
        index = ( index + 1 ) & ( table->capacity - 1 );
    }
    return NULL;
}

static void ReinsertSymbol( SymbolTable *table, const Symbol *symbol )
{
    unsigned index = HashString( symbol->name ) & ( table->capacity - 1 );
    while ( table->symbols[index].name )
        index = ( index + 1 ) & ( table->capacity - 1 );
    Symbol *entry = &table->symbols[index];
    *entry = *symbol;
}

static Symbol *SetSymbol( SymbolTable *table, const char *name, const char *value, bool flag )
{
    name = InternString( name );
    value = InternString( value );
    if ( !table->symbols )
    {
        table->capacity = 32;
        table->symbols = (Symbol *)malloc( table->capacity * sizeof( Symbol ) );
        memset( table->symbols, 0, table->capacity * sizeof( Symbol ) );
    }
    for ( ;; )
    {
        unsigned index = HashString( name ) & ( table->capacity - 1 );
        while ( table->symbols[index].name )
        {
            Symbol *symbol = &table->symbols[index];
            if ( symbol->name == name )
            {
                symbol->value = value;
                symbol->flag |= flag;
                return symbol;
            }
            index = ( index + 1 ) & ( table->capacity - 1 );
        }
        if ( table->count * 5 < table->capacity * 3 )
        {
            table->count++;
            Symbol *symbol = &table->symbols[index];
            symbol->name = name;
            symbol->value = value;
            symbol->flag = flag;
            symbol->used = false;
            return symbol;
        }
        unsigned oldCapacity = table->capacity;
        Symbol *oldSymbols = table->symbols;
        table->capacity *= 2;
        table->symbols = (Symbol *)malloc( table->capacity * sizeof( Symbol ) );
        memset( table->symbols, 0, table->capacity * sizeof( Symbol ) );
        for ( unsigned i = 0; i < oldCapacity; i++ )
        {
            if ( oldSymbols[i].name )
                ReinsertSymbol( table, &oldSymbols[i] );
        }
        free( oldSymbols );
    }
}

typedef unsigned (*SymbolCallback)( Symbol *, unsigned );

static unsigned ForEachSymbol( const SymbolTable *table, SymbolCallback callback, unsigned state )
{
    for ( unsigned i = 0; i < table->capacity; i++ )
    {
        if ( table->symbols[i].name )
            state = callback( &table->symbols[i], state );
    }
    return state;
}

static unsigned PrintSymbol( Symbol *symbol, unsigned column )
{
    char separator[] = ", ";
    char *text = va( "%s='%s'", symbol->name, symbol->value );
    unsigned length = strlen( text );
    if ( column )
    {
        printf( separator );
        column += 2;
    }
    if ( column + length >= 78 )
    {
        printf( "\n" );
        column = 0;
    }
    printf( text );
    return column + length;
}

static void PrintSymbols( const SymbolTable *table )
{
    ForEachSymbol( table, PrintSymbol, 0 );
    printf( "\n" );
}

static unsigned PrintSymbolDifference( Symbol *symbol, unsigned column )
{
    char separator[] = ", ";
    Symbol *other = FindSymbol( comparisonTable, symbol->name );
    if ( !other || other->value != symbol->value )
    {
        const char *otherValue = other ? other->value : "UNDEFINED";
        char *text = va( "%s='%s' || '%s'", symbol->name, symbol->value, otherValue );
        unsigned length = strlen( text );
        if ( column )
        {
            printf( separator );
            column += 2;
        }
        if ( column + length >= 78 )
        {
            printf( "\n" );
            column = 0;
        }
        printf( text );
        column += length;
    }
    return column;
}

static void PrintSymbolDifferences( const SymbolTable *table, const SymbolTable *other )
{
    comparisonTable = other;
    ForEachSymbol( table, PrintSymbolDifference, 0 );
    printf( "\n" );
}

static unsigned CompareSymbol( Symbol *symbol, unsigned equal )
{
    if ( !equal )
        return false;
    Symbol *other = FindSymbol( comparisonTable, symbol->name );
    if ( !other )
        return false;
    return other->value == symbol->value;
}

BOOL WINAPI DllMain( HINSTANCE instance, DWORD reason, LPVOID reserved )
{
    return TRUE;
}

static const char *PrependText( const char *prefix, const char *text )
{
    if ( !*prefix )
        return text;
    unsigned prefixLength = strlen( prefix );
    unsigned textLength = strlen( text );
    char *result = (char *)malloc( prefixLength + textLength + 2 );
    memcpy( result, prefix, prefixLength );
    result[prefixLength] = '\n';
    memcpy( result + prefixLength + 1, text, textLength + 1 );
    return result;
}

static char *UnescapeString( const char *text )
{
    unsigned length = strlen( text );
    char *result = (char *)malloc( length + 1 );
    unsigned src = 0, dest = 0;
    while ( src < length )
    {
        if ( text[src] == '\\' )
        {
            switch ( text[src + 1] )
            {
            case 'n':
                result[dest++] = '\n';
                src += 2;
                continue;
            case '"':
            case '\'':
            case '\\':
                src++;
                break;
            }
        }
        result[dest++] = text[src++];
    }
    result[dest] = 0;
    return result;
}

static const char *FindLineBreak( const char *text )
{
    return strstr( text, "\n" );
}

static void SplitLines( const char *text, unsigned length, std::vector<std::string> *lines )
{
    std::string line;
    unsigned offset = 0;
    while ( offset != length )
    {
        const char *newline = FindLineBreak( text + offset );
        unsigned end;
        if ( !newline )
            end = length;
        else
            end = newline - text;
        line.assign( text + offset, end - offset );
        lines->push_back( line );
        offset = end + 1;
    }
}

static const char *LoadTextFile( ConvertValue *cv, const char *filename )
{
    cv->AddSourceFile( filename );
    Symbol *entry = FindSymbol( &fileContents, filename );
    if ( entry )
        return entry->value;
    FILE *file = fopen( filename, "rt" );
    if ( !file )
    {
        Com_Error( ERR_FATAL, "Couldn't read file '%s'\n", filename );
        return NULL;
    }
    fseek( file, 0, SEEK_END );
    int length = ftell( file );
    fseek( file, 0, SEEK_SET );
    char *text = (char *)malloc( length * 2 + 1 );
    unsigned count = fread( text, 1, length, file );
    text[count] = 0;
    fclose( file );
    entry = SetSymbol( &fileContents, filename, text, false );
    free( text );
    return entry->value;
}

static void PropagateUsedSymbols( SymbolTable *source, SymbolTable *dest )
{
    for ( unsigned i = 0; i < source->capacity; i++ )
    {
        Symbol *symbol = &source->symbols[i];
        if ( symbol->name && symbol->used && !symbol->flag )
        {
            Symbol *other = FindSymbol( dest, symbol->name );
            if ( other )
                other->used = true;
        }
    }
}

static void PropagateUsedContext( Preprocessor *source, Preprocessor *dest )
{
    PropagateUsedSymbols( &source->symbols, &dest->symbols );
    for ( unsigned i = 0; i < source->undefinedSymbols.capacity; i++ )
    {
        const char *name = source->undefinedSymbols.symbols[i].name;
        if ( name )
            SetSymbol( &dest->undefinedSymbols, name, "", false );
    }
}

/*
Dead-code reconstruction (not original source): the verbose branch of
GetSymbolValue. Every caller inlines the function without the flag, so the
branch survives only in the unused out-of-line copy that the linker discards.
Its string constants and address fixups still shape the original link (four
constants placed after this function, 19 fixups counted in the relocation
table); the original statements are not known.
*/
static const char *GetSymbolValue( Preprocessor *context, const char *name, bool verbose = false )
{
    Symbol *symbol = FindSymbol( &context->symbols, name );
    const char *value = NULL;
    if ( symbol )
    {
        symbol->used = true;
        value = symbol->value;
    }
    if ( !value )
    {
        SetSymbol( &context->undefinedSymbols, name, "", false );
        value = "0";
    }
    if ( verbose )
    {
        printf( "%s='%s'", name, symbol ? value : "UNDEFINED" );
        printf( "\n" );
        printf( "%u symbols, %u undefined\n", context->symbols.count, context->undefinedSymbols.count );
        printf( "defined: " );
        PrintSymbols( &context->symbols );
        printf( "undefined: " );
        PrintSymbols( &context->undefinedSymbols );
        unsigned bytes = 0;
        for ( unsigned i = 0; i < STRING_TABLE_SIZE; i++ )
        {
            if ( stringHash[i] )
                bytes += strlen( stringHash[i] ) + 1;
        }
        printf( "%u strings, %u bytes, %u files\n", strCount, bytes, fileContents.count );
        PrintSymbols( &fileContents );
        if ( comparisonTable )
        {
            PrintSymbolDifferences( &context->symbols, comparisonTable );
            PrintSymbolDifferences( &context->undefinedSymbols, comparisonTable );
        }
        if ( strCount > STRING_TABLE_SIZE * 7 / 8 )
            printf( "Warning: %s\n", "string table overflow" );
        if ( errorMessage[0] )
            printf( "Warning: %s\n", errorMessage );
    }
    return value;
}

static void FreeSymbolTable( SymbolTable *table )
{
    free( table->symbols );
    memset( table, 0, sizeof( *table ) );
}

static const char *SkipSpaces( const char *text )
{
    while ( *text == ' ' || *text == '\t' )
        text++;
    return text;
}

static const char *SkipToEndOfLine( const char *text )
{
    while ( *text && *text != '\n' )
        text++;
    return text;
}

static unsigned ReadDigits( const char *text, char *token, unsigned size, unsigned length )
{
    while ( text[length] >= '0' && text[length] <= '9' )
    {
        char c = text[length];
        if ( length + 1 == size )
            Com_Error( ERR_FATAL, "token longer than %i chars\n", size );
        token[length++] = c;
    }
    return length;
}

static const char *ReadName( const char *text, char *token, unsigned size )
{
    unsigned length = 0;
    while ( text[length] && ( isalnum( text[length] ) || text[length] == '_' ) )
    {
        char c = text[length];
        if ( length + 1 == size )
            Com_Error( ERR_FATAL, "token longer than %i chars\n", size );
        token[length++] = c;
    }
    token[length] = 0;
    return text + length;
}

static const char *ReadNumber( const char *text, char *token, unsigned size, bool *integer )
{
    *integer = true;
    unsigned length = ReadDigits( text, token, size, 0 );
    if ( text[length] == '.' )
    {
        *integer = false;
        if ( length + 1 == size )
            Com_Error( ERR_FATAL, "token longer than %i chars\n", size );
        token[length++] = '.';
        length = ReadDigits( text, token, size, length );
    }
    if ( text[length] == 'e' || text[length] == 'E' )
    {
        *integer = false;
        char c = text[length];
        if ( length + 1 == size )
            Com_Error( ERR_FATAL, "token longer than %i chars\n", size );
        token[length++] = c;
        c = text[length];
        if ( c == '+' || c == '-' )
        {
            if ( length + 1 == size )
                Com_Error( ERR_FATAL, "token longer than %i chars\n", size );
            token[length++] = c;
        }
        length = ReadDigits( text, token, size, length );
    }
    token[length] = 0;
    return text + length;
}

static const char *ReadOperator( const char *text, int *op )
{
    switch ( *text )
    {
    case '(': *op = TOKEN_LPAREN; return text + 1;
    case ')': *op = TOKEN_RPAREN; return text + 1;
    case ':': *op = TOKEN_COLON; return text + 1;
    case '?': *op = TOKEN_QUESTION; return text + 1;
    case '+': *op = TOKEN_ADD; return text + 1;
    case '-': *op = TOKEN_SUBTRACT; return text + 1;
    case '*': *op = TOKEN_MULTIPLY; return text + 1;
    case '/': *op = TOKEN_DIVIDE; return text + 1;
    case '%': *op = TOKEN_MODULUS; return text + 1;
    case '~': *op = TOKEN_BIT_NOT; return text + 1;
    case '^': *op = TOKEN_BIT_XOR; return text + 1;
    case '&':
        if ( text[1] == '&' ) { *op = TOKEN_LOGICAL_AND; return text + 2; }
        *op = TOKEN_BIT_AND; return text + 1;
    case '|':
        if ( text[1] == '|' ) { *op = TOKEN_LOGICAL_OR; return text + 2; }
        *op = TOKEN_BIT_OR; return text + 1;
    case '!':
        if ( text[1] == '=' ) { *op = TOKEN_NOT_EQUAL; return text + 2; }
        *op = TOKEN_LOGICAL_NOT; return text + 1;
    case '=':
        if ( text[1] == '=' ) { *op = TOKEN_EQUAL; return text + 2; }
        break;
    case '<':
        if ( text[1] == '<' ) { *op = TOKEN_SHIFT_LEFT; return text + 2; }
        if ( text[1] == '=' ) { *op = TOKEN_LESS_EQUAL; return text + 2; }
        *op = TOKEN_LESS; return text + 1;
    case '>':
        if ( text[1] == '>' ) { *op = TOKEN_SHIFT_RIGHT; return text + 2; }
        if ( text[1] == '=' ) { *op = TOKEN_GREATER_EQUAL; return text + 2; }
        *op = TOKEN_GREATER; return text + 1;
    }
    Com_Error( ERR_FATAL, "unknown operator '%c'", *text );
    return text + 1;
}

static bool EvaluateExpression( Preprocessor *context )
{
    Eval eval;
    eval.opStackPos = 0;
    eval.valStackPos = 0;
    eval.parenDepth = 0;
    eval.expectValue = false;
    const char *input[16];
    input[0] = context->input;
    int depth = 0;
    char token[256];
    try
    {
        for ( ;; )
        {
            const char *text = input[depth];
            while ( *text == ' ' || *text == '\t' )
                text++;
            input[depth] = text;
            if ( !*text )
            {
                if ( depth )
                {
                    depth--;
                    continue;
                }
                break;
            }
            if ( depth == 0 && *text == '\n' )
                break;
            if ( isalpha( *text ) || *text == '_' )
            {
                input[depth] = ReadName( text, token, sizeof( token ) );
                if ( ++depth == 16 )
                    Com_Error( ERR_FATAL, "too much recursive macro expansion" );
                input[depth] = GetSymbolValue( context, token );
            }
            else if ( isdigit( *text ) || *text == '.' )
            {
                bool integer;
                input[depth] = ReadNumber( text, token, sizeof( token ), &integer );
                bool okay;
                if ( integer )
                    okay = Eval_PushInt( &eval, atoi( token ) );
                else
                    okay = Eval_PushFloat( &eval, atof( token ) );
                if ( !okay )
                    Com_Error( ERR_FATAL, "error evaluating expression" );
            }
            else
            {
                int op;
                input[depth] = ReadOperator( text, &op );
                Eval_PushOperator( &eval, op );
            }
        }
        context->input = input[0];
        EvalValue value = Eval_GetResult( &eval );
        switch ( value.type )
        {
        case TOKEN_FLOAT: return value.floatValue != 0;
        case TOKEN_INTEGER: return value.intValue != 0;
        case TOKEN_STRING:
            {
                bool result = value.stringValue[0] != 0;
                free( value.stringValue );
                return result;
            }
        default: return false;
        }
    }
    catch ( const char *error )
    {
        Com_Error( ERR_FATAL, "error in expression: %s", error );
    }
    return false;
}

static bool IsSymbolDefined( Preprocessor *context )
{
    char token[256];
    if ( context->conditionalState[context->conditionalDepth] )
    {
        context->input = SkipToEndOfLine( context->input );
        return false;
    }
    {
        const char *text = context->input;
        while ( *text == ' ' || *text == '\t' )
            text++;
        context->input = text;
    }
    context->input = ReadName( context->input, token, sizeof( token ) );
    Symbol *symbol = FindSymbol( &context->symbols, token );
    if ( symbol )
    {
        symbol->used = true;
        return true;
    }
    SetSymbol( &context->undefinedSymbols, token, "", false );
    return false;
}

static void PushConditional( Preprocessor *context, bool condition )
{
    if ( ++context->conditionalDepth >= 256 )
        Com_Error( ERR_FATAL, "max preprocessor conditional nesting exceeded" );
    context->conditionalType[context->conditionalDepth] = 1;
    if ( !context->conditionalState[context->conditionalDepth - 1] )
        context->conditionalState[context->conditionalDepth] = !condition;
    else
        context->conditionalState[context->conditionalDepth] = 3;
}

static void PrintDirectiveMessage( Preprocessor *context, bool error )
{
    char message[2048];
    const char *begin;
    const char *end;
    {
        const char *text = context->input;
        while ( *text == ' ' || *text == '\t' )
            text++;
        context->input = text;
    }
    if ( *context->input == '"' )
    {
        begin = ++context->input;
        while ( *context->input && *context->input != '\n' && *context->input != '"' )
            context->input++;
        end = context->input;
        context->input = SkipToEndOfLine( context->input );
    }
    else
    {
        begin = context->input;
        while ( *context->input && *context->input != '\n' )
            context->input++;
        end = context->input;
    }
    if ( context->conditionalState[context->conditionalDepth] )
        return;
    int length = min( sizeof( message ) - 1, end - begin );
    memcpy( message, begin, length );
    message[length] = 0;
    if ( error )
        Com_Error( ERR_FATAL, "template returned error: %s\n", message );
    else
        Com_PrintError( 0, "$warn: %s\n", message );
}

static bool SuppressOutput( Preprocessor *context )
{
    char message[2048];
    const char *begin;
    const char *end;
    {
        const char *text = context->input;
        while ( *text == ' ' || *text == '\t' )
            text++;
        context->input = text;
    }
    if ( *context->input == '"' )
    {
        begin = ++context->input;
        while ( *context->input && *context->input != '\n' && *context->input != '"' )
            context->input++;
        end = context->input;
        context->input = SkipToEndOfLine( context->input );
    }
    else
    {
        begin = context->input;
        while ( *context->input && *context->input != '\n' )
            context->input++;
        end = context->input;
    }
    if ( context->conditionalState[context->conditionalDepth] )
        return false;
    int length = min( sizeof( message ) - 1, end - begin );
    memcpy( message, begin, length );
    message[length] = 0;
    printf( "template suppressed output: %s\n", message );
    return context->suppressed = true;
}

static void CopySymbolTable( SymbolTable *dest, const SymbolTable *source )
{
    dest->count = source->count;
    dest->capacity = source->capacity;
    dest->symbols = (Symbol *)malloc( dest->capacity * sizeof( Symbol ) );
    memcpy( dest->symbols, source->symbols, dest->capacity * sizeof( Symbol ) );
}

static void CopyContextSymbols( Preprocessor *dest, const Preprocessor *source )
{
    memset( &dest->undefinedSymbols, 0, sizeof( dest->undefinedSymbols ) );
    memset( &dest->inputSymbols, 0, sizeof( dest->inputSymbols ) );
    dest->cv = source->cv;
    CopySymbolTable( &dest->symbols, &source->symbols );
    for ( unsigned i = 0; i < dest->symbols.capacity; i++ )
    {
        dest->symbols.symbols[i].used = false;
        dest->symbols.symbols[i].flag = false;
    }
}

static void CreatePath( const char *filename )
{
    char path[1024];
    for ( int i = 0; filename[i]; i++ )
    {
        if ( ( filename[i] == '\\' || filename[i] == '/' ) && i > 0 && filename[i - 1] != ':' )
        {
            path[i] = 0;
            CreateDirectory( path, NULL );
            path[i] = '\\';
        }
        else
            path[i] = filename[i];
    }
}

static void FreeContextSymbols( Preprocessor *context )
{
    FreeSymbolTable( &context->symbols );
    FreeSymbolTable( &context->undefinedSymbols );
}

static bool ChainPredicate( Preprocessor *context )
{
    char name[256];
    if ( *context->input != '?' )
        return true;
    context->input++;
    unsigned length = 0;
    for ( ;; )
    {
        char c = context->input[length];
        if ( c == ':' )
            break;
        if ( !c || c == '\n' )
            Com_Error( ERR_FATAL, "missing '%c' in chain command predicate", ':' );
        name[length++] = c;
        if ( length == sizeof( name ) )
            Com_Error( ERR_FATAL, "chain command predicate is too long" );
    }
    context->input += length + 1;
    name[length] = 0;
    Symbol *symbol = FindSymbol( &context->symbols, name );
    const char *value;
    if ( !symbol )
        value = NULL;
    else
    {
        symbol->used = true;
        value = symbol->value;
    }
    if ( !value )
        Com_Error( ERR_FATAL, "chain command predicate '%s' is not defined", name );
    return atoi( value ) != 0;
}

static void AppendOutput( Preprocessor *context, const char *text, unsigned length )
{
    if ( context->outputLength + length + 1 > sizeof( context->output ) )
        Com_Error( ERR_FATAL, "Cannot generate files larger than %i bytes\n", sizeof( context->output ) );
    memcpy( context->output + context->outputLength, text, length );
    context->output[context->outputLength + length] = '\n';
    context->outputLength += length + 1;
}

static void DefinePlatform( Preprocessor *context, SymbolTable *table )
{
    Platform platform = context->cv->GetPlatform();
    SetSymbol( table, "PC", platform == CONVERTER_PLATFORM_PC ? "1" : "0", false );
    SetSymbol( table, "XENON", platform == CONVERTER_PLATFORM_XENON ? "1" : "0", false );
    SetSymbol( table, "PS3", platform == CONVERTER_PLATFORM_PS3 ? "1" : "0", false );
    SetSymbol( table, "WII", platform == CONVERTER_PLATFORM_WII ? "1" : "0", false );
}

static const char *GetCsvToken( CsvState *state )
{
    char filename[1024];
    for ( ;; )
    {
        const char *token = Com_Parse( &state->data[state->nesting] );
        if ( !state->data[state->nesting] )
        {
            if ( --state->nesting < 0 )
                return "";
            continue;
        }
        if ( strcmp( token, "INCLUDE" ) )
            return token;
        const char *include = Com_ParseOnLine( &state->data[state->nesting] );
        Com_SkipRestOfLine( &state->data[state->nesting] );
        if ( ++state->nesting == 2 )
            Com_Error( ERR_FATAL, "INCLUDE csv nesting exceeded" );
        sprintf( filename, "%s%s", state->cv->GetSourceDirectory(), include );
        state->data[state->nesting] = LoadTextFile( state->cv, filename );
    }
}

static int FindNamePartEnd( const char *name )
{
    int i;
    for ( i = 0; name[i]; i++ )
    {
        if ( name[i] == '_' )
            break;
        if ( i > 0 && isdigit( name[i - 1] ) && !isdigit( name[i] ) )
            break;
    }
    return i;
}

static void CopyToClipboard( const std::string &text )
{
    if ( OpenClipboard( GetDesktopWindow() ) )
    {
        EmptyClipboard();
        HGLOBAL data = GlobalAlloc( GMEM_MOVEABLE, text.length() + 1 );
        if ( data )
        {
            char *buffer = (char *)GlobalLock( data );
            if ( buffer )
            {
                strcpy( buffer, text.c_str() );
                GlobalUnlock( data );
                SetClipboardData( CF_TEXT, data );
            }
        }
        CloseClipboard();
    }
}

static void PrintLines( const char *prefix, std::vector<std::string>::const_iterator begin,
                        std::vector<std::string>::const_iterator end )
{
    for ( ; begin != end; ++begin )
        printf( "%s%s\n", prefix, begin->c_str() );
}

static void PrintIncludeStack( Preprocessor *context )
{
    printf( "Include file stack:\n" );
    for ( int i = context->includeDepth - 1; i >= 0; i-- )
        printf( "  %s\n", context->includeNames[i].c_str() );
    Com_Error( ERR_FATAL, "more than %i nested includes", context->includeDepth );
}

static void PrintSourceStack( const char *message, std::list<SourceLocation> &stack,
                              const char *text )
{
    if ( !stack.empty() || !text )
    {
        printf( message );
        if ( text )
            printf( "  %s\n", text );
        for ( std::list<SourceLocation>::const_iterator i = stack.begin(); i != stack.end(); i++ )
            printf( "  %s:%i\n", i->file.c_str(), i->line );
    }
}

static const char *ExpandMacro( Preprocessor *context )
{
    std::string name;
    context->input += 3;
    while ( context->input[0] != '>' || context->input[1] != '>' || context->input[2] != '>' )
    {
        if ( !*context->input || *context->input == '\n' )
            Com_Error( ERR_FATAL, "missing '>>>' on macro" );
        name += *context->input;
        context->input++;
    }
    context->input += 3;
    const char *nameText = name.c_str();
    Symbol *symbol = FindSymbol( &context->symbols, nameText );
    if ( symbol )
        symbol->used = true;
    const char *value;
    if ( symbol && symbol->value )
    {
        value = symbol->value;
    }
    else
    {
        SetSymbol( &context->undefinedSymbols, nameText, "", false );
        value = "0";
    }
    return value;
}

static bool MatchesCachedOutput( Preprocessor *context, const char *filename )
{
    std::map<std::string, CachedOutput>::const_iterator i = outputCache.find( filename );
    if ( i == outputCache.end() )
        return false;
    const CachedOutput &cached = i->second;
    if ( cached.name != context->templateName )
        return false;
    comparisonTable = &context->symbols;
    if ( !ForEachSymbol( &cached.symbols, CompareSymbol, 1 ) )
        return false;
    unsigned count = cached.undefinedSymbols.capacity;
    for ( unsigned j = 0; j < count; j++ )
    {
        if ( cached.undefinedSymbols.symbols[j].name && FindSymbol( &context->symbols, cached.undefinedSymbols.symbols[j].name ) )
            return false;
    }
    return true;
}

static void SplitTemplateName( const char *name, std::string *directory, std::string *extension )
{
    unsigned pathLength = 0;
    const char *ext = "";
    for ( unsigned i = 0; name[i]; i++ )
    {
        if ( name[i] == '.' )
            ext = name + i;
        else if ( name[i] == '\\' || name[i] == '/' )
        {
            pathLength = i + 1;
            ext = "";
        }
    }
    directory->assign( name, pathLength );
    *extension = ext;
}

static void ReadExpandedLine( Preprocessor *context, char *buffer, int size )
{
    std::string name;
    int length = 0;
    size--;
    const char *text = context->input;
    while ( *text && *text != '\n' )
    {
        if ( isalpha( *text ) || *text == '_' )
        {
            name = "";
            do
            {
                name += *text++;
            } while ( isalnum( *text ) || *text == '_' );
            Symbol *symbol = FindSymbol( &context->symbols, name.c_str() );
            const char *value;
            int valueLength;
            if ( !symbol )
                value = NULL;
            else
            {
                symbol->used = true;
                value = symbol->value;
            }
            if ( value )
                valueLength = strlen( value );
            else
            {
                valueLength = name.length();
                value = name.c_str();
            }
            if ( length + valueLength > size )
                Com_Error( ERR_FATAL, "line overflows %i-byte buffer\n", size );
            memcpy( buffer + length, value, valueLength );
            length += valueLength;
        }
        else
        {
            bool number = isdigit( *text ) != 0;
            do
            {
                if ( length == size )
                    Com_Error( ERR_FATAL, "line overflows %i-byte buffer\n", size );
                buffer[length++] = *text++;
            } while ( number && ( isalnum( *text ) || *text == '_' ) );
        }
    }
    context->input = text;
    while ( length > 0 && ( buffer[length - 1] == ' ' || buffer[length - 1] == '\t' ) )
        length--;
    buffer[length] = 0;
}

static void DefineSymbol( Preprocessor *context )
{
    char name[256];
    char value[2048];
    if ( context->conditionalState[context->conditionalDepth] )
    {
        context->input = SkipToEndOfLine( context->input );
        return;
    }
    {
        const char *text = context->input;
        while ( *text == ' ' || *text == '\t' )
            text++;
        context->input = text;
    }
    context->input = ReadName( context->input, name, sizeof( name ) );
    {
        const char *text = context->input;
        while ( *text == ' ' || *text == '\t' )
            text++;
        context->input = text;
    }
    Symbol *symbol;
    unsigned length;
    if ( *context->input == '=' )
    {
        context->input++;
        symbol = NULL;
        length = 0;
    }
    else if ( *context->input == '\n' )
    {
        SetSymbol( &context->symbols, name, "", true );
        return;
    }
    else if ( context->input[0] == '+' && context->input[1] == '=' )
    {
        context->input += 2;
        symbol = FindSymbol( &context->symbols, name );
        if ( !symbol )
            length = 0;
        else
        {
            strncpy( value, symbol->value, sizeof( value ) );
            value[sizeof( value ) - 1] = 0;
            length = strlen( value );
        }
    }
    else
    {
        Com_Error( ERR_FATAL, "$define should be followed by '=', '+=', or nothing" );
        return;
    }
    {
        const char *text = context->input;
        while ( *text == ' ' || *text == '\t' )
            text++;
        context->input = text;
    }
    ReadExpandedLine( context, value + length, sizeof( value ) - length );
    if ( symbol )
        symbol->value = InternString( value );
    else
        SetSymbol( &context->symbols, name, value, true );
}

static const char *ReadDefineList( Preprocessor *context, const char *text )
{
    std::string name;
    std::string value;
    for ( ;; )
    {
        text = SkipSpaces( text );
        name = "";
        while ( !isspace( *text ) && *text != '=' )
            name += *text++;
        text = SkipSpaces( text );
        if ( *text != '=' )
            Com_Error( ERR_FATAL, "missing '=' after define %s in template define list", name.c_str() );
        text++;
        text = SkipSpaces( text );
        value = "";
        while ( !isspace( *text ) && *text != ',' && *text != ')' )
            value += *text++;
        SetSymbol( &context->symbols, name.c_str(), value.c_str(), false );
        text = SkipSpaces( text );
        if ( *text == ')' )
            break;
        text++;
    }
    return SkipSpaces( text + 1 );
}

static void IncludeFile( Preprocessor *context )
{
    char line[1024];
    if ( ++context->includeDepth == 8 )
        PrintIncludeStack( context );
    {
        const char *text = context->input;
        while ( *text == ' ' || *text == '\t' )
            text++;
        context->input = text;
    }
    ReadExpandedLine( context, line, sizeof( line ) );
    char *end = line;
    if ( line[0] != '"' )
        Com_Error( ERR_FATAL, "missing quoted string for include\n" );
    do
    {
        end++;
        if ( !*end )
            Com_Error( ERR_FATAL, "missing end quote for include\n" );
    } while ( *end != '"' );
    *end = 0;
    context->includeNames[context->includeDepth] = context->cv->GetSourceDirectory();
    context->includeNames[context->includeDepth] += line + 1;
    fileStack.push_front( SourceLocation( context->includeNames[context->includeDepth] ) );
    context->includeText[context->includeDepth] =
        LoadTextFile( context->cv, context->includeNames[context->includeDepth].c_str() );
    context->savedInput[context->includeDepth - 1] = context->input;
    context->input = context->includeText[context->includeDepth];
}

static bool ParseDirective( Preprocessor *context )
{
    char directive[1024];
    {
        const char *text = context->input;
        while ( *text == ' ' || *text == '\t' )
            text++;
        context->input = text;
    }
    {
        const char *text = context->input + 1;
        while ( *text == ' ' || *text == '\t' )
            text++;
        context->input = text;
    }
    context->input = ReadName( context->input, directive, sizeof( directive ) );
    if ( !strcmp( directive, "if" ) )
    {
        bool condition;
        if ( !context->conditionalState[context->conditionalDepth] )
            condition = EvaluateExpression( context );
        else
        {
            context->input = SkipToEndOfLine( context->input );
            condition = false;
        }
        PushConditional( context, condition );
    }
    else if ( !strcmp( directive, "ifdef" ) )
    {
        bool condition = IsSymbolDefined( context );
        PushConditional( context, condition );
    }
    else if ( !strcmp( directive, "ifndef" ) )
    {
        bool condition = !IsSymbolDefined( context );
        PushConditional( context, condition );
    }
    else if ( !strcmp( directive, "elif" ) )
    {
        if ( context->conditionalType[context->conditionalDepth] != 1 )
            Com_Error( ERR_FATAL, "$elif without preceding $if / $elif" );
        bool condition = EvaluateExpression( context );
        int *state = &context->conditionalState[context->conditionalDepth];
        if ( *state == 0 )
            *state = 2;
        else if ( condition && *state == 1 )
            *state = 0;
        context->input = SkipToEndOfLine( context->input );
    }
    else if ( !strcmp( directive, "else" ) )
    {
        context->conditionalType[context->conditionalDepth] = 2;
        context->conditionalState[context->conditionalDepth] =
            context->conditionalState[context->conditionalDepth] == 1 ? 0 : 3;
        context->input = SkipToEndOfLine( context->input );
    }
    else if ( !strcmp( directive, "endif" ) )
    {
        if ( !context->conditionalType[context->conditionalDepth] )
            Com_Error( ERR_FATAL, "$endif without $if" );
        context->conditionalType[context->conditionalDepth] = 0;
        context->conditionalDepth--;
        context->input = SkipToEndOfLine( context->input );
    }
    else if ( !strcmp( directive, "error" ) )
        PrintDirectiveMessage( context, true );
    else if ( !strcmp( directive, "warn" ) )
        PrintDirectiveMessage( context, false );
    else if ( !strcmp( directive, "suppress" ) )
    {
        if ( SuppressOutput( context ) )
            return false;
    }
    else if ( !strcmp( directive, "define" ) )
        DefineSymbol( context );
    else if ( !strcmp( directive, "include" ) )
        IncludeFile( context );
    if ( *context->input == '\n' )
        context->input++;
    return true;
}

static int FindLine( const std::string &value, std::vector<std::string>::const_iterator begin,
                     std::vector<std::string>::const_iterator end )
{
    int distance = 0;
    for ( ; begin != end; ++begin, ++distance )
    {
        if ( *begin == value )
            return distance;
    }
    return -1;
}

static void PrintOutputDifferences( const char *oldText, unsigned oldLength,
                                    const char *newText, unsigned newLength )
{
    std::vector<std::string> oldLines;
    std::vector<std::string> newLines;
    SplitLines( oldText, oldLength, &oldLines );
    SplitLines( newText, newLength, &newLines );
    unsigned oldLine = 0, newLine = 0;
    for ( ;; )
    {
        if ( oldLine == oldLines.size() )
        {
            PrintLines( "-> ", newLines.begin() + newLine, newLines.end() );
            return;
        }
        if ( newLine == newLines.size() )
        {
            PrintLines( "-> ", oldLines.begin() + oldLine, oldLines.end() );
            return;
        }
        if ( oldLines[oldLine] == newLines[newLine] )
        {
            printf( "%s%s\n", "   ", oldLines[oldLine].c_str() );
            oldLine++;
            newLine++;
        }
        else
        {
            int oldDistance = FindLine( oldLines[oldLine], newLines.begin() + newLine, newLines.end() );
            int newDistance = FindLine( newLines[newLine], oldLines.begin() + oldLine, oldLines.end() );
            if ( oldDistance == -1 )
            {
                if ( newDistance == -1 )
                {
                    printf( "%s%s\n", "<- ", oldLines[oldLine].c_str() );
                    printf( "%s%s\n", "-> ", newLines[newLine].c_str() );
                    oldLine++;
                    newLine++;
                }
                else
                {
                    printf( "%s%s\n", "<- ", oldLines[oldLine].c_str() );
                    oldLine++;
                }
            }
            else if ( newDistance == -1 )
            {
                printf( "%s%s\n", "-> ", newLines[newLine].c_str() );
                newLine++;
            }
            else if ( oldDistance < newDistance )
            {
                PrintLines( "-> ", newLines.begin() + newLine, newLines.begin() + newLine + newDistance );
                newLine += newDistance;
            }
            else
            {
                PrintLines( "<- ", oldLines.begin() + oldLine, oldLines.begin() + oldLine + oldDistance );
                oldLine += oldDistance;
            }
        }
    }
}

CachedOutput::CachedOutput( const std::string &sourceName, const char *data,
                            unsigned size, const std::list<SourceLocation> &stack,
                            const SymbolTable *sourceSymbols, const SymbolTable *sourceUndefined )
    : name( sourceName ), sources( stack )
{
    length = size;
    text = (char *)malloc( length );
    memcpy( text, data, length );
    CopySymbolTable( &symbols, sourceSymbols );
    CopySymbolTable( &undefinedSymbols, sourceUndefined );
}

static bool CacheOutput( const char *filename, Preprocessor *context )
{
    std::string clipboard;
    std::map<std::string, CachedOutput>::iterator i;
    i = outputCache.find( filename );
    if ( i == outputCache.end() )
    {
        filename = InternString( filename );
        outputCache[filename] = CachedOutput( context->templateName, context->output,
                                                context->outputLength, fileStack,
                                                &context->symbols, &context->undefinedSymbols );
        return false;
    }
    if ( i->second.length != context->outputLength ||
         memcmp( i->second.text, context->output, context->outputLength ) )
    {
        currentTemplateName = context->templateName;
        PrintSourceStack( "\nERROR: Old Version Stack:\n",
                          i->second.sources, i->second.name.c_str() );
        printf( "\nOld Defines:\n" );
        PrintSymbols( &i->second.symbols );
        printf( "\nNew Defines:\n" );
        PrintSymbols( &context->symbols );
        printf( "\nDefines Differences:\n" );
        PrintSymbolDifferences( &i->second.symbols, &context->symbols );
        printf( "\nOutput Differences:\n" );
        context->output[context->outputLength] = 0;
        PrintOutputDifferences( i->second.text, i->second.length, context->output, context->outputLength );
        clipboard = "Old Contents:\n---BEGIN\n";
        clipboard.append( i->second.text, i->second.length );
        clipboard += "\n---END\n\nNew Contents:\n---BEGIN\n";
        clipboard.append( context->output, context->outputLength );
        clipboard += "\n---END\n";
        CopyToClipboard( clipboard );
        printf( "\n** Both versions of the file have been copied to the clipboard.\n\n" );
        Com_Error( ERR_FATAL, "Output two different versions of '%s'\n", filename );
    }
    return true;
}

void SetToVector( std::set<std::string> input, std::vector<std::string> *output )
{
    std::set<std::string>::iterator i;
    output->clear();
    output->reserve( input.size() );
    for ( i = input.begin(); i != input.end(); i++ )
        output->push_back( *i );
}

const char *ReadAutomappings( CsvState *state, const char *token,
                                     std::vector<std::string> *fields, AutoMapping *mappings )
{
    std::string substring;
    std::pair<std::string, std::string> define;
    DefineList defines;
    std::set<std::string> names;
    if ( !strcmp( token, "BEGIN_AUTOMAPPING" ) )
    {
        if ( state->nesting >= 0 )
            Com_SkipRestOfLine( &state->data[state->nesting] );
        for ( ;; )
        {
            token = GetCsvToken( state );
            if ( !*token )
                Com_Error( ERR_FATAL, "Missing auto-mapping substring\n" );
            if ( !strcmp( token, "END_AUTOMAPPING" ) )
                break;
            substring = token;
            defines.clear();
            for ( ;; )
            {
                token = state->nesting >= 0 ? Com_ParseOnLine( &state->data[state->nesting] ) : "";
                if ( !*token )
                {
                    if ( state->nesting >= 0 )
                        Com_SkipRestOfLine( &state->data[state->nesting] );
                    break;
                }
                define.first = token;
                names.insert( token );
                token = state->nesting >= 0 ? Com_ParseOnLine( &state->data[state->nesting] ) : "";
                if ( !*token )
                    Com_Error( ERR_FATAL, "Missing auto-mapping value for define name %s\n", token );
                define.second = token;
                defines.push_back( define );
            }
            ( *mappings )[substring] = defines;
        }
        if ( state->nesting >= 0 )
            Com_SkipRestOfLine( &state->data[state->nesting] );
        SetToVector( names, fields );
        token = GetCsvToken( state );
        if ( !*token )
            Com_Error( ERR_FATAL, "missing template filename\n" );
        return token;
    }
    return token;
}

void ApplyDefines( SymbolTable *table, const DefineList &defines )
{
    unsigned count = defines.size();
    for ( unsigned i = 0; i != count; i++ )
    {
        const std::pair<std::string, std::string> &define = defines[i];
        SetSymbol( table, define.first.c_str(), define.second.c_str(), false );
    }
}

static void SetUndefinedFields( SymbolTable *table, const std::vector<std::string> &fields )
{
    unsigned count = fields.size();
    for ( unsigned i = 0; i < count; i++ )
    {
        const std::string &name = fields[i];
        if ( !FindSymbol( table, name.c_str() ) )
            SetSymbol( table, name.c_str(), "0", false );
    }
}

static void ApplyMappings( SymbolTable *table, const std::string &name,
                           const std::vector<std::string> &fields, const AutoMapping &mappings )
{
    static std::string part;
    part.reserve( 256 );
    unsigned length = name.length();
    AutoMapping::const_iterator i;
    unsigned offset = 0;
    for ( ;; )
    {
        if ( name.at( offset ) == '_' )
            offset++;
        int partLength = FindNamePartEnd( name.c_str() + offset );
        part.assign( name.c_str() + offset, partLength );
        i = mappings.find( part );
        if ( i != mappings.end() )
            ApplyDefines( table, i->second );
        unsigned nextOffset = offset + partLength;
        if ( nextOffset == length )
            break;
        offset = nextOffset;
    }
    SetUndefinedFields( table, fields );
}

static void WriteOutput( const char *filename, Preprocessor *context )
{
    if ( CacheOutput( filename, context ) )
        return;
    FILE *file = fopen( filename, "wt" );
    if ( !file )
    {
        CreatePath( filename );
        file = fopen( filename, "wt" );
        if ( !file )
            Com_Error( ERR_FATAL, "couldn't open target file '%s'", filename );
    }
    fwrite( context->output, 1, context->outputLength, file );
    fclose( file );
    context->cv->AddTargetFile( filename );
}

static void ProcessTemplate( const std::string &name, Preprocessor *context );

static bool ProcessChain( Preprocessor *parent, const char *text )
{
    std::string filename;
    Preprocessor context;
    CopyContextSymbols( &context, parent );
    text = SkipSpaces( text );
    context.templateName = parent->cv->GetSourceDirectory();
    while ( *text != ' ' && *text != '\t' && *text != '(' )
        context.templateName += *text++;
    text = SkipSpaces( text );
    if ( *text == '(' )
        text = ReadDefineList( &context, text + 1 );
    if ( text[0] != '-' || text[1] != '>' || !isspace( text[2] ) )
        Com_Error( ERR_FATAL, "chain command missing '->'" );
    text += 3;
    text = SkipSpaces( text );
    filename = context.cv->GetTargetDirectory( 0 );
    while ( *text && !isspace( *text ) )
        filename += *text++;
    context.templateName += ".template";
    if ( MatchesCachedOutput( &context, filename.c_str() ) )
    {
        FreeContextSymbols( &context );
        return true;
    }
    context.input = LoadTextFile( context.cv, context.templateName.c_str() );
    context.includeNames[0] = context.templateName;
    context.outputLength = 0;
    context.suppressed = false;
    ProcessTemplate( context.templateName, &context );
    if ( !context.suppressed )
    {
        WriteOutput( filename.c_str(), &context );
        PropagateUsedContext( &context, parent );
    }
    FreeContextSymbols( &context );
    return true;
}

static bool ReadTemplateLine( Preprocessor *context )
{
    std::string output;
    std::string chain;
    if ( !*context->input )
        return false;
    bool writeOutput = true;
    bool writeChain = false;
    bool inChain = false;
    while ( *context->input && *context->input != '\n' )
    {
        if ( context->input[0] == '<' && context->input[1] == '<' && context->input[2] == '<' )
        {
            const char *value = ExpandMacro( context );
            if ( writeOutput )
                output += value;
            if ( writeChain )
                chain += value;
        }
        else if ( context->input[0] == '{' && context->input[1] == '{' )
        {
            if ( inChain )
                Com_Error( ERR_FATAL, "'{{' found while already in a chain command" );
            if ( !chain.empty() )
                Com_Error( ERR_FATAL, "cannot specify more than one chain command per line" );
            context->input += 2;
            inChain = true;
            writeOutput = false;
            writeChain = ChainPredicate( context );
        }
        else if ( context->input[0] == '}' && context->input[1] == '}' )
        {
            if ( !inChain )
                Com_Error( ERR_FATAL, "'}}' found without a preceeding '{{'" );
            context->input += 2;
            inChain = false;
            writeOutput = true;
            writeChain = false;
        }
        else if ( inChain && *context->input == '\'' )
        {
            if ( writeChain )
                writeOutput = !writeOutput;
            context->input++;
        }
        else
        {
            if ( writeOutput )
                output += *context->input;
            if ( writeChain )
                chain += *context->input;
            context->input++;
        }
    }
    if ( *context->input == '\n' )
        context->input++;
    if ( inChain )
        Com_Error( ERR_FATAL, "missing '}}' on line" );
    if ( !context->conditionalState[context->conditionalDepth] )
    {
        if ( !*SkipSpaces( output.c_str() ) )
        {
            if ( context->blankLines < context->maxBlankLines )
                context->blankLines++;
        }
        else
        {
            while ( context->blankLines )
            {
                AppendOutput( context, "", 0 );
                context->blankLines--;
            }
            context->maxBlankLines = 1;
            AppendOutput( context, output.c_str(), output.length() );
        }
        if ( !chain.empty() )
            return ProcessChain( context, chain.c_str() );
    }
    return true;
}

static bool ProcessLine( Preprocessor *context )
{
    const char *text = SkipSpaces( context->input );
    if ( *text == '$' )
        return ParseDirective( context );
    if ( *text != '\n' )
        return ReadTemplateLine( context );
    if ( !context->conditionalState[context->conditionalDepth] &&
         context->blankLines < context->maxBlankLines )
        context->blankLines++;
    context->input = text + 1;
    return true;
}

static void ProcessTemplate( const std::string &name, Preprocessor *context )
{
    fileStack.push_front( SourceLocation( name ) );
    context->blankLines = 0;
    context->maxBlankLines = 0;
    context->includeDepth = 0;
    context->conditionalDepth = 0;
    context->conditionalType[0] = 0;
    context->conditionalState[0] = 0;
    for ( ;; )
    {
        while ( !context->suppressed )
        {
            if ( !ProcessLine( context ) )
                break;
            fileStack.front().line++;
        }
        if ( !context->includeDepth )
            break;
        context->includeDepth--;
        fileStack.pop_front();
        context->input = context->savedInput[context->includeDepth];
    }
    fileStack.pop_front();
}

static void GenerateOutputs( Preprocessor *context, const std::string &name, unsigned offset )
{
    std::string filename;
    std::string expanded;
    std::string option;
    std::vector<std::string> options;
    unsigned begin = name.find( "[", offset );
    if ( begin == std::string::npos )
    {
        filename = context->outputDirectory + name + context->outputExtension;
        context->outputLength = 0;
        FreeSymbolTable( &context->undefinedSymbols );
        if ( context->mappingFields.size() )
        {
            free( context->symbols.symbols );
            CopySymbolTable( &context->symbols, &context->inputSymbols );
            ApplyMappings( &context->symbols, name, context->mappingFields, context->mappings );
        }
        printf( "Generating %s\n", name.c_str() );
        fflush( stdout );
        context->input = context->templateText;
        context->suppressed = false;
        ProcessTemplate( context->templateName, context );
        if ( !context->suppressed )
            WriteOutput( filename.c_str(), context );
    }
    else
    {
        unsigned end = name.find( "]", begin );
        if ( end == std::string::npos )
            Com_Error( ERR_FATAL, "Missing ']' following '[' for %s\n", name.c_str() );
        unsigned next;
        for ( unsigned pos = begin + 1; pos <= end; pos = next + 1 )
        {
            next = name.find( "|", pos );
            if ( next == std::string::npos || next > end )
                next = end;
            option.assign( name.c_str() + pos, next - pos );
            options.push_back( option );
        }
        for ( unsigned i = 0; i < options.size(); i++ )
        {
            expanded = name;
            expanded.replace( begin, end - begin + 1, options[i] );
            GenerateOutputs( context, expanded, begin );
        }
    }
}

static int ProcessCsv( ConvertValue *cv, CsvState *state )
{
    std::string name;
    Preprocessor context;
    std::vector<std::string> fields;
    const char *templateName = GetCsvToken( state );
    if ( !*templateName )
        Com_Error( ERR_FATAL, "missing template filename\n" );
    templateName = ReadAutomappings( state, templateName, &context.mappingFields, &context.mappings );
    context.templateName = cv->GetSourceDirectory();
    context.templateName += templateName;
    context.templateName += ".template";
    context.includeNames[0] = context.templateName;
    const char *text = LoadTextFile( cv, context.templateName.c_str() );
    const char *prepend = cv->GetValue( "prependText" )->GetString();
    context.templateText = PrependText( prepend, text );
    SplitTemplateName( templateName, &context.outputDirectory, &context.outputExtension );
    const char *outputDir = cv->GetValue( "outputDir" )->GetString();
    if ( *outputDir )
    {
        context.outputDirectory = outputDir;
        context.outputDirectory += '/';
    }
    context.cv = cv;
    for ( ;; )
    {
        const char *token = state->nesting >= 0 ? Com_ParseOnLine( &state->data[state->nesting] ) : "";
        if ( !*token )
            break;
        fields.push_back( token );
    }
    if ( state->nesting >= 0 )
        Com_SkipRestOfLine( &state->data[state->nesting] );
    fileStack.front().line++;
    memset( &context.undefinedSymbols, 0, sizeof( context.undefinedSymbols ) );
    memset( &context.symbols, 0, sizeof( context.symbols ) );
    memset( &context.inputSymbols, 0, sizeof( context.inputSymbols ) );
    DefinePlatform( &context, &context.inputSymbols );
    context.outputDirectory = cv->GetTargetDirectory( 0 ) + context.outputDirectory;
    const char *token = GetCsvToken( state );
    while ( *token )
    {
        name = token;
        for ( std::vector<std::string>::const_iterator i = fields.begin(); i != fields.end(); ++i )
        {
            const char *value = state->nesting >= 0 ? Com_ParseOnLine( &state->data[state->nesting] ) : "";
            SetSymbol( &context.inputSymbols, i->c_str(), *value ? value : "0", false );
        }
        if ( state->nesting >= 0 )
            Com_SkipRestOfLine( &state->data[state->nesting] );
        fileStack.front().line++;
        CopySymbolTable( &context.symbols, &context.inputSymbols );
        GenerateOutputs( &context, name, 0 );
        token = GetCsvToken( state );
    }
    return 0;
}

int Convert( ConvertValue *cv )
{
    int result;
    std::map<std::string, CachedOutput>::iterator i;
    static char inputPath[1024];
    CheckConvertValueVersion( cv );
    if ( !cv->CheckBuildVersion( getBuildVersion() ) )
    {
        printf( "\nERROR: " );
        printf( "version number for dll does not match converter" );
        fflush( stdout );
        return 1;
    }
    if ( setjmp( g_errorJmp ) )
    {
        printf( "\nERROR: " );
        printf( "%s\n", errorMessage );
        PrintSourceStack( "Template Stack:\n", fileStack, currentTemplateName.c_str() );
        fileStack.clear();
        result = 1;
    }
    else
    {
        CsvState state;
        state.cv = cv;
        state.nesting = 0;
        const char *filename = cv->GetValue( "csvFilename" )->GetString();
        if ( filename[0] == '=' )
            state.data[state.nesting] = UnescapeString( filename + 1 );
        else
        {
            sprintf( inputPath, "%s%s", cv->GetSourceDirectory(), filename );
            state.data[state.nesting] = LoadTextFile( cv, inputPath );
        }
        std::string inputName = inputPath;
        fileStack.push_front( SourceLocation( inputName ) );
        Com_BeginParseSession( inputPath );
        Com_SetCSV( 1 );
        result = ProcessCsv( cv, &state );
        Com_EndParseSession();
        fileStack.pop_front();
    }
    for ( i = outputCache.begin(); i != outputCache.end(); ++i )
    {
        FreeSymbolTable( &i->second.symbols );
        FreeSymbolTable( &i->second.undefinedSymbols );
        free( i->second.text );
    }
    outputCache.clear();
    fflush( stdout );
    return result;
}
