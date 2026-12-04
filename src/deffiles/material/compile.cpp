/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// compile.cpp - compiles the preprocessed material template text into the binary Material written to materials/.
// Keywords: allocLightmap ... textureTable (s_keywords, sorted for Parse_DispatchKeyword).

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "../shared/assertive.h"
#include "utils.h"
#include "q_round.h"
#include "convert_value.h"
#include "../converters/material/image.h"
#include "../converters/material/filebuffer.h"
#include "../../code/game/surfaceflags.h"
#include "parse_types.h"
#include "parse_inline.h"

extern "C" int alwaysfails;

extern "C" float Vec2Normalize( float *v );
unsigned char Material_UsageForName( const char *usageName );
int Material_GetLocale( ConvertValue *cv );
void Material_Compile( FILE *fp, const char *text, ConvertValue *cv );

enum {
	GFXS1_STENCIL_FRONT_ENABLE = 0x40,
	GFXS1_STENCIL_BACK_ENABLE = 0x80
};

#define MAX_MATERIAL_LITERALS		128
#define MAX_MATERIAL_TEXTURES		128
#define MAX_COMPOSITE_CHANNELS		4
#define MAX_ASSET_REFERENCES		4096
#define MAX_ASSET_NAME				64

struct MaterialWater
{
	int M;
	float Lx;
	float Lz;
	float windvel;
	float amplitude;
	float winddir[2];
	GfxImage *image;
};

// the texture table entry as the compiler collects it
struct CompileTextureDef
{
	char *name;
	unsigned char samplerState;
	unsigned char semantic;
	int format;
	union
	{
		GfxImage *image;
		MaterialWater water;
	};
};

struct MaterialLiteral
{
	char *name;
	float value[4];
};

struct CompileMaterial
{
	GfxImage *refImage;
	short width;
	short height;
	unsigned char gameFlags;
	bool sunPartitionClippableGiven;
	bool allocLightmapGiven;
	unsigned short stateFlags;
	unsigned char usage;
	int locale;
	char sort;
	bool sortGiven;
	bool clamp;
	bool clampGiven;
	unsigned char textureAtlasRowCount;
	unsigned char textureAtlasColumnCount;
	bool textureAtlasGiven;
	float tessSize;
	bool tessSizeGiven;
	unsigned char cameraRegion;
	float maxDeformMove;
	int surfaceFlags;
	int contents;
	char *techniqueSet;
	int literalCount;
	MaterialLiteral literals[MAX_MATERIAL_LITERALS];
	int textureCount;
	CompileTextureDef textures[MAX_MATERIAL_TEXTURES];
	unsigned int stateBits[2];
	bool alphaFuncGiven;
	bool blendFuncRgbGiven;
	bool blendFuncAlphaGiven;
	bool colorWriteGiven;
	bool cullFaceGiven;
	bool depthFuncGiven;
	bool depthWriteGiven;
	bool fogGiven;
	bool polygonOffsetGiven;
	bool stencilGiven;
	bool stencilOpGiven[2];
	bool stencilFuncGiven[2];
};

struct CompileGlob
{
	ConvertValue *cv;
	CompileMaterial material;
	int targetPlatform;
	int assetCount;
	char assets[MAX_ASSET_REFERENCES][MAX_ASSET_NAME];
};

// the runtime structures the compiler writes (sizes checked by asserts)
struct MaterialInfo
{
	const char *name;
	const char *refImageName;
	short unused0;
	short unused1;
	unsigned char gameFlags;
	char sortKey;
	unsigned char textureAtlasRowCount;
	unsigned char textureAtlasColumnCount;
	float maxDeformMove;
	unsigned char cameraRegion;
	unsigned char usage;
	unsigned short stateFlags;
	int locale;
	short width;
	short height;
	float tessSize;
	int surfaceFlags;
	int contents;
};

struct MaterialTextureDef
{
	const char *name;
	unsigned char samplerState;
	unsigned char semantic;
	void *data;
};

struct Material
{
	MaterialInfo info;
	unsigned int stateBits[2];
	unsigned short textureCount;
	unsigned short constantCount;
	const char *techniqueSet;
	MaterialTextureDef *textureTable;
	void *constantTable;
};

struct infoParm_t
{
	const char *name;
	int clearSolid;
	int surfaceFlags;
	int contents;
	int toolFlags;
};

static CompileGlob s_compile;

// SYNTHETIC DEAD CODE
// Not original code. In the original compile.obj the literals "token", "parse" and ".\compile.cpp" are emitted
// before the 'allocLightmap' message, so an unused function referencing them (most likely an unused keyword
// handler with the parse/token asserts) was compiled before Material_ParseAllocLightmap. Its body is lost; this
// stand-in references the three literals so that they are emitted in the original order, and has the ICF key
// (3 relocations, 68 bytes) that keeps the original /OPT:ICF survivors (see the note in eval.cpp). The linker
// discards it. Replace it with the real function if it is ever found.

/*
=============
Material_SyntheticDeadLiterals
=============
*/
void Material_SyntheticDeadLiterals( char *buffer )
{
	((const char **)buffer)[0] = ".\\compile.cpp";
	((const char **)buffer)[1] = "parse";
	((const char **)buffer)[2] = "token";
	*(int *)( buffer + 0x100 ) = 0x11111111;
	*(int *)( buffer + 0x104 ) = 0x12121212;
	*(int *)( buffer + 0x108 ) = 0x13131313;
	*(int *)( buffer + 0x10c ) = 0x14141414;
}

/*
=============
Material_ParseAllocLightmap
=============
*/
#line 121
static int Material_ParseAllocLightmap( Parse *parse, Token *token )
{
	int allocLightmap;

	assert( parse );
	assert( token );

	if ( s_compile.material.allocLightmapGiven )
		Parse_Error( parse, "'allocLightmap' specified more than once" );
	s_compile.material.allocLightmapGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_EvalInteger( parse, &allocLightmap );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	if ( allocLightmap )
		s_compile.material.gameFlags |= 2;
	return 0;
}

