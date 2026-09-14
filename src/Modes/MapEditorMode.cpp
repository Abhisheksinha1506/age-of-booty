#include "stdafx.h"
#include "MapEditorMode.h"

#include "EntityManager.h"
#include "Render\Water.h"
#include "ParticleSystem\ParticleManager.h"
#include "World\Map.h"
#include "World\World.h"
#include "World\Landscape.h"
#include "Util\BinaryWriter.h"
#include "Player\PlayerManager.h"
#include "Network\SignIn.h"
#include "Network\NetSession.h"
#include "Modes\TitleMode.h"
#include "Live\Storage.h"
#include "UI\StringTable.h"
#include "UI\Input.h"
#include "Audio.h"
#include "Xui\XuiMapList.h"
#include "Xui\XuiEditorQuitDialog.h"

//XXX
// XuiEditorSaveDialog is used on the pc to replace an
// XBox360 specific OS UI save screen
#include "Xui\XuiEditorSaveDialog.h"

#include "Xui\XuiMiniMapImage.h"
#include "Xui\XuiTitleSafeArea.h"
#include "Xui\XuiMiniStats.h"
#include "Util\DebugChannel.h"

#include "Facets\BuildingFacet.h"
#include "Facets\ResourceFacet.h"
#include "Facets\RenderableFacet.h"
#include "Facets\Signals.h"
#include <shlobj.h>


//Static variable initialization//////////////////////////
MapEditorMode* MapEditorMode::Instance = NULL;
BYTE MapEditorMode::m_userIndex = -1;
bool MapEditorMode::m_openBrowser = false;

//External declarations///////////////////////////////////
extern bool USE_UNDERWATER_LANDSCAPE;
extern const wchar_t* GetTownName( unsigned index );

//External Functions//////////////////////////////////////
extern bool NameConflictCheck( const String<MAX_DISPLAYNAME_LENGTH> &checkName );
extern bool NameCensorCheck( const String<MAX_DISPLAYNAME_LENGTH> &checkName, DWORD userIndex );

#define DEFAULT_MAP_SIZE 27 // square


// Static effect for cursor
GameEffect MapEditorMode::s_mapCursorEffect;
#define HEX_WIDTH 100.0f
#define HEX_HEIGHT 92.0f

const DWORD DEFAULT_COLOR = 0xFF000000;
const DWORD	WORLD_COLOR = DEFAULT_COLOR;

//-----------------------------------------------------------------------------

MapEditorMode::MapEditorMode()
{
	ASSERT( Instance == NULL ); //singleton
	Instance = this;
	InitializeMembers();
}

MapEditorMode::~MapEditorMode()
{
}

bool MapEditorMode::RebuildMiniMap()
{
	bool bResult = false;
	HXUIOBJ miniMapImage = Xui.FindChild( m_miniMap, L"MiniMapImage" );
	XuiMiniMapImage *minimap = XuiMiniMapImage::FromObject( miniMapImage );
	if( minimap )
	{
		minimap->SetDirty();
		bResult = true;
	}

	return bResult;
}

//-----------------------------------------------------------------------------

void MapEditorMode::InitializeMembers()
{
	m_mapModified = false;

	m_selectedTile = NULL;
	m_editorHud = NULL;
	m_startMenu = NULL;
	m_chooseTownName = NULL;
	m_mapSize = Point::Invalid;
	m_curAngle = 0;
	m_menuActive = 0;

	m_miniMap = NULL;

	m_lastDevice = XCONTENTDEVICE_ANY;

	m_tiles.clear();
	m_mapName.Clear();
	m_quitDialogData.Clear();
	m_lastTown.Clear();
	m_currentMap = NULL;
	m_availableTownNames.Clear();
}

//-----------------------------------------------------------------------------

void MapEditorMode::Quit()
{
	Global.ChangeGameMode( TitleMode::StaticClassId() );
}

//-----------------------------------------------------------------------------

void MapEditorMode::Begin()
{
	InitializeMembers();

	if( m_userIndex == -1 )
	{
		ERROR("MapEditor: user index is invalid\n");
		Quit();
		return;
	}

	if( !SignIn.IsSignedIn( m_userIndex ) )
	{
		ERROR("MapEditor: user not signed in.\n");
		Quit();
		return;
	}

	m_lastDevice = UserManager.GetStorageDevice( m_userIndex );

	// Cannot do this in InitializeMembers because mode is created before names are loaded.
	m_availableTownNames.Repopulate();

	//initialize external objects
	Game.ResetWinner();
	Game.EditorMode = true;
	Water.Initialize();
	Game.SetStatus( GameClass::Playing );
	Network.GetSession()->HostLocalGame();

	//become notified of device changes
	//Reminder: If you change this, make sure you reciprocate any changes in the End event.
	GetDeviceChangeEvent().Request( OnDeviceChangeFunctor() );	
	GetUserChangedEvent().Request( OnUserChangedFunctor() );

	//setup the map
	m_mapSize = Point(DEFAULT_MAP_SIZE,DEFAULT_MAP_SIZE);
	World.Map.SetSize(m_mapSize.X, m_mapSize.Y);
	ClearMap();
	EntityManager.DeleteAll();

	//setup map editor specific variables
	Point StartingPos(0,0);
	m_camera.m_cursorPos = World.Map.WorldPosFromTile( StartingPos );
	m_camera.SnapToTarget( m_camera.m_cursorPos );
	m_camera.m_mousePos = Vector4::Zero;

	Tileset.GetTiles( m_tiles );
	TileVector::iterator it = m_tiles.begin();
	while( it != m_tiles.end() )
	{
		if( !(*it)->m_editable || (*it)->GetType() == Tile::WATER )
		{
			it = m_tiles.erase(it);
		}
		else
		{
			it++;
		}
	}

	SelectNextTile();
	
	// Set map name to default
	m_mapName = StringTable::Lookup(IDS_DEFAULT_MAP_NAME);
	m_currentMap = NULL;
	
	m_availableTownNames.Clear();
	m_availableTownNames.Repopulate();

	Audio.Instance.PlayMusic( AudioCue::EditorMusic );
	
	//Hud Stuff
	m_editorHud = Xui.SceneCreate( "MapEditorHud.xur", PlayerId::Invalid );
	XuiSceneNavigateFirst( Xui.GetLayer(1), m_editorHud, m_userIndex );
	//m_statsManager = new EditorMiniStatsManager;

	// While we're in map editor mode, use user defined title safe areas
	// this will be turned off when exiting map editor mode
	XuiTitleSafeArea::UseCustomTitleSafeArea( true );

	Game.Settings.SetDefaults();
	Game.Settings.TownPoints = 0;

	USE_UNDERWATER_LANDSCAPE = false;
	ClearModified();

	MapManager.Search( GetUserIndex() );

	if ( s_mapCursorEffect.IsValid() == false )
	{
		if (!s_mapCursorEffect.Load("Shaders\\cursor.bin"))
		{
			FATAL("missing cursor effect file!");
		}
	}

	mXCursor = new CustomPrimitive(&s_mapCursorEffect,D3DPT_TRIANGLELIST,6);
	mXCursor->SetTexture("XCursor","xTexture");
	mXCursor->SetTexture("WaterBump","xWaterBumpMap");

	mXCursor->BeginBuild();

	mXCursor->AddPoint(Vector3(-HEX_WIDTH,1.0f,-HEX_HEIGHT));
	mXCursor->AddUV(Vector2(0.0f,1.0f));

	mXCursor->AddPoint(Vector3(HEX_WIDTH,1.0f,-HEX_HEIGHT));
	mXCursor->AddUV(Vector2(1.0f,1.0f));

	mXCursor->AddPoint(Vector3(-HEX_WIDTH,1.0f,HEX_HEIGHT));
	mXCursor->AddUV(Vector2(0.0f,0.0f));

	mXCursor->AddPoint(Vector3(HEX_WIDTH,1.0f,-HEX_HEIGHT));
	mXCursor->AddUV(Vector2(1.0f,1.0f));

	mXCursor->AddPoint(Vector3(HEX_WIDTH,1.0f,HEX_HEIGHT));
	mXCursor->AddUV(Vector2(1.0f,0.0f));

	mXCursor->AddPoint(Vector3(-HEX_WIDTH,1.0f,HEX_HEIGHT));
	mXCursor->AddUV(Vector2(0.0f,0.0f));

	mXCursor->EndBuild();

	// Set default game options for the user who entered the map editor
	Game.UseProfileSettings( (BYTE)m_userIndex );

	if( m_openBrowser )
	{
		LaunchMapBrowser();
	}
	m_openBrowser = false;
}

