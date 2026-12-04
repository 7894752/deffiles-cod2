/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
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
#line 217
inline int Parse_DispatchKeyword( Parse *parse, Token *token, const ParseKeyword *table, int count )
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
		cmp = stricmp( token->text, table[mid].name );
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
