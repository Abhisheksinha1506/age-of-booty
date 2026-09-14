#include "stdafx.h"
#include "XuiMapList.h"

#include "World\MapManager.h"
#include "Modes\MapEditorMode.h"
#include "XuiMapOptionsMenu.h"

//CustomXuiDialog
#include "Xui\CustomXuiDialog.h"
#include "Xui\XuiRenameMapDialog.h"
#include "Xui\XuiCensoredDialog.h"
#include "Xui\XuiMiniMapImage.h"
#include "Ui\StringTable.h"
#include "Util\Events.h"
#include "Util\LicenseManager.h"

#include "Network\NetSession.h"

//static
XuiChooseMap* XuiChooseMap::instance = NULL;

extern EventSource DeviceChangeEvents;
///////////////////////////////////////////////////////////////////////////////
//XuiChooseMap/////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
//public functions
//Closes the map browser
void XuiChooseMap::NavigateBack()
{
	HXUIOBJ back = XuiSceneGetBackScene( m_XuiChooseMap );
	XuiSceneNavigateBack( m_XuiChooseMap, back, XUSER_INDEX_ANY );
}
EventSourceType<const MapInfo*>& XuiChooseMap::GetFileLoadEvent()
{
	return MapManager.FileLoadEvent;
}
EventSourceSignal& XuiChooseMap::GetUserChangedEvent()
{
	return UserManager.UserChanged;
}
EventSource& XuiChooseMap::GetDeviceChangedEvent()
{
	return DeviceChangeEvents;
}
InputClass::KeyboardCallback XuiChooseMap::KeyboardInputFunctor()
{
	return Functor1<XuiChooseMap, KeyboardRequestResult&>(this,&XuiChooseMap::OnKeyboardInput);
}
XuiDialogCallback XuiChooseMap::HandleDialogFunctor()
{
	return Functor1<XuiChooseMap,XuiDialogReturnStruct&>(this,&XuiChooseMap::HandleDialog);
}
FileManagerClass::FileOpCallback XuiChooseMap::FileOperationCompleteFunctor()
{
	return Functor1<XuiChooseMap, FileManagerClass::FileOperationComplete&>(this, &XuiChooseMap::OnFileOperationComplete );
}
FunctorSignal<XuiChooseMap> XuiChooseMap::UsersChangedFunctor()
{
	return FunctorSignal<XuiChooseMap>(this, &XuiChooseMap::OnUsersChanged );
}
BaseFunctor0 XuiChooseMap::DeviceChangedFunctor()
{
	return Functor<XuiChooseMap>(this, &XuiChooseMap::OnDevicesChanged );
}
BaseFunctor1<const MapInfo*> XuiChooseMap::FileLoadFunctor()
{
	return Functor1<XuiChooseMap, const MapInfo*>(this, &XuiChooseMap::OnFileLoad );
}

Functor<XuiChooseMap> XuiChooseMap::UpdateFunctor()
{
	return Functor<XuiChooseMap>(this, &XuiChooseMap::OnUpdate );
}

//=============================================================================

XuiChooseMap::XuiChooseMap() : CustomXuiClass( L"ChooseMap", XUI_CLASS_SCENE )
{ 
	assert( instance == NULL );
	instance = this;
	InitializeMembers();
	m_officialMaps = new XuiOfficialMapList( this );
	m_userMaps = new XuiUserMapList( this );
	m_recentMaps = new XuiRecentMapList( this );

	m_userIndex = XUSER_INDEX_NONE;

	m_dirty = true;

	Functor<XuiChooseMap> func(this,&XuiChooseMap::SetDirty);
	MapManager.MapListChanged.Request( func );
}

XuiChooseMap::~XuiChooseMap() 
{ 
	Functor<XuiChooseMap> func(this,&XuiChooseMap::SetDirty);
	MapManager.MapListChanged.Cancel( func );

	if( m_officialMaps )
	{
		delete m_officialMaps;
		m_officialMaps = NULL;
	}

	if( m_userMaps )
	{
		delete m_userMaps;
		m_userMaps = NULL;
	}

	if( m_recentMaps )
	{
		delete m_recentMaps;
		m_recentMaps = NULL;
	}

	instance = NULL;
}

