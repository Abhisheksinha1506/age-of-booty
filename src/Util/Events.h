#pragma once

/*
	USEAGE:

		// Global variable
		EventSource MyEventSource;

		class MyClass : EventReceiver
		{
			void Create()
			{
				MyEventSource.Request(this);
			}
			void Destroy()
			{
				MyEventSource.Request(this);
			}
			void ReceiveEvent(Event id, void* data)
			{
				// do something
			}
		};

		void Update()
		{
			MyEventSource.Send();

			Event specific = 12345;
			MyEventSource.Send( specific );
		}
*/

//-----------------------------------------------------------------------------

struct EventEnum
{
	enum Enum
	{
		All		= 0,
		Signal,
		Update,
		Other,
		Add,
		Remove,
		Timer,
		Hud,
		FinishTask, // callback from FileLoader
	};
};
typedef EventEnum::Enum Event;

class EventSource;
class EventReceiver;

//-----------------------------------------------------------------------------
//
// A somewhat kludgey system to ensure pointers are safe to use
//
namespace Pointer
{
	void Register(void* ptr);
	void Release(void* ptr);
	bool Verify(void* ptr);
};

//-----------------------------------------------------------------------------

class EventReceiver
{
public:

	EventReceiver()
	{
		Pointer::Register( this );
	}
	virtual ~EventReceiver()
	{
		Pointer::Release( this );
	}

public:

	virtual void ReceiveEvent(Event id, void* data) = 0;
};

//-----------------------------------------------------------------------------

class OldEventSource
{
public:

	void Request (EventReceiver* recv);

	void Cancel (EventReceiver* recv);

	// specific Id is optional
	void Send(Event id, void* data=NULL);

	void Send(void* data=NULL)
	{
		Send(Event::Signal,data);
	}

private:

	typedef std::vector<EventReceiver*> RecvList;

	RecvList::iterator Find(EventReceiver* recv)
	{
		for (RecvList::iterator it=m_requests.begin(); it!=m_requests.end(); ++it)
		{
			if (*it == recv)
			{
				return it;
			}
		}
		return m_requests.end();
	}

private:

	// list of receivers that have requested events
	RecvList m_requests;

};

//-----------------------------------------------------------------------------
// Version of EventSource that uses Functor's for callbacks
//-----------------------------------------------------------------------------

#include "Functor.h"

class EventSource
{
public:

	void Request (BaseFunctor0& recv);

	void Cancel (BaseFunctor0& recv);

	void Send();

private:

	typedef std::vector<BaseFunctor0> List;

	List::iterator Find(BaseFunctor0& func);

private:

	// list of receivers that have requested callbacks
	List m_requests;

};

template <typename Type> class EventSourceType
{
public:

	typedef BaseFunctor1<Type> FUNCTOR;

	void Request (FUNCTOR& func)
	{
		if (func.IsValid()) // Todo: Pointer::Verify( func.inst )
		{
			if (Find( func ) == m_requests.end())
			{
				m_requests.push_back( func );
			}
			else
			{
				WARNING("EventSource: redundant requests for callbacks.\n");
			}
		}
		else
		{
			ERROR("Attempting to use un-registered pointer?");
		}
	}

	void Cancel (FUNCTOR& func)
	{
		if (func.IsValid())
		{
			List::iterator it = Find(func);
			if (it != m_requests.end())
			{
				m_requests.erase(it);
			}
			else
			{
				WARNING("Event request not found?\n");
			}
		}
	}

	void Send(Type data)
	{
		for (unsigned i=0; i<m_requests.size(); i++)
		{
			BaseFunctor1<Type>& func = m_requests[i];
			if (func.IsValid()) // Todo: Pointer::Verify( func.inst )
			{
				func.Call(data);
			}
			else
			{
				ERROR("pointer is no longer valid?");
				func.Clear(); // Todo: remove or cleanup?
			}
		}
	}

private:

	typedef std::vector< FUNCTOR > List;

	typename List::iterator Find(FUNCTOR& func)
	{
		for (List::iterator it=m_requests.begin(); it!=m_requests.end(); ++it)
		{
			if (func.Equals( *it ))
			{
				return it;
			}
		}
		return m_requests.end();
	}

private:

	// list of receivers that have requested callbacks
	List m_requests;

};

typedef EventSourceType<void*> EventSource1;

typedef EventSourceType<class BaseSignal*> EventSourceSignal;

//-----------------------------------------------------------------------------
// Todo: OPTIMIZED version that filters by event ids?
// this is better than filtering after receiving all events
// an alternative is to use specific sources to manually filter
//-----------------------------------------------------------------------------

#if 0
class EventMultiSource
{
	typedef std::map<Event,EventSource1> Map;

	Map m_requests;

public:

	void Request (Event id, BaseFunctor& func)
	{
		Map::iterator it = m_requests.find(id);
		if (it == m_requests.end())
		{
			static EventSource1 tmp;
			m_requests[id] = tmp;
			m_requests[id].Request( func );
		}
		else
		{
			it->second.Request( func );
		}
	}
	void Cancel (BaseFunctor& func)
	{
		for (Map::iterator it=m_requests.begin(); it!=m_requests.end(); ++it)
		{
			it->second.Cancel(func);
		}
	}
	void Cancel (Event id, BaseFunctor& func)
	{
		Map::iterator it = m_requests.find(id);
		if (it != m_requests.end())
		{
			it->second.Cancel(func);
		}
	}

	void Send(Event id, void* data)
	{
		Map::iterator it = m_requests.find(id);
		if (it != m_requests.end())
		{
			it->second.Send(data);
		}
		if (id != Event::All)
		{
			it = m_requests.find( Event::All );
			if (it != m_requests.end())
			{
				it->second.Send(data);
			}
		}
	}
};
#endif

//-----------------------------------------------------------------------------
