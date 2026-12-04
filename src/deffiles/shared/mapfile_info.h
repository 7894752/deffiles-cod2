/* String table and address lists for a loaded module map. */

#ifndef CONVERTER_MAPFILE_INFO_H
#define CONVERTER_MAPFILE_INFO_H

#include <string.h>

__declspec( noreturn ) void OutOfMemory( const char *file, int line );

#define CHECK_ALLOC( p ) \
	if ( !( p ) ) { \
		OutOfMemory( __FILE__, __LINE__ ); \
	}

#include "mapfile_address.h"

struct StringInfo {
	char *string;
	int hash;
	StringInfo *next;

	StringInfo( const char *source, int sourceHash, StringInfo *head );

	/*
	=============
	StringInfo::~StringInfo
	=============
	*/
	~StringInfo() {
		delete next;
		delete string;
	}
};

struct MapFileInfo {
	const char *name;
	unsigned base;
	unsigned end;
	LineAddress *lines;
	FunctionAddress *symbols;
	StringInfo *strings[256];
	unsigned index;
	MapFileInfo *next;

	/*
	=============
	MapFileInfo::MapFileInfo
	=============
	*/
	MapFileInfo() {
		name = 0;
		base = 0;
		end = 0;
		lines = 0;
		symbols = 0;
		next = 0;
		memset( strings, 0, sizeof( strings ) );
	}

	/*
	=============
	MapFileInfo::~MapFileInfo
	=============
	*/
	~MapFileInfo() {
		delete next;
		delete name;
		delete symbols;
		delete lines;
		for ( index = 0; index < 256; index++ ) {
			delete strings[index];
		}
	}
};

#endif
