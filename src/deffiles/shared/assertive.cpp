/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.


===========================================================================
*/

// Assertion reporting with symbolic stack traces from linker map files.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "assertive.h"
#include "com_shared.h"

#include "mapfile_info.h"

#ifdef COD2_MATERIAL_CONVERTER
static int updateCount;

static char lineBuffer[0x8000];
static char modulePath[MAX_PATH];
static char stackTrace[4096];

extern "C" {
int alwaysfails = 0;
}
static bool messageReady = false;
static bool inAssert = false;
void ( *Assert_Notify )( const char *message ) = NULL;
static MapFileInfo *moduleList = NULL;
static int savedType = 0;
static HFONT hDefaultFont = NULL;
static HWND lastDialog = NULL;
#else
static HFONT hDefaultFont;
static HWND lastDialog;
static int updateCount;

void ( *Assert_Notify )( const char *message );

static MapFileInfo *moduleList;

static char lineBuffer[0x8000];
static char modulePath[MAX_PATH];
static char stackTrace[4096];

static bool messageReady;
static bool inAssert;
static int savedType;
#endif

#line 151
// Dead-code reconstruction (not original source). The dialog imports include GetStockObject, GetWindow,
// SendMessageA and InvalidateRect. The helper applies the font to child windows and repaints them.
/*
=============
Assert_SetDialogFont
=============
*/
void Assert_SetDialogFont( HWND dialog, HFONT font = hDefaultFont ) {
	HWND child, sibling, owner, desktop;
	int depth, maxDepth, numUpdated, numOwned, numSkipped;

	Com_Printf( "Assert_SetDialogFont: dialog %p\n", dialog );
	desktop = GetDesktopWindow();
	if ( dialog == desktop || dialog == lastDialog ) {
		Com_Printf( "Assert_SetDialogFont: desktop window ignored\n" );
		return;
	}
	if ( !font ) {
		Com_Printf( "Assert_SetDialogFont: using the default gui font\n" );
		font = (HFONT)GetStockObject( DEFAULT_GUI_FONT );
		hDefaultFont = font;
	}
	owner = GetWindow( dialog, GW_OWNER );
	depth = 0;
	maxDepth = 0;
	numUpdated = 0;
	numSkipped = 0;
	numOwned = owner != 0;
	child = GetWindow( dialog, GW_CHILD );
	while ( child ) {
		if ( SendMessageA( child, WM_SETFONT, (WPARAM)font, TRUE ) == 0 ) {
			numUpdated++;
		}
		if ( GetWindow( child, GW_CHILD ) ) {
			depth++;
			if ( depth > maxDepth ) {
				maxDepth = depth;
			}
		} else {
			numSkipped++;
		}
		sibling = GetWindow( child, GW_HWNDNEXT );
		child = sibling;
	}
	if ( numUpdated || numOwned || maxDepth || numSkipped ) {
		InvalidateRect( dialog, 0, TRUE );
	}
	lastDialog = dialog;
	updateCount++;
}

/*
=============
ParseError
=============
*/
static inline void ParseError( const char *message ) {
	MessageBoxA( 0, message, ".map parse error", MB_ICONERROR );
}

/*
=============
ReadLine
=============
*/
static inline bool ReadLine( char *buffer, int size, FILE *f, bool eofIsError ) {
	if ( fgets( buffer, size, f ) ) {
		return true;
	}
	if ( eofIsError ) {
		ParseError( "Unexpected end-of-file parsing .map file" );
	}
	return false;
}

/*
=============
GetModuleBase
=============
*/
static unsigned GetModuleBase( const char *mapName ) {
	char name[MAX_PATH];
	int length, i;
	HMODULE module;

	length = strlen( mapName );
	for ( i = length - 1; i >= 0; i-- ) {
		if ( mapName[i] == '.' || mapName[i] == '/' || mapName[i] == '\\' ) {
			if ( i >= 0 && mapName[i] == '.' ) {
				length = i;
			}
			break;
		}
	}
	memcpy( name, mapName, length );
	strcpy( name + length, ".exe" );
	module = GetModuleHandleA( name );
	if ( !module ) {
		strcpy( name + length, ".dll" );
		module = GetModuleHandleA( name );
	}
	return (unsigned)module;
}

