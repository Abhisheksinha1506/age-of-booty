#pragma once

//-----------------------------------------------------------------------------
// simple wrapper for user/controller index
//-----------------------------------------------------------------------------

class UserIndex // aka controller index
{
public:
	UserIndex()
	{
		Clear();
	}
	bool IsValid() const
	{
		return (m_index != XUSER_INDEX_NONE);
	}
	void Clear()
	{
		m_index = XUSER_INDEX_NONE;
	}
	void Set(unsigned index)
	{
		if (index < XUSER_MAX_COUNT)
		{
			m_index = (BYTE)index;
		}
		else
		{
			ASSERT_MESSAGE(false,"invalid user index");
			m_index = XUSER_INDEX_NONE;
		}
	}
	operator BYTE () const
	{
		return m_index;
	}
	operator DWORD () const
	{
		return DWORD(m_index);
	}
	operator int () const
	{
		return int(m_index);
	}
	operator unsigned () const
	{
		return unsigned(m_index);
	}
private:
	BYTE m_index; // user or controller index
};
