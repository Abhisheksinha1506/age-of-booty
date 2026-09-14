#pragma once

#include "BaseFacet.h"
#include "ParticleSystem\ParticleManager.h" // EffectPointer

//-----------------------------------------------------------------------------
// Bomb is create by Magic Card
//-----------------------------------------------------------------------------

class BombFacet : public BaseFacet
{
	DEFINE_CLASS_ID( BombFacet );

public: // Public member functions --------------------------------------------

	BombFacet();
	virtual ~BombFacet();

	void Reset();
	void Update();
	void ClearEffects();

	// Todo: called if a bomb card is placed on top of an existing one?
	void ResetTimer();

	// if hurt by another bomb, this one is trigger to explode soon
	void Detonate();

	void SetOwner( PlayerId player );

private: // Private member functions ------------------------------------------

private: // Private member variables ------------------------------------------

	float m_lifeTime;
	EffectPointer m_effect;		// fuse sparks
	PlayerId m_owner;			// who placed the bomb?
};