/*
=============
GetInfoForAddress
=============
*/
static int GetInfoForAddress( char *out, unsigned address, bool *stop ) {
	const char *moduleName, *functionName;
	FunctionAddress *bestSymbol, *symbol;
	LineAddress *bestLine, *line;
	MapFileInfo *module;
	char name[1024];
	char *p, *file;
	int length;

	*stop = false;
	bestSymbol = 0;
	moduleName = "<unknown module>";
	bestLine = 0;

	for ( module = moduleList; module; module = module->next ) {
		if ( address >= module->base && address < module->end ) {
			moduleName = module->name;
			for ( symbol = module->symbols; symbol; symbol = symbol->next ) {
				if ( symbol->address <= address && ( !bestSymbol || bestSymbol->address < symbol->address ) ) {
					bestSymbol = symbol;
				}
			}
			for ( line = module->lines; line; line = line->next ) {
				if ( line->address <= address && ( !bestLine || bestLine->address < line->address ) ) {
					bestLine = line;
				}
			}
			break;
		}
	}

	length = sprintf( out, "%s:\t", moduleName );
	p = out + length;

	if ( bestSymbol ) {
		functionName = bestSymbol->name;
		if ( *functionName == '_' || *functionName == '?' ) {
			functionName++;
		}
		strcpy( name, functionName );
		file = strchr( name, '@' );
		if ( file ) {
			*file = 0;
		}
		functionName = name;
		if ( !strcmp( name, "WinMain" ) || !strcmp( name, "main" ) ) {
			*stop = true;
		}
	} else {
		functionName = "<unknown function>";
		*stop = true;
	}

	if ( bestLine ) {
		file = strrchr( bestLine->file, '\\' );
		file = file ? file + 1 : (char *)bestLine->file;
		length = sprintf( p, "%s\t\t...%s, line %i", functionName, file, bestLine->number );
	} else if ( bestSymbol ) {
		file = strrchr( bestSymbol->object, '\\' );
		file = file ? file + 1 : (char *)bestSymbol->object;
		length = sprintf( p, "%s\t\t...%s", functionName, file );
	} else {
		length = sprintf( p, "%s", functionName );
	}
	p += length;

	return ( p - out ) + sprintf( p, "\n" );
}

/*
=============
CopyMessageToClipboard
=============
*/
static void CopyMessageToClipboard() {
	HGLOBAL global;
	char *text;

	if ( OpenClipboard( GetDesktopWindow() ) ) {
		EmptyClipboard();
		global = GlobalAlloc( GMEM_MOVEABLE, strlen( stackTrace ) + 1 );
		if ( global ) {
			text = (char *)GlobalLock( global );
			if ( text ) {
				strcpy( text, stackTrace );
				GlobalUnlock( global );
				SetClipboardData( CF_TEXT, global );
			}
		}
		CloseClipboard();
	}
}

/*
=============
AssertTitle
=============
*/
static inline const char *AssertTitle( int type ) {
	switch ( type ) {
	case 0:
		return "ASSERTION FAILURE... (this text is on the clipboard)";
	case 1:
		return "SANITY CHECK FAILURE... (this text is on the clipboard)";
	default:
		return "INTERNAL ERROR";
	}
}

/*
=============
AssertExit
=============
*/
static inline void AssertExit() {
	ExitProcess( -1 );
}

/*
=============
OutOfMemory
=============
*/
__declspec( noreturn ) void OutOfMemory( const char *file, int line ) {
	Com_Printf( "Out of memory: filename '%s', line %d\n", file, line );
	exit( -1 );
}

