#pragma once

class Gamertag
{
public:
	Gamertag()
	{
		m_gamertag[0] = 0;
	}
	operator const WCHAR*() const
	{
		return m_gamertag;
	}
	void Set(const char* szGamertag)
	{
		mbstowcs_s(NULL, m_gamertag, XUSER_NAME_SIZE, szGamertag, XUSER_NAME_SIZE);
		m_gamertag[XUSER_NAME_SIZE-1] = 0; // only 15 characters with null terminator
	}
	void Set(const WCHAR* text)
	{
		wcsncpy_s(m_gamertag, XUSER_NAME_SIZE, text, XUSER_NAME_SIZE-1);
		m_gamertag[XUSER_NAME_SIZE-1] = 0; // only 15 characters with null terminator
	}
private:
	WCHAR m_gamertag[XUSER_NAME_SIZE];
};
