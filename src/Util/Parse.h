#pragma once

#include <vector>

#if defined(_WIN32)
#define RUNTIME_TEXT_PARSER_ENABLED
#endif //XBOXAPI

namespace Parse
{
	typedef std::vector<const char*> StrList;

	StrList Split (char* line, int length, const char* spaces);

	void Replace(char* text, char old, char newValue);
};

/* ---------- public prototypes */

#if defined(RUNTIME_TEXT_PARSER_ENABLED)

// buffer == string to run through the parser
// bufferSize == maximum # of characters (not bytes) in buffer, including terminating null character
// returns: buffer
WCHAR *ParseInterfaceText(WCHAR *buffer, long bufferSize);

#endif //RUNTIME_TEXT_PARSER_ENABLED