//-----------------------------------------------------------------------------

void MapEditorMode::End()
{
	// destroy the MiniStats for the editor or the XUI elements
	// will get destroyed out from under us while navigating back
	XuiMapEditorHud::Instance->GetMiniStats()->DestroyAll();

	//destroy the XUI elements if they exist
	if( m_editorHud )
	{
		HRESULT hr = XuiDestroyObject( m_editorHud );
		assert( hr == S_OK );
		m_editorHud = NULL;
	}
	
	if( m_startMenu )
	{
		XuiDestroyObject( m_startMenu );
		m_startMenu = NULL;
	}

	delete mXCursor;
	mXCursor = NULL;

	m_currentMap = NULL;

	// Turn off custom title safe areas since we're returning to the title menu
	XuiTitleSafeArea::UseCustomTitleSafeArea( false );

	//no longer need to be notified
	GetDeviceChangeEvent().Cancel( OnDeviceChangeFunctor() );
	GetUserChangedEvent().Cancel( OnUserChangedFunctor() );
	
	//turn off editor mode
	Game.EditorMode = false;
	Game.SetStatus( GameClass::None );

	//enable landscape drawing
	USE_UNDERWATER_LANDSCAPE = true;
}

//-----------------------------------------------------------------------------

bool MapEditorMode::VerifyCurrentMap()
{
	// Note: user maps get flushed when devices change (memory unit removed)
	// then reloaded... in which case MapId will be identical.
	if (m_currentMap.IsNull())
	{
		// Attempt to re-connect map pointer based on previous MapId
		MapId id = m_currentMap.GetId();
		const MapInfo* info = MapManager.FindUserMap( id );
		if (info != NULL)
		{
			m_currentMap = info;
		}
	}
	return m_currentMap.IsValid();
}

//-----------------------------------------------------------------------------

