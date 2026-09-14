#include "stdafx.h"
#include "Dlc.h"
#include "MatchmakingConfig.h"
#include "Util\Timing.h"
#include "Util\Parse.h"
#include "Live\Storage.h"
#include "Network\SignIn.h"
#include "Util\DebugChannel.h"
#include "Util\FileLoader.h"
#include "World\SaveManager.h"

DlcManagerClass DlcManager;

struct InitStateEnum
{
	enum Enum
	{
		Uninitialized,
		ReadMapFromStorage,
		ReadingFromStorage,
		AllMapsRead,
	};
};
typedef InitStateEnum::Enum InitState;

static InitState m_state = InitState::Uninitialized;

//-----------------------------------------------------------------------------

DlcManagerClass::DlcManagerClass()
{
	m_downloadBuffer = NULL;
	m_dlcIndex = 0;

	// Set up callback timer for initialization (reads config file from Xbox Live)
	Functor<DlcManagerClass> func(this, &DlcManagerClass::Update);
	Timing.TenPerSecond.Request( func );
}


DlcManagerClass::~DlcManagerClass()
{
}


//-----------------------------------------------------------------------------
// private functions
//-----------------------------------------------------------------------------

void DlcManagerClass::Update()
{
	// Don't grab DLC maps in trial version
	if (LicenseManager.GameIsTrialVersion(NULL))
	{
		return;
	}

	// Try to find a user that is able to access Xbox Live features
	DWORD user = UserManager.FirstLiveNonGuest();

	switch( m_state )
	{
		case InitState::Uninitialized:
		{
			// Make sure MatchmakingConfig file has been loaded and that we've
			// pulled down the directory listing of title storage
			if( MatchmakingConfig.IsInitComplete() && Storage.AreTitleStorageFileSizesLoaded() )
			{
				m_state = InitState::ReadMapFromStorage;
			}
			break;
		}
		case InitState::ReadMapFromStorage:
		{
			if( (Storage.GetProgress() == 1.0f) && (user != -1) && (m_downloadBuffer == NULL) )
			{
				WCHAR filename[64];
				swprintf_s( filename, L"DlcMap%02d.map", m_dlcIndex );
				XSTORAGE_FILE_INFO file_info;
				HRESULT hr = Storage.GetTitleStorageFileInfo( user, filename, &file_info);
				int filesize = file_info.dwInstalledSize;
				if( hr == S_OK && filesize > 0)
				{
					// This looks like a new dlc file, so try to download it
					ASSERT(m_downloadBuffer == NULL);
					m_downloadBuffer = new BYTE[filesize];

					HRESULT hr = Storage.ReadFromTitleStorage( user, filename, filesize, m_downloadBuffer );
					if( hr == ERROR_IO_PENDING )
					{
						m_timeStarted = Global.GetTime();
						m_state = InitState::ReadingFromStorage;
					}
					else
					{
						WARNING( "Reading from title storage failed.  Stopping download of DLC maps." );
						delete m_downloadBuffer;
						m_downloadBuffer = NULL;
						m_state = InitState::AllMapsRead;
					}
				}
				else
				{
					m_state = InitState::AllMapsRead;
				}
			}
			break;
		}
		case InitState::ReadingFromStorage:
		{
			if( Storage.GetProgress() == 1.0f )
			{
				XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS results = Storage.GetReadResults();
				DWORD data_size = results.dwBytesTotal;

				float elapsed = Global.GetTime() - m_timeStarted;
				DebugChannel.Printf( "Downloaded DlcMap%02d.map (%d bytes in %0.2f seconds)", m_dlcIndex, data_size, elapsed );

				// Make sure some data was actually returned
				if( data_size > 0 )
				{
					ASSERT_MESSAGE( m_downloadBuffer != NULL, "Download buffer should have been filled out by now" );

					// Store raw map buffer until we're ready to tell the map manager about it
					m_dlcMaps[m_downloadBuffer] = data_size;
					m_downloadBuffer = NULL;
				}

				// Try reading the next file
				m_dlcIndex++;
				m_state = InitState::ReadMapFromStorage;
			}
			break;
		}

		case InitState::AllMapsRead:
		{
			if( m_dlcMaps.empty() )
			{
				DebugChannel.Printf( "%d DLC maps downloaded from title storage", m_dlcIndex );
				Functor<DlcManagerClass> func(this, &DlcManagerClass::Update);
				Timing.TenPerSecond.Cancel( func );
			}
			break;
		}
	}


	// Check to see if there are any maps that can be handed off
	if( m_dlcMaps.empty() == false )
	{
#if 0 // handled by title menu transitions
		static bool requested = false;
		if( (requested == false) && (user != -1) )
		{
			if( UserManager.GetDevice(user) == XCONTENTDEVICE_ANY )
			{
				bool ok = UserManager.RequestDevice(user);
				ASSERT_MESSAGE( ok, "Problem asking for device" );
			}
			requested = true;
		}
		else
#endif
		extern DWORD GetFocusUser();
		DWORD focus = GetFocusUser();
		if (focus < XUSER_MAX_COUNT)
		{
			user = focus; // if multiple users are signed-in the first one may not have selected a device
		}
		if( (user != -1) && UserManager.IsStorageDeviceSet(user) )
		{
			bool busy = FileLoader.IsBusy() || SaveManager.IsBusy() || MapManager.IsSearching();
			if( !busy)
			{
				if (!MapManager.HasSearched())
				{
					MapManager.Search( BYTE(user) );
				}
				else // search complete so previously downloaded maps are loaded
				{
					DlcMaps::iterator it = m_dlcMaps.begin();
					BYTE *buffer = it->first;
					DWORD buffer_size = it->second;
					MapManager.AddDownloadMap(user, buffer, buffer_size);
					delete buffer;
					m_dlcMaps.erase( it );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
