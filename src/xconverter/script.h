/* Distributed under the terms in COPYING (GPL version 3 or later, with id Software's additional terms). */

#ifndef DEFFILES_SHARED_SCRIPT_H
#define DEFFILES_SHARED_SCRIPT_H

#include <string>
#include <string.h>
#include <windows.h>
#include "../shared/vc8/assertive.h"

struct scriptmarker_t {
    bool tokenready;
    int offset;
    int line;
    char token[256];
};

class Script {
    bool tokenready;
    std::string filename;
    char *script_p;
    char *end_p;
    int line;
    char token[256];
    bool releaseBuffer;
    char *buffer;
    int length;
public:

    /*
    =============
    Script::Close
    =============
    */
    void Close();

    /*
    =============
    Script::Reset
    =============
    */
    void Reset();
    const char *Filename();
    int GetLineNumber();
    // Dead-code reconstruction (not original source). Earlier converter parsers save the token, cursor, line and pending-token flag. RestorePosition reads the same fields.

    /*
    =============
    Script::MarkPosition
    =============
    */
    void MarkPosition(scriptmarker_t *mark) {
        assert(mark);

        mark->tokenready = tokenready;
        mark->offset = script_p - buffer;
        mark->line = line;
        strcpy(mark->token, token);
    }
    void RestorePosition(scriptmarker_t *mark);
    bool TokenAvailable(bool crossline);
    bool CommentAvailable(bool crossline);
    void UnGetToken();
    bool AtString(bool crossline);
    bool GetSpecific(const char *match);
    int LinesInFile();
    const char *Token();

    /*
    =============
    Script::SkipToEOL
    =============
    */
    bool SkipToEOL();

    /*
    =============
    Script::CommentAvailable
    =============
    */
    bool CommentAvailable();
    void Error(const char *fmt, ...);

    /*
    =============
    Script::CheckOverflow
    =============
    */
    void CheckOverflow();
    void SkipWhiteSpace(bool crossline);
    void SkipNonToken(bool crossline);
    char *GetLine(bool crossline);
    char *GetToken(bool crossline);
    char *GetString(bool crossline);
    ~Script();
    Script();
    void MatchToken(const char *match, bool crossline);
    int GetInteger(bool crossline);
    double GetDouble(bool crossline);
    float GetFloat(bool crossline);
    void GetVector(float *v, bool crossline);
    void Parse(char *data, int size, const char *name);
    void LoadFile(const char *name);
};

#endif
