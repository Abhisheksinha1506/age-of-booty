#include "stdafx.h"
#include "Convert.h"

namespace Convert
{
	byte ToByte( const char* str )
	{
		int b = ToInt(str);
		ASSERT(b >= 0 && b <= 255);
		if (b < 0) b = 0;
		if (b > 255) b = 255;
		return byte(b);
	}

	// Converts a string to an integer.
	// "0x" means hex and leading "0" means octal.
	int ToInt( const char* str )
	{
		// TODO: Do we want leading 0's to imply octal?  (strtol does)
		char *endptr;

		int value = 0;

		if ((str[0] == '0') && (tolower(str[1]) == 'x'))
		{
			// passed in string starts with "0x", allow integer overrun
			value = strtoul( str, &endptr, 0 );
		}
		else
		{
			// passed in string isn't hex, so treat it like a normal int
			value = strtol( str, &endptr, 0 );
		}

		// TODO: Handle bad strings passed in?
		assert( endptr != str );

		return value;
	}

	unsigned ToUnsigned( const char* str )
	{
		// TODO: Do we want leading 0's to imply octal?  (strtol does)
		char *endptr;
		unsigned value = strtoul( str, &endptr, 0 );

		// TODO: Handle bad strings passed in?
		assert( endptr != str );

		return value;
	}

	// Converts a string to a float.
	float ToFloat( const char* str )
	{
		char *endptr;
		double value = strtod( str, &endptr );

		// TODO: Handle bad strings passed in?
		assert( endptr != str );

		return (float)value;
	}

	struct Boolean { bool state; const char* string; };
	static Boolean Bools [] =
	{
		true, "1",		false, "0",
		true, "true",	false, "false",
		true, "on",		false, "off",
		true, "yes",	false, "no",
	};

	bool ToBoolean( const char* arg )
	{
		ASSERT(arg[0] != ' '); // no whitespace allowed
		for (int i=0; i<countof(Bools); ++i)
		{
			if (stricmp(arg,Bools[i].string)==0)
			{
				return Bools[i].state;
			}
		}
		ERROR("Invalid boolean value = %s", arg);
		return false;
	}
};