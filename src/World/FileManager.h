#pragma once

#include "MapManager.h"
#include "SaveManager.h"

bool NameConflictCheck( const String<MAX_DISPLAYNAME_LENGTH> &checkName );
bool NameCensorCheck( const String<MAX_DISPLAYNAME_LENGTH> &checkName, DWORD userIndex );

extern class FileManagerClass FileManager;
class FileManagerClass
{
public:
	enum OperationType
	{
		NoOperation = 0,
		FileMove,
		FileRename,
		FileDelete,
		FileSave, //Implement the save functionality from the Save Manager?
	};

	enum OperationResult
	{
		Unknown,
		Success,
		Failed,
		NameConflict,
		NameCensored,
	};

	struct FileOperationComplete
	{
		OperationResult Result;
		OperationType Operation;

		MapId OldMapId; //the map id before the operation
		MapId NewMapId; //the newly made mapId (for file rename and move )

		FileOperationComplete()
		{
			Clear();
		}

		void Clear()
		{
			Result = Unknown;
			Operation = NoOperation;
			OldMapId = MapId::Invalid;
			NewMapId = MapId::Invalid;
		}
	};

	typedef BaseFunctor1<FileOperationComplete&> FileOpCallback;

private:
	struct WorkItem
	{
	private:
		enum
		{
			Ready,
			DoDevice,
			WaitDevice,
			DoCreate, //routes depending on operation type
			DoNameCheck, //performs censor and conflict checks
			DoOperation, //routes depending on operation type
			DoFileMove,
			DoFileRename,
			DoFileDelete,
			WaitSave, //waits for SaveManager to complete
			DoClose, //sends callback and clears operation
		} m_state;

		OperationType m_operation;

		DWORD m_userIndex;
		bool m_error;
		MapReference m_map;
		MapReference m_saveMap;
		FileOpCallback m_callback;

		XCONTENTDEVICEID	m_deviceId;
		String<XCONTENT_MAX_DISPLAYNAME_LENGTH> m_displayName;

		FileOperationComplete m_result;
		CharString<MAX_PATH> m_filename; //target internal filename

		BinaryWriter m_data;

		//if (true) will skip the specified name check
		bool m_ignoreCensor;
		bool m_ignoreConflict;

	public:
		WorkItem()
		{
			Clear();
		}
		bool IsBusy() const
		{
			return m_state != Ready;
		}
		void Clear()
		{
			m_state = Ready;
			m_operation = NoOperation;
			m_userIndex = XUSER_INDEX_NONE;
			m_error = false;
			m_map.Clear();
			m_callback.Clear();
			m_deviceId = 0; // XCONTENTDEVICE_ANY
			m_displayName.Clear();
			m_result.Clear();
			m_data.Clear();
			m_ignoreCensor = false;
			m_ignoreConflict = false;
		}
		void SetDisplayName(const WCHAR* displayName)
		{
			m_displayName = displayName;
		}

		//ToDo: Completely merge or completely split move and rename?
		// "newName" in CreateMoveTask is an optional parameter that allows
		// changing the recent map's name when saved in user maps.  If NULL
		// or empty, the map's original name is used.
		bool CreateMoveTask( const MapInfo* mapInfo, const WCHAR* newName, DWORD userIndex, FileOpCallback callback, bool ignoreCensored = false, bool ignoreConflict = false );
		bool CreateRenameTask( const MapInfo* mapInfo, const WCHAR* displayName, DWORD userIndex, FileOpCallback callback, bool ignoreCensored = false, bool ignoreConflict = false );
		bool CreateDeleteTask( const MapInfo* mapInfo, DWORD userIndex, FileOpCallback callback );

		bool GetError() const
		{
			return m_error;
		}

		void Update();

	private:
		//This code is simply a shared operation between CreateMoveTask and CreateRenameTask
		void CreateOperation(OperationType operation, const MapInfo* mapInfo, const WCHAR* displayName, DWORD userIndex, FileOpCallback callback, bool ignoreCensored = false, bool ignoreConflict = false );

		void SetError()
		{
			m_error = true;
		}

		
	};

public:
	FileManagerClass()
	{
		ASSERT( this == &FileManager );
		m_ready = false;
	}

	static EventSource& GetTimer()
	{
		return Timing.TenPerSecond; // or should we use PerFrame?
	}

	BaseFunctor0 UpdateFunctor()
	{
		return Functor<FileManagerClass>(this,&FileManagerClass::OnUpdate);
	}

	void Startup()
	{
		if (!m_ready)
		{
			GetTimer().Request( UpdateFunctor() );
			m_ready = true;
		}
	}
	void Shutdown()
	{
		if (m_ready)
		{
			GetTimer().Cancel( UpdateFunctor() );
			m_ready = false;
		}
	}
	bool IsBusy() const
	{
		for (int i=0; i<countof(m_workList); ++i)
		{
			if (m_workList[i].IsBusy())
			{
				return true;
			}
		}
		return false;
	}

	void __fastcall OnUpdate()
	{
		bool busy = false;
		for (int i=0; i<countof(m_workList); ++i)
		{
			WorkItem* work = &m_workList[i];
			work->Update();
			// acknowledge and flush any failed tasks
			if (work->GetError())
			{
				work->Clear();
			}
			busy |= work->IsBusy();
		}
		if (!busy)
		{
			Shutdown(); // go to sleep
		}
	}

	//the ignore boolean are to manually bypass the name checks
	// If "newDisplayName" not NULL or empty, the map's name will be changed
	// while it's moved from recent maps to user maps
	bool MoveMap( const MapInfo* mapInfo, const WCHAR* newDisplayName, DWORD userIndex, const FileOpCallback &callback, bool IgnoreCensored = false, bool IgnoreConflict = false )
	{
		if(!m_ready)
		{
			Startup();
		}
		WorkItem *work = GetWorkItem();
		if( work != NULL )
		{
			if( work->CreateMoveTask( mapInfo, newDisplayName, userIndex, callback, IgnoreCensored, IgnoreConflict ) )
			{
				return true;
			}
		}
		return false;
	}

	bool RenameMap( const MapInfo* mapInfo, const WCHAR* displayName, DWORD userIndex, FileOpCallback callback, bool IgnoreCensored = false, bool IgnoreConflict = false )
	{
		if(!m_ready)
		{
			Startup();
		}
		WorkItem *work = GetWorkItem();
		if( work != NULL )
		{
			if( work->CreateRenameTask( mapInfo, displayName, userIndex, callback, IgnoreCensored, IgnoreConflict ) )
			{
				return true;
			}
		}
		return false;
	}

	bool DeleteMap( const MapInfo* mapInfo, DWORD userIndex, FileOpCallback callback )
	{
		if(!m_ready)
		{
			Startup();
		}
		WorkItem *work = GetWorkItem();
		if( work != NULL )
		{
			if( work->CreateDeleteTask( mapInfo, userIndex, callback ) )
			{
				return true;
			}
		}
		return false;
	}
private:
	WorkItem* GetWorkItem()
	{
		for (int i=0; i<countof(m_workList); ++i)
		{
			WorkItem* work = &m_workList[i];
			if (!work->IsBusy())
			{
				return work;
			}
		}
		return NULL;
	}

private:
	WorkItem m_workList[1];
	bool m_ready;
};