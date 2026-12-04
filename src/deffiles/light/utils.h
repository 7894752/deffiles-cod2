/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// Shared converter file, string and token utilities.

#ifndef UTILS_H
#define UTILS_H
#define COD2_UTILS_HAS_COM_TOKENIZE 1

#include <stdio.h>

class ConvertValue;

#include "../shared/format_limits.h"

void BuildCosinePowerMap( float minGlossiness, byte *pic );
void Com_Printf( const char *format, ... );
char *FindExtension( char *name );
const char *SkipPath( const char *path );
void CreatePath( const char *path );
char *va( const char *format, ... );
void CopyNormalizedPath( const char *src, char *dest, int destSize );
int StringToEnum( const char *string, const EnumName *names, int count, const char *errorFormat );
void TouchTargetFile( ConvertValue *cv, const char *path );
void SetTargetPlatform( int platform );
int LoadRawFile( const char *filename, char **raw );

#endif