HRESULT XuiChooseMap::CreateInstance( HXUIOBJ hObj ) 
{ 
	// It's expected that there's only one instance
	// of this class in existence at any given time
	if (m_XuiChooseMap != NULL)
	{
		ERROR("singleton!\n");
		return E_FAIL;
	}

	if (!Network.IsServer())
	{
		return E_ACCESSDENIED;
	}

	return S_OK;
}

void XuiChooseMap::OnUpdate()
{
	if (MapManager.m_devicesChanged)
	{
		MapManager.ResetDevices();
	}

	if (m_dirty)
	{
		RefreshLists();
	}

	MapId mapId = GetSelectedMapId();
	if (mapId != m_currentMap)
	{
		UpdateMapInfo( mapId );
		m_currentMap = mapId;
	}
}

extern EventSource SaveCompleteEvent;
void XuiChooseMap::HandleDestroy( HXUIOBJ hObj )
{ 
	InitializeMembers();
	if( Game.EditorMode )
	{
		MapEditorMode::Instance->DeactivateMenu();
	}
	else
	{
		Game.UpdateProfile();
	}

	GetFileLoadEvent().Cancel( FileLoadFunctor() );
	GetUserChangedEvent().Cancel( UsersChangedFunctor() );
	GetDeviceChangedEvent().Cancel( DeviceChangedFunctor() );
	Timing.PerFrame.Cancel( UpdateFunctor() );
}

bool XuiChooseMap::HandleInit( HXUIOBJ hObj, void* data )
{ 
	InitializeMembers();
	m_XuiChooseMap = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_officialMapsObj, "OfficialMaps" },
		{ &m_userMapsObj, "UserMaps" },
		{ &m_recentMapsObj, "RecentMaps" },
		{ &m_mapStats, "MapStats" },
		{ &m_mapNameText, "mapNameText" },
		{ &m_heightText, "heightText" },
		{ &m_widthText, "widthText" },
		{ &m_townsText, "townsText" },
		{ &m_basesText, "basesText" },
		{ &m_caIconImage, "caIconImage" },
		//{ &m_XButtonReceiver, "XButtonReceiver" },
		{ &m_miniMap, "MiniMapImage" },

		//XXX
		// the following lines were added to the pc build so that
		// the user can switch between player map categories and
		// options and save functionality using the mouse

		{ &m_RecentMapButton, "RecentMapsButton" },
		{ &m_MyMapsButton, "MyMapsButton" },
		{ &m_OfficialMapButton, "OfficialMapsButton" },
		{ &m_MapListTabs, "MapList" }
		//{ &m_MapOptionsButton, "MapOptionsButton" },
		//{ &m_SaveToMyMapsButton, "SaveToMyMapsButton" }

	};

	Xui.FindChildren( m_XuiChooseMap, itemList, countof(itemList), NULL );

	m_userIndex = XUSER_INDEX_ANY;

	//If we've recieved map list data use it to get the the associated user.
	if( data != NULL )
	{
		const MapListData* listData = static_cast<MapListData*>(data);
		m_userIndex = listData->userIndex;
	}

	//if the user has changed, refresh the maps.
	MapManager.Search( m_userIndex );

	RefreshLists();
	
	if (Game.EditorMode)
	{
		MapEditorMode::Instance->ActivateMenu();
	}

	GetFileLoadEvent().Request( FileLoadFunctor() );
	GetUserChangedEvent().Request( UsersChangedFunctor() );
	GetDeviceChangedEvent().Request( DeviceChangedFunctor() );
	Timing.PerFrame.Request( UpdateFunctor() );

	return false; // ie. okay, but not completely handled
}


