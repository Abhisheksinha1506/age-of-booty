#pragma once

#include "BaseFacet.h"

//-----------------------------------------------------------------------------
// Object with this facet act like teleporter
//-----------------------------------------------------------------------------

class WhirlpoolFacet : public BaseFacet
{
	DEFINE_CLASS_ID( WhirlpoolFacet );

public: // Public member functions --------------------------------------------

	WhirlpoolFacet();
	virtual ~WhirlpoolFacet();

	void ClearEffects();

	void Reset();
	void Update();

	bool IsTeleporting();

	// called if a whirlpool is placed on top of an existing whirlpool
	void ResetTimer();

	// return how long it has been spinning in seconds
	float GetTime()
	{
		return m_lifeTime;
	}

	// made static since called after object sinks and whirlpool instance could be gone?
	static Point GetTeleportDestination(BaseEntity* entity);

	void SetOwner( PlayerId player );

private: // Private member functions ------------------------------------------

	void UpdateTeleport();

	static bool PickDestination(Point src, Point& result);

private: // Private member variables ------------------------------------------

	float m_lifeTime;
	EffectPointer m_effect;
	PlayerId m_owner;
};
