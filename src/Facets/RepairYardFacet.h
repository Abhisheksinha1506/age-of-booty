#pragma once
#include "BaseFacet.h"
#include "ParticleSystem\ParticleManager.h"

class RepairItem
{
public:
	RepairItem(EntityId who)
	{
		m_time = 0;
		m_effect = NULL;
		m_entityId = who;
	}
	const EntityId& GetEntityId() const
	{
		return m_entityId;
	}
	float GetTime() const
	{
		return m_time;
	}
	void SetTime(float t)
	{
		m_time = t;
	}
	void SetEffect(ParticleEffect* fx)
	{
		if (fx != m_effect)
		{
			KillEffect();
			m_effect = fx;
		}

	}
	void KillEffect()
	{
		m_effect.DestroyAndClear();
	}
	void UpdateEffect()
	{
		if (m_effect != NULL)
		{
			BaseEntity* entity = EntityManager.FindEntity( m_entityId );
			if (entity != NULL)
			{
				Matrix xform;
				entity->GetTransform(xform);
				m_effect->SetTransform(xform);
			}
		}
	}
private:
	float m_time;
	EntityId m_entityId;
	EffectPointer m_effect;
};

//-----------------------------------------------------------------------------

class RepairYardFacet : public BaseFacet
{
	DEFINE_CLASS_ID( RepairYardFacet );

public: // Public member functions ============================================

	RepairYardFacet()
	{
	}
	virtual ~RepairYardFacet()
	{
		Clear();
	}

    void Update();

	void Handle(const RepairFxPacket& packet);

	bool IsRepairing( EntityId entityId );

private:

	// clear the repair list, killing all effects
	void Clear();

	// search for an entity in the repair list
	// kill the effect and remove from repair list
	bool RemoveEntity(EntityId entityId);

	// search for an entity in the repair list
	RepairItem* FindItem(EntityId entityId);

	typedef std::list<RepairItem> RepairList;

	// map health object to time spent repairing
	RepairList m_repairList;

};