bool MapEditorMode::IsSaveEnabled()
{
	if ( VerifyCurrentMap() )
	{
		MapInfo* ptr = m_currentMap;
		if (ptr->GetSource() == MapSource::UserCreated)
		{
			XCONTENTDEVICEID dev = ptr->GetDeviceId();
			if (dev != XCONTENTDEVICE_ANY)
			{
				TickTimer ticks;
				ticks.Start();
				HRESULT check = ERROR_SUCCESS;//XContentGetDeviceState(dev,NULL); // Todo: overlapped?
				ticks.Stop("XContentGetDeviceState");
				if(check == ERROR_SUCCESS)
				{
					return true;
				}
			}
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

EventSourceSignal& MapEditorMode::GetUserChangedEvent()
{
	return UserManager.UserChanged;
}

//-----------------------------------------------------------------------------

HRESULT MapEditorMode::OnLoad( const MapId &mapId)
{
	return LoadMap( mapId );
}

//-----------------------------------------------------------------------------

class SearchWaitTask : public BaseTask
{
public:

	SearchWaitTask(BaseFunctor func)
	{
		ASSERT( MapManager.IsSearching() || MapManager.HasSearched() );
		m_callback = func;
	}

protected:

	void TaskFailed()
	{
		ERROR("Todo: failed message or callback?");
	}
	void TaskFinish()
	{
		// Perform callback after search task has completed.
		m_callback.Call();
	}

	virtual void Perform()
	{
		if (MapManager.IsSearching())
		{
			return; // wait for task to complete
		}
		else if (MapManager.HasSearched())
		{
			if (!FileLoader.IsBusy()) // wait for map info to be loaded
			{
				SetSuccess();
			}
		}
		else
		{
			ERROR("Search failed?");
			SetFailed();
		}
	}

private:

	BaseFunctor m_callback;

};

//-----------------------------------------------------------------------------

void MapEditorMode::OnSaveAs()
{
	if (!MapManager.HasSearched())
	{
		// only searches if not already searching etc.
		MapManager.Search( GetUserIndex() );
		Functor<MapEditorMode> func(this,&MapEditorMode::OnSaveAs);
		BaseTask* task = new SearchWaitTask( func );
		TaskManager.AddTask( task );
		return;
	}

	WCHAR titleString[256];
	WCHAR messageString[256];
	
	InterfaceStringBuildFromId(titleString, countof(titleString), IDS_MAP_EDITOR_SAVE_AS_TITLE);
	InterfaceStringBuildFromId(messageString, countof(messageString), IDS_MAP_EDITOR_SAVE_AS_MESSAGE);
	Input.RequestKeyboardInput( OnKeyboardInputFunctor(), m_userIndex, 0, m_mapName, titleString, messageString, MAX_DISPLAYNAME_LENGTH );
	//XXX
	//the following code is added to the pc version 
	//to emulate built in XBox360 functionality 
	XuiDialogInputStruct dialogInput = { HandleDialogFunctor() };
	dialogInput.m_mapname = m_mapName;

	Xui.DisplayDialog( "EditorSaveDialog.xur", PlayerId::Invalid, &dialogInput, NULL/*m_editorHud*/, GetUserIndex() );
}

//-----------------------------------------------------------------------------
void MapEditorMode::SetDeviceForSave(DeviceRequestResult &result)
{
	if( result.deviceId == XCONTENTDEVICE_ANY )
	{
		// Show failed message
		DisplayAlertDialog(
			XUSER_INDEX_ANY,
			NULL,
			AlertDialogStyle::OK,
			IDS_ALERT_SAVE_FAILED_MESSAGE,
			IDS_ALERT_SAVE_FAILED_TITLE);
	}
	else
	{
		Debug::Print( "Device (%d) selected\n", result.deviceId );
		OnSave();
	}
}


void MapEditorMode::OnSave()
{
	DWORD user = GetUserIndex();
	XCONTENTDEVICEID deviceId = UserManager.GetStorageDevice( user );
	if( deviceId == XCONTENTDEVICE_ANY )
	{
		// No device selected... show device selector
		Functor1<MapEditorMode, DeviceRequestResult&> func(this, &MapEditorMode::SetDeviceForSave );
		bool ok = UserManager.RequestDevice( user, func );
		if( ok == false )
		{
			WARNING( "Couldn't show device selector" );
		}
	}
	else if( m_mapName.IsEmpty() )
	{
		// No map name, show guide keyboard
		OnSaveAs();
	}
	else if (!MapManager.HasSearched())
	{
		// only searches if not already searching etc.
		MapManager.Search( GetUserIndex() );
		Functor<MapEditorMode> func(this,&MapEditorMode::OnSave);
		BaseTask* task = new SearchWaitTask( func );
		TaskManager.AddTask( task );
	}
	else
	{
		const WCHAR* mapName = m_mapName.c_str();

		Debug::Print("MapEditor saving map (%S)...\n", mapName );

		BinaryWriter binData;
		World.Map.WriteBinary( mapName, binData );

		// Attempt to re-connect map based on map
		if ( VerifyCurrentMap() )
		{
			MapInfo* mapInfo = m_currentMap;
			const WCHAR* old = mapInfo->GetName();
			if (wcscmp(old, mapName) == 0) // has SaveAs picked a new name?
			{
				switch(mapInfo->GetSource())
				{
					case MapSource::Original:
					case MapSource::Download:
					{
						OnSaveAs();
						return;
					}
					default:
					{
						MapManager.RemoveUserMap( mapInfo->GetId() );
					}
				}
			}
		}

		SaveMap( binData );
	/*
		char savePath[MAX_PATH];
		if ( SHGetSpecialFolderPath( g_hWnd, savePath, CSIDL_APPDATA, TRUE ) )
		{
			strcat( savePath, "\\Plunder" );
			int error = SHCreateDirectoryEx( g_hWnd, savePath, NULL );

			if ( error != ERROR_SUCCESS )
			{
				int x = 6;
				x++;
			}

		}

		std::string fileName = savePath;
		fileName += "\\";
		fileName += m_currentFileName;
		SaveMap( fileName.c_str(), m_mapName, binData );
	*/

	}
	
	return;
}

//-----------------------------------------------------------------------------

void MapEditorMode::OnQuit()
{
	if( IsMapModified() )
	{
		XuiDialogInputStruct dialogInput= { HandleDialogFunctor() };
		
		m_quitDialogData.m_operation = AfterQuitDialog::ExitEditor;
		Xui.DisplayDialog( "EditorQuitDialog.xur", PlayerId::Invalid, &dialogInput, m_editorHud, GetUserIndex() );
	}
	else
	{
		Quit();
	}
}

//-----------------------------------------------------------------------------

void MapEditorMode::LaunchMapBrowser()
{
	if( IsMapModified() )
	{
		XuiDialogInputStruct dialogInput= { HandleDialogFunctor() };
		
		m_quitDialogData.m_operation = AfterQuitDialog::LoadMap;
		Xui.DisplayDialog( "EditorQuitDialog.xur", PlayerId::Invalid, &dialogInput, m_editorHud, GetUserIndex() );
	}
	else
	{
		MapListData data;
		data.userIndex = GetUserIndex();
		HXUIOBJ mapBrowser = Xui.SceneCreate( CHOOSE_MAP_XUI_RESOUCE_NAME, PlayerId::Invalid, &data );
		bool bStayVisible = true;
		XuiSceneNavigateForward( Xui.GetLayer(2), bStayVisible, mapBrowser, GetUserIndex() );
	}
}

//-----------------------------------------------------------------------------

#include "Xui\XuiMapSize.h"

// System Device added or removed (different than user selecting a device)
void MapEditorMode::OnDeviceChange()
{
	// MapPointer gets cleared automatically

	DWORD device = UserManager.GetStorageDevice( GetUserIndex() );
	if (device != m_lastDevice)
	{
		if (device == XCONTENTDEVICE_ANY)
		{
			// if another dialog is open, close it.
			XuiMapSize::Close();

			DisplayAlertDialog(
					GetUserIndex(),
					m_editorHud,
					AlertDialogStyle::OK,
					IDS_ALERT_DEVICE_CHANGED_MESSAGE,
					IDS_ALERT_DEVICE_CHANGED_TITLE
					);
		}
		m_lastDevice = device;
	}

	// Search for remaining maps.
	MapManager.Search( GetUserIndex() );
}

void MapEditorMode::OnUserChanged( BaseSignal *data )
{
	ASSERT( data->GetClassId() == SignInEventSignal::StaticClassId() );
	SignInEventSignal *sign_in = static_cast<SignInEventSignal*>(data);
	if (sign_in->IsSignOut() && (sign_in->m_controllerId == GetUserIndex()))
	{
		BYTE userIndex = GetUserIndex();
		DisplayAlertDialog( userIndex, m_editorHud, AlertDialogStyle::OK, IDS_SIGNED_OUT_WHILE_EDITING );
		Quit();
	}
}

//-----------------------------------------------------------------------------

void MapEditorMode::OnSaveComplete( )
{
	GetSaveCompleteEvent().Cancel( OnSaveCompleteFunctor() );

	World.Map.SetMapId( m_currentMap.GetId() );

	UserIndex uid;
	uid.Set( GetUserIndex() );
	// Achievement: Create and save a user map.
	AwardAchievement( uid, Achievement::Cartographer );

	switch( m_quitDialogData.m_operation )
	{
	case AfterQuitDialog::ExitEditor:
		Quit();
		break;
	case AfterQuitDialog::LoadMap:
		LaunchMapBrowser();
		break;
	}

	m_quitDialogData.Clear();
}

//-----------------------------------------------------------------------------

void MapEditorMode::HandleDialog(XuiDialogReturnStruct &input )
{
	if( input.m_classId == XuiEditorQuitDialog::StaticClassId() )
	{
		switch( input.m_resultEnum )
		{
		case XuiDialogReturnStruct::DIALOG_RESULT_CANCEL:
			{
				m_quitDialogData.Clear();
				break;
			}
		case XuiDialogReturnStruct::DIALOG_RESULT_OK:
			{
				// If exiting with default map name, encourage them to pick a new name.
				if ( m_mapName.Equals( StringTable::Lookup(IDS_DEFAULT_MAP_NAME) ))
				{
					 OnSaveAs();
				}
				else // normal
				{
					OnSave();
				}
				break;
			}
		case XuiDialogReturnStruct::DIALOG_RESULT_IGNORE:
			{
				m_mapModified = false;
				if( m_quitDialogData.m_operation == m_quitDialogData.ExitEditor )
				{
					OnQuit();
				}
				else
				{
					LaunchMapBrowser();
				}
				m_quitDialogData.Clear();
				break;
			}
		}
	}
	else
	{
		//XXX
		// following if block before switch added to pc version so we can get a mapname
		// back from the XuiEditorSaveDialog
		if ( input.m_classId == XuiEditorSaveDialog::StaticClassId() )
		{
			// maybe change mapName to be longer, but for now leave at 24 characters
			CHAR buffer[24];	//256
			WideCharToMultiByte( CP_ACP, 0, input.m_stringData.c_str(), wcslen( input.m_stringData.c_str() ) + 1, 
				buffer, 24, NULL, NULL );
			m_mapName = buffer;
		}


		//Do you want to save or discard?
		switch( input.m_resultEnum )
		{
		case XuiDialogReturnStruct::DIALOG_RESULT_OK:
			{
				OnSaveAs();
				break;
			}
		case XuiDialogReturnStruct::DIALOG_RESULT_IGNORE:
			{
				OnSave();
				break;
			}
		case XuiDialogReturnStruct::DIALOG_RESULT_CANCEL:
			{
				break;
			}
		}
	}
}

//-----------------------------------------------------------------------------

// Set this before calling TrySaveName function
static String<MAX_DISPLAYNAME_LENGTH> s_checkName;

class TrySaveTask : public BaseTask
{
private:

	DWORD m_userIndex;
	XCONTENTDEVICEID m_deviceId;
	BaseFunctor1<MapEditorMode::SaveResultEnum> m_callback;
	bool m_deviceRequested;
	String<MAX_DISPLAYNAME_LENGTH> m_saveName;

	MapEditorMode::SaveResultEnum m_result;

public:

	TrySaveTask( DWORD userIndex, const WCHAR* name, BaseFunctor1<MapEditorMode::SaveResultEnum>& save )
	{
		m_userIndex = userIndex;
		m_deviceId = UserManager.GetStorageDevice( userIndex );
		m_saveName = name;
		m_callback = save;
		m_deviceRequested = false;
		m_result = MapEditorMode::Invalid;
	}

	void __fastcall SetDeviceCallback(DeviceRequestResult& result)
	{
		m_deviceId = UserManager.GetStorageDevice( m_userIndex );
		if (m_deviceId == XCONTENTDEVICE_ANY)
		{
			SetFailed(); // user cancelled device selection?
		}
	}

	void Perform()
	{
		if (m_deviceId == XCONTENTDEVICE_ANY)
		{
			if (!m_deviceRequested)
			{
				Functor1<TrySaveTask, DeviceRequestResult&> func(this, &TrySaveTask::SetDeviceCallback );
				if (UserManager.RequestDevice( m_userIndex, func, false ))
				{
					m_deviceRequested = true;
				}
				else
				{
					m_result = MapEditorMode::Failed;
					SetFailed();
				}
			}
			else if (!Input.IsDeviceSelectorActive())
			{
				m_result = MapEditorMode::Failed;
				SetFailed();
			}
		}
		else
		{
			bool bNameConflict = NameConflictCheck( m_saveName );
			if( bNameConflict )
			{
				m_result = MapEditorMode::NameConflict;
				SetFailed();
			}
			else
			{
				m_result = MapEditorMode::Success;
				SetSuccess();
			}
		}
	}
	void TaskFailed()
	{
		m_callback.Call( m_result );
	}
	void TaskFinish()
	{
		m_callback.Call( MapEditorMode::Success );
	}
};

void MapEditorMode::TrySaveCallback(SaveResultEnum result)
{
	switch (result)
	{
	case Success:
		m_mapName = s_checkName;
		OnSave();
		break;
	case NameConflict:
		{
		XuiDialogInputStruct dialogInput= { HandleDialogFunctor() };
		Xui.DisplayDialog( "MapNameConflict.xur", PlayerId::Invalid, &dialogInput, m_editorHud, GetUserIndex() );
		break;
		}
	default:
		WARNING("try save failed?");
		break;
	}
}

void MapEditorMode::TrySaveName()
{
	Functor1<MapEditorMode,SaveResultEnum> saveFunc(this, &MapEditorMode::TrySaveCallback );
	BaseTask* task = new TrySaveTask( GetUserIndex(), s_checkName, saveFunc );
	TaskManager.AddTask( task );
}

//-----------------------------------------------------------------------------

void MapEditorMode::HandleKeyboardInput( KeyboardRequestResult &result )
{
	switch( result.overlappedExtendedError )
	{
	case ERROR_SUCCESS:
		{
			XuiDialogInputStruct dialogInput= { HandleDialogFunctor() };
			
			if( result.strVerifyResult == InputClass::STRING_VERIFY_BAD )
			{
				m_mapName.Set(result.output);
				Xui.DisplayDialog( "CensoredDialog.xur", PlayerId::Invalid, &dialogInput, m_editorHud, GetUserIndex() );
			}
			else
			{
				s_checkName.Set(result.output);

				MapManager.Search( m_userIndex );

				if (MapManager.HasSearched())
				{
					TrySaveName();
				}
				else
				{
					BaseFunctor callback = Functor<MapEditorMode>( this, &MapEditorMode::TrySaveName );
					TaskManager.AddTask( new SearchWaitTask(callback) );
				}
			}
			break;
		}
	case ERROR_CANCELLED:
		{
			m_quitDialogData.Clear();
			Debug::Print("Keyboard cancelled.\n");
			break;
		}
	}

}

//-----------------------------------------------------------------------------

void MapEditorMode::Update()
{
	// Need to update regularly since we cannot detect SetDevice events?
	m_lastDevice = UserManager.GetStorageDevice( m_userIndex );

	HandleInput();
	World.Update();

	m_camera.SetViewport( Camera3d::MakeViewport( 0, 1 ) );
	m_camera.Update();

	if( XuiMapEditorHud::Instance )
	{
		unsigned int hudFlags = GetHudDisplayItems();
		XuiMapEditorHud::Instance->Update( hudFlags, &m_camera );
	}

	//handle the terrin highlighting.
	Point pos = m_camera.GetCursorHexPos();
	//if we are on a building highlight it 
	EntityVector result;
	EntityManager.FindEntities(pos,result);
	EntityVector::iterator iter = result.begin();
	PlayerId fakeID;
	fakeID.Id = 0;
	while(iter != result.end())
	{
		RenderableFacet * renderable = (*iter)->GetFacet<RenderableFacet>();
		if(renderable)
		{
			renderable->SetHighlight(fakeID);
		}
		++iter;
	}
	//hilight map tiles
	MapTileGrid * grid = World.Map.GetMapTileGrid();
	if(grid)
	{
		MapTile & tile = grid->GetRef(pos);
		if(tile.IsLand())
		{
			BaseEntity* ent = tile.GetEntity();
			if(ent)
			{
				RenderableFacet * render = ent->GetFacet<RenderableFacet>();
				if(render)
				{
					render->SetHighlight(fakeID);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

bool MapEditorMode::CanRotateTile( )
{
	Tile* cursorTile = GetCursorTile();
	if( cursorTile )
	{
		if( cursorTile->GetType() != Tile::WATER )
		{
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

unsigned int MapEditorMode::GetHudDisplayItems( )
{
	unsigned int result = 0;
	Point pos = m_camera.GetCursorHexPos();
	if( World.Map.InBounds( pos ) )
	{
		if( true ) //display help?
		{
			result |= XuiMapEditorHud::DISP_YBUTTON;
		}

		if( CanRotateTile() )
		{
			result |= (XuiMapEditorHud::DISP_BBUTTON | XuiMapEditorHud::DISP_ROTATE );
		}

		if( CanPlaceTile( GetSelectedTile(), pos ) )
		{
			result |= XuiMapEditorHud::DISP_ABUTTON;
		}

		BuildingFacet *building = EntityManager.FindBuilding( pos );
		if( building )
		{
			if( building->GetShape() == BuildingFacet::ShapeEnum::Town )
				result |= XuiMapEditorHud::DISP_XBUTTON;
		}
	}

	return result;
}

//-----------------------------------------------------------------------------

void MapEditorMode::DrawWorld()
{
	PERF_TIMING( "DrawWorld" );
	GameEffect *fx = Global.GetBasicEffect();
	fx->SetVectorByName("LightDirection", MAP_LIGHT );

	DrawCamera( m_camera );
}

void MapEditorMode::DrawUI()
{
	GameMode::DrawUI();
}

void MapEditorMode::DrawCamera(Camera3d& camera)
{
	camera.SetupView();

	Water.RenderTargets( camera, this );
		
	PIXBeginNamedEvent( WORLD_COLOR, "DrawWorld" );
	camera.SetupView();
	static bool draw_world = true;
	if( draw_world )
	{
		DrawWorld( camera, camera );
	}

	static bool draw_water = true;
	if( draw_water )
	{
		Water.Draw( camera );
	}

	PIXEndNamedEvent();

    // Because particles don't write to the depth buffer, they have to
    // draw after water and therefore can't be included in DrawWorld
	if (Global.RenderFlags.ParticleEffects)
	{
		Camera3d* old = Global.SetActiveCamera( &camera );

		ParticleManager.Draw(); // draw particle effects

		Global.SetActiveCamera( old );
	}
}

//-----------------------------------------------------------------------------

void MapEditorMode::DrawReflectedWorld( Camera3d& camera, Camera3d& orig_camera )
{
	DrawWorld( camera, orig_camera );

	// Map editor and play mode share the same draw sky function
	extern void DrawSky(Camera3d& camera);
	DrawSky(camera);
}

void MapEditorMode::DrawRefractedWorld( Camera3d& camera, Camera3d& orig_camera )
{
	Landscape.Draw( camera );
}

//-----------------------------------------------------------------------------

void MapEditorMode::DrawCursor(Camera3d& camera, const Vector4& cursorPos)
{
	D3DDevice* device = Global.GetDevice();

	//draw cursor
	Matrix xform = Matrix::Identity;
	Point pos = World.Map.TilePosFromWorld( cursorPos );
	Vector4 hex = World.Map.WorldPosFromTile(pos);
	xform.SetTranslation( hex );

	mXCursor->GetEffect()->SetFloatByName("xWaveAnim",fmod(Global.GetElapsedGameTime()*0.1f,10.0f));

	mXCursor->Draw(camera, &xform);

	//draw arrow (anchor)
	ModelX& model = Tileset.Hammer;

	BobParams bob;
	Matrix matrix = bob.DoBobbing( cursorPos );		
	device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
	device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
	model.Draw(camera, &matrix);
	device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
}

//-----------------------------------------------------------------------------

void MapEditorMode::DrawWorld(Camera3d& camera, Camera3d& orig_camera)
{
	D3DDevice *device = Global.GetDevice();
	device->SetRenderState( D3DRS_CULLMODE, D3DCULL_CW );
	Camera3d *old_camera = Global.SetActiveCamera( &camera );

	World.Map.Draw( camera );
	EntityManager.Draw( camera );

	DrawCursor( camera, m_camera.m_cursorPos );

	Global.SetActiveCamera( old_camera );
}

//-----------------------------------------------------------------------------

Tile* MapEditorMode::GetTile( const Tile *tile )
{
	Tile *result = NULL;
	FOREACH( TileVector, m_tiles, it )
	{
		if( (*it) == tile )
		{
			result = (*it);
			break;
		}
	}

	if( result == NULL )
		result = Tileset.FindTile( Tile::WATER );

	return result;
}

bool MapEditorMode::SelectTile( const Tile *tile )
{
	m_selectedTile = GetTile( tile );
	if( m_selectedTile )
		return true;
	else
		return false;
}

Tile* MapEditorMode::GetNextTile( const Tile *fromTile )
{
	if( fromTile == NULL )
		return *(m_tiles.begin());

	TileVectorIterator it = m_tiles.begin();
	for( ; it != m_tiles.end(); it++ )
	{
		if( (*it) == fromTile )
			break;
	}

	++it;
	if( it == m_tiles.end() )
		return ( *(m_tiles.begin()) );
	else
		return (*it);
	
}

Tile* MapEditorMode::GetPrevTile( const Tile *fromTile )
{
	if( fromTile == NULL )
		return *(m_tiles.begin());

	TileVectorIterator it = m_tiles.begin();
	for( ; it != m_tiles.end(); it++ )
	{
		if( (*it) == fromTile )
			break;
	}

	if( it == m_tiles.begin() )
		it = m_tiles.end();
	
	--it;
	return (*it);	
}

void MapEditorMode::SelectNextTile( )
{
	Tile *selTile = GetSelectedTile();
	SelectTile( GetNextTile(selTile) );
}

void MapEditorMode::SelectPrevTile()
{
	Tile *selTile = GetSelectedTile();
	SelectTile( GetPrevTile(selTile) );
}

void MapEditorMode::RotateTile( bool clockwise )
{
	Point pos = World.Map.TilePosFromWorld( m_camera.m_cursorPos );
	if( World.Map.InBounds( pos ) )
	{
		BaseEntity *ent = World.Map.GetEntity( pos );
		BuildingFacet *bf = EntityManager.FindBuilding( pos );

		if (ent || bf)
		{
			if( ent )
			{
				m_curAngle = ent->GetHexAngle();
			}
			else if( bf )
			{
				m_curAngle = bf->GetParent()->GetHexAngle();
			}

			if( clockwise)
			{
				--m_curAngle;
				if( m_curAngle < 0 )
					m_curAngle = 5;
			}
			else
			{
				++m_curAngle;
				if( m_curAngle > 5 )
					m_curAngle = 0;
			}

			if( ent )
			{
				ent->SetHexAngle( m_curAngle );
			}
			else if( bf )
			{
				bf->GetParent()->SetHexAngle( m_curAngle );
			}

			SetModified();
		}
	}
}

void MapEditorMode::SetMapSize( Point newMapSize )
{
	if( (newMapSize.X > 0) && (newMapSize.Y > 0) )
	{
		m_mapSize = newMapSize;
		ResizeMap();
	}
}

Tile* MapEditorMode::GetCursorTile( )
{
	Tile* result = NULL;

	Point pos = m_camera.GetCursorHexPos();
	if( World.Map.InBounds( pos ) )
	{
		BuildingFacet *building = EntityManager.FindBuilding( pos );
		if( building )
		{
			result = GetTile( building->GetParent()->GetTile() );
		}
		else
		{
			result = GetTile( World.Map.GetTile( pos ) );
		}
	}

	return result;
}

void MapEditorMode::EyedropTile( Point pos )
{
	Tile *newTile = GetCursorTile();
	if( newTile )
	{
		if( newTile->GetType() != Tile::WATER )
			SelectTile( newTile );
	}

	BuildingFacet *bf = EntityManager.FindBuilding( pos );
	if( bf )
	{
		if( bf->GetShape() == BuildingFacet::ShapeEnum::Town )
		{
			m_lastTown.nameId = TownInfo::EyeDropNameId;
			m_lastTown.rotation = bf->GetParent()->GetHexAngle();
			m_lastTown.upgradeLevel = bf->GetUpgradeLevel();
		}
	}
}

void MapEditorMode::SetModified()
{
	m_mapModified = true;
	World.Map.SetDirty();
	World.SetDirty();
	RebuildMiniMap();
}

void MapEditorMode::ClearModified()
{
	m_mapModified = false;
}

bool MapEditorMode::ClearTile( Point hexPos )
{
	bool bResult = false;
	if( World.Map.InBounds( hexPos ) )
	{
		if( World.Map.IsWater(hexPos) )
		{
			EntityVector result;
			EntityManager.FindEntities(hexPos,result);
			bResult = !result.empty();
			if( bResult )
			{
				FOREACH( EntityVector, result, it )
				{
					RemoveEntity( (*it) );
				}
			}
		}
		else
		{
			MapTileGrid *grid = World.Map.GetMapTileGrid();
			MapTile *spot = (*grid).Get( hexPos );
			spot->Destroy();
			Tile *tile = Tileset.FindTile( Tile::WATER );
			spot->Set( tile, NULL );

			bResult = true;
		}
	}
	if( bResult )
	{
		SetModified();
	}
	return bResult;
}

bool MapEditorMode::RemoveEntity( BaseEntity *entity )
{
	if( EntityManager.Contains( entity ) )
	{
		BuildingFacet* building = entity->GetFacet<BuildingFacet>();
		if( building )
		{
			if( building->GetShape() == BuildingFacet::ShapeEnum::Town )
			{
				m_availableTownNames.Add(building->GetNameId());
				m_lastTown.Clear();
				m_lastTown.nameId = building->GetNameId();
				m_lastTown.upgradeLevel = building->GetUpgradeLevel();
				m_lastTown.rotation = building->GetParent()->GetHexAngle();
			}
		}
		EntityManager.Delete( entity );
		Game.Settings.TownPoints = Math::Min( Game.Settings.TownPoints, GetNumTowns() );
	}
	else
	{
		return false;
	}

	return true;
}

bool MapEditorMode::CanPlaceTile( const Tile *tile, Point hexPos )
{
	bool result = true;

	//first we look for any entities in the radius 
	EntityVector entities;
	int minSeparation = tile->m_minSeparation;
	if( minSeparation > 0 )
	{
		BuildingFacet *curBuilding = EntityManager.FindBuilding( hexPos );
		if( curBuilding )
		{
			if( curBuilding->GetParent()->GetTile()->GetType() == tile->GetType() )
			{
				return false;
				//Placing the same tile ontop of itself!
			}
		}

		if( (tile->GetType() == Tile::BASE) )
		{
			ForEachHexDirection( dir )
			{
				Point clearPos = Hex::Add( hexPos, dir );
				if( !World.Map.InBounds( clearPos ) )
				{
					return false;
				}
			}
		}
		
		EntityManager.FindEntitiesInRange( entities, hexPos, minSeparation , NULL );
		FOREACH( EntityVector, entities, it )
		{
			if ((*it)->GetTile()->m_minSeparation > 0)
			{
				//Cannot place this tile within %d of another tile.
				result = false;
				break;
			}
		}
	}
	else
	{	
		if(World.IsBlocked( hexPos ))
		{
			BuildingFacet *building = EntityManager.FindBuilding( hexPos );
			if( !building )
			{
				//You cannot place this tile on the skirt of a lair
				return false;
			}
		}
		else // special check for pirate lair ports
		{
			BuildingList &buildings = EntityManager.GetBuildings();
			FOREACH( BuildingList, buildings, it )
			{
				BaseEntity* entity = (*it)->GetParent();
				const Tile* iterTile = entity->GetTile();
				if( iterTile->m_tileType == Tile::BASE )
				{
					Point parentPos = entity->GetHexPosition();
					int hexAngle = entity->GetHexAngle();
					Hex::Direction dir = HexAngleToDirection( hexAngle );
					if( hexPos == Hex::Add( parentPos, dir ) )
					{
						// You cannot place any tile in the mouth of a lair.
						return false;
					}
				}
			}
		}
	}

	//check if we have reached maximum occupancy of towns or lairs
	//check for base limit
	if( tile->GetType() == Tile::BASE )
	{
		if( GetNumLairs() >= NUM_LAIR_LIMIT )
		{
			result = false;
			//You have reached your lair limit for this map.
		}
	}
	else if( tile->GetType() == Tile::TOWN )
	{
		if( GetNumTowns() >= NUM_TOWN_LIMIT )
		{
			result = false;
			//You have reached the town limit for this map
		}
		else if( m_availableTownNames.GetNumberOfAvailableNames() < 1 )
		{
			result = false;
		}
	}

	return result;
}

extern EntityId MakeEntityId( Point pos );

bool MapEditorMode::PlaceTile( const Tile *tile, Point hexPos )
{
	bool result = false;
	if( World.Map.InBounds(hexPos) ) //if the map tile grid exists
	{
		const Tile *cursorTile = World.Map.GetTile( hexPos );
		if( cursorTile != tile )
		{
			result = CanPlaceTile( GetSelectedTile(), hexPos );		
			if( result )
			{
				MapTileGrid *grid = World.Map.GetMapTileGrid();
				MapTile *spot = grid->Get(hexPos);
				EntityId entityId = MakeEntityId( hexPos );
				BaseEntity* entity = GetSelectedTile()->CreateEntity( entityId, hexPos );

				entity->SetHexAngle( m_curAngle );

				BuildingFacet* building = entity->GetFacet<BuildingFacet>();
				if(building)
				{
					ClearTile( hexPos );

					EntityManager.Add( entity );
					if( building->GetShape() == BuildingFacet::ShapeEnum::PirateBase )
					{
						ForEachHexDirection( dir )
						{
							Point clearPos = Hex::Add(hexPos, dir );
							ClearTile( clearPos );
						}
					}
					else if( building->GetShape() == BuildingFacet::ShapeEnum::Town )
					{
						int nameId = -1; // pick random

						//use the last town we destroyed
						if( m_lastTown.IsValid())
						{
							nameId = m_lastTown.nameId;
							building->SetUpgradeLevel( m_lastTown.upgradeLevel );
							entity->SetHexAngle( m_lastTown.rotation );
							m_lastTown.Clear();
						}
						else
						{
							//if we've eyedropped a town
							if(m_lastTown.nameId == TownInfo::EyeDropNameId)
							{
								//set the upgrade level and hex angle of the last town we eyedropped.
								building->SetUpgradeLevel( m_lastTown.upgradeLevel );
								entity->SetHexAngle( m_lastTown.rotation );
							}
							else
							{
								//if not set the town to default upgrade
								building->SetUpgradeLevel( TownUpgrade::Enum::Upgrade1 );						
							}
						}

						bool unique = m_availableTownNames.Remove( nameId );
						if (!unique)
						{
							// if no unique name, pick a new random name
							nameId = m_availableTownNames.UseRandomAvailableNameId();
						}
						if (nameId == -1)
						{
							ERROR("No more town names available?");
						}
						else
						{
							building->SetNameId( nameId );
						}

						CombatFacet *cf = building->GetParent()->GetFacet<CombatFacet>();
						if( cf )
						{
							cf->SetHealth( cf->GetMaxHealth() );
						}
					}
				}
				else 
				{
					ClearTile( hexPos );
					spot->Set( GetSelectedTile(), entity );
				}

				//play sounds
				Audio.Instance.PlayCue( AudioCue::UIPlaceTile );

				SetModified();
			}
			else
			{
				//ToDo: Fix input so we don't have to do this.
				static Point lastPlace(0,0);
				if( lastPlace != hexPos )
				{
					Audio.Instance.PlayCue( AudioCue::UICannotPlaceTile );
					lastPlace = hexPos;
				}
			}
		}
	}

	return result;
}

void MapEditorMode::ProcessPad( ATG::GAMEPAD& pad )
{
	// in the case of mouseinput, need to make on screen buttons that represent
	// x, y, a, b, etc.
	// maybe also allow keyboard buttons to map to xbox controller buttons
	if ( g_wPressedButtons & XINPUT_GAMEPAD_A )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_A;
	}

	/*
	if ( g_wPressedButtons & XINPUT_GAMEPAD_X )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_X;
	}
	*/
	
	if ( g_wPressedButtons & XINPUT_GAMEPAD_Y )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_X;
	}
	

	if ( g_wPressedButtons & XINPUT_GAMEPAD_B )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_Y;
	}

	if ( g_bPressedRightTrigger )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_B;
	}

	if ( g_bPressedLeftTrigger )
	{
		pad.bPressedLeftTrigger = true;
	}

	if ( g_wPressedButtons & XINPUT_GAMEPAD_RIGHT_THUMB )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
	}

	if ( g_wPressedButtons & XINPUT_GAMEPAD_DPAD_UP )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_DPAD_UP;
	}

	if ( g_wPressedButtons & XINPUT_GAMEPAD_DPAD_DOWN )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
	}

	if ( g_wPressedButtons & XINPUT_GAMEPAD_DPAD_LEFT )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_DPAD_LEFT;
	}

	if ( g_wPressedButtons & XINPUT_GAMEPAD_DPAD_RIGHT )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_DPAD_RIGHT;
	}

	if ( g_wPressedButtons & XINPUT_GAMEPAD_START )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_START;
	}

	if ( g_wPressedButtons & XINPUT_GAMEPAD_LEFT_SHOULDER )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_LEFT_SHOULDER;
	}

	
	if ( g_wPressedButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER )
	{
		pad.wPressedButtons |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
	}
	
}


