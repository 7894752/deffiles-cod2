/*
===========================================================================
Call of Duty 2 converter plugins (2005).

Asset values, file dependencies and platform directories.
===========================================================================
*/

// ConvertValue supplies the source and target directories.
// Follow child keys with GetNextKey and GetValue.
// Read leaf values using their primitive type.
// Report each source and target file to the asset manager.
// GetTargetPlatformRootDirectory returns the output root for this platform.

#ifndef CONVERT_VALUE_H
#define CONVERT_VALUE_H

// Values returned by ConvertValue::GetPrimType.
enum {
	CV_STRING,
	CV_INT,
	CV_FLOAT
};

// Values returned by ConvertValue::GetPlatform.
enum Platform {
	CONVERTER_PLATFORM_NOT_SET,
	CONVERTER_PLATFORM_PC,
	CONVERTER_PLATFORM_XENON,
	CONVERTER_PLATFORM_PS3
};

class ConvertValue {
public:
	virtual const char *GetName() = 0;
	virtual bool GetVerbose() = 0;
	virtual const char *GetSourceDirectory() = 0;
	virtual const char *GetTargetDirectory( unsigned index ) = 0;
	virtual const char *GetRelativeTargetDirectory( unsigned index ) = 0;
	virtual const char *GetSourceRootDirectory() = 0;
	virtual const char *GetTargetRootDirectory() = 0;
	virtual const char *GetNextKey( const char *key ) = 0;
	virtual ConvertValue *GetValue( const char *key ) = 0;
	virtual bool IsPrimType() = 0;
	virtual const char *GetString() = 0;
	virtual int GetInteger() = 0;
	virtual float GetFloat() = 0;
	virtual void AddTargetFile( const char *path ) = 0;
	virtual void AddSourceFile( const char *path ) = 0;
	virtual int GetPrimType() = 0;
	virtual const char *GetTargetPlatformRootDirectory() = 0;
};

extern "C" __declspec( dllexport ) int Convert( ConvertValue *cv );

#endif
