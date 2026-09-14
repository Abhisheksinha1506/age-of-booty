#pragma once

//-----------------------------------------------------------------------------

struct MapSource
{
	enum Enum
	{
		Invalid,
		Original,		// Certain Affinity original map
		Download,		// map from Certain Affinity sent out after release
		UserCreated,
		Shared,			// map received from RequestMap -> SendMap
	};

public:

	MapSource()
	{
		m_value = Invalid;
	}

	MapSource (Enum v)
	{
		m_value = v;
	}

	bool operator == (const Enum& v) const
	{
		return m_value == v;
	}
	bool operator != (const Enum& v) const
	{
		return m_value != v;
	}

	Enum Value () const
	{
		return m_value;
	}

private:

	Enum m_value;

};

//-----------------------------------------------------------------------------

struct SaveItem
{
	// time-stamp is useful for LRU (least recently used) recycling slots
	FILETIME		Time; // last write time
	XCONTENT_DATA	Content; //content package stores the filename for the package
	CharString<MAX_PATH> Filename; //this filename stores the internal filename inside the package "[SAVE_ROOT]:\\[Filename]"
};

//-----------------------------------------------------------------------------

//UserMapInfo is data used to load user created and recent maps.
//It contains information like the XCONTENT data.
struct UserMapInfo
{
	SaveItem m_saveItem;
	DWORD m_userIndex;
	bool m_valid;

	UserMapInfo()
	{
		m_valid = false;
		m_userIndex = 0;
		memset(&m_saveItem,0,sizeof(m_saveItem));
	}

	void SetName(const String<XCONTENT_MAX_DISPLAYNAME_LENGTH> &displayName)
	{
		wcscpy_s( m_saveItem.Content.szDisplayName, displayName );
	}

	void SetFileName( const char filename[XCONTENT_MAX_FILENAME_LENGTH] )
	{
		strcpy_s( m_saveItem.Content.szFileName, filename );
	}

	void operator=( const UserMapInfo &input )
	{
		SetName( input.m_saveItem.Content.szDisplayName );
		SetFileName( input.m_saveItem.Content.szFileName );
		m_saveItem.Content.DeviceID = input.m_saveItem.Content.DeviceID;
		m_saveItem.Content.dwContentType = input.m_saveItem.Content.dwContentType;
		m_saveItem.Filename.Set( input.m_saveItem.Filename );
		m_saveItem.Time = input.m_saveItem.Time;
		m_userIndex = input.m_userIndex;
		m_valid = input.m_valid;
	}

	void Init(DWORD user, MapSource source, SaveItem* saveItem)
	{
		if( saveItem )
		{
			m_saveItem = *saveItem;
			m_valid = true;
		}
		else
		{
			m_valid = false;
		}
		m_userIndex = ( source == MapSource::Download ) ? XUSER_INDEX_NONE : user;
	}

	XCONTENTDEVICEID GetDeviceId() const
	{
		if (m_valid)
		{
			return m_saveItem.Content.DeviceID;
		}
		return XCONTENTDEVICE_ANY;
	}
};

//-----------------------------------------------------------------------------

class MapPointer;

class MapPointerList
{
public:
	~MapPointerList()
	{
		ClearPointers();
	}
	void AddPointer(MapPointer* ptr)
	{
		if (ptr != NULL)
		{
			FOREACH( std::vector<MapPointer*>, m_pointerList, it)
			{
				MapPointer* cur = *it;
				if (cur == ptr)
				{
					WARNING("Already in pointer list.");
					break;
				}
			}
			m_pointerList.push_back( ptr );
		}
	}
	void RemovePointer(MapPointer* ptr)
	{
		FOREACH( std::vector<MapPointer*>, m_pointerList, it)
		{
			MapPointer* cur = *it;
			if (cur == ptr)
			{
				m_pointerList.erase( it );
				break;
			}
		}
	}
	inline void ClearPointers();
private:
	// List of pointers that reference this map.
	std::vector< class MapPointer* > m_pointerList;
};

//-----------------------------------------------------------------------------

class MapInfo : public MapPointerList
{
public:

	MapInfo()
	{
		m_busy = false;
		m_source = MapSource::Invalid;
	}
	~MapInfo()
	{
		ASSERT_MESSAGE( m_busy == false, "Trying to delete MapInfo while file-task pending!\n" );
	}

	MapInfo(MapId mapId, const char* fname, MapSource src)
	{
		m_busy = false;
		Init(mapId,fname,src);
	}

	MapId GetId() const
	{
		return m_id;
	}

	MapSource::Enum GetSource() const
	{
		return m_source.Value();
	}

	const WCHAR* GetName() const
	{
		// Todo: use filename if loading or failed?
		//mbstowcs( buffer, m_filename, countof(buffer) );
		return m_file.m_header.Name();
	}

	const char* GetFilename() const
	{
		return m_filename;
	}

	const UserMapInfo* GetUserMapInfo() const 
	{ 
		if( m_userMapInfo.m_valid )
		{
			return &m_userMapInfo; 
		}
		return NULL;
	}

	XCONTENTDEVICEID GetDeviceId() const
	{
		const UserMapInfo* info = GetUserMapInfo();
		if (info != NULL)
		{
			return info->GetDeviceId();
		}
		return XCONTENTDEVICE_ANY;
	}

