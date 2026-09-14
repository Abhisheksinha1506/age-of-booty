#pragma once

#include "CustomXuiClass.h"
#include "CustomXuiDialog.h"

#include "Player\UserManager.h"
#include "World\SaveManager.h"
#include "World\MapManager.h"
#include "World\FileManager.h"

/* ---------- constants */

#define CHOOSE_MAP_XUI_RESOUCE_NAME				"ChooseMap.xur"

//-----------------------------------------------------------------------------

//this struct will be used to pass data into XuiChooseMap via Xui.SceneCreate() void pointer.
struct MapListData
{
	//the user index for the person who is requesting the map browser
	BYTE userIndex;
};

//-----------------------------------------------------------------------------

//this struct will be used to store the keys to the MapList map
struct MapIdKey
{
public:
	MapIdKey( const String<MAX_DISPLAYNAME_LENGTH> &name, const FILETIME &time, bool useTime, XCONTENTDEVICEID device, const char* filename )
	{
		m_useTime = useTime;
		m_name = name;
		m_time = time;
		m_deviceId = device;
		m_filename.Set( filename );
	}
	MapIdKey( const MapInfo *mapInfo, bool useTime )
	{
		m_useTime = useTime;
		m_time.dwHighDateTime = 0;
		m_time.dwLowDateTime = 0;
		m_filename.Clear();
		m_deviceId = XCONTENTDEVICE_ANY;
		if( mapInfo )
		{
		
			const UserMapInfo *userInfo = mapInfo->GetUserMapInfo();
			if( userInfo )
			{
				m_time = userInfo->m_saveItem.Time;
				m_deviceId = userInfo->m_saveItem.Content.DeviceID;
			}
			m_name = mapInfo->GetName();
			m_filename.Set( mapInfo->GetFilename() );
		}
	}
	MapIdKey( const MapIdKey &key )
	{
		m_useTime = key.m_useTime;
		m_name.Set( key.m_name );
		m_time = key.m_time;
		m_filename.Set( key.m_filename );
		m_deviceId = key.m_deviceId;
	}
	const char* GetFilename() const 
	{
		return m_filename;
	}
	~MapIdKey()
	{
		m_filename.Clear();
		m_name.Clear();
		m_time.dwHighDateTime = 0;
		m_time.dwLowDateTime = 0;
	}
	bool operator<(const MapIdKey &key) const
	{
		bool result = false;
		int res = 0;

		if( m_useTime )
		{
			res = CompareFileTime( &m_time, &key.m_time );
		}

		if( res == 0 )
		{
			res = wstricmp( m_name, key.m_name );
		}

		if( res == 0 )
		{
			res = stricmp( m_filename, key.m_filename );
		}

		if( res == 0 )
		{
			res = m_deviceId < key.m_deviceId ? -1 : 0;
		}

		result = (res < 0);

		return result;
	}
private:
	//for sorting
	String<MAX_DISPLAYNAME_LENGTH> m_name;
	FILETIME m_time;
	CharString<MAX_PATH> m_filename;
	XCONTENTDEVICEID m_deviceId;
	bool m_useTime;
};

typedef std::map<MapIdKey, MapId> MapIdContainer;
typedef std::pair<MapIdKey, MapId> MapIdPair;

//-----------------------------------------------------------------------------
class XuiChooseMap;

//each Map Page in the XuiChooseMap will inherit from this class
//which provides basic list functionality like adding maps, getting source text,
//and handling the list of data.  
class XuiBaseChooseMapPage : public CustomXuiClass
{
public:
	XuiBaseChooseMapPage( XuiChooseMap *parent, LPCWSTR className, LPCWSTR baseClass ): CustomXuiClass( className, baseClass )
	{
		m_parent = parent;
	}

	virtual ~XuiBaseChooseMapPage( ) 
	{ 		
		m_fileList.clear();
	}

	virtual bool HandleInit( HXUIOBJ hObj )
	{
		m_root = hObj;
		return false;
	}

	virtual bool HandleGetSourceText( int iItem, LPCWSTR *outText);

	virtual bool HandleGetItemCount( XUI_ITEMCOUNT countType, int *outCount ) 
	{
		if( countType == XUI_ITEMCOUNT_ALL )
		{
			(*outCount) = GetFullListSize();
			return true;
		}
		return false;
	}

	virtual void UpdateList() { }

	//used for letting XuiChooseMap know which page is currently active implemented in descendants.
	virtual bool OnSetFocus( XUIMessageSetFocus *msg ) = 0;

	const MapId GetItem(unsigned index)
	{
		if( index >= 0 )
		{
			if (index < m_fileList.size())
			{
				MapIdContainer::iterator it = m_fileList.begin();
				for( unsigned i=0; i<index; i++ )
					it++;
				return (*it).second;
			}
		}

		return MapId::Invalid;
	}

	void ClearMapList()
	{
		m_fileList.clear();
	}

