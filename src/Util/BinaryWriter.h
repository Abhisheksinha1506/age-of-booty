#pragma once

#include "BinaryData.h"

//-----------------------------------------------------------------------------

// NOTE: this code uses Little Endian storage
// but safely accesses the values from any architecture.
// Map files currently require this format!

//-----------------------------------------------------------------------------

class BinaryWriter : public BinaryData
{
public:

	BinaryWriter()
	{
		m_data.reserve( 4096 );
	}

	const void* Buffer()
	{
		if (m_data.size() > 0)
		{
			return &m_data[0];
		}
		return NULL;
	}
	unsigned Size()
	{
		return (unsigned)m_data.size();
	}
	void Clear()
	{
		m_data.clear();
	}

	void Put( const void* ptr, unsigned size)
	{
		const byte* b = (const byte*)ptr;
		for (unsigned i=0; i<size; ++i)
		{
			m_data.push_back( b[i] );
		}
	}
	void Put(byte value)
	{
		m_data.push_back( value );
	}
	void Put(unsigned short value)
	{
		byte data[2];
		STORE_LITTLE16(data, value);
		Put( data, sizeof(data) );
	}
	void Put(WCHAR value)
	{
		Put( (unsigned short)value );
	}
	void Put(unsigned int value)
	{
		byte data[4];
		STORE_LITTLE32(data, value);
		Put( data, sizeof(data) );
	}
};