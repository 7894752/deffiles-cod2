/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Formatted console output for converter diagnostics.
===========================================================================
*/

#include <stdio.h>
#include <stdarg.h>

#include "com_shared.h"

/*
=============
Com_Printf
=============
*/
void Com_Printf( const char *format, ... ) {
	va_list argptr;

	va_start( argptr, format );
	vprintf( format, argptr );
	va_end( argptr );
}
