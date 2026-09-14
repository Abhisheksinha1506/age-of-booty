#pragma once

//-----------------------------------------------------------------------------
// globally unique identifier for maps
// this needs to be the same on all remote machines
class MapId
{
protected:

	// Approximately CRC-64
	unsigned m_id[2];	// CRC[0] = header block and CRC[1] = entire file including header

public:

	static MapId Invalid;

	MapId()
	{
		m_id[0] = 0;
		m_id[1] = 0;
	}

	void Init( unsigned header, unsigned id )
	{
		m_id[0] = header;
		m_id[1] = id;
	}

	const char* ToString() const
	{
		static char buffer[32];
		sprintf(buffer, "0x%08X %0x%08X", m_id[0], m_id[1]);
		return buffer;
	}

	bool IsValid() const
	{
		return (m_id[0] != 0);
	}

	bool Equals(const MapId& other) const
	{
		return (m_id[0] == other.m_id[0]) && (m_id[1] == other.m_id[1]);
	}

	bool operator == (const MapId& b) const
	{
		return Equals(b);
	}

	bool operator!= (const MapId& b) const
	{
		return !Equals(b);
	}
};
