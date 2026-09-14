#pragma once

// Auto-generated header file from text resource (.resx) file
#include "strings.h" // list of IDS_XYZ id-strings

namespace StringTable
{
	typedef DWORD Id; // IDS_VALUE from resource header

	bool IsReady();
	bool Startup();
	void Shutdown();

	// return INVALID_STRING_ID for error messages
	const WCHAR* GetInvalidString();

	// returns (true) if Id is valid and result pointer is set
	bool FindString(Id index, const WCHAR*& result);

	// Always returns a displayable string
	// looks up text in string table by IDS index
	// returns INVALID_STRING_ID if (index) is not defined
	const WCHAR* Lookup(Id index);

	const WCHAR* LookupId(const char* id, bool allowNull=false);

	void WideStringCopy(WCHAR* buffer, unsigned bufferChars, const char* src);
};

//-----------------------------------------------------------------------------
// StringTable gets loaded once and never unloaded...
// so it is safe to hold onto pointers to these strings.
//-----------------------------------------------------------------------------

class StringTablePointer
{
public:

	StringTablePointer()
	{
		m_pointer = StringTable::GetInvalidString();
	}

	const WCHAR* c_str() const
	{
		return m_pointer;
	}

	operator const WCHAR* () const
	{
		return m_pointer;
	}

	// lookup string by IDS label
	void SetId(const char* ids)
	{
		m_pointer = StringTable::LookupId( ids );
	}

private:

	const WCHAR* m_pointer;
};