/*
=============
StringInfo::StringInfo
=============
*/
StringInfo::StringInfo( const char *source, int sourceHash, StringInfo *head ) {
	next = head;
	string = new char[strlen( source ) + 1];
#line 242
	CHECK_ALLOC( string );
	strcpy( string, source );
	hash = sourceHash;
}

/*
=============
GetStringHash
=============
*/
static inline int GetStringHash( const char *string ) {
	int hash;

	hash = 0;
	for ( ; *string; string++ ) {
		hash = hash * 31337 + *string;
	}
	return hash;
}

/*
=============
GetString
=============
*/
static const char *GetString( MapFileInfo *module, const char *string ) {
	StringInfo *entry;
	int hash, index;

	hash = GetStringHash( string );
	index = hash & 255;
	for ( entry = module->strings[index]; entry; entry = entry->next ) {
		if ( entry->hash == hash && !strcmp( entry->string, string ) ) {
			return entry->string;
		}
	}

	module->strings[index] = new StringInfo( string, hash, module->strings[index] );
#line 341
	CHECK_ALLOC( module->strings[index] );
	return module->strings[index]->string;
}

/*
=============
SkipLines
=============
*/
static inline bool SkipLines( int count, char *buffer, int size, FILE *f, bool eofIsError ) {
	int i;

	for ( i = 0; i < count; i++ ) {
		if ( !ReadLine( buffer, size, f, eofIsError ) ) {
			return false;
		}
	}
	return true;
}

