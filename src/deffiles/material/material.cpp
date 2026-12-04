/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// material.cpp - the material converter: expands the gdt labels of a material template (deffiles/materials/*.template),
// runs the template preprocessor (#if / #ifdef / #ifndef / #elif / #else / #endif / #error / #include / #define / #undef /
// #loop / #endloop) and hands the result to the material compiler (compile.cpp).  Also owns the material usage and locale
// tables (deffiles/materials/usage.txt and locale.txt).

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "../shared/assertive.h"
#include "utils.h"
#include "convert_value.h"
#include "../converters/material/image.h"
#include "parse.h"
#include "parse_inline.h"
#include "eval.h"

void Material_Compile( FILE *fp, const char *text, ConvertValue *cv );

#define MAX_PREPROC_IF_NESTING		256
#define MAX_PREPROC_LOOPS			4
#define MAX_LOOP_SET_ENTRIES		64
#define MAX_MATERIAL_USAGES			256
#define MAX_MATERIAL_LOCALES		32
#define MAX_MATERIAL_TEXT			0x40000
#define MAX_DEFINE_TEXT				0x10000

enum
{
	PREPROC_IF_NONE,
	PREPROC_IF_IF,
	PREPROC_IF_ELSE
};

enum
{
	PREPROC_ACTIVE,
	PREPROC_SKIP,
	PREPROC_SKIP_DONE,
	PREPROC_SKIP_PARENT
};

// where a #loop body starts, restored for every iteration
struct ParsePosition
{
	const char *text;
	ParseUnget unget;
	bool atLineStart;
};

struct PreprocLoop
{
	char label[256];
	int nesting;
	ParsePosition position;
	char *set[MAX_LOOP_SET_ENTRIES];
	int setCount;
	int setIndex;
	float start;
	float end;
	float step;
	float value;
};

struct MaterialTemplateFile
{
	char *name;
	int size;
	char *text;
	MaterialTemplateFile *next;
};

struct MaterialGlob
{
	char errorText[4096];
	int ifLevel;
	int ifState[MAX_PREPROC_IF_NESTING];
	int skip[MAX_PREPROC_IF_NESTING];
	int preprocLoopLevel;
	PreprocLoop loop[MAX_PREPROC_LOOPS];
	const char *sourceName;
	int sourceLine;
	char deffilesPath[MAX_PATH];
	char usagePath[MAX_PATH];
	char localePath[MAX_PATH];
	int usageCount;
	char *usageNames[MAX_MATERIAL_USAGES];
	int localeCount;
	char *localeNames[MAX_MATERIAL_LOCALES];
	MaterialTemplateFile *templateFiles;
};

typedef char MaterialOutputPath[1024];
static MaterialGlob glob;

extern "C" const char *s_targetPlatformNames[4];

/*
=============
Material_Error
=============
*/
static void Material_Error( Parse *parse, const char *format, ... )
{
	va_list argptr;

	va_start( argptr, format );
	vsprintf( glob.errorText, format, argptr );
	va_end( argptr );

	if ( parse )
	{
		Parse_FatalError( parse, glob.errorText );
		throw "";
	}
	throw glob.errorText;
}

/*
=============
Material_LoadStringList
=============
*/
static int Material_LoadStringList( const char *filename, char **strings, int count, int maxCount, const char *prefix, char spaceChar )
{
	FILE *fp;
	char line[1024];
	char *text;
	int len;
	char string[1024];
	int charIndex;

	fp = fopen( filename, "rb" );
	if ( !fp )
		throw va( "missing file '%s'\n", filename );

	line[sizeof( line ) - 1] = 0;
	while ( fgets( line, sizeof( line ), fp ) )
	{
		if ( line[sizeof( line ) - 1] )
		{
			fclose( fp );
			throw va( "line longer than %i characters in '%s'\n", sizeof( text ), filename );
		}

		for ( text = line; isspace( *text ); text++ )
			;
		if ( !strncmp( text, "//", 2 ) )
			continue;

		len = strlen( text );
		while ( len && isspace( text[len - 1] ) )
			len--;
		if ( !len )
			continue;
		text[len] = 0;

		if ( !strcmp( text, "<separator>" ) )
			continue;

		if ( count == maxCount )
		{
			fclose( fp );
			throw va( "%i string limit exceeded in '%s'\n", maxCount, filename );
		}

		sprintf( string, "%s%s", prefix, text );
		if ( spaceChar != ' ' )
		{
			for ( charIndex = 0; string[charIndex]; charIndex++ )
			{
				if ( string[charIndex] == ' ' )
					string[charIndex] = spaceChar;
			}
		}
		strings[count++] = strdup( string );
	}

	fclose( fp );
	return count;
}

