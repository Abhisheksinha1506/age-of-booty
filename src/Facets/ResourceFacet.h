#pragma once
#include "BaseFacet.h"

class BuildingFacet;
class UpdateWorkersPacket;

//-----------------------------------------------------------------------------
// ResourceFacet marks resource tiles around towns
//-----------------------------------------------------------------------------

class ResourceFacet : public BaseFacet
{
	DEFINE_CLASS_ID( ResourceFacet );

public: // Public member functions ============================================

	//ResourceFacet();
	ResourceFacet(BuildingFacet* owner, ResourceType res);
	virtual ~ResourceFacet();

	void PlayProductionAnimation();

	// Building that owns this resource tile
	BuildingFacet* GetBuilding() { return m_owner; }

	ResourceType GetResourceType() { return m_resource; }

	unsigned GetNumWorkers() const
	{
		return m_numWorkers;
	}

#if 0
	void SetNumWorkers(unsigned w);

    void AddWorker()
    {
        SetNumWorkers(m_numWorkers + 1);
    }

	void ClearWorkers()
	{
		SetNumWorkers(0);
	}
#else
	void InitializeWorkers()
	{
		m_numWorkers = 0;
	}
#endif

	TeamId GetTeam();

	virtual void Update();

	void HandlePacket(const UpdateWorkersPacket& packet, bool worker);

	void RequestTimer();
	void CancelTimer();

private:

	friend class Map;
	friend class BuildingFacet;

	void __fastcall AnimationCallback();

	void SetBuilding( BuildingFacet* bldg )
	{
		m_owner = bldg;
	}

private: // Private member variables ==========================================

	BuildingFacet* m_owner;
	ResourceType m_resource;
	unsigned m_numWorkers;
	float m_buildTime;
	TeamId m_lastOwner;

	float m_returnToIdleTime;	// Seconds before hex should start playing "Idle" animation

	bool m_requested; // avoid warning message from duplicate cancels
};
