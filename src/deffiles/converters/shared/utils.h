/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// converters\shared\utils.h - helpers shared by the converter plugins (September 2005 revision, material.dll;
// light.dll uses the June copy light/utils.h, see there).

#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>

class ConvertValue;

#include "../../shared/format_limits.h"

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
int GetTargetPlatform();
bool IsTargetPlatformXenon();
void I_strncpyz( char *dest, const char *src, int destsize );
int LoadRawFile( const char *filename, char **raw );

#endif
