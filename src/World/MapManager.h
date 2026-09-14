#pragma once
#include "MapFile.h"
#include "Util\Events.h"
#include "World\MapId.h"
#include "MapName.h"
#include "MapInfo.h"

//-----------------------------------------------------------------------------

// Singleton!
extern class MapManagerClass MapManager;

//-----------------------------------------------------------------------------

typedef std::vector<MapInfo*> MapInfoList;

class MapManagerClass
{
public:

	MapManagerClass();

	EventSource MapListChanged;

	void Clear();

	MapId GetDefaultMap();

	void Search( BYTE userIndex = XUSER_INDEX_ANY );

	int NumMaps() const
	{
		return m_mapList.size();
	}

	const MapInfoList& GetMaps()
	{
		return m_mapList;
	}

	const MapInfoList& GetUserMaps()
	{
		return m_userMapList;
	}

	// Callback function when storage devices change
	void __fastcall OnDevicesChanged();
	bool m_devicesChanged;
	void ResetDevices();

	// clear and maps that don't belong to user
	void SetCurrentUser(XUID user);

	void GetDownloadMaps( MapInfoList& result )
	{
		result.clear();

		for (unsigned i=0; i<m_mapList.size(); ++i)
		{
			MapInfo* info = m_mapList[i];
			if (!info->IsBusy() && info->GetSource() == MapSource::Download)
			{
				result.push_back( info );
			}
		}
	}

	// return list of recently played maps (in no particular order)
	void GetRecentMaps( MapInfoList& result )
	{
		result.clear();

		for (unsigned i=0; i<m_userMapList.size(); ++i)
		{
			MapInfo* info = m_userMapList[i];
			if (!info->IsBusy() && info->GetSource() == MapSource::Shared) // shared = recently played
			{
				result.push_back( info );
			}
		}
	}

	// return list of user-created maps (not shared)
	void GetUserMaps( MapInfoList& result )
	{
		result.clear();

		for (unsigned i=0; i<m_userMapList.size(); ++i)
		{
			MapInfo* info = m_userMapList[i];
			if (!info->IsBusy() && info->GetSource() == MapSource::UserCreated)
			{
				result.push_back( info );
			}
		}
	}

	MapId CurrentMap();

	bool IsLoaded(const MapId& id);

	MapInfoList* GetMapList (MapSource source)
	{
		switch ( source.Value() )
		{
		case MapSource::Original:
		case MapSource::Download:
			return &m_mapList;
		case MapSource::Shared:
		case MapSource::UserCreated:
			return &m_userMapList;
		}
		return NULL;
	}

	const MapInfo* Find(const MapId& id);

	const MapInfo* FindMap(const MapReference& map);

	const MapInfo* FindUserMap( const MapId& id, bool onlyUserCreated=false );

	const MapInfo* FindAny( const MapId& id, bool orig=false, bool user=false, bool shared=false );

	const MapInfo* FindByName(const char* fileName);

	const MapInfo* FindBySaveItem( const SaveItem &item, MapSource source );

	const MapInfo* FindMapBySource( MapId id, MapSource source );

	const MapInfo* FindRecentMap( MapId id )
	{
		return FindMapBySource(id,MapSource::Shared);
	}

	//searches only UserCreated and not Shared maps.  ie: for name conflcit checks
	const MapInfo* FindMapByDisplayName( const String<MAX_DISPLAYNAME_LENGTH>& name );

	//searches for a mapId in the user list, then modifies it.
	// Afterwards it returns the new MapId
	MapId CreateMapInfo( const MapId &mapId, const char* filename, const MapFile &mapFile, const UserMapInfo *userInfo );

	//searches the user map list and removes the map with this ID
	//can remove both UserCreated maps as well as RecentMaps
	bool RemoveUserMap( const MapId& id );

	bool RemoveMap( const MapReference& map );

	bool Verify(const MapId& map)
	{
		return (Find(map) != NULL);
	}

	// waiting for SendMap packet to fill in map
	const MapInfo* RegisterSharedMap( DWORD userIndex, const MapId& mapId );

	void HandlePacket(const class SendMapPacket& packet);

	bool AddDownloadMap(DWORD userIndex, const void* data, unsigned dataSize);

	void AddSearchMap(const char* fname, MapSource mapType, SaveItem *saveItem, DWORD userIndex)
	{
		AddMap(fname, mapType, saveItem, (BYTE)userIndex);
	}

	const MapInfo* AddUserMap(unsigned userIndex, const char* filename, BinaryData& data);

	void UpdateUserInfo (const MapInfo* mapInfo, const UserMapInfo& userInfo)
	{
		if (mapInfo != NULL)
		{
			MapInfo* unlock = const_cast<MapInfo*>( mapInfo );
			unlock->SetUserMapInfo( &userInfo );
		}
		else
		{
			WARNING("failed");
		}
	}


public:

	EventSourceType<const MapInfo*> FileLoadEvent;

	bool IsSearching()
	{
		return (m_search == Searching);
	}
	bool HasSearched()
	{
		return (m_search == SearchDone);
	}
	void SearchComplete()
	{
		ASSERT(m_search == Searching);
		m_search = SearchDone;
	}
	void SearchFailed()
	{
		ASSERT(m_search == Searching);
		m_search = NotSearching;
	}

	void VerifySearch( DWORD userIndex );

protected:

	void AddMap(const char* fname, 
				MapSource mapType = MapSource::Original, 
				SaveItem *saveItem = NULL, 
				BYTE userIndex = XUSER_INDEX_ANY );

private:

	MapInfo* FindPointer(const MapId& id)
	{
		const MapInfo* ptr = Find(id);
		if (ptr != NULL)
		{
			return const_cast<MapInfo*>( ptr );
		}
		return NULL;
	}

	bool InsertMap( MapInfo* info )
	{
		if (info != NULL)
		{
			switch (info->GetSource())
			{
			case MapSource::Shared:
			case MapSource::UserCreated:
				m_userMapList.push_back( info );
				return true;
			case MapSource::Download:
			case MapSource::Original:
				m_mapList.push_back( info );
				return true;
			default:
				ERROR("invalid map");
				break;
			}
		}
		return false;
	}

private:

	bool m_officialMaps;	// set (true) after official maps have been searched

	enum SearchState
	{
		NotSearching,
		Searching,
		SearchDone,
	};

	XUID m_searchUser;		// which user searched for and owns the items in m_userMapList
	SearchState m_search;

	MapInfoList m_mapList;		// Origial and Download maps
	MapInfoList m_userMapList;	// UserCreated and Shared maps
};