#include "stdafx.h"
#include "Compressor.h"

typedef DWORD XMEMCOMPRESSION_CONTEXT;
DWORD XMEMCODEC_DEFAULT = 0;

static XMEMCOMPRESSION_CONTEXT CompContext = NULL;
static XMEMCOMPRESSION_CONTEXT DecompContext = NULL;

void CompressManager::Startup()
{
	if (CompContext == NULL)
	{
		HRESULT hr = E_FAIL;//XMemCreateCompressionContext(XMEMCODEC_DEFAULT, NULL, 0, &CompContext);
		if (hr != S_OK)
		{
			ERROR("Compression failed.");
		}
	}
	if (DecompContext == NULL)
	{
		HRESULT hr = E_FAIL;//XMemCreateDecompressionContext(XMEMCODEC_DEFAULT, NULL, 0, &DecompContext);
		if (hr != S_OK)
		{
			ERROR("Decompress failed.");
		}
	}
}

void CompressManager::Shutdown()
{
	if (CompContext != NULL)
	{
		// Destroy the compression context.
		//XMemDestroyCompressionContext( CompContext );
		CompContext = NULL;
	}
	if (DecompContext != NULL)
	{
		// Destroy the decompression context.
		//XMemDestroyDecompressionContext( DecompContext );
		DecompContext = NULL;
	}
}

//-----------------------------------------------------------------------------

bool CompressManager::Compress(void* dst, int* dstSize, const void* src, int srcSize)
{
	if (CompContext == NULL)
	{
		Startup();
	}
	// Compress the data from the src buffer and copy it to the dst buffer.
	SIZE_T size = *dstSize;
	HRESULT hr = E_FAIL;//XMemCompress(CompContext, dst, &size, src, srcSize);
	assert(hr == 0);
	*dstSize = (int)size;
	return (hr == S_OK);
}

//-----------------------------------------------------------------------------

bool CompressManager::Decompress(void* dst, int* dstSize, const void* src, int srcSize)
{
	if (DecompContext == NULL)
	{
		Startup();
	}
	// Decompress the data from the src buffer and copy it to the dst buffer.
	SIZE_T size = *dstSize;
	HRESULT hr = E_FAIL;//XMemDecompress(DecompContext, dst, &size, src, srcSize);
	assert(hr == 0);
	*dstSize = (int)size;
	return (hr == S_OK);
}
