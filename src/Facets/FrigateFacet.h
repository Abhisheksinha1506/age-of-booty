#pragma once
#include "BaseFacet.h"

//-----------------------------------------------------------------------------
// FrigateFacet marks frigate ship (merchant marines)
//-----------------------------------------------------------------------------

class FrigateFacet : public BaseFacet
{
	DEFINE_CLASS_ID( FrigateFacet );

public: // Public member functions ============================================

	FrigateFacet()
	{
		Reset();
	}
	virtual ~FrigateFacet()
	{
	}

    void Reset()
    {
        m_cargo = 1;
    }

	//TeamId GetTeam();

	void Update();

	// Todo: protect with friend function?
	void SpawnLoot();

private: // Private member variables ==========================================

    int m_cargo;		// units of cargo ship is carrying
};
