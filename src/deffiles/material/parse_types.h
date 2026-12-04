/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// Types and declarations for the material template tokenizer (material.dll, September 2005).  Field and function names come from the
// assert texts where they speak (parse->nesting, parse->stack, parse->text, parse->unget, symbol->name/text,
// m_info.defineList, Parse_IsSymbolDefined, TOKEN_ERROR); the rest are reconstructed.

#ifndef PARSE_TYPES_H
#define PARSE_TYPES_H

#include "exception.h"

enum TokenType
{
	TOKEN_ERROR,
	TOKEN_EOF,

	TOKEN_SIN,
	TOKEN_COS,
	TOKEN_TAN,
	TOKEN_ASIN,
	TOKEN_ACOS,
	TOKEN_ATAN,
	TOKEN_FLOOR,
	TOKEN_CEIL,
	TOKEN_ROUND,
	TOKEN_SGN,
	TOKEN_ABS,
	TOKEN_SQRT,
	TOKEN_LN,
	TOKEN_EXP,
	TOKEN_IMAGE_WIDTH,
	TOKEN_IMAGE_HEIGHT,

	TOKEN_SCOPE,
	TOKEN_SEMICOLON,
	TOKEN_COLON,
	TOKEN_QUESTION,
	TOKEN_DOT,
	TOKEN_COMMA,
	TOKEN_ARROW,
	TOKEN_LBRACKET,
	TOKEN_RBRACKET,
	TOKEN_LPAREN,
	TOKEN_RPAREN,
	TOKEN_LBRACE,
	TOKEN_RBRACE,
	TOKEN_INCREMENT,
	TOKEN_DECREMENT,
	TOKEN_ADD,
	TOKEN_SUBTRACT,
	TOKEN_PLUS,
	TOKEN_NEGATE,
	TOKEN_MULTIPLY,
	TOKEN_DIVIDE,
	TOKEN_MODULUS,
	TOKEN_SHIFT_LEFT,
	TOKEN_SHIFT_RIGHT,
	TOKEN_ADD_ASSIGN,
	TOKEN_SUBTRACT_ASSIGN,
	TOKEN_MULTIPLY_ASSIGN,
	TOKEN_DIVIDE_ASSIGN,
	TOKEN_MODULUS_ASSIGN,
	TOKEN_SHIFT_LEFT_ASSIGN,
	TOKEN_SHIFT_RIGHT_ASSIGN,
	TOKEN_AND_ASSIGN,
	TOKEN_OR_ASSIGN,
	TOKEN_XOR_ASSIGN,
	TOKEN_BIT_NOT,
	TOKEN_BIT_AND,
	TOKEN_BIT_OR,
	TOKEN_BIT_XOR,
	TOKEN_LOGICAL_NOT,
	TOKEN_LOGICAL_AND,
	TOKEN_LOGICAL_OR,
	TOKEN_LOGICAL_XOR,
	TOKEN_ASSIGN,
	TOKEN_EQUAL,
	TOKEN_NOT_EQUAL,
	TOKEN_LESS,
	TOKEN_LESS_EQUAL,
	TOKEN_GREATER,
	TOKEN_GREATER_EQUAL,
	TOKEN_UNKNOWN_OPERATOR,

	TOKEN_CHARACTER,
	TOKEN_STRING,
	TOKEN_GENERIC,
	TOKEN_INTEGER,
	TOKEN_FLOAT,
	TOKEN_NAME,

	// token classes, only valid as an expected type
	TOKEN_ANY_FUNCTION,
	TOKEN_ANY_OPERATOR,
	TOKEN_ANY_NUMBER,

	TOKEN_TYPE_COUNT
};

#define TOKEN_FIRST_FUNCTION	TOKEN_SIN
#define TOKEN_FIRST_OPERATOR	TOKEN_SCOPE

struct Token
{
	int type;
	char *text;
	int len;
	int maxLen;
	bool atLineStart;
	union
	{
		int intValue;
		double floatValue;
	};
};

// a token with its own text buffer
template< int BUFFER_SIZE >
struct TokenBuffer : public Token
{
	char buffer[BUFFER_SIZE];

	/*
	=============
	TokenBuffer::TokenBuffer
	=============
	*/
	TokenBuffer() { text = buffer; maxLen = BUFFER_SIZE; }
};

struct ParseSymbol
{
	char *name;
	char *text;
	ParseSymbol *next;
};

struct Parse;

typedef void ( *ParseCallback )( Parse *parse );

struct ParseStackEntry
{
	const char *name;
	const char *start;
	const char *text;
	ParseCallback callback;
};

struct ParseUnget
{
	const char *text;
	bool atLineStart;
	int nesting;
};

#define MAX_PARSE_NESTING	8

struct Parse
{
	const char *name;
	const char *start;
	const char *text;
	bool atLineStart;
	ParseUnget unget;
	int nesting;
	ParseStackEntry stack[MAX_PARSE_NESTING];
	ParseSymbol *defineList;
	bool rawWords;
	bool allowComments;
	bool expandDefines;
	bool evaluate;
	bool allowFunctions;
	bool allowConstants;
	bool allowEscapes;
	int useExceptions;
	int status;
	char sourceName[256];
	int sourceLine;
};

class ParseException : public Exception
{
public:

	/*
	=============
	ParseException::ParseException
	=============
	*/
	ParseException( const char *msg ) : Exception( msg ) {}
};

class ParseErrorException : public ParseException
{
public:

	/*
	=============
	ParseErrorException::ParseErrorException
	=============
	*/
	ParseErrorException( const char *msg ) : ParseException( msg ) {}
};

class ParseIncludeOverflowException : public ParseException
{
public:

	/*
	=============
	ParseIncludeOverflowException::ParseIncludeOverflowException
	=============
	*/
	ParseIncludeOverflowException( const char *msg ) : ParseException( msg ) {}
};

bool Parse_PushText( Parse *parse, const char *name, const char *text, ParseCallback callback );
void Parse_PopText( Parse *parse );
bool Parse_IsSymbolDefined( Parse *parse, const char *name );
void Parse_DefineSymbol( Parse *parse, const char *name, const char *text );
void Parse_UndefineSymbol( Parse *parse, const char *name );
void Parse_UndefineAllSymbols( Parse *parse );
void Parse_SkipRestOfLine( Parse *parse );
void Parse_UngetToken( Parse *parse );
void Parse_Warning( Parse *parse, const char *msg );
void Parse_Error( Parse *parse, const char *msg );
void Parse_ErrorExpected( Parse *parse, const char *expected, const char *found );
void Parse_FatalError( Parse *parse, const char *msg );
void Parse_Init( Parse *parse );
void Parse_Shutdown( Parse *parse );
int Parse_GetToken( Parse *parse, Token *token, bool crossLines );
bool Parse_ExpectTokenType( Parse *parse, Token *token, int type );
bool Parse_ExpectName( Parse *parse, const char *match );
bool Parse_ReadInteger( Parse *parse, int *integer_out );
bool Parse_EvalInteger( Parse *parse, int *integer_out );
bool Parse_EvalNumber( Parse *parse, float *number_out );
bool Parse_ReadString( Parse *parse, Token *token );
bool Parse_ReadVector( Parse *parse, float *vector_out, int componentCount );

struct ParseKeyword
{
	const char *name;
	int ( *function )( Parse *parse, Token *token );
};

#endif
