#include "stdafx.h"
#include "Respawn.h"
#include "World\HexScanner.h"
#include "Facets\BuildingFacet.h"
#include "Facets\MovementFacet.h"

// assume position is a water hex
// check for dynamic entities that block ships
bool IsSpawnBlocked(Point pos, BaseEntity* ignore)
{
	EntityVector list;
	EntityManager.FindEntities(pos, list);
	if (list.size() > 0)
	{
		for (unsigned i=0; i<list.size(); ++i)
		{
			BaseEntity* entity = list[i];
			if (entity->GetTile()->IsBlocker())
			{
				if (entity != ignore)
				{
					return true;
				}
			}
		}
	}
	return false;
}

// search from origin point for nearest empty water hex
// that has a water path back to origin
// that a player can spawn into
bool FindClosestSpawn(const Point& origin, Point& result)
{
	HexScanner scan;
	scan.FindEdges(origin);
	while (scan.NumEdges() > 0)
	{
		for (unsigned i=0; i<scan.m_edgeList.size(); ++i)
		{
			Point pos = scan.m_edgeList[i].ToPoint();
			if (!IsSpawnBlocked(pos, NULL))
			{
				result = pos;
				return true;
			}
		}
		scan.FindNext();
	}
	return false;
}

//-----------------------------------------------------------------------------

#include "PlayerManager.h"

void FindEnemyPlayersInRange(EntityVector& result, Point pt, TeamId team, int range)
{
	result.clear();

    PlayerList players;
	PlayerManager.GetPlayerList( players );
    FOREACH(PlayerList, players, it)
    {
        Player* pOther = *it;
		CombatFacet* combat = pOther->GetCombatFacet();
		if (combat != NULL)
		{
			if (combat->GetTeam() != team)
			{
				if (combat->GetHealth() > 0)
				{
					int dist = Hex::Distance(pOther->GetHexPosition(), pt);
					if (dist <= range)
					{
						result.push_back( pOther->GetShip() );
					}
				}
			}
        }
    }
}

bool AnyEnemyPlayersInRange(Point pt, TeamId team, int range)
{
	EntityVector elist;
	FindEnemyPlayersInRange(elist, pt, team, range);
	return elist.size() > 0;
}

bool AnyHostilesInRange(Point pt, TeamId team, int range)
{
	if (AnyEnemyPlayersInRange(pt,team,range))
	{
		return true;
	}
	// Check for hostile villages, towns, bases, frigates
	EntityVector entities;
	EntityManager.FindEntitiesInRange(entities, pt, range, NULL);
	for (unsigned i=0; i<entities.size(); ++i)
	{
		BaseEntity* entity = entities[i];
		CombatFacet* combat = entity->GetFacet<CombatFacet>();
		if (combat != NULL) // ignore crates
		{
			if (combat->GetTeam() != team)
			{
				return true;
			}
		}
	}
	return false;
}

