/* Converter parser session and saved token position. */

#ifndef CONVERTER_PARSE_SESSION_H
#define CONVERTER_PARSE_SESSION_H

#define MAX_TOKEN_CHARS 1024
#define MAX_PARSE_SESSIONS 16

typedef struct parseInfo_t {
	char token[MAX_TOKEN_CHARS];
	int currentLine;
	bool ungetReady;
	bool spaceDelimited;
	bool keepStringQuotes;
	bool csv;
	bool parseNegativeNumbers;
	const char *errorPrefix;
	const char *warningPrefix;
	int ungetLineSave;
	const char *ungetTokenSave;
	const char *filename;
} parseInfo_t;

typedef struct parseMark_t {
	int currentLine;
	const char *data;
	bool ungetReady;
	int ungetLineSave;
	const char *ungetTokenSave;
} parseMark_t;

#endif