void MapEditorMode::HandleInput()
{
	if( !IsMenuActive() )
	{
		static bool bCanPaintTile = false;
		static bool bCanPaintClear = false;

		Point pos = World.Map.TilePosFromWorld(m_camera.m_cursorPos);
		int width = World.Map.GetWidth()-1;
		int height = World.Map.GetHeight()-1;
		
		if (Xui.IsLocked( m_userIndex ))
		{
			return; // alert dialog is active, ignore editor input
		}

		// XXX
		// modified the following code block in HandleInput
		// there is now a function in MapEditorMode called ProcessPad()
		// ProcessPad is used to convert keyboard / onscreen buttons into
		// pad input so that the rest of this method starting at 
		// if (pad )
		// doesn't need to be modified
		ATG::GAMEPAD *cpad = ATG::Input::GetPad( m_userIndex );
		ATG::GAMEPAD gpad( *cpad );

		ProcessPad( gpad );
		gpad.wLastButtons = gpad.wPressedButtons;


		ATG::GAMEPAD *pad = &gpad;
		//
		if( pad )
		{
			m_camera.HandleInput( pad );
			m_camera.PanToTarget( m_camera.m_mousePos );
			if( pad->wPressedButtons & XINPUT_GAMEPAD_A )
			{
				PlaceTile( GetSelectedTile(), pos);
				bCanPaintTile = true;
				bCanPaintClear = false;
			}
			else if( pad->wPressedButtons & XINPUT_GAMEPAD_X && m_miniMap == NULL )
			{
				BuildingFacet *bf = EntityManager.FindBuilding( m_camera.GetCursorHexPos() );
				if( bf )
				{
					if( bf->GetShape() == BuildingFacet::ShapeEnum::Town )
					{
						//TODO: Audio.Instance.PlayCue( AudioCue::OpenPanel );
						HXUIOBJ townSettings = Xui.SceneCreate( "MapEditorTownSettings.xur", PlayerId::Invalid, (void*)bf );
						XuiSceneNavigateFirst( m_editorHud, townSettings, m_userIndex );
					}
				}
			}
			else if( pad->wPressedButtons & XINPUT_GAMEPAD_Y && m_miniMap == NULL )
			{
				//TODO: Audio.Instance.PlayCue( AudioCue::OpenPanel );
				HXUIOBJ optionsDiag = Xui.SceneCreate( "GameOptions.xur", PlayerId::Invalid );
				XuiStateObject mapNameText = Xui.FindChild( optionsDiag, L"MapNameText" );
				if( mapNameText )
				{
					mapNameText.SetText( GetMapName() );
				}
				bool stayVisible = true;
				XuiSceneNavigateForward( Xui.GetLayer(2), stayVisible, optionsDiag, MapEditorMode::GetUserIndex() );
			}
			else if( pad->wPressedButtons & XINPUT_GAMEPAD_B )
			{
				if(ClearTile( pos ))
					Audio.Instance.PlayCue(AudioCue::UIClear );
				bCanPaintClear = true;
				bCanPaintTile = true;
			}
			else if( pad->wPressedButtons & XINPUT_GAMEPAD_START && m_miniMap == NULL)
			{
				m_startMenu = Xui.SceneCreate( "MapEditorMenu.xur", PlayerId::Invalid );
				XuiSceneNavigateFirst( m_editorHud, m_startMenu, m_userIndex );
			}
			else if ( pad->wPressedButtons & XINPUT_GAMEPAD_BACK)
			{
				if( IsMapModified() )
				{
					if (IsSaveEnabled())
					{
						OnSave();
					}
					else
					{
						OnSaveAs();
					}
				}
			}
			else if( pad->wPressedButtons & XINPUT_GAMEPAD_DPAD_RIGHT )
			{
				Audio.Instance.PlayCue( AudioCue::UISwitchRight );
				SelectNextTile();
			}
			else if( pad->wPressedButtons & XINPUT_GAMEPAD_DPAD_LEFT )
			{
				Audio.Instance.PlayCue( AudioCue::UISwitchLeft );
				SelectPrevTile();
			}
			else if( pad->wPressedButtons & XINPUT_GAMEPAD_DPAD_UP )
			{
				if (CanRotateTile())
				{
					Audio.Instance.PlayCue( AudioCue::UIRotateTileLeft );
					RotateTile( false );
				}
			}
			else if( pad->wPressedButtons & XINPUT_GAMEPAD_DPAD_DOWN )
			{
				if (CanRotateTile())
				{
					Audio.Instance.PlayCue( AudioCue::UIRotateTileRight );
					RotateTile( true );				
				}
			}
			else if( pad->wPressedButtons & XINPUT_GAMEPAD_LEFT_THUMB )
			{
				Audio.Instance.PlayCue( AudioCue::UIEyedropTile );
				EyedropTile( pos );
			}
			else if( pad->bPressedRightTrigger )
			{
				Audio.Instance.PlayCue( AudioCue::UICameraJumpCenter );
				Point nextPos = GetCenterOfMap();
				static Point fromPos = nextPos;
				if( m_camera.GetCursorHexPos() == nextPos )
				{
					nextPos = fromPos;
				}
				else
				{
					fromPos = m_camera.GetCursorHexPos();
				}
				m_camera.SetPositionAndPanTo( World.Map.WorldPosFromTile( nextPos ) );
			}
			else if( pad->bPressedLeftTrigger )
			{
				Audio.Instance.PlayCue( AudioCue::UICameraJump );
				Point center = GetCenterOfMap();
				Point nextPos(center.X, 0);
				if( pos == Point(center.X, 0) )
				{
					nextPos = Point( width, center.Y );
				}
				else if( pos == Point( width, center.Y ) )
				{
					nextPos = Point( center.X, height );
				}
				else if( pos == Point( center.X, height ) )
				{
					nextPos = Point(0, center.Y);
				}

				m_camera.SetPositionAndPanTo( World.Map.WorldPosFromTile( nextPos ) );

			}
			else
			{
				if( pad->wLastButtons & XINPUT_GAMEPAD_A )
				{
					if( bCanPaintTile )
					{
						PlaceTile( GetSelectedTile(), pos );
					}
				}
				else
				{
					bCanPaintTile = false;
					if( pad->wLastButtons & XINPUT_GAMEPAD_B )
					{
						if( bCanPaintClear )
						{							
							if(ClearTile( pos ))
								Audio.Instance.PlayCue(AudioCue::UIClear );
						}
					}
					else
					{
						bCanPaintClear = false;
					}
				}

				// Show mini map when button pressed.
				extern bool IsMiniMapButton(ATG::GAMEPAD* pad);
				bool shoulder_button_down = IsMiniMapButton(pad);
				if( shoulder_button_down )
				{
					if( m_miniMap == NULL )
					{
						extern HXUIOBJ ShowMiniMap(PlayerId playerId);
						m_miniMap = ShowMiniMap(PlayerId::Invalid);
						if( m_miniMap )
						{
							bool bStayVisible = true;
							XuiSceneNavigateForward( Xui.GetLayer(2), bStayVisible, m_miniMap, GetUserIndex() );
						}
					}
					else
					{
						XuiElementSetShow( m_miniMap, true );
					}
				}
				else
				{
					XuiDestroyObject(m_miniMap);
					m_miniMap = NULL;
				}
			}

#ifdef _XBOX
			// Innocuous code follows.  Feel free to ignore
			{
				static __int64 easter = 0;
				if( pad->wPressedButtons != 0 )
				{
					switch( pad->wPressedButtons )
					{
						case XINPUT_GAMEPAD_A:			easter = 0; break;
						case XINPUT_GAMEPAD_B:			easter = (easter << 3) + 1; break;
						case XINPUT_GAMEPAD_X:			easter = (easter << 3) + 2; break;
						case XINPUT_GAMEPAD_Y:			easter = (easter << 3) + 3; break;
						case XINPUT_GAMEPAD_DPAD_UP:	easter = (easter << 3) + 4; break;
						case XINPUT_GAMEPAD_DPAD_DOWN:	easter = (easter << 3) + 5; break;
						case XINPUT_GAMEPAD_DPAD_LEFT:	easter = (easter << 3) + 6; break;
						case XINPUT_GAMEPAD_DPAD_RIGHT:	easter = (easter << 3) + 7; break;
					};
					char name[32] = "";
					XUserGetName( m_userIndex, name, countof(name) );
					if ((easter == 0x0000000000092492) && (World.Map.GetWidth() * World.Map.GetHeight() == 81))
					{
						__int64 flags = 0;
						for (int i = 0; i < World.Map.GetWidth(); i++)
						{
							for (int j = 0; j < World.Map.GetHeight(); j++)
							{
								flags = (flags << 1) | (World.Map.IsLand(Point(i,j)) ? 1 : 0);
							}
						}
						if (flags == 0x25c12655015d5467)
						{
							DebugChannel.Printf( "Happy Easter!" );
							HiddenStats.Start();
						}
					}
				}
			}
#endif
		}
	}
}

