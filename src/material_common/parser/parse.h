/*
===========================================================================
Call of Duty: World at War converter tools.

Material template tokenizer and expressions.
===========================================================================
*/

// Keyword dispatch for the material template tokenizer.

#ifndef PARSE_H
#define PARSE_H

#include "parse_types.h"

// binary search of a keyword table sorted with stricmp; -1 if the token is no keyword

/*
=============
Parse_DispatchKeyword
=============
*/
template<typename T>
inline int Parse_DispatchKeyword( Parser *parse, Token *token, const T *table, int count )
{
	int low;
	int high;
	int mid;
	int cmp;

	high = count - 1;
	low = 0;
	while ( low <= high )
	{
		mid = ( low + high ) >> 1;
		cmp = _stricmp( token->text, table[mid].name );
		if ( !cmp )
		{
			assert( table[mid].function );
			return table[mid].function( parse, token );
		}
		if ( cmp < 0 )
			high = mid - 1;
		else
			low = mid + 1;
	}
	return -1;
}
#endif
