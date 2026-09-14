#include "stdafx.h"
#include "PathFindFacet.h"
#include "MovementFacet.h"
#include "RenderableFacet.h"
#include "World\Map.h"
#include "World\Hex.h"
#include "Network\Packets.h"
#include "World\World.h"

Point InvalidDestination = Point::Invalid;

//-----------------------------------------------------------------------------

PathFindFacet::PathFindFacet()
	:BaseFacet()
{
	m_authoritativeDestination = InvalidDestination;
	m_locallySetDestination = InvalidDestination;
	m_nextMovement = Hex::DirectionEnum::Invalid;
	m_predictedMovement = Hex::DirectionEnum::Invalid;
}

PathFindFacet::~PathFindFacet()
{
}

//-----------------------------------------------------------------------------

void PathFindFacet::Reset()
{
	// flush waypoint
	ClearDestination();
}

//-----------------------------------------------------------------------------

bool PathFindFacet::IsDestinationValid()
{
	return m_authoritativeDestination != InvalidDestination;
}

void PathFindFacet::ClearDestination()
{
	SetDestination( InvalidDestination );
}

//-----------------------------------------------------------------------------

Point PathFindFacet::GetDestination()
{
	return m_authoritativeDestination;
}

// Note: this cannot directly set the actual path (rely on server)
bool PathFindFacet::SetDestination( Point destination )
{
	// If the newly requested destination hasn't changed, early out.
	if( destination == m_locallySetDestination )
	{
		return true;
	}

	BaseEntity* entity = GetParent();
	Point start = entity->GetHexPosition();

	// If the new destination is exactly where we're sitting, early out.
	if( start == destination && m_locallySetDestination == InvalidDestination )
	{
		return true;
	}

	bool change = false;

	if (destination == InvalidDestination)
	{
		change = true;
	}
	else
	{
		// OPTIMIZATION - avoid path find
		if (Hex::IsAdjacent(start,destination))
		{
			// If destination is an adjacent land hex, early out
			if (World.IsSailable( destination ) == false)
			{
				// NOTE: AI gets in here a bunch
				return true;
			}
		}

DWORD t0 = GetTickCount();

		// TODO: Build a cache of the Map for fast lookup to see what points can be pathed to.
		Map::Path tryPath;
		World.GetPath( start, destination, entity->GetTeam(), tryPath );

DWORD t1 = GetTickCount();

#ifndef RETAIL_BUILD
DWORD dt = t1-t0;
if (dt > 0)
{
	if (dt > 1)
	{
		int x0 = start.X;
		int y0 = start.Y;
		int x1 = destination.X;
		int y1 = destination.Y;
//		Debug::Print("GetPath = %d ms  (%d,%d) -> (%d,%d)\n", dt, x0,y0, x1,y1);
	}
	else
	{
//		Debug::Print("GetPath = %d ms\n", dt);
	}
}
#endif
		if (!tryPath.empty())
		{
			change = true;
		}
	}
	if (change)
	{
		m_locallySetDestination = destination;
		Router.SetWaypoint( entity, destination );
		return true;
	}
	return (false);
}

//-----------------------------------------------------------------------------

void PathFindFacet::HandlePacket(const SetWaypointPacket& packet)
{
	m_authoritativeDestination = packet.m_waypoint;
	m_locallySetDestination = packet.m_waypoint;

	if( m_authoritativeDestination == InvalidDestination )
	{
		m_nextMovement = Hex::DirectionEnum::Invalid;
		m_predictedMovement = Hex::DirectionEnum::Invalid;
	}

//#ifdef _DEBUG
//	Map::Path tryPath;
//	Point start = GetParent()->GetHexPosition();
//	Point destination = packet.m_waypoint;
//	World.Map.GetPath( start, destination, GetParent()->GetTeam(), tryPath );
//	if (tryPath.empty())
//	{
//		ERROR("Why was bad path sent thru network?\n");
//	}
//#endif
}

//-----------------------------------------------------------------------------

void PathFindFacet::HandlePacket(const SetMovementPacket& packet)
{
	m_nextMovement = packet.m_move1;
	m_predictedMovement = packet.m_move2;

	MovementFacet* mover = GetFacet<MovementFacet>( GetParent() );
	if( mover != NULL )
	{
		// TODO: Smoothly interpolate between current world position and server set position?
		mover->JumpTo( packet.m_position );
	}
}

//-----------------------------------------------------------------------------

void PathFindFacet::HandlePacket(const ShipData& packet)
{
	// If this entity is sinking, ignore updates.  This fixes a bug where
	// sinking ships would pop back to the hex they were moving from.
	FloatingFacet* floater = GetFacet<FloatingFacet>( GetParent() );
	MovementFacet* mover = GetFacet<MovementFacet>( GetParent() );
	if ((mover != NULL) && ((floater == NULL) || (floater->IsSinking() == false)))
	{
		mover->HandlePacket( packet );

		// The first direction is consumed immediately by movement.
		m_nextMovement = packet.m_direction2;
		m_predictedMovement = Hex::DirectionEnum::Invalid;
	}
}

