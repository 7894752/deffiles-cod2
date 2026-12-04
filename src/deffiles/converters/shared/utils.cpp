/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// converters\shared\utils.cpp - helpers shared by the converter plugins.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

#include "../../shared/assertive.h"
#include "convert_value.h"
#include "utils.h"


// The shader revision supplies this tokenizer. Its cursor accounts for the June formatter layout.
#ifdef COD2_UTILS_HAS_COM_TOKENIZE
static char *next;

/*
=============
Com_Tokenize
=============
*/
char *Com_Tokenize( char *string, char delimiter )
{
	char *start;

	if ( !string )
	{
		string = next;
		if ( !string )
			return NULL;
	}
	start = string;
	while ( *string && *string != delimiter )
		string++;
	if ( *string )
	{
		*string = 0;
		next = string + 1;
		return start;
	}
	if ( start == string )
		start = NULL;
	next = NULL;
	return start;
}
#endif

extern "C" const char *s_targetPlatformNames[] =
{
	"pc dx8",
	"pc dx9",
	"xenon",
	"pc opengl"
};

__declspec( dllimport ) inline void breakpoint() { __asm { int 3 } }

/*
==================
LoadRawFile
==================
*/
#line 76
int LoadRawFile( const char *filename, char **raw ) {
	FILE *fp;
	int size;
	int bytesRead;

	assert( filename );
	assert( raw );

	*raw = 0;
	fp = fopen( filename, "rb" );
	if ( !fp ) {
		throw va( "file '%s' not found", filename );
	}
	fseek( fp, 0, SEEK_END );
	size = ftell( fp );
	fseek( fp, 0, SEEK_SET );
	*raw = new char[size + 1];
	if ( !*raw ) {
		throw va( "Out of memory reading file %s of size %i", filename, size );
	}
	bytesRead = fread( *raw, 1, size, fp );
	fclose( fp );
	if ( bytesRead != size ) {
		throw ( breakpoint(), va( "error reading file '%s'", filename ) );
	}
	return size;
}

/*
==================
Com_Printf
==================
*/
void Com_Printf( const char *format, ... ) {
	va_list argptr;

	va_start( argptr, format );
	vprintf( format, argptr );
	va_end( argptr );
}

/*
==================
FindExtension

Returns the text after the last '.' of the file name, or the terminating NUL when there is none.
==================
*/
char *FindExtension( char *name ) {
	char *extension;

	extension = 0;
	for ( ; *name; name++ ) {
		if ( *name == '.' ) {
			extension = name + 1;
		} else if ( *name == '/' || *name == '\\' ) {
			extension = 0;
		}
	}
	if ( extension ) {
		return extension;
	}
	return name;
}

/*
==================
SkipPath
==================
*/
const char *SkipPath( const char *path ) {
	const char *last;

	last = path;
	for ( ; *path; path++ ) {
		if ( *path == '/' || *path == '\\' ) {
			last = path + 1;
		}
	}
	return last;
}

/*
==================
CreatePath

Creates every directory of the path.
==================
*/
void CreatePath( const char *path ) {
	char dir[MAX_PATH];
	char *p;

	strncpy( dir, path, sizeof( dir ) );
	dir[sizeof( dir ) - 1] = 0;
	for ( p = dir; *p; p++ ) {
		if ( *p == '/' || *p == '\\' ) {
			if ( p != dir && p[-1] != ':' ) {
				*p = 0;
				CreateDirectoryA( dir, NULL );
			}
			*p = '\\';
		}
	}
}

/*
==================
va
==================
*/
static char string[MAX_VA_STRING] = { 0 };
static char tempBuffer[MAX_VA_STRING] = { 0 };

#line 185
char *va( const char *format, ... ) {
	static int index;
	va_list argptr;
	int len;
	char *buf;

	va_start( argptr, format );
	vsprintf( tempBuffer, format, argptr );
	va_end( argptr );

	len = strlen( tempBuffer );
	assert( len < MAX_VA_STRING );

	if ( index + len >= MAX_VA_STRING - 1 ) {
		index = 0;
	}
	buf = &string[index];
	memcpy( buf, tempBuffer, len + 1 );
	index += len + 1;
	return buf;
}

// Its malloc reference lies between the formatter and file reader in the original link.

/*
=============
CopyString
=============
*/
char *CopyString( const char *string )
{
	char *out;

	out = (char *)malloc( strlen( string ) + 1 );
	strcpy( out, string );
	return out;
}

/*
==================
CopyNormalizedPath

Copies a path in lower case with forward slashes.
==================
*/
void CopyNormalizedPath( const char *src, char *dest, int destSize ) {
	int i;

	destSize--;
	for ( i = 0; src[i] && i < destSize; i++ ) {
		if ( src[i] == '\\' ) {
			dest[i] = '/';
		} else if ( src[i] >= 'A' && src[i] <= 'Z' ) {
			dest[i] = src[i] + 'a' - 'A';
		} else {
			dest[i] = src[i];
		}
	}
	dest[i] = 0;
}

/*
==================
StringToEnum
==================
*/
int StringToEnum( const char *string, const EnumName *names, int count, const char *errorFormat ) {
	int i;

	for ( i = 0; i < count; i++ ) {
		if ( !strcmp( string, names[i].name ) ) {
			return names[i].value;
		}
	}
	throw va( errorFormat, string );
}

/*
==================
TouchTargetFile

Registers the file as a target and gives it the current time.
==================
*/
void TouchTargetFile( ConvertValue *cv, const char *path ) {
	HANDLE file;
	SYSTEMTIME systemTime;
	FILETIME fileTime;

	cv->AddTargetFile( path );
	file = CreateFileA( path, GENERIC_WRITE, FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL );
	if ( file == INVALID_HANDLE_VALUE ) {
		return;
	}
	GetSystemTime( &systemTime );
	SystemTimeToFileTime( &systemTime, &fileTime );
	SetFileTime( file, &fileTime, &fileTime, &fileTime );
	CloseHandle( file );
}

/*
==================
SetTargetPlatform
==================
*/
static int s_targetPlatform = 0;

void SetTargetPlatform( int platform ) {
	s_targetPlatform = platform;
}

/*
==================
GetTargetPlatform
==================
*/
int GetTargetPlatform() {
	return s_targetPlatform;
}

/*
==================
IsTargetPlatformXenon
==================
*/
bool IsTargetPlatformXenon() {
	return s_targetPlatform == CONVERTER_PLATFORM_XENON;
}

/*
==================
I_strncpyz

Safe strncpy that always leaves a trailing zero.
==================
*/
#line 453
void I_strncpyz( char *dest, const char *src, int destsize ) {
	assert( src );
	assert( dest );
	assertWithInt( destsize >= 1, destsize );

	strncpy( dest, src, destsize - 1 );
	dest[destsize - 1] = 0;
}