//-----------------------------------------------------------------------------

HRESULT MapEditorMode::SaveMap( BinaryData& data )
{
	HRESULT result = E_FAIL;

	XCONTENTDEVICEID deviceId = UserManager.GetStorageDevice( GetUserIndex() );
	if( deviceId == XCONTENTDEVICE_ANY )
	{
		// Show failed message
		DisplayAlertDialog(
			XUSER_INDEX_ANY,
			NULL,
			AlertDialogStyle::OK,
			IDS_ALERT_SAVE_FAILED_MESSAGE,
			IDS_ALERT_SAVE_FAILED_TITLE);
	}
	else // storage device is selected
	{

	/*
		char savePath[MAX_PATH];
		if ( SHGetSpecialFolderPath( g_hWnd, savePath, CSIDL_APPDATA, TRUE ) )
		{
			strcat( savePath, "\\Plunder" );
			int error = SHCreateDirectoryEx( g_hWnd, savePath, NULL );

			if ( error != ERROR_SUCCESS )
			{
				int x = 6;
				x++;
			}

		}

		std::string fileName = savePath;
		fileName += "\\";
		fileName += m_currentFileName;
		SaveMap( fileName.c_str(), m_mapName, binData );
	*/


		const MapInfo* mapInfo = SaveManager.SaveUserMap( GetUserIndex(), NULL, data, deviceId );
		if( mapInfo != NULL )
		{
			m_currentMap = mapInfo;

			m_mapName = mapInfo->GetName();

			const WCHAR* dispName = mapInfo->GetMapFile().m_header.Name();
			ASSERT( m_mapName.Equals(dispName) );

			m_mapModified = false;
			result = S_OK;
			XuiChooseMap::instance->SetDirty();
			GetSaveCompleteEvent().Request( OnSaveCompleteFunctor() );
		}
	}

	return result;	
}

