/*
===========================================================================
Call of Duty 2 converter plugins (2005).

Byte order, strings and formatted output.
===========================================================================
*/

#ifndef Q_SHARED_H
#define Q_SHARED_H

#define MAX_INFO_STRING 1024

extern "C" {
short LittleShort_Util( short l );
int LittleLong_Util( int l );
void Swap_InitLittleEndian( void );
void Swap_InitBigEndian( void );
int I_strnicmp( const char *s1, const char *s2, int n );
int I_stricmp( const char *s1, const char *s2 );
char *va( const char *format, ... );
}

float LittleFloatRead_Util( int l );
int LittleFloatWrite_Util( float f );
short ShortSwap( short l );
short ShortNoSwap( short l );
int LongSwap( int l );
int LongNoSwap( int l );
unsigned __int64 Long64Swap( unsigned __int64 ll );
unsigned __int64 Long64NoSwap( unsigned __int64 ll );
float FloatReadSwap( int l );
float FloatReadNoSwap( int l );
int FloatWriteSwap( float f );
int FloatWriteNoSwap( float f );
void I_strncpyz( char *dest, const char *src, int destsize );
void I_strncat( char *dest, int size, const char *src );

/*
=============
I_strlen
=============
*/
inline int I_strlen( const char *s ) {
	return strlen( s );
}

#endif
