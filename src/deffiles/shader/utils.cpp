/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// utils.cpp - helpers of the February 2005 converter framework (shader.dll).

#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

#include "convert_value.h"
#include "utils.h"

// SYNTHETIC DEAD CODE
// The table and the functions marked SYNTHETIC in this file are not original code.
// The February 2005 utils.cpp compiled more unused helpers than any surviving source shows; the
// linker discarded them (/OPT:REF), so their bodies are lost. Discarded functions still leave
// three traces in shader.dll, and the synthetic code reproduces exactly those:
//  - /OPT:ICF sorts every .text COMDAT of every loaded object, discarded ones included, by
//    (relocation count, size) with an unstable qsort, and the first live member of each group of
//    identical functions survives. Which D3DX copy survives in 31 such groups depends on the
//    keys and positions of the dead functions. The synthetic functions below have the keys
//    (noted on each) and the order that make all 31 survivors match the original.
//  - One more C runtime object (Rich header: 143 Utc1310_C objects): fputs.obj, pulled in
//    by the first entry of this table, which also puts it at the original place in the link order.
//  - The space reserved for base relocations counts the absolute addresses in discarded code:
//    the other 8 entries of this table stand in for those of the lost helpers.
// Replace all of it with the real code if the February 2005 source is ever found.
__declspec( selectany ) void *syntheticDeadReferences[9] = {
	(void *)fputs, (void *)fputs, (void *)fputs, (void *)fputs, (void *)fputs,
	(void *)fputs, (void *)fputs, (void *)fputs, (void *)fputs
};

static char *next;

// Unused. The vprintf call is attested by vprintf.obj in the original link order (no other
// reference loads it); the rest of the body is SYNTHETIC padding to the ICF key (4, 75).

/*
=============
Com_Printf
=============
*/
void Com_Printf( const char *format, ... )
{
	va_list argptr;
	char *pad;

	va_start( argptr, format );
	vprintf( format, argptr );
	va_end( argptr );

	// SYNTHETIC DEAD CODE: padding to the ICF key, see the comment at the top of this file
	pad = (char *)format;
	free( pad + 512 );
	free( pad + 516 );
	free( pad + 520 );
	*(int *)( pad + 4 ) = 0x1010101;
	*(int *)( pad + 8 ) = 0x2020202;
}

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

// Unused. Attested by the original link order (strncpy.obj before vsprintf.obj) and by the
// CreateDirectoryA import object; body as in the later converter revisions.

/*
=============
CreatePath
=============
*/
void CreatePath( const char *path )
{
	char dir[MAX_PATH];
	char *p;

	strncpy( dir, path, sizeof( dir ) );
	dir[sizeof( dir ) - 1] = 0;
	for ( p = dir; *p; p++ )
	{
		if ( *p == '/' || *p == '\\' )
		{
			if ( p != dir && p[-1] != ':' )
			{
				*p = 0;
				CreateDirectoryA( dir, NULL );
			}
			*p = '\\';
		}
	}
}

static char string[MAX_VA_STRING] = { 0 };
static char tempBuffer[MAX_VA_STRING] = { 0 };

/*
=============
va
=============
*/
char *va( const char *format, ... )
{
	static int index;
	va_list argptr;
	int len;
	char *buf;

	va_start( argptr, format );
	vsprintf( tempBuffer, format, argptr );
	va_end( argptr );

	len = strlen( tempBuffer );
	if ( index + len >= MAX_VA_STRING - 1 )
		index = 0;
	buf = &string[index];
	memcpy( buf, tempBuffer, len + 1 );
	index += len + 1;
	return buf;
}

// SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (5, 333).

/*
=============
SyntheticDeadCode1
=============
*/
void SyntheticDeadCode1( char *pad )
{
	free( pad + 512 );
	free( pad + 516 );
	free( pad + 520 );
	free( pad + 524 );
	free( pad + 528 );
	*(short *)( pad + 64 ) = 0x101;
	*(int *)( pad + 4 ) = 0x1010101;
	*(int *)( pad + 0x100 ) = 0x11111111;
	*(int *)( pad + 0x104 ) = 0x12121212;
	*(int *)( pad + 0x108 ) = 0x13131313;
	*(int *)( pad + 0x10c ) = 0x14141414;
	*(int *)( pad + 0x110 ) = 0x15151515;
	*(int *)( pad + 0x114 ) = 0x16161616;
	*(int *)( pad + 0x118 ) = 0x17171717;
	*(int *)( pad + 0x11c ) = 0x18181818;
	*(int *)( pad + 0x120 ) = 0x19191919;
	*(int *)( pad + 0x124 ) = 0x1a1a1a1a;
	*(int *)( pad + 0x128 ) = 0x1b1b1b1b;
	*(int *)( pad + 0x12c ) = 0x1c1c1c1c;
	*(int *)( pad + 0x130 ) = 0x1d1d1d1d;
	*(int *)( pad + 0x134 ) = 0x1e1e1e1e;
	*(int *)( pad + 0x138 ) = 0x1f1f1f1f;
	*(int *)( pad + 0x13c ) = 0x20202020;
	*(int *)( pad + 0x140 ) = 0x21212121;
	*(int *)( pad + 0x144 ) = 0x22222222;
	*(int *)( pad + 0x148 ) = 0x23232323;
	*(int *)( pad + 0x14c ) = 0x24242424;
	*(int *)( pad + 0x150 ) = 0x25252525;
	*(int *)( pad + 0x154 ) = 0x26262626;
	*(int *)( pad + 0x158 ) = 0x27272727;
	*(int *)( pad + 0x15c ) = 0x28282828;
	*(int *)( pad + 0x160 ) = 0x29292929;
}