	const MapFile& GetMapFile() const
	{
		return m_file;
	}

	void BuildFilename(char result[MAX_PATH]) const;

	bool IsBusy() const
	{
		return m_busy;
	}
	void SetBusy()
	{
		m_busy = true;
	}

	// Todo: rename LoadFromMemory?
	bool ThreadLoad(const void* buffer, unsigned bufferSize);

	void LoadFailed()
	{
		// Todo: how to remove from list?
		m_id = MapId::Invalid;
		m_source = MapSource::Invalid;
		m_busy = false;
	}

	bool IsValid() const
	{
		// check loading or failed?
		return (m_busy == false) && (m_source != MapSource::Invalid);
	}
	
protected:

	friend class MapManagerClass;
	friend class FileManagerClass;
	friend class SaveRecentTask;
	friend class SaveManagerClass;

	void SetFilename(const char* name);

	void Init( const MapId& mapId, const char* name, MapSource src )
	{
		m_id = mapId;
		m_source = src;
		SetFilename(name);
	}

	friend struct SaveWorkItem;

	//These functions are for use by the map browser
	void SetUserMapInfo( const UserMapInfo *userMapInfo ) 
	{ 
		if(userMapInfo)
		{
			m_userMapInfo = *userMapInfo; 
		}
		else
		{
			m_userMapInfo.m_valid = false;
		}
	}

private:

	MapId m_id; // CRC of map file

	MapSource m_source; // official vs. user-created etc.

	bool m_busy; // true = FileTask is pending (do not delete while busy!)
	
	MapFile m_file; // complete description from disk file

	static const int MaxFile = 128;
	CharString<MaxFile> m_filename;

	UserMapInfo m_userMapInfo;
};

//-----------------------------------------------------------------------------

class MapPointer
{
public:
	MapPointer()
	{
		m_mapId = MapId::Invalid;
		m_mapInfo = NULL;
	}
	~MapPointer()
	{
		Release();
	}
	void operator = (const MapInfo* ptr)
	{
		// Todo: use mutable to allow pointer list to be updated?
		MapInfo* newPtr = const_cast<MapInfo*>( ptr );
		if (newPtr != m_mapInfo)
		{
			Release();
			if (newPtr != NULL)
			{
				m_mapId = newPtr->GetId();
				m_mapInfo = newPtr;
				m_mapInfo->AddPointer( this );
			}
		}
	}
	operator MapInfo* ()
	{
		return m_mapInfo;
	}
	void Release()
	{
		if (m_mapInfo != NULL)
		{
			MapInfo* ptr = m_mapInfo;
			m_mapInfo = NULL;
			ptr->RemovePointer( this );
		}
		m_mapId = MapId::Invalid;
	}
	bool IsNull() const
	{
		return (m_mapInfo == NULL);
	}
	bool IsValid() const
	{
		return (m_mapInfo != NULL);
	}
	MapId GetId() const
	{
		if (m_mapInfo != NULL)
		{
			return m_mapInfo->GetId();
		}
		return m_mapId;
	}
private:
	friend class MapPointerList;
	void Clear()
	{
		m_mapInfo = NULL;
		// leave MapId intact to remember previous value
		if (m_mapInfo != NULL)
		{
			m_mapId = m_mapInfo->GetId();
		}
	}
private:
	class MapInfo* m_mapInfo;
	MapId m_mapId;
};

//-----------------------------------------------------------------------------

	void MapPointerList::ClearPointers()
	{
		FOREACH( std::vector<MapPointer*>, m_pointerList, it)
		{
			MapPointer* cur = *it;
			cur->Clear();
		}
		m_pointerList.clear();
	}

//-----------------------------------------------------------------------------

class MapReference
{
public:
	MapReference()
	{
		Clear();
	}
	void Clear()
	{
		m_mapId = MapId::Invalid;
		m_source = MapSource::Invalid;
		m_deviceId = XCONTENTDEVICE_ANY;
	}
	void Init(const MapInfo* mapInfo)
	{
		if (mapInfo != NULL)
		{
			m_mapId = mapInfo->GetId();
			m_source = mapInfo->GetSource();
			m_deviceId = mapInfo->GetDeviceId();
		}
		else
		{
			Clear();
		}
	}
	bool IsValid() const
	{
		return m_mapId.IsValid();
	}
	MapId GetId() const
	{
		return m_mapId;
	}
	MapSource::Enum GetSource() const
	{
		return m_source.Value();
	}
	XCONTENTDEVICEID GetDeviceId() const
	{
		return m_deviceId;
	}
	bool Equals( const MapInfo* info ) const
	{
		if (info != NULL)
		{
			if (info->GetId() == m_mapId)
			{
				if (m_source == info->GetSource())
				{
					if (info->GetDeviceId() == m_deviceId)
					{
						return true;
					}
					if (m_deviceId == XCONTENTDEVICE_ANY || info->GetDeviceId() == XCONTENTDEVICE_ANY)
					{
						return true; // match any device?
					}
				}
			}
		}
		return false;
	}
private:
	MapId				m_mapId;
	MapSource			m_source;
	XCONTENTDEVICEID	m_deviceId;
};
