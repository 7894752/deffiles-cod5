/* Converter exception types. */
#ifndef MATERIAL_EXCEPTIONS_H
#define MATERIAL_EXCEPTIONS_H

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

class ParseNoLeftBraceException : public ParseException
{
public:
	/*
	=============
	ParseNoLeftBraceException::ParseNoLeftBraceException
	=============
	*/
	ParseNoLeftBraceException( const char *msg ) : ParseException( msg ) {}
};

class ParseNoRightBraceException : public ParseException
{
public:
	/*
	=============
	ParseNoRightBraceException::ParseNoRightBraceException
	=============
	*/
	ParseNoRightBraceException( const char *msg ) : ParseException( msg ) {}
};

class ParseBraceNestingException : public ParseException
{
public:
	/*
	=============
	ParseBraceNestingException::ParseBraceNestingException
	=============
	*/
	ParseBraceNestingException( const char *msg ) : ParseException( msg ) {}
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

#endif