//-----------------------------------------------------------------------------

HRESULT MapEditorMode::LoadMap( const MapId &mapId )
{
	HRESULT result = E_FAIL;
	if( mapId != MapId::Invalid )
	{
		const MapInfo *mapInfo = MapManager.Find( mapId );
		if(mapInfo)
		{
			const MapFile& mapFile = mapInfo->GetMapFile();
			ClearMap();
			Point newSize( mapFile.m_header.Width(), mapFile.m_header.Height() );
			World.Map.SetSize( newSize.X, newSize.Y );
			m_mapSize = newSize;
			EntityManager.DeleteAll();
			bool success = World.Map.CreateFromMemory( mapFile );
			if(success)
			{
				World.Map.SetMapId( mapInfo->GetId() );
				m_mapName = mapFile.m_header.Name();
				Game.Settings.Initialize( mapInfo->GetId(), mapFile );
				SetModified();

				//center cursor afer load
				Point nextPos = GetCenterOfMap();
				m_camera.SetPositionAndPanTo( World.Map.WorldPosFromTile( nextPos ) );

				// remember which map is loaded
				m_currentMap = const_cast<MapInfo*>( mapInfo );

				BuildingList buildings;
				EntityManager.GetBuildingList( buildings );
				FOREACH(BuildingList, buildings, it )
				{
					if( (*it)->GetShape() == BuildingFacet::ShapeEnum::Town )
					{
						m_availableTownNames.Remove( (*it)->GetNameId() );
					}
				}

				ClearModified();
				result = S_OK;
			}
			else
			{
				ERROR("Failed to Create Map from memory.\n");
			}
		}
	}

	return result;
}

