#include "stdafx.h"
#include "FileLoader.h"
#include "Util\Timing.h"

// Singleton
FileLoaderClass FileLoader;

//-----------------------------------------------------------------------------

DWORD WINAPI ThreadFunc( LPVOID param ) 
{ 
	return FileLoader.Main();
} 

//-----------------------------------------------------------------------------

void FileLoaderClass::Startup()
{
	if (hThread == NULL)
	{
		int stack = 0; // default size
		int flags = CREATE_SUSPENDED;
		hThread = CreateThread(NULL, stack, ThreadFunc, NULL, flags, &m_threadId);
		if (hThread != NULL)
		{
			#define THREAD_INDEX(core,thread) ((core)*2+(thread))
			DWORD index = THREAD_INDEX(1,0);
			//maybe use SetThreadAffinityMask
			/*
			while (true)
			{
				DWORD hr = XSetThreadProcessor(hThread, index);
				if (hr == index)
					break;
			}
			*/
			int res = ResumeThread(hThread);
			assert(res != -1);
		}
		else
		{
			ERROR("thread failed.");
		}


		Timing.PerFrame.Request( UpdateFunctor() );
	}
}

//-----------------------------------------------------------------------------

void FileLoaderClass::Shutdown()
{
	if (hThread != NULL)
	{
		Timing.PerFrame.Cancel( UpdateFunctor() );
	}
	ClearWork();
	ClearLoaded();
}

//-----------------------------------------------------------------------------

bool FileLoaderClass::AddTask( BaseTask* task )
{
	bool added = false;
	if (task != NULL)
	{
		// Fall-back behavior is to load immediately
		if (!m_queueLoads || !IsReady())
		{
			task->Perform();
			FinishTask( task );
			return true; // does not mean load succeeded
		}
		m_mutex.Lock();
		m_workList.push( task );
		m_mutex.Unlock();
		added = true;
	}
	return added;
}

//-----------------------------------------------------------------------------

void FileLoaderClass::OnUpdate()
{
	// Limit the amount of time the main thread spends finishing task
	DWORD MaxWork = 3; // milliseconds

	DWORD t0 = GetTickCount();
	DWORD stopTime = t0 + MaxWork;

	while (true)
	{
		DWORD t1 = GetTickCount();
		if (t1 >= stopTime)
		{
			break;
		}
		BaseTask* task = NULL;
		m_mutex.Lock();
		if (!m_loadList.empty())
		{
			task = m_loadList.top();
			m_loadList.pop();
		}
		m_mutex.Unlock();
		if (task != NULL)
		{
			FinishTask(task);
		}
		else
		{
			break; // no work to do
		}
	}
}

//-----------------------------------------------------------------------------

DWORD FileLoaderClass::Main()
{
	if (hThread == NULL)
	{
		return ERROR_ACCESS_DENIED;
	}

	bool done = false; // Todo: exit?

	while (!done)
	{
		// Wait .01 seconds for more work
		Sleep(5);

		// Todo: wait for event to signal work?
		m_mutex.Lock();
		if (m_workList.empty())
		{
			m_working = false;
			m_mutex.Unlock();
			continue;
		}
		m_working = true;
		BaseTaskList list = m_workList;
		m_workList.c.clear(); // Todo: directly access container?
		m_mutex.Unlock();

		while (!list.empty())
		{
			BaseTask* task = list.top();
			list.pop();
			if (task != NULL)
			{
				task->Perform();
				if (task->IsComplete())
				{
					// Todo: avoid lock/unlock?
					m_mutex.Lock();
					m_loadList.push( task );
					m_mutex.Unlock();
				}
				else
				{
					ERROR("Is it okay for Perform() to not complete?\n");
					AddTask( task );
				}
			}
		}
	}
	return NO_ERROR; 
}

