#pragma once

#include "Player\UserIndex.h"

class NetSession;

#undef RICH_PROPERTIES // we are using Contexts with no Properties values

//-----------------------------------------------------------------------------

struct PresenceContext
{
public:
	DWORD dwContextId;
	DWORD dwContextValue;

public:

	PresenceContext(DWORD context=0, DWORD value=0)
	{
		dwContextId = context;
		dwContextValue = value;
	}
};

typedef std::vector<PresenceContext> PresenceContexts;

//-----------------------------------------------------------------------------

#ifdef RICH_PROPERTIES

struct PresenceProperty
{
public:
	DWORD dwPropertyId;
	DWORD cbValue;
	CONST VOID *pvValue;

public:

	PresenceProperty()
	{
		dwPropertyId = 0;
		cbValue = 0;
		pvValue = NULL;
	}

	bool PresenceProperty::operator == (const PresenceProperty &op) const
	{
		return (dwPropertyId == op.dwPropertyId) && (cbValue == op.cbValue) && (pvValue == op.pvValue);
	}

	bool PresenceProperty::operator != (const PresenceProperty &op) const
	{
		return (dwPropertyId != op.dwPropertyId) || (cbValue != op.cbValue) || (pvValue != op.pvValue);
	}
};

typedef std::vector<PresenceProperty> PresenceProperties;

#endif

//-----------------------------------------------------------------------------

#include "Util\TaskManager.h" // BaseTask

class WriteContextTask : public OverlappedTask
{
public:

	WriteContextTask( DWORD user, const PresenceContext& context );

private:

	DWORD m_userIndex;
	PresenceContext m_context;
};

#ifdef RICH_PROPERTIES
struct WritePropertyTask : OverlappedTask
{
	DWORD m_userIndex;
	PresenceProperty m_property;

	WritePropertyTask()
	{
		// Todo: use overlapped pointer?
		DWORD result = XUserSetPropertyEx( m_userIndex, m_property.dwPropertyId, m_property.cbValue, m_property.pvValue, NULL );
		ASSERT( result == ERROR_SUCCESS );
	}
};
#endif

//-----------------------------------------------------------------------------
// RichPresence - fully describes a presence string
//-----------------------------------------------------------------------------

class RichPresence
{
public:

	// c'tor takes a value from the spa.h under "Values for X_CONTEXT_PRESENCE"
	RichPresence();

	// initialize once
	void SetUserIndex(DWORD index)
	{
		m_userIndex.Set(index);
	}

	void Clear();

	void SetMainContext( DWORD context );

	void AddSubContext( const PresenceContext &context )
	{
		SetContext( context );
	}

	// TODO: Support Properties in RichPresence
	//void AddSubProperty( const PresenceProperty &prop )
	//{
	//	m_properties.push_back( prop );
	//}

	// called by PresenceManager to update strings periodically
	void Update();

private:

	//these functions get the neccessary information to fill out the presence
	//in their respective Rich Presence strings.
	void SetLocalContext( bool bLobby );
	void SetSysLinkContext( bool bLobby );
	void SetPrivateContext( bool bLobby, NetSession *session );
	void SetMatchMadeContext( bool bLobby, NetSession *session );
	void SetAdventureContext();
	void SetInactiveContext();

	void SetContext( const PresenceContext& context )
	{
		bool found = false;
		for( unsigned i=0; i<m_contexts.size(); ++i )
		{
			PresenceContext& it = m_contexts[i];
			if( it.dwContextId == context.dwContextId )
			{
				if (it.dwContextValue != context.dwContextValue)
				{
					it.dwContextValue = context.dwContextValue;
					found = true;
					break;
				}
				return; // already set
			}
		}
		if (!found)
		{
			// new context item
			m_contexts.push_back( context );
		}
		BaseTask* task = new WriteContextTask( m_userIndex, context );
		TaskManager.AddTask( task );
	}

#ifdef RICH_PROPERTIES
	void SetProperty( const PresenceProperty& property )
	{
		ASSERT( false ); // not using properties?
	}
#endif

private:

	UserIndex m_userIndex;

	PresenceContexts m_contexts;

#ifdef RICH_PROPERTIES
	PresenceProperties m_properties;
#endif
};