int MapEditorMode::GetNumBuildings() const
{
	BuildingList buildings = EntityManager.GetBuildings();
	return buildings.size();
}

int MapEditorMode::GetNumTowns() const
{
	BuildingList buildings = EntityManager.GetBuildings();
	int numTowns = 0;
	FOREACH( BuildingList, buildings, it )
	{
		BuildingFacet *bf = (*it);
		if( bf->GetParent()->GetTile()->GetType() == Tile::TOWN )
		{
			numTowns++;
		}
	}

	return numTowns;
}

int MapEditorMode::GetNumLairs() const
{
	BuildingList buildings = EntityManager.GetBuildings();
	int numLairs = 0;
	FOREACH( BuildingList, buildings, it )
	{
		BuildingFacet *bf = (*it);
		if( bf->GetParent()->GetTile()->GetType() == Tile::BASE )
		{
			numLairs++;
		}
	}

	return numLairs;
}

Point MapEditorMode::GetCenterOfMap() const
{
	int centerX = World.Map.GetWidth();
	int centerY = World.Map.GetHeight();
	centerX /= 2;
	centerY /= 2;
	return Point(centerX, centerY);
}

void MapEditorMode::ResizeMap()
{
	int oldWidth = World.Map.GetWidth();
	int oldHeight = World.Map.GetHeight();

	//if we're not really resizing, early out.
	if( (oldWidth == m_mapSize.X) && (oldHeight == m_mapSize.Y) )
	{
		return;
	}

	MapTileGrid *grid = World.Map.GetMapTileGrid();
	MapTileGrid oldTiles;
	oldTiles.Alloc( oldWidth, oldHeight );

	//suck out all the old tiles and place them in a temporary MapTileGrid
	Tile *waterTile = Tileset.FindTile( Tile::WATER );
	for( int x=0; x< oldWidth; x++ )
	{
		for( int y=0; y< oldHeight; y++ )
		{
			MapTile *tile = grid->Get( Point(x,y) );
			if( (x < m_mapSize.X ) && ( y < m_mapSize.Y ) )
			{
				//if we are in bounds of the new map
				oldTiles.Get( Point(x,y) )->Copy( *tile );
			}
			
			tile->Set( waterTile, NULL );
		}
	}

	//resize the map
	World.Map.SetSize( m_mapSize.X, m_mapSize.Y );
	
	//copy the old tiles back, filling with water where neccessary
	for( int y=0; y<m_mapSize.Y; y++ )
	{
		for( int x=0; x<m_mapSize.X; x++ )
		{
			MapTile *newTile = grid->Get( Point(x,y) );
			if( (x < oldWidth ) && ( y < oldHeight ) )
			{
				MapTile *tile = oldTiles.Get( Point(x,y) );
				newTile->Copy( *tile );
				tile->Set( waterTile, NULL );
			}
			else
			{
				newTile->Set( waterTile, NULL );
			}
		}
	}

	//lastly we need to make sure the buildings are still
	//in bounds and that the lair's skirt is not off the map
	EntityVector entities;
	EntityManager.GetEntityList( entities );
	FOREACH( EntityVector, entities, it )
	{
		BuildingFacet *building = (*it)->GetFacet<BuildingFacet>();
		if( building )
		{
			//for each building we want to make sure that it's still in bounds
			Point pos = (*it)->GetHexPosition();
			bool destroyBuilding = false;
			if( World.Map.InBounds(pos) )
			{
				if( (*it)->GetTile()->GetType() == Tile::BASE )
				{
					//if we have a base make sure each tile around it is in bounds
					ForEachHexDirection( dir )
					{
						Point checkPos = Hex::Add( pos, dir );
						if( !World.Map.InBounds(checkPos) )
						{
							destroyBuilding = true;
							break;
						}
					}
				}
			}
			else
			{
				destroyBuilding = true;
			}

			//if either the location or the skirt of a lair is out of bounds
			if( destroyBuilding )
			{
				//destroy it.
				RemoveEntity( (*it) );
			}
		}
	}	

	SetModified();
}

