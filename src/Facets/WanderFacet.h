#pragma once

#include "Player\PlayerManager.h"
#include "World\World.h"
#include "World\MapMarker.h"

//-----------------------------------------------------------------------------
// WanderFacet - movement controller used by  merchant ships (aka frigates)
//-----------------------------------------------------------------------------

class WanderFacet : public BaseFacet
{
	DEFINE_CLASS_ID( WanderFacet );

public:

	WanderFacet()
	{
		m_time = 0;
		m_delay = 1;
	}

	~WanderFacet()
	{
	}

	void Update()
	{
		if (!Network.IsServer())
		{
			return;
		}

		Point pos = GetCurrentLocation();
		Point dst = GetDestination();

		if (IsSailing())
		{
			m_time = 0;

			if (IsAfraid()) // stop moving when a player is nearby
			{
				ClearPath();
				m_delay = 2;
			}
		}
		else
		{
			m_time += Global.GetDT();
			if (m_time > m_delay)
			{
				if (IsAfraid()) // don't start moving if a player is nearby
				{
					m_delay = 2;
				}
				else
				{
					Wander();
					m_time = 0;
					m_delay = 3 + 4*Global.Random.NextFloat();
				}
			}
		}
	}

private:

	bool IsAfraid()
	{
		Point hexPos = GetParent()->GetHexPosition();
		PlayerList result;
		bool danger = PlayerManager.FindPlayersInRange(hexPos, 1, result);
		return danger;
	}

	void Wander()
	{
		// Avoid sailing into ports that will attack us
		MapMarker scary;
		TeamId friendly = GetParent()->GetTeam();
		BuildingList& blist = EntityManager.GetBuildings();
		for (unsigned b=0; b<blist.size(); ++b)
		{
			BuildingFacet* building = blist[b];
			BaseEntity* entity = building->GetParent();
			if (entity->GetTeam() != friendly)
			{
				switch (entity->GetTile()->GetType())
				{
				case Tile::BASE:
					scary.FillRadius( entity->GetHexPosition(), 2); // Todo: just the firing circle?
					break;
				case Tile::TOWN:
					scary.FillRadius( entity->GetHexPosition(), 1);
					break;
				}
			}
		}
		// Pick a spot a few hexes away to wander toward
		Point pos = GetCurrentLocation();
		for (int i=0; i<7; ++i)
		{
			Hex::Direction dir = Hex::RandomDirection();
			Point test = Hex::Add(pos, dir);
			if (World.IsSailable(test))
			{
				if (scary.Get(test) == false)
				{
					pos = test;
				}
			}
		}
		NavigateTo(pos);
	}

	void ClearPath()
	{
		NavigateTo( GetCurrentLocation() );
	}

	bool IsSailing()
	{
		BaseEntity* pParent = GetParent();
		if (pParent)
		{
			MovementFacet* mover = GetFacet<MovementFacet>(pParent);
			if (mover != NULL)
			{
				if (mover->IsNotMoving())
				{
					// this prevents frigates from getting stuck when they get
					// paths that intersect and cannot pass through each-other
					return false; 
				}
			}
			PathFindFacet* pNavigator = GetFacet<PathFindFacet>(pParent);
			if (pNavigator)
			{
				if (pNavigator->IsDestinationValid())
				{
					return true;
				}
			}
		}
		return false;
	}

    Point GetDestination()
	{
		BaseEntity* pParent = GetParent();
		if (pParent)
		{
			PathFindFacet* pNavigator = GetFacet<PathFindFacet>(pParent);
			if (pNavigator)
			{
				if (pNavigator->IsDestinationValid())
				{
					return pNavigator->GetDestination();
				}
				return pParent->GetHexPosition();
			}
		}
		return Point::Zero;
	}

	Point GetCurrentLocation()
	{
		Point ptResult;
		BaseEntity* pParent = GetParent();
		if (pParent)
		{
			ptResult = pParent->GetHexPosition();
		}
		return ptResult;
	}

    bool NavigateTo(Point ptDestination)
	{
		bool fResult = false;
		BaseEntity* pParent = GetParent();
		if (pParent)
		{
			PathFindFacet* pNavigator = GetFacet<PathFindFacet>(pParent);
			if (pNavigator)
			{
				fResult = pNavigator->SetDestination( ptDestination );
			}
		}
		return fResult;
	}

private:

	float m_time;
	float m_delay;

};

