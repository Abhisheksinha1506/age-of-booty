#include "stdafx.h"
#include "Storage.h"
#include "Util\Timing.h"
#include "Network\SignIn.h"

struct UserStorageStateEnum
{
	enum Enum
	{
		Waiting,
		Reading,
		Writing,
		Enumerating,
	};
};
typedef UserStorageStateEnum::Enum UserStorageState;

StorageClass Storage;
static UserStorageState s_state = UserStorageState::Waiting;
static XOVERLAPPED s_overlapped = {0};
static XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS s_downloadResults = {0};
static char *s_storageListBuffer = NULL;
static DWORD s_storageListBufferSize = 0;
static XSTORAGE_ENUMERATE_RESULTS* s_storageList = NULL;
static bool s_fileSizesLoaded = false;

//-----------------------------------------------------------------------------

struct StorageTask
{
protected:

	bool m_active;
	bool m_success;
	bool m_failure;

	XOVERLAPPED xov;

public:

	StorageTask()
	{
		m_active = false;
		m_success = false;
		m_failure = false;
	}

	virtual ~StorageTask()
	{
		ASSERT(m_active == false);
	}

	bool IsActive() const
	{
		return m_active;
	}
	bool IsComplete() const
	{
		return !m_active || m_success || m_failure;
	}
	bool IsSuccess() const
	{
		return m_success;
	}

	virtual void Update() = 0;

	virtual float GetProgress() = 0;

protected:

	void SetFailed()
	{
		m_active = false;
		m_success = false;
		m_failure = true;
	}
	void SetSuccess()
	{
		m_active = false;
		m_success = true;
		m_failure = false;
	}
};

StorageTask* s_storageTask = NULL;

//-----------------------------------------------------------------------------

struct EnumStorageTask : public StorageTask
{
public:

	EnumStorageTask(DWORD user, const WCHAR* server_path, DWORD size)
	{
		ASSERT(m_active == false);

		ASSERT(size > 0);
		m_expectedSize = size;

		ZeroMemory( &xov, sizeof(xov) );
		ZeroMemory( s_storageList, size );

		HRESULT hr = ERROR_IO_PENDING;//XStorageEnumerate( user, server_path, 0, MAX_NUM_PER_TITLE_FILES, size, s_storageList, &xov );
		if (hr == ERROR_IO_PENDING)
		{
			m_active = true;
			m_success = false;
			m_failure = false;
		}
		else
		{
			ERROR("XStorageEnumerate failed");
			SetFailed();
		}
	}
	void Update()
	{
		ASSERT(m_active);
		if (m_active)
		{
			if( XHasOverlappedIoCompleted( &xov ) )
			{
				DWORD result = 0;
				HRESULT hr = S_OK;//XGetOverlappedResult( &xov, &result, false );
				HRESULT err = ERROR_SUCCESS;//XGetOverlappedExtendedError( &xov );
				if (hr == S_OK && err == ERROR_SUCCESS)
				{
					Debug::Print( "EnumStorageTask complete.\n" );
					ASSERT( result == m_expectedSize );
					SetSuccess();
				}
				else
				{
					ERROR( "EnumStorageTask failed.  hr=%d err=%d\n", hr, err );
					SetFailed();
				}
				ASSERT(m_active == false);
			}
		}
	}
	float GetProgress()
	{
		if (m_active)
		{
			return 0.5f; // busy
		}
		return 1.0f; // complete
	}

private:

	int m_expectedSize;
};

//-----------------------------------------------------------------------------

struct ReadStorageTask : public StorageTask
{
public:

	ReadStorageTask(DWORD user, const WCHAR* server_path, BYTE* buffer, DWORD bufferSize)
	{
		ASSERT(m_active == false);

		ASSERT(buffer != NULL);
		ASSERT(bufferSize > 0);

		ZeroMemory( &xov, sizeof(xov) );
		ZeroMemory( &s_downloadResults, sizeof(s_downloadResults) );

		// Download
		Debug::Print( "XStorageDownload %S %d\n", server_path, bufferSize );

		HRESULT hr = ERROR_IO_PENDING;//XStorageDownloadToMemory( user, server_path, bufferSize, buffer, sizeof( XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS ), &s_downloadResults, &xov );

		if (hr == ERROR_IO_PENDING)
		{
			m_active = true;
			m_success = false;
			m_failure = false;
		}
		else
		{
			ERROR("read storage task failed");
			SetFailed();
		}
	}
	void Update()
	{
		ASSERT(m_active);
		if (m_active)
		{
			if( XHasOverlappedIoCompleted( &xov ) )
			{
				DWORD result = -1;
				HRESULT hr = S_OK;//XGetOverlappedResult( &xov, &result, false );
				HRESULT err = ERROR_SUCCESS;//XGetOverlappedExtendedError( &xov );
				if (hr == S_OK && err == ERROR_SUCCESS)
				{
					Debug::Print( "XStorageDownload success.\n" );
					ASSERT( result == sizeof(XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS) ); // Value = 20
					SetSuccess();
				}
				else
				{
					ERROR( "XStorageDownload failed.  hr=%d err=%d\n", hr, err );
					SetFailed();
				}
				ASSERT(m_active == false);
			}
		}
	}
	float GetProgress()
	{
		if (m_active)
		{
			// TODO: Figure out why these progress meters always return 0
			// PISAAC - it's not always zero but our files are so small that it doesn't vary much (0% - 100%)
			DWORD percent = 0;
			ULONGLONG num,den;
			HRESULT hr = S_OK;//XStorageDownloadToMemoryGetProgress( &xov, &percent, &num, &den );
			ASSERT(hr == S_OK);
			float progress = percent / 100.0f;
			return progress;
		}
		return 1.0f; // complete
	}
};