// Unused. The malloc call is attested by malloc.obj between vsprintf.obj and fread.obj in the
// original link order; the rest of the body is SYNTHETIC padding to the ICF key (1, 119).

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

	// SYNTHETIC DEAD CODE: padding to the ICF key, see the comment at the top of this file
	*(int *)( out + 4 ) = 0x1010101;
	*(int *)( out + 8 ) = 0x2020202;
	*(int *)( out + 12 ) = 0x3030303;
	*(int *)( out + 16 ) = 0x4040404;
	*(int *)( out + 0x100 ) = 0x11111111;
	*(int *)( out + 0x104 ) = 0x12121212;
	*(int *)( out + 0x108 ) = 0x13131313;
	return out;
}

// SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (0, 31).

/*
=============
SyntheticDeadCode2
=============
*/
void SyntheticDeadCode2( char *pad )
{
	*(short *)( pad + 64 ) = 0x101;
	*(int *)( pad + 0x100 ) = 0x11111111;
	*(int *)( pad + 0x104 ) = 0x12121212;
}

/*
=============
LoadFile
=============
*/
int LoadFile( const char *filename, char **data )
{
	FILE *fp;
	int len;
	int read;

	*data = NULL;
	fp = fopen( filename, "rb" );
	if ( !fp )
		throw va( "file '%s' not found", filename );
	fseek( fp, 0, SEEK_END );
	len = ftell( fp );
	fseek( fp, 0, SEEK_SET );
	*data = new char[len + 1];
	read = fread( *data, 1, len, fp );
	fclose( fp );
	if ( read != len )
		throw va( "error reading file '%s'", filename );
	return len;
}

/*
=============
GetValues
=============
*/
void GetValues( ConvertValue *cv, const KeyValue *keyValues )
{
	const KeyValue *kv;
	ConvertValue *value;
	const char *string;

	for ( kv = keyValues; kv->key; kv++ )
	{
		value = cv->GetValue( kv->key );
		if ( !value )
			throw va( "Couldn't get value for key \"%s\"", kv->key );
		string = value->GetString();
		if ( !string )
			throw va( "Couldn't get value for key \"%s\"", kv->key );
		*kv->value = string;
	}
}

// SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (0, 18).

/*
=============
SyntheticDeadCode3
=============
*/
void SyntheticDeadCode3( char *pad )
{
	*(short *)( pad + 64 ) = 0x101;
	*(int *)( pad + 4 ) = 0x1010101;
}

// SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (0, 31).

/*
=============
SyntheticDeadCode4
=============
*/
void SyntheticDeadCode4( char *pad )
{
	*(short *)( pad + 64 ) = 0x101;
	*(int *)( pad + 0x100 ) = 0x11111111;
	*(int *)( pad + 0x104 ) = 0x12121212;
}

// SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (2, 434).

/*
=============
SyntheticDeadCode5
=============
*/
void SyntheticDeadCode5( char *pad )
{
	free( pad + 512 );
	free( pad + 516 );
	*(int *)( pad + 0x100 ) = 0x11111111;
	*(int *)( pad + 0x104 ) = 0x12121212;
	*(int *)( pad + 0x108 ) = 0x13131313;
	*(int *)( pad + 0x10c ) = 0x14141414;
	*(int *)( pad + 0x110 ) = 0x15151515;
	*(int *)( pad + 0x114 ) = 0x16161616;
	*(int *)( pad + 0x118 ) = 0x17171717;
	*(int *)( pad + 0x11c ) = 0x18181818;
	*(int *)( pad + 0x120 ) = 0x19191919;
	*(int *)( pad + 0x124 ) = 0x1a1a1a1a;
	*(int *)( pad + 0x128 ) = 0x1b1b1b1b;
	*(int *)( pad + 0x12c ) = 0x1c1c1c1c;
	*(int *)( pad + 0x130 ) = 0x1d1d1d1d;
	*(int *)( pad + 0x134 ) = 0x1e1e1e1e;
	*(int *)( pad + 0x138 ) = 0x1f1f1f1f;
	*(int *)( pad + 0x13c ) = 0x20202020;
	*(int *)( pad + 0x140 ) = 0x21212121;
	*(int *)( pad + 0x144 ) = 0x22222222;
	*(int *)( pad + 0x148 ) = 0x23232323;
	*(int *)( pad + 0x14c ) = 0x24242424;
	*(int *)( pad + 0x150 ) = 0x25252525;
	*(int *)( pad + 0x154 ) = 0x26262626;
	*(int *)( pad + 0x158 ) = 0x27272727;
	*(int *)( pad + 0x15c ) = 0x28282828;
	*(int *)( pad + 0x160 ) = 0x29292929;
	*(int *)( pad + 0x164 ) = 0x2a2a2a2a;
	*(int *)( pad + 0x168 ) = 0x2b2b2b2b;
	*(int *)( pad + 0x16c ) = 0x2c2c2c2c;
	*(int *)( pad + 0x170 ) = 0x2d2d2d2d;
	*(int *)( pad + 0x174 ) = 0x2e2e2e2e;
	*(int *)( pad + 0x178 ) = 0x2f2f2f2f;
	*(int *)( pad + 0x17c ) = 0x30303030;
	*(int *)( pad + 0x180 ) = 0x31313131;
	*(int *)( pad + 0x184 ) = 0x32323232;
	*(int *)( pad + 0x188 ) = 0x33333333;
	*(int *)( pad + 0x18c ) = 0x34343434;
	*(int *)( pad + 0x190 ) = 0x35353535;
	*(int *)( pad + 0x194 ) = 0x36363636;
	*(int *)( pad + 0x198 ) = 0x37373737;
	*(int *)( pad + 0x19c ) = 0x38383838;
}
