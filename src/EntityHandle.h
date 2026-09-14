#pragma once
#include "BaseEntity.h"

// safer than holding a pointer to a BaseEntity or facet
class EntityHandle
{
public:

	EntityHandle()
	{
		m_entityId = EntityId::Invalid;
	}
	EntityHandle(EntityId id)
	{
		m_entityId = id;
	}
	EntityHandle(BaseEntity* entity)
	{
		m_entityId = (entity != NULL) ? entity->GetId() : EntityId::Invalid;
	}

	// returns (true) if the Id is valid
	// this doesn't mean that GetEntity() will return a valid pointer
	// the object may have been destroyed and the Id has expired
	bool IsValid() const
	{
		return m_entityId != EntityId::Invalid;
	}

	// allow handle to be used in std::map<> lists
	friend bool operator < (const EntityHandle& a, const EntityHandle& b)
	{
		return a.GetId() < b.GetId();
	}
	friend bool operator == (const EntityHandle& a, const EntityHandle& b)
	{
		return a.GetId() == b.GetId();
	}

	EntityId GetId() const
	{
		return m_entityId;
	}
	void SetId(EntityId id)
	{
		m_entityId = id;
	}

	BaseEntity* GetEntity() const
	{
		return EntityManager.FindEntityById( m_entityId );
	}
	void SetEntity(BaseEntity* entity)
	{
		m_entityId = (entity != NULL) ? entity->GetId() : EntityId::Invalid;
	}

	template <typename Type> Type* GetFacet() const
	{
		BaseEntity* entity = GetEntity();
		if (entity != NULL)
		{
			return entity->GetFacet<Type>();
		}
		return NULL;
	}

	void Clear()
	{
		m_entityId = EntityId::Invalid;
	}

private:

	EntityId	m_entityId;
};