/*
=============
ParseMapFile
=============
*/
static bool ParseMapFile( FILE *f, MapFileInfo *module, unsigned base ) {
	char objectName[1024];
	char symbolName[1024];
	int preferredLoad;
	int segment, offset, length;
	int lineNumber[4], lineSegment[4], lineOffset[4];
	int count, i, k;
	const char *file;
	char *p, *end;

	lineBuffer[sizeof( lineBuffer ) - 1] = 0;

	do {
		if ( !ReadLine( lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
			return false;
		}
	} while ( sscanf( lineBuffer, " Preferred load address is %x\r\n", &preferredLoad ) != 1 );
	module->base = base;

	if ( !SkipLines( 2, lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
		return false;
	}

	// segments
	while ( ReadLine( lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
		if ( !strcmp( lineBuffer, "\r\n" ) ) {
			goto publics;
		}
		if ( sscanf( lineBuffer, "%x:%x %xH %s %s", &segment, &offset, &length, symbolName, objectName ) != 5 ) {
			ParseError( "Unknown line format in the segments section" );
			return false;
		}
		if ( segment == 1 && module->end < offset + length + base + 0x1000 ) {
			module->end = offset + length + base + 0x1000;
		}
	}
	return false;

publics:

	// public symbols
	do {
		if ( !ReadLine( lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
			return false;
		}
	} while ( !strstr( lineBuffer, "Publics by Value" ) );
	if ( !SkipLines( 1, lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
		return false;
	}
	for ( ;; ) {
		if ( !ReadLine( lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
			return false;
		}
		if ( !strcmp( lineBuffer, "\r\n" ) ) {
			goto statics;
		}
		if ( sscanf( lineBuffer, "%x:%x %s %x", &segment, &offset, symbolName, &length ) != 4 ) {
			ParseError( "Unknown line format in the public symbols section" );
			return false;
		}
		p = strrchr( lineBuffer, ' ' );
		if ( !p || sscanf( p + 1, "%s", objectName ) != 1 ) {
			ParseError( "Couldn't parse file name in the public symbols section" );
			return false;
		}
		module->symbols = new FunctionAddress( module->symbols );
#line 492
		CHECK_ALLOC( module->symbols );
		module->symbols->object = GetString( module, objectName );
		module->symbols->address = length - preferredLoad + base;
		module->symbols->name = GetString( module, symbolName );
	}

statics:
	if ( !SkipLines( 2, lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
		return false;
	}
	if ( !ReadLine( lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
		return false;
	}
	if ( !strcmp( lineBuffer, " Static symbols\r\n" ) ) {
		if ( !SkipLines( 1, lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
			return false;
		}
		while ( ReadLine( lineBuffer, sizeof( lineBuffer ) - 1, f, false ) ) {
			if ( !lineBuffer[0] || !strcmp( lineBuffer, "\r\n" ) ) {
				break;
			}
			if ( sscanf( lineBuffer, "%x:%x %s %x", &segment, &offset, symbolName, &length ) != 4 ) {
				ParseError( "Unknown line format in the static symbols section" );
				return false;
			}
			p = strrchr( lineBuffer, ' ' );
			if ( !p || sscanf( p + 1, "%s", objectName ) != 1 ) {
				ParseError( "Couldn't parse file name in the static symbols section" );
				return false;
			}
			module->symbols = new FunctionAddress( module->symbols );
#line 533
			CHECK_ALLOC( module->symbols );
			module->symbols->object = GetString( module, objectName );
			module->symbols->address = length;
			module->symbols->name = GetString( module, symbolName );
		}
	}

	// line numbers
	for ( ;; ) {
		if ( !ReadLine( lineBuffer, sizeof( lineBuffer ) - 1, f, false ) ) {
			return true;
		}
		if ( strncmp( lineBuffer, "Line numbers for ", 17 ) ) {
			ParseError( "Expected line number section" );
			return false;
		}
		p = strchr( lineBuffer, '(' );
		if ( !p ) {
			ParseError( "Couldn't find '(' for the name of the source file in line number section" );
			return false;
		}
		end = strchr( p, ')' );
		if ( !end ) {
			ParseError( "Couldn't find ')' for the name of the source file in line number section" );
			return false;
		}
		strncpy( objectName, p + 1, end - p - 1 );
		objectName[end - p - 1] = 0;
		file = GetString( module, objectName );

		if ( !SkipLines( 1, lineBuffer, sizeof( lineBuffer ) - 1, f, true ) ) {
			return false;
		}
		while ( ReadLine( lineBuffer, sizeof( lineBuffer ) - 1, f, false ) ) {
			if ( !lineBuffer[0] || !strcmp( lineBuffer, "\r\n" ) ) {
				break;
			}
			count = sscanf( lineBuffer, "%i %x:%x %i %x:%x %i %x:%x %i %x:%x\r\n",
				&lineNumber[0], &lineSegment[0], &lineOffset[0],
				&lineNumber[1], &lineSegment[1], &lineOffset[1],
				&lineNumber[2], &lineSegment[2], &lineOffset[2],
				&lineNumber[3], &lineSegment[3], &lineOffset[3] );
			if ( count % 3 != 0 || count / 3 <= 0 ) {
				ParseError( "unknown line format in the line number section" );
				return false;
			}
			if ( count > 0 ) {
				i = 0;
				k = 0;
				do {
					module->lines = new LineAddress( module->lines );
#line 597
					CHECK_ALLOC( module->lines );
					module->lines->file = file;
					module->lines->address = lineOffset[k] + base + 0x1000;
					module->lines->number = lineNumber[k];
					i += 3;
					k++;
				} while ( i < count );
			}
		}
	}
}

/*
=============
LoadMapFilesForDir
=============
*/
static void LoadMapFilesForDir( const char *dir ) {
	char pattern[2048];
	char path[2048];
	char moduleName[2048];
	WIN32_FIND_DATA findData;
	HANDLE handle;
	FILE *f;
	MapFileInfo *module, *m;
	unsigned base;
	int length;

	if ( *dir ) {
		sprintf( pattern, "%s\\*.map", dir );
	} else {
		strcpy( pattern, "*.map" );
	}

	handle = FindFirstFileA( pattern, &findData );
	if ( handle == INVALID_HANDLE_VALUE ) {
		return;
	}

	do {
		base = GetModuleBase( findData.cFileName );
		if ( !base ) {
			continue;
		}

		strcpy( moduleName, findData.cFileName );
		length = strlen( moduleName );
		moduleName[length - 4] = 0;
		for ( m = moduleList; m; m = m->next ) {
			if ( !stricmp( m->name, moduleName ) ) {
				goto nextFile;
			}
		}

		if ( *dir ) {
			sprintf( path, "%s\\%s", dir, findData.cFileName );
		} else {
			strcpy( path, findData.cFileName );
		}
		f = fopen( path, "rb" );
		if ( f ) {
			module = new MapFileInfo;
#line 719
			CHECK_ALLOC( module );
			if ( ParseMapFile( f, module, base ) ) {
				module->name = GetString( module, moduleName );
				module->next = moduleList;
				moduleList = module;
			} else {
				delete module;
			}
			fclose( f );
		}

nextFile:
		;
	} while ( FindNextFileA( handle, &findData ) );

	FindClose( handle );
}

/*
=============
DoStackTrace
=============
*/
int DoStackTrace( char *buffer, int maxFrames, int skipFrames ) {
	unsigned *frame;
	unsigned address;
	char *out;
	bool stop;
	int i;

	LoadMapFilesForDir( "" );

	__asm mov frame, ebp

	out = buffer;
	stop = false;
	for ( i = 0; i < maxFrames + skipFrames; i++ ) {
		__asm {
			mov ecx, frame
			mov eax, [ecx]
			mov frame, eax
			mov eax, [ecx + 4]
			mov address, eax
		}
		if ( i >= skipFrames ) {
			out += GetInfoForAddress( out, address - 5, &stop );
			if ( stop ) {
				break;
			}
		}
	}
	return out - buffer;
}

/*
=============
BuildAssertMessage
=============
*/
static void BuildAssertMessage( char *buffer, const char *expression, const char *file, int line, int skipFrames ) {
	char unknown[] = "<unknown>";
	char *end;

	if ( !file ) {
		file = unknown;
	}
	if ( !expression ) {
		expression = unknown;
	}
	if ( !GetModuleFileNameA( 0, modulePath, sizeof( modulePath ) ) ) {
		strcpy( modulePath, "<unknown application>" );
	}
	end = buffer + sprintf( buffer, "Expression:\n\t%s\n\nModule:\t%s\nFile:\t%s\nLine:\t%d\n\n", expression, modulePath, file, line );
	DoStackTrace( end, 32, skipFrames + 1 );
}

/*
=============
MyAssertHandler
=============
*/
int MyAssertHandler( const char *expression, const char *file, int line, int type, int skipFrames ) {
	const char *title;

	if ( inAssert ) {
		CopyMessageToClipboard();
		type = savedType;
		if ( Assert_Notify ) {
			Assert_Notify( stackTrace );
		}
		title = AssertTitle( type );
		MessageBoxA( 0, stackTrace, title, MB_OKCANCEL | MB_ICONERROR | MB_TASKMODAL | MB_SETFOREGROUND );
		BuildAssertMessage( stackTrace, expression, file, line, skipFrames );
		Com_Printf( "ASSERTBEGIN - ( Recursive assert )---------------------------------------------\n" );
		Com_Printf( stackTrace );
		Com_Printf( "ASSERTEND - ( Recursive assert ) ----------------------------------------------\n\n" );
		exit( -1 );
	}

	savedType = type;
	inAssert = true;
	BuildAssertMessage( stackTrace, expression, file, line, skipFrames );
	Com_Printf( "ASSERTBEGIN -------------------------------------------------------------------\n" );
	Com_Printf( stackTrace );
	Com_Printf( "ASSERTEND ---------------------------------------------------------------------\n" );
	messageReady = false;
	CopyMessageToClipboard();
	if ( Assert_Notify ) {
		Assert_Notify( stackTrace );
	}
	title = AssertTitle( type );
	switch ( MessageBoxA( 0, stackTrace, title, MB_OKCANCEL | MB_ICONERROR | MB_TASKMODAL | MB_SETFOREGROUND ) ) {
	case IDOK:
		AssertExit();
	}
	inAssert = false;
	return 0;
}
