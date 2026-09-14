#include "stdafx.h"
#include "FilePreloader.h"

#define SHOW_TIME(tag,fileName) Debug::Print( tag " (%s) @ %0.3f\n", fileName, Global.GetTime() );

//-----------------------------------------------------------------------------

// Singleton!
FilePreloaderClass FilePreloader;

//-----------------------------------------------------------------------------

struct MemoryDestinationEnum
{
	enum Enum
	{
		Heap,
		Physical,
	};
};
typedef MemoryDestinationEnum::Enum MemoryDestination;

//-----------------------------------------------------------------------------

struct FileLoadingStruct
{
	FileLoadingStruct( const char* filename, MemoryDestination memDest = MemoryDestination::Heap )
		:m_memDest(memDest)
	{
		m_filename = filename;
		m_data = NULL;
		m_dataSize = 0;
		m_hFile = INVALID_HANDLE_VALUE;
	}

	void operator=( const FileLoadingStruct& other )
	{
		ASSERT( m_data == NULL );
		m_filename = other.m_filename;
		m_memDest = other.m_memDest;
		m_data = other.m_data;
		m_dataSize = other.m_dataSize;
		m_hFile = other.m_hFile;
	}

	~FileLoadingStruct()
	{
		Close();
		FreeBuffer();
	}

	void Close()
	{
		if (m_hFile != INVALID_HANDLE_VALUE)
		{
			CloseHandle( m_hFile );
			m_hFile = INVALID_HANDLE_VALUE;
		}
	}

	void AllocBuffer(unsigned fileSize)
	{
		ASSERT( m_data == NULL );

		m_dataSize = fileSize;

		if( m_memDest == MemoryDestination::Heap )
		{
			m_data = malloc( m_dataSize );
		}
		else
		{
			//m_data = XPhysicalAlloc( m_dataSize, MAXULONG_PTR, 0, PAGE_READWRITE );
			m_data = malloc( m_dataSize );
		}
	}

	void FreeBuffer()
	{
		if (m_data != NULL)
		{
			if( m_memDest == MemoryDestination::Heap )
			{
				free( m_data );
			}
			else
			{
				//XPhysicalFree( m_data );
				free( m_data );
			}
			m_data = NULL;
			m_dataSize = 0;
		}
	}

	void ReleaseBuffer()
	{
		m_data = NULL; // transferred to another pointer
		m_dataSize = 0;
	}

	const char *m_filename;
	MemoryDestination m_memDest;
	void *m_data;
	DWORD m_dataSize;
	HANDLE m_hFile;
};

//-----------------------------------------------------------------------------

// Internal list of preloaded files
// All access must be protected by mutex.
static std::vector< FileLoadingStruct* > s_fileList;

//-----------------------------------------------------------------------------

struct FileRequestStruct
{
	FileRequestStruct( const char* filename, MemoryDestination memDest = MemoryDestination::Heap )
		:m_memDest(memDest)
	{
		m_filename = filename;
	}

	const char* m_filename;
	const MemoryDestination m_memDest;
};

static FileRequestStruct request_files[] =
{
	// Note: order of movies needs to match the playback order (or there will be an extra delay)
	FileRequestStruct(ESRB_MOV_FILE),
	FileRequestStruct(CAPCOM_LOGO_FILE),
	FileRequestStruct(CA_LOGO_FILE),

	//FileRequestStruct("textures\\resources.dat" ),
	//FileRequestStruct(RESOURCES_XPR_FILE),
	FileRequestStruct(XWB_FILE,MemoryDestination::Physical),
	FileRequestStruct(XSB_FILE),
	FileRequestStruct(XGS_FILE),
	FileRequestStruct(MATCHMAKING_CONFIG_FILE),
	FileRequestStruct(ADVENTURE_TXT_FILE),
	FileRequestStruct(AI_TXT_FILE),
	FileRequestStruct(TEAM_TXT_FILE),
	FileRequestStruct(TILESET_TXT_FILE),
	//FileRequestStruct(XUI_XZP_FILE),
	FileRequestStruct(PIRATES_EFX_FILE),
	FileRequestStruct(CONFIG_TXT_FILE),
};

//-----------------------------------------------------------------------------

DWORD WINAPI ResourceLoadingThreadFunc( LPVOID param )
{
	for (int next_file_loading_index=0;  next_file_loading_index < countof(request_files); ++next_file_loading_index)
	{
		// Delay so thread doesn't take up too much time.
		Sleep(5);

		HRESULT hr = ERROR_SUCCESS;

		FileRequestStruct& req = request_files[next_file_loading_index];
		FileLoadingStruct* fs = new FileLoadingStruct( req.m_filename, req.m_memDest );

		SHOW_TIME( "Started loading", fs->m_filename );

		// Open the file for reading
		fs->m_hFile = CreateFile(
			fs->m_filename,
			GENERIC_READ,
			0,
			NULL,
			OPEN_EXISTING,
			0,
			NULL );

		if( fs->m_hFile == INVALID_HANDLE_VALUE )
		{
			hr = E_HANDLE;
		}
		else
		{
			unsigned size = GetFileSize( fs->m_hFile, NULL );
			fs->AllocBuffer( size );
			if( fs->m_data == NULL )
			{
				hr = E_OUTOFMEMORY;
			}
			else
			{
				DWORD bytes_read = 0;

				BOOL success = ReadFile(
					fs->m_hFile,
					fs->m_data,
					fs->m_dataSize,
					&bytes_read,
					NULL); // No overlap required for this thread.
				ASSERT( success == TRUE );

				// Completed file I/O
				fs->Close();

				if( success == FALSE )
				{
					hr = GetLastError();
					ASSERT( hr != ERROR_SUCCESS );
				}
				else // success
				{
					// Get name before pointer is cleared
					const char* filename = fs->m_filename;

					if (bytes_read == fs->m_dataSize )
					{
						FilePreloader.Lock();
						s_fileList.push_back( fs );
						fs = NULL;
						FilePreloader.UnLock();
						hr = ERROR_SUCCESS;
					}
					else // failed
					{
						hr = E_FAIL;
					}

					SHOW_TIME( "Finished loading", filename );
				}
			}
		}

		if (fs != NULL)
		{
			delete fs;
			fs = NULL;
		}

		if( hr != ERROR_SUCCESS )
		{
			// Some file i/o error.
			return -1;
			// Show disc read error.
			//Global.DirtyDiscError();
		}
	}
	return 0; // okay, all files loaded successfully
}

//-----------------------------------------------------------------------------

FilePreloaderClass::FilePreloaderClass()
: m_mutex("FilePreloaderClass")
{
	m_loadingThread = INVALID_HANDLE_VALUE;
	m_loadingThreadId = 0;
	m_loadingFinished = false;
}

FilePreloaderClass::~FilePreloaderClass()
{
}

//-----------------------------------------------------------------------------

void FilePreloaderClass::Start( BaseFunctor callback )
{
	ASSERT( m_loadingThread == INVALID_HANDLE_VALUE );
	if( m_loadingThread == INVALID_HANDLE_VALUE )
	{
		int stack = 0; // default size
		int flags = CREATE_SUSPENDED;
		m_loadingThread = CreateThread(NULL, stack, ResourceLoadingThreadFunc, NULL, flags, &m_loadingThreadId);
		if ((m_loadingThread != NULL) && (m_loadingThread != INVALID_HANDLE_VALUE))
		{
			#define THREAD_INDEX(core,thread) ((core)*2+(thread))
			DWORD index = THREAD_INDEX(2,1);
		/*
			while (true)
			{
				DWORD hr = XSetThreadProcessor(m_loadingThread, index);
				if (hr == index)
					break;
			}
		*/
			int res = ResumeThread(m_loadingThread);
			assert(res != -1);

			m_callback = callback;
			Timing.PerFrame.Request( GetUpdateFunctor() );
		}
		else
		{
			ERROR("thread failed.");
		}
	}
}

//-----------------------------------------------------------------------------

