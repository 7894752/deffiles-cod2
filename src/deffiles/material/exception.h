/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// exception.h - base class of the material compiler's exceptions (RTTI names: Exception, ParseException,
// ParseErrorException, ParseIncludeOverflowException, EvalException).

#ifndef EXCEPTION_H
#define EXCEPTION_H

class Exception
{
public:

	/*
	=============
	Exception::Exception
	=============
	*/
	Exception( const char *msg ) : m_msg( msg ) {}

	/*
	=============
	Exception::~Exception
	=============
	*/
	virtual ~Exception() {}

	const char *m_msg;
};

#endif
