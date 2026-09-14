//--------------------------------------------------------------------------------------
// AtgResource.cpp
//
// Loads resources from an XPR (Xbox Packed Resource) file
//
// Xbox Advanced Technology Group.
// Copyright (C) Microsoft Corporation. All rights reserved.
//--------------------------------------------------------------------------------------
#include "stdafx.h"
#include "AtgDevice.h"
#include "AtgResource.h"
#include "AtgUtil.h"
#include "AtgXmlParser.h"

#include <boost/algorithm/string.hpp>
#include <zlib/zlib.h>

//

namespace ATG
{


// Global access to the main D3D device
extern D3DDevice* g_pd3dDevice;


//--------------------------------------------------------------------------------------
// Magic values to identify XPR files
//--------------------------------------------------------------------------------------
struct XPR_HEADER
{
    DWORD dwMagic;
    DWORD dwHeaderSize;
    DWORD dwDataSize;
};

const DWORD XPR2_MAGIC_VALUE = 0x58505232;

//const DWORD eXALLOCAllocatorId_AtgResource = eXALLOCAllocatorId_GameMax;


//--------------------------------------------------------------------------------------
// Name: PackedResource
//--------------------------------------------------------------------------------------
PackedResource::PackedResource()
{
    m_pSysMemData       = NULL;
    m_dwSysMemDataSize  = 0L;
    m_pVidMemData       = NULL;
    m_dwVidMemDataSize  = 0L;
    m_pResourceTags     = NULL;
    m_dwNumResourceTags = 0L;
}


//--------------------------------------------------------------------------------------
// Name: PackedResource
//--------------------------------------------------------------------------------------
PackedResource::~PackedResource()
{
    Destroy();
}


//--------------------------------------------------------------------------------------
// Name: GetData
// Desc: Loads all the texture resources from the given XPR.
//--------------------------------------------------------------------------------------

RESOURCE* PackedResource::FindResource( const CHAR* strName ) const
{
    if( NULL==m_pResourceTags || NULL==strName )
        return NULL;

    for( DWORD i=0; i < m_dwNumResourceTags; i++ )
    {
		RESOURCE* res = &m_pResourceTags[i];
        if( !_stricmp( strName, res->strName ) )
        {
            return res;
        }
    }

	WARNING("Resource '%s' does not exist.\n", strName);

    return NULL;
}

VOID* PackedResource::GetData( const CHAR* strName ) const
{
	RESOURCE* res = FindResource( strName );
	if (res != NULL)
    {
        return &m_pSysMemData[ res->dwOffset ];
    }
    return NULL;
}


//--------------------------------------------------------------------------------------
// Name: AllocateContiguousMemory()
// Desc: Wrapper for XMemAlloc
//--------------------------------------------------------------------------------------
static __forceinline void* AllocateContiguousMemory( DWORD Size, DWORD Alignment,
                                                     DWORD Protection = 0/* = XALLOC_MEMPROTECT_WRITECOMBINE */)
{
//    return XMemAlloc( Size, MAKE_XALLOC_ATTRIBUTES( 0, 0, 0, 0, eXALLOCAllocatorId_AtgResource,
//                                                    Alignment, Protection, 0,
//                                                    XALLOC_MEMTYPE_PHYSICAL ) );
	return malloc(Size);
}


//--------------------------------------------------------------------------------------
// Name: FreeContiguousMemory()
// Desc: Wrapper for XMemFree
//--------------------------------------------------------------------------------------
static __forceinline VOID FreeContiguousMemory( VOID* pData )
{
//    return XMemFree( pData, MAKE_XALLOC_ATTRIBUTES( 0, 0, 0, 0, eXALLOCAllocatorId_AtgResource,
//                                                    0, 0, 0, XALLOC_MEMTYPE_PHYSICAL ) );
	free(pData);
}


//--------------------------------------------------------------------------------------

HRESULT PackedResource::CreateFromMemory( const void* rawBuffer, DWORD bufferSize )
{
	const char* buffer = (const char*)rawBuffer;
    DWORD dwNumBytesRead = bufferSize;

    // Read in and verify the XPR magic header
    XPR_HEADER xprh;
	XMemCpy( &xprh, buffer, sizeof(XPR_HEADER) );
	buffer += sizeof(XPR_HEADER);
#ifdef _PC
    XGEndianSwapMemory( &xprh, &xprh, XGENDIAN_8IN32, sizeof(DWORD), sizeof(XPR_HEADER)/sizeof(DWORD) );
#endif
    
    if( xprh.dwMagic != XPR2_MAGIC_VALUE )
    {
        ATG_PrintError( "Invalid Xbox Packed Resource (.xpr) file: Magic = 0x%08lx\n", xprh.dwMagic );
        return E_FAIL;
    }

    // Compute memory requirements
    m_dwSysMemDataSize = xprh.dwHeaderSize;
    m_dwVidMemDataSize = xprh.dwDataSize;

    // Allocate memory
    m_pSysMemData = new BYTE[m_dwSysMemDataSize];
    m_pVidMemData = (BYTE*)AllocateContiguousMemory( m_dwVidMemDataSize, XALLOC_PHYSICAL_ALIGNMENT_4K );

    // Read in the data from the file
	XMemCpy( m_pSysMemData, buffer, m_dwSysMemDataSize );
	buffer += m_dwSysMemDataSize;
//	XMemCpyStreaming_WriteCombined( m_pVidMemData, buffer, m_dwVidMemDataSize );
	XMemCpy( m_pVidMemData, buffer, m_dwVidMemDataSize );
	buffer += m_dwVidMemDataSize;
//    ReadFile( hFile, m_pSysMemData, m_dwSysMemDataSize, &dwNumBytesRead, NULL );
//    ReadFile( hFile, m_pVidMemData, m_dwVidMemDataSize, &dwNumBytesRead, NULL );

#ifdef _PC
    XGEndianSwapData( m_pSysMemData, m_pSysMemData, XGENDIAN_8IN32 );
#endif
    
    // Extract resource table from the header data
    m_dwNumResourceTags = *(DWORD*)(m_pSysMemData+0);
    m_pResourceTags     = (RESOURCE*)(m_pSysMemData+4);

#ifdef _PC
    XGEndianSwapMemory( m_pResourceTags, m_pResourceTags, XGENDIAN_8IN32, sizeof(DWORD), m_dwNumResourceTags * ( sizeof(RESOURCE) / sizeof(DWORD) ) );
#endif

    // Patch up the resources
    for( DWORD i=0; i<m_dwNumResourceTags; i++ )
    {
        m_pResourceTags[i].strName = (CHAR*)( m_pSysMemData + (DWORD)m_pResourceTags[i].strName );

        // Fixup the texture memory
        if( (m_pResourceTags[i].dwType & 0xffff0000) == (RESOURCETYPE_TEXTURE & 0xffff0000) )
        {
            D3DTexture* pTexture = (D3DTexture*)&m_pSysMemData[m_pResourceTags[i].dwOffset];
#ifdef _PC
            XGEndianSwapTextureHeader( pTexture );
#endif
    
            // Adjust Base address according to where memory was allocated
            //XGOffsetBaseTextureAddress( pTexture, m_pVidMemData, m_pVidMemData );
        }
    }

    return S_OK;
}

//--------------------------------------------------------------------------------------
// Name: Create
// Desc: Loads all the texture resources from the given XPR.
//--------------------------------------------------------------------------------------
HRESULT PackedResource::Create( const CHAR* strFilename )
{
    // Open the file
    DWORD dwNumBytesRead;
    HANDLE hFile = CreateFile( strFilename, GENERIC_READ, FILE_SHARE_READ, NULL,
                               OPEN_EXISTING, FILE_ATTRIBUTE_READONLY, NULL );
    if( hFile == INVALID_HANDLE_VALUE )
    {
        ATG_PrintError( "File <%s> not found\n", strFilename );
        return E_FAIL;
    }

    // Read in and verify the XPR magic header
    XPR_HEADER xprh;
    ReadFile( hFile, &xprh, sizeof(XPR_HEADER), &dwNumBytesRead, NULL );
#ifdef _PC
    XGEndianSwapMemory( &xprh, &xprh, XGENDIAN_8IN32, sizeof(DWORD), sizeof(XPR_HEADER)/sizeof(DWORD) );
#endif

    
    if( xprh.dwMagic != XPR2_MAGIC_VALUE )
    {
        ATG_PrintError( "Invalid Xbox Packed Resource (.xpr) file: Magic = 0x%08lx\n", xprh.dwMagic );
        CloseHandle( hFile );
        return E_FAIL;
    }

    // Compute memory requirements
    m_dwSysMemDataSize = xprh.dwHeaderSize;
    m_dwVidMemDataSize = xprh.dwDataSize;

    // Allocate memory
    m_pSysMemData = new BYTE[m_dwSysMemDataSize];
    m_pVidMemData = (BYTE*)AllocateContiguousMemory( m_dwVidMemDataSize, 0 /*XALLOC_PHYSICAL_ALIGNMENT_4K*/, 0 );

    // Read in the data from the file
    ReadFile( hFile, m_pSysMemData, m_dwSysMemDataSize, &dwNumBytesRead, NULL );
    ReadFile( hFile, m_pVidMemData, m_dwVidMemDataSize, &dwNumBytesRead, NULL );

    // Done with the file
    CloseHandle( hFile );

#ifdef _PC
    XGEndianSwapData( m_pSysMemData, m_pSysMemData, XGENDIAN_8IN32 );
#endif
    
    // Extract resource table from the header data
    m_dwNumResourceTags = *(DWORD*)(m_pSysMemData+0);
    m_pResourceTags     = (RESOURCE*)(m_pSysMemData+4);

#ifdef _PC
    XGEndianSwapMemory( m_pResourceTags, m_pResourceTags, XGENDIAN_8IN32, sizeof(DWORD), m_dwNumResourceTags * ( sizeof(RESOURCE) / sizeof(DWORD) ) );
#endif

    // Patch up the resources
    for( DWORD i=0; i<m_dwNumResourceTags; i++ )
    {
        m_pResourceTags[i].strName = (CHAR*)( m_pSysMemData + (DWORD)m_pResourceTags[i].strName );

        // Fixup the texture memory
        if( (m_pResourceTags[i].dwType & 0xffff0000) == (RESOURCETYPE_TEXTURE & 0xffff0000) )
        {
            D3DTexture* pTexture = (D3DTexture*)&m_pSysMemData[m_pResourceTags[i].dwOffset];
#ifdef _PC
            XGEndianSwapTextureHeader( pTexture );
#endif
    
            // Adjust Base address according to where memory was allocated
            //XGOffsetBaseTextureAddress( pTexture, m_pVidMemData, m_pVidMemData );
			__asm int 3;
        }
    }

    return S_OK;
}


//--------------------------------------------------------------------------------------
// Name: GetResourceTags
// Desc: Retrieves the resource tags
//--------------------------------------------------------------------------------------
VOID PackedResource::GetResourceTags( DWORD* pdwNumResourceTags,
                                      RESOURCE** ppResourceTags ) const
{
    if( pdwNumResourceTags )
        (*pdwNumResourceTags) = m_dwNumResourceTags;

    if( ppResourceTags )
        (*ppResourceTags) = m_pResourceTags;
}


//--------------------------------------------------------------------------------------
// Name: Destroy
// Desc: Cleans up the packed resource data
//--------------------------------------------------------------------------------------
VOID PackedResource::Destroy() 
{
	std::map<std::string, LPDIRECT3DTEXTURE9>::iterator it = m_UnpackedTextures.begin();
	for ( ; it != m_UnpackedTextures.end(); ++it )
	{
		it->second->Release();
	}
	m_UnpackedTextures.clear();

    delete[] m_pSysMemData;
    m_pSysMemData = NULL;
    m_dwSysMemDataSize = 0L;
    
    if( m_pVidMemData != NULL )
        FreeContiguousMemory( m_pVidMemData );
    m_pVidMemData      = NULL;
    m_dwVidMemDataSize = 0L;
    
    m_pResourceTags     = NULL;
    m_dwNumResourceTags = 0L;
}

//

std::map< std::wstring, std::wstring > TextureFiles;

struct TextureSAXCallback : public ISAXCallback
{
	HRESULT StartDocument( void ) { return S_OK; }
	HRESULT EndDocument( void ) { return S_OK; }
    HRESULT ElementBegin( CONST WCHAR* strName, UINT NameLen, CONST XMLAttribute *pAttributes, UINT NumAttributes )
	{
		WCHAR strBuffer[256];

		wcsncpy( strBuffer, strName, NameLen );
		strBuffer[NameLen] = 0;
		if ( wstrcmp( strBuffer, L"texture" ) == 0 )
		{
			std::wstring name, path;
			for ( UINT i = 0; i < NumAttributes; i++ )
			{
				const XMLAttribute & a = pAttributes[i];

				wcsncpy( strBuffer, a.strName, a.NameLen );
				strBuffer[a.NameLen] = 0;
				std::wstring str( strBuffer );

				wcsncpy( strBuffer, a.strValue, a.ValueLen );
				strBuffer[a.ValueLen] = 0;
				std::wstring val( strBuffer );

				if ( str.compare( L"name" ) == 0 )
				{
					name = val;
				}
				else if ( str.compare( L"file" ) == 0 )
				{
					path = val;
				}
				else
				{
					int dummy = 1;
				}
			}

			//TextureFiles.push_back( std::pair< std::wstring, std::wstring >( name, path ) );
			boost::to_lower( name );
			TextureFiles.insert( std::pair< std::wstring, std::wstring >( name, path ) );
		}
		return S_OK;
	}