/*
=============
Material_ParseClamp
=============
*/
static int Material_ParseClamp( Parse *parse, Token *token )
{
	int clamp;

	if ( s_compile.material.clampGiven )
		Parse_FatalError( parse, "clamp already given" );
	s_compile.material.clampGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_EvalInteger( parse, &clamp );
	s_compile.material.clamp = clamp != 0;
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParsePolygonOffset
=============
*/
#line 546
static int Material_ParsePolygonOffset( Parse *parse, Token *token )
{
	int polygonOffset;

	assert( parse );
	assert( token );

	if ( s_compile.material.polygonOffsetGiven )
		Parse_Error( parse, "'polygonOffset' specified more than once" );
	s_compile.material.polygonOffsetGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ReadInteger( parse, &polygonOffset );
	switch ( polygonOffset )
	{
	case 0:
		break;
	case 1:
		s_compile.material.stateBits[1] |= 0x10;
		break;
	case 2:
		s_compile.material.stateBits[1] |= 0x20;
		break;
	default:
		Parse_ErrorExpected( parse, "0, 1, or 2", va( "%i", polygonOffset ) );
		break;
	}
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_LoadImage
=============
*/
#line 612
GfxImage *Material_LoadImage( const char *name, int mapType, bool noPicmip )
{
	assert( name );

	if ( !name[0] )
		throw va( "a required image is blank" );
	if ( name[0] == '$' )
		return Image_LoadBuiltinImage( name, mapType );
	return Image_Load( s_compile.cv, name, mapType, noPicmip, s_compile.material.textureAtlasRowCount, s_compile.material.textureAtlasColumnCount );
}

/*
=============
Material_ParseSort
=============
*/
static int Material_ParseSort( Parse *parse, Token *token )
{
	int sort;

	if ( s_compile.material.sortGiven )
		Parse_FatalError( parse, "sort already given" );
	s_compile.material.sortGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_EvalInteger( parse, &sort );
	s_compile.material.sort = (char)sort;
	if ( s_compile.material.sort != sort )
		Parse_FatalError( parse, va( "sort value %i not in range [-128, 127]\n", sort ) );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_StencilSide
=============
*/
static inline int Material_StencilSide( const Token *token )
{
	static const EnumName s_stencilSideNames[] =
	{
		{ "Front", 0 },
		{ "Back", 1 },
	};
	return StringToEnum( token->text, s_stencilSideNames, ARRAY_COUNT( s_stencilSideNames ), "stencil side '%s' should be 'Front' or 'Back'" );
}

/*
=============
Material_ParseStencilFunc
=============
*/
#line 746
static int Material_ParseStencilFunc( Parse *parse, Token *token )
{
	static const EnumName s_stencilFuncNames[] =
	{
		{ "Never", 0 },
		{ "Less", 1 },
		{ "Equal", 2 },
		{ "LessEqual", 3 },
		{ "Greater", 4 },
		{ "NotEqual", 5 },
		{ "GreaterEqual", 6 },
		{ "Always", 7 },
	};
#line 748
	int funcShift[2] = { 17, 29 };
	int side;

	assert( parse );
	assert( token );

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_NAME );
	side = Material_StencilSide( token );
	if ( s_compile.material.stencilFuncGiven[side] )
		Parse_Error( parse, va( "'stencilFunc' already specified for side '%s'\n", token->text ) );
	s_compile.material.stencilFuncGiven[side] = true;

	Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
	Parse_ExpectTokenType( parse, token, TOKEN_NAME );
	s_compile.material.stateBits[1] |= StringToEnum( token->text, s_stencilFuncNames, ARRAY_COUNT( s_stencilFuncNames ), "unknown stencil func '%s'" ) << funcShift[side];
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseStencilOp
=============
*/
#line 789
static int Material_ParseStencilOp( Parse *parse, Token *token )
{
	static const EnumName s_stencilOpNames[] =
	{
		{ "Keep", 0 },
		{ "Zero", 1 },
		{ "Replace", 2 },
		{ "IncrSat", 3 },
		{ "DecrSat", 4 },
		{ "Invert", 5 },
		{ "Incr", 6 },
		{ "Decr", 7 },
	};
#line 791
	int opShift[2][3] = { { 11, 14, 8 }, { 23, 26, 20 } };
	int side;
	int opIndex;

	assert( parse );
	assert( token );

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_NAME );
	side = Material_StencilSide( token );
	if ( s_compile.material.stencilOpGiven[side] )
		Parse_Error( parse, va( "'stencilOp' already specified for side '%s'\n", token->text ) );
	s_compile.material.stencilOpGiven[side] = true;

	for ( opIndex = 0; opIndex < 3; opIndex++ )
	{
		Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
		Parse_ExpectTokenType( parse, token, TOKEN_NAME );
		s_compile.material.stateBits[1] |= StringToEnum( token->text, s_stencilOpNames, ARRAY_COUNT( s_stencilOpNames ), "unknown stencil op '%s'" ) << opShift[side][opIndex];
	}
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseSunPartitionClippable
=============
*/
static int Material_ParseSunPartitionClippable( Parse *parse, Token *token )
{
	int clippable;

	if ( s_compile.material.sunPartitionClippableGiven )
		Parse_FatalError( parse, "sunPartitionClippable already given" );
	s_compile.material.sunPartitionClippableGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_EvalInteger( parse, &clippable );
	s_compile.material.gameFlags |= clippable != 0;
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseTechniqueSet
=============
*/
static int Material_ParseTechniqueSet( Parse *parse, Token *token )
{
	if ( s_compile.material.techniqueSet )
		Parse_Error( parse, "techniqueSet already specified" );
	Parse_ReadString( parse, token );
	s_compile.material.techniqueSet = strdup( token->text );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseTessSize
=============
*/
static int Material_ParseTessSize( Parse *parse, Token *token )
{
	if ( s_compile.material.tessSizeGiven )
		Parse_FatalError( parse, "tessSize already given" );
	s_compile.material.tessSizeGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_EvalNumber( parse, &s_compile.material.tessSize );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseTextureAtlas
=============
*/
#line 862
static int Material_ParseTextureAtlas( Parse *parse, Token *token )
{
	int textureAtlasRowCount;
	int textureAtlasColumnCount;

	if ( s_compile.material.textureAtlasGiven )
		Parse_FatalError( parse, "textureAtlas already specified" );
	s_compile.material.textureAtlasGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_EvalInteger( parse, &textureAtlasRowCount );
	Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
	Parse_EvalInteger( parse, &textureAtlasColumnCount );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	assertWithInt( textureAtlasRowCount > 0, textureAtlasRowCount );
	assertWithInt( textureAtlasColumnCount > 0, textureAtlasColumnCount );
	assertWithInt( textureAtlasRowCount <= 64, textureAtlasRowCount );
	assertWithInt( textureAtlasColumnCount <= 64, textureAtlasColumnCount );

	s_compile.material.textureAtlasRowCount = textureAtlasRowCount;
	s_compile.material.textureAtlasColumnCount = textureAtlasColumnCount;
	return 0;
}

/*
=============
Material_GetTextureImage
=============
*/
#line 995
static GfxImage *Material_GetTextureImage( const CompileTextureDef *texdef )
{
	assert( texdef );
	assert( texdef->semantic != TS_WATER_MAP );
	return texdef->image;
}

/*
=============
Material_BuildRemap
=============
*/
static void Material_BuildRemap( unsigned char *remap, float scale, float bias )
{
	int index;

	for ( index = 0; index < 256; index++ )
		remap[index] = min( 255, max( 0, RoundToInt( index * scale + bias ) ) );
}

/*
=============
Material_AddAsset
=============
*/
#line 1271
const char *Material_AddAsset( const char *name )
{
	int assetIndex;

	for ( assetIndex = 0; assetIndex < s_compile.assetCount; assetIndex++ )
	{
		if ( !strcmp( s_compile.assets[assetIndex], name ) )
			return s_compile.assets[assetIndex];
	}

	assert( assetIndex == s_compile.assetCount );
	if ( assetIndex >= ARRAY_COUNT( s_compile.assets ) )
		throw va( "more than %i asset references", ARRAY_COUNT( s_compile.assets ) );
	if ( strlen( name ) >= sizeof( s_compile.assets[0] ) )
		throw va( "asset name '%s' is too long (more than %i characters)", sizeof( s_compile.assets[0] ) - 1 );
	s_compile.assetCount++;
	strcpy( s_compile.assets[assetIndex], name );
	return s_compile.assets[assetIndex];
}

/*
=============
Material_AddAssetPath
=============
*/
static const char *Material_AddAssetPath( const char *path )
{
	const char *name;
	char lowerName[MAX_ASSET_NAME];

	name = SkipPath( path );
	if ( strlen( name ) >= MAX_ASSET_NAME )
		throw va( "asset name '%s' is too long (more than %i characters)", MAX_ASSET_NAME - 1 );
	strcpy( lowerName, name );
	strlwr( lowerName );
	return Material_AddAsset( lowerName );
}

/*
=============
Material_WriteImageName
=============
*/
#line 1323
static void Material_WriteImageName( const char *imagePath, char *imageName, FileBuffer *fbuf, int imageNameSize )
{
	const char *name;
	char *extension;
	int length;

	name = SkipPath( imagePath );
	extension = FindExtension( (char *)name );
	if ( *extension )
	{
		extension--;
		assert( *extension == '.' );
	}
	length = extension - name;
	if ( length >= imageNameSize )
		throw va( "image name '%s' (minus extension) is longer than %i characters", name, imageNameSize - 1 );
	memcpy( imageName, name, length );
	imageName[length] = 0;
	FileBuffer_WritePointer( fbuf, Material_AddAssetPath( imageName ) );
}

#line 1354
// Inlined into Material_WriteLiteralTable; inferred from that function's register use in the original.

/*
=============
Material_WriteAsset
=============
*/
static void Material_WriteAsset( FileBuffer *fbuf, const char *name )
{
	FileBuffer_WritePointer( fbuf, Material_AddAsset( name ) );
}

/*
=============
Material_WriteTextureTable
=============
*/
static void Material_WriteTextureTable( FileBuffer *fbuf, CompileTextureDef *textures, int textureCount )
{
	int textureIndex;
	CompileTextureDef *texdef;
	int start;
	int end;
	char imageName[MAX_ASSET_NAME];
	unsigned char semantic;
	GfxImage *image;
	int format;

	for ( textureIndex = 0; textureIndex < textureCount; textureIndex++ )
	{
		texdef = &textures[textureIndex];
		start = fbuf->sizeUsed;
		Material_WriteAsset( fbuf, texdef->name );
		FileBuffer_WriteByte( fbuf, texdef->samplerState );
		FileBuffer_WriteByte( fbuf, texdef->semantic );
		FileBuffer_WriteByte( fbuf, 0 );
		FileBuffer_WriteByte( fbuf, 0 );
		if ( texdef->semantic == TS_WATER_MAP )
		{
			FileBuffer_WritePointer( fbuf, &texdef->water );
		}
		else
		{
			semantic = texdef->semantic;
			image = texdef->image;
			format = texdef->format;
			Material_WriteImageName( image->name, imageName, fbuf, sizeof( imageName ) );
			Image_Save( s_compile.cv, imageName, format, image, semantic );
		}
		end = fbuf->sizeUsed;
#line 1387
		assertWithInt( end - start == sizeof( MaterialTextureDef ), end - start );
	}

	for ( textureIndex = 0; textureIndex < textureCount; textureIndex++ )
	{
		texdef = &textures[textureIndex];
		if ( texdef->semantic == TS_WATER_MAP )
		{
			FileBuffer_ResolvePointer( fbuf, &texdef->water );
			FileBuffer_WriteLong( fbuf, texdef->water.M );
			FileBuffer_WriteFloat( fbuf, texdef->water.Lx );
			FileBuffer_WriteFloat( fbuf, texdef->water.Lz );
			FileBuffer_WriteFloat( fbuf, texdef->water.windvel );
			FileBuffer_WriteFloat( fbuf, texdef->water.amplitude );
			FileBuffer_WriteFloats( fbuf, texdef->water.winddir, 2 );
			FileBuffer_WriteLong( fbuf, 0 );
		}
	}
}

/*
=============
Material_WriteLiteralTable
=============
*/
static void Material_WriteLiteralTable( FileBuffer *fbuf, const MaterialLiteral *literals, int literalCount )
{
	int literalIndex;

	for ( literalIndex = 0; literalIndex < literalCount; literalIndex++ )
	{
		Material_WriteAsset( fbuf, literals[literalIndex].name );
		FileBuffer_WriteFloat( fbuf, literals[literalIndex].value[0] );
		FileBuffer_WriteFloat( fbuf, literals[literalIndex].value[1] );
		FileBuffer_WriteFloat( fbuf, literals[literalIndex].value[2] );
		FileBuffer_WriteFloat( fbuf, literals[literalIndex].value[3] );
	}
}

/*
=============
Material_Write
=============
*/
#line 1470
void Material_Write( FILE *fp, const char *materialName )
{
	FileBuffer fbuf;
	char name[MAX_PATH];
	char refImageName[MAX_ASSET_NAME];
	unsigned char gameFlags;
	unsigned short stateFlags;
	int assetIndex;
	int assetCount;

	FileBuffer_Init( &fbuf );
	fbuf.bigEndian = IsTargetPlatformXenon();
	CopyNormalizedPath( materialName, name, sizeof( name ) );
	FileBuffer_WritePointer( &fbuf, name );
	assert( s_compile.material.refImage );
	Material_WriteImageName( s_compile.material.refImage->name, refImageName, &fbuf, sizeof( refImageName ) );
	FileBuffer_WriteShort( &fbuf, 0 );
	FileBuffer_WriteShort( &fbuf, 0 );
	gameFlags = s_compile.material.gameFlags;
	if ( s_compile.material.surfaceFlags & SURF_NOMARKS ) gameFlags |= 4;
	if ( s_compile.material.surfaceFlags & SURF_SKY ) gameFlags |= 8;
	FileBuffer_WriteByte( &fbuf, gameFlags );
	FileBuffer_WriteByte( &fbuf, s_compile.material.sort );
	FileBuffer_WriteByte( &fbuf, s_compile.material.textureAtlasRowCount );
	FileBuffer_WriteByte( &fbuf, s_compile.material.textureAtlasColumnCount );
	FileBuffer_WriteFloat( &fbuf, s_compile.material.maxDeformMove );
	FileBuffer_WriteByte( &fbuf, s_compile.material.cameraRegion );
	FileBuffer_WriteByte( &fbuf, s_compile.material.usage );
	stateFlags = s_compile.material.stateFlags;
	if ( s_compile.material.clamp )
		stateFlags |= 0x80;
	FileBuffer_WriteShort( &fbuf, stateFlags );
	FileBuffer_WriteLong( &fbuf, s_compile.material.locale );
	FileBuffer_WriteShort( &fbuf, s_compile.material.width );
	FileBuffer_WriteShort( &fbuf, s_compile.material.height );
	FileBuffer_WriteFloat( &fbuf, s_compile.material.tessSize );
	FileBuffer_WriteLong( &fbuf, s_compile.material.surfaceFlags );
	FileBuffer_WriteLong( &fbuf, s_compile.material.contents );
	assert( fbuf.sizeUsed == sizeof( MaterialInfo ) );

	FileBuffer_WriteLong( &fbuf, s_compile.material.stateBits[0] );
	FileBuffer_WriteLong( &fbuf, s_compile.material.stateBits[1] );

	FileBuffer_WriteShort( &fbuf, s_compile.material.textureCount );
	FileBuffer_WriteShort( &fbuf, s_compile.material.literalCount );

	FileBuffer_WritePointer( &fbuf, s_compile.material.techniqueSet );
	FileBuffer_WritePointer( &fbuf, s_compile.material.textures );
	FileBuffer_WritePointer( &fbuf, s_compile.material.literals );
	assert( fbuf.sizeUsed == sizeof( Material ) );

	FileBuffer_ResolvePointer( &fbuf, s_compile.material.textures );
	Material_WriteTextureTable( &fbuf, s_compile.material.textures, s_compile.material.textureCount );
	FileBuffer_ResolvePointer( &fbuf, s_compile.material.literals );
	Material_WriteLiteralTable( &fbuf, s_compile.material.literals, s_compile.material.literalCount );
	FileBuffer_ResolvePointer( &fbuf, s_compile.material.techniqueSet );
	FileBuffer_WriteString( &fbuf, s_compile.material.techniqueSet );
	free( s_compile.material.techniqueSet );
	s_compile.material.techniqueSet = NULL;
	FileBuffer_ResolvePointer( &fbuf, name );
	FileBuffer_WriteString( &fbuf, name );
	assetCount = s_compile.assetCount;
	for ( assetIndex = 0; assetIndex < assetCount; assetIndex++ )
	{
		FileBuffer_ResolvePointer( &fbuf, s_compile.assets[assetIndex] );
		FileBuffer_WriteString( &fbuf, s_compile.assets[assetIndex] );
	}
	s_compile.assetCount = 0;
	FileBuffer_WriteToFile( &fbuf, materialName, fp );
	FileBuffer_Free( &fbuf );
}

static const infoParm_t surfaceTypeParms[] =
{
	{ "asphalt", 0, 0x1600000, 0x0, 0 },
	{ "bark", 0, 0x100000, 0x0, 0 },
	{ "brick", 0, 0x200000, 0x0, 0 },
	{ "carpet", 0, 0x300000, 0x0, 0 },
	{ "cloth", 0, 0x400000, 0x0, 0 },
	{ "concrete", 0, 0x500000, 0x0, 0 },
	{ "dirt", 0, 0x600000, 0x0, 0 },
	{ "flesh", 0, 0x700000, 0x0, 0 },
	{ "foliage", 1, 0x800000, 0x2, 0 },
	{ "glass", 1, 0x900000, 0x10, 0 },
	{ "grass", 0, 0xa00000, 0x0, 0 },
	{ "gravel", 0, 0xb00000, 0x0, 0 },
	{ "ice", 0, 0xc00000, 0x0, 0 },
	{ "metal", 0, 0xd00000, 0x0, 0 },
	{ "mud", 0, 0xe00000, 0x0, 0 },
	{ "paper", 0, 0xf00000, 0x0, 0 },
	{ "plaster", 0, 0x1000000, 0x0, 0 },
	{ "rock", 0, 0x1100000, 0x0, 0 },
	{ "sand", 0, 0x1200000, 0x0, 0 },
	{ "snow", 0, 0x1300000, 0x0, 0 },
	{ "water", 1, 0x1400000, 0x20, 0 },
	{ "wood", 0, 0x1500000, 0x0, 0 },
};

static const infoParm_t infoParms[] =
{
	{ "missileClip", 1, 0x0, 0x80, 0 },
	{ "bulletClip", 1, 0x0, 0x2000, 0 },
	{ "playerClip", 1, 0x0, 0x10000, 0 },
	{ "aiClip", 1, 0x0, 0x20000, 0 },
	{ "vehicleClip", 1, 0x0, 0x200, 0 },
	{ "itemClip", 1, 0x0, 0x400, 0 },
	{ "canShootClip", 0, 0x0, 0x40, 0 },
	{ "aiSightClip", 1, 0x0, 0x1000, 0 },
	{ "noFallDamage", 0, 0x1, 0x0, 0 },
	{ "noSteps", 0, 0x2000, 0x0, 0 },
	{ "noImpact", 0, 0x10, 0x0, 0 },
	{ "noMarks", 0, SURF_NOMARKS, 0x0, 0 },
	{ "noDrop", 1, 0x0, 0x80000000, 0 },
	{ "slick", 0, 0x2, 0x0, 0 },
	{ "ladder", 0, 0x8, 0x0, 0 },
	{ "mantleOn", 0, 0x2000000, 0x1000000, 0 },
	{ "mantleOver", 0, 0x4000000, 0x1000000, 0 },
	{ "noLightmap", 0, 0x0, 0x0, 0 },
	{ "noDynamicLight", 0, 0x20000, 0x0, 0 },
	{ "noCastShadow", 0, 0x40000, 0x0, 0 },
	{ "noDraw", 0, 0x80, 0x0, 0 },
	{ "drawToggle", 0, 0x0, 0x0, 2 },
	{ "portal", 1, 0x80000000, 0x0, 0 },
	{ "occluder", 0, 0x0, 0x0, 1 },
	{ "origin", 1, 0x0, 0x0, 4 },
	{ "sky", 1, SURF_SKY, CONTENTS_SKY, 0 },
	{ "radialNormals", 0, 0x0, 0x0, 8 },
	{ "nonColliding", 1, 0x0, 0x4, 0 },
	{ "nonSolid", 1, 0x4000, 0x0, 0 },
	{ "transparent", 0, 0x0, 0x20000000, 0 },
	{ "detail", 0, 0x0, 0x8000000, 0 },
	{ "structural", 0, 0x0, 0x10000000, 0 },
};

/*
=============
Material_ApplyInfoParm
=============
*/
static void Material_ApplyInfoParm( CompileMaterial *material, const infoParm_t *parm )
{
	material->stateFlags |= parm->toolFlags;
	material->surfaceFlags |= parm->surfaceFlags;
	material->contents |= parm->contents;
	if ( parm->clearSolid )
		material->contents &= ~1;
}

/*
=============
Material_SetSurfaceType
=============
*/
#line 1555
static void Material_SetSurfaceType( CompileMaterial *material, ConvertValue *cv )
{
	ConvertValue *value;
	const char *surfaceTypeName;
	int parmIndex;

	material->surfaceFlags = 0;
	material->contents = 1;
	value = cv->GetValue( "surfaceType" );
	if ( !value )
		return;
	surfaceTypeName = value->GetString();
	sanityCheck( surfaceTypeName );
	if ( !strcmp( surfaceTypeName, "<error>" ) )
		throw va( "surfaceType wasn't set in Asset Manager" );
	if ( strcmp( surfaceTypeName, "<none>" ) )
	{
		for ( parmIndex = 0; parmIndex < ARRAY_COUNT( surfaceTypeParms ); parmIndex++ )
		{
			if ( !strcmp( surfaceTypeName, surfaceTypeParms[parmIndex].name ) )
			{
				Material_ApplyInfoParm( material, &surfaceTypeParms[parmIndex] );
				return;
			}
		}

		sanityCheckFail( va( "surfaceTypeName '%s' not in surfaceTypeParms array", surfaceTypeName ) );
	}
}

/*
=============
Material_SetInfoParms
=============
*/
static void Material_SetInfoParms( CompileMaterial *material, ConvertValue *cv )
{
	ConvertValue *value;
	int parmIndex;

	Material_SetSurfaceType( material, cv );
	for ( parmIndex = 0; parmIndex < ARRAY_COUNT( infoParms ); parmIndex++ )
	{
		value = cv->GetValue( infoParms[parmIndex].name );
		if ( value && value->GetInteger() )
			Material_ApplyInfoParm( material, &infoParms[parmIndex] );
	}
}

/*
=============
Material_SetUsage
=============
*/
#line 1602
void Material_SetUsage( CompileMaterial *material, ConvertValue *cv )
{
	ConvertValue *value;
	const char *usageName;

	assert( material->usage == 0 );
	assert( material->locale == 0 );

	value = cv->GetValue( "usage" );
	if ( value )
	{
		usageName = value->GetString();
		if ( usageName[0] == '-' )
			throw va( "Material usage '%s' is a separator, not a valid value", usageName );
		if ( strcmp( usageName, "<not in editor>" ) )
		{
			material->usage = Material_UsageForName( usageName );
			if ( !material->usage )
				throw va( "Material usage '%s' is not valid.\nEither the GDT or 'materials/usage.txt' is out of date.\n", usageName );
		}
	}
	material->locale = Material_GetLocale( cv );
}

/*
=============
Material_CheckKeys
=============
*/
static void Material_CheckKeys( Parse *parse )
{
	if ( !s_compile.material.techniqueSet )
		Parse_FatalError( parse, "No techniqueSet specified" );
	if ( !s_compile.material.sortGiven )
		Parse_FatalError( parse, "No sort key specified" );
	if ( !s_compile.material.clampGiven )
		Parse_FatalError( parse, "No clamp key specified" );
	if ( !s_compile.material.sunPartitionClippableGiven )
		Parse_FatalError( parse, "No sunPartitionClippable key specified" );
	if ( !s_compile.material.allocLightmapGiven )
		Parse_FatalError( parse, "No allocLightmap key specified" );
	if ( !s_compile.material.tessSizeGiven )
		Parse_FatalError( parse, "No tessSize key specified" );
	if ( !s_compile.material.textureAtlasGiven )
		Parse_FatalError( parse, "No textureAtlas key specified" );
	if ( !s_compile.material.alphaFuncGiven )
		Parse_FatalError( parse, "No alphaTest key specified" );
	if ( !s_compile.material.blendFuncRgbGiven )
		Parse_FatalError( parse, "No blendFunc key specified" );
	if ( !s_compile.material.blendFuncAlphaGiven )
		Parse_FatalError( parse, "No separateAlphaBlendFunc key specified" );
	if ( !s_compile.material.colorWriteGiven )
		Parse_FatalError( parse, "No colorWrite key specified" );
	if ( !s_compile.material.cullFaceGiven )
		Parse_FatalError( parse, "No cull key specified" );
	if ( !s_compile.material.depthFuncGiven )
		Parse_FatalError( parse, "No depthTest key specified" );
	if ( !s_compile.material.depthWriteGiven )
		Parse_FatalError( parse, "No depthWrite key specified" );
	if ( !s_compile.material.fogGiven )
		Parse_FatalError( parse, "No fog key specified" );
	if ( !s_compile.material.polygonOffsetGiven )
		Parse_FatalError( parse, "No polygonOffset key specified" );
	if ( !s_compile.material.stencilGiven )
		Parse_FatalError( parse, "No stencil key specified" );

	if ( s_compile.material.stateBits[1] & GFXS1_STENCIL_FRONT_ENABLE )
	{
		if ( !s_compile.material.stencilFuncGiven[0] )
			Parse_FatalError( parse, "front stencil func in use but unspecified" );
		if ( !s_compile.material.stencilOpGiven[0] )
			Parse_FatalError( parse, "front stencil func in use but unspecified" );
	}
	else
	{
		if ( s_compile.material.stencilFuncGiven[0] )
			Parse_FatalError( parse, "front stencil func unused but specified" );
		if ( s_compile.material.stencilOpGiven[0] )
			Parse_FatalError( parse, "front stencil func unused but specified" );
	}

	if ( s_compile.material.stateBits[1] & GFXS1_STENCIL_BACK_ENABLE )
	{
		if ( !s_compile.material.stencilFuncGiven[1] )
			Parse_FatalError( parse, "back stencil func in use but unspecified" );
		if ( !s_compile.material.stencilOpGiven[1] )
			Parse_FatalError( parse, "back stencil func in use but unspecified" );
	}
	else
	{
		if ( s_compile.material.stencilFuncGiven[1] )
			Parse_FatalError( parse, "back stencil func unused but specified" );
		if ( s_compile.material.stencilOpGiven[1] )
			Parse_FatalError( parse, "back stencil func unused but specified" );
	}
}

#include "parse.h"

/*
=============
Material_ParseAlphaTest
=============
*/
#line 152
static int Material_ParseAlphaTest( Parse *parse, Token *token )
{
	static const EnumName s_alphaTestNames[] =
	{
		{ "Always", 0x800 },
		{ "GT0", 0x1000 },
		{ "LT128", 0x2000 },
		{ "GE128", 0x3000 },
	};
#line 154
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile.material.alphaFuncGiven )
		Parse_Error( parse, "'alphaFunc' specified more than once" );
	s_compile.material.alphaFuncGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, &name, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	s_compile.material.stateBits[0] |= StringToEnum( name.text, s_alphaTestNames, ARRAY_COUNT( s_alphaTestNames ), "unknown alphaFunc '%s'" );
	return 0;
}

/*
=============
Material_ParseBlendFunc
=============
*/
#line 201
static void Material_ParseBlendFunc( Parse *parse, int *blendOp, Token *token, int *srcBlend, int *destBlend )
{
	static const EnumName s_blendOpNames[] =
	{
		{ "Disable", 0 },
		{ "Add", 1 },
		{ "Subtract", 2 },
		{ "RevSubtract", 3 },
		{ "Min", 4 },
		{ "Max", 5 },
	};
#line 203
	static const EnumName s_blendNames[] =
	{
		{ "Zero", 1 },
		{ "One", 2 },
		{ "SrcColor", 3 },
		{ "InvSrcColor", 4 },
		{ "SrcAlpha", 5 },
		{ "InvSrcAlpha", 6 },
		{ "DestAlpha", 7 },
		{ "InvDestAlpha", 8 },
		{ "DestColor", 9 },
		{ "InvDestColor", 10 },
		{ "BlendFactor", 12 },
		{ "InvBlendFactor", 13 },
	};
#line 203
	TokenBuffer<256> opName;
	TokenBuffer<256> srcName;
	TokenBuffer<256> destName;

	assert( parse );
	assert( token );

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, &opName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
	Parse_ExpectTokenType( parse, &srcName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
	Parse_ExpectTokenType( parse, &destName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	*blendOp = StringToEnum( opName.text, s_blendOpNames, ARRAY_COUNT( s_blendNames ), "unknown source blend op '%s'" );
	*srcBlend = StringToEnum( srcName.text, s_blendNames, ARRAY_COUNT( s_blendNames ), "unknown source blend '%s'" );
	*destBlend = StringToEnum( destName.text, s_blendNames, ARRAY_COUNT( s_blendNames ), "unknown destination blend '%s'" );
	if ( ( *blendOp == 1 || *blendOp == 2 ) && *srcBlend == 2 && *destBlend == 1 )
		*blendOp = 0;
}

/*
=============
Material_ParseSeparateAlphaBlendFunc
=============
*/
#line 232
static int Material_ParseSeparateAlphaBlendFunc( Parse *parse, Token *token )
{
	int blendOp;
	int srcBlend;
	int destBlend;

	assert( parse );
	assert( token );

	if ( s_compile.material.blendFuncAlphaGiven )
		Parse_Error( parse, "'blendFuncAlpha' specified more than once" );
	s_compile.material.blendFuncAlphaGiven = true;

	Material_ParseBlendFunc( parse, &blendOp, token, &srcBlend, &destBlend );
	s_compile.material.stateBits[0] |= ( srcBlend | ( ( destBlend | ( blendOp << 4 ) ) << 4 ) ) << 16;
	return 0;
}

/*
=============
Material_ParseBlendFuncRgb
=============
*/
#line 252
static int Material_ParseBlendFuncRgb( Parse *parse, Token *token )
{
	int blendOp;
	int srcBlend;
	int destBlend;

	assert( parse );
	assert( token );

	if ( s_compile.material.blendFuncRgbGiven )
		Parse_Error( parse, "'blendFuncRgb' specified more than once" );
	s_compile.material.blendFuncRgbGiven = true;

	Material_ParseBlendFunc( parse, &blendOp, token, &srcBlend, &destBlend );
	s_compile.material.stateBits[0] |= srcBlend | ( ( destBlend | ( blendOp << 4 ) ) << 4 );
	return 0;
}

/*
=============
Material_ParseColorWrite
=============
*/
#line 296
static int Material_ParseColorWrite( Parse *parse, Token *token )
{
	static const EnumName s_maskNames[] =
	{
		{ "Disable", 0 },
		{ "Enable", 1 },
	};
#line 298
	TokenBuffer<256> redName;
	TokenBuffer<256> greenName;
	TokenBuffer<256> blueName;
	TokenBuffer<256> alphaName;
	int mask[4];

	assert( parse );
	assert( token );

	if ( s_compile.material.colorWriteGiven )
		Parse_Error( parse, "'colorWrite' specified more than once" );
	s_compile.material.colorWriteGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, &redName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
	Parse_ExpectTokenType( parse, &greenName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
	Parse_ExpectTokenType( parse, &blueName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
	Parse_ExpectTokenType( parse, &alphaName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	mask[0] = StringToEnum( redName.text, s_maskNames, ARRAY_COUNT( s_maskNames ), "mode '%s' should be 'Enable' or 'Disable'" );
	mask[1] = StringToEnum( greenName.text, s_maskNames, ARRAY_COUNT( s_maskNames ), "mode '%s' should be 'Enable' or 'Disable'" );
	mask[2] = StringToEnum( blueName.text, s_maskNames, ARRAY_COUNT( s_maskNames ), "mode '%s' should be 'Enable' or 'Disable'" );
	mask[3] = StringToEnum( alphaName.text, s_maskNames, ARRAY_COUNT( s_maskNames ), "mode '%s' should be 'Enable' or 'Disable'" );
	if ( mask[0] != mask[1] || mask[0] != mask[2] )
		Parse_Error( parse, "red, green, and blue masks must be the same" );
	if ( mask[0] )
		s_compile.material.stateBits[0] |= 0x8000000;
	if ( mask[3] )
		s_compile.material.stateBits[0] |= 0x10000000;
	return 0;
}

/*
=============
Material_ParseLiteral
=============
*/
#line 338
static void Material_ParseLiteral( Parser *parse, float *literal )
{
	TokenBuffer<256> token;
	int type;
	int channelsSpecified;

	assert( parse );
	assert( literal );

	parse->m_info.evaluate = true;
	type = Parse_GetToken( &parse->m_info, &token, true );
	parse->m_info.evaluate = false;

	if ( type == TOKEN_NAME )
	{
		// a vector constructor: missing channels are 0 (alpha 1)
		literal[0] = 0.0f;
		literal[1] = 0.0f;
		literal[2] = 0.0f;
		channelsSpecified = 0;
		literal[3] = 1.0f;

		if ( !strcmp( token.text, "float1" ) )
			channelsSpecified = 1;
		else if ( !strcmp( token.text, "float2" ) )
			channelsSpecified = 2;
		else if ( !strcmp( token.text, "float3" ) )
			channelsSpecified = 3;
		else if ( !strcmp( token.text, "float4" ) )
			channelsSpecified = 4;
		else
		{
			parse->ErrorExpected( "'float1', 'float2', 'float3', 'float4', or a number", token.text );
			sanityCheck( channelsSpecified );
		}
		Parse_ReadVector( &parse->m_info, literal, channelsSpecified );
		return;
	}

	if ( type == TOKEN_FLOAT )
		literal[0] = token.floatValue;
	else if ( type == TOKEN_INTEGER )
		literal[0] = token.intValue;
	else
		Parse_ErrorExpected( &parse->m_info, "'float1', 'float2', 'float3', 'float4', or a number", token.text );
	literal[1] = literal[0];
	literal[2] = literal[0];
	literal[3] = literal[0];
}

/*
=============
Material_AddLiteral
=============
*/
#line 392
static int Material_AddLiteral( Parse *parse, const char *name )
{
	TokenBuffer<256> token;
	int literalIndex;

	for ( literalIndex = 0; literalIndex < s_compile.material.literalCount; literalIndex++ )
	{
		if ( !stricmp( name, s_compile.material.literals[literalIndex].name ) )
			Parse_Error( parse, va( "Constant '%s' already specified", s_compile.material.literals[literalIndex].name ) );
	}
	if ( s_compile.material.literalCount == MAX_MATERIAL_LITERALS )
		Parse_Error( parse, va( "Cannot have more than %i constants in a material", MAX_MATERIAL_LITERALS ) );

	Parse_ExpectTokenType( parse, &token, TOKEN_ASSIGN );
	sanityCheck( literalIndex == s_compile.material.literalCount );
	s_compile.material.literals[literalIndex].name = strdup( name );
	Material_ParseLiteral( (Parser *)parse, s_compile.material.literals[literalIndex].value );
	s_compile.material.literalCount++;
	Parse_ExpectTokenType( parse, &token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseConstantTable
=============
*/
static int Material_ParseConstantTable( Parse *parse, Token *token )
{
	Parse_ExpectTokenType( parse, token, TOKEN_LBRACE );
	for ( ;; )
	{
		( (Parser *)parse )->GetToken( token );
		if ( token->type == TOKEN_RBRACE )
			break;
		if ( token->type != TOKEN_STRING )
			Parse_ErrorExpected( parse, "a string or '}'", token->text );
		Material_AddLiteral( parse, token->text );
	}
	return 0;
}

/*
=============
Material_ParseCullFace
=============
*/
#line 438
static int Material_ParseCullFace( Parse *parse, Token *token )
{
	static const EnumName s_cullFaceNames[] =
	{
		{ "None", 0x4000 },
		{ "Back", 0x8000 },
		{ "Front", 0xC000 },
	};
#line 440
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile.material.cullFaceGiven )
		Parse_Error( parse, "'cullFace' specified more than once" );
	s_compile.material.cullFaceGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, &name, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	s_compile.material.stateBits[0] |= StringToEnum( name.text, s_cullFaceNames, ARRAY_COUNT( s_cullFaceNames ), "unknown cull face '%s'" );
	return 0;
}

/*
=============
Material_ParseDepthFunc
=============
*/
#line 468
static int Material_ParseDepthFunc( Parse *parse, Token *token )
{
	static const EnumName s_depthTestNames[] =
	{
		{ "Disable", 2 },
		{ "LessEqual", 4 },
		{ "Equal", 8 },
		{ "Always", 12 },
	};
#line 470
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile.material.depthFuncGiven )
		Parse_Error( parse, "'depthFunc' specified more than once" );
	s_compile.material.depthFuncGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, &name, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	s_compile.material.stateBits[1] |= StringToEnum( name.text, s_depthTestNames, ARRAY_COUNT( s_depthTestNames ), "unknown depthFunc '%s'" );
	return 0;
}

/*
=============
Material_ParseDepthWrite
=============
*/
#line 496
static int Material_ParseDepthWrite( Parse *parse, Token *token )
{
	static const EnumName s_depthWriteNames[] =
	{
		{ "Disable", 0 },
		{ "Enable", 1 },
	};
#line 498
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile.material.depthWriteGiven )
		Parse_Error( parse, "'depthWrite' specified more than once" );
	s_compile.material.depthWriteGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, &name, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	s_compile.material.stateBits[1] |= StringToEnum( name.text, s_depthWriteNames, ARRAY_COUNT( s_depthWriteNames ), "unknown depthWrite '%s'" );
	return 0;
}

/*
=============
Material_ParseFog
=============
*/
#line 524
static int Material_ParseFog( Parse *parse, Token *token )
{
	static const EnumName s_fogNames[] =
	{
		{ "Disable", 0 },
		{ "Enable", 0x20000000 },
	};
#line 526
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile.material.fogGiven )
		Parse_Error( parse, "'fog' specified more than once" );
	s_compile.material.fogGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, &name, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	s_compile.material.stateBits[0] |= StringToEnum( name.text, s_fogNames, ARRAY_COUNT( s_fogNames ), "unknown fog '%s'" );
	return 0;
}

/*
=============
Material_ParseRefBlend
=============
*/
static int Material_ParseRefBlend( Parse *parse, Token *token )
{
	static const EnumName s_refBlendNames[] =
	{
		{ "Opaque", 0x10 },
		{ "Blend", 0x20 },
		{ "GT0", 0x30 },
		{ "GE128", 0x40 },
		{ "LT128", 0x50 },
		{ "Add", 0x60 },
	};
#line 546
	TokenBuffer<256> name;

	if ( s_compile.material.stateFlags & 0x70 )
		Parse_FatalError( parse, "material 'refBlend' already given" );
	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ReadString( parse, &name );
	s_compile.material.stateFlags |= StringToEnum( name.text, s_refBlendNames, ARRAY_COUNT( s_refBlendNames ), "unknown refBlend '%s'" );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseRefImageForType
=============
*/
#line 627
static int Material_ParseRefImageForType( Parse *parse, Token *token, int mapType )
{
	TokenBuffer<0x10000> name;
	char *space;
	GfxImage *image;

	if ( s_compile.material.width || s_compile.material.height )
		Parse_FatalError( parse, "material size already given" );
	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ReadString( parse, &name );
	space = strchr( name.text, ' ' );
	if ( space )
		*space = 0;
	image = Material_LoadImage( name.text, mapType, true );
	assert( image );
	assert( image->width > 0 );
	assert( image->height > 0 );
	s_compile.material.refImage = image;
	s_compile.material.width = image->width;
	s_compile.material.height = image->height;
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseRefCubeImage
=============
*/
static int Material_ParseRefCubeImage( Parse *parse, Token *token )
{
	return Material_ParseRefImageForType( parse, token, MAPTYPE_CUBE );
}

/*
=============
Material_ParseRefImage
=============
*/
static int Material_ParseRefImage( Parse *parse, Token *token )
{
	return Material_ParseRefImageForType( parse, token, MAPTYPE_2D );
}

/*
=============
Material_ParseStencil
=============
*/
#line 706
static int Material_ParseStencil( Parse *parse, Token *token )
{
	static const EnumName s_stencilNames[] =
	{
		{ "Disable", 0 },
		{ "OneSided", GFXS1_STENCIL_FRONT_ENABLE },
		{ "TwoSided", GFXS1_STENCIL_FRONT_ENABLE | GFXS1_STENCIL_BACK_ENABLE },
	};
#line 708
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile.material.stencilGiven )
		Parse_Error( parse, "'stencil' specified more than once" );
	s_compile.material.stencilGiven = true;

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, &name, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	s_compile.material.stateBits[1] |= StringToEnum( name.text, s_stencilNames, ARRAY_COUNT( s_stencilNames ), "unknown stencil mode '%s'" );
	return 0;
}

/*
=============
Material_ParseImage
=============
*/
static GfxImage *Material_ParseImage( CompileTextureDef *texdef, Parse *parse, int mapType )
{
	TokenBuffer<256> token;
	TokenBuffer<256> tileName;
	TokenBuffer<256> filterName;
	TokenBuffer<0x10000> imageName;
	int noPicmip;
	GfxImage *image;

	Parse_ExpectTokenType( parse, &token, TOKEN_LPAREN );
	Parse_ReadString( parse, &tileName );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_ReadString( parse, &filterName );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_ReadString( parse, &imageName );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalInteger( parse, &noPicmip );
	Parse_ExpectTokenType( parse, &token, TOKEN_RPAREN );

	memset( texdef, 0, sizeof( *texdef ) );
	texdef->samplerState = Image_SamplerStateFromStrings( tileName.text, filterName.text );
	image = Material_LoadImage( imageName.text, mapType, noPicmip != 0 );
	texdef->image = image;
	if ( ( ( image->width - 1 ) & image->width ) || ( ( image->height - 1 ) & image->height ) || ( ( image->depth - 1 ) & image->depth ) )
	{
		if ( ~texdef->samplerState & 0x70 )
			throw va( "non-power-of-2 image '%s' must use 'no tile'", image );
		if ( !( texdef->samplerState & 0xF ) )
			texdef->samplerState = 2;
		else if ( texdef->samplerState & 0xC )
			throw va( "non-power-of-2 image '%s' must not use a filtering method that requires mipmaps", image );
		if ( image->iwiFormat == IMG_FORMAT_DXT1 || image->iwiFormat == IMG_FORMAT_DXT3 || image->iwiFormat == IMG_FORMAT_DXT5 )
			throw va( "non-power-of-2 image '%s' cannot use a compressed texture format", image );
	}
	return image;
}

/*
=============
Material_ParseWaterMap
=============
*/
static void Material_ParseWaterMap( CompileTextureDef *texdef, Parse *parse )
{
	TokenBuffer<256> token;
	int M;
	float Lx;
	float Lz;
	float windvel;
	float amplitude;
	float winddir[2];

	Parse_ExpectTokenType( parse, &token, TOKEN_LPAREN );
	Parse_EvalInteger( parse, &M );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &Lx );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &Lz );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &windvel );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &amplitude );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &winddir[0] );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &winddir[1] );
	Parse_ExpectTokenType( parse, &token, TOKEN_RPAREN );

	if ( M > 128 )
		Parse_Error( parse, "Water Map Texture Width cannot be any greater than 128 pixels\n" );
	if ( M & ( M - 1 ) )
		Parse_Error( parse, "Water Map Texture Width must be a power of two\n" );
	Vec2Normalize( winddir );

	memset( texdef, 0, sizeof( *texdef ) );
	texdef->samplerState = Image_SamplerStateFromStrings( "tile both", "bilinear" );
	texdef->format = IMG_FORMAT_BITMAP_RGBA;
	texdef->water.M = M;
	texdef->water.Lx = Lx;
	texdef->water.Lz = Lz;
	texdef->water.windvel = windvel;
	texdef->water.amplitude = amplitude;
	texdef->water.winddir[0] = winddir[0];
	texdef->water.winddir[1] = winddir[1];
}

/*
=============
Material_ParseMapType
=============
*/
static bool Material_ParseMapType( Token *token, Parse *parse, CompileTextureDef *texdef )
{
	if ( !strcmp( token->text, "map" ) )
	{
		Material_ParseImage( texdef, parse, MAPTYPE_2D );
		return true;
	}
	if ( !strcmp( token->text, "cubemap" ) )
	{
		Material_ParseImage( texdef, parse, MAPTYPE_CUBE );
		return true;
	}
	if ( !strcmp( token->text, "volmap" ) )
	{
		Material_ParseImage( texdef, parse, MAPTYPE_3D );
		return true;
	}
	if ( !strcmp( token->text, "watermap" ) )
	{
		Material_ParseWaterMap( texdef, parse );
		return true;
	}
	return false;
}

/*
=============
Material_ParseRemapNumber
=============
*/
static float Material_ParseRemapNumber( Parse *parse )
{
	TokenBuffer<256> token;
	float number;

	Parse_GetToken( parse, &token, true );
	if ( token.type == TOKEN_INTEGER )
		return token.intValue;
	if ( token.type == TOKEN_FLOAT )
		return token.floatValue;
	if ( token.type == TOKEN_LPAREN )
	{
		Parse_EvalNumber( parse, &number );
		Parse_ExpectTokenType( parse, &token, TOKEN_RPAREN );
		return number;
	}
	Parse_ErrorExpected( parse, "a number or number expression inside ()", token.text );
	return 0.0f;
}

/*
=============
Material_ParseImageChannel
=============
*/
#line 1043
static short Material_ParseImageChannel( Parser *parser, CompileTextureDef *texdef, unsigned char *remap )
{
	TokenBuffer<256> token;
	short chanIndex;
	float scale;
	float bias;

	assert( texdef );

	Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_NAME );
	if ( !Material_ParseMapType( &token, &parser->m_info, texdef ) )
		Parse_ErrorExpected( &parser->m_info, "'map', etc.", token.text );

	Parse_GetToken( &parser->m_info, &token, true );
	chanIndex = -1;
	if ( token.type == TOKEN_DOT )
	{
		Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_NAME );
		if ( !stricmp( token.text, "r" ) )
			chanIndex = 2;
		else if ( !stricmp( token.text, "g" ) )
			chanIndex = 1;
		else if ( !stricmp( token.text, "b" ) )
			chanIndex = 0;
		else if ( !stricmp( token.text, "a" ) )
			chanIndex = 3;
		else
			parser->ErrorExpected( "one of 'r', 'g', 'b' or 'a'", token.text );
		Parse_GetToken( &parser->m_info, &token, true );
	}

	scale = 1.0f;
	if ( token.type == TOKEN_MULTIPLY )
	{
		scale = Material_ParseRemapNumber( &parser->m_info );
		Parse_GetToken( &parser->m_info, &token, true );
	}
	bias = 0.0f;
	if ( token.type == TOKEN_PLUS || token.type == TOKEN_ADD )
	{
		bias = Material_ParseRemapNumber( &parser->m_info );
		Parse_GetToken( &parser->m_info, &token, true );
	}
	Material_BuildRemap( remap, scale, bias );
	Parse_UngetToken( &parser->m_info );
	return chanIndex;
}

/*
=============
Material_ParseComposite
=============
*/
#line 1098
static GfxImage *Material_ParseComposite( Parser *parser, CompileTextureDef *texdef )
{
	TokenBuffer<256> token;
	ImageComposite composite;
	CompileTextureDef channelDefs[MAX_COMPOSITE_CHANNELS];
	ImageChannel *channel;
	unsigned char samplerState;
	int channelIndex;
	int type;
	GfxImage *firstImage;

	assert( texdef );

	composite.channelCount = 0;
	channel = &composite.channels[composite.channelCount];
	channel->chanIndex = Material_ParseImageChannel( parser, &channelDefs[composite.channelCount], channel->remap );
	composite.channelCount++;

	for ( type = Parse_GetToken( &parser->m_info, &token, true ); type != TOKEN_RPAREN; type = Parse_GetToken( &parser->m_info, &token, true ) )
	{
		if ( type != TOKEN_COMMA )
			Parse_ErrorExpected( &parser->m_info, "',' or ')'", token.text );
		if ( composite.channelCount >= ARRAY_COUNT( composite.channels ) )
			Parse_Error( &parser->m_info, va( "more than %i channels in composite image", ARRAY_COUNT( composite.channels ) ) );
		channel = &composite.channels[composite.channelCount];
		channel->chanIndex = Material_ParseImageChannel( parser, &channelDefs[composite.channelCount], channel->remap );
		composite.channelCount++;
	}

	assert( composite.channelCount >= 1 && composite.channelCount <= MAX_COMPOSITE_CHANNELS );

	samplerState = channelDefs[0].samplerState;
	for ( channelIndex = 0; channelIndex < composite.channelCount; channelIndex++ )
	{
		if ( channelDefs[channelIndex].samplerState != samplerState )
		{
			firstImage = Material_GetTextureImage( &channelDefs[0] );
			throw va( "composite images %s and %s don't have the same sampler state", firstImage, Material_GetTextureImage( &channelDefs[channelIndex] ) );
		}
	}
	texdef->samplerState = samplerState;
	for ( channelIndex = 0; channelIndex < composite.channelCount; channelIndex++ )
		composite.channels[channelIndex].image = Material_GetTextureImage( &channelDefs[channelIndex] );
	texdef->image = Image_CreateComposite( s_compile.cv, &composite );
	return texdef->image;
}

/*
=============
Material_ParseTextureDef
=============
*/
static void Material_ParseTextureDef( Parser *parser, CompileTextureDef *texdef )
{
	static const EnumName s_semanticNames[] =
	{
		{ "2d", TS_2D },
		{ "function", TS_FUNCTION },
		{ "colorMap", TS_COLOR_MAP },
		{ "normalMap", TS_NORMAL_MAP },
		{ "specularMap", TS_SPECULAR_MAP },
		{ "waterMap", TS_WATER_MAP },
	};
#line 1147
	TokenBuffer<256> token;

	Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_NAME );
	if ( !strcmp( token.text, "composite" ) )
	{
		Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_LPAREN );
		Material_ParseComposite( parser, texdef );
	}
	else if ( !Material_ParseMapType( &token, &parser->m_info, texdef ) )
	{
		Parse_ErrorExpected( &parser->m_info, "'composite', 'map', 'cubemap', 'volmap' or 'watermap'", token.text );
	}
	Parse_ReadString( &parser->m_info, &token );
	texdef->format = Image_FormatFromString( token.text );
	Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_COLON );
	Parse_ReadString( &parser->m_info, &token );
	texdef->semantic = StringToEnum( token.text, s_semanticNames, ARRAY_COUNT( s_semanticNames ), "unknown texture semantic '%s'" );
}