bool FilePreloaderClass::IsBusy()
{
	// If loading hasn't finished report that we're still busy
	return !m_loadingFinished;
}

//-----------------------------------------------------------------------------

BaseFunctor FilePreloaderClass::GetUpdateFunctor()
{
	return Functor<FilePreloaderClass>( this, &FilePreloaderClass::Update );
}

void FilePreloaderClass::Update()
{
	if( (m_loadingThread != NULL) && (m_loadingThread != INVALID_HANDLE_VALUE) )
	{
		DWORD exit_code = 0;
		if( GetExitCodeThread( m_loadingThread, &exit_code ) )
		{
			if( exit_code != STILL_ACTIVE )
			{
				if( exit_code == 0 )
				{
					m_loadingThread = INVALID_HANDLE_VALUE;
					m_loadingFinished = true;
					if( m_callback.IsValid() )
					{
						m_callback.Call();
					}
					Timing.PerFrame.Cancel( GetUpdateFunctor() );
				}
				else
				{
					Global.DirtyDiscError();
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

bool FilePreloaderClass::GetFileInfo( const char *filename, char **data, DWORD *size )
{
	return GetFileInfo( filename, (void**)data, size );
}

bool FilePreloaderClass::GetFileInfo( const char *filename, void **data, DWORD *size )
{
	bool found = false;

	m_mutex.Lock();

	for( unsigned i = 0; i < s_fileList.size(); i++ )
	{
		FileLoadingStruct* fs = s_fileList[i];
		if( stricmp(filename, fs->m_filename) == 0 )
		{
			(*data) = fs->m_data;
			(*size) = fs->m_dataSize;
			found = true;
			break;
		}
	}

	m_mutex.Unlock();

	if (!found)
	{
		Debug::Print( "Couldn't get file info for \"%s\"\n", filename );
		return false;
	}
	return true;
}

//-----------------------------------------------------------------------------

void FilePreloaderClass::Dispose( const char *filename )
{
	bool found = false;

	m_mutex.Lock();

	for( std::vector<FileLoadingStruct*>::iterator it=s_fileList.begin(); it != s_fileList.end(); it++ )
	{
		FileLoadingStruct* fs = *it;
		if( stricmp(filename, fs->m_filename) == 0 )
		{
			fs->FreeBuffer();
			s_fileList.erase( it );
			delete fs;
			found = true;
			break;
		}
	}

	m_mutex.Unlock();

	if (!found)
	{
		ERROR( "Couldn't dispose file info for \"%s\"", filename );
	}
}

//=============================================================================
// PreloadedFile class
//=============================================================================

PreloadedFile::PreloadedFile()
{
	Close();
}

PreloadedFile::PreloadedFile( const char* filename )
{
	if( filename == NULL )
	{
		Close();
	}
	else if( Open( filename ) == false )
	{
		Global.DirtyDiscError();
	}
}

bool PreloadedFile::Open( const char* filename )
{
	Close();

	bool opened = FilePreloader.GetFileInfo( filename, &m_buffer, &m_size );
	if( opened == false )
	{
		Global.DirtyDiscError();
	}
	return opened;
}

void PreloadedFile::Close()
{
	m_index = 0;
	m_buffer = NULL;
	m_size = 0;
}

//-----------------------------------------------------------------------------

bool PreloadedFile::IsLoaded()
{
	return (m_buffer != NULL) && (m_size != 0);
}

//-----------------------------------------------------------------------------

char* PreloadedFile::fgets( char* str, int num )
{
	if( num == 0 )
	{
		return NULL;
	}

	int old_m_index = m_index;

	int str_index = 0;
	char c = ' ';
	while( (m_index < m_size) && (c != 0) )
	{
		c = m_buffer[ m_index++ ];
		if( c != '\r' )		// ignore carriage return
		{
			str[ str_index++ ] = c;
			if( (c == '\n') || (str_index >= (num - 1)) )
			{
				c = 0;	// null terminate string
				str[ str_index ] = c;
			}
		}
	}

	return (m_index == old_m_index) ? NULL : str;
}
