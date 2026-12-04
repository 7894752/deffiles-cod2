/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// The D3DFORMAT values the converters use (the original includes the DirectX 9 SDK's d3d9types.h,
// which is not redistributable; same enum tag so that signatures mangle identically).

#ifndef D3DFORMAT_H
#define D3DFORMAT_H

#ifndef MAKEFOURCC
#define MAKEFOURCC( ch0, ch1, ch2, ch3 ) \
	( (unsigned long)(unsigned char)( ch0 ) | ( (unsigned long)(unsigned char)( ch1 ) << 8 ) | \
	( (unsigned long)(unsigned char)( ch2 ) << 16 ) | ( (unsigned long)(unsigned char)( ch3 ) << 24 ) )
#endif

typedef enum _D3DFORMAT {
	D3DFMT_UNKNOWN		= 0,
	D3DFMT_A8R8G8B8		= 21,
	D3DFMT_X8R8G8B8		= 22,
	D3DFMT_A8			= 28,
	D3DFMT_L8			= 50,
	D3DFMT_A8L8			= 51,
	D3DFMT_Q8W8V8U8		= 63,
	D3DFMT_DXT1			= MAKEFOURCC( 'D', 'X', 'T', '1' ),
	D3DFMT_DXT3			= MAKEFOURCC( 'D', 'X', 'T', '3' ),
	D3DFMT_DXT5			= MAKEFOURCC( 'D', 'X', 'T', '5' ),
	D3DFMT_FORCE_DWORD	= 0x7fffffff
} D3DFORMAT;

#endif
