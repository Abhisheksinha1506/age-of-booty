#pragma once

//-----------------------------------------------------------------------------
// BaseTask
//-----------------------------------------------------------------------------

class BaseTask
{
private:
	bool m_failed;
	bool m_complete;
public:
	BaseTask()
	{
		m_failed = false;
		m_complete = false;
	}
	virtual ~BaseTask()
	{
	}
	bool IsComplete() const
	{
		return m_complete;
	}
	bool IsFailed() const
	{
		return m_failed;
	}
	bool IsSuccess() const
	{
		return m_complete && !m_failed;
	}
	void SetFailed()
	{
		m_failed = true;
		m_complete = true;
	}
	void SetSuccess()
	{
		m_failed = false;
		m_complete = true;
	}
	void Reset()
	{
		m_failed = false;
		m_complete = false;
	}
	virtual void Perform() = 0;
	virtual void TaskFinish() = 0;
	virtual void TaskFailed() = 0;
};

//-----------------------------------------------------------------------------
// TaskManager
//-----------------------------------------------------------------------------

// Singleton
extern class TaskManagerClass TaskManager;

class TaskManagerClass
{
public:

	TaskManagerClass()
	{
		m_active = false;
		m_locked = false;
	}

	void UpdateTimer();

	void AddTask( BaseTask* task)
	{
		if (task != NULL)
		{
			Lock();
			m_taskList.push_back(task);
			Unlock();
			UpdateTimer();
		}
	}

	void __fastcall OnUpdate();

	bool IsBusy() const
	{
		if (!m_locked)
		{
			if (m_taskList.empty())
			{
				return false;
			}
		}
		return true;
	}

private:

	void Lock()
	{
		ASSERT(m_locked == false);
		m_locked = true;
	}
	void Unlock()
	{
		ASSERT(m_locked);
		m_locked = false;
	}

	void FinishTask(BaseTask* task);

private:

	bool m_locked;
	bool m_active; // is update timer function hooked?
	typedef std::vector< BaseTask* > List;
	List m_taskList;
};

//-----------------------------------------------------------------------------
// OverlappedTask - useful for handling Overlapped IO calls.
//-----------------------------------------------------------------------------

class OverlappedTask : public BaseTask
{
public:
	OverlappedTask()
	{
		ZeroMemory( &m_overlapped, sizeof(XOVERLAPPED) );
		// hEvent not required since we're just polling.
	}
	virtual void OverlappedTask::Perform()
	{
		if (!XHasOverlappedIoCompleted( &m_overlapped ))
		{
			return; // still waiting
		}
		DWORD result = ERROR_SUCCESS;
		//XGetOverlappedResult(&m_overlapped,&result,false);
		if (result == ERROR_SUCCESS)
		{
			SetSuccess();
		}
		else
		{
			SetFailed();
		}
	}
	virtual void TaskFinish()
	{
	}
	virtual void TaskFailed()
	{
	}
protected:
	// Must persist through duration of the asynchronous call.
    XOVERLAPPED m_overlapped;
};