/*
=============
Material_AddTexture
=============
*/
#line 1178
static int Material_AddTexture( Parser *parser, const char *name )
{
	TokenBuffer<256> token;
	int textureIndex;
	CompileTextureDef *texdef;

	for ( textureIndex = 0; textureIndex < s_compile.material.textureCount; textureIndex++ )
	{
		if ( !stricmp( name, s_compile.material.textures[textureIndex].name ) )
			Parse_Error( &parser->m_info, va( "Constant '%s' already specified", s_compile.material.textures[textureIndex].name ) );
	}
	if ( s_compile.material.textureCount == MAX_MATERIAL_TEXTURES )
		Parse_Error( &parser->m_info, va( "Cannot have more than %i constants in a material", MAX_MATERIAL_TEXTURES ) );

	Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_ASSIGN );
	sanityCheck( textureIndex == s_compile.material.textureCount );
	Material_ParseTextureDef( parser, &s_compile.material.textures[textureIndex] );
	s_compile.material.textures[textureIndex].name = strdup( name );
	s_compile.material.textureCount++;
	Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseTextureTable
=============
*/
static int Material_ParseTextureTable( Parse *parse, Token *token )
{
	Parse_ExpectTokenType( parse, token, TOKEN_LBRACE );
	for ( ;; )
	{
		( (Parser *)parse )->GetToken( token );
		if ( token->type == TOKEN_RBRACE )
			break;
		if ( token->type != TOKEN_STRING )
			Parse_ErrorExpected( parse, "a string or '}'", token->text );
		Material_AddTexture( (Parser *)parse, token->text );
	}
	return 0;
}

