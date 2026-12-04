/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// shader.cpp - shader.dll (February 2005): compiles an HLSL shader with the static D3DX9 shader compiler.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <d3dx9.h>

#include "convert_value.h"
#include "utils.h"

struct ShaderGlobals {
	ConvertValue *cv;
	int unused;
	char currentDir[MAX_PATH];
	const char *source;
	const char *outputFilename;
	const char *target;
	const char *entryPoint;
	const char *defineTable;
	const char *flags;
	const char *targetDir;
};

static ShaderGlobals s_shader;

static const KeyValue s_keyValues[] =
{
	{ "source", &s_shader.source },
	{ "outputFilename", &s_shader.outputFilename },
	{ "target", &s_shader.target },
	{ "entryPoint", &s_shader.entryPoint },
	{ "defineTable", &s_shader.defineTable },
	{ "flags", &s_shader.flags },
	{ NULL, NULL }
};

class ShaderInclude : public ID3DXInclude
{
public:
	STDMETHOD(Open)( D3DXINCLUDE_TYPE includeType, LPCSTR fileName, LPCVOID parentData, LPCVOID *data, UINT *bytes );
	STDMETHOD(Close)( LPCVOID data );
};

/*
=============
ShaderInclude::Open
=============
*/
HRESULT ShaderInclude::Open( D3DXINCLUDE_TYPE includeType, LPCSTR fileName, LPCVOID parentData, LPCVOID *data, UINT *bytes )
{
	const char *filename;

	filename = va( "%s/shaders/%s", s_shader.currentDir, fileName );
	*bytes = LoadFile( filename, (char **)data );
	s_shader.cv->AddSourceFile( filename );
	return S_OK;
}

/*
=============
ShaderInclude::Close
=============
*/
HRESULT ShaderInclude::Close( LPCVOID data )
{
	delete[] (char *)data;
	return S_OK;
}

/*
=============
DllMain
=============
*/
BOOL APIENTRY DllMain( HANDLE module, DWORD reason, LPVOID reserved )
{
	return TRUE;
}

/*
=============
D3DErrorString
=============
*/
const char * WINAPI D3DErrorString( HRESULT hr )
{
	switch ( hr )
	{
	case E_OUTOFMEMORY:
		return "Direct3D could not allocate sufficient memory to complete the call.";
	case E_FAIL:
		return "Generic failure.";
	case D3DERR_INVALIDCALL:
		return "The method call is invalid. For example, a method's parameter may have an invalid value.";
	case D3DXERR_INVALIDDATA:
		return "The data is invalid.";
	default:
		return va( "Unknown (%08x)" );
	}
}

/*
=============
ParseDefines
=============
*/
static char *ParseDefines( std::vector<D3DXMACRO> *defines )
{
	char *defineBuffer;
	D3DXMACRO macro;

	defineBuffer = strdup( s_shader.defineTable );
	macro.Name = Com_Tokenize( defineBuffer, '=' );
	while ( macro.Name )
	{
		macro.Definition = Com_Tokenize( NULL, '|' );
		if ( !macro.Definition )
		{
			free( defineBuffer );
			throw va( "%s compilation failed - malformed defineTable\n", s_shader.outputFilename );
		}
		defines->push_back( macro );
		macro.Name = Com_Tokenize( NULL, '=' );
	}
	macro.Definition = NULL;
	defines->push_back( macro );
	return defineBuffer;
}

/*
=============
CompileShader
=============
*/
static void CompileShader()
{
	std::vector<D3DXMACRO> defines;
	ShaderInclude include;
	DWORD flags;
	char *defineBuffer;
	char sourcePath[MAX_PATH];
	char outputPath[MAX_PATH];
	char *source;
	int sourceSize;
	HRESULT hr;
	LPD3DXBUFFER shader;
	LPD3DXBUFFER errors;
	LPD3DXCONSTANTTABLE constants;
	const void *data;
	DWORD size;
	FILE *fp;

	if ( sscanf( s_shader.flags, "%x", &flags ) != 1 )
		throw va( "%s compilation failed - malformed flags string \"%s\"\n", s_shader.flags );

	defineBuffer = ParseDefines( &defines );
	sprintf( sourcePath, "%s/%s", s_shader.currentDir, s_shader.source );
	sprintf( outputPath, "%s%s", s_shader.targetDir, s_shader.outputFilename );
	s_shader.cv->AddSourceFile( sourcePath );
	sourceSize = LoadFile( sourcePath, &source );
	hr = D3DXCompileShader( source, sourceSize, &defines.front(), &include, s_shader.entryPoint, s_shader.target, flags, &shader, &errors, &constants );
	delete[] source;
	free( defineBuffer );
	if ( errors )
		printf( "compiler message(s) for %s:\n%s\n", outputPath, errors->GetBufferPointer() );
	if ( FAILED( hr ) )
		throw va( "%s compilation failed - %s\n", outputPath, D3DErrorString( hr ) );
	if ( !shader )
		throw va( "%s compilation failed - NULL shader\n", outputPath );
	if ( !constants )
		throw va( "%s compilation failed - NULL constants\n", outputPath );

	data = shader->GetBufferPointer();
	size = shader->GetBufferSize();
	fp = fopen( outputPath, "wb" );
	if ( !fp )
	{
		shader->Release();
		constants->Release();
		throw va( "Cannot open '%s'\n", outputPath );
	}
	s_shader.cv->AddTargetFile( outputPath );
	fwrite( data, size, 1, fp );
	fclose( fp );
	shader->Release();
	constants->Release();
}

/*
=============
Convert
=============
*/
extern "C" __declspec(dllexport) int Convert( ConvertValue *cv )
{
	memset( &s_shader, 0, sizeof( s_shader ) );
	s_shader.cv = cv;
	s_shader.targetDir = cv->GetTargetDirectory( 0 );
	GetCurrentDirectory( MAX_PATH, s_shader.currentDir );
	try
	{
		GetValues( s_shader.cv, s_keyValues );
		CompileShader();
		fflush( stdout );
	}
	catch ( char *message )
	{
		printf( "\n************ ERROR ************\n" );
		printf( "%s\n", message );
		fflush( stdout );
		return 1;
	}
	return 0;
}