/*
=============
Material_Init
=============
*/
static bool Material_Init()
{
	char *slash;

	try
	{
		GetCurrentDirectoryA( sizeof( glob.deffilesPath ), glob.deffilesPath );
		slash = strrchr( glob.deffilesPath, '\\' );
		if ( slash )
			strcpy( slash, "\\deffiles" );
		else
			strcat( glob.deffilesPath, "\\deffiles" );

		sprintf( glob.usagePath, "%s/materials/usage.txt", glob.deffilesPath );
		sprintf( glob.localePath, "%s/materials/locale.txt", glob.deffilesPath );

		glob.usageCount = Material_LoadStringList( glob.usagePath, glob.usageNames, 1, MAX_MATERIAL_USAGES, "", ' ' );
		glob.localeCount = Material_LoadStringList( glob.localePath, glob.localeNames, 0, MAX_MATERIAL_LOCALES, "locale_", '_' );
		return true;
	}
	catch ( const char *message )
	{
		printf( "\n\n%s", message );
	}
	return false;
}

/*
=============
Material_LoadTemplateFile
=============
*/
static MaterialTemplateFile *Material_LoadTemplateFile( const char *templateName, ConvertValue *import, Parse *parse, bool addSourceFile )
{
	const char *filename;
	MaterialTemplateFile *file;
	FILE *fp;

	filename = va( "%s/materials/%s", glob.deffilesPath, templateName );
	for ( file = glob.templateFiles; file; file = file->next )
	{
		if ( !stricmp( filename, file->name ) )
		{
			if ( addSourceFile )
				import->AddSourceFile( file->name );
			return file;
		}
	}

	file = new MaterialTemplateFile;
	if ( !file )
		throw "Out of memory";
	file->name = strdup( filename );

	fp = fopen( filename, "rb" );
	if ( !fp )
		Material_Error( parse, "couldn't open '%s'", filename );
	fseek( fp, 0, SEEK_END );
	file->size = ftell( fp );
	file->text = new char[file->size + 1];
	if ( !file->text )
		throw va( "Out of memory for cached template; can't allocate %i bytes", file->size + 1 );
	fseek( fp, 0, SEEK_SET );
	fread( file->text, 1, file->size, fp );
	fclose( fp );
	file->text[file->size] = 0;

	if ( addSourceFile )
		import->AddSourceFile( file->name );

	file->next = glob.templateFiles;
	glob.templateFiles = file;
	return file;
}

/*
=============
Material_FreeTemplateFiles
=============
*/
static void Material_FreeTemplateFiles()
{
	MaterialTemplateFile *file;

	while ( glob.templateFiles )
	{
		file = glob.templateFiles;
		glob.templateFiles = file->next;
		free( file->name );
		delete[] file->text;
	}
}

/*
=============
DllMain
=============
*/
BOOL WINAPI DllMain( HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved )
{
	switch ( fdwReason )
	{
	case DLL_PROCESS_ATTACH:
		if ( !Material_Init() )
			return FALSE;
		break;
	case DLL_PROCESS_DETACH:
		Material_FreeTemplateFiles();
		break;
	}
	return TRUE;
}

/*
=============
Material_AppendChar
=============
*/
#line 288
static void Material_AppendChar( char c, char *destText, int *destIndex, int destTextLimit )
{
	assert( destIndex );
	assert( *destIndex >= 0 && *destIndex <= destTextLimit );

	if ( *destIndex == destTextLimit )
		Material_Error( NULL, "buffer overflow: more than %i bytes used", destTextLimit );
	destText[( *destIndex )++] = c;
}

// '@label@': the gdt value as it is, without the trailing '*' of a default value

/*
=============
Material_AppendLabelValue
=============
*/
static void Material_AppendLabelValue( const char *value, char *destText, int destTextLimit, int *destIndex )
{
	for ( ; *value; value++ )
	{
		if ( *value != '*' || value[1] )
			Material_AppendChar( *value, destText, destIndex, destTextLimit );
	}
}

// '$label$': the gdt value on one line; it must not contain spaces