void MapEditorMode::ClearMap()
{
	EntityManager.DeleteAll();
	for( int y=0;y<World.Map.GetHeight();y++ )
	{
		for( int x=0;x<World.Map.GetWidth();x++ )
		{
			ClearTile( Point(x,y) );
		}
	}
	ParticleManager.DestroyAll();
}

//-----------------------------------------------------------------------------
// PAUL's magic Shrink-Wrap code
//-----------------------------------------------------------------------------

int Wraparound( int num, int size )
{
	assert(size > 0);
	int result = num % size;
	if (result < 0)
	{
		result += size;
	}
	return result;
}

void ShiftWorldX(int dx)
{
	MapTile tmp[64];

	Map& map = World.Map;
	MapTileGrid* grid = map.GetMapTileGrid();

	int width = map.GetWidth();
	assert(width <= countof(tmp));

	for ( int y=0; y<map.GetHeight(); ++y )
	{
		for ( int x=0; x<width; ++x )
		{
			int index = Wraparound(x+dx,width);
			MapTile* tile = grid->Get( x,y );
			tmp[index].Copy( *tile );
		}
		for ( int x=0; x<width; ++x )
		{
			Point pos(x,y);
			MapTile* tile = grid->Get( pos );
			tile->Copy( tmp[x] );
			BaseEntity* entity = tile->GetEntity();
			if (entity != NULL)
			{
				entity->SetHexPosition( pos );
			}
		}
	}

	EntityMap& list = EntityManager.GetEntities();
	for (EntityMap::iterator it=list.begin(); it!=list.end(); ++it)
	{
		BaseEntity* ent = it->second;
		Point pos = ent->GetHexPosition();
		int xx = Wraparound(pos.X+dx,width);
		ent->SetHexPosition( Point(xx,pos.Y) );
	}
}

void ShiftWorldY(int dy)
{
	MapTile tmp[64];

	Map& map = World.Map;
	MapTileGrid* grid = map.GetMapTileGrid();

	int height = map.GetHeight();
	assert(height <= countof(tmp));

	for ( int x=0; x<map.GetWidth(); ++x )
	{
		for ( int y=0; y<height; ++y )
		{
			int index = Wraparound(y+dy,height);
			MapTile* tile = grid->Get( x,y );
			tmp[index].Copy( *tile );
		}
		for ( int y=0; y<height; ++y )
		{
			Point pos(x,y);
			MapTile* tile = grid->Get( pos );
			tile->Copy( tmp[y] );
			BaseEntity* entity = tile->GetEntity();
			if (entity != NULL)
			{
				entity->SetHexPosition( pos );
			}
		}
	}

	EntityMap& list = EntityManager.GetEntities();
	for (EntityMap::iterator it=list.begin(); it!=list.end(); ++it)
	{
		BaseEntity* ent = it->second;
		Point pos = ent->GetHexPosition();
		int yy = Wraparound(pos.Y+dy,height);
		ent->SetHexPosition( Point(pos.X,yy) );
	}
}

//-----------------------------------------------------------------------------

// Saves the map as an official map through the debug console
bool SaveOfficialMap( const char filename[MAX_DISPLAYNAME_LENGTH] )
{
	bool bResult = false;
	if( Game.EditorMode )
	{
		char fname[MAX_DISPLAYNAME_LENGTH];
		String<MAX_DISPLAYNAME_LENGTH> mapName = MapEditorMode::Instance->GetMapName();
		if( filename == NULL )
		{
			wcstombs(fname, mapName, MAX_DISPLAYNAME_LENGTH );
		}
		else
		{
			strncpy(fname, filename, MAX_DISPLAYNAME_LENGTH);
		}

		BinaryWriter binData;
		World.Map.WriteBinary( mapName, binData );
		char filePath[256];
		sprintf_s(filePath, "d:\\Maps\\%s.map", fname );
		HANDLE hFile = CreateFile( filePath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
		if( hFile != INVALID_HANDLE_VALUE )
		{
			DWORD dwWritten;
			BOOL result = WriteFile( hFile, binData.Buffer(), binData.Size(), &dwWritten, NULL );
			if( result )
			{
				bResult = true;
				MapManager.Search();
				XuiChooseMap::instance->SetDirty();
			}
			CloseHandle(hFile);
		}
		else
		{
			ERROR("File not saved, invalid handle.\n");
		}
	}

	return bResult;
}

// This moves the map tiles and entities up/left until it hits the edge of the world
// then reduces the bottom/right size of the map to squeeze out all extra water tiles.
void ShrinkMap()
{
	Map& map = World.Map;

	MapTileGrid *grid = map.GetMapTileGrid();

	int left = map.GetWidth();
	int top = map.GetHeight();

	for ( int x=0; x<map.GetWidth(); ++x )
	{
		for ( int y=0; y<map.GetHeight(); ++y )
		{
			Point pos = Point(x,y);
			MapTile* tile = grid->Get( pos );
			if (tile->IsLand() || World.IsBlocked( pos )) // land or building?
			{
				if (x < left)
				{
					left = x;
				}
				if (y < top)
				{
					top = y;
				}
			}
		}
	}

	if (left > 0)
	{
		ShiftWorldX(-left);
	}
	if (top > 0)
	{
		ShiftWorldY(-top);
	}

	int width = 0;
	int height = 0;

	for ( int x=0; x<map.GetWidth(); ++x )
	{
		for ( int y=0; y<map.GetHeight(); ++y )
		{
			Point pos = Point(x,y);
			MapTile* tile = grid->Get( pos );
			if (tile->IsLand() || World.IsBlocked( pos )) // land or building?
			{
				if (x > width)
				{
					width = x;
				}
				if (y > height)
				{
					height = y;
				}
			}
		}
	}

	width = Math::Max( MapTileGrid::MinWidth, width );
	height = Math::Max( MapTileGrid::MinHeight, height );

	MapEditorMode::Instance->SetMapSize( Point(width,height) );

	MapEditorMode::Instance->SetModified();
}