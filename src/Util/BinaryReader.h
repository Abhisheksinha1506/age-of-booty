#pragma once

#include "BinaryData.h"

//-----------------------------------------------------------------------------

// NOTE: this code uses Big-Endian storage
// but safely accesses the values from any architecture.
// Map files currently require this format!

class BinaryReader : public BinaryData
{
protected:

	// read position in data block
	unsigned m_offset;

public:

	BinaryReader()
	{
		m_offset = 0;
	}
	~BinaryReader()
	{
	}

	// return (true) if end of file
	bool IsEOF() const
	{
		return (m_offset >= m_data.size());
	}

	void Add(const void* data, int dataSize)
	{
		if (data != NULL && dataSize > 0)
		{
			const byte* ptr = (const byte*)data;
			m_data.reserve( m_data.size() + dataSize );
			for (int i=0; i<dataSize; ++i)
			{
				m_data.push_back( ptr[i] );
			}
		}
	}

	const void* Buffer() const
	{
		return &m_data[0];
	}
	unsigned Size() const
	{
		return (unsigned)m_data.size();
	}

	unsigned Offset() const
	{
		return m_offset;
	}

	bool HasBytes (unsigned num) const
	{
		return (m_offset + num) <= m_data.size();
	}

	void Seek(unsigned pos)
	{
		bool ok = (pos <= m_data.size());
		assert(ok);
		m_offset = ok ? pos : m_data.size();
	}
	void Rewind (unsigned bytes)
	{
		bool ok = (m_offset >= bytes);
		assert(ok);
		m_offset = (ok) ? (m_offset-bytes) : 0;
	}

	void Skip( unsigned size )
	{
		unsigned next = m_offset + size;
		bool ok = (next <= m_data.size());
		assert(ok);
		m_offset = ok ? next : m_data.size();
	}

	byte GetByte()
	{
		if (m_offset+1 > m_data.size())
		{
			assert( false );
			return 0;
		}
		byte result = m_data[ m_offset ];
		m_offset += 1;
		return result;
	}

	unsigned short Get16()
	{
		if (m_offset+2 > m_data.size())
		{
			assert( false );
			return 0;
		}
		byte* ptr = &m_data[m_offset];
		m_offset += 2;
		unsigned short result = LOAD_LITTLE16(ptr);
		return result;
	}

	unsigned Get32()
	{
		if (m_offset+4 > m_data.size())
		{
			assert( false );
			return 0;
		}
		byte* ptr = &m_data[m_offset];
		m_offset += 4;
		unsigned result = LOAD_LITTLE32(ptr);
		return result;
	}

	static void Fixup(unsigned* memory)
	{
		byte* ptr = (byte*)memory;
		unsigned result = LOAD_LITTLE32(ptr); // load file format
		memory[0] = result; // store native format
	}
	static void Fixup(unsigned* memory, unsigned count)
	{
		for (unsigned i=0; i<count; ++i)
		{
			byte* ptr = (byte*)(memory+i);
			unsigned result = LOAD_LITTLE32(ptr); // load file format
			memory[i] = result; // store native format
		}
	}
	static void Fixup(unsigned short* memory, unsigned count)
	{
		for (unsigned i=0; i<count; ++i)
		{
			byte* ptr = (byte*)(memory+i);
			unsigned short result = LOAD_LITTLE16(ptr); // load file format
			memory[i] = result; // store native format
		}
	}

	void Get(byte& result)
	{
		result = GetByte();
	}
	void Get(unsigned short& result)
	{
		result = Get16();
	}
	void Get(WCHAR& result)
	{
		result = Get16();
	}
	void Get(unsigned int& result)
	{
		result = Get32();
	}
	void Get(void* data, int size)
	{
		byte* ptr = (byte*)data;
		for (int i=0; i<size; ++i)
		{
			ptr[i] = GetByte();
		}
	}
};