/*
=============
Material_AppendLabelValueOneLine
=============
*/
static void Material_AppendLabelValueOneLine( const char *value, char *destText, int destTextLimit, int *destIndex )
{
	const char *valueStart;

	valueStart = value;
	while ( *value )
	{
		if ( *value == ' ' )
			Material_Error( NULL, "spaces are not allowed:\n%s\n", valueStart );
		if ( *value == '\n' || *value == '\r' )
		{
			do
			{
				value++;
			}
			while ( *value == '\n' || *value == '\r' );
			if ( !*value )
				return;
			Material_AppendChar( ' ', destText, destIndex, destTextLimit );
		}
		else
		{
			Material_AppendChar( *value, destText, destIndex, destTextLimit );
			value++;
		}
	}
}

/*
=============
Material_ExpandLabel
=============
*/
#line 384
static const char *Material_ExpandLabel( const char *text, ConvertValue *import, char *destText, int *destIndex, int destTextLimit )
{
	char labelChar;
	const char *labelEnd;
	unsigned int labelLen;
	char label[256];
	ConvertValue *value;

	assert( text );
	assert( import );

	labelChar = *text;
	assert( labelChar == '@' || labelChar == '$' );
	text++;

	labelEnd = text;
	while ( 1 )
	{
		if ( *labelEnd == labelChar )
			break;
		if ( !*labelEnd || ( !isalnum( *labelEnd ) && *labelEnd != '_' ) )
		{
			Material_AppendChar( labelChar, destText, destIndex, destTextLimit );
			return text;
		}
		labelEnd++;
	}

	labelLen = labelEnd - text;
	if ( labelLen >= sizeof( label ) )
		Material_Error( NULL, "label is longer than %i characters -- this is a template error", sizeof( label ) );
	memcpy( label, text, labelLen );
	label[labelLen] = 0;

	value = import->GetValue( label );
	if ( !value )
		Material_Error( NULL, "template label '%s' not found in the gdt", label );

	if ( labelChar == '$' )
		Material_AppendLabelValueOneLine( value->GetString(), destText, destTextLimit, destIndex );
	else
		Material_AppendLabelValue( value->GetString(), destText, destTextLimit, destIndex );
	return labelEnd + 1;
}

/*
=============
Material_ExpandLabels
=============
*/
#line 435
static char *Material_ExpandLabels( ConvertValue *import, const char *sourceText, int sourceTextSize )
{
	int destTextLimit;
	char *destText;
	int destIndex;

	assert( sourceText );
	assert( import );
	assert( sourceTextSize > 0 );

	destTextLimit = sourceTextSize * 20 + 1024;
	destText = new char[destTextLimit];
	if ( !destText )
		Material_Error( NULL, "error allocating %i bytes", destTextLimit );

	destIndex = 0;
	while ( *sourceText )
	{
		if ( *sourceText == '@' || *sourceText == '$' )
		{
			sourceText = Material_ExpandLabel( sourceText, import, destText, &destIndex, destTextLimit );
		}
		else
		{
			Material_AppendChar( *sourceText, destText, &destIndex, destTextLimit );
			sourceText++;
		}
	}
	Material_AppendChar( 0, destText, &destIndex, destTextLimit );
	return destText;
}

/*
=============
Material_EvalCondition
=============
*/
#line 471
static bool Material_EvalCondition( Parse *parse )
{
	float value;

	assert( parse );

	try
	{
		if ( !Parse_EvalNumber( parse, &value ) )
			Material_Error( parse, "could not evaluate preprocessor condition" );
	}
	catch ( EvalException &e )
	{
		Material_Error( parse, "%s", e.m_msg );
	}
	return value != 0.0f;
}

/*
=============
Material_PushIf
=============
*/
static void Material_PushIf( bool condition )
{
	if ( ++glob.ifLevel > MAX_PREPROC_IF_NESTING )
		throw va( "max preprocessor #if nesting exceeded" );

	glob.ifState[glob.ifLevel] = PREPROC_IF_IF;
	if ( !glob.skip[glob.ifLevel - 1] )
		glob.skip[glob.ifLevel] = !condition;
	else
		glob.skip[glob.ifLevel] = PREPROC_SKIP_PARENT;
}

/*
=============
Material_IsDefined
=============
*/
static bool Material_IsDefined( Parse *parse )
{
	TokenBuffer<256> token;
	int type;

	parse->expandDefines = false;
	type = Parse_GetToken( parse, &token, false );
	parse->expandDefines = true;
	if ( type != TOKEN_NAME )
		Parse_ErrorExpected( parse, "an identifier", token.text );
	return Parse_IsSymbolDefined( parse, token.text );
}

/*
=============
Material_FreeIncludeText
=============
*/
#line 523
static void Material_FreeIncludeText( Parse *parseInfo )
{
	assert( parseInfo );
	delete[] parseInfo->start;
}

