/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

/* Script token and matrix parsing. */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "assertive.h"
#include "../universal/q_parse.h"
#include "../universal/q_shared.h"

#line 35
#include "../shared/parse_session.h"

#include "../shared/error_codes.h"

extern "C" void Com_Error( int code, const char *fmt, ... );
void Com_Printf( const char *fmt, ... );


static const char *com_parseSeparators[] = {
	"+=", "-=", "*=", "/=", "&=", "|=",
	"++", "--", "&&", "||", "<=", ">=", "==", "!=",
	NULL
};

// Entry 0 is the base session, the others are pushed by Com_BeginParseSession.
static parseInfo_t parseInfo_stack[MAX_PARSE_SESSIONS] = {
	{ "", 1, false, true, false, false, true, "", "", 1, NULL, "" }
};
static parseInfo_t *parseInfo = parseInfo_stack;
static int parseInfo_level;

static const char *prevTokenPos = NULL;
static const char *lastTokenPos = NULL;


/*
===================
Com_BeginParseSession

Push a new parse session. The name is used in script messages.
===================
*/
void Com_BeginParseSession( const char *name ) {
	int i;

	if ( parseInfo_level == MAX_PARSE_SESSIONS - 1 ) {
		Com_Printf( "Already parsing:\n" );
		for ( i = 0; i < parseInfo_level; i++ ) {
			Com_Printf( "%i. %s\n", i, parseInfo_stack[i].filename );
		}
		Com_Error( ERR_FATAL, "Com_BeginParseSession: session overflow trying to parse %s\n", name );
	}
	parseInfo_level++;
	parseInfo = &parseInfo_stack[parseInfo_level];
	parseInfo->currentLine = 1;
	parseInfo->ungetReady = false;
	parseInfo->spaceDelimited = true;
	parseInfo->keepStringQuotes = false;
	parseInfo->csv = false;
	parseInfo->parseNegativeNumbers = false;
	parseInfo->errorPrefix = "";
	parseInfo->warningPrefix = "";
	parseInfo->ungetLineSave = 0;
	parseInfo->ungetTokenSave = 0;
	I_strncpyz( parseInfo->filename, name, sizeof( parseInfo->filename ) );
}

/*
===================
Com_EndParseSession

Pop the current parse session.
===================
*/
void Com_EndParseSession( void ) {
	if ( !parseInfo_level ) {
		Com_Error( ERR_FATAL, "Com_EndParseSession: session underflow" );
	}
	parseInfo_level--;
	parseInfo = &parseInfo_stack[parseInfo_level];
}

/*
=============
Com_ResetParseSessions

Drop back to the base parse session, for example after an error.
=============
*/
void Com_ResetParseSessions( void ) {
	parseInfo_level = 0;
	parseInfo = parseInfo_stack;
}

/*
=============
Com_SetSpaceDelimited

Tokens end at white space only when enabled.
=============
*/
void Com_SetSpaceDelimited( bool enabled ) {
	parseInfo->spaceDelimited = enabled;
}

/*
=============
Com_SetKeepStringQuotes

Keep the quote characters around quoted tokens when enabled.
=============
*/
void Com_SetKeepStringQuotes( bool enabled ) {
	parseInfo->keepStringQuotes = enabled;
}

/*
=============
Com_SetCSV

Parse comma separated values instead of free form tokens.
=============
*/
void Com_SetCSV( int enabled ) {
	parseInfo->csv = enabled;
}

/*
=============
Com_SetParseNegativeNumbers

Treat a leading minus sign as part of a number.
=============
*/
void Com_SetParseNegativeNumbers( bool enabled ) {
	parseInfo->parseNegativeNumbers = enabled;
}

/*
===================
Com_GetCurrentParseLine

Line number the current session is parsing.
===================
*/
int Com_GetCurrentParseLine( void ) {
	return parseInfo->currentLine;
}

/*
=============
Com_SetScriptErrorPrefix

Text printed in front of script errors.
=============
*/
void Com_SetScriptErrorPrefix( const char *prefix ) {
	assert( prefix );
	parseInfo->errorPrefix = prefix;
}

/*
=============
Com_SetScriptWarningPrefix

Text printed in front of script warnings.
=============
*/
void Com_SetScriptWarningPrefix( const char *prefix ) {
	assert( prefix );
	parseInfo->warningPrefix = prefix;
}

