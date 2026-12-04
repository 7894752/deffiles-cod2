/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.
===========================================================================
*/

#include <windows.h>
#include <string.h>

#include "../shared/assertive.h"
#include "convert_value.h"
#include "utils.h"
#include "../converters/material/image.h"

static int s_targetDirectoryIndex;

/*
=============
Image_SamplerStateFromStrings
=============
*/
#line 17
unsigned char Image_SamplerStateFromStrings( const char *clamp, const char *filter ) {
	unsigned char samplerState;

	assert( clamp );
	assert( filter );

	samplerState = 0;
	if ( !strcmp( clamp, "no tile" ) ) {
		samplerState = SAMPLER_CLAMP_U | SAMPLER_CLAMP_V;
	} else if ( !strcmp( clamp, "tile vertical" ) ) {
		samplerState = SAMPLER_CLAMP_U;
	} else if ( !strcmp( clamp, "tile horizontal" ) ) {
		samplerState = SAMPLER_CLAMP_V;
	} else if ( strcmp( clamp, "tile both" ) ) {
		throw va( "unknown tile mode '%s'", clamp );
	}

	if ( !strcmp( filter, "nearest" ) ) {
		return samplerState | SAMPLER_FILTER_NEAREST;
	}
	if ( !strcmp( filter, "linear" ) ) {
		return samplerState | SAMPLER_FILTER_LINEAR;
	}
	if ( !strcmp( filter, "bilinear" ) ) {
		return samplerState | SAMPLER_FILTER_LINEAR | SAMPLER_MIPMAP_NEAREST;
	}
	if ( !strcmp( filter, "trilinear" ) ) {
		return samplerState | SAMPLER_FILTER_LINEAR | SAMPLER_MIPMAP_LINEAR;
	}
	if ( !strcmp( filter, "anisotropic" ) ) {
		return samplerState | SAMPLER_FILTER_ANISO | SAMPLER_MIPMAP_NEAREST;
	}
	if ( !strcmp( filter, "<auto filter>" ) ) {
		return samplerState;
	}
	throw va( "unknown filter mode '%s'", filter );
}

/*
=============
Image_FormatFromString
=============
*/
int Image_FormatFromString( const char *name ) {
	static const EnumName s_formatNames[] = {
		{ "<auto compression>", IMG_FORMAT_INVALID },
		{ "DXT1", IMG_FORMAT_DXT1 },
		{ "DXT3", IMG_FORMAT_DXT3 },
		{ "DXT5", IMG_FORMAT_DXT5 },
		{ "Uncompressed", IMG_FORMAT_BITMAP_RGBA },
		{ "Alpha Only", IMG_FORMAT_BITMAP_ALPHA }
	};

	return StringToEnum( name, s_formatNames, ARRAY_COUNT( s_formatNames ), "unknown format '%s'" );
}

/*
=============
Image_SetTargetDirectoryIndex
=============
*/
void Image_SetTargetDirectoryIndex( int index ) {
	s_targetDirectoryIndex = index;
}

/*
=============
Image_GetTargetDirectoryIndex
=============
*/
int Image_GetTargetDirectoryIndex() {
	return s_targetDirectoryIndex;
}

/*
=============
Image_GetNameWithoutDirPrefix
=============
*/
const char *Image_GetNameWithoutDirPrefix( ConvertValue *cv ) {
	const char *name;
	const char *end;

	name = cv->GetName();
	if ( name[0] == '[' ) {
		end = strchr( name, ']' );
		if ( end )
			return end + 1;
	}
	return name;
}

/*
=============
Image_GetTargetDirectory
=============
*/
#line 113
void Image_GetTargetDirectory( ConvertValue *cv, int targetIndex, char *fullDir, int fullDirSize ) {
	const char *targetDir;
	char name[1024];
	char *end;
	const char *pos;
	int posIndex;

	targetDir = cv->GetTargetDirectory( targetIndex );
	I_strncpyz( name, cv->GetName(), sizeof( name ) );
	if ( name[0] != '[' ) {
		I_strncpyz( fullDir, targetDir, fullDirSize );
		return;
	}
	end = strchr( name, ']' );
	if ( !end ) {
		I_strncpyz( fullDir, targetDir, fullDirSize );
		return;
	}
	*end = 0;
	pos = strstr( targetDir, "/main/" );
	if ( !pos ) {
		I_strncpyz( fullDir, targetDir, fullDirSize );
		return;
	}
	pos += 6;
	posIndex = pos - targetDir;
	assert( posIndex + 1 <= fullDirSize );
	I_strncpyz( fullDir, targetDir, posIndex + 1 );
	I_strncpyz( fullDir + posIndex, name + 1, fullDirSize - posIndex );
	posIndex += strlen( name + 1 );
	I_strncpyz( fullDir + posIndex, pos - 1, fullDirSize - posIndex );
}
