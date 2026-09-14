#pragma once

#include "BaseFacet.h"
#include "World\Hex.h"


//=============================================================================
// PathFindFacet acts as a cruise control for the entity it's attached to.
// It deals with finding a path to the desired destination and trying to move
// the entity along that path over time.
//
// TODO: Implement non-hex based pathing?
// TODO: Interaction with physics?
// TODO: Parameterization of PathFindFacet?  Movement speed, types of terrain
//       to ignore / prefer, different speeds in different terrains, object
//       avoidance.
//=============================================================================
class PathFindFacet : public BaseFacet
{
    DEFINE_CLASS_ID( PathFindFacet );

public: // Public member functions ============================================

    PathFindFacet();
    ~PathFindFacet();

	void Reset();

    /// <summary>
    /// returns (true) if there is a valid destination
    /// </summary>
    bool IsDestinationValid();

	void ClearDestination();

    Point GetDestination();

    // Sends a network message to set the destination path..
    // Returns false if no path to that destination could be found
    bool SetDestination( Point destination );

    // Sets the destination of where this path leads to.
	void HandlePacket(const class SetWaypointPacket& packet);
	void HandlePacket(const class SetMovementPacket& packet);
	void HandlePacket(const class ShipData& packet);

    void Update();

	void GetMoveDirections(Hex::Direction& next, Hex::Direction& predict)
	{
		next = m_nextMovement;
		predict = m_predictedMovement;
	}

private:

    void UpdateDirection();
    void LiveShipMovementUpdate(float time);

private: // Private member variables ==========================================

    //Map::Path m_path;

	Hex::Direction m_nextMovement;
	Hex::Direction m_predictedMovement;

	Point m_authoritativeDestination;
	Point m_locallySetDestination;
};


//=============================================================================
// Inline implementation
//=============================================================================
