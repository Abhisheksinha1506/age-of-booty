#include "stdafx.h"
#include "IdManager.h"

// Singleton
IdManagerClass IdManager;

const EntityId::InvalidId EntityId::Invalid;
const PlayerId::InvalidId PlayerId::Invalid;
const TeamId::NeutralId TeamId::Neutral;
const TeamId::InvalidId TeamId::Invalid;


IdManagerClass::IdManagerClass()
{
	assert( this == &IdManager ); // Enforce single instance!

	Reset();
}


IdManagerClass::~IdManagerClass()
{
}


void IdManagerClass::Reset()
{
	m_nextId = 1;
}


EntityId IdManagerClass::AllocId()
{
	ASSERT( Network.IsServer() );
	return EntityId::FromInt(m_nextId++);
}