bool XuiChooseMap::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{ 
	//we could get here either when the user presses A on a button
	//or if the user presses X Anywhere, first step is to decide
	//which case this is.
	MapId map_to_load = MapId::Invalid;

	bool loadMapResult = false;
	bool bHandled = false;


	if ( hObj == m_OfficialMapButton )
	{
		m_officialMaps->OnSetFocus( NULL );
		XuiTabSceneGoto( m_MapListTabs, 0, TRUE );
	}
	else if ( hObj == m_MyMapsButton )
	{
		m_userMaps->OnSetFocus( NULL );
		XuiTabSceneGoto( m_MapListTabs, 1, TRUE );
	}
	else if ( hObj == m_RecentMapButton )
	{
		m_recentMaps->OnSetFocus( NULL );
		XuiTabSceneGoto( m_MapListTabs, 2, TRUE );
	}
	else if( hObj == m_XButtonReceiver ||
				hObj == m_MapOptionsButton ||
				hObj == m_SaveToMyMapsButton )
	{
		//if the XButton Receiver was triggered 
		switch( m_activeList )
		{
		case MAPLIST_OFFICIAL:
			{
				break;
			}
		case MAPLIST_USER:
			{
				//in the user list the XButton launches the map options menu.
				//ToDo: CustomXuiDialog this?
				int selected = XuiListGetCurSel( m_userMapsObj, NULL );
				if( selected >= 0 )
				{
					if (LicenseManager.GameIsFullVersion())
					{
						MapId mapId = m_userMaps->GetItem( selected );
						const MapInfo* mapInfo = MapManager.FindAny(mapId, false, true, false );
						XuiMapOptionsMenuData data;
						data.map.Init( mapInfo );
						HXUIOBJ gOpts = Xui.SceneCreate( "MapOptionsMenu.xur", PlayerId::Invalid, &data );
						bool bStayVisible = true;
						XuiSceneNavigateForward( m_XuiChooseMap, bStayVisible, gOpts, controller_index );
					}
					else
					{
						LicenseManager.DisplayFeatureProhibitedInTrialVersionUI(
							controller_index,
							m_XuiChooseMap);
					}
				}
			}
			break;
		case MAPLIST_RECENT:
			{
				//in the recent list the XButton attempts to save a recent map to the user list.
				int selected = XuiListGetCurSel( m_recentMapsObj, NULL );
				if( selected >= 0 )
				{
					if (LicenseManager.GameIsFullVersion())
					{
						MapId id = m_recentMaps->GetItem( selected );
						const MapInfo* mapInfo = MapManager.FindAny(id, false, false, true );
						MapReference map;
						map.Init( mapInfo );
						MoveRecentMap( map );
					}
					else
					{
						LicenseManager.DisplayFeatureProhibitedInTrialVersionUI(
							controller_index,
							m_XuiChooseMap);
					}
				}
			}
			break;
		}
	}
	else if( hObj == m_officialMapsObj )
	{
		int selected = XuiListGetCurSel( m_officialMapsObj, NULL );
		map_to_load = m_officialMaps->GetItem( selected );
	}
	else if( hObj == m_userMapsObj )
	{
		int selected = XuiListGetCurSel( m_userMapsObj, NULL );
		map_to_load = m_userMaps->GetItem( selected );
	}
	else if( hObj == m_recentMapsObj )
	{
		int selected = XuiListGetCurSel( m_recentMapsObj, NULL );
		map_to_load = m_recentMaps->GetItem( selected );
	}

	// If map_to_load has been set try to load it if we can
	if (map_to_load.IsValid())
	{
		bool try_to_load = true;

		// Don't allow maps with censored names to be played on Live
		if (Network.IsServer() && Network.GetSession()->IsLive())
		{
			// Check user created and shared maps for inappropriate names
			const MapInfo* info = MapManager.Find( map_to_load );
			if ((info != NULL) && (info->GetSource() == MapSource::UserCreated || info->GetSource() == MapSource::Shared))
			{
				String<MAX_DISPLAYNAME_LENGTH> chk = info->GetName();
				bool censored = NameCensorCheck( chk, controller_index );
				if (censored)
				{
					// If the map someone tried to load was inappropriate,
					// show an alert dialog explaining what happened
					map_to_load = MapId::Invalid;
					DisplayAlertDialog(
						controller_index,
						hObj,
						AlertDialogStyle::OK,
						IDS_MAP_CENSORED_ON_LIVE );
				}
			}
		}

		if( map_to_load.IsValid() )
		{
			loadMapResult = LoadMap( map_to_load, controller_index );
		}
	}

	//if we've loaded a map verify the MapManager has loaded it.
	if( loadMapResult )
	{
		if( MapManager.IsLoaded( map_to_load ) )
		{
			bHandled = true;
		}
	}

	//if we've successfully handled the input, then we can navigate back
	if( bHandled )
	{
		NavigateBack();
	}

	return bHandled; 
}

