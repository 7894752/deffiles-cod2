/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// utils.h - helpers of the February 2005 converter framework (shader.dll); an early revision of converters\shared\utils.h.

#ifndef UTILS_H
#define UTILS_H

class ConvertValue;

#include "../shared/format_limits.h"

struct KeyValue {
	const char *key;
	const char **value;
};

char *Com_Tokenize( char *string, char delimiter );
char *va( const char *format, ... );
int LoadFile( const char *filename, char **data );
void GetValues( ConvertValue *cv, const KeyValue *keyValues );

#endif
