/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// parse_inline.h - a small C++ wrapper around the Parse state (member m_info; the assert texts name it).

#ifndef PARSE_INLINE_H
#define PARSE_INLINE_H

class Parser
{
public:

	/*
	=============
	Parser::Parser
	=============
	*/
	Parser() { Parse_Init( &m_info ); }

	/*
	=============
	Parser::~Parser
	=============
	*/
	~Parser() { Parse_Shutdown( &m_info ); }

	void SetName( const char *name );
	void Rewind();
	int GetToken( Token *token );
	void ErrorExpected( const char *expected, const char *found );

	Parse m_info;
};

/*
=============
Parser::SetName
=============
*/
#line 21
inline void Parser::SetName( const char *name )
{
	assert( m_info.nesting == 0 );
	m_info.name = name;
}

/*
=============
Parser::Rewind
=============
*/
#line 39
inline void Parser::Rewind()
{
	assert( m_info.nesting == 0 );
	assert( m_info.defineList == NULL );
	m_info.text = m_info.start;
	m_info.allowComments = true;
	m_info.expandDefines = true;
	m_info.evaluate = true;
	m_info.allowFunctions = true;
	m_info.allowConstants = true;
	m_info.allowEscapes = true;
	m_info.unget.text = NULL;
	m_info.status = 0;
	m_info.rawWords = false;
	m_info.useExceptions = 0;
}

/*
=============
Parser::GetToken
=============
*/
inline int Parser::GetToken( Token *token )
{
	return Parse_GetToken( &m_info, token, true );
}

/*
=============
Parser::ErrorExpected
=============
*/
inline void Parser::ErrorExpected( const char *expected, const char *found )
{
	Parse_ErrorExpected( &m_info, expected, found );
}

#endif