/*
=============
Material_Include
=============
*/
#line 532
static void Material_Include( ConvertValue *import, Parse *parse )
{
	TokenBuffer<256> token;
	MaterialTemplateFile *file;
	char *text;

	assert( parse );

	Parse_ExpectTokenType( parse, &token, TOKEN_STRING );
	if ( glob.skip[glob.ifLevel] )
		return;
	file = Material_LoadTemplateFile( token.text, import, parse, true );
	sanityCheck( file );
	text = Material_ExpandLabels( import, file->text, file->size );
	Parse_PushText( parse, file->name, text, Material_FreeIncludeText );
}

/*
=============
Material_AppendText
=============
*/
#line 549
int Material_AppendText( const char *textFrom, int lenFrom, char *textTo, int lenTo, int textToSize )
{
	int lenTotal;

	lenTotal = lenFrom + lenTo;
	if ( lenTotal >= textToSize )
		throw va( "text buffer overflow: %i > %i", lenTotal, textToSize );
	assert( textFrom[lenFrom] == '\0' );
	memcpy( textTo + lenTo, textFrom, lenFrom + 1 );
	return lenTotal;
}

/*
=============
Material_AppendTokenText
=============
*/
int Material_AppendTokenText( const Token *token, char *text, int len, int textSize )
{
	if ( len )
		len = Material_AppendText( " ", 1, text, len, textSize );
	if ( token->type == TOKEN_STRING )
	{
		len = Material_AppendText( "\"", 1, text, len, textSize );
		len = Material_AppendText( token->text, token->len, text, len, textSize );
		return Material_AppendText( "\"", 1, text, len, textSize );
	}
	return Material_AppendText( token->text, token->len, text, len, textSize );
}

/*
=============
Material_ReadRestOfLine
=============
*/
static int Material_ReadRestOfLine( Parse *parse, char *text, int textSize )
{
	TokenBuffer<256> token;
	int len;

	len = 0;
	*text = 0;
	while ( Parse_GetToken( parse, &token, false ) != TOKEN_EOF )
		len = Material_AppendTokenText( &token, text, len, textSize );
	return len;
}

/*
=============
Material_Define
=============
*/
#line 603
static void Material_Define( Parse *parse )
{
	TokenBuffer<256> name;
	TokenBuffer<256> token;
	int type;
	char text[MAX_DEFINE_TEXT];

	assert( parse );

	if ( glob.skip[glob.ifLevel] )
	{
		Parse_SkipRestOfLine( parse );
		return;
	}

	parse->expandDefines = false;
	type = Parse_GetToken( parse, &name, false );
	parse->expandDefines = true;
	if ( type != TOKEN_NAME )
		Parse_ErrorExpected( parse, "an identifier", name.text );
	if ( Parse_IsSymbolDefined( parse, name.text ) )
		Parse_Error( parse, va( "symbol '%s' already defined", name.text ) );

	Material_ReadRestOfLine( parse, text, sizeof( text ) );
	Parse_DefineSymbol( parse, name.text, text );
}

/*
=============
Material_Undef
=============
*/
#line 634
static void Material_Undef( Parse *parse )
{
	TokenBuffer<256> token;

	assert( parse );

	if ( glob.skip[glob.ifLevel] )
	{
		Parse_SkipRestOfLine( parse );
		return;
	}

	parse->expandDefines = false;
	Parse_GetToken( parse, &token, false );
	parse->expandDefines = true;
	if ( token.type != TOKEN_NAME )
		Parse_ErrorExpected( parse, "an identifier", token.text );
	Parse_UndefineSymbol( parse, token.text );
	if ( Parse_GetToken( parse, &token, false ) != TOKEN_EOF )
		Parse_ErrorExpected( parse, "no more symbols on line", token.text );
}

/*
=============
Material_PopLoop
=============
*/
#line 659
static void Material_PopLoop()
{
	assert( glob.preprocLoopLevel > 0 );
	glob.preprocLoopLevel--;
}

/*
=============
Material_RestorePosition
=============
*/
static void Material_RestorePosition( Parse *parse, ParsePosition position )
{
	parse->text = position.text;
	parse->unget = position.unget;
	parse->atLineStart = position.atLineStart;
}