//-----------------------------------------------------------------------------

MapId XuiChooseMap::GetSelectedMapId()
{
	MapId newMap = MapId::Invalid;

	switch( m_activeList )
	{
	case MAPLIST_OFFICIAL:
		{
			unsigned int selected = XuiListGetCurSel( m_officialMapsObj, NULL );
			newMap = m_officialMaps->GetItem( selected );
			break;
		}
	case MAPLIST_USER:
		{
			unsigned int selected = XuiListGetCurSel( m_userMapsObj, NULL );
			newMap = m_userMaps->GetItem( selected );
			break;
		}
	case MAPLIST_RECENT:
		{
			unsigned int selected = XuiListGetCurSel( m_recentMapsObj, NULL );
			newMap = m_recentMaps->GetItem( selected );
			break;
		}
	}
	return newMap;
}

//-----------------------------------------------------------------------------

void XuiChooseMap::UpdateMapInfo (MapId mapId)
{
	Debug::Print( "UpdateMapInfo %s\n", mapId.ToString() );

	XuiMiniMapImage* image = XuiMiniMapImage::FromObject( m_miniMap );
	if (image != NULL)
	{
		image->SetMapId( mapId );
	}

	const MapInfo *mapInfo = MapManager.Find( mapId );
	if( mapInfo )
	{
		const MapFile &mapFile = mapInfo->GetMapFile();
		int numTowns = mapFile.m_header.NumTowns();
		int numBases = mapFile.m_header.NumLairs();
		int mapWidth = mapFile.m_header.Width();
		int mapHeight = mapFile.m_header.Height();

		m_mapNameText.SetText( mapInfo->GetName() );
		m_heightText.SetText( mapHeight );
		m_widthText.SetText( mapWidth );
		m_basesText.SetText( numBases );
		m_townsText.SetText( numTowns );
	}
	else
	{
		WCHAR noMapSelectedString[256];
		m_mapNameText.SetText(InterfaceStringBuildFromId(noMapSelectedString, countof(noMapSelectedString), IDS_NO_MAP_SELECTED_CHOOSE_MAP_NAME));
		m_heightText.SetText( "" );
		m_widthText.SetText( "" );
		m_basesText.SetText( "" );
		m_townsText.SetText( "" );
	}
}

//-----------------------------------------------------------------------------

void XuiChooseMap::RefreshLists()
{
	m_officialMaps->UpdateList();
	m_userMaps->UpdateList();
	m_recentMaps->UpdateList();

	m_dirty = false;
}

void XuiChooseMap::SetCurrentList( XuiChooseMap::MapListEnum mapList )
{ 
	m_activeList = mapList;
	XuiBaseChooseMapPage *mapPage = NULL;
	HXUIOBJ hObj = NULL;
	switch( m_activeList )
	{
	case MAPLIST_OFFICIAL:
		{
			SetOfficial(true);
			mapPage = m_officialMaps;
			hObj = m_officialMapsObj;
			break;
		}
	case MAPLIST_USER:
		{
			SetOfficial(false);
			mapPage = m_userMaps;
			hObj = m_userMapsObj;
			break;
		}
	case MAPLIST_RECENT:
		{
			SetOfficial(false);
			mapPage = m_recentMaps;
			hObj = m_recentMapsObj;
			break;
		}
	}
}

void XuiChooseMap::SetOfficial(bool official)
{
	m_caIconImage.SetVisible(official);
}

bool XuiChooseMap::DeleteMap(const MapReference& map, BYTE controllerIndex )
{
#if 0 // it's okay to have a deleted map in memory
	if( MapManager.IsLoaded( mapId ) ) // is map currently loaded in world?
	{
		MapId newMap = MapManager.GetDefaultMap();
		LoadMap( newMap, controllerIndex );
	}
#endif
	const MapInfo* mapInfo = MapManager.FindMap( map );
	if (mapInfo != NULL)
	{
		FileManager.DeleteMap( mapInfo, GetUserIndex(), FileOperationCompleteFunctor() );
		return true;
	}
	return false;
}

