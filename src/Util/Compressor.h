#pragma once

struct CompressManager
{
	static void Startup();
	static void Shutdown();

	// [input/output] dstSize
	static bool Compress(void* dst, int* dstSize, const void* src, int srcSize);

	// [input/output] dstSize
	static bool Decompress(void* dst, int* dstSize, const void* src, int srcSize);
};

template <int Size> struct Compressor
{
private:

	int m_size;
	byte m_buffer[Size];

public:

	Compressor()
	{
		m_size = 0;
	}

	const byte* Buffer() const
	{
		return m_buffer;
	}
	int Size() const
	{
		return (int)m_size;
	}

	// Todo: compressing a small block takes 4 ms?
	// build a compress/decompress context and re-use them.
	bool Pack(const void* data, unsigned dataSize)
	{
#if 0
		XMEMCOMPRESSION_CONTEXT context = NULL;

		HRESULT hr = E_FAIL;

		if (data == NULL || dataSize <= 0)
		{
			return false;
		}

		// Create a compression context.
		if (FAILED(hr = XMemCreateCompressionContext(XMEMCODEC_DEFAULT, NULL, 0, &context)))
		{
			return false;
		}

		// Compress the data from the pData buffer 
		// and copy it to the pCompressedData buffer.
		m_size = sizeof(m_buffer);
		hr = XMemCompress(context, m_buffer, &m_size, data, dataSize);
		assert(hr == 0);

		// Destroy the compression context.
		XMemDestroyCompressionContext( context );

		return (hr == S_OK);
#else
	// HACK XXX
		//m_size = sizeof(m_buffer);
		//return CompressManager::Compress(m_buffer, &m_size, data, dataSize);
		memcpy( m_buffer, data, dataSize );
		m_size = dataSize;
		return true;
#endif
	}

	bool Unpack(const void* data, unsigned dataSize)
	{
#if 0
		XMEMCOMPRESSION_CONTEXT context = NULL;

		HRESULT hr = E_FAIL;

		if (data == NULL || dataSize <= 0)
		{
			return false;
		}

		// Create a compression context.
		if (FAILED(hr = XMemCreateDecompressionContext(XMEMCODEC_DEFAULT, NULL, 0, &context)))
		{
			return false;
		}

		// Compress the data from the pData buffer 
		// and copy it to the pCompressedData buffer.
		m_size = sizeof(m_buffer);
		hr = XMemDecompress(context, m_buffer, &m_size, data, dataSize);
		assert(hr == 0);

		// Destroy the decompression context.
		XMemDestroyDecompressionContext( context );

		return (hr == S_OK);
#else
	// HACK XXX
		//m_size = sizeof(m_buffer);
		//return CompressManager::Decompress(m_buffer, &m_size, data, dataSize);
		memcpy( m_buffer, data, dataSize );
		m_size = dataSize;
		return true;	
#endif
	}
};