/*
=============
Material_NextLoopValue
=============
*/
static void Material_NextLoopValue( Parse *parse, PreprocLoop *loop )
{
	float value;

	value = loop->step + loop->value;
	loop->value = value;
	if ( loop->step > 0.0f ? value > loop->end : value < loop->end )
		Material_PopLoop();
	else
	{
		Parse_DefineSymbol( parse, loop->label, va( "%g", value ) );
		Material_RestorePosition( parse, loop->position );
	}
}

/*
=============
Material_NextLoopSetEntry
=============
*/
static void Material_NextLoopSetEntry( Parse *parse, PreprocLoop *loop )
{
	int setIndex;

	loop->setIndex++;
	if ( loop->setIndex == loop->setCount )
	{
		for ( setIndex = 0; setIndex < loop->setCount; setIndex++ )
			delete[] loop->set[setIndex];
		Material_PopLoop();
		return;
	}
	Parse_DefineSymbol( parse, loop->label, loop->set[loop->setIndex] );
	Material_RestorePosition( parse, loop->position );
}

/*
=============
Material_ContinueLoop
=============
*/
#line 707
static void Material_ContinueLoop( Parse *parse, PreprocLoop *loop )
{
	assert( parse );
	assert( loop );
	assert( glob.preprocLoopLevel > 0 );
	assert( loop == &glob.loop[glob.preprocLoopLevel - 1] );

	if ( loop->setCount )
		Material_NextLoopSetEntry( parse, loop );
	else
		Material_NextLoopValue( parse, loop );
}

/*
=============
Material_StartLoop
=============
*/
static void Material_StartLoop( Parse *parse, PreprocLoop *loop )
{
	ParsePosition position;

	position.text = parse->text;
	position.unget = parse->unget;
	position.atLineStart = parse->atLineStart;
	loop->position = position;
	loop->nesting = parse->nesting;

	Material_ContinueLoop( parse, loop );
	if ( !Parse_IsSymbolDefined( parse, loop->label ) )
		Parse_Error( parse, "'#loop' must always have at least one iteration" );
}

/*
=============
Material_AddLoopSetEntry
=============
*/
static void Material_AddLoopSetEntry( PreprocLoop *loop, const char *text, int len )
{
	if ( loop->setCount >= ARRAY_COUNT( loop->set ) )
		throw va( "loop '%s' has more than %i set entries", loop->label, ARRAY_COUNT( loop->set ) );

	loop->set[loop->setCount] = new char[len + 1];
	if ( !loop->set[loop->setCount] )
		throw va( "Out of memory for cached template; can't allocate %i bytes", len + 1 );
	memcpy( loop->set[loop->setCount], text, len + 1 );
	loop->setCount++;
}

/*
=============
Material_ParseLoopRange
=============
*/
static void Material_ParseLoopRange( Parse *parse, PreprocLoop *loop )
{
	TokenBuffer<256> token;

	Parse_EvalNumber( parse, &loop->start );
	Parse_ExpectName( parse, "to" );
	Parse_EvalNumber( parse, &loop->end );
	Parse_GetToken( parse, &token, true );
	if ( token.type == TOKEN_NAME && !strcmp( token.text, "step" ) )
	{
		Parse_EvalNumber( parse, &loop->step );
	}
	else
	{
		Parse_UngetToken( parse );
		loop->step = 1.0f;
	}
	loop->value = loop->start - loop->step;
	Material_StartLoop( parse, loop );
}

/*
=============
Material_ParseLoopSet
=============
*/
static void Material_ParseLoopSet( Parse *parse, PreprocLoop *loop )
{
	TokenBuffer<256> token;
	char text[MAX_DEFINE_TEXT];
	int len;
	int type;

	loop->setCount = 0;
	for ( ;; )
	{
		len = 0;
		for ( ;; )
		{
			type = Parse_GetToken( parse, &token, false );
			if ( type == TOKEN_EOF )
			{
				Parse_ErrorExpected( parse, "',' or ')'", token.text );
			}
			else if ( type == TOKEN_COMMA )
			{
				break;
			}
			else if ( type == TOKEN_RPAREN )
			{
				Material_AddLoopSetEntry( loop, text, len );
				loop->setIndex = -1;
				Material_StartLoop( parse, loop );
				return;
			}
			len = Material_AppendTokenText( &token, text, len, sizeof( text ) );
		}
		Material_AddLoopSetEntry( loop, text, len );
	}
}