//----------------------------------------------------------------------------=
// "newName" is an optional parameter for changing the name of the map being
// moved.  This is used for when we already have a user map with the same name
// as a recent map.  If "newName" is empty, the original map name is used.
bool XuiChooseMap::MoveRecentMap( const MapInfo* mapInfo, String<MAX_DISPLAYNAME_LENGTH> newName, bool ignoreCensor )
{
	bool bResult = false;
	if( mapInfo )
	{
		bResult = FileManager.MoveMap( mapInfo, newName, GetUserIndex(), FileOperationCompleteFunctor(), ignoreCensor );			
		if( bResult )
		{
			m_currentOperands.m_map.Init( mapInfo );
			m_currentOperands.m_name = mapInfo->GetName();
			m_currentOperands.m_operation = FileManagerClass::FileMove;
		}
	}

	return bResult;
}

bool XuiChooseMap::MoveRecentMap( const MapInfo* mapInfo, bool ignoreCensor )
{
	return MoveRecentMap( mapInfo, "", ignoreCensor );
}

bool XuiChooseMap::MoveRecentMap( const MapReference& map, String<MAX_DISPLAYNAME_LENGTH> newName, bool ignoreCensor )
{
	const MapInfo *mapInfo = MapManager.FindRecentMap( map.GetId() );
	if( mapInfo )
	{
		return MoveRecentMap( mapInfo, newName, ignoreCensor );
	}
	return false;
}

bool XuiChooseMap::MoveRecentMap( const MapReference& map, bool ignoreCensor )
{
	return MoveRecentMap( map, "", ignoreCensor );
}

//----------------------------------------------------------------------------=

bool XuiChooseMap::RenameUserMap( const MapReference& map, const String<MAX_DISPLAYNAME_LENGTH> &newName, bool ignoreCensor, bool launchKeyboard )
{
	bool bResult = false;

	m_currentOperands.m_map = map;
	m_currentOperands.m_name = newName;
	m_currentOperands.m_operation = FileManagerClass::FileRename;

	if( launchKeyboard )
	{
		WCHAR renameMapTitleString[256];
		WCHAR renameMapMessageString[256];
		
		InterfaceStringBuildFromId(renameMapTitleString, countof(renameMapTitleString), IDS_MAP_EDITOR_RENAME_TITLE);
		InterfaceStringBuildFromId(renameMapMessageString, countof(renameMapMessageString), IDS_MAP_EDITOR_RENAME_MESSAGE);
		Input.RequestKeyboardInput(KeyboardInputFunctor(), GetUserIndex(), 0, m_currentOperands.m_name, renameMapTitleString, renameMapMessageString, MAX_DISPLAYNAME_LENGTH);
	}
	else
	{
		const MapInfo *mapInfo = MapManager.FindMap( map );
		if( mapInfo )
		{
			if( wstricmp( m_currentOperands.m_name, mapInfo->GetName() ) == 0 )
			{
				WARNING("Attempting to rename to the same name.\n");
			}
			else
			{
				bResult = FileManager.RenameMap( mapInfo, m_currentOperands.m_name, GetUserIndex(), FileOperationCompleteFunctor(), ignoreCensor );
				if( !bResult )
				{
					ERROR("Rename Map failed\n");
				}
			}
		}
	}

	return bResult;
}

//callbacks
//ToDo: Type specific functor?
void XuiChooseMap::OnFileLoad( const MapInfo *mapInfo )
{
	if( mapInfo )
	{
		if( mapInfo->IsValid() )
		{
			switch( mapInfo->GetSource() )
			{
			case MapSource::Download: // treat Downloaded maps the same as Original maps
			case MapSource::Original:
				{
					bool bUseTime = false;
					bool bRes = m_officialMaps->SetMapId( mapInfo, bUseTime);
					if( !bRes )
					{
						WARNING("XuiMapList: Unable to set official map ID for (%s).  It was probably already loaded.\n", mapInfo->GetFilename());
					}
					break;
				}
			case MapSource::UserCreated:
				{
					bool bUseTime = false;
					bool bRes = m_userMaps->SetMapId( mapInfo, bUseTime );
					if( !bRes )
					{
						WARNING("XuiMapList: Unable to set user map ID for (%s).\n", mapInfo->GetFilename());
					}
					break;
				}
			case MapSource::Shared:
				{
					bool bUseTime = true;
					bool bRes = m_recentMaps->SetMapId( mapInfo, bUseTime);
					if( !bRes )
					{
						WARNING("XuiMapList: Unable to set recent map ID for (%s).\n", mapInfo->GetFilename());
					}
					break;
				}
			default:
				{
					ERROR("XuiMapList: Unknown map source.\n");
				}
			}
		}
	}
}