//-----------------------------------------------------------------------------

#if 1 // not used?

HRESULT StorageClass::WriteToUserStorage( DWORD user, DWORD slot, DWORD bufferSize, const BYTE *buffer )
{
/*XXX
	if( !SignIn.IsSignedInToLive( user ) )
	{
		ERROR( "Tried to write to user storage with an account that is not signed in to live" );
		return S_FALSE;
	}
	if( s_state != UserStorageState::Waiting )
	{
		ERROR( "Tried to write to user storage while not in the Waiting state" );
		return S_FALSE;
	}
	if( slot >= 8 )
	{
		ERROR( "User storage slot out of bounds (%d)", slot );
		return S_FALSE;
	}

	// Build server path
	WCHAR filename[16];
	swprintf( filename, L"file_%d", slot );

	WCHAR server_path[1024];
	DWORD path_length = countof(server_path);

	HRESULT hr = XStorageBuildServerPath(
		user,
		XSTORAGE_FACILITY_PER_USER_TITLE,
		NULL,	// not used for per user storage
		0,		// must be zero if previous parameter is NULL
		filename,
		server_path,
		&path_length);

	// Upload
	hr = XStorageUploadFromMemory( user, server_path, bufferSize, buffer, &s_overlapped );

	if( hr == ERROR_IO_PENDING )
	{
		s_state = UserStorageState::Writing;
	}
	return hr;
*/
	return S_OK;
}

#endif

//-----------------------------------------------------------------------------

#if 1 // not used?

HRESULT StorageClass::ReadFromUserStorage( DWORD user, DWORD slot, DWORD bufferSize, BYTE *buffer )
{
/*XXX
	if( !SignIn.IsSignedInToLive( user ) )
	{
		ERROR( "Tried to write to user storage with an account that is not signed in to live" );
		return S_FALSE;
	}
	if( s_state != UserStorageState::Waiting )
	{
		ERROR( "Tried to read from user storage while not in the Waiting state" );
		return S_FALSE;
	}
	if( slot >= 8 )
	{
		ERROR( "User storage slot out of bounds (%d)", slot );
		return S_FALSE;
	}

	// Build server path
	WCHAR filename[16];
	swprintf( filename, L"file_%d", slot );

	WCHAR server_path[1024];
	DWORD path_length = countof(server_path);

	HRESULT hr = XStorageBuildServerPath(
		user,
		XSTORAGE_FACILITY_PER_USER_TITLE,
		NULL,	// not used for per user storage
		0,		// must be zero if previous parameter is NULL
		filename,
		server_path,
		&path_length);

	ZeroMemory( &s_downloadResults, sizeof(s_downloadResults) );
	// Upload
	hr = XStorageDownloadToMemory( user, server_path, bufferSize, buffer,
		sizeof( XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS ), &s_downloadResults, &s_overlapped );

	if( hr == ERROR_IO_PENDING )
	{
		s_state = UserStorageState::Reading;
	}
	return hr;
*/
	return E_FAIL;
}

#endif

//-----------------------------------------------------------------------------

HRESULT StorageClass::ReadFromTitleStorage( DWORD user, const WCHAR* filename, DWORD bufferSize, BYTE *buffer )
{
/*
	if( !SignIn.IsSignedInToLive( user ) )
	{
		ERROR( "Tried to read from title storage with an account that is not signed in to live" );
		return S_FALSE;
	}
	if( s_state != UserStorageState::Waiting )
	{
		ERROR( "Tried to read from title storage while not in the Waiting state" );
		return S_FALSE;
	}

	// Build server path
	WCHAR server_path[1024];
	DWORD path_length = countof(server_path);

	HRESULT hr = XStorageBuildServerPath(
		user,
		XSTORAGE_FACILITY_PER_TITLE,
		NULL,	// not used for title storage
		0,		// must be zero if previous parameter is NULL
		filename,
		server_path,
		&path_length);

	ZeroMemory( &s_downloadResults, sizeof(s_downloadResults) );
	// Download
	hr = XStorageDownloadToMemory( user, server_path, bufferSize, buffer,
		sizeof( XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS ), &s_downloadResults, &s_overlapped );

	if( hr == ERROR_IO_PENDING )
	{
		s_state = UserStorageState::Reading;
	}
	return hr;
*/
	return E_FAIL;
}