	int GetItemPos( const MapId &mapId )
	{
		int pos = 0;
		for( MapIdContainer::iterator it = m_fileList.begin(); it != m_fileList.end(); it++ )
		{
			if( it->second == mapId )
			{
				return pos;
			}
			pos++;
		}
		return -1;
	}

	bool SetMapId( const MapInfo *mapInfo, bool useTime = false )
	{
		bool result = false;
		if( mapInfo )
		{
			MapIdKey key( mapInfo, useTime );
			m_fileList.insert( MapIdPair(key, mapInfo->GetId()) );
			result = true;
		}
		else
		{
			WARNING("SetMapId: MapInfo invalid.\n");
		}

		return result;
	}

	//adds an item to the data vector as well as the XuiList, increases the full list size
	//if setsel is true and the add was successful it will highlight the last added item
	bool AddItem( const MapId &mapId, bool useTime = false )
	{
		const MapInfo *info = MapManager.Find( mapId );		
		bool bSuccess = SetMapId( info, useTime );
		if( bSuccess )
		{
			m_fullListSize++;
			XuiListInsertItems( m_root, m_fileList.size()-1, 1);
		}
		else
		{
			WARNING("Failed to add item to list.\n");
		}
		return bSuccess;
	}

	bool RemoveItem()
	{
		bool bResult = false;
		HRESULT hr = XuiListInsertItems( m_root, m_fileList.size()-1, -1 );
		if( hr == S_OK )
		{
			m_fullListSize--;
			bResult = true;
		}
		return bResult;
	}

	bool SelectItem( const MapId &mapId )
	{
		unsigned pos = GetItemPos( mapId );
		if( pos < m_fullListSize )
		{
			XuiListSetCurSel(m_root, pos );
			return true;
		}
		return false;
	}

	void SelectItem( unsigned pos )
	{
		if( pos < m_fullListSize )
		{
			XuiListSetCurSel( m_root, pos );
		}
	}

	//if the cursor is not selected on anything but selections exist, select the 0 item.
	void UpdateCursor()
	{
		int selection = XuiListGetCurSel( m_root, NULL );
		if( (m_fullListSize > 0) && (selection < 0) )
		{
			SelectItem(0);
		}
	}

	//the number of maps loaded
	int GetListSize() const
	{
		return m_fileList.size();
	}

	//the number of all maps, even unloaded ones
	int GetFullListSize() const
	{
		return m_fullListSize;
	}

	enum MapType { MAPTYPE_OFFICIAL, MAPTYPE_USER, MAPTYPE_RECENT };

	//this function will get maps from the MapManager and if they are the specified type
	//will add them to this list.
	void PopulateList( MapType mapType );

protected:
	HXUIOBJ m_root;

	XuiChooseMap *m_parent;
	MapIdContainer m_fileList;

	//this is the number of all maps, even the ones which are not yet loaded
	unsigned int m_fullListSize;
};

//-----------------------------------------------------------------------------
class XuiChooseMap : public CustomXuiClass
{
public:
	//enums, classes, and structs
	enum MapListEnum { MAPLIST_OFFICIAL, MAPLIST_USER, MAPLIST_RECENT };

	//-------------------------------------------------------------------------
	class XuiOfficialMapList : public XuiBaseChooseMapPage
	{
	public:
		//public functions
		XuiOfficialMapList( XuiChooseMap *parent ): XuiBaseChooseMapPage( parent, L"OfficialMaps", XUI_CLASS_LIST )
		{ }

		virtual void UpdateList();
		virtual bool OnSetFocus( XUIMessageSetFocus *msg )
		{
			UpdateCursor();
			m_parent->SetCurrentList(XuiChooseMap::MAPLIST_OFFICIAL);
			return false;
		}
	};

	//-------------------------------------------------------------------------
	class XuiUserMapList : public XuiBaseChooseMapPage
	{
	public:
		XuiUserMapList( XuiChooseMap *parent ): XuiBaseChooseMapPage( parent, L"UserMaps", XUI_CLASS_LIST )
		{ }

		virtual void UpdateList();
		virtual bool OnSetFocus( XUIMessageSetFocus *msg )
		{
			UpdateCursor();
			m_parent->SetCurrentList(XuiChooseMap::MAPLIST_USER);
			return false;
		}

	private:
		XuiStateObject m_XButton;
	};

	//-------------------------------------------------------------------------
	class XuiRecentMapList : public XuiBaseChooseMapPage
	{
	public:
		XuiRecentMapList( XuiChooseMap *parent ): XuiBaseChooseMapPage( parent, L"RecentMaps", XUI_CLASS_LIST )
		{ }
	
		virtual void UpdateList();
		virtual bool OnSetFocus( XUIMessageSetFocus *msg )
		{
			UpdateCursor();
			m_parent->SetCurrentList(XuiChooseMap::MAPLIST_RECENT);
			return false;
		}
	};

public:
	//public functions
	XuiChooseMap();
	virtual ~XuiChooseMap();

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

	//Updates m_activeList and ensures an object is selected
	void SetCurrentList(MapListEnum mapList);
	BYTE GetUserIndex() { return m_userIndex; }

public:

