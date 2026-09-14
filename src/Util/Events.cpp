#include "stdafx.h"
#include "Events.h"

//-----------------------------------------------------------------------------

typedef std::map<unsigned,int> PointerMap;
PointerMap* PointerRegistry = NULL;
#define ThePointerMap (*PointerRegistry)

// Todo: this is only needed to support access during static initializers?
PointerMap* GetPointerRegistry()
{
	if (PointerRegistry == NULL)
	{
		PointerRegistry = new PointerMap();
	}
	return PointerRegistry;
}

namespace Pointer
{
	void Register(void* ptr)
	{
		GetPointerRegistry();
		PointerMap::iterator it = ThePointerMap.find( unsigned(ptr) );
		if (it == ThePointerMap.end())
		{
			ThePointerMap[ unsigned(ptr) ] = 1;
		}
	}
	void Release(void* ptr)
	{
		GetPointerRegistry();
		PointerMap::iterator it = ThePointerMap.find( unsigned(ptr) );
		if (it != ThePointerMap.end())
		{
			ThePointerMap.erase( it );
		}
	}
	bool Verify(void* ptr)
	{
		GetPointerRegistry();
		PointerMap::iterator it = ThePointerMap.find( unsigned(ptr) );
		if (it != ThePointerMap.end())
		{
			return true;
		}
		return false;
	}
};

//-----------------------------------------------------------------------------
// OldEventSource
//-----------------------------------------------------------------------------

void OldEventSource::Request (EventReceiver* recv)
{
	if (recv != NULL)
	{
		if (Pointer::Verify(recv) == false)
		{
			ERROR("Attempting to use un-registered pointer?");
			return;
		}
		if (Find(recv) == m_requests.end())
		{
			m_requests.push_back(recv);
		}
	}
}

void OldEventSource::Cancel (EventReceiver* recv)
{
	if (recv != NULL)
	{
		RecvList::iterator it = Find(recv);
		if (it != m_requests.end())
		{
			m_requests.erase(it);
		}
	}
}

void OldEventSource::Send(Event id, void* data)
{
	for (unsigned i=0; i<m_requests.size(); i++)
	{
		EventReceiver* recv = m_requests[i];
		if (Pointer::Verify(recv))
		{
			recv->ReceiveEvent(id,data);
		}
		else
		{
			ERROR("pointer is no longer valid?");
			m_requests[i] = NULL; // Todo: remove or cleanup?
		}
	}
}

//-----------------------------------------------------------------------------
// EventSource
//-----------------------------------------------------------------------------

EventSource::List::iterator EventSource::Find(BaseFunctor0& func)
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

void EventSource::Request (BaseFunctor0& func)
{
	if (func.IsValid()) // Todo: Pointer::Verify( func.inst )
	{
		if (Find( func ) == m_requests.end())
		{
			m_requests.push_back( func );
		}
	}
	else
	{
		ERROR("Attempting to use un-registered pointer?");
	}
}

void EventSource::Cancel (BaseFunctor0& func)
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

void EventSource::Send()
{
	for (unsigned i=0; i<m_requests.size(); i++)
	{
		BaseFunctor0& func = m_requests[i];
		if (func.IsValid()) // Todo: Pointer::Verify( func.inst )
		{
			func.Call();
		}
		else
		{
			ERROR("pointer is no longer valid?");
			func.Clear(); // Todo: remove or cleanup?
		}
	}
}

//-----------------------------------------------------------------------------
// EventSource1
//-----------------------------------------------------------------------------