/*
===================
Com_ScriptError

Prints the script name and line number in the message
===================
*/
void Com_ScriptError( const char *fmt, ... ) {
	va_list argptr;
	char string[32000];

	va_start( argptr, fmt );
	vsprintf( string, fmt, argptr );
	va_end( argptr );
	Com_Error( ERR_DROP, "%sFile %s, line %i: %s", parseInfo->errorPrefix, parseInfo->filename, parseInfo->currentLine, string );
}

/*
=============
Com_ScriptWarning
=============
*/
void Com_ScriptWarning( const char *fmt, ... ) {
	va_list argptr;
	char string[32000];

	va_start( argptr, fmt );
	vsprintf( string, fmt, argptr );
	va_end( argptr );

	Com_Printf( "%sFile %s, line %i: %s", parseInfo->warningPrefix, parseInfo->filename, parseInfo->currentLine, string );
}

/*
===================
Com_UngetToken

Calling this will make the next Com_Parse return
the current token instead of advancing the pointer
===================
*/
void Com_UngetToken( void ) {
	if ( parseInfo->ungetReady ) {
		Com_ScriptError( "UngetToken called twice" );
	}
	parseInfo->ungetReady = true;
	lastTokenPos = prevTokenPos;
}

/*
=============
Com_ParseSetMark

Remember the parse position so it can be restored later.
=============
*/
void Com_ParseSetMark( const char **text, parseMark_t *mark ) {
	assert( text );
	assert( mark );
	mark->currentLine = parseInfo->currentLine;
	mark->data = *text;
	mark->ungetReady = parseInfo->ungetReady;
	mark->ungetLineSave = parseInfo->ungetLineSave;
	mark->ungetTokenSave = parseInfo->ungetTokenSave;
}

/*
=============
Com_ParseReturnToMark

Go back to a position saved by Com_ParseSetMark.
=============
*/
void Com_ParseReturnToMark( const char **text, const parseMark_t *mark ) {
	assert( text );
	assert( mark );
	parseInfo->currentLine = mark->currentLine;
	*text = mark->data;
	parseInfo->ungetReady = mark->ungetReady;
	parseInfo->ungetLineSave = mark->ungetLineSave;
	parseInfo->ungetTokenSave = mark->ungetTokenSave;
}

/*
==============
SkipWhitespace

Skip spaces and count line breaks. Return NULL at the end of the input.
==============
*/
static const char *SkipWhitespace( const char *data, int *hasNewLines ) {
	int c;
	parseInfo_t *pi;

	c = *data;
	if ( c > ' ' ) {
		return data;
	}
	pi = parseInfo;
	do {
		if ( !c ) {
			return NULL;
		}
		if ( c == '\n' ) {
			pi->currentLine++;
			*hasNewLines = 1;
		}
		c = *++data;
	} while ( c <= ' ' );
	return data;
}

/*
=============
Com_Compress

Strip comments from a string and return the new length.
=============
*/
int Com_Compress( char *data_p ) {
	char    *datai, *datao;
	char c;
	int size;

	size = 0;
	datao = datai = data_p;
	if ( datai ) {
		while ( ( c = *datai ) != 0 ) {
			if ( c == '\r' || c == '\n' ) {
				*datao++ = c;
				datai++;
				size++;
			} else if ( c == '/' && datai[1] == '/' ) {
				while ( *datai && *datai != '\n' ) {
					datai++;
				}
			} else if ( c == '/' && datai[1] == '*' ) {
				if ( *datai ) {
					while ( *datai && ( *datai != '*' || datai[1] != '/' ) ) {
						datai++;
					}
					if ( *datai ) {
						datai += 2;
					}
				}
			} else {
				*datao++ = c;
				datai++;
				size++;
			}
		}
	}
	*datao = 0;
	return size;
}

/*
=============
Com_GetLastTokenPos

Position of the last token returned by the parser.
=============
*/
const char *Com_GetLastTokenPos( void ) {
	return lastTokenPos;
}