/*
=============
Material_Loop
=============
*/
#line 805
static void Material_Loop( Parse *parse )
{
	TokenBuffer<256> labelToken;
	TokenBuffer<256> token;
	Token *label;
	PreprocLoop *loop;
	int type;

	if ( glob.skip[glob.ifLevel] )
	{
		Parse_SkipRestOfLine( parse );
		return;
	}

	if ( glob.preprocLoopLevel == MAX_PREPROC_LOOPS )
		Parse_Error( parse, va( "max nested preprocessor loops (%i) exceeded", glob.preprocLoopLevel ) );
	loop = &glob.loop[glob.preprocLoopLevel];
	memset( loop, 0, sizeof( *loop ) );
	glob.preprocLoopLevel++;

	label = &labelToken;
	if ( Parse_GetToken( parse, label, false ) != TOKEN_NAME )
		Parse_ErrorExpected( parse, "an identifier", label->text );
	if ( Parse_IsSymbolDefined( parse, label->text ) )
		Parse_Error( parse, va( "symbol '%s' already defined", label->text ) );
	assert( label->len < sizeof( loop->label ) );
	strcpy( loop->label, label->text );

	type = Parse_GetToken( parse, &token, true );
	if ( type == TOKEN_ASSIGN )
		Material_ParseLoopRange( parse, loop );
	else if ( type == TOKEN_LPAREN )
		Material_ParseLoopSet( parse, loop );
	else
		Parse_ErrorExpected( parse, "'=' or '('", label->text );
}

/*
=============
Material_EndLoop
=============
*/
static void Material_EndLoop( Parse *parse )
{
	TokenBuffer<256> token;
	PreprocLoop *loop;

	if ( glob.skip[glob.ifLevel] )
	{
		Parse_SkipRestOfLine( parse );
		return;
	}

	if ( !glob.preprocLoopLevel )
		Parse_Error( parse, "'#endloop' without a matching '#loop'" );
	loop = &glob.loop[glob.preprocLoopLevel - 1];
	if ( loop->nesting != parse->nesting )
		Parse_Error( parse, "'#endloop' is not in the same source file as its matching '#loop'" );
	Parse_UndefineSymbol( parse, loop->label );
	Material_ContinueLoop( parse, loop );
}

/*
=============
Material_Directive
=============
*/
#line 868
static void Material_Directive( Parser *parse, ConvertValue *import )
{
	TokenBuffer<256> token;
	bool condition;

	assert( parse );

	Parse_ExpectTokenType( &parse->m_info, &token, TOKEN_NAME );
	if ( !strcmp( token.text, "if" ) )
	{
		condition = false;
		if ( !glob.skip[glob.ifLevel] )
			condition = Material_EvalCondition( &parse->m_info );
		else
			Parse_SkipRestOfLine( &parse->m_info );
		Material_PushIf( condition );
	}
	else if ( !strcmp( token.text, "ifdef" ) )
	{
		condition = false;
		if ( !glob.skip[glob.ifLevel] )
			condition = Material_IsDefined( &parse->m_info );
		else
			Parse_SkipRestOfLine( &parse->m_info );
		Material_PushIf( condition );
	}
	else if ( !strcmp( token.text, "ifndef" ) )
	{
		condition = false;
		if ( !glob.skip[glob.ifLevel] )
			condition = !Material_IsDefined( &parse->m_info );
		else
			Parse_SkipRestOfLine( &parse->m_info );
		Material_PushIf( condition );
	}
	else if ( !strcmp( token.text, "elif" ) )
	{
		if ( glob.ifState[glob.ifLevel] != PREPROC_IF_IF )
			Material_Error( &parse->m_info, "#elif without preceding #if / #elif" );
		condition = Material_EvalCondition( &parse->m_info );
		if ( !glob.skip[glob.ifLevel] )
			glob.skip[glob.ifLevel] = PREPROC_SKIP_DONE;
		else if ( condition && glob.skip[glob.ifLevel] == PREPROC_SKIP )
			glob.skip[glob.ifLevel] = PREPROC_ACTIVE;
	}
	else if ( !strcmp( token.text, "else" ) )
	{
		if ( glob.ifState[glob.ifLevel] != PREPROC_IF_IF )
			Material_Error( &parse->m_info, "#else without preceding #if / #elif" );
		glob.ifState[glob.ifLevel] = PREPROC_IF_ELSE;
		glob.skip[glob.ifLevel] = glob.skip[glob.ifLevel] == PREPROC_SKIP ? PREPROC_ACTIVE : PREPROC_SKIP_PARENT;
	}
	else if ( !strcmp( token.text, "endif" ) )
	{
		if ( !glob.ifState[glob.ifLevel] )
			Material_Error( &parse->m_info, "#endif without #if" );
		glob.ifState[glob.ifLevel] = PREPROC_IF_NONE;
		glob.ifLevel--;
	}
	else if ( !strcmp( token.text, "error" ) )
	{
		parse->m_info.allowEscapes = true;
		parse->GetToken( &token );
		parse->m_info.allowEscapes = false;
		if ( !glob.skip[glob.ifLevel] )
			Material_Error( NULL, "%s", token.text );
		Parse_SkipRestOfLine( &parse->m_info );
	}
	else if ( !strcmp( token.text, "include" ) )
	{
		Material_Include( import, &parse->m_info );
	}
	else if ( !strcmp( token.text, "define" ) )
	{
		Material_Define( &parse->m_info );
	}
	else if ( !strcmp( token.text, "undef" ) )
	{
		Material_Undef( &parse->m_info );
	}
	else if ( !strcmp( token.text, "loop" ) )
	{
		Material_Loop( &parse->m_info );
	}
	else if ( !strcmp( token.text, "endloop" ) )
	{
		Material_EndLoop( &parse->m_info );
	}
	else
	{
		Material_Error( &parse->m_info, "Unknown preprocessor directive '%s'", token.text );
	}
}

