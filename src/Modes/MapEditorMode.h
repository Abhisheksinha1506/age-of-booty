#pragma once

#include "GameMode.h"
#include "World\TileSet.h"
#include "World\SaveManager.h"
#include "Xui\XuiMapEditorHud.h"
#include "Player\UserManager.h"
#include "Util\Functor.h"
#include "Render\Water.h" // IDrawWorld

#include "MapEditor\CameraController.h"
#include "MapEditor\AvailableTownNameList.h"

typedef std::vector<Tile*> TileVector;
typedef std::vector<Tile*>::iterator TileVectorIterator;

const int NUM_LAIR_LIMIT = 8;
const int NUM_TOWN_LIMIT = 24;
const Vector4 DEFAULT_LIGHT_DIRECTION = Vector4(0.6f, +0.7f, +0.40f,0.0f);

const Vector4 MAP_LIGHT = DEFAULT_LIGHT_DIRECTION;
const Vector4 WATER_POSITION = Vector4(0.0f,500.0f,0.0f);
const Vector2 WATER_UV = Vector2(3,3);
const float	WATER_HEIGHT = 10000.0f;
const float	WATER_WIDTH = 10000.0f;

extern EventSource DeviceChangeEvents;
extern EventSource SaveCompleteEvent;

class MapEditorMode : public GameMode, IDrawWorld
{
	DEFINE_CLASS_ID( MapEditorMode )

public:
	//Public member functions
	//Whenever you remove a town, it's information is stored into a town info struct
	//so the next town you place is identical.
	struct TownInfo
	{
		int nameId;
		TownUpgrade::Enum upgradeLevel;
		int rotation;

		static const int Invalid = -1;
		static const int EyeDropNameId = -2; // negative for invalid

		void Clear()
		{
			nameId = Invalid;
			upgradeLevel = TownUpgrade::Enum::Plundered;
			rotation = 0;
		}

		TownInfo()
		{
			Clear();
		}

		~TownInfo()
		{
			Clear();
		}

		bool IsValid() const
		{
			return (nameId >= 0); // negative values are invalid
		}
	};

public:

	MapEditorMode();
	virtual ~MapEditorMode();

	enum SaveResultEnum { Invalid, Failed, Success, NameConflict };

	virtual void Begin();
	virtual void End();

	virtual void Update();
	virtual void DrawWorld();
	virtual void DrawUI();

	bool CanRotateTile();

	unsigned int GetHudDisplayItems();
	Point GetCursorHexPos() { return m_camera.GetCursorHexPos(); }

	bool CanPlaceTile( const Tile *tile, Point hexPos );
	bool SelectTile( const Tile *newTile );			
	bool PlaceTile( const Tile* tile, Point hexPos );
	bool ClearTile( Point hexPos );
	void EyedropTile( Point hexPos );

	Tile* GetNextTile( const Tile *fromTile ); 
	Tile* GetPrevTile( const Tile *fromTile ); 
	Tile* GetCursorTile( ); //returns the tile that is currently highlighted by the cursor.
	Tile* GetSelectedTile() { return m_selectedTile; } //returns the tile that is currently selected in the tile selector
	void SelectNextTile( ); //selects the next tile
	void SelectPrevTile( ); //selects the previous tile
	void RotateTile( bool clockwise );

	void ActivateMenu() { m_menuActive++; }
	void DeactivateMenu() { ASSERT(m_menuActive > 0); m_menuActive--; }
	bool IsMenuActive() { return m_menuActive != 0; }

	void SetModified();
	void ClearModified();

	bool IsMapModified() { return m_mapModified; }

	// return (true) if an existing map was loaded
	bool IsSaveEnabled(); // Save vs. SaveAs

	void SetMapSize( Point newMapSize );

	int GetNumBuildings() const;
	int GetNumTowns() const;
	int GetNumLairs() const;
	Point GetCenterOfMap() const;
	AvailableTownNameList* GetTownNames() { return &m_availableTownNames; }
	HXUIOBJ GetHudScene() { return m_editorHud; }
	
	TileVector* GetTiles() { return &m_tiles; }
	const WCHAR* GetMapName() { return m_mapName; }
	CameraController* GetCamera() { return &m_camera; }
	Point GetNewMapSize() { return m_mapSize; }

public:
	void __fastcall OnSave();
	HRESULT OnLoad( const MapId &mapId); //loads the specified load button
	void __fastcall OnSaveAs();
	void OnQuit();
	void LaunchMapBrowser();