/*
=============
Com_ParseCSV

Read one comma separated field.
=============
*/
static char *Com_ParseCSV( const char **data_p, int allowLineBreaks ) {
	parseInfo_t *pi;
	const char *data;
	unsigned len;
	char c;

	data = *data_p;
	len = 0;
	pi = parseInfo;
	pi->token[0] = 0;

	if ( !allowLineBreaks ) {
		c = *data;
		if ( c == '\r' || c == '\n' ) {
			return pi->token;
		}
	} else {
		while ( ( c = *data ) == '\r' || c == '\n' ) {
			data++;
		}
	}

	prevTokenPos = lastTokenPos;
	lastTokenPos = data;

	while ( *data && *data != ',' && *data != '\n' ) {
		c = *data;
		if ( c == '\r' ) {
			data++;
		} else if ( c != '"' ) {
			if ( len < MAX_TOKEN_CHARS - 1 ) {
				pi->token[len] = c;
				len++;
			}
			data++;
		} else {
			data++;
			for ( ;; ) {
				c = *data;
				if ( c == '"' ) {
					if ( data[1] != '"' ) {
						data++;
						break;
					}
					if ( len < MAX_TOKEN_CHARS - 1 ) {
						pi->token[len] = '"';
						len++;
					}
					data += 2;
				} else {
					if ( len < MAX_TOKEN_CHARS - 1 ) {
						pi->token[len] = c;
						len++;
					}
					data++;
				}
			}
		}
	}

	if ( *data ) {
		if ( *data != '\n' ) {
			data++;
		}
		*data_p = data;
	} else {
		*data_p = NULL;
	}

	pi->token[len] = 0;
	return pi->token;
}

/*
==============
Com_ParseExt

Parse a token out of a string. Return an empty string at end of input,
or at a line break when allowLineBreaks is zero.
==============
*/
#line 483
char *Com_ParseExt( const char **data_p, int allowLineBreaks ) {
	char c;
	int len;
	int hasNewLines = 0;
	const char *data;

	assert( data_p );
	data = *data_p;
	len = 0;
	parseInfo->token[0] = 0;

	if ( !data ) {
		*data_p = NULL;
		return parseInfo->token;
	}

	parseInfo->ungetLineSave = parseInfo->currentLine;
	parseInfo->ungetTokenSave = *data_p;

	if ( parseInfo->csv ) {
		return Com_ParseCSV( data_p, allowLineBreaks );
	}

	while ( 1 ) {
		data = SkipWhitespace( data, &hasNewLines );
		if ( !data ) {
			*data_p = NULL;
			return parseInfo->token;
		}
		if ( hasNewLines && !allowLineBreaks ) {
			return parseInfo->token;
		}
		c = *data;
		if ( c == '/' && data[1] == '/' ) {
			while ( *data && *data != '\n' ) {
				data++;
			}
			continue;
		}
		if ( c == '/' && data[1] == '*' ) {
			while ( *data && ( *data != '*' || data[1] != '/' ) ) {
				if ( *data == '\n' ) {
					parseInfo->currentLine++;
				}
				data++;
			}
			if ( *data ) {
				data += 2;
			}
			continue;
		}
		break;
	}

	prevTokenPos = lastTokenPos;
	lastTokenPos = data;

	if ( c == '\"' ) {
		if ( parseInfo->keepStringQuotes ) {
			parseInfo->token[len++] = '\"';
		}
		data++;
		while ( 1 ) {
			c = *data++;
			if ( c == '\\' && ( *data == '\"' || *data == '\\' ) ) {
				c = *data++;
			} else if ( c == '\"' || !c ) {
				break;
			} else if ( *data == '\n' ) {
				parseInfo->currentLine++;
			}
			if ( len < MAX_TOKEN_CHARS - 1 ) {
				parseInfo->token[len++] = c;
			}
		}
		if ( parseInfo->keepStringQuotes ) {
			parseInfo->token[len++] = '\"';
		}
		parseInfo->token[len] = 0;
		*data_p = data;
		return parseInfo->token;
	}

	if ( parseInfo->spaceDelimited ) {
		do {
			if ( len < MAX_TOKEN_CHARS - 1 ) {
				parseInfo->token[len] = c;
				len++;
			}
			data++;
			c = *data;
		} while ( c > ' ' );

		if ( len == MAX_TOKEN_CHARS ) {
			len = 0;
		}
		parseInfo->token[len] = 0;
		*data_p = data;
		return parseInfo->token;
	}

	if ( ( c >= '0' && c <= '9' ) ||
		 ( parseInfo->parseNegativeNumbers && c == '-' && data[1] >= '0' && data[1] <= '9' ) ||
		 ( c == '.' && data[1] >= '0' && data[1] <= '9' ) ) {
		do {
			if ( len < MAX_TOKEN_CHARS - 1 ) {
				parseInfo->token[len] = c;
				len++;
			}
			data++;
			c = *data;
		} while ( ( c >= '0' && c <= '9' ) || c == '.' );

		if ( c == 'e' || c == 'E' ) {
			if ( len < MAX_TOKEN_CHARS - 1 ) {
				parseInfo->token[len] = c;
				len++;
			}
			data++;
			c = *data;
			if ( c == '-' || c == '+' ) {
				if ( len < MAX_TOKEN_CHARS - 1 ) {
					parseInfo->token[len] = c;
					len++;
				}
				data++;
				c = *data;
			}
			do {
				if ( len < MAX_TOKEN_CHARS - 1 ) {
					parseInfo->token[len] = c;
					len++;
				}
				data++;
				c = *data;
			} while ( c >= '0' && c <= '9' );
		}
	} else if ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) ||
				c == '_' || c == '/' || c == '\\' ) {
		do {
			if ( len < MAX_TOKEN_CHARS - 1 ) {
				parseInfo->token[len] = c;
				len++;
			}
			data++;
			c = *data;
		} while ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) ||
				  c == '_' || ( c >= '0' && c <= '9' ) );
	} else {
		const char **sep = com_parseSeparators;
		for ( ; *sep; sep++ ) {
			int seplen = I_strlen( *sep );
			int i;
			for ( i = 0; i < seplen; i++ ) {
				if ( data[i] != ( *sep )[i] ) {
					break;
				}
			}
			if ( i == seplen ) {
				memcpy( parseInfo->token, *sep, seplen );
				parseInfo->token[seplen] = 0;
				*data_p = data + seplen;
				return parseInfo->token;
			}
		}
		parseInfo->token[0] = *data;
		parseInfo->token[1] = 0;
		*data_p = data + 1;
		return parseInfo->token;
	}

	if ( len == MAX_TOKEN_CHARS ) {
		len = 0;
	}
	parseInfo->token[len] = 0;
	*data_p = data;
	return parseInfo->token;
}