// return (true) if an enemy ship is near town
bool InDanger( BuildingFacet* bldg, int range=3 )
{
	BaseEntity* parent = bldg->GetParent();
	if (AnyEnemyPlayersInRange( parent->GetHexPosition(), parent->GetTeam(), range))
	{
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------

BuildingFacet* PickSafeTown(TeamId team)
{
	BuildingList list = EntityManager.FindTeamBuildings( team );
	if (list.size() > 0)
	{
		// remove towns that are under attack
		for (BuildingList::iterator it=list.begin(); it!=list.end(); )
		{
			BuildingFacet* bldg = *it;
			if (InDanger( bldg ))
			{
				it = list.erase(it);
			}
			else
			{
				++it;
			}
		}
		// pick a random town if there are any
		int count = list.size();
		if (count > 0)
		{
			int index = Global.Random.Next( count );
			BuildingFacet* result = list[ index ];
			return result;
		}
	}
	return NULL; // no towns owned
}

//-----------------------------------------------------------------------------

bool FindRandomSpawn(Point& result, TeamId team)
{
	// pick a random spot in open water
	for (int tries=0; tries<10; ++tries)
	{
		Point pos;
		if (World.PickRandomWater(pos))
		{
			if (World.IsVacant(pos))
			{
				// try to avoid hostiles, relax if map is clogged
				bool desperate = (tries >= 7);
				if (desperate || !AnyHostilesInRange(pos, team, 3))
				{
					result = pos;
					return true;
				}
			}
		}
	}
	result = Point::Zero;
	return false;
}

//-----------------------------------------------------------------------------

// Find the port notch of the pirate base.
Point GetWaterPort(BuildingFacet* lair)
{
	if (lair != NULL)
	{
		Point start = lair->GetParent()->GetHexPosition();
		// Todo: is this specific pre-test useful?
		Point prefer = Hex::Add(start, Hex::DirectionEnum::South);
		if (World.IsSailable(prefer))
        {
			return prefer;
        }
        else // handle rotated lairs
        {
			ForEachHexDirection(dir)
			{
				Point test = Hex::Add(start,dir);
				if (World.IsSailable(test))
				{
					return test;
				}
			}
        }
		return start;
	}
	return Point::Zero;
}

//-----------------------------------------------------------------------------

bool GetSpawnOrigin(Point& result, TeamId team)
{
	BuildingFacet* lair = EntityManager.FindBase( team );
	if (lair == NULL)
	{
		// map has no bases, try and pick a town you control
		lair = PickSafeTown(team);
	}
    if (lair != NULL)
    {
		// Find the port notch of the pirate base.
		result = GetWaterPort(lair);
		return true;
	}
	else // no towns or bases
	{
		if (FindRandomSpawn(result, team))
		{
			return true;
		}
	}
	// No good location found.
	result = Point::Zero;
	return false;
}

//-----------------------------------------------------------------------------

#include "Util\PointEvaluator.h"

Point GetPlayerSpawnPosition(TeamId team, BaseEntity* ignore)
{
	Point homePoint = Point::Zero;
	BuildingFacet* lair = EntityManager.FindBase(team);
	if (lair != NULL)
	{
		homePoint = GetWaterPort(lair);
	}

	int homePool = World.PickPool(team);
	if (homePool == -1)
	{
		// if no base, favor pools with neutral towns
		homePool = World.PickPool(TeamId::Neutral);
	}

	PointEvaluator eval;

	int mapWidth = World.Map.GetWidth();
	int mapHeight = World.Map.GetHeight();

	#define ADD_PRELIM_WEIGHT(__pos, value) preliminary_weights[__pos.X + (__pos.Y * mapWidth)] += value;
	int preliminary_weights[Map::MAX_COORDINATE * Map::MAX_COORDINATE];
	ZeroMemory( preliminary_weights, mapWidth * mapHeight * sizeof(int) );
	
	if( lair != NULL )
	{
		int weights[4] = { 20, 15, 10, 5 };		// Bonus to give hexes near your base
		for( int x = homePoint.X - 3; x <= homePoint.X + 3; x++ )
		{
			for( int y = homePoint.Y - 3; y <= homePoint.Y + 3; y++ )
			{
				// Check bounds
				if( ((unsigned)x < (unsigned)mapWidth) && ((unsigned)y < (unsigned)mapHeight) )
				{
					Point pos(x,y);
					int dist = Hex::Distance(homePoint, pos);
					if( dist < countof(weights) )
					{
						ADD_PRELIM_WEIGHT( pos, weights[dist] );
					}
				}
			}
		}
	}

	EntityMap &all_entities = EntityManager.GetEntities();
	FOREACH( EntityMap, all_entities, it )
	{
		BaseEntity *entity = it->second;

		// Look for friendly players
		if( (entity->GetTile()->GetType() == Tile::PLAYER) && (entity->GetTeam() == team) )
		{
			// Try not to spawn on players if they're moving or not
			MovementFacet *mover = entity->GetFacet<MovementFacet>();
			if( (mover != NULL) && mover->IsMoving() )
			{
				Point pos = mover->GetStart();
				ADD_PRELIM_WEIGHT(pos, -25);
				pos = mover->GetEnd();
				ADD_PRELIM_WEIGHT(pos, -25);
			}
			else
			{
				Point pos = entity->GetHexPosition();
				ADD_PRELIM_WEIGHT(pos, -25);
			}
		}
		else if( entity->GetTeam() != team )	// Try to avoid enemies
		{
			// Weights for on the hex [0], one away [1] and two away [2]
			int weights[3] = {0,0,0};
			Tile::TileType type = entity->GetTile()->GetType();
			switch (type)
			{
			case Tile::PLAYER:
				weights[0] = -50;	// Try not to spawn on players!
				weights[1] = -5;
				weights[2] = -3;
				break;
			case Tile::BASE:
				weights[1] = -20;
				weights[2] = -10;
				break;
			case Tile::TOWN:
				weights[1] = -3;
				weights[2] = -2;
				break;
			case Tile::FRIGATE:
				weights[0] = -25;	// Try never to spawn on frigates!
				weights[1] = -1;
				break;
			case Tile::VILLAGE:
				weights[1] = -1;
				break;
			case Tile::BOMB:
				weights[0] = -5;
				weights[1] = -3;
				break;
			case Tile::WHIRLPOOL:
				weights[0] = -5;
				break;
			}

			Point entity_pos = entity->GetHexPosition();
			MovementFacet *mover = entity->GetFacet<MovementFacet>();
			if( (mover != NULL) && mover->IsMoving() )
			{
				// If this entity is moving, try to avoid spawing on start
				// location, but pay more attention to where he's moving to
				ADD_PRELIM_WEIGHT( mover->GetStart(), weights[0] );
				entity_pos = mover->GetEnd();
			}

			for( int x = entity_pos.X - 2; x <= entity_pos.X + 2; x++ )
			{
				for( int y = entity_pos.Y - 2; y <= entity_pos.Y + 2; y++ )
				{
					// Check bounds
					if( ((unsigned)x < (unsigned)mapWidth) && ((unsigned)y < (unsigned)mapHeight) )
					{
						Point pos(x,y);
						int dist = Hex::Distance(entity_pos, pos);
						if( dist < countof(weights) )
						{
							ADD_PRELIM_WEIGHT( pos, weights[dist] );
						}
					}
				}
			}
		}
	}
	#undef ADD_PRELIM_WEIGHT

	int max_weight = INT_MIN;
	for (int x=0; x<mapWidth; ++x)
	{
		for (int y=0; y<mapHeight; ++y)
		{
			Point pos(x,y);
			int pool = World.GetPoolIndex( pos );
			if (pool != WorldClass::InvalidPool)
			{
				if (World.IsSailable(pos))
				{
					int weight = (pool == homePool) ? 0 : -20; // not contiguous to home?
					int modifier = preliminary_weights[x + (y * mapWidth)];
					weight += modifier;

					if( weight >= max_weight )
					{
						eval.Add(pos, weight);
						max_weight = weight;
					}
				}
			}
		}
	}

	Point result;
	if (eval.PickMax(result))
	{
		return result;
	}

	return Point::Zero;
}

//-----------------------------------------------------------------------------

Point GetSpawnPosition(TeamId team, BaseEntity* ignore)
{
	if (Game.GetStatus() != GameClass::Starting)
	{
		WARNING("Player spawning after game started?\n");
	}

	Point result = GetPlayerSpawnPosition(team,ignore);
	return result;

	Point origin;
	if (GetSpawnOrigin(origin, team))
    {
		if (IsSpawnBlocked(origin, ignore))
		{
			Point pos;
			if (FindClosestSpawn(origin, pos))
			{
				return pos;
			}
			else
			{
				WARNING("Player failed to find an empty spawn point.\n");
				// fall back to using origin point
			}
		}
	}
	else
	{
		ERROR("No location found for respawn.\n");
		origin = Point::Zero;
	}
	return origin;
}

//-----------------------------------------------------------------------------

bool GetRespawnPosition(Point& result, TeamId team, BaseEntity* ignore)
{
	DWORD t0 = GetTickCount();
	result = GetPlayerSpawnPosition(team,ignore);
	DWORD t1 = GetTickCount();
	DWORD dt = t1-t0;
	return true;

	Point origin;
	if (GetSpawnOrigin(origin, team))
    {
		if (IsSpawnBlocked(origin, ignore))
		{
			Point pos;
			if (FindClosestSpawn(origin, pos))
			{
				result = pos;
				return true;
			}
			else
			{
#if 0
				// When respawning after death...
				// wait for mouth of pirate base to clear.
				return false;
#else
				// Last resort is stacking people at the mouth!
				result = origin;
				return true;
#endif
			}
		}
		result = origin;
		return true;
    }
	else
	{
		ERROR("No location found for respawn.\n");
	}
    return false;
}
