#pragma once
#include "BaseFacet.h"
#include "Player\Cargo.h"

//-----------------------------------------------------------------------------
// CargoFacet contains info for a wooden crate
//-----------------------------------------------------------------------------

class CargoFacet : public BaseFacet
{
	DEFINE_CLASS_ID( CargoFacet );

public: // Public member functions ============================================

	CargoFacet();
	virtual ~CargoFacet();

	Cargo& GetCargo()
	{
		return m_cargo;
	}

	void Add(ResourceType res, unsigned count)
	{
		m_cargo.Add(res,count);
	}

private: // Private member variables ==========================================

	Cargo m_cargo;
};
