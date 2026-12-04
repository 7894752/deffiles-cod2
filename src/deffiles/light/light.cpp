/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// light.cpp - converts a light definition (light.gdf) into a lights/ file plus its images.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../shared/assertive.h"
#include "convert_value.h"
#include "utils.h"
#include "../converters/material/image.h"

static char s_outputPath[1024];

/*
==================
GetValue
==================
*/
static inline ConvertValue *GetValue( ConvertValue *cv, const char *key ) {
	ConvertValue *value;

	value = cv->GetValue( key );
	if ( !value ) {
		throw va( "missing value for key '%s'", key );
	}
	return value;
}

/*
==================
WriteLightType
==================
*/
static void WriteLightType( FILE *fp, ConvertValue *cv, const char *key ) {
	static const char *s_lightTypeNames[] = {
		NULL,
		NULL,
		"unshadowed point"
	};

	const char *typeName;
	unsigned type;

	typeName = GetValue( cv, key )->GetString();
	for ( type = 0; type < ARRAY_COUNT( s_lightTypeNames ); type++ ) {
		if ( s_lightTypeNames[type] && !strcmp( s_lightTypeNames[type], typeName ) ) {
			fputc( type, fp );
			return;
		}
	}
	throw va( "unknown light type string '%s'", typeName );
}

/*
==================
WriteImage
==================
*/
#line 72
static void WriteImage( FILE *fp, ConvertValue *cv, const char *imageKey, const char *filterKey, const char *formatKey, const char *noPicmipKey ) {
	ConvertValue *imageValue;
	ConvertValue *filterValue;
	ConvertValue *formatValue;
	ConvertValue *noPicmipValue;
	const char *imageName;
	char name[64];
	char *extension;
	char *format;
	char *filter;
	bool noPicmip;
	int imageFormat;
	unsigned char samplerState;
	GfxImage *image;
	int formatLen;
	int filterLen;

	imageValue = GetValue( cv, imageKey );
	filterValue = GetValue( cv, filterKey );
	formatValue = GetValue( cv, formatKey );
	noPicmipValue = GetValue( cv, noPicmipKey );

	imageName = imageValue->GetString();
	strcpy( name, SkipPath( imageName ) );
	extension = FindExtension( name );
	if ( *extension ) {
		assert( extension[-1] == '.' );
		extension[-1] = 0;
	}

	if ( *imageName ) {
		noPicmip = noPicmipValue->GetInteger() != 0;
		format = strdup( formatValue->GetString() );
		formatLen = strlen( format );
		if ( format[formatLen - 1] == '*' ) {
			format[formatLen - 1] = 0;
		}
		imageFormat = Image_FormatFromString( format );
		free( format );
		image = Image_Load( cv, imageName, 3, noPicmip, 1, 1 );
		Image_Save( cv, name, imageFormat, image, TS_FUNCTION );
	}

	filter = strdup( filterValue->GetString() );
	filterLen = strlen( filter );
	if ( filter[filterLen - 1] == '*' ) {
		filter[filterLen - 1] = 0;
	}
	samplerState = Image_SamplerStateFromStrings( "no tile", filter );
	free( filter );

	fputc( samplerState, fp );
	fputs( name, fp );
	fputc( 0, fp );
}

/*
==================
WriteLight
==================
*/
static void WriteLight( FILE *fp, ConvertValue *cv ) {
	WriteLightType( fp, cv, "lightType" );
	WriteImage( fp, cv, "colorMap", "filterColor", "formatColor", "nopicmipColor" );
	WriteImage( fp, cv, "attenuationMap", "filterAttenuation", "formatAttenuation", "nopicmipAttenuation" );
}

/*
==================
Convert
==================
*/
int Convert( ConvertValue *cv ) {
	FILE *fp;
	const char *platformDir;

	Image_SetTargetDirectoryIndex( 1 );
	platformDir = cv->GetTargetPlatformRootDirectory();
	if ( !strcmp( platformDir, "xenon/main/" ) ) {
		SetTargetPlatform( CONVERTER_PLATFORM_XENON );
	} else {
		SetTargetPlatform( CONVERTER_PLATFORM_PC );
	}

	fp = NULL;
	try {
		sprintf( s_outputPath, "%s%s", cv->GetTargetDirectory( 0 ), cv->GetName() );
		cv->AddTargetFile( s_outputPath );
		Image_BeginConversion( cv );
		fp = fopen( s_outputPath, "wb" );
		if ( !fp ) {
			printf( "Cannot open '%s'\n", s_outputPath );
			fflush( stdout );
			Image_EndConversion();
			return 1;
		}
		WriteLight( fp, cv );
		fclose( fp );
		fflush( stdout );
		Image_WriteCacheDependencies( cv );
		Image_EndConversion();
		return 0;
	} catch ( const char *message ) {
		if ( *message ) {
			printf( "\n************ ERROR ************\n" );
			printf( "%s\n\n", message );
		}
	}
	if ( fp ) {
		fclose( fp );
	}
	fflush( stdout );
	Image_EndConversion();
	return 1;
}