/*
=============
Material_Preprocess
=============
*/
#line 968
static void Material_Preprocess( const char *sourceText, ConvertValue *import, const char *templateName, char *destText, int destTextLimit )
{
	Parser parse;
	TokenBuffer<256> token;
	int destIndex;
	int type;
	const char *c;

	assert( sourceText );
	assert( destText );
	assert( destTextLimit > 0 );

	glob.ifLevel = 0;
	glob.ifState[0] = PREPROC_IF_NONE;
	glob.skip[0] = PREPROC_ACTIVE;

	parse.m_info.start = sourceText;
	parse.m_info.nesting = 0;
	parse.Rewind();
	parse.SetName( templateName );
	parse.m_info.rawWords = false;
	parse.m_info.allowComments = true;
	parse.m_info.evaluate = false;
	parse.m_info.allowFunctions = false;
	parse.m_info.allowConstants = false;
	parse.m_info.allowEscapes = false;
	parse.m_info.useExceptions = 1;

	Parse_DefineSymbol( &parse.m_info, "TARGET_PLATFORM", va( "\"%s\"", s_targetPlatformNames[GetTargetPlatform()] ) );

	glob.sourceName = "";
	glob.sourceLine = 0;

	destIndex = 0;
	for ( type = Parse_GetToken( &parse.m_info, &token, true ); type != TOKEN_EOF; type = Parse_GetToken( &parse.m_info, &token, true ) )
	{
		if ( type == TOKEN_UNKNOWN_OPERATOR && token.text[0] == '#' && token.atLineStart )
		{
			Material_Directive( &parse, import );
		}
		else if ( !glob.skip[glob.ifLevel] )
		{
			if ( type == TOKEN_STRING )
			{
				Material_AppendChar( '"', destText, &destIndex, destTextLimit );
				for ( c = token.text; *c; c++ )
					Material_AppendChar( *c, destText, &destIndex, destTextLimit );
				Material_AppendChar( '"', destText, &destIndex, destTextLimit );
				Material_AppendChar( '\n', destText, &destIndex, destTextLimit );
			}
			else
			{
				for ( c = token.text; *c; c++ )
					Material_AppendChar( *c, destText, &destIndex, destTextLimit );
				Material_AppendChar( '\n', destText, &destIndex, destTextLimit );
			}
		}
	}
	Material_AppendChar( 0, destText, &destIndex, destTextLimit );
}

/*
=============
Material_LoadTemplate
=============
*/
#line 1034
static void Material_LoadTemplate( const char *templateName, ConvertValue *import, char *sourceText, int sourceTextLimit )
{
	MaterialTemplateFile *file;
	char *text;

	assert( templateName );
	assert( import );
	assert( sourceText );
	assert( sourceTextLimit > 0 );

	file = Material_LoadTemplateFile( templateName, import, NULL, false );
	sanityCheck( file );
	text = Material_ExpandLabels( import, file->text, file->size );
	Material_Preprocess( text, import, templateName, sourceText, sourceTextLimit );
	delete[] text;
}

/*
=============
Material_HasUppercase
=============
*/
static bool Material_HasUppercase( const char *name )
{
	const char *c;

	for ( c = name; *c; c++ )
	{
		if ( *c >= 'A' && *c <= 'Z' )
			return true;
	}
	return false;
}

