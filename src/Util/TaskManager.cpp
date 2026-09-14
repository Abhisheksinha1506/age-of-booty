#include "stdafx.h"
#include "TaskManager.h"

// Singleton
TaskManagerClass TaskManager;

//-----------------------------------------------------------------------------

void TaskManagerClass::UpdateTimer()
{
	bool work = !m_taskList.empty();
	if (m_active != work)
	{
		BaseFunctor0 func = Functor<TaskManagerClass>(this,&TaskManagerClass::OnUpdate);
		if (work)
		{
			Timing.PerFrame.Request( func );
		}
		else
		{
			Timing.PerFrame.Cancel( func );
		}
		m_active = work;
	}
}

//-----------------------------------------------------------------------------

void TaskManagerClass::OnUpdate()
{
	Lock();
	std::vector< BaseTask* > finishList;
	for (List::iterator it=m_taskList.begin(); it!=m_taskList.end();)
	{
		BaseTask* task = *it;
		if (!task->IsComplete())
		{
			task->Perform();
		}
		if (task->IsComplete())
		{
			it = m_taskList.erase( it );
			finishList.push_back( task ); // separate list for processing
		}
		else
		{
			++it;
		}
	}
	Unlock();
	// Allow finish calls to modify the task list
	for (unsigned i=0; i<finishList.size(); ++i)
	{
		BaseTask* task = finishList[i];
		FinishTask( task );
	}
	UpdateTimer();
}

//-----------------------------------------------------------------------------

void TaskManagerClass::FinishTask(BaseTask* task)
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