HRESULT StorageClass::LoadFileSizesFromTitleStorage( DWORD user )
{
/*
	HRESULT hr = S_OK;

	if( s_storageList == NULL )
	{
		// Build server path
		WCHAR server_path[1024];
		DWORD path_length = countof(server_path);
		hr = XStorageBuildServerPath(
			user,
			XSTORAGE_FACILITY_PER_TITLE,
			NULL,	// not used for title storage
			0,		// must be zero if previous parameter is NULL
			L"*.*",
			server_path,
			&path_length);
		ASSERT( hr == S_OK );

		// Create storage enumeration list
		DWORD size = sizeof(XSTORAGE_ENUMERATE_RESULTS) + ( MAX_NUM_PER_TITLE_FILES *
			( sizeof(XSTORAGE_FILE_INFO) + ( XONLINE_MAX_PATHNAME_LENGTH * sizeof(WCHAR) ) ) );

		char *buffer = new char[size];
		s_storageList = (XSTORAGE_ENUMERATE_RESULTS*)buffer;

		ZeroMemory( s_storageList, size );

		hr = XStorageEnumerate( user, server_path, 0, MAX_NUM_PER_TITLE_FILES, size, s_storageList, &s_overlapped );

		if( hr == ERROR_IO_PENDING )
		{
			s_state = UserStorageState::Enumerating;
		}
	}

	return hr;
*/
	return ERROR_IO_PENDING;
}


bool StorageClass::AreTitleStorageFileSizesLoaded()
{
	if( !s_fileSizesLoaded )
	{
		// Note: GetProgress can change s_storageList to NULL
		if( GetProgress() == 1.0f )
		{
			if( s_storageList != NULL )
			{
				s_fileSizesLoaded = true;
			}
		}
	}

	if( s_fileSizesLoaded )
	{
		if( s_storageList == NULL )
		{
			s_fileSizesLoaded = false;
		}
	}

	return s_fileSizesLoaded;
}


HRESULT StorageClass::GetTitleStorageFileInfo( DWORD user, const WCHAR* filename, XSTORAGE_FILE_INFO *result )
{
/*
	HRESULT hr = S_FALSE;
	if( AreTitleStorageFileSizesLoaded() && (result != NULL) )
	{
		int size = -1;

		for( int i = 0; i < (int)s_storageList->dwNumItemsReturned; i++ )
		{
			WCHAR *path = s_storageList->pItems[i].pwszPathName;
			WCHAR *path_filename = path;
			while( *path )
			{
				if( *path++ == L'/' )
					path_filename = path;
			}
			if( lstrcmpiW(path_filename, filename) == 0 )
			{
				size = s_storageList->pItems[i].dwInstalledSize;
				break;
			}
		}

		if( size > 0 )
		{
			*result = size;
			hr = S_OK;
		}
	}

	ASSERT_MESSAGE( hr == S_OK, "Why did this function fail?" );

	return hr;
*/
	return E_FAIL;
}


float StorageClass::GetProgress()
{
	float progress = 1.0f;
	DWORD percent = 0;
	HRESULT hr = S_OK;
/*XXX
	if( s_state != UserStorageState::Waiting )
	{
		if( XHasOverlappedIoCompleted( &s_overlapped ) )
		{
			s_state = UserStorageState::Waiting;
		}
	}

	switch( s_state )
	{
		case UserStorageState::Waiting:
		{
			progress = 1.0f;
			break;
		}
		case UserStorageState::Reading:
		{
			// TODO: Figure out why these progress meters always return 0
			hr = XStorageDownloadToMemoryGetProgress( &s_overlapped, &percent, NULL, NULL );
			progress = percent / 100.0f;
			break;
		}
		case UserStorageState::Writing:
		{
			hr = XStorageUploadFromMemoryGetProgress( &s_overlapped, &percent, NULL, NULL );
			progress = percent / 100.0f;
			break;
		}
		case UserStorageState::Enumerating:
		{
			// TODO: Is there a function to get progress of enumerate calls?
			progress = 0.5f;
			break;
		}
		default:
		{
			ERROR( "Bad State" );
			break;
		}
	}
*/
	return progress;
}

XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS StorageClass::GetReadResults()
{
	XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS results = {0};
	if( s_state == UserStorageState::Waiting )
	{
		results = s_downloadResults;
	}
	return results;
}