	void __fastcall OnDeviceChange( );
	void __fastcall OnSaveComplete(); //callback from save manager notifying us of a completed save.
	void __fastcall HandleDialog( XuiDialogReturnStruct& input );
	void __fastcall HandleKeyboardInput( KeyboardRequestResult &result );
	void __fastcall OnUserChanged( BaseSignal *data );

public:
	//static public members
	static MapEditorMode* Instance;

public:
	//static public functions
	static BYTE GetUserIndex() { return m_userIndex; }
	static void SetUserIndex( BYTE newIndex, bool open ) 
	{
		m_userIndex = newIndex; 
		m_openBrowser = open;
	}

private:

	BaseFunctor0 OnDeviceChangeFunctor()
	{
		return Functor<MapEditorMode>(this, &MapEditorMode::OnDeviceChange );
	}
	BaseFunctor0 OnSaveCompleteFunctor()
	{
		return Functor<MapEditorMode>(this, &MapEditorMode::OnSaveComplete );
	}
	XuiDialogCallback HandleDialogFunctor()
	{
		return Functor1<MapEditorMode, XuiDialogReturnStruct&>(this, &MapEditorMode::HandleDialog);
	}
	InputClass::KeyboardCallback OnKeyboardInputFunctor()
	{
		return Functor1<MapEditorMode, KeyboardRequestResult&>(this, &MapEditorMode::HandleKeyboardInput);
	}
	FunctorSignal<MapEditorMode> OnUserChangedFunctor()
	{
		return FunctorSignal<MapEditorMode>(this, &MapEditorMode::OnUserChanged );
	}
	EventSource& GetDeviceChangeEvent()
	{
		return DeviceChangeEvents;
	}
	EventSource& GetSaveCompleteEvent()
	{
		return SaveCompleteEvent;
	}
	EventSourceSignal& GetUserChangedEvent();
	bool RebuildMiniMap();

	// DeviceRequest callback function
	void __fastcall SetDeviceForSave(DeviceRequestResult &result);

	void InitializeMembers();
	void Quit();
	
	void HandleInput();
	void DrawCamera(Camera3d& camera);
	void DrawWorld(Camera3d& camera, Camera3d& orig_camera);
	void DrawSky(Camera3d& camera);
	void DrawCursor(Camera3d& camera, const Vector4& cursorPos);

	// IDrawWorld interface
	void DrawReflectedWorld( Camera3d& camera, Camera3d& orig_camera );
	void DrawRefractedWorld( Camera3d& camera, Camera3d& orig_camera );

	Tile* GetTile( const Tile *getTile );
	void UpdateMapList();
	bool RemoveEntity( BaseEntity *entity );
	void ResizeMap();
	void ClearMap();

	HRESULT SaveMap( BinaryData& data );
	HRESULT LoadMap( const MapId &mapId );

	void __fastcall TrySaveName();
	void __fastcall TrySaveCallback(SaveResultEnum result);

	bool VerifyCurrentMap();
	void ProcessPad( ATG::GAMEPAD& pad );

private: //private member variables

	int m_curAngle; // hex rotation angle (0..5)

	unsigned int m_menuActive;
	bool m_mapModified;

	HXUIOBJ m_miniMap;
	HXUIOBJ m_editorHud;
	HXUIOBJ m_startMenu;
	HXUIOBJ m_chooseTownName;

	Tile *m_selectedTile;
	TileVector m_tiles;

	CameraController m_camera;
	Point m_mapSize;
	MapPointer m_currentMap;
	String<MAX_DISPLAYNAME_LENGTH> m_mapName; //the display name of the map.
	AvailableTownNameList m_availableTownNames;

	TownInfo m_lastTown;

	CustomPrimitive * mXCursor;
	static GameEffect s_mapCursorEffect;

	//information used by the HandleDialog function to decide what to do
	//after a QuitDialog has been closed, ie. which operation to continue...
	struct AfterQuitDialog
	{
		enum
		{
			None,
			ExitEditor,
			LoadMap,
		} m_operation;

		AfterQuitDialog()
		{
			Clear();
		}

		void Clear()
		{
			m_operation = None;
		}
	} m_quitDialogData; 

	// most recent selected device for active user
	DWORD m_lastDevice;

private:
	static BYTE m_userIndex;
	static bool m_openBrowser;
};