static const ParseKeyword s_keywords[] =
{
	{ "allocLightmap", Material_ParseAllocLightmap },
	{ "alphaTest", Material_ParseAlphaTest },
	{ "blendFunc", Material_ParseBlendFuncRgb },
	{ "clamp", Material_ParseClamp },
	{ "colorWrite", Material_ParseColorWrite },
	{ "constantTable", Material_ParseConstantTable },
	{ "cull", Material_ParseCullFace },
	{ "depthTest", Material_ParseDepthFunc },
	{ "depthWrite", Material_ParseDepthWrite },
	{ "fog", Material_ParseFog },
	{ "polygonOffset", Material_ParsePolygonOffset },
	{ "refBlend", Material_ParseRefBlend },
	{ "refCubeImage", Material_ParseRefCubeImage },
	{ "refImage", Material_ParseRefImage },
	{ "separateAlphaBlendFunc", Material_ParseSeparateAlphaBlendFunc },
	{ "sort", Material_ParseSort },
	{ "stencil", Material_ParseStencil },
	{ "stencilFunc", Material_ParseStencilFunc },
	{ "stencilOp", Material_ParseStencilOp },
	{ "sunPartitionClippable", Material_ParseSunPartitionClippable },
	{ "techniqueSet", Material_ParseTechniqueSet },
	{ "tessSize", Material_ParseTessSize },
	{ "textureAtlas", Material_ParseTextureAtlas },
	{ "textureTable", Material_ParseTextureTable },
};

/*
=============
Material_ParseKeyword
=============
*/
static bool Material_ParseKeyword( Parse *parse )
{
	TokenBuffer<256> token;

	if ( parse->text && *parse->text )
	{
		if ( Parse_GetToken( parse, &token, true ) == TOKEN_NAME && !Parse_DispatchKeyword( parse, &token, s_keywords, ARRAY_COUNT( s_keywords ) ) )
			return true;
		Parse_UngetToken( parse );
	}
	return false;
}

/*
=============
Material_Compile
=============
*/
#line 1698
void Material_Compile( FILE *fp, const char *text, ConvertValue *cv )
{
	Parser parser;
	char *materialName;

	assert( text );
	materialName = NULL;
	try
	{
		s_compile.cv = cv;
		s_compile.targetPlatform = GetTargetPlatform();
		memset( &s_compile.material, 0, sizeof( s_compile.material ) );
		Material_SetInfoParms( &s_compile.material, cv );
		Material_SetUsage( &s_compile.material, cv );
		parser.m_info.start = text;
		parser.m_info.nesting = 0;
		parser.Rewind();
		parser.SetName( NULL );
		parser.m_info.rawWords = false;
		parser.m_info.allowComments = false;
		parser.m_info.evaluate = false;
		parser.m_info.allowFunctions = true;
		parser.m_info.allowConstants = true;
		parser.m_info.allowEscapes = false;
		parser.m_info.useExceptions = 1;
		while ( Material_ParseKeyword( &parser.m_info ) )
			;
		Material_CheckKeys( &parser.m_info );
		materialName = strdup( Image_GetNameWithoutDirPrefix( cv ) );
		Material_Write( fp, materialName );
		free( materialName );
	}
	catch ( ... )
	{
		free( materialName );
		throw;
	}
}
