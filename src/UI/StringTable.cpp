#include "stdafx.h"
#include "StringTable.h"

//-----------------------------------------------------------------------------

namespace StringTable
{
	HXUISTRINGTABLE m_handle = 0;

	bool IsReady()
	{
		return (m_handle != 0);
	}

	bool Startup()
	{
		assert(m_handle == 0);

		TickTimer ticks;
		ticks.Start();

		LPCWSTR local_string = NULL;
		DWORD lang = XGetLanguage();
		switch (lang)
		{
			default:	// fall through to default language (English)
			case XC_LANGUAGE_ENGLISH:	local_string = L"en-en";	break;
			case XC_LANGUAGE_GERMAN:	local_string = L"de-de";	break;
			case XC_LANGUAGE_FRENCH:	local_string = L"fr-fr";	break;
			case XC_LANGUAGE_SPANISH:	local_string = L"es-es";	break;
			case XC_LANGUAGE_ITALIAN:	local_string = L"it-it";	break;
		}

		XuiSetLocale(local_string);

		bool ok = false;
		// note: the locale affects the filename "Locale\en-en\strings.xus"
		XuiLoadStringTableFromFile(Xui.File("strings.xus"), &m_handle);
		if (m_handle != 0)
		{
			ok = true;
		}
		else
		{
			WARNING("Unable to load string table.\n");
			Global.DirtyDiscError();
		}

		ticks.Stop("Load StringTable");

		return ok;
	}

//-----------------------------------------------------------------------------

	const WCHAR* GetInvalidString()
	{
		static const WCHAR* invalid = NULL;
		if (invalid == NULL)
		{
			invalid = Lookup(INVALID_STRING_ID);
			ASSERT(invalid != NULL);
		}
		if (invalid != NULL)
		{
			return invalid;
		}
		return L"Invalid String!"; // Always return something.
	}

//-----------------------------------------------------------------------------

	bool FindString(Id index, const WCHAR*& result)
	{
		result = NULL;
		if (m_handle != 0)
		{
			const WCHAR* str = XuiLookupStringTableByIndex(m_handle,index);
			if (str != NULL)
			{
				result = str;
				return true;
			}
			return false;
		}
		WARNING("no string table loaded?");
		return false;
	}

//-----------------------------------------------------------------------------

	// this version always returns a displayable string
	const WCHAR* Lookup(Id index)
	{
		if (m_handle != 0)
		{
			const WCHAR* str = XuiLookupStringTableByIndex(m_handle,index);
			if (str != NULL)
			{
				return str;
			}
			WARNING("unknown string index? %d", index);
			return GetInvalidString();
		}
		WARNING("no string table loaded?");
		return L"No String Table"; // Not localized.
	}

//-----------------------------------------------------------------------------

	void WideStringCopy(WCHAR* buffer, unsigned bufferChars, const char* src)
	{
		// Todo: standard function to safely copy string to wide-string?
		unsigned len = 0;
		while (src[len] != 0 && len < bufferChars)
		{
			buffer[len] = src[len];
			++len;
		}
		buffer[len] = 0;
	}

//-----------------------------------------------------------------------------

#define MAX_IDS_LABEL 256

	const WCHAR* LookupId(const char* id, bool allowNull)
	{
		if (id == NULL || *id == 0)
		{
			WARNING("empty id string?");
			return allowNull ? NULL : GetInvalidString();
		}
		if (m_handle != 0)
		{
			String<MAX_IDS_LABEL> wide = id;
			const WCHAR* str = XuiLookupStringTable(m_handle,wide.c_str());
			if (str == NULL)
			{
				if (!allowNull)
				{
					WARNING("unknown string id? (%s)",id);
					return GetInvalidString();
				}
			}
			return str;
		}
		WARNING("no string table loaded?");
		return allowNull ? NULL : GetInvalidString();
	}
};