	HRESULT ElementContent( CONST WCHAR *strData, UINT DataLen, BOOL More ) { return S_OK; }

	HRESULT ElementEnd( CONST WCHAR *strName, UINT NameLen ) { return S_OK; }

	HRESULT CDATABegin( ) { return S_OK; }
	HRESULT CDATAData( CONST WCHAR *strCDATA, UINT CDATALen, BOOL bMore ) { return S_OK; }
	HRESULT CDATAEnd( ) { return S_OK; }

	VOID    Error( HRESULT hError, CONST CHAR *strMessage ) {};

};

#if 0
#pragma pack( push )
#pragma pack( 1 )
struct	ZipCentDirEndRecord
{
	unsigned int	header;
	unsigned short	thisDisk;
	unsigned short	centDirStartDisk;
	unsigned short	entryCntThisDisk;
	unsigned short	entryCnt;
	unsigned int	centDirSize;
	unsigned int	centDirOffset;
	unsigned short	commentLen;
	// followed by comment...
};

/////////////////////////////////////////////////////////////////////////////

struct	ZipEntryDirectoryRecord
{
	unsigned int	header;
	unsigned short	creatorVer;
	unsigned short	verNeeded;
	unsigned short	flags;
	unsigned short	compMethod;
	unsigned short	modTime;
	unsigned short	modDate;
	unsigned int	crc32;
	unsigned int	compSize;
	unsigned int	uncompSize;
	unsigned short	filenameLen;
	unsigned short	extraLen;
	unsigned short	commentLen;
	unsigned short	startDisk;
	unsigned short	internalAttr;
	unsigned int	externalAttr;
	unsigned int	localHdrOffset;
	// followed by filename, extra info, and comment...
};

struct ZipEntryLocalHdrRecord
{
	unsigned int	header;
	unsigned short	verNeeded;
	unsigned short	flags;
	unsigned short	compMethod;
	unsigned short	modTime;
	unsigned short	modDate;
	unsigned int	crc32;
	unsigned int	compSize;
	unsigned int	uncompSize;
	unsigned short	filenameLen;
	unsigned short	extraLen;
};

#pragma pack( pop )

struct ZipEntry
{
	unsigned int	localHdrOffset;
	unsigned int	fileDataOffset;
	unsigned int	compSize;
	unsigned int	uncompSize;
	unsigned short	compMethod;
	unsigned short	flags;
};

//

typedef std::map< std::string, ZipEntry > ZipEntryMap;

ZipEntryMap zipEntries;

//

voidpf zlibMalloc(void * opaque, uInt items, uInt size)
{
	return malloc( items * size );
}

void zlibFree( void *, void * address )
{
	free( address );
}
#endif
void PackedResource::CreateTextures( const CHAR * dirName )
{
	TextureSAXCallback ts;

	XMLParser xml;
	xml.RegisterSAXCallbackInterface( &ts );

	std::string fileName( dirName );
	fileName += "\\index.xml";

	Timer timer;
	timer.Start();

	xml.ParseXMLFile( fileName.c_str() );

	float tParse = timer.GetElapsedTime();
#if 0
// PARSE the ZIP file
	std::string zipFilename( dirName );
	zipFilename += "\\resources.dat";
	HANDLE zipFile = CreateFile( zipFilename.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_READONLY, NULL );

	void * zipData = NULL;
	DWORD zipDataSize;
	FilePreloader.GetFileInfo( "textures\\resources.dat", &zipData, &zipDataSize );
	LARGE_INTEGER fs;
	GetFileSizeEx( zipFile, &fs );

	DWORD bytesRead;

	std::vector<unsigned char> tempVec( fs.LowPart );
	ReadFile( zipFile, &(tempVec[0]), fs.LowPart, &bytesRead, NULL );
	CloseHandle( zipFile );

	float tLoad = timer.GetElapsedTime();

	unsigned char * ptr = NULL;

	//SetFilePointer( zipFile, -22, 0, FILE_END );
	ptr = &(tempVec[0]) + tempVec.size() - 22;

	ZipCentDirEndRecord endRec;
	//ReadFile( zipFile, &endRec, sizeof( endRec ), &bytesRead, NULL );
	memcpy( &endRec, ptr, sizeof( endRec ) );
	ptr += sizeof( endRec );

	//SetFilePointer( zipFile, endRec.centDirOffset, 0, FILE_BEGIN );
	ptr = &(tempVec[0]) + endRec.centDirOffset;

	std::vector< unsigned char > centDir( endRec.centDirSize );
	//ReadFile( zipFile, &(centDir[0]), endRec.centDirSize, &bytesRead, NULL );
	memcpy( &(centDir[0]), ptr, endRec.centDirSize );
	ptr += endRec.centDirSize;

	std::vector<unsigned char>::const_iterator it = centDir.begin();

	int count = endRec.entryCnt;
	while ( count-- )
	{
		ZipEntryDirectoryRecord entryRec;

		memcpy( &entryRec, &(*it), sizeof( entryRec ) );
		if ( entryRec.header != 0x02014b50 )
		{
			__asm int 3;
			//JB_ASSERT(entryRec.header == 0x02014b50, "error!");
			//return ( false );
		}

		it += sizeof( entryRec );

		const long kNameBufSize = 1024;
		char nameBuffer[kNameBufSize];

		// read the filename
		int readSize = entryRec.filenameLen;

		if (readSize > kNameBufSize - 1)
		{
			Debug::Assert(NULL, "name buffer overflow!");
			//return ( false );
		}
		
		memcpy( nameBuffer, &(*it), readSize );
		it += readSize;

		nameBuffer[readSize] = 0;	// NULL terminate

		ZipEntry entry;
		entry.localHdrOffset	= entryRec.localHdrOffset;
		entry.fileDataOffset	= 0;	// don't know this yet
		entry.compMethod		= entryRec.compMethod;
		entry.compSize			= entryRec.compSize;
		entry.uncompSize		= entryRec.uncompSize;
		entry.flags				= entryRec.flags;

		zipEntries.insert( ZipEntryMap::value_type( nameBuffer, entry ) );
	}

	float tParseZip = timer.GetElapsedTime();
	
	Timer timer2;

	float tMin = FLT_MAX;
	float tMax = FLT_MIN;

//	unsigned int inBufferSize = 1024*1024;
	unsigned int outBufferSize = 1024*1024;
//	unsigned char * inBuffer = new unsigned char[inBufferSize];
	unsigned char * outBuffer = new unsigned char[outBufferSize];

	{
		std::vector< std::pair< std::wstring, std::wstring > >::const_iterator it = TextureFiles.begin();
		for ( ; it != TextureFiles.end(); ++it )
		{
			std::string name( it->first.begin(), it->first.end() );
			std::string path( it->second.begin(), it->second.end() );
		/*
			std::string filePath( dirName );
			filePath += "\\";
			filePath += path;
		*/
			std::string filePath = path;
			LPDIRECT3DTEXTURE9 texture = NULL;
			timer2.Start();
			float t3 = timer2.GetElapsedTime();
				
			ZipEntryMap::const_iterator zit = zipEntries.find( filePath.c_str() );
			if ( zit != zipEntries.end() )
			{
				const ZipEntry & ze = zit->second;
				
				//SetFilePointer( zipFile, ze.localHdrOffset, 0, FILE_BEGIN );
				ptr = &(tempVec[0]) + ze.localHdrOffset;

				ZipEntryLocalHdrRecord lhr;
				//ReadFile( zipFile, &lhr, sizeof( lhr ), &bytesRead, 0 );
				memcpy( &lhr, ptr, sizeof( lhr ) );
				ptr += sizeof( lhr );

				if ( lhr.header != 0x04034b50 )
				{
					Debug::Assert( lhr.header == 0x04034b50, "Error: Zip file parse error!" );
				}

				// skip filename and extra.
				//SetFilePointer( zipFile, lhr.filenameLen + lhr.extraLen, 0, FILE_CURRENT );
				ptr += lhr.filenameLen + lhr.extraLen;

			// now we're at the actual data
				if ( lhr.compMethod == 8 )
				{
					z_stream zStream;
					memset( &zStream, 0, sizeof( zStream ) );
					zStream.zalloc   = zlibMalloc;
					zStream.zfree    = zlibFree;
					zStream.opaque   = (voidpf)0; 
					inflateInit2( &zStream, -MAX_WBITS );

					if ( lhr.uncompSize > outBufferSize )
					{
						delete [] outBuffer;
						outBufferSize = lhr.uncompSize + 16;
						outBuffer = new unsigned char[outBufferSize];
					}

					//ReadFile( zipFile, inBuffer, lhr.compSize, &bytesRead, NULL );
					//memcpy( inBuffer, ptr, lhr.compSize );
					//ptr += lhr.compSize;

					zStream.next_in		= ptr;
					zStream.avail_in	= lhr.compSize;

					zStream.next_out	= outBuffer;
					zStream.avail_out	= lhr.uncompSize;

					float i0 = timer2.GetElapsedTime();
					int zErr = inflate( &zStream, Z_FINISH );
					if ( zErr != Z_STREAM_END )
					{
						int dummy = 1;
					}

					inflateEnd( &zStream );
					float i1 = timer2.GetElapsedTime();

					D3DXCreateTextureFromFileInMemory( ATG::g_pd3dDevice, &( outBuffer[0] ), lhr.uncompSize, &texture );
					float t4 = timer2.GetElapsedTime();
				
					//Debug::Print( "t %s i %f ct %f\n", path.c_str(), i1, t4 );
					tMin = __min( t4, tMin );
					tMax = __max( t4, tMax );
				}
				else
				{
					__asm int 3;
				}

			}
			else
			{
				__asm int 3;
			}

			//D3DXCreateTextureFromFile( ATG::g_pd3dDevice, filePath.c_str(), &texture );

			if ( texture )
			{
				boost::to_lower( name );
				m_UnpackedTextures[name] = texture;
			}
			else
			{
				int dummy = 1;
			}
		}
	}

	//delete [] inBuffer;
	delete [] outBuffer;

	float tCreate = timer.GetElapsedTime();

	Debug::Print( "CreateTextures parse %f, load %f, parsezip %f, create %f\n", tParse, tLoad, tParseZip, tCreate );

	zipEntries.clear();
	TextureFiles.clear();
#endif
}

void PackedResource::AddTexture( const std::string & strName, D3DTexture * texture )
{
	std::string name( strName );
	boost::to_lower( name );
	if ( m_UnpackedTextures.find( name ) == m_UnpackedTextures.end() )
	{
		m_UnpackedTextures.insert( std::pair< std::string, LPDIRECT3DTEXTURE9 >( name, texture ) );
	}
	else
	{
		_asm int 3;
	}
}

D3DTexture* PackedResource::GetTexture( const CHAR* strName )
{ 
	D3DTexture* result = NULL;
	std::string name( strName );
	boost::to_lower( name );
	std::map<std::string, LPDIRECT3DTEXTURE9>::const_iterator it = m_UnpackedTextures.find(name);
	if ( it != m_UnpackedTextures.end() )
	{
		result = it->second;
	}
	else
	{
	// for now, go load the texture on the fly
		std::wstring findName( name.begin(), name.end() );
		std::map< std::wstring, std::wstring >::iterator it = TextureFiles.find( findName );
		if ( it != TextureFiles.end() )
		{
			std::string path( it->second.begin(), it->second.end() );
			std::string filePath( "textures\\" );
			filePath += path;
			//D3DXCreateTextureFromFile( ATG::g_pd3dDevice, filePath.c_str(), &result );
			D3DXCreateTextureFromFileEx( ATG::g_pd3dDevice, filePath.c_str(), D3DX_DEFAULT_NONPOW2, D3DX_DEFAULT_NONPOW2, D3DX_FROM_FILE, 0, D3DFMT_UNKNOWN, D3DPOOL_MANAGED, D3DX_DEFAULT, D3DX_DEFAULT, 0, NULL, NULL, &result );

			if ( result )
			{
				result->AddRef();
				m_UnpackedTextures[name] = result;
			}
		}
		else
		{
			int dummy = 1;
		}
	}
	return result;
}

} // namespace ATG


