#include "stdafx.h"
#include "FileManager.h"
#include "SaveManager.h"

// Singleton
FileManagerClass FileManager;

//-----------------------------------------------------------------------------

bool NameConflictCheck( const String<MAX_DISPLAYNAME_LENGTH> &checkName )
{
	const MapInfo* mapInfo = MapManager.FindMapByDisplayName( checkName );
	bool bNameConflict = false;
	if( mapInfo )
	{
		bNameConflict = true;
	}

	return bNameConflict;
}

bool NameCensorCheck( const String<MAX_DISPLAYNAME_LENGTH> &checkName, DWORD userIndex )
{
	String<255> testString = checkName;
	InputClass::StringVerifyStatus result = Input.IsStringCensored( testString, userIndex );
	return ( result == InputClass::STRING_VERIFY_BAD );
}

//-----------------------------------------------------------------------------

void FileManagerClass::WorkItem::CreateOperation(OperationType operation, const MapInfo* mapInfo, const WCHAR* displayName, DWORD userIndex, FileOpCallback callback, bool ignoreCensored, bool ignoreConflict )
{
	Clear();

	SetDisplayName( displayName );
	m_operation = operation;
	m_map.Init( mapInfo );
	m_userIndex = userIndex;
	m_callback = callback;
	m_ignoreCensor = ignoreCensored;
	m_ignoreConflict = ignoreConflict;

	m_result.Clear();
	m_result.Operation = m_operation;
	m_result.OldMapId = m_map.GetId();
}

//-----------------------------------------------------------------------------
// If "newName" is NULL or empty, the map tries to keep the same name when
// moving from recent to user list.  Otherwise, the map is renamed and moved.
bool FileManagerClass::WorkItem::CreateMoveTask( const MapInfo* mapInfo, const WCHAR* newName, DWORD userIndex, FileOpCallback callback, bool ignoreCensored, bool ignoreConflict )
{
	if( UserManager.GetUser( userIndex ) == NULL )
	{
		ERROR("Invalid user index.\n");
		SetError();
		return false;
	}

	// Use newName parameter if it's not null and not empty, otherwise keep name
	const WCHAR* newFileName = (newName && *newName) ? newName : mapInfo->GetName();

	CreateOperation( FileMove, mapInfo, newFileName, userIndex, callback, ignoreCensored, ignoreConflict );
	m_state = DoDevice;
	
	Update();
	return (m_error == false );
}

bool FileManagerClass::WorkItem::CreateRenameTask( const MapInfo* mapInfo, const WCHAR* displayName, DWORD userIndex, FileOpCallback callback, bool ignoreCensored, bool ignoreConflict )
{
	if( UserManager.GetUser( userIndex ) == NULL )
	{
		ERROR("Invalid user index.\n");
		SetError();
		return false;
	}

	if( mapInfo )
	{
		//similar to move item, however we reuse the same file name
		CreateOperation( FileRename, mapInfo, displayName, userIndex, callback, ignoreCensored, ignoreConflict );
		m_state = DoDevice;
		m_deviceId = mapInfo->GetUserMapInfo()->m_saveItem.Content.DeviceID;
		
		Update();
	}
	else
	{
		SetError();
	}

	return (m_error == false );
}
bool FileManagerClass::WorkItem::CreateDeleteTask( const MapInfo* mapInfo, DWORD userIndex, FileOpCallback callback )
{
	if( UserManager.GetUser( userIndex ) == NULL )
	{
		ERROR("Invalid user index.\n");
		SetError();
		return false;
	}
	Clear();
	m_operation = FileDelete;
	m_userIndex = userIndex;
	m_map.Init( mapInfo );
	m_callback = callback;
	m_state = DoCreate;
	Update();
	return (m_error == false);
}

//-----------------------------------------------------------------------------

// This function blocks until it is done.
ContentPackage* OpenPackage (DWORD userIndex, const XCONTENT_DATA& content)
{
	XCONTENTDEVICEID device = content.DeviceID;
	ASSERT( device != XCONTENTDEVICE_ANY );
	if( IsMemoryCard( device ) )
	{
		Debug::Print("Is memory card?\n");
		userIndex = XUSER_INDEX_NONE;
	}

	ContentPackage* pkg = ContentPackage::GetPackage( device );
	if ( pkg != NULL )
	{
		bool ready = false;

		while (!ready)
		{
			while (pkg->IsBusy()) // Todo: block?
			{
				Sleep(1);
				pkg->Update();
			}
			if (pkg->IsOpen())
			{
				UserData* user = UserManager.GetUser( userIndex );
				XUID xuid = (user != NULL) ? user->GetXuid() : INVALID_XUID;
				if (!pkg->Equals( xuid, content ))
				{
					pkg->Close();
					continue; // wait for package to be ready
				}
				ready = true;
			}
			else
			{
				HRESULT res = pkg->OpenExisting( userIndex, content );
				if (res == ERROR_SUCCESS || res == ERROR_IO_PENDING)
				{
					continue;
				}
				else
				{
					ERROR("Open package failed?");
					break;
				}
			}
		}
		if (ready)
		{
			return pkg;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

void FileManagerClass::WorkItem::Update()
{
	if( m_state != Ready )
	{
		switch(m_state)
		{
		case DoDevice:
			{
				XCONTENTDEVICEID deviceId = UserManager.GetStorageDevice(m_userIndex);
				if (deviceId == XCONTENTDEVICE_ANY && m_deviceId == XCONTENTDEVICE_ANY )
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
					if( m_deviceId == XCONTENTDEVICE_ANY )
					{
						m_deviceId = deviceId;
					}

					m_state = DoCreate;
				}
				break;
			}
		case WaitDevice:
			{
				UserData* user = UserManager.GetUser(m_userIndex);
				XCONTENTDEVICEID deviceId = user->GetStorageDevice();
				if (deviceId != XCONTENTDEVICE_ANY)
				{
					m_deviceId = deviceId;
					m_state = DoCreate;
				}
				else
				{
					if (!Input.IsDeviceSelectorActive())
					{
						m_result.Result = Failed;
						m_state = DoClose;
					}
				}
				break;
			}
		case DoCreate:
			{
				switch( m_operation )
				{
				case FileMove:
					m_state = DoNameCheck;
					break;
				case FileRename:
					m_state = DoNameCheck;
					break;
				case FileDelete:
					m_state = DoOperation;
					break;
				case FileSave:
					m_state = DoClose;
					break;
				default:
					m_state = DoClose;
				}

				break;
			}
		case DoNameCheck:
			{
				String<MAX_DISPLAYNAME_LENGTH> chk = m_displayName;
				bool bConflict = NameConflictCheck( chk );
				if( bConflict && !m_ignoreConflict )
				{
					Debug::Print("NameConflict\n");
					m_result.Result = NameConflict;
					m_state = DoClose;
					break;
				}
				else
				{
					bool bCensored = NameCensorCheck( chk, m_userIndex );
					if( bCensored && !m_ignoreCensor )
					{
						Debug::Print("Censored\n");
						m_result.Result = NameCensored;
						m_state = DoClose;
						break;
					}
				}	

				m_state = DoOperation;
				break;
			}
		case DoOperation:
			{
				switch( m_operation )
				{
				case FileMove:
					m_state = DoFileMove;
					break;
				case FileRename:
					m_state = DoFileMove;
					break;
				case FileDelete:
					m_state = DoFileDelete;
					break;
				case FileSave:
					m_state = DoClose;
					break;
				default:
					{
						ERROR("Unknown Operation\n");
						SetError();
						break;
					}
				}
				break;
			}
		case DoFileMove:
			{
				const MapInfo* mapInfo = MapManager.FindMap( m_map );
				if( mapInfo )
				{
					MapFile mapFile = mapInfo->GetMapFile(); // Todo: dynamic copy?
					ASSERT( !m_displayName.IsEmpty() );
					mapFile.m_header.SetName( m_displayName ); // optional rename
					mapFile.Write( m_data );

					const char* filename = NULL; // pick new name

					if ( m_operation == FileRename )
					{
						// use existing filename (User#.map) to re-save file
						filename = mapInfo->GetFilename();
					}

					// copy to another device
					// Todo: does MapEditorMode need to update m_currentMap?
					const MapInfo* info = SaveManager.SaveUserMap( m_userIndex, filename, m_data, m_deviceId );
					if( info != NULL )
					{
						// Reference able to distinguish Shared & User maps with same MapId!
						m_saveMap.Init( info );
						m_state = WaitSave;
					}
					else
					{
						ERROR("SaveManager failed to save.\n");
						SetError();
					}
				}
				else
				{
					ERROR("MapId invalid.\n");
					SetError();
				}
				break;
			}
		case WaitSave:
			{
				// Todo: verify save was successful?
				if( !SaveManager.IsBusy() )
				{
					const MapInfo* mapInfo = MapManager.FindMap( m_saveMap );
					if( mapInfo != NULL )
					{
						m_state = DoClose;
						m_result.Result = Success;
						m_result.NewMapId = mapInfo->GetId();
						if( m_operation == FileMove )
						{
							m_state = DoFileDelete;
						}
						else
						{
							MapManager.RemoveMap( m_map );
							m_state = DoClose;
						}
					}
					else
					{
						ERROR("Unable to find map.\n");
						SetError();
					}
				}
				break;
			}
		case DoFileDelete:
			{
				Debug::Print("DoFileDelete\n");
				const MapInfo *mapInfo = MapManager.FindMap( m_map );
				if( mapInfo )
				{
					const UserMapInfo *userMapInfo = mapInfo->GetUserMapInfo();
					if( userMapInfo )
					{
						ContentPackage* pkg = OpenPackage( m_userIndex, userMapInfo->m_saveItem.Content );
						if (pkg != NULL)
						{
							char filePath[MAX_PATH];
							pkg->BuildName( filePath, mapInfo->GetFilename() );
							Debug::Print("DeleteFile = %s\n", filePath);
							if( DeleteFile( filePath ) == 0 ) //0 is error
							{
								ERROR("Failed to delete file with error(%d)\n", GetLastError() );
								//SetError();  // don't error out
							}
							// we should always remove the map from the mapmanager, even when the delete fails - 
							// covers the case where the map has already been deleted (outside the app)
							MapManager.RemoveMap( m_map );
							m_result.OldMapId = m_map.GetId();
							m_result.Result = Success;
							m_state = DoClose;
						}
						else
						{
							ERROR("Failed to open package?\n");
							SetError();
						}
					}
					else
					{
						// If there's no UserMapInfo for this map, then we
						// assume it is a recent map that was never saved to
						// disc.  We still want to remove it from the map
						// manager and report a success.
						MapManager.RemoveMap( m_map );
						m_result.OldMapId = m_map.GetId();
						m_result.Result = Success;
						m_state = DoClose;
					}
				}
				else
				{
					ERROR("Invalid map Id.\n");
					SetError();
				}
				break;
			}
		case DoClose:
			{
				//needs to clear before calling the callback
				FileOpCallback callback = m_callback;
				FileOperationComplete result = m_result;
				Clear();
				callback.Call( result );
				break;
			}
		default:
			{
				ERROR("Unknown state.\n");
				SetError();
			}
		}
	}
}
