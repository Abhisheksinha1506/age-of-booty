#pragma once
#include <stack>
#include "TaskManager.h" // BaseTask
#include "String.h" // CharString

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct FileTask : public BaseTask
{
private:

	CharString<128> m_filename;
	void* m_buffer;
	int m_bufferSize;

public:

	FileTask()
	{
		m_buffer = NULL;
		m_bufferSize = 0;
	}
	virtual ~FileTask()
	{
		FreeBuffer();
	}

	void SetName(const char* fname)
	{
		m_filename = fname;
	}
	const char* GetFilename() const
	{
		return m_filename;
	}

	void FreeBuffer()
	{
		if (m_buffer != NULL)
		{
			::free(m_buffer);
			m_buffer = NULL;
			m_bufferSize = 0;
		}
	}

	void Reset()
	{
		assert(m_buffer == NULL);
		m_filename.Clear();
		BaseTask::Reset();
	}

	void* Buffer()
	{
		return m_buffer;
	}
	unsigned BufferSize() const
	{
		return m_bufferSize;
	}

	void SetBuffer(void* buffer, unsigned size)
	{
		m_buffer = buffer;
		m_bufferSize = size;
	}
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct Mutex
{
	HANDLE hMutex;

	Mutex( const char * mutexId )
	{
		hMutex = CreateMutex(NULL,false,mutexId);
		assert(hMutex != 0);
	}
	~Mutex()
	{
		if (hMutex != NULL)
		{
			CloseHandle(hMutex);
			hMutex = NULL;
		}
	}
	void Lock()
	{
		assert(hMutex != 0);
		DWORD res = WaitForSingleObject(hMutex, INFINITE);
		assert(res != WAIT_FAILED);
	}
	void Unlock()
	{
		DWORD res = ReleaseMutex(hMutex);
		assert(res != 0); // zero = failure
	}
};

//-----------------------------------------------------------------------------

// Singleton
extern class FileLoaderClass FileLoader;

typedef std::stack< BaseTask* > BaseTaskList;

class FileLoaderClass
{
public:

	FileLoaderClass()
		: m_mutex("FileLoaderClass")
	{
		hThread = 0;
		m_threadId = 0;
		m_queueLoads = true;
		m_working = false;
	}
	~FileLoaderClass()
	{
		Shutdown();
	}

	void ClearWork()
	{
		m_mutex.Lock();
		while (!m_workList.empty())
		{
			BaseTask* task = m_workList.top();
			m_workList.pop();
			delete task;
		}
		m_mutex.Unlock();
	}
	void ClearLoaded()
	{
		m_mutex.Lock();
		while (!m_loadList.empty())
		{
			BaseTask* task = m_loadList.top();
			m_loadList.pop();
			delete task;
		}
		m_mutex.Unlock();
	}

	bool IsReady()
	{
		return hThread != NULL;
	}
	bool IsBusy()
	{
		m_mutex.Lock();
		bool busy = m_working || !m_workList.empty() || !m_loadList.empty();
		m_mutex.Unlock();
		return busy;
	}

	bool AddTask( BaseTask* task );

	void Startup();

	void Shutdown();

protected:

	void FinishTask(BaseTask* task)
	{
		if (task != NULL)
		{
			assert( task->IsComplete() );
			if (task->IsFailed())
			{
				task->TaskFailed();
			}
			else
			{
				task->TaskFinish();
			}
			delete task;
		}
	}

	BaseFunctor0 UpdateFunctor()
	{
		return Functor<FileLoaderClass>(this, &FileLoaderClass::OnUpdate);
	}

	// called once per frame by the main thread
	void __fastcall OnUpdate();

private:

	friend DWORD WINAPI ThreadFunc(void*);

	// this is the main loop that runs in a separate thread
	DWORD Main();

private:

	HANDLE hThread;
	DWORD m_threadId;

	Mutex m_mutex; // manage access to free/work/load lists

	BaseTaskList m_workList;	// files waiting to be loaded
	BaseTaskList m_loadList;	// files loaded

	bool m_queueLoads;			// (true) use thread for background loading
	bool m_working;				// true when file loader is actively processing work items
};