/*
===================
Com_Parse
===================
*/
const char *Com_Parse( const char **data_p ) {
	if ( parseInfo->ungetReady ) {
		parseInfo->ungetReady = false;
		*data_p = parseInfo->ungetTokenSave;
		parseInfo->currentLine = parseInfo->ungetLineSave;
	}
	return Com_ParseExt( data_p, 1 );
}

/*
===================
Com_ParseOnLine
===================
*/
const char *Com_ParseOnLine( const char **data_p ) {
	if ( parseInfo->ungetReady ) {
		parseInfo->ungetReady = false;
		if ( !parseInfo->spaceDelimited ) {
			return parseInfo->token;
		}
		*data_p = parseInfo->ungetTokenSave;
		parseInfo->currentLine = parseInfo->ungetLineSave;
	}
	return Com_ParseExt( data_p, 0 );
}

/*
==================
Com_MatchToken
==================
*/
void Com_MatchToken( const char **data_p, const char *match, int warn ) {
	const char *token;

	token = Com_Parse( data_p );

	if ( strcmp( token, match ) ) {
		if ( warn ) {
			Com_ScriptWarning( "MatchToken: %s != %s", token, match );
		} else {
			Com_ScriptError( "MatchToken: %s != %s", token, match );
		}
	}
}

/*
=================
Com_SkipBracedSection

The next token should be an open brace.
Skips until a matching close brace is found.
Internal brace depths are properly skipped.
=================
*/
const int Com_SkipBracedSection( const char **data_p, int startDepth ) {
	int found = 0;
	int depth = 0;

	do {
		const char *token = Com_Parse( data_p );
		if ( !token[1] ) {
			if ( token[0] == '{' ) {
				if ( depth == startDepth ) found = 1;
				else depth++;
			} else if ( token[0] == '}' ) depth--;
		}
	} while ( depth && *data_p );
	return found;
}

/*
=================
Com_SkipRestOfLine
=================
*/
void Com_SkipRestOfLine( const char **data_p ) {
    const char *p;
    int c;

    p = *data_p;
    if ( !p ) {
        return;
    }
    while ( ( c = *p ) != 0 ) {
        p++;
        if ( c == '\n' ) {
            parseInfo->currentLine++;
            break;
        }
    }
    *data_p = p;
}

/*
=============
Com_GetArgCountOnLine
=============

Dead-code reconstruction (not original source). The game map names this routine. The map converter uses the same parser to count tokens without consuming the caller’s position.
*/
int Com_GetArgCountOnLine( const char **data_p ) {
	int count;
	const char *token;
	parseMark_t mark;

	Com_ParseSetMark( data_p, &mark );
	for ( count = 0; ; count++ ) {
		token = Com_ParseOnLine( data_p );
		if ( !*token ) {
			break;
		}
	}
	Com_ParseReturnToMark( data_p, &mark );
	return count;
}

/*
====================
Com_ParseRestOfLine
====================
*/
const char *Com_ParseRestOfLine( const char **data_p ) {
	static char com_lineBuffer[MAX_TOKEN_CHARS];
	const char *token;

	com_lineBuffer[0] = 0;
	while ( 1 ) {
		token = Com_ParseOnLine( data_p );
		if ( !token[0] ) {
			return com_lineBuffer;
		}

		if ( com_lineBuffer[0] ) {
			I_strncat( com_lineBuffer, sizeof( com_lineBuffer ), " " );
		}
		I_strncat( com_lineBuffer, sizeof( com_lineBuffer ), token );
	}
}

/*
=============
Com_ParseFloat
=============
*/
float Com_ParseFloat( const char **data_p ) {
	const char *token;

	token = Com_Parse( data_p );
	if ( !*token ) {
		return 0;
	}
	return atof( token );
}

/*
=============
Com_ParseFloatOnLine
=============

Dead-code reconstruction (not original source). The game map names this routine. The map converter uses the same parser to read a floating-point argument.
*/
float Com_ParseFloatOnLine( const char **buf_p ) {
	return atof( Com_ParseOnLine( buf_p ) );
}

/*
=============
Com_ParseInt
=============
*/
int Com_ParseInt( const char **data_p ) {
	const char *token;

	token = Com_Parse( data_p );
	if ( !*token ) {
		return 0;
	}
	return atoi( token );
}

/*
=============
Com_ParseIntOnLine
=============

Dead-code reconstruction (not original source). The game map names this routine. The map converter uses the same parser to read an integer argument.
*/
int Com_ParseIntOnLine( const char **buf_p ) {
	return atoi( Com_ParseOnLine( buf_p ) );
}

/*
=============
Com_Parse1DMatrix
=============
*/
void Com_Parse1DMatrix( const char **data_p, int x, float *m ) {
	const char *token;
	int		i;

	Com_MatchToken( data_p, "(", 0 );

	for (i = 0 ; i < x ; i++) {
		token = Com_Parse(data_p);
		m[i] = atof(token);
	}

	Com_MatchToken( data_p, ")", 0 );
}

/*
=============
Com_Parse2DMatrix
=============
*/
void Com_Parse2DMatrix( const char **data_p, int y, int x, float *m ) {
	int		i;

	Com_MatchToken( data_p, "(", 0 );

	for (i = 0 ; i < y ; i++) {
		Com_Parse1DMatrix (data_p, x, m + i * x);
	}

	Com_MatchToken( data_p, ")", 0 );
}

/*
=============
Com_Parse3DMatrix
=============
*/
void Com_Parse3DMatrix( const char **data_p, int z, int y, int x, float *m ) {
	int		i;

	Com_MatchToken( data_p, "(", 0 );

	for (i = 0 ; i < z ; i++) {
		Com_Parse2DMatrix (data_p, y, x, m + i * x*y);
	}

	Com_MatchToken( data_p, ")", 0 );
}

// Dead-code reconstruction (not original source). The game and map tools place this word beside parser state. Its zero initialization places it after the token pointers.
int marker_q_parse = 0;