void XuiChooseMap::OnFileOperationComplete( FileManagerClass::FileOperationComplete &fileOp )
{
	XuiDialogInputStruct dialogInput= { HandleDialogFunctor() };
	
	switch( fileOp.Operation )
	{
	case FileManagerClass::FileMove:
		{
			switch( fileOp.Result )
			{
			case FileManagerClass::NameCensored:
				{
					Xui.DisplayDialog( "CensoredDialog.xur", PlayerId::Invalid, &dialogInput, m_XuiChooseMap, GetUserIndex() );
					break;
				}
			case FileManagerClass::NameConflict:
				{
					Xui.DisplayDialog( "MapNameConflict.xur", PlayerId::Invalid, &dialogInput, m_XuiChooseMap, GetUserIndex() );
					break;
				}
			case FileManagerClass::Success:
				{
					m_currentOperands.Clear();
					Debug::Print("FileMove success.\n");
					m_userMaps->AddItem( fileOp.NewMapId, false );
					m_recentMaps->UpdateList();
					m_recentMaps->SelectItem( 0 );
					m_userMaps->UpdateList();
					m_userMaps->SelectItem( fileOp.NewMapId );
					break;
				}
			default:
				{
					Debug::Print("Unknown return value?\n");
					break;
				}
			}
			break;
		}
	case FileManagerClass::FileRename:
		{
			switch (fileOp.Result )
			{
			case FileManagerClass::NameCensored:
				{
					Xui.DisplayDialog( "CensoredDialog.xur", PlayerId::Invalid, &dialogInput, m_XuiChooseMap, GetUserIndex() );
					break;
				}
			case FileManagerClass::NameConflict:
				{
					Xui.DisplayDialog( "MapNameConflict.xur", PlayerId::Invalid, &dialogInput, m_XuiChooseMap, GetUserIndex() );
					break;
				}
			case FileManagerClass::Success:
				{
					m_currentOperands.Clear();
					Debug::Print("Rename success.\n");
					m_userMaps->AddItem( fileOp.NewMapId, false );
					m_userMaps->UpdateList();
					m_userMaps->SelectItem( fileOp.NewMapId );
					break;
				}
			}
			break;
		}
	case FileManagerClass::FileDelete:
		{
			switch( fileOp.Result )
			{
			case FileManagerClass::Success:
				{
					m_currentOperands.Clear();
					Debug::Print("File delete success!\n");

					m_userMaps->UpdateList();
					m_recentMaps->UpdateList();
					break;
				}
			default:
			case FileManagerClass::Failed:
				{
					m_currentOperands.Clear();
					break;
				}
			}
			break;
		}
	}
}