	void RefreshLists();

	void __fastcall SetDirty()
	{ 
		m_dirty = true; 
	}

public:
	static XuiChooseMap* instance;
	EventSource1 FocusChangeEvent;

	bool DeleteMap( const MapReference& map, BYTE controllerIndex ); //will not work on official maps!

	// MoveRecentMap moves a map from recent maps to user maps.
	//
	// "newName" is an optional parameter in MoveRecentMap and is used for
	// changing the name of the map being moved.  This is used for when we
	// already have a user map with the same name as a recent map.
	// If "newName" is empty, the original map name is used.
	bool MoveRecentMap( const MapInfo* mapInfo, String<MAX_DISPLAYNAME_LENGTH> newName, bool ignoreCensor = false );
	bool MoveRecentMap( const MapInfo* mapInfo, bool ignoreCensor = false );
	bool MoveRecentMap( const MapReference& map, String<MAX_DISPLAYNAME_LENGTH> newName, bool ignoreCensor = false );
	bool MoveRecentMap( const MapReference& map, bool ignoreCensor = false );

	bool RenameUserMap( const MapReference& map, const String<MAX_DISPLAYNAME_LENGTH> &newName, bool ignoreCensor = false, bool launchKeyboard = false );

	//callbacks
	void __fastcall OnFileOperationComplete( FileManagerClass::FileOperationComplete &fileOp );
	void __fastcall OnFileLoad( const MapInfo *mapInfo );
	void __fastcall HandleDialog( XuiDialogReturnStruct &result );
	void __fastcall OnKeyboardInput( KeyboardRequestResult &res );
	void __fastcall OnUsersChanged( BaseSignal *data );
	void __fastcall OnDevicesChanged();

	void __fastcall OnUpdate();

private:
	//private functions
	void InitializeMembers();

	bool LoadMap(const MapId &mapId, BYTE controllerIndex);

	//turns on all the text and images associated with viewing an official map
	void SetOfficial( bool official );

	//Removes a map from the list and from the MapEditor, does not do any file manipulations
	bool RemoveMap( const XuiBaseChooseMapPage *page, const MapId &mapId );

	void NavigateBack();

	static EventSourceType<const MapInfo*>& XuiChooseMap::GetFileLoadEvent();
	static EventSourceSignal& XuiChooseMap::GetUserChangedEvent();
	static EventSource& XuiChooseMap::GetDeviceChangedEvent();

	InputClass::KeyboardCallback KeyboardInputFunctor();
	XuiDialogCallback HandleDialogFunctor();
	FileManagerClass::FileOpCallback FileOperationCompleteFunctor();
	FunctorSignal<XuiChooseMap> UsersChangedFunctor();
	BaseFunctor0 DeviceChangedFunctor();
	BaseFunctor1<const MapInfo*> FileLoadFunctor();
	Functor<XuiChooseMap> UpdateFunctor();

	// return selected MapId from m_activeList
	MapId GetSelectedMapId();

	// update mini-map and info-text
	void UpdateMapInfo(MapId mapId);

private:
	//private members
	HXUIOBJ m_XuiChooseMap;

	MapId m_currentMap; // which map has mini-map and info currently displayed?

	//map list classes
	XuiOfficialMapList *m_officialMaps;
	XuiUserMapList *m_userMaps;
	XuiRecentMapList *m_recentMaps;

	//map list objects
	XuiStateObject m_officialMapsObj;
	XuiStateObject m_userMapsObj;
	XuiStateObject m_recentMapsObj;

	//map statistics controls (these text objects are used to display information about the map)
	XuiStateObject m_mapStats; //group
	XuiStateObject m_mapNameText;
	XuiStateObject m_heightText;
	XuiStateObject m_widthText;
	XuiStateObject m_townsText;
	XuiStateObject m_basesText;

	//"official map" display controls
	XuiStateObject m_caIconImage;

	//these controls are used for capturing controller presses
	XuiStateObject m_XButtonReceiver;

	//on pc build, will not just use m_XButtonReceiver
	//will rely on button clicks on various onscreen buttons
	XuiStateObject m_MapListTabs;
	XuiStateObject m_RecentMapButton;
	XuiStateObject m_MyMapsButton;
	XuiStateObject m_OfficialMapButton;
	XuiStateObject m_MapOptionsButton;
	XuiStateObject m_SaveToMyMapsButton;

	XuiStateObject m_miniMap;

	MapListEnum m_activeList;
	bool m_dirty;

	//this data structure is just to help keep track of the values we use
	//when passing data between multiple functions.
	struct CurrentOperands
	{
		MapReference m_map;
		String<MAX_DISPLAYNAME_LENGTH> m_name;
		FileManagerClass::OperationType m_operation;
		
		CurrentOperands()
		{
			Clear();
		}

		void Clear()
		{
			m_operation = FileManagerClass::NoOperation;
			m_map.Clear();
			m_name.Clear();
		}

	} m_currentOperands;

private:

	BYTE m_userIndex; // which user is controller the map browser

};