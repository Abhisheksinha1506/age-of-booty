#include "stdafx.h"
#include "SaveManager.h"
#include "Player\UserManager.h"

#include "Xui\XuiMapList.h"
#include "Xui\XuiSaveMessage.h"

#include <shlobj.h>
#include "boost\lexical_cast.hpp"

// Singleton
SaveManagerClass SaveManager;
EventSource SaveCompleteEvent;
//-----------------------------------------------------------------------------

bool IsMemoryCard(XCONTENTDEVICEID id)
{
/*
	XDEVICE_DATA data;
	if( id != XCONTENTDEVICE_ANY )
	{
		if (XContentGetDeviceData(id,&data) == ERROR_SUCCESS)
		{
			return (data.DeviceType == XCONTENTDEVICETYPE_MU);
		}
		else
		{
			WARNING("Invalid device.\n");
		}
	}
*/	
	return false;
}
//-----------------------------------------------------------------------------

bool IsHardDrive(XCONTENTDEVICEID id)
{
/*
	XDEVICE_DATA data;
	if( id != XCONTENTDEVICE_ANY )
	{
		if (XContentGetDeviceData(id,&data) == ERROR_SUCCESS)
		{
			return (data.DeviceType == XCONTENTDEVICETYPE_HDD);
		}
		else
		{
			WARNING("Invalid device.\n");
		}
	}
*/	
	return true;
}

//-----------------------------------------------------------------------------
// Static Functions
//-----------------------------------------------------------------------------
static void GetFiles( const char * path, XCONTENT_DATA * contentData, int cbBuffer, const char * prefix, unsigned int userIndex, std::vector<SaveItem> & result )
{
	WIN32_FIND_DATA fd;

	std::string wildcard( path );
	wildcard += "\\";
	if ( prefix )
	{
		wildcard += prefix;
	}
	wildcard += "*.*";

	HANDLE h = FindFirstFile( wildcard.c_str(), &fd );
	if ( h != INVALID_HANDLE_VALUE )
	{
		do
		{
			SaveItem si;
			si.Content.DeviceID = 0;
			
			std::wstring wname = boost::lexical_cast< std::wstring, char * >( fd.cFileName );
			
			wstrcpy( si.Content.szDisplayName, wname.c_str() );
			strcpy( si.Content.szFileName, fd.cFileName );

			// need to add file to result vector
			result.push_back( si );

		} while ( FindNextFile( h, &fd ) );
	}
}
/*
static void GetFiles( HANDLE &hEnum, XCONTENT_DATA *contentData, int cbBuffer, const char* prefix, unsigned userIndex, std::vector<SaveItem>& result  )
{
	int prefixLength = (prefix != NULL) ? strlen(prefix) : 0;

	while (true)
	{
		DWORD count = 0;
		// Todo: worry about overlapped IO after the system is working?
		HRESULT ret = 0;//XXX XEnumerate( hEnum, contentData, cbBuffer, &count, NULL );
		if( ret == ERROR_SUCCESS )
		{
			char subName[MAX_PATH] = SAVE_PATH;

			for (unsigned i=0; i<count; ++i)
			{
				XCONTENT_DATA& data = contentData[i];
				const char* fname = data.szFileName;
				if (prefix==NULL || strnicmp(fname,prefix,prefixLength) == 0)
				{
					MountDrive drive;
					DWORD user = userIndex;
					if( IsMemoryCard( data.DeviceID ) )
					{
						user = XUSER_INDEX_NONE;
					}
					if (drive.Open(user, data))
					{
						HANDLE hFile = CreateFile(subName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
						if (hFile != INVALID_HANDLE_VALUE)
						{
							SaveItem item;
							item.Content = data;
							BOOL ok = GetFileTime(hFile, NULL, NULL, &item.Time);
							assert(ok);
							CloseHandle(hFile);
							// add to result list
							result.push_back( item );
						}
						else
						{
							WARNING("failed to open file to get time\n");
						}

						drive.Close();
					}
				}
			}
		}
		else if (ret == ERROR_NO_MORE_FILES)
		{
			break;
		}
		else
		{
			ERROR("XEnumerate failed.\n");
			break;
		}
	}
}
*/
//-----------------------------------------------------------------------------

