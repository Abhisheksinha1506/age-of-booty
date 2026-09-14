#pragma once

#include "Util\Functor.h"
#include "Player\UserManager.h"
#include "Util\Events.h"
#include "MapName.h"
#include "UI\StringTable.h"
#include "MapManager.h"

class MapInfo;

extern void NextRecentName(XCONTENTDEVICEID dev, unsigned userIndex, char fname[MAX_PATH]);

//-----------------------------------------------------------------------------

// XContentCreate is used to open a content package

// Two possible names for our content packages
#define DLC_MAP_FILE "DlcMaps"		// individual files are named "DLC#.map"
#define USER_MAP_FILE "UserMaps"	// individual files are named "User#.map"

//-----------------------------------------------------------------------------

bool IsMemoryCard(XCONTENTDEVICEID id);
bool IsHardDrive(XCONTENTDEVICEID id);

//-----------------------------------------------------------------------------
// SaveManager
//-----------------------------------------------------------------------------

#include "UI\Input.h"
#include "Util\Timing.h"

// Singleton
extern class SaveManagerClass SaveManager;

//-----------------------------------------------------------------------------
// ContentPackage
//-----------------------------------------------------------------------------

class ContentPackage
{
public:

	static ContentPackage* GetPackage( XCONTENTDEVICEID dev );

	ContentPackage(XCONTENTDEVICEID dev);

	XCONTENTDEVICEID GetDeviceId() const
	{
		return m_deviceId;
	}

	XUID GetXuid()
	{
		return m_owner;
	}

	DWORD Open(DWORD user, const XCONTENT_DATA& contentData, DWORD flag); // aka Mount or Create
	DWORD OpenAlways(DWORD user, const XCONTENT_DATA& contentData)
	{
		return Open(user,contentData,XCONTENTFLAG_OPENALWAYS);
	}
	DWORD OpenExisting(DWORD user, const XCONTENT_DATA& contentData)
	{
		return Open(user,contentData,XCONTENTFLAG_OPENALWAYS);
		// Todo: only existing?
		//return Open(user,contentData,XCONTENTFLAG_OPENEXISTING);
	}
	bool Close();

	// return (S_OK) if okay or (ERROR_IO_PENDING) if busy
	HRESULT Update();

	bool IsOpen()
	{
		return (m_state == Created);
	}
	bool IsBusy()
	{
		return (m_state==Creating) || (m_state==Closing);
	}
	bool IsCreating()
	{
		return m_state == Creating;
	}
	bool IsClosed()
	{
		return m_state == Closed;
	}

	bool Equals(XUID xuid, const XCONTENT_DATA& contentData);

	// Note: full content filename = "Device#:\\User1.map"
	// we assign an arbitrary text tag "Device#" to each device for standard file access.
	// must use multiple tags because we can have multiple packages open.
	void BuildName(char result[MAX_PATH], const char* name=NULL)
	{
		if (name == NULL)
		{
			sprintf_s(result, MAX_PATH, "Device%d", m_deviceId);
			//sprintf_s(result, MAX_PATH, "", m_deviceId );
		}
		else
		{
			//sprintf_s(result, MAX_PATH, "Device%d:\\%s", m_deviceId, name);
			sprintf_s(result, MAX_PATH, "%s", name);
		}
	}

private:

	enum StateType
	{
		Closed,
		Creating,
		Created,
		Closing,
	};
	
	StateType m_state;

	XUID m_owner; // which user opened the package
	XCONTENTDEVICEID m_deviceId;
	XCONTENT_DATA m_contentData;
	XOVERLAPPED xov;
};


//-----------------------------------------------------------------------------
// SaveItem
//-----------------------------------------------------------------------------

struct SaveMapTask : public BaseTask
{
private:

	enum SaveState
	{
		Ready,
		DoDevice,
		WaitDevice,
		DoCreate,
		WaitCreate,
		DoWrite,
		DoClose,
	};

	// temporary
	SaveState m_state;
	bool m_error; // set (true) if something failed
	unsigned m_userIndex;
	XCONTENT_DATA m_contentData;

	CharString<128> m_filename;

	const MapInfo* m_mapInfo; // Todo: MapPointer?

	BinaryWriter m_data;

	SaveItem m_saveItem;

#ifndef RETAIL_BUILD
	float m_timeWriteStarted;
#endif

public:

	SaveMapTask()
	{
		Clear();
	}
	~SaveMapTask()
	{
	}

	bool IsBusy() const
	{
		return m_state != Ready;
	}

	void Clear()
	{
		m_state = Ready;
		m_error = false;
		m_userIndex = XUSER_INDEX_NONE;
		memset(&m_contentData,0,sizeof(m_contentData));
		m_contentData.DeviceID = XCONTENTDEVICE_ANY;
		m_contentData.dwContentType = XCONTENTTYPE_SAVEDGAME;
		m_data.Clear();
		m_mapInfo = NULL;
	}

	bool Create(DWORD userIndex, const MapInfo* mapInfo, BinaryData& data, XCONTENTDEVICEID device = XCONTENTDEVICE_ANY);

	bool _GetError() const
	{
		return m_error;
	}

	void Perform(); // TaskUpdate function

	void TaskFinish()
	{
		extern EventSource SaveCompleteEvent;
		SaveCompleteEvent.Send();
	}
	void TaskFailed();

private:

	void SetError()
	{
		BaseTask::SetFailed();
		m_error = true;
	}

	void Init(XCONTENTDEVICEID device, const char* fileName, const WCHAR* description)
	{
		m_contentData.DeviceID = device;
		strcpy_s( m_contentData.szFileName, fileName );
		wcscpy_s( m_contentData.szDisplayName, description );
	}

	bool CreateContent();

	bool WriteData();

	void Finish()
	{
	}
};

//-----------------------------------------------------------------------------
// SaveManagerClass
//-----------------------------------------------------------------------------

class SaveManagerClass
{
public:

	SaveManagerClass()
	{
		assert(this == &SaveManager); // singleton!
	}

	bool IsBusy() const
	{
		return TaskManager.IsBusy();
	}

	const MapInfo* SaveUserMap(unsigned userIndex, const char* filename, BinaryData& data, XCONTENTDEVICEID device = XCONTENTDEVICE_ANY);

	bool SaveRecentMap(unsigned userIndex, const MapInfo* mapInfo, BinaryData& data, XCONTENTDEVICEID device = XCONTENTDEVICE_ANY)
	{
		char fname[MAX_PATH];
		NextRecentName(device, userIndex, fname);

		Debug::Print("SaveRecentMap = %s\n", fname);

		// replace temporary "Share?" name.
		MapInfo* shared = const_cast<MapInfo*>( mapInfo );
		shared->SetFilename( fname );

		return Save(userIndex,mapInfo,data,device);
	}

	bool SaveDownloadMap(unsigned userIndex, const MapInfo* mapInfo, BinaryData& data, XCONTENTDEVICEID device = XCONTENTDEVICE_ANY)
	{
		Debug::Print("SaveDownloadMap = %s\n", mapInfo->GetFilename());
		return Save(userIndex,mapInfo,data,device);
	}

private:

	bool Save(unsigned userIndex, const MapInfo* mapInfo, BinaryData& data, XCONTENTDEVICEID device = XCONTENTDEVICE_ANY);

};
