#include "stdafx.h"
#include "MapManager.h"
#include "MapFile.h"
#include "Player\UserManager.h"
#include "World\World.h"
#include "World\SaveManager.h"
#include "Modes\LobbyMode.h"
#include "Xui\XuiToast.h"
#include "UI\StringTable.h"
#include "Util\LicenseManager.h"

#include <shlobj.h>

// Singleton
MapManagerClass MapManager;

//-----------------------------------------------------------------------------
// FileTask
//-----------------------------------------------------------------------------

#include "Util\FileLoader.h"

class MapTask : public FileTask
{
private:

	// Note: this pointer must not be deleted while pointer exists!
	MapInfo* m_mapInfo; // Todo: MapPointer?

public:

	MapTask(MapInfo* info)
	{
		assert( info );
		assert( info->IsBusy() == false );
		m_mapInfo = info;
		info->SetBusy();
	}
	void Perform()
	{
		while (InnerPerform() == ERROR_IO_PENDING)
		{
			Sleep(1);
		}
	}
	HRESULT InnerPerform()
	{
		//if we are loading a user map it is essentially the same but we must mount
		//an emmulated drive.  NOTE: If the storage device is a MU then make sure
		//you mount the drive with XUSER_INDEX_NONE  because all files on the MU are unowned.
		//both user maps and shared maps are loaded as if they were user created
		bool isSaved = (( m_mapInfo->GetSource() == MapSource::UserCreated ) 
							|| ( m_mapInfo->GetSource() == MapSource::Shared )
							|| m_mapInfo->GetSource() == MapSource::Download);
		HANDLE hFile = INVALID_HANDLE_VALUE;

		if( isSaved )
		{
			const UserMapInfo *userInfo = m_mapInfo->GetUserMapInfo();
			if( userInfo )
			{
				DWORD user = userInfo->m_userIndex;
				if( IsMemoryCard( userInfo->m_saveItem.Content.DeviceID ) )
				{
					user = XUSER_INDEX_NONE;
				}


				char savePath[MAX_PATH];
				if ( SHGetSpecialFolderPath( g_hWnd, savePath, CSIDL_APPDATA, TRUE ) )
				{
					strcat( savePath, "\\AgeOfBooty" );
					SHCreateDirectoryEx( g_hWnd, savePath, NULL );

					std::string filename;
				
					filename = savePath;
					filename += "\\";
					filename += userInfo->m_saveItem.Content.szFileName;

					hFile = CreateFileA( filename.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
				}
				else
				{
					ERROR("MapTask Perform: Drive failed to open.\n" );
				}
				//XXX xbox360 specific code commented out below
				/*
				bool bResult = drive.Open( user, (userInfo->m_saveItem.Content) );
				if( bResult )
				{

					hFile = CreateFileA( SAVE_PATH, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
				}
				else
				{
					ERROR("MapTask Perform: Drive failed to open.\n");
				}
				*/
			}
			else
			{
				char fname[MAX_PATH];
				if ( SHGetSpecialFolderPath( g_hWnd, fname, CSIDL_APPDATA, TRUE ) )
				{
					strcat( fname, "\\AgeOfBooty\\" );
					strcat( fname, m_mapInfo->GetFilename() );


					hFile = CreateFileA( fname, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
				}
			}
		}
		else // normal disk file
		{
			char fname[MAX_PATH];
			m_mapInfo->BuildFilename( fname );
			FileTask::SetName( fname );

			hFile = CreateFileA( GetFilename(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
		}

		if (hFile != INVALID_HANDLE_VALUE)
		{
			DWORD fsize = GetFileSize(hFile, NULL);

			DWORD bytes = 0;
			void* buffer = malloc(fsize);
			if (buffer != NULL)
			{
				BOOL rd = ReadFile(hFile, buffer, fsize, &bytes, NULL);
				if ((rd==TRUE) && (fsize==bytes))
				{
					bool ok = m_mapInfo->ThreadLoad( buffer, bytes );
					if (ok)
					{
						const WCHAR* mapName = m_mapInfo->GetName();
						Debug::Print("Load MAP (%s) = %d bytes. '%S'\n", GetFilename(), fsize, mapName);

						this->SetBuffer(buffer,bytes);
						this->SetSuccess();
						buffer = NULL; // buffer is owned by task
					}
					else
					{
						WARNING("ThreadLoad (%s) failed\n", GetFilename());
						// unused buffer pointer -> failed
					}
				}
				else
				{
					WARNING("Load (%s) ReadFile failed\n", GetFilename());
					// unused buffer pointer -> failed
				}
			}
			else
			{
				WARNING("Load (%s) buffer alloc failed\n", GetFilename());
				// unused buffer pointer -> failed
			}
			if (buffer != NULL)
			{
				this->SetFailed();
				::free( buffer );
			}
			CloseHandle(hFile);
		}
		else
		{
			WARNING("Load (%s) CreateFile failed\n", GetFilename());
			this->SetFailed();
		}
		ASSERT( this->IsComplete() );
		return S_OK;
	}
	void TaskFinish()
	{
		MapManager.FileLoadEvent.Send( m_mapInfo );
	}
	void TaskFailed()
	{
		m_mapInfo->LoadFailed();
	}
};

//-----------------------------------------------------------------------------
// MapManager
//-----------------------------------------------------------------------------

MapManagerClass::MapManagerClass()
{
	assert(this == &MapManager); // Enforce single instance!
	m_officialMaps = false;
	m_search = NotSearching;
	m_searchUser = INVALID_XUID;
	m_devicesChanged = false;
}

bool MapManagerClass::IsLoaded(const MapId& id)
{
	if (id.IsValid())
	{
		return id == World.Map.GetMapId();
	}
	return false;
}

//-----------------------------------------------------------------------------

extern bool IsBrowsable(const MapInfo* info);

MapId MapManagerClass::GetDefaultMap()
{
	// Todo: any particular map?
	if (!m_mapList.empty())
	{
		// search for the first official map
		for (unsigned i=0; i<m_mapList.size(); ++i)
		{
			MapInfo* info = m_mapList[i];
			if (info->GetSource() == MapSource::Original)
			{
				if (IsBrowsable( info )) // ignore adventure maps
				{
					return m_mapList[i]->GetId();
				}
			}
		}
	}
	return MapId::Invalid;
}

//-----------------------------------------------------------------------------

void MapManagerClass::Clear()
{
	ASSERT(m_search != Searching);
	m_search = NotSearching;
	m_officialMaps = false;
	for (unsigned i=0; i<m_mapList.size(); ++i)
	{
		MapInfo* info = m_mapList[i];
		ASSERT( !info->IsBusy() );
		delete info;
	}
	m_mapList.clear();

	MapListChanged.Send();
}

//-----------------------------------------------------------------------------

MapSource IdentifyFile(const char* fileName)
{
	MapSource source;
	if (UserName::IsValid(fileName))
	{
		source = MapSource::UserCreated;
	}
	else if (DownloadName::IsValid(fileName))
	{
		source = MapSource::Download;
	}
	else if (ShareName::IsValid(fileName))
	{
		source = MapSource::Shared;
	}
	return source;
}

//-----------------------------------------------------------------------------

class SearchTask : public BaseTask
{
public:

	SearchTask(DWORD user)
	{
		m_userIndex = user;
		m_deviceId = XCONTENTDEVICE_ANY;
		hEnum = NULL;
		cbBuffer = 0;
		enumCount = enumIndex = 0;
		// don't start any work until task is ready to be performed
		m_state = Begin;
	}

	void TaskFailed()
	{
		MapManager.SearchFailed();
	}
	void TaskFinish()
	{
		MapManager.SearchComplete();
	}

protected:

	enum SearchState
	{
		Begin,
		EnumNext,
		EnumItem,
		EnumWait,	// waiting for overlapped io to complete
		AddMaps,	// end of enumerated list, add any maps found
		End,
	};

	SearchState m_state;

	DWORD m_userIndex;
	XCONTENTDEVICEID m_deviceId;
	HANDLE hEnum;
	DWORD cbBuffer;
	DWORD enumCount;
	DWORD enumIndex;

	XCONTENT_DATA m_contentData[ 8 ];	// Todo: maximum number of devices?
	std::vector<SaveItem> m_saveItems;
	XOVERLAPPED xov;

	void DoBegin()
	{
		hEnum = INVALID_HANDLE_VALUE;

		DWORD user = m_userIndex;
		if( IsMemoryCard( m_deviceId ) )
		{
			user = XUSER_INDEX_NONE;
		}

		cbBuffer = 0;

		//first enumerate the device for files owned by the user
		Debug::Print("Enumerating user owned files.\n");
		HRESULT ret = ERROR_SUCCESS;/*XContentCreateEnumerator( user, 
											m_deviceId,
											XCONTENTTYPE_SAVEDGAME,
											0,
											ARRAYSIZE( m_contentData ),
											&cbBuffer,
											&hEnum );*/
		
		if( ret == ERROR_SUCCESS )
		{
			//assert( cbBuffer == sizeof( m_contentData ) );
			m_state = EnumNext;
		}
		else
		{
			SetFailed();
			m_state = End;
		}
	}

	void DoEnum()
	{
		enumCount = 0;
		enumIndex = 0;

		ZeroMemory( &xov, sizeof( xov ) );

		HRESULT ret = ERROR_IO_PENDING;//SUCCESSXEnumerate( hEnum, m_contentData, cbBuffer, NULL, &xov );
		//HRESULT ret = ERROR_NO_MORE_FILES;
		if (ret == ERROR_IO_PENDING)
		{
			m_state = EnumWait;
		}
		else if (ret == ERROR_NO_MORE_FILES)
		{
			m_state = AddMaps;
		}
		else
		{
			ERROR("XEnumerate failed.\n");
			SetFailed();
			m_state = End;
		}
	}

	void DoEnumWait()
	{
		if( XHasOverlappedIoCompleted( &xov ) )
		{
			DWORD result = 0;
			HRESULT hr = ERROR_FUNCTION_FAILED;//XGetOverlappedResult( &xov, &result, false );
			if (hr == ERROR_SUCCESS)
			{
				m_state = EnumItem;
				enumIndex = 0;
				ASSERT(result == xov.InternalHigh); // Todo: both contain count from XEnumerate?
				enumCount = xov.InternalHigh;
				ASSERT(enumCount >= 0 && enumCount <= countof(m_contentData));
#ifdef _DEBUG
				for (unsigned i=0; i<enumCount; ++i)
				{
					XCONTENT_DATA& data = m_contentData[ i ];
					const char* fname = data.szFileName;
					Debug::Print("Found package file = %s\n", fname);
				}
#endif
			}
			else if (hr == ERROR_FUNCTION_FAILED)
			{
				// Todo: this seems to occur when overlapped IO used and no items to enumerate?
				m_state = AddMaps;
			}
			else
			{
				ERROR("EnumWait: Overlapped IO failed = %d.", hr);
				SetFailed();
				m_state = End;
			}
		}
	}

	void DoEnumItem()
	{
		for (; enumIndex < enumCount; ++enumIndex)
		{
			// Clear the high bit of the first character in the filename
			// According to GameDS the high bit here is set so one can
			// differentiate user specific content from common content and
			// this is the recommended way to get the original filename.
			XCONTENT_DATA& data = m_contentData[ enumIndex ];
			(*data.szFileName) = (*data.szFileName) & 0x7f;
			const char* fname = data.szFileName;

			// Todo: only allow loading DLC_MAP_FILE and USER_MAP_FILE?

			ContentPackage* pkg = ContentPackage::GetPackage( data.DeviceID );
			if (pkg != NULL)
			{
				if (pkg->IsBusy())
				{
					bool a = pkg->IsCreating();
					pkg->Update();
					bool b = pkg->IsClosed();
					if (a && b)
					{
						Debug::Print("OpenExisting -> file not found.\n");
						continue;
					}
					return; // wait for package to be ready
				}

				DWORD userIndex = m_userIndex;
				if( IsMemoryCard( data.DeviceID ) )
				{
					userIndex = XUSER_INDEX_NONE;
				}

				// Downloaded maps are not owned by a specific user.
				if (stricmp( fname, DLC_MAP_FILE ) == 0)
				{
					userIndex = XUSER_INDEX_NONE;
				}

				HRESULT res = ERROR_SUCCESS;

				if (pkg->IsOpen())
				{
					UserData* user = UserManager.GetUser( userIndex );
					XUID xuid = (user != NULL) ? user->GetXuid() : INVALID_XUID;
					if (!pkg->Equals( xuid, data ))
					{
						pkg->Close();
						return; // wait for package to be ready
					}
				}
				if (!pkg->IsOpen())
				{
					res = pkg->OpenExisting( userIndex, data );
				}

				if (res == ERROR_IO_PENDING)
				{
					return; // wait for package to be ready
				}
				else if (res == ERROR_SUCCESS)
				{
					Debug::Print("Found device(%d) package = %s\n", data.DeviceID, fname);

					// Search package for individual map files "User1.map" etc.
					char strFind[MAX_PATH];
					pkg->BuildName( strFind, "*.*" );
					WIN32_FIND_DATA wfd;
					HANDLE hFind = FindFirstFile( strFind, &wfd );
					if( hFind != INVALID_HANDLE_VALUE )
					{
						do
						{
							char filePath[MAX_PATH];
							pkg->BuildName( filePath, wfd.cFileName );

							HANDLE hFile = CreateFile(filePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
							if (hFile != INVALID_HANDLE_VALUE)
							{
								Debug::Print("Found device(%d) file = %s\n", data.DeviceID, wfd.cFileName);
								SaveItem item;
								item.Content = data;
								BOOL ok = GetFileTime(hFile, NULL, NULL, &item.Time);
								assert(ok);
								CloseHandle(hFile);
								// add to result list
								item.Filename.Set( wfd.cFileName );
								m_saveItems.push_back( item );
							}
							else
							{
								WARNING("failed to open file (%s) to get time\n", wfd.cFileName);
							}
						} while ( FindNextFile(hFind, &wfd) );

						FindClose( hFind );
					}
					else // empty content package is unusual, but possible
					{
						HRESULT err = GetLastError();
						// PCI: get ERROR_FILE_NOT_FOUND if package is empty (delete all user files)
						// PCI: sometimes get ERROR_NOT_READY plugging in/out memory-unit
						ASSERT( err == ERROR_FILE_NOT_FOUND || err == ERROR_NOT_READY);
						if (err == ERROR_NOT_READY)
						{
							WARNING("FindFirstFile (%s) => ERROR_NOT_READY", strFind);
						}
						else
						{
							Debug::Print("FindFirstFile failed (0x%X)\n", err);
						}
					}
				}
				else
				{
					ERROR("Failed");
					SetFailed();
					m_state = End;
				}
			}
			else
			{
				ERROR("Failed");
				SetFailed();
				m_state = End;
			}
		}
		if (enumIndex >= enumCount)
		{
			m_state = EnumNext; // multiple calls to XEnumerate are required to scan all devices
		}
	}

	virtual void Perform()
	{
		switch (m_state)
		{
		case Begin:
			DoBegin();
			break;
		case EnumNext:
			DoEnum();
			break;
		case EnumWait:
			DoEnumWait();
			break;
		case EnumItem:
			DoEnumItem();
			break;
		case AddMaps:
			for( unsigned int i=0; i<m_saveItems.size(); i++ )
			{
				SaveItem& item = m_saveItems[i];
				
				// Todo: can we have two "User1.map" files on HDD and Memory card?

				MapSource source = IdentifyFile( item.Filename.c_str() );

				if( MapManager.FindBySaveItem( item, source ) == NULL )
				{
					MapManager.AddSearchMap( item.Filename, source, &item, m_userIndex );
				}
			}
			this->SetSuccess();
			m_state = End;
			break;
		case End:
			break;
		default:
			ERROR("Unknown search state.");
			break;
		}
	}
};

//-----------------------------------------------------------------------------

// TCR #022: fixed list is faster than IO searching for *.map files?
const char* MapFileNames[] =
{
	"Adventure_01_BH.map",
	"Adventure_02_SS.map",
	"Adventure_03_HT.map",
	"Adventure_04_BH.map",
	"Adventure_05_QR.map",
	"Adventure_06_FM.map",
	"Adventure_07_BF.map",
	"Adventure_08_BI.map",
	"Adventure_09_AV.map",
	"Adventure_10_NG.map",
	"Adventure_11_PC.map",
	"Adventure_12_DB.map",
	"Adventure_13_GB.map",
	"Adventure_14_BoM.map",
	"Adventure_15_MV.map",
	"Adventure_16_TC.map",
	"Adventure_17_AL.map",
	"Adventure_18_SR.map",
	"Adventure_19_SC.map",
	"Adventure_20_SA.map",
	"Adventure_21_MM.map",
	"After_All.map",
	"Apocalypse.map",
	"Chaos.map",
	"Cross_the_Main.map",
	"Desert_Winds.map",
	"Dire_Straits.map",
	"Hex_and_Curses.map",
	"Isla_de_la_Muerte.map",
	"Isles_of_Fear.map",
	"Lagoons.map",
	"Magnificent_7.map",
	"Marauders.map",
	"Mountain_Retreat.map",
	"Native_Wood.map",
	"Northern_Rum.map",
	"One_Too_Few.map",
	"Pain_in_the_Grass.map",
	"Pining_Spirits.map",
	"Quick_or_Dead.map",
	"River_Raiders.map",
	"Rum_Runners.map",
	"Shiver_Me_Timbers.map",
	"Sinking_Feeling.map",
	"Steady_Aim.map",
	"Sunset.map",
	"Tattered_Canvas.map",
	"The_Stache.map",
	"Top_Dog.map",
	"Triumvirate.map",
};

//-----------------------------------------------------------------------------

void MapManagerClass::Search( BYTE userIndex )
{
	// Todo: we should not have to search again if all other map-file manipulation updates the list?

	if (m_officialMaps == false)
	{
		Debug::Print("MapManager searching for official map files.\n");

		TickTimer ticks;
		ticks.Start();

#if 0 // Original file search... was taking 100 milliseconds?

		const char* strFind = "d:\\Maps\\*.map";
		WIN32_FIND_DATA wfd;
		HANDLE hFind = FindFirstFile( strFind, &wfd );
		ASSERT( hFind != INVALID_HANDLE_VALUE );

		if( hFind != INVALID_HANDLE_VALUE )
		{
			do
			{
				// original Certain Affinity maps have unique file names
				if (FindByName( wfd.cFileName ) == NULL)
				{
					AddMap( wfd.cFileName, MapSource::Original );
				}
				else
				{
					// Mapini is already registered?
				}

			} while ( FindNextFile(hFind, &wfd) );

			FindClose( hFind );
		}

#else // optimized list of specific map files

		//char filename[MAX_PATH];
		for (unsigned i=0; i<countof(MapFileNames); ++i)
		{
			const char* filename = MapFileNames[i];
			//sprintf_s<MAX_PATH>( filename, "d:\\Maps\\%s", MapFileNames[i] );
			
			if (FindByName( filename ) == NULL) // official Certain Affinity maps have unique file names
			{
				AddMap( filename, MapSource::Original );
			}
			else
			{
				// Map is already registered?
			}
		}


#endif
		ticks.Stop("Map Search Time");

		m_officialMaps = true;
	}

	// Listen for device changes so we can flush user maps.
	static bool hooked = false;
	if (!hooked)
	{
		extern EventSource DeviceChangeEvents;
		Functor<MapManagerClass> func(this, &MapManagerClass::OnDevicesChanged );
		DeviceChangeEvents.Request( func );
		hooked = true;
	}

	// should me named something more along the lines of ValidateSearch
	// ends up clearing the m_userMapList if userIndex != m_userIndex
	VerifySearch( userIndex );

	if ( m_userMapList.size() == 0 )
	{
		// find user created maps
		// "*.map";
		char userDataPath[MAX_PATH];
		if ( SHGetSpecialFolderPath( g_hWnd, userDataPath, CSIDL_APPDATA, TRUE ) )
		{
			strcat( userDataPath, "\\AgeOfBooty\\*.map" );



			WIN32_FIND_DATA ffd;
			HANDLE hFind = FindFirstFile( userDataPath, &ffd );
			int userIndex = 1;
		   do
		   {
			   // do we need to populate save items here?
			   //SaveItem* si = new SaveItem();
			   //AddMap( ffd.cFileName, MapSource::UserCreated, si );
			   AddMap( ffd.cFileName, MapSource::UserCreated );
			   userIndex++;
		   }
		   while (FindNextFile(hFind, &ffd) != 0);
		}
	}

}

//-----------------------------------------------------------------------------

void MapManagerClass::OnDevicesChanged()
{
	m_devicesChanged = true;
}

void MapManagerClass::ResetDevices()
{
	if (m_devicesChanged) // Todo: preserve shared maps in memory?
	{
		XUID old = m_searchUser;
		SetCurrentUser( INVALID_XUID );
		UserIndex userIndex = UserManager.FindUserIndex( old );
		VerifySearch( userIndex );

		m_devicesChanged = false;
	}
}

//-----------------------------------------------------------------------------

void MapManagerClass::VerifySearch( DWORD userIndex )
{
	UserData* user = UserManager.GetUser( userIndex );
	if (user != NULL)
	{
		// flush maps from any other user
		SetCurrentUser( user->GetXuid() );

		// User-created content is not accessible in Trial version
		if (LicenseManager.GameIsFullVersion())
		{
			if (!HasSearched() && !IsSearching())
			{
				Debug::Print("MapManager searching for saved map files...\n");
				m_search = Searching;
				SearchTask* task = new SearchTask( userIndex );
				TaskManager.AddTask( task );

				// cancel ResetDevice()
				m_devicesChanged = false;
			}
		}
	}
}

//-----------------------------------------------------------------------------

void MapManagerClass::SetCurrentUser(XUID user)
{
	// track which user owns maps and only clear when change requested
	if (user != m_searchUser)
	{
		ASSERT(m_search != Searching);
		m_search = NotSearching;
		m_searchUser = user;

		for (unsigned i=0; i<m_userMapList.size(); ++i)
		{
			MapInfo* info = m_userMapList[i];
			ASSERT( !info->IsBusy() );
			delete info;
		}
		m_userMapList.clear();

		MapListChanged.Send();
	}
}

//-----------------------------------------------------------------------------

void MapManagerClass::AddMap(const char* fname, MapSource mapType, SaveItem *saveItem, BYTE userIndex)
{
	MapId mapId; // Invalid until CRC is calculated

	MapInfo* info = new MapInfo( mapId, fname, mapType );
	
	bool isSaved = (mapType == MapSource::Download || mapType == MapSource::UserCreated || mapType == MapSource::Shared);
	if (isSaved)
	{
		UserMapInfo userInfo;
		userInfo.Init( userIndex, mapType, saveItem );
		info->SetUserMapInfo( &userInfo );
	}

	if (InsertMap( info ) == false)
	{
		ERROR("Unknown map type?");
		delete info;
		return;
	}

	// task pointer is owned by loader
	MapTask* task = new MapTask(info);
	FileLoader.AddTask( task );

	MapListChanged.Send();
}

//-----------------------------------------------------------------------------

bool MapManagerClass::RemoveUserMap( const MapId& id )
{
	MapInfoList::iterator it = m_userMapList.begin();
	for( ; it != m_userMapList.end(); it++ )
	{
		MapInfo *mapInfo = (*it);
		if( mapInfo->GetId() == id )
		{
			delete mapInfo;
			m_userMapList.erase(it);

			MapListChanged.Send();

			return true;
		}
	}

	return false;
}

bool MapManagerClass::RemoveMap( const MapReference& map )
{
	if (map.IsValid())
	{
		MapInfoList* list = GetMapList( map.GetSource() );
		if (list != NULL)
		{
			FOREACH( MapInfoList, (*list), it)
			{
				MapInfo* mapInfo = *it;
				if (map.Equals(mapInfo))
				{
					m_userMapList.erase(it);
					delete mapInfo;
					MapListChanged.Send();
					return true;
				}
			}
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

const MapInfo* MapManagerClass::Find(const MapId& id)
{
	if (id.IsValid())
	{
		if (NumMaps() == 0)
		{
			WARNING("No maps loaded?\n");
		}
		for (unsigned i=0; i<m_mapList.size(); ++i)
		{
			MapInfo* info = m_mapList[i];
			if (info->GetId() == id)
			{
				return info;
			}
		}
		return FindUserMap( id );
	}
	return NULL;
}

//-----------------------------------------------------------------------------

const MapInfo* MapManagerClass::FindUserMap( const MapId& id, bool onlyUserCreated )
{
	if( id.IsValid() )
	{
		if( NumMaps() == 0 )
		{
			WARNING("No maps loaded?\n");
		}
		for( unsigned i=0; i<m_userMapList.size(); ++i)
		{
			const MapInfo* info = m_userMapList[i];
			if( info->GetId() == id)
			{
				if (!onlyUserCreated || (info->GetSource() == MapSource::UserCreated))
				{
					return info;
				}
			}
		}
	}
	return NULL;
}

const MapInfo* MapManagerClass::FindAny( const MapId& id, bool findOrig, bool findUser, bool findShared )
{
	if (id.IsValid())
	{
		if (findOrig)
		{
			for (unsigned i=0; i<m_mapList.size(); ++i)
			{
				MapInfo* info = m_mapList[i];
				if (info->GetId() == id)
				{
					return info;
				}
			}
		}
		if (findUser || findShared)
		{
			for( unsigned i=0; i<m_userMapList.size(); ++i)
			{
				const MapInfo* info = m_userMapList[i];
				if( info->GetId() == id)
				{
					switch (info->GetSource())
					{
					case MapSource::UserCreated:
						if (findUser)
						{
							return info;
						}
						break;
					case MapSource::Shared:
						if (findShared)
						{
							return info;
						}
						break;
					}
				}
			}
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

const MapInfo* MapManagerClass::FindMapBySource( MapId id, MapSource source )
{
	MapInfoList* list = GetMapList( source );
	if (list != NULL)
	{
		for (unsigned i=0; i<list->size(); ++i)
		{
			MapInfo* info = (*list)[i];
			if (info->GetId() == id)
			{
				if (source == info->GetSource()) // distinguish User/Shared maps which are in same list?
				{
					return info;
				}
			}
		}
	}
	return NULL;
}

const MapInfo* MapManagerClass::FindMap(const MapReference& map)
{
	if (map.IsValid())
	{
		MapInfoList* list = GetMapList( map.GetSource() );
		if (list != NULL)
		{
			for (unsigned i=0; i<list->size(); ++i)
			{
				MapInfo* info = (*list)[i];
				if (map.Equals( info ))
				{
					return info;
				}
			}
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

const MapInfo* MapManagerClass::FindByName(const char* fileName)
{
	if (NumMaps() == 0)
	{
		WARNING("No maps loaded?\n");
	}
	for (unsigned i=0; i<m_mapList.size(); ++i)
	{
		MapInfo* info = m_mapList[i];
		const char* chk = info->GetFilename();
		if (stricmp(chk, fileName) == 0)
		{
			if (info->IsValid())
			{
				return info;
			}
		}
	}
#if 0 // Nobody should ever look for user-maps by filename, since there can be duplicates on different devices.
	for(unsigned i=0; i<m_userMapList.size(); ++i)
	{
		MapInfo* info = m_userMapList[i];
		const char* chk = info->GetFilename();
		if (stricmp(chk, fileName) == 0)
		{
			if (info->IsValid())
			{
				return info;
			}
		}
	}
#endif
	return NULL;
}


const MapInfo* MapManagerClass::FindBySaveItem(const SaveItem &item, MapSource source)
{
	if( NumMaps() == 0)
	{
		WARNING("No maps loaded?\n");
	}
	if (source == MapSource::Original || source == MapSource::Download)
	{
		for(unsigned i=0; i<m_mapList.size(); ++i )
		{
			MapInfo * info = m_mapList[i];
			const char* chk = info->GetFilename();
			if( stricmp(chk,item.Filename.c_str()) == 0 )
			{
				if( info->IsValid() )
				{
					const UserMapInfo *userInfo = info->GetUserMapInfo();
					if( userInfo )
					{
						//it's a duplicate if it has the same internal filename and is on the same device.
						if( item.Content.DeviceID == userInfo->m_saveItem.Content.DeviceID )
						{
							return info;
						}
					}
					else // original
					{
						return info;
					}
				}
			}
		}
	}
	else if (source == MapSource::Shared || source == MapSource::UserCreated)
	{
		for(unsigned i=0; i<m_userMapList.size(); ++i )
		{
			MapInfo * info = m_userMapList[i];
			const char* chk = info->GetFilename();
			if( stricmp(chk,item.Filename.c_str()) == 0 )
			{
				if( info->IsValid() )
				{
					const UserMapInfo *userInfo = info->GetUserMapInfo();
					if( userInfo )
					{
						//it's a duplicate if it has the same internal filename and is on the same device.
						if( item.Content.DeviceID == userInfo->m_saveItem.Content.DeviceID )
						{
							return info;
						}
					}
					else
					{
						ERROR("Invalid user map info.\n");
					}
				}
			}
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------

// This should only be used for Name Conflict checks.
// It is possible to get multiple files with the same display name. (ie. memory units)
const MapInfo* MapManagerClass::FindMapByDisplayName( const String<MAX_DISPLAYNAME_LENGTH>& name )
{
	for(unsigned i=0; i<m_mapList.size(); ++i)
	{
		MapInfo* info = m_mapList[i];
		if (name.Equals( info->GetName() ))
		{
			if (info->IsValid())
			{
				return info;
			}
		}
	}
	for(unsigned i=0; i<m_userMapList.size(); ++i)
	{
		MapInfo* info = m_userMapList[i];
		if (name.Equals( info->GetName() ))
		{
			if (info->IsValid() && info->GetSource() == MapSource::UserCreated )
			{
				return info;
			}
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

MapId MapManagerClass::CreateMapInfo( const MapId &mapId, const char* filename, const MapFile &mapFile, const UserMapInfo *userInfo )
{
	MapId result; // default value is invalid
	
	MapSource src = MapSource::UserCreated;
	MapInfo *newInfo = new MapInfo( result, filename, src );
	BinaryWriter binData;
	mapFile.Write( binData );
	newInfo->ThreadLoad( binData.Buffer(), binData.Size() );
	if( newInfo->IsValid() )
	{
		Debug::Print("CreateMapInfo map id: (%s)\n", newInfo->GetId().ToString() );
		newInfo->SetUserMapInfo( userInfo );
		result = newInfo->GetId();
		int size = m_userMapList.size();
		InsertMap( newInfo );
	}
	else
	{
		delete newInfo;
		ERROR("Failed to load binary data from map file (%s)\n", filename );
	}

	return result;
}

//-----------------------------------------------------------------------------

MapId MapManagerClass::CurrentMap()
{
	return Game.Settings.Map;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

#include "Network\Packets.h"

const MapInfo* MapManagerClass::RegisterSharedMap( DWORD userIndex, const MapId& mapId )
{
	UserData* user = UserManager.GetUser( userIndex );
	if (user == NULL)
	{
		ERROR("RegisterSharedMap -invalid user?");
		return NULL;
	}
	MapManager.SetCurrentUser( user->GetXuid() );

	Debug::Print( "RegisterSharedMap = %s\n", mapId.ToString() );
	const MapInfo* info = Find( mapId );
	if (info == NULL)
	{
		Debug::Print("SetBusy = SHARE?\n");
		MapInfo* share = new MapInfo(mapId, "SHARE?", MapSource::Shared);
		share->SetBusy(); // waiting for SendMap packet
		InsertMap(share);
		return share;
	}
	else
	{
		ASSERT_MESSAGE(info->GetSource() == MapSource::Shared, "MapId sharing conflict?");
		return NULL;
	}
	return info;
}

//-----------------------------------------------------------------------------

// pick the next available recent map name
// or find the oldest existing map to replace
void NextRecentName(XCONTENTDEVICEID dev, unsigned userIndex, char fname[MAX_PATH])
{
	if (MapManager.HasSearched() == false)
	{
		ERROR("Must search for existing maps to determine next file index.");
		fname[0] = 0; // empty = invalid save file
		return;
	}

	MapInfoList result;
	MapManager.GetRecentMaps( result );

	// default Share#.map
	int fileIndex = 1;
	if (result.size() > 0)
	{
		FILETIME time[ 1+MAX_SHARE_MAPS ]; // pad [0] slot for 1-based index

		static SYSTEMTIME oldest = { 1968, 6, 0, 29, 0, };
		BOOL ok = SystemTimeToFileTime(&oldest,&time[0]);
		assert(ok != 0);

		// fill unused slots with old time
		for (unsigned i=1; i<countof(time); ++i)
		{
			time[i] = time[0];
		}

		// set time for active slots
		for (unsigned i=0; i<result.size(); ++i)
		{
			const char* fname = result[i]->GetFilename();
			int index = ShareName::Index( fname );
			const UserMapInfo* saveInfo = result[i]->GetUserMapInfo();
			if (saveInfo != NULL) // does file already exist?
			{
				time[index] = saveInfo->m_saveItem.Time;
			}
		}

		// LRU - find the oldest (least recently used) slot
		for (unsigned i=2; i<countof(time); ++i)
		{
			if (CompareFileTime( &time[i], &time[fileIndex] ) < 0)
			{
				fileIndex = i;
			}
		}
	}
	ShareName::Build(fname,fileIndex);
}

//-----------------------------------------------------------------------------

class SaveRecentTask : public BaseTask
{
public:

	SaveRecentTask(UserIndex user, XCONTENTDEVICEID dev, MapId mapId)
	{
		m_userIndex = user;
		m_deviceId = dev;
		m_mapId = mapId;
	}

	void TaskFailed()
	{
	}
	void TaskFinish()
	{
		const MapInfo* info = MapManager.Find( m_mapId );
		if (info == NULL)
		{
			ERROR("missing map?");
			return;
		}

		BinaryWriter data;
		info->GetMapFile().Write( data );

		bool bSuccess = SaveManager.SaveRecentMap(m_userIndex, info, data, m_deviceId);
		ASSERT_MESSAGE(bSuccess, "Save manager failed to save a shared map.\n");			
	}

protected:

	DWORD m_userIndex;
	XCONTENTDEVICEID m_deviceId;
	MapId m_mapId;

	virtual void Perform()
	{
		if (MapManager.IsSearching())
		{
			// Todo: multiple simultaneous tasks can actively perform?
			return; // wait for task to complete
		}

		// Assume that search task was launched and that this task cannot
		// start until all other tasks complete.
		ASSERT( MapManager.HasSearched() );

		const MapInfo* info = MapManager.Find( m_mapId );
		if (info == NULL)
		{
			SetFailed();
			return;
		}

		SetSuccess();
	}
};


//-----------------------------------------------------------------------------

void MapManagerClass::HandlePacket(const SendMapPacket& packet)
{
	MapId mapId = packet.m_mapId;
	const MapInfo* info = Find( mapId );
	if (info == NULL)
	{
		info = RegisterSharedMap( LobbyMode::GetUserIndex(), mapId );
	}
	if (info != NULL)
	{
		MapInfo* shared = const_cast<MapInfo*>( info );
		BinaryReader data;
		packet.GetData( data );
		// Todo: safe to call from main thread?
		shared->ThreadLoad( data.Buffer(), data.Size() );

		// Save shared map to Recent maps list.
		UserIndex userIndex;
		userIndex.Set( LobbyMode::GetUserIndex() );
		ASSERT( userIndex.IsValid() );
		// Todo: how to ask if we have a disk drive?
		XCONTENTDEVICEID dev = UserManager.GetStorageDevice( userIndex );
		// Advanced Feature for HDD (hard drive) owners.
		// Do not save recent files on memory cards
		if( IsHardDrive(dev) )
		{
			VerifySearch( userIndex );

			// Note: SearchTask may still be running
			// and so we cannot immediately get recent map list
			BaseTask* task = new SaveRecentTask( userIndex, dev, mapId );
			TaskManager.AddTask( task );
		}
	}
}

//-----------------------------------------------------------------------------

// pick the next available Downloaded map name
void NextDownloadName(XCONTENTDEVICEID dev, unsigned userIndex, char fname[MAX_PATH])
{
	if (MapManager.HasSearched() == false)
	{
		ERROR("Must search for previously downloaded maps to determine next file index.");
		fname[0] = 0; // empty = invalid save file
		return;
	}

	MapInfoList result;
	MapManager.GetDownloadMaps( result );
	// default DLC#.map
	int fileIndex = DownloadName::StartingPosition;
	if (!result.empty())
	{
		for (unsigned i=0; i<result.size(); ++i)
		{
			MapInfo* info = result[i];
			// safely ignores (-1) for downloaded map with blank filenames that are pending
			int index = DownloadName::Index( info->GetFilename() );
			if (index >= fileIndex)
			{
				fileIndex = index+1;
			}
		}
	}

	DownloadName::Build(fname,fileIndex);
}

//-----------------------------------------------------------------------------

bool MapManagerClass::AddDownloadMap(DWORD userIndex, const void* dataPtr, unsigned dataSize)
{
	BinaryData data;
	data.Add(dataPtr,dataSize);

	MapInfo* info = new MapInfo();
	bool loaded = info->ThreadLoad(data.Buffer(),data.Size());
	if (loaded)
	{
		MapId mapId = info->GetId();
		if (Find(mapId) == NULL)
		{
			char fname[MAX_PATH] = "";
			// Save shared map to Recent maps list.
			// Todo: how to ask if we have a disk drive?
			XCONTENTDEVICEID dev = UserManager.GetStorageDevice( userIndex );
			// Advanced Feature for HDD (hard drive) owners.
			// Do not save recent files on memory cards
			if( IsHardDrive(dev) )
			{
				NextDownloadName(dev, XUSER_INDEX_NONE, fname);
			}

			info->Init(mapId,fname,MapSource::Download);
			InsertMap(info);

			// No filename means keep in memory and don't save.
			if (fname[0] != 0)
			{
				bool bSuccess = SaveManager.SaveDownloadMap(XUSER_INDEX_NONE,info,data,dev);
				ASSERT_MESSAGE(bSuccess, "Save manager failed to save downloaded map.\n");			
				info->SetFilename( fname );

				WCHAR message[256];
				const WCHAR* msg = StringTable::Lookup(IDS_DOWNLOADED_NEW_DLC_MAP);
				swprintf_s( message, countof(message), L"%s\n%s", msg, info->GetName() );
				XuiToast::ShowToast( message );
			}
			return true;
		}
		else
		{
			// Downloaded map already exists.
			// (delete info below and return normally)
		}
	}
	else
	{
		ERROR("Failed to create map from download data.\n");
	}
	delete info;
	return false;
}

//-----------------------------------------------------------------------------

const MapInfo* MapManagerClass::AddUserMap(unsigned userIndex, const char* filename, BinaryData& data)
{
	MapInfo* mapInfo = new MapInfo();
	bool loaded = mapInfo->ThreadLoad(data.Buffer(),data.Size());
	if (loaded)
	{
		MapId mapId = mapInfo->GetId();
		//bool onlyUserCreated = true;
		if (MapManager.FindAny( mapId, true, true, false ) == NULL) // ignore Recent maps
		{
			char buffer[XCONTENT_MAX_FILENAME_LENGTH];
			if (filename == NULL)
			{
				UserName::BuildNextFilename( userIndex, buffer );
				filename = buffer;
			}
			mapInfo->Init( mapId, filename, MapSource::UserCreated );
			InsertMap( mapInfo );
			return mapInfo;
		}
		else
		{
			ERROR("MapId already exists?");
		}
	}
	delete mapInfo;
	return NULL;
}