void XuiChooseMap::HandleDialog(XuiDialogReturnStruct &result)
{
	if( result.m_classId == XuiRenameMapDialog::StaticClassId() )
	{
		if( result.m_resultEnum == result.DIALOG_RESULT_OK )
		{
			assert( m_currentOperands.m_map.IsValid() );
			const MapInfo *mapInfo = MapManager.FindMap( m_currentOperands.m_map );
			if( mapInfo )
			{
				WCHAR mapNameConflictTitleString[256];
				WCHAR mapNameConflictMessageString[256];
				
				InterfaceStringBuildFromId(mapNameConflictTitleString, countof(mapNameConflictTitleString), IDS_MAP_NAME_CONFLICT_TITLE);
				InterfaceStringBuildFromId(mapNameConflictMessageString, countof(mapNameConflictMessageString), IDS_MAP_NAME_CONFLICT_MESSAGE);
				Input.RequestKeyboardInput( KeyboardInputFunctor(), GetUserIndex(), 0, m_currentOperands.m_name, mapNameConflictTitleString, mapNameConflictMessageString, MAX_DISPLAYNAME_LENGTH );
			}
		}
		else
		{
			m_currentOperands.Clear();
		}
	}
	else if( result.m_classId == XuiCensoredDialog::StaticClassId() )
	{
		assert( m_currentOperands.m_map.IsValid() );
		switch( result.m_resultEnum )
		{
		case XuiDialogReturnStruct::DIALOG_RESULT_OK:
			{
				const MapInfo *mapInfo = MapManager.FindMap( m_currentOperands.m_map );
				if( mapInfo )
				{
					WCHAR renameMapTitleString[256];
					WCHAR renameMapMessageString[256];
					
					InterfaceStringBuildFromId(renameMapTitleString, countof(renameMapTitleString), IDS_MAP_EDITOR_RENAME_TITLE);
					InterfaceStringBuildFromId(renameMapMessageString, countof(renameMapMessageString), IDS_MAP_EDITOR_RENAME_MESSAGE);
					Input.RequestKeyboardInput( KeyboardInputFunctor(), GetUserIndex(), 0, m_currentOperands.m_name, renameMapTitleString, renameMapMessageString, MAX_DISPLAYNAME_LENGTH );
				}
				break;
			}
		case XuiDialogReturnStruct::DIALOG_RESULT_CANCEL:
			{
				m_currentOperands.Clear();
				break;
			}
		case XuiDialogReturnStruct::DIALOG_RESULT_IGNORE:
			{
				bool bRes = NameConflictCheck( m_currentOperands.m_name );
				if(!bRes)
				{
					//simple function to call the correct operation if ignoring
					switch( m_currentOperands.m_operation )
					{
					case FileManagerClass::FileMove:
						{
							bool bIgnoreCensored = true;
							MoveRecentMap( m_currentOperands.m_map, bIgnoreCensored );
							break;
						}
					case FileManagerClass::FileRename:
						{
							bool bIgnoredCensored = true;
							RenameUserMap( m_currentOperands.m_map, m_currentOperands.m_name, bIgnoredCensored );
							break;
						}
					default:
						{
							break;
						}
					}
				}

				break;
			}
		}
	}
}

void XuiChooseMap::OnKeyboardInput( KeyboardRequestResult &res )
{
	switch( res.overlappedExtendedError )
	{
		case ERROR_SUCCESS:
			{
				m_currentOperands.m_name = res.output;
				switch( m_currentOperands.m_operation )
				{
				case FileManagerClass::FileRename:
					{
						bool bIgnoreCensored = false;
						RenameUserMap( m_currentOperands.m_map, m_currentOperands.m_name, bIgnoreCensored );
						break;
					}
				case FileManagerClass::FileMove:
					{
						bool bIgnoreCensored = false;
						// Pass name returned by the keyboard into move.
						// This handles the case where we already had a map with
						// the same name of the recent map we're moving.
						MoveRecentMap( m_currentOperands.m_map, m_currentOperands.m_name, bIgnoreCensored );
						break;
					}
				default:
					{
						ERROR("Unknown operation.\n");
						break;
					}
				}
				break;
			}
		case ERROR_CANCELLED:
			{
				m_currentOperands.Clear();
				break;
			}
	}
}

//if the users change close the MapBrowser
void XuiChooseMap::OnUsersChanged( BaseSignal *data )
{
	ASSERT( data->GetClassId() == SignInEventSignal::StaticClassId() );
	NavigateBack();
}

void XuiChooseMap::OnDevicesChanged()
{
	NavigateBack();
	DisplayAlertDialog(
				GetUserIndex(),
				m_XuiChooseMap,
				AlertDialogStyle::OK,
				IDS_ALERT_DEVICE_CHANGED_MESSAGE,
				IDS_ALERT_DEVICE_CHANGED_TITLE // custom Title, or -1 to use default Xui content
				);
}

//private functions
void XuiChooseMap::InitializeMembers()
{
	m_XuiChooseMap = NULL;
	m_activeList = MAPLIST_OFFICIAL;
	m_currentMap = MapId::Invalid;
}