/*
=============
Material_CompileTemplate
=============
*/
static inline void Material_CompileTemplate( FILE *fp, ConvertValue *cv )
{
	ConvertValue *templateValue;
	char text[MAX_MATERIAL_TEXT];

	templateValue = cv->GetValue( "template" );
	if ( templateValue->GetPrimType() != CV_STRING )
		throw "bad or missing 'template' -- this is a gdf error";
	Material_LoadTemplate( templateValue->GetString(), cv, text, sizeof( text ) );
	Material_Compile( fp, text, cv );
}

/*
=============
Convert
=============
*/
int Convert( ConvertValue *cv )
{
	static MaterialOutputPath outputPaths[3];
	const char *platformDir;
	char targetDir[1024];
	int platforms[3];
	int outputCount;
	int outputIndex;
	FILE *fp;

	Image_SetTargetDirectoryIndex( 1 );

	outputCount = 0;
	platformDir = cv->GetTargetPlatformRootDirectory();
	if ( !strcmp( platformDir, "xenon/main/" ) )
	{
		Image_GetTargetDirectory( cv, 0, targetDir, sizeof( targetDir ) );
		sprintf( outputPaths[outputCount], "%s%s", targetDir, Image_GetNameWithoutDirPrefix( cv ) );
		platforms[outputCount++] = CONVERTER_PLATFORM_XENON;
	}
	else
	{
		Image_GetTargetDirectory( cv, 0, targetDir, sizeof( targetDir ) );
		sprintf( outputPaths[outputCount], "%s%s", targetDir, Image_GetNameWithoutDirPrefix( cv ) );
		platforms[outputCount++] = CONVERTER_PLATFORM_PC;
	}

	cv->AddSourceFile( glob.usagePath );
	cv->AddSourceFile( glob.localePath );

	fp = NULL;
	try
	{
		if ( Material_HasUppercase( Image_GetNameWithoutDirPrefix( cv ) ) )
			Material_Error( NULL, "Capital letter in material name '%s'", Image_GetNameWithoutDirPrefix( cv ) );

		for ( outputIndex = 0; outputIndex < outputCount; outputIndex++ )
			cv->AddTargetFile( outputPaths[outputIndex] );

		SetTargetPlatform( platforms[0] );
		Image_BeginConversion( cv );

		for ( outputIndex = 0; outputIndex < outputCount; outputIndex++ )
		{
			fp = fopen( outputPaths[outputIndex], "wb" );
			if ( !fp )
			{
				printf( "Cannot open '%s'\n", outputPaths[outputIndex] );
				fflush( stdout );
				Image_EndConversion();
				return 1;
			}
			SetTargetPlatform( platforms[outputIndex] );
			Material_CompileTemplate( fp, cv );
			fclose( fp );
		}

		fflush( stdout );
		Image_WriteCacheDependencies( cv );
		Image_EndConversion();
		return 0;
	}
	catch ( const char *message )
	{
		if ( *message )
		{
			printf( "\n************ ERROR ************\n" );
			printf( "%s\n\n", message );
		}
	}
	catch ( ParseErrorException & )
	{
	}
	catch ( Exception &e )
	{
		printf( "%s\n\n", e.m_msg );
	}
	catch ( ... )
	{
		printf( "\n************ ERROR ************\n" );
		printf( "unhandled exception\n" );
	}

	if ( fp )
		fclose( fp );
	fflush( stdout );
	Image_EndConversion();
	return 1;
}

/*
=============
Material_LookupString
=============
*/
#line 1189
static byte Material_LookupString( const char *string, char **table, int tableCount )
{
	int tableIndex;

	assert( static_cast< byte >( tableCount - 1 ) == tableCount - 1 );

	for ( tableIndex = 1; tableIndex < tableCount; tableIndex++ )
	{
		if ( !strcmp( string, table[tableIndex] ) )
			return tableIndex;
	}
	return 0;
}

/*
=============
Material_UsageForName
=============
*/
unsigned char Material_UsageForName( const char *usageName )
{
	return Material_LookupString( usageName, glob.usageNames, glob.usageCount );
}

/*
=============
Material_GetLocale
=============
*/
int Material_GetLocale( ConvertValue *cv )
{
	int locale;
	int localeIndex;
	ConvertValue *value;

	locale = 0;
	for ( localeIndex = 0; localeIndex < glob.localeCount; localeIndex++ )
	{
		value = cv->GetValue( glob.localeNames[localeIndex] );
		if ( value && value->GetInteger() )
			locale |= 1 << localeIndex;
	}
	return locale;
}
