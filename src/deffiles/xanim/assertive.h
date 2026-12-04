/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.


The assertion dialog can stop execution or suppress later reports from the same location.
===========================================================================
*/

#ifndef ASSERTIVE_H
#define ASSERTIVE_H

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

// Report a formatted message when the expression fails.
#define assertEx( exp, msg ) \
	do { \
		static bool s_ignore; \
		if ( !( exp ) && !s_ignore ) { \
			switch ( MyAssertHandler( ( msg ), __FILE__, __LINE__, 0, 1 ) ) { \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_ignore = true; \
				break; \
			} \
		} \
	} while ( 0 )

#define assertMsg( exp, msg ) assertEx( exp, va( "%s\n\t%s", #exp, msg ) )

#define assertWithFloat( exp, value ) assertEx( ( exp ), va( "%s\n\t(" #value ") = %g", #exp, value ) )

#define assertWithInt( exp, value ) assertEx( ( exp ), va( "%s\n\t(" #value ") = %i", "(" #exp ")", value ) )

// Report an assertion failure without testing an expression.
#define assertFail( msg ) \
	do { \
		static bool s_ignore; \
		if ( !s_ignore ) { \
			switch ( MyAssertHandler( ( msg ), __FILE__, __LINE__, 0, 1 ) ) { \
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
#define sanityCheckFail( msg ) \
	do { \
		static bool s_ignore; \
		if ( !s_ignore ) { \
			switch ( MyAssertHandler( ( msg ), __FILE__, __LINE__, 1, 1 ) ) { \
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