bool XuiChooseMap::LoadMap(
	const MapId &mapId,
	BYTE controllerIndex)
{
	bool bResult = false;

	const MapInfo* info = MapManager.Find( mapId );
	
	if( info != NULL )
	{
		if( Game.EditorMode )
		{
			HRESULT hr = MapEditorMode::Instance->OnLoad( mapId );
			if( hr == S_OK )
			{
				bResult = true;
			}
			else
			{
				ERROR("Failed to load map?\n");
			}
		}
		else
		{
			Router.ChangeMap( mapId );

			GameSettings& opts = Game.Settings;
			MapId save = opts.Map;
				opts.ChangeMap( save ); // reset
			Router.UpdateSettings(opts);
			bResult = true;
		}
	}
	else
	{
		ERROR("MapId not found in MapManager.\n");
	}

	return bResult;
}

///////////////////////////////////////////////////////////////////////////////
//XuiBaseChooseMapPage/////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
//public functions
bool XuiBaseChooseMapPage::HandleGetSourceText(int iItem, LPCWSTR *outText )
{
	if (iItem >= 0 )
	{
		if( iItem < (int)m_fileList.size() )
		{
			MapId id = GetItem(iItem);
			if( id != MapId::Invalid )
			{
				const MapInfo* info = MapManager.Find(id);
				if (info != NULL)
				{
					(*outText) = info->GetName();
					return true;
				}
			}
			else
			{
				(*outText) = StringTable::Lookup(IDS_INVALID_MAP_ID);
			}
		}
		else if( iItem < (int)m_fullListSize )
		{
			//if we are greater than the file list size but we know there are more maps
			//then display Loading Map
			(*outText)= StringTable::Lookup(IDS_MAP_IS_LOADING);
			UpdateList();
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------

// DESIGN has decided that Single-Player maps are cluttering the list
// you will no longer be able to load them in the Lobby or Map Editor
bool IsBrowsable(const MapInfo* info)
{
	if (info != NULL)
	{
		if (StartsWith(info->GetFilename(), "Adventure"))
		{
			return false; // hidden
		}
		return true;
	}
	return false; // invalid
}

//-----------------------------------------------------------------------------

void XuiBaseChooseMapPage::PopulateList( MapType mapType )
{
	MapInfoList mlist;
	if( mapType == MAPTYPE_OFFICIAL )
	{
		mlist = MapManager.GetMaps();
	}
	else
	{
		//recently played maps are held in the same place as user maps, just a different name.
		mlist = MapManager.GetUserMaps();
	}
	
	m_fullListSize = 0;
	unsigned size = mlist.size();
	for(unsigned i=0; i<size; ++i)
	{
		const MapInfo* info = mlist[i];
		switch( info->GetSource() )
		{
		case MapSource::Download:	// treat Downloaded maps the same as Original maps
		case MapSource::Original:
			{
				if( mapType == MAPTYPE_OFFICIAL )
				{
					if (IsBrowsable( info )) // Hide single-player maps?
					{
						m_fullListSize++;
						m_parent->OnFileLoad( info );
					}
				}
				break;
			}
		case MapSource::UserCreated:
			{
				if( mapType == MAPTYPE_USER )
				{
					m_fullListSize++;
					m_parent->OnFileLoad( info );
				}
				break;
			}
		case MapSource::Shared:
			{
				if( mapType == MAPTYPE_RECENT )
				{
					m_fullListSize++;
					m_parent->OnFileLoad( info );
				}
				break;
			}
		default:
			{
				break;
			}
		}
	}

	XuiListInsertItems( m_root, 0, m_fullListSize );

}

///////////////////////////////////////////////////////////////////////////////
//XuiOfficalMapList////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
//public functions
void XuiChooseMap::XuiOfficialMapList::UpdateList( )
{ 
	m_fileList.clear();
	PopulateList( MAPTYPE_OFFICIAL );
}

///////////////////////////////////////////////////////////////////////////////
//XuiUserMapList///////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
//public functions
void XuiChooseMap::XuiUserMapList::UpdateList( )
{ 
	m_fileList.clear();
	PopulateList( MAPTYPE_USER );
}

///////////////////////////////////////////////////////////////////////////////
//XuiRecentMapList/////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
//public functions
void XuiChooseMap::XuiRecentMapList::UpdateList( )
{
	m_fileList.clear();
	PopulateList( MAPTYPE_RECENT );
}