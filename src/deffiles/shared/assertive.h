/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

The assertion dialog reports failed expressions and internal consistency checks.
===========================================================================
*/

#ifndef ASSERTIVE_H
#define ASSERTIVE_H

#include <windows.h>

extern void ( *Assert_Notify )( const char *message );

int DoStackTrace( char *buffer, int maxFrames, int skipFrames );
extern "C" int MyAssertHandler( const char *expression, const char *file, int line, int type, int skipFrames );

// type 0 = assertion, 1 = sanity check (anything else = internal error)
#define assert( exp ) \
	do { \
		static bool s_ignore; \
		if ( !( exp ) && !s_ignore ) { \
			switch ( MyAssertHandler( #exp, __FILE__, __LINE__, 0, 1 ) ) { \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_ignore = true; \
				break; \
			} \
		} \
	} while ( 0 )

// Report a failed internal consistency check.
#define sanityCheck( exp ) \
	do { \
		static bool s_ignore; \
		if ( !( exp ) && !s_ignore ) { \
			switch ( MyAssertHandler( #exp, __FILE__, __LINE__, 1, 1 ) ) { \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_ignore = true; \
				break; \
			} \
		} \
	} while ( 0 )

// Report an internal failure without testing an expression.
// The caller supplies the shared alwaysfails flag.
#define sanityCheckFail( msg ) \
	do { \
		static bool s_ignore; \
		if ( !alwaysfails && !s_ignore ) { \
			switch ( MyAssertHandler( msg, __FILE__, __LINE__, 1, 1 ) ) { \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_ignore = true; \
				break; \
			} \
		} \
	} while ( 0 )

// Report an assertion failure without testing an expression.
#define assertFail( msg ) \
	do { \
		static bool s_ignore; \
		if ( !alwaysfails && !s_ignore ) { \
			switch ( MyAssertHandler( msg, __FILE__, __LINE__, 0, 1 ) ) { \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_ignore = true; \
				break; \
			} \
		} \
	} while ( 0 )

// assertion / sanity check with an explanation line under the expression
#define assertMsg( exp, msg ) \
	do { \
		static bool s_ignore; \
		if ( !( exp ) && !s_ignore ) { \
			switch ( MyAssertHandler( va( "%s\n\t%s", #exp, msg ), __FILE__, __LINE__, 0, 1 ) ) { \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_ignore = true; \
				break; \
			} \
		} \
	} while ( 0 )

#define sanityCheckMsg( exp, msg ) \
	do { \
		static bool s_ignore; \
		if ( !( exp ) && !s_ignore ) { \
			switch ( MyAssertHandler( va( "%s\n\t%s", #exp, msg ), __FILE__, __LINE__, 1, 1 ) ) { \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_ignore = true; \
				break; \
			} \
		} \
	} while ( 0 )

// assertion that also prints the value of an integer expression
#define assertWithInt( exp, value ) \
	do { \
		static bool s_ignore; \
		if ( !( exp ) && !s_ignore ) { \
			switch ( MyAssertHandler( va( "%s\n\t(" #value ") = %i", "(" #exp ")", value ), __FILE__, __LINE__, 0, 1 ) ) { \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_ignore = true; \
				break; \
			} \
		} \
	} while ( 0 )

// sanity check that also prints the value of an integer expression
#define sanityCheckWithInt( exp, value ) \
	do { \
		static bool s_ignore; \
		if ( !( exp ) && !s_ignore ) { \
			switch ( MyAssertHandler( va( "%s\n\t(" #value ") = %i", "(" #exp ")", value ), __FILE__, __LINE__, 1, 1 ) ) { \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_ignore = true; \
				break; \
			} \
		} \
	} while ( 0 )

#endif
