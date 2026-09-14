#pragma once

typedef unsigned char byte;

//-----------------------------------------------------------------------------

class BinaryData
{
public:

	void Clear()
	{
		m_data.clear();
	}

	const void* Buffer() const
	{
		if (!m_data.empty())
		{
			return &m_data[0];
		}
		return NULL;
	}

	unsigned Size() const
	{
		return (unsigned)m_data.size();
	}

	void Add(const void* data, int dataSize)
	{
		const byte* ptr = (const byte*)data;
		m_data.reserve( m_data.size() + dataSize );
		for (int i=0; i<dataSize; ++i)
		{
			m_data.push_back( ptr[i] );
		}
	}

protected:

	std::vector< byte > m_data;
};

//-----------------------------------------------------------------------------

#define STORE_BIG16(data,value) \
	data[0] = (value) >> 8; \
	data[1] = (value) & 255;

#define STORE_BIG32(data,value) \
	data[0] = (value) >> 24; \
	data[1] = (value) >> 16; \
	data[2] = (value) >> 8; \
	data[3] = (value) & 255;

#define STORE_LITTLE16(data,value) \
	data[0] = (value) & 255; \
	data[1] = (value) >> 8;

#define STORE_LITTLE32(data,value) \
	data[0] = (value) & 255; \
	data[1] = (value) >> 8; \
	data[2] = (value) >> 16; \
	data[3] = (value) >> 24;


//-----------------------------------------------------------------------------

#define LOAD_LITTLE16(data) (data[0] | (data[1] << 8))
#define LOAD_LITTLE32(data) (data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24))
//  0x1234 => 34 12
//  0x12345678 => 78 56 34 12

#define LOAD_BIG16(data) (data[1] | (data[0] << 8))
#define LOAD_BIG32(data) (data[3] | (data[2] << 8) | (data[1] << 16) | (data[2] << 24))
//  0x1234 => 12 34
//  0x12345678 => 12 34 56 78

//-----------------------------------------------------------------------------
