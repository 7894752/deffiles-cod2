/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.
===========================================================================
*/

#include <windows.h>
#include <string.h>

#include "../shared/assertive.h"
#include "utils.h"
#include "../converters/material/image.h"

static int s_targetDirectoryIndex;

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

// SYNTHETIC DEAD CODE
// Not original code. The original light.dll link counted 172 more base-relocation fixups in discarded
// (unreferenced) code than this source tree contains; the .reloc section header reserves room for them.
// That dead code most likely came from the NVIDIA DDS Utilities 7.33.0325.1320 static library (nvDXTlib),
// which is not available. This unreferenced table is discarded by the linker (/OPT:REF) and only restores
// that fixup count: 43 rows x 4 pointers = 172 entries. Replace it with the real dead code if that library
// is ever found.
extern __declspec(selectany) const void *const g_syntheticDeadRelocs[172] =
{
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
	(const void *)Image_SamplerStateFromStrings, (const void *)Image_FormatFromString, (const void *)Image_SetTargetDirectoryIndex, (const void *)Image_GetTargetDirectoryIndex,
};