bool GetSaveGames(unsigned userIndex, const char* prefix, XCONTENTDEVICEID deviceId, std::vector<SaveItem>& result)
{
	result.clear();

	XCONTENT_DATA contentData[ 20 ];
	DWORD cbBuffer = 0;

	char savePath[MAX_PATH];
	if ( SHGetSpecialFolderPath( g_hWnd, savePath, CSIDL_APPDATA, TRUE ) )
	{
		strcat( savePath, "\\AgeOfBooty" );
		SHCreateDirectoryEx( g_hWnd, savePath, NULL );

		GetFiles( savePath, contentData, cbBuffer, prefix, userIndex, result );
		
	}
/*
	HANDLE hEnum = INVALID_HANDLE_VALUE;

	DWORD user = userIndex;
	if( IsMemoryCard( deviceId ) )
	{
		user = XUSER_INDEX_NONE;
	}

	//first enumerate the device for files owned by the user
	Debug::Print("Enumerating user owned files.\n");
	HRESULT ret = XContentCreateEnumerator( user, 
										deviceId,
										XCONTENTTYPE_SAVEDGAME,
										0,
										ARRAYSIZE( contentData ),
										&cbBuffer,
										&hEnum );

	if( ret == ERROR_SUCCESS )
	{
		assert( cbBuffer == sizeof( contentData ) );
		GetFiles( hEnum, contentData, cbBuffer, prefix, userIndex, result );		
	}
	else
	{
		ERROR("device enumerate failed?");
		return false;
	}

	//if we are searching across all devices, you need to search again for files that are
	//unowned (ie. files made on the memory card)
	if( deviceId == XCONTENTDEVICE_ANY )
	{
		HRESULT ret = XContentCreateEnumerator( XUSER_INDEX_NONE, 
												deviceId,
												XCONTENTTYPE_SAVEDGAME,
												0,
												ARRAYSIZE( contentData ),
												&cbBuffer,
												&hEnum );
		if( ret == ERROR_SUCCESS )
		{
			assert( cbBuffer == sizeof( contentData ) );
			GetFiles( hEnum, contentData, cbBuffer, prefix, userIndex, result );
		}
		else
		{
			ERROR("Failed to create Enumerator for XUSER_INDEX_NONE.\n");
		}
	}
*/
	return true;
}

//-----------------------------------------------------------------------------
// SaveMapTask
//-----------------------------------------------------------------------------

bool SaveMapTask::Create(DWORD userIndex, const MapInfo* mapInfo, BinaryData& data, XCONTENTDEVICEID device)
{
	m_userIndex = userIndex;

	m_mapInfo = mapInfo;

	if (mapInfo == NULL)
	{
		ERROR("MapInfo is null.");
		return false;
	}

	const char* fileName = mapInfo->GetFilename();

	const char* packageName = NULL;
	const WCHAR* description = NULL;
	if (DownloadName::IsValid(fileName))
	{
		packageName = DLC_MAP_FILE;
		description = StringTable::Lookup( IDS_DLC_MAPS_DESCRIPTION );
	}
	else if (UserName::IsValid(fileName) || ShareName::IsValid(fileName))
	{
		packageName = USER_MAP_FILE;
		description = StringTable::Lookup( IDS_MYMAPS_DESCRIPTION );
	}
	else
	{
		ERROR("Unexpected save file = %s", fileName);
		return false;
	}

	Init(device,packageName,description);

	m_filename = fileName;
	m_state = DoDevice;
	Perform(); // start updating
	// copy data for delayed writing
	m_data.Put( data.Buffer(), data.Size() );
	return (m_error == false);
}

//-----------------------------------------------------------------------------

bool SaveMapTask::CreateContent()
{
	DWORD userIndex = m_userIndex;
	if (IsMemoryCard(m_contentData.DeviceID))
	{
		// use public storage on memory cards
		// (not associated with a specific user profile)
		// so that players can easily transfer and share files
		userIndex = XUSER_INDEX_NONE;
	}

	/*
	ContentPackage* pkg = ContentPackage::GetPackage( m_contentData.DeviceID );
	if (pkg)
	{
		if (pkg->IsBusy())
		{
			pkg->Update(); // keep waiting and retrying until pending IO completes
			return false;
		}
		DWORD dwErr = ERROR_SUCCESS;
		if (pkg->IsOpen())
		{
			UserData* user = UserManager.GetUser( userIndex ); // actual user index
			XUID newXuid = (user != NULL) ? user->GetXuid() : INVALID_XUID;
			if (!pkg->Equals( newXuid, m_contentData ))
			{
				pkg->Close();
				return false; // keep waiting
			}
		}
		else
		{
			dwErr = pkg->OpenAlways( userIndex, m_contentData );
		}
		if (dwErr == ERROR_SUCCESS)
		{
			return true; // already open
		}
		else if( dwErr != ERROR_IO_PENDING )
		{
			ERROR("XContentCreate failed.\n");
			SetError();
		}
	}
	*/



	return (m_error == false);
}

//-----------------------------------------------------------------------------

bool SaveMapTask::WriteData()
{
	bool result = false;

	ContentPackage* pkg = ContentPackage::GetPackage( m_contentData.DeviceID );
	if (pkg)
	{
		ASSERT( !pkg->IsBusy() );


		char sysFilename[MAX_PATH];
		//pkg->BuildName( sysFilename, m_filename.c_str() );




	
		char savePath[MAX_PATH];
		if ( SHGetSpecialFolderPath( g_hWnd, savePath, CSIDL_APPDATA, TRUE ) )
		{
			strcat( savePath, "\\AgeOfBooty" );
			int error = SHCreateDirectoryEx( g_hWnd, savePath, NULL );

		}

		sprintf_s( sysFilename, MAX_PATH, "%s\\%s", savePath, m_filename.c_str() );
		//std::string fileName = savePath;
		//fileName += "\\";
		//fileName += m_currentFileName;
		//SaveMap( fileName.c_str(), m_mapName, binData );
	





		HANDLE hFile = CreateFile(sysFilename, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		//HANDLE hFile = CreateFile( m_contentData.szFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if( hFile != INVALID_HANDLE_VALUE )
		{
			Debug::Print("Save Manager saving file = (%s)\n", sysFilename );
			DWORD written = 0;
			BOOL ok = WriteFile(hFile, m_data.Buffer(), m_data.Size(), &written, NULL); // TODO: overlapped io!
			if (ok)
			{
				ASSERT( written == m_data.Size() );

				m_saveItem.Content = m_contentData;
				BOOL ok = GetFileTime(hFile, NULL, NULL, &m_saveItem.Time);
				ASSERT(ok == TRUE);
				m_saveItem.Filename = m_filename.c_str();

				if (m_mapInfo)
				{
					UserMapInfo userInfo;
					userInfo.Init( m_userIndex, m_mapInfo->GetSource(), &m_saveItem );
					MapManager.UpdateUserInfo( m_mapInfo, userInfo );
				}

				result = true;
			}
			else
			{
				// Todo: delete invalid file?
				WARNING("SaveManager: WriteFile failed.\n");
				SetError();
			}
			CloseHandle(hFile);
		}
		else
		{
			HRESULT hr = GetLastError();
			ERROR("SaveManager: CreateFile failed. (%s) err=%d\n", sysFilename, hr);
		}
	}

	if (!result)
	{
		SetError();
	}

	return result;
}

//-----------------------------------------------------------------------------

void SaveMapTask::Perform() // TaskUpdate
{
	if (m_state != Ready)
	{
		if (m_error)
		{
			return; // do not continue
		}
		switch (m_state)
		{
			case DoDevice:
				{
					XCONTENTDEVICEID deviceId = UserManager.GetStorageDevice(m_userIndex);
					if (deviceId == XCONTENTDEVICE_ANY && m_contentData.DeviceID == XCONTENTDEVICE_ANY)
					{
						bool ok = UserManager.RequestDevice(m_userIndex);
						if (ok)
						{
							m_state = WaitDevice;
						}
						else
						{
							WARNING("RequestDevice failed.\n");
							SetError();
						}
					}
					else // storage device is selected
					{
						if( m_contentData.DeviceID == XCONTENTDEVICE_ANY )
						{
							m_contentData.DeviceID = deviceId;
						}
						ASSERT( m_contentData.DeviceID != XCONTENTDEVICE_ANY );
						m_state = DoCreate;
					}
				}
				break;
			case WaitDevice:
				{
					// wait until storage device is selected
					UserData* user = UserManager.GetUser(m_userIndex);
					XCONTENTDEVICEID deviceId = user->GetStorageDevice();
					if (deviceId != XCONTENTDEVICE_ANY)
					{
						m_contentData.DeviceID = deviceId;
						m_state = DoCreate;
					}
					else
					{
						if (!Input.IsDeviceSelectorActive())
						{
							// Show failed message
							DisplayAlertDialog(
								XUSER_INDEX_ANY,
								NULL,
								AlertDialogStyle::OK,
								IDS_ALERT_SAVE_FAILED_MESSAGE,
								IDS_ALERT_SAVE_FAILED_TITLE);

							SetError();
						}
					}
				}
				break;
			case DoCreate:
				if (CreateContent())
				{
					m_state = WaitCreate;
				}
				break;
			case WaitCreate:
				{
					/*
					ContentPackage* pkg = ContentPackage::GetPackage( m_contentData.DeviceID );
					if (pkg)
					{
						if (pkg->IsBusy())
						{
							pkg->Update();
							return;
						}
						if (pkg->IsOpen())
						{
							XuiSaveMessage::SignalSaveStarted();

							#ifndef RETAIL_BUILD
								m_timeWriteStarted = Global.GetTime();
							#endif

							m_state = DoWrite;
						}
						else
						{
							WARNING( "Failed to open content package" );
							SetError();
						}
					}
					else
					{
						ERROR("create content failed.");
						SetError();
					}
					*/
					m_state = DoWrite;
				}
				break;
			case DoWrite:
				if (WriteData())
				{
					m_state = DoClose;
				}
				else
				{
					SetError();
				}
				break;
			case DoClose:
				{
					// PCI - try closing after every save to sign package?
					/*
					ContentPackage* pkg = ContentPackage::GetPackage( m_contentData.DeviceID );
					if (pkg)
					{
						pkg->Close();
					}
					*/

					/*
					#ifndef RETAIL_BUILD
						int elapsed_ms = (int)(1000.0f * (Global.GetTime() - m_timeWriteStarted));
						Debug::Print( "Save took %dms", elapsed_ms );
						if( elapsed_ms > 500 )
						{
							ERROR( "Save took %dms.  We don't think this should ever be more than 500ms.", elapsed_ms );
						}
					#endif
					*/
					BaseTask::SetSuccess();
				}
				break;
		}
	}
}

//-----------------------------------------------------------------------------

void SaveMapTask::TaskFailed()
{
	MapManager.RemoveUserMap( m_mapInfo->GetId() );

	// Show failed message
	DisplayAlertDialog(
		XUSER_INDEX_ANY,
		NULL,
		AlertDialogStyle::OK,
		IDS_ALERT_SAVE_FAILED_MESSAGE,
		IDS_ALERT_SAVE_FAILED_TITLE);
}

//-----------------------------------------------------------------------------
// ContentPackage
//-----------------------------------------------------------------------------

std::vector<ContentPackage*> s_packageList;

ContentPackage::ContentPackage(XCONTENTDEVICEID dev)
{
	m_state = Closed;
	m_owner = INVALID_XUID;
	m_deviceId = dev;
	ZeroMemory( &xov, sizeof( xov ) );
}

ContentPackage* ContentPackage::GetPackage( XCONTENTDEVICEID dev )
{
	if (dev == XCONTENTDEVICE_ANY)
	{
		return NULL;
	}

	for (unsigned i=0; i<s_packageList.size(); ++i)
	{
		ContentPackage* pkg = s_packageList[i];
		if (pkg->GetDeviceId() == dev)
		{
			return pkg;
		}
	}

	ContentPackage* newPack = new ContentPackage( dev );
	s_packageList.push_back( newPack );
	return newPack;
}

bool ContentPackage::Equals(XUID xuid, const XCONTENT_DATA& data)
{
	if ( m_state == Invalid )
	{
		return false;
	}
	if (IsMemoryCard(data.DeviceID))
	{
		xuid = INVALID_XUID; // Plunder stores files on Memory Cards as not associated with specific users
	}
	if (m_owner == xuid)
	{
		if ( m_deviceId == data.DeviceID )
		{
			if ( m_contentData.dwContentType == data.dwContentType )
			{
				// Allow description text to be different.
				//if ( wcscmp( m_contentData.szDisplayName, data.szDisplayName )==0 )
				{
					if (strcmp( m_contentData.szFileName, data.szFileName )==0 )
					{
						return true;
					}
				}
			}
		}
	}
	return false;
}

DWORD ContentPackage::Open(DWORD userIndex, const XCONTENT_DATA& contentData, DWORD flag)
{
	return E_FAIL;
/*
	// Allow opening with XUSER_INDEX_NONE for non-owned content packages.
	XUID newXuid = INVALID_XUID;
	UserData* user = UserManager.GetUser( userIndex );
	if (user != NULL)
	{
		newXuid = user->GetXuid();
	}

	switch (m_state)
	{
	case Closed:
		m_contentData = contentData;
		break;
	case Created:
		if (Equals( newXuid, contentData ))
		{
			return ERROR_SUCCESS; // okay, already created
		}
		ERROR("Different package already open.");
		return ERROR_ACCESS_DENIED;
	default:
		ERROR("Not ready.");
		return ERROR_ACCESS_DENIED;
	}

	m_owner = newXuid;

	ASSERT( XHasOverlappedIoCompleted( &xov ) );
	ZeroMemory( &xov, sizeof( xov ) );

	Debug::Print("XContentCreate USER(%d) DEVICE(%d) = %s\n", userIndex, m_contentData.DeviceID, m_contentData.szFileName);

	char driveName[MAX_PATH];
	BuildName(driveName);

	HRESULT dwErr = XContentCreate( userIndex, driveName, &m_contentData, 
								  flag | XCONTENTFLAG_ALLOWPROFILE_TRANSFER, 
								  NULL, NULL, &xov );
	m_state = Creating;
	ASSERT( dwErr == ERROR_IO_PENDING );
	return dwErr;
*/

}

bool ContentPackage::Close()
{
	if (m_state == Created)
	{
	/* XXX
		Debug::Print("XContentClose\n");
		ZeroMemory( &xov, sizeof( xov ) );

		char driveName[MAX_PATH];
		BuildName(driveName);

		HRESULT hr = XContentClose(driveName, &xov);
		if (hr == ERROR_IO_PENDING)
		{
			m_state = Closing;
			return true;
		}
		m_state = Closed;
		return false;
	*/
	}
	else
	{
		ASSERT(m_state == Created);
	}
	return (m_state == Closed);
}

HRESULT ContentPackage::Update()
{
	HRESULT hresult = S_OK;

	switch (m_state)
	{
	case Closed:
		break;
	case Creating:
		if( 1 )//XHasOverlappedIoCompleted( &xov ) )
		{
			DWORD result;
			HRESULT hr = S_OK;//XGetOverlappedResult( &xov, &result, false );
			if (hr == S_OK)
			{
				m_state = Created;
			/* XXX
				if (result == ERROR_SUCCESS)
				{
					m_state = Created;
				}
				else if (result == XCONTENT_CREATED_NEW || result == XCONTENT_OPENED_EXISTING)
				{
					m_state = Created;
				}
				else
				{
					ERROR("overlapped IO failed = %d", result);
					m_state = Closed;
				}
			*/
			}
			else
			{
				// Todo: you can force this to happen by yanking out a memory unit while save is happening?
				// This also happens when users have corrupted content packages
				WARNING("XGetOverlappedResult failed = %d", hr);
				m_state = Closed;
				hresult = hr;
			}
		}
		else
		{
			return ERROR_IO_PENDING;
		}
		break;
	case Created:
		break;
	case Closing:
		if( XHasOverlappedIoCompleted( &xov ) )
		{
			DWORD result = 0;
			HRESULT hr = S_OK;//XGetOverlappedResult( &xov, &result, false );
			ASSERT(hr == S_OK && result == ERROR_SUCCESS);
			m_state = Closed;
		}
		else
		{
			return ERROR_IO_PENDING;
		}
		break;
	default:
		ERROR("ContentPackage unknown state.");
		break;
	}

	return hresult;
}

//-----------------------------------------------------------------------------
// SaveManagerClass
//-----------------------------------------------------------------------------

const MapInfo* SaveManagerClass::SaveUserMap(unsigned userIndex, const char* filename, BinaryData& data, XCONTENTDEVICEID device)
{
	const MapInfo* mapInfo = MapManager.AddUserMap( userIndex, filename, data );
	if (mapInfo != NULL)
	{
		if (Save(userIndex,mapInfo,data,device))
		{
			return mapInfo;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

bool SaveManagerClass::Save(unsigned userIndex, const MapInfo* mapInfo, BinaryData& data, XCONTENTDEVICEID device)
{
	SaveMapTask* task = new SaveMapTask();
	if (task != NULL)
	{
		if (task->Create(userIndex, mapInfo, data, device))
		{
			TaskManager.AddTask( task );
			return true;
		}
		else
		{
			delete task;
		}
	}
	return false;
}