//-----------------------------------------------------------------------------

/// <summary>
/// Per-frame update for ship movement when ship is alive.  Deals with
/// following paths, turning ship and smoothly moving from one hex to
/// another.
/// </summary>
void PathFindFacet::LiveShipMovementUpdate(float time)
{
#if 0
	assert(Health > 0);

    // pcarter - TODO: Add ability to generically attach effects to entities
    // update attached particle effects
    if (m_trailWake != null && m_flameParticles != null)
    {
        m_trailWake.Position = WorldPosition;
        m_flameParticles.Position = m_trailWake.Position;
        int quantity = (int)Math.Max(10 - (Health * 2), 0);
        if (quantity > 0)
        {
            m_flameParticles.DischargeQuantity = quantity;
            m_flameParticles.EmitterLifespan = -1.0f;    // wake up emitter if hurt
        }
        else
        {
            m_flameParticles.EmitterLifespan = 0.0f;    // put to sleep if ship is healthy
        }
    }

    // If Ship was sinking, but now we're alive, pull it out
    WaterFacet water = GetFacet<WaterFacet>();
    if ((water != null) && (water.IsSinking() == true))
    {
        water.Unsink();
    }
#endif

    UpdateDirection();

	Map& map = World.Map;
	Point current_pos = GetParent()->GetHexPosition();
	float dt = Global.GetDT();

    MovementFacet* mover = GetFacet<MovementFacet>( GetParent() );

	// Server is in charge of path finding for all clients
	if( Network.IsServer() )
	{
		if (mover->IsNotMoving() && IsDestinationValid())
		{
			// Reached the next hex in our path.  Repathfind to avoid new obstacles
			Point ptDestination = m_authoritativeDestination;

			#define REF // return parameter
			Map::Path path;
			World.GetPath(current_pos, ptDestination, GetParent()->GetTeam(), REF path);


			// Find the next two points to sail to
			Point pos[3];
			pos[0] = current_pos;

			// Point iterator at first hex ship will move in to
			Map::Path::const_iterator it = path.begin();
			while( it != path.end() && *it == pos[0] )
			{
				it++;
			}
			for( int i = 1; i < 3; i++ )
			{
				if( it != path.end() )
				{
					pos[i] = *it;
					it++;
				}
				else
				{
					pos[i] = InvalidDestination;
				}
			}

			// Figure out directions needed to travel to get to path points
			Hex::Direction move[2];
			for( int i = 0; i < 2; i++ )
			{
				move[i] = Hex::DirectionEnum::Invalid;
				Point target = pos[i+1];
				if( World.IsSailable( target ) )
				{
					Point current = pos[i];
					ForEachHexDirection( dir )
					{
						if( target == Hex::Add( current, dir ) )
						{
							move[i] = dir;
							break;
						}
					}
				}
			}

			if( (move[0] == Hex::DirectionEnum::Invalid) ||
				(pos[1] == m_authoritativeDestination && !World.IsSailable(pos[1])) )
			{
				// If we've already reached our destination, clear the waypoint or
				// If we're one hex away from a non-sailable waypoint, we're done too
				ClearDestination();
				Router.SetMovement( GetParent(), pos[0], Hex::DirectionEnum::Invalid, Hex::DirectionEnum::Invalid );
			}
			else
			{
				if( World.IsOccupied(pos[1], GetParent()) )
				{
					move[0] = Hex::DirectionEnum::Invalid;
					move[1] = Hex::DirectionEnum::Invalid;
				}

				if( pos[0] != current_pos || m_nextMovement != move[0] || m_predictedMovement != move[1] )
				{
					Router.SetMovement( GetParent(), pos[0], move[0], move[1] );
				}
			}
		}
	}

	if( mover->IsNotMoving() && m_nextMovement != Hex::DirectionEnum::Invalid )
	{
		Point dst = Hex::Add( current_pos, m_nextMovement );
		mover->MoveTo( dst );
		if (!Network.IsServer()) // server constantly updates next move
		{
			m_nextMovement = m_predictedMovement;
			m_predictedMovement = Hex::DirectionEnum::Invalid;
		}
	}


	RenderableFacet *renderable = GetParent()->GetFacet<RenderableFacet>();
	if( renderable != NULL )
	{
		renderable->SetAnimation( mover->IsMoving() ? "Sailing" : "Idle" );
	}
}

//-----------------------------------------------------------------------------

void PathFindFacet::Update()
{
	float time = Global.GetTime();
	LiveShipMovementUpdate( time );
}

void PathFindFacet::UpdateDirection()
{
	// Todo?
}

#include "CombatFacet.h"

