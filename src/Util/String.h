#pragma once

// This class provides a safe way to work with fixed size WCHAR strings.
// Prevents overflow issues and guarantees the string is null terminated.

template <int Size> class String
{
protected:

	WCHAR m_string[Size];

public:

	String()
	{
		assert(Size > 0);
		m_string[0] = 0;
	}
	String(const char* init)
	{
		Set(init);
	}
	String(const WCHAR* init)
	{
		Set(init);
	}
	bool IsEmpty() const
	{
		return (m_string[0] == 0);
	}
	void Clear()
	{
		m_string[0] = 0;
	}
	const WCHAR* c_str() const
	{
		return m_string;
	}
	unsigned size() const
	{
		return Length();
	}
	operator const WCHAR*() const
	{
		return m_string;
	}
	void operator= (const WCHAR*init)
	{
		Set(init);
	}
	bool operator== (const String& string) const
	{
		bool equal = (wcsncmp(m_string, string, Size)==0);
		return equal;
	}
	bool Equals (const WCHAR* string) const
	{
		return (wcsncmp(m_string, string, Size) == 0);
	}
	void Set(const WCHAR* str)
	{
#if 0
		int i=0;
		while (i<(Size-1) && (str[i] != 0))
		{
			m_string[i] = str[i];
			i += 1;
		}
		m_string[i] = 0;
#else
		wcsncpy_s(m_string, Size, str, _TRUNCATE);
#endif
	}
	void Set(const char* src)
	{
		mbstowcs( m_string, src, Size-1 );
		m_string[Size-1] = 0;
	}
	void SetNumber(int num)
	{
		_itow_s(num, m_string, Size, 10);
	}
	int Length() const
	{
		for (int len=0; len<Size; ++len)
		{
			if (m_string[len] == 0)
			{
				return len;
			}
		}

		ERROR("string not terminated?\n");
		const_cast<WCHAR*>(m_string)[Size-1] = 0;
		return Size-1;
	}
	void Append(const WCHAR* str)
	{
		int i = Length();
		const WCHAR* ptr = str;
		while (i<Size && (*ptr != 0))
		{
			m_string[i] = *ptr;
			i += 1;
			ptr += 1;
		}
		m_string[i] = 0;
	}
	void Append(const char* str)
	{
		String<Size> tmp;
		tmp.Set(str);
		Append( (const WCHAR*)tmp );
	}
};

//-----------------------------------------------------------------------------

// Copy src-string to limited size dst-string
// Always write null terminator to (dst) string
inline void StringCopy(WCHAR* dst, int dstChars, const WCHAR* src, int srcChars)
{
	assert(src && dst && dstChars > 0);
	if (dstChars > 0)
	{
		int i = 0;
		int end = dstChars-1;
		if (srcChars >= 0 && srcChars < end)
		{
			end = srcChars;
		}
		for (; (i < end) && (src[i]!=0); ++i)
		{
			dst[i] = src[i];
		}
		dst[i] = 0;
	}
}

// Copy char-string to wide-string
inline void StringCopy(WCHAR* dst, int dstChars, const char* src, int srcChars)
{
	assert(src && dst && dstChars > 0);
	if (dstChars > 0)
	{
		int i = 0;
		int end = dstChars-1;
		if (srcChars >= 0 && srcChars < end)
		{
			end = srcChars;
		}
		for (; (i < end) && (src[i]!=0); ++i)
		{
			dst[i] = src[i];
		}
		dst[i] = 0;
	}
}

// Copy from src-string until null terminator or dstChars
inline void StringCopy(WCHAR* dst, int dstChars, const WCHAR* src)
{
	assert(src && dst && dstChars > 0);
	if (dstChars > 0)
	{
		int i = 0;
		int end = dstChars-1;
		for (; (i < end) && (src[i]!=0); ++i)
		{
			dst[i] = src[i];
		}
		dst[i] = 0;
	}
}

//-----------------------------------------------------------------------------

template <int Size> struct CharString
{
public:
	CharString()
	{
		m_string[0] = 0;
	}
	CharString(const char* text)
	{
		Set(text);
	}
	bool IsEmpty() const
	{
		return (m_string[0] == 0);
	}
	void Clear()
	{
		m_string[0] = 0;
	}
	inline void Set(const char* text)
	{
		strncpy_s(m_string, Size, text, _TRUNCATE);
	}
	inline void operator= (const char* text)
	{
		Set(text);
	}
	inline operator const char* () const
	{
		return m_string;
	}
	const char* c_str() const
	{
		return m_string;
	}
	char* UnsafePointer()
	{
		return m_string; // allow caller to modify the string?
	}
	void Append(const char* text)
	{
		strncat_s(m_string, Size, text, _TRUNCATE);
	}
protected:
	char m_string[Size];
};

/* ---------- prototypes */

WCHAR *InterfaceStringBuildFromBuffer(WCHAR *dest, long destSize, const WCHAR *source);
WCHAR *InterfaceStringBuildFromId(WCHAR *dest, long destSize, unsigned long stringId);

// buffer == string to search & modify
// bufferSize == maximum # of characters (not bytes) in buffer, including terminating null character
// searchString == the string to search for
// replaceString == the string that should replace all instances of searchString
// returns: the # of occurrences replaced
long StringSearchAndReplace(WCHAR *buffer, long bufferSize, const WCHAR *searchString, const WCHAR *replaceString);

// secure formatted string printing
long wsnzprintf(WCHAR *buffer, size_t count, const WCHAR *format, ...);

// Wide char version of strcmp
int wstrcmp( const WCHAR* str1, const WCHAR* str2 );

inline bool StartsWith (const char* string, const char* prefix)
{
	int prefixLength = strlen(prefix);
	return strnicmp( string, prefix, prefixLength ) == 0;
}
