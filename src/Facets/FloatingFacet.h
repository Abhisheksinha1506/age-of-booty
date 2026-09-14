#pragma once

#include "BaseFacet.h"
#include "Config.h"

//-----------------------------------------------------------------------------
// Todo: add a separate Sink.h module?
//-----------------------------------------------------------------------------

struct SinkType
{
	enum Enum
	{
		None,
		Normal,
		Whirl,
		UnSink,
	};
};

struct SinkState
{
	SinkType::Enum m_sinkType;
	bool m_sunk;		// (true) after EndSink has been sent (waiting for player to respawn?)
	bool m_dropLoot;	// (true) if DropLoot is desired and not yet sent
	float m_sinkTime1;	// Global.GetTime() from when sinking began
	float m_sinkTime2;

	void Reset()
	{
		m_sinkType = SinkType::None;
		m_sunk = false;
		m_dropLoot = false;
		m_sinkTime1 = 0.0f;
		m_sinkTime2 = 0.0f;
	}
};

struct SinkController
{
	virtual float GetSinkDepth(const SinkState& state) = 0;
	virtual Matrix GetMatrix(const SinkState& state) = 0;
	virtual float GetPassableProgress(const SinkState& state) = 0;
};

//-----------------------------------------------------------------------------
// FloatingFacet adds rocking motion to an object like it's floating in water
// Also handles sinking and coming up from being submerged
//-----------------------------------------------------------------------------

class FloatingFacet : public BaseFacet
{
	DEFINE_CLASS_ID( FloatingFacet );

public: // Public member functions --------------------------------------------

	FloatingFacet();
	virtual ~FloatingFacet();

	void Reset();
	void Update();

	void Sink(SinkType::Enum style);		// Ships getting sunk
	void Unsink();
	bool IsSinking();
    bool IsSunk();
	float GetSinkingDepth();	// How far under water the sinking entity is

	void Submerge();	// Crates start submerged and pop up to the surface
	bool IsSubmerged();

	bool IsPassable();	// returns true if entity has sunk far enough for someone to sail onto them
	float GetPassableProgress();	// returns 0 if not passable, 1 if passable and something between if sinking

private: // Private member functions ------------------------------------------
	void UpdateSinking();
	void UpdateSubmerging();
	void UpdateBobbing();

	float Displacement();	// used for Bobbing

private: // Private member variables ------------------------------------------

	Matrix m_transform; // result of update

	// vary so all floaters are not synchronized
	float m_initAngleX;
	float m_initAngleY;

	// Sinking values
	SinkState m_sinkState;
	SinkController* m_sinker;

	// Submerge variables
	float m_submergeDepth;
	float m_submergeVelocity;

	// Flags
	bool m_submerged;
};


//-----------------------------------------------------------------------------
// Inline implementations
//-----------------------------------------------------------------------------

inline bool FloatingFacet::IsSinking()
{
	return m_sinker != NULL;
}

inline bool FloatingFacet::IsSunk()
{
	return m_sinkState.m_sunk;
}

inline bool FloatingFacet::IsSubmerged()
{
	return m_submerged;
}
