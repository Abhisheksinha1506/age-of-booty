#include "stdafx.h"
#include "World.h"
#include "Facets\MovementFacet.h"
#include "Facets\FloatingFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\PlayerFacet.h"
#include "Util\AStarNode.h"
#include "Player\PlayerManager.h"
#include "World\HexScanner.h"
#include "ParticleSystem\ParticleManager.h"

typedef std::map< PointKey, bool > PointMap;

// Singleton
WorldClass World;

//-----------------------------------------------------------------------------
// Static Functions
//-----------------------------------------------------------------------------

extern Tile::TileType GetTileType(BaseEntity* entity);

 bool WorldClass::IsCrate(BaseEntity* entity)
{
#if 0
	return (entity != NULL) && (entity->GetFacet<CargoFacet>() != NULL);
#else
	return (GetTileType(entity) == Tile::CRATE);
#endif
}

// TODO: Put these utility functions in a more useful place.  BaseEntity maybe?
bool IsFrigate(BaseEntity* entity)
{
#if 0
	return (entity != NULL) && (entity->GetFacet<FrigateFacet>() != NULL);
#else
	return (GetTileType(entity) == Tile::FRIGATE);
#endif
}

bool IsBuilding(BaseEntity* entity)
{
	return (entity != NULL) && (entity->GetTile()->IsBuilding());
}

#if 0 // unused
bool IsShip(BaseEntity* entity)
{
	Tile::TileType type = GetTileType(entity);
	return (type == Tile::FRIGATE || type == Tile::PLAYER);
}
#endif

bool IsPlayer(BaseEntity* entity)
{
	if (entity != NULL)
	{
		if (entity->GetTile()->GetType() == Tile::PLAYER)
		{
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// WorldClass
//-----------------------------------------------------------------------------

void WorldClass::Reset()
{
	// destroy resources and workers before buildings
	Map.Destroy();
	// destroy players before raw ships
	PlayerManager.DeleteAll();
	// destroy remaining entities before flushing id's
	EntityManager.DeleteAll();
	ParticleManager.DestroyAll();
	IdManager.Reset();
	m_blocked.Clear();
}

//-----------------------------------------------------------------------------

void WorldClass::Build()
{
	if (m_dirty)
	{
		//Debug::Print("World: rebuilding blocked list.\n");

		m_blocked.Clear();

		BuildingList& buildingList = EntityManager.GetBuildings();
		FOREACH(BuildingList, buildingList, it)
		{
			BuildingFacet* building = *it;
			BaseEntity* entity = building->GetParent();
			Point pos = entity->GetHexPosition();
			m_blocked.Set( pos, true );

			const Tile* tile = entity->GetTile();
			if (tile->IsMultihex())
			{
				ForEachHexDirection(dir)
				{
					if (tile->IsBlocked(dir, entity->GetHexAngle()))
					{
						Point pt = Hex::Add(pos,dir);
						m_blocked.Set(pt, true);
					}
				}
			}
		}

		m_dirty = false;
	}
}

//-----------------------------------------------------------------------------

bool WorldClass::IsBlocked(const Point& pos)
{
	if (m_dirty)
	{
		Build();
	}
	return m_blocked.Get(pos);
}

//-----------------------------------------------------------------------------

bool WorldClass::IsSailable( const Point& hexPos )
{
	if (Map.InBounds(hexPos))
	{
		// Check for land tiles in the way
		bool sailable = Map.IsWater( hexPos );

		// Check for buildings blocking water
		if (sailable)
		{
			if (IsBlocked( hexPos ))
			{
				sailable = false;
			}
		}
		return sailable;
	}

	return false;
}

//-----------------------------------------------------------------------------

bool WorldClass::IsOccupied( const Point& tilePos, BaseEntity *ignore )
{
	static const float ProgressBeforeUnoccupied = 0.5f;
	bool is_occupied = false;
	EntityMap& ents = EntityManager.GetEntities();
	FOREACH(EntityMap, ents, it)
	{
		BaseEntity *ent = it->second;
		if( ent != ignore )
		{
			// All blocker entities (ie. not crates) count as hex being occupied
			if( (ent->GetHexPosition() == tilePos) && ent->GetTile()->IsBlocker())
			{
				MovementFacet *movement = ent->GetFacet<MovementFacet>();
				if( (movement == NULL) || movement->IsNotMoving() )
				{
					is_occupied = true;
				}
				else
				{
					// Check if movement facet is on the way out of hex
					if( movement->GetProgress() > ProgressBeforeUnoccupied )
					{
						is_occupied = true;
					}
				}
			}

			// Check movement 
			if( is_occupied == false )
			{
				MovementFacet *movement = ent->GetFacet<MovementFacet>();
				if( (movement != NULL && movement->IsMoving()) &&
					(movement->GetEnd() == tilePos) &&
					(IsCrate(ent) == false))
				{
					is_occupied = true;
				}
			}

			if( is_occupied )
			{
				// If the entity is sinking, possibly change your mind about 
				FloatingFacet *floating = ent->GetFacet<FloatingFacet>();
				if( (floating != NULL) && floating->IsPassable() )
				{
					is_occupied = false;
				}
				else
				{
					break;
				}
			}
		}
	}
	return is_occupied;
}

//-----------------------------------------------------------------------------

bool WorldClass::IsVacant(const Point& pos)
{
    if (EntityManager.IsVacant(pos))
    {
		return true;
    }
    return false;
}

bool WorldClass::IsVacantIgnoreCrates(const Point& pos)
{
	EntityVector elist;
	EntityManager.FindEntities(pos, elist);
	for (unsigned i=0; i<elist.size(); ++i)
	{
		BaseEntity* entity = elist[i];
		Tile::TileType type = entity->GetTile()->GetType();
		if (type != Tile::CRATE)
		{
			// Anything but a crate is considered occupied.
			return false;
		}
    }
	return true;
}

//-----------------------------------------------------------------------------

// Todo: share path code with PathFindFacet?
void WorldClass::GetPath(Point start, Point goal, const TeamId &team, Map::Path& path)
{
	// Table of weights as integer values
	const WeightType BlockedWeight = -10;		//-1.0f not sailable
	const WeightType PathFindWaterWeight = 10;	// 1.0f
	const WeightType PathFindLandWeight = -10;	//-1.0f
	const WeightType ParkedShipWeight = 50;		// 5.0f avoid stationary ships up to 5 hexes
	const WeightType FavorCrateWeight = 05;		// 0.5f
	const WeightType AvoidWhirlpool = 35;		// 3.5f
	const WeightType MoveStartWeight = 03;		// 0.3f (adjustment) spot will be available soon
	const WeightType MoveTargetWeight = 03;		// 0.3f (adjustment) spot will be be blocked soon
	const WeightType FavorPlayerFollow = -01;	//-0.1f (adjustment) slightly favor following enemy players
	const WeightType AvoidEnemyFollow = 01;		// 0.1f (adjustment)
	const WeightType DistanceWeight = 10;		// 1.0f (multiplier)

	path.clear();

	// Early out if start or goal are invalid points
	if( !Map.InBounds( start ) || !Map.InBounds( goal ) )
	{
		return;
	}

	// Early out if start and goal are same spot
	if (start == goal)
	{
		path.push_back(goal);
		return;
	}

	int pool1 = GetPoolIndex(start);
	int pool2 = GetPoolIndex(goal);
	if (pool1 != pool2)
	{
		// Todo: should land tiles know which pools they are adjacent to?
		if (pool1 != -1 && pool2 != -1) // ignore land
		{
			return; // points live in different pools
		}
	}

	int mapWidth = Map.GetWidth();
	int mapHeight = Map.GetHeight();

	BNodeBuffer bnb; // all locations intialized to zeroes

	MapTileGrid* grid = Map.GetMapTileGrid();
	Build(); // make sure blocked info is pre-built
	for( int x = 0; x < mapWidth; x++ )
	{
		for( int y = 0; y < mapHeight; y++ )
		{
			bool blocked = m_blocked.Get( Point(x,y) ); // blocked by a building?
			if (!blocked)
			{
				MapTile* tile = grid->GetSafe(x,y);
				if (tile != NULL)
				{
					blocked = tile->GetTile()->IsBlocker(); // blocked by land?
				}
			}
			BNode* bnode = bnb.Index(x,y);
			bnode->MapX = x;
			bnode->MapY = y;
			bnode->Sailable = !blocked;
			bnode->MovementCost = blocked ? PathFindLandWeight : PathFindWaterWeight;
		}
	}

	EntityMap& entities = EntityManager.GetEntities();
	std::vector<MovementFacet*> blocking_movers;
    FOREACH(EntityMap, entities, e)
    {
		BaseEntity* entity = e->second;
		Tile::TileType type = GetTileType(entity);
		switch (type)
		{
			case Tile::PLAYER:
			case Tile::FRIGATE:
			{
				MovementFacet *movement = entity->GetFacet<MovementFacet>();
				if( movement != NULL )
				{
					if( movement->IsNotMoving() )
					{
						Point loc = entity->GetHexPosition();
						BNode* bnode = bnb.Index(loc.X, loc.Y);
						bnode->MovementCost = ParkedShipWeight;
					}
					else // Todo: this list doesn't seem to be necessary? (PCI)
					{
						blocking_movers.push_back( movement ); // deal with moving ships later
					}
				}
				break;
			}
			case Tile::CRATE:
				{
				Point loc = entity->GetHexPosition();
				BNode* bnode = bnb.Index(loc.X, loc.Y);
				bnode->MovementCost = FavorCrateWeight;
				}
				break;
			case Tile::WHIRLPOOL:
				{
				Point loc = entity->GetHexPosition();
				BNode* bnode = bnb.Index(loc.X, loc.Y);
				bnode->MovementCost = AvoidWhirlpool; // avoid whirlpools, but allow passage
				}
				break;
		}
    }

	// Slightly discourage pathing into hexes being moved into or out of, but
	// not so much as to path completely around them as with stationary ships
	for( unsigned i = 0; i < blocking_movers.size(); i++ )
	{
		MovementFacet *movement = blocking_movers[i];
		Point start = movement->GetStart();
		Point end = movement->GetEnd();
		BNode* n1 = bnb.Index(start.X,start.Y);
		BNode* n2 = bnb.Index(end.X,end.Y);
		n1->MovementCost += MoveStartWeight; // Will open soon but prefer another path if equal length
		n2->MovementCost += MoveTargetWeight; // Will be blocked soon, try to path around
	}

	// Discourage pathing from going next to hostile entities
	if( team != TeamId::Invalid )
	{
		FOREACH(EntityMap, entities, e)
		{
			BaseEntity *entity = e->second;
			CombatFacet *combat = entity->GetFacet<CombatFacet>();
			if( (combat != NULL) && (combat->GetTeam() != team) )
			{
				PlayerFacet *pf = entity->GetFacet<PlayerFacet>();
				WeightType delta_weight = (pf == NULL) ? AvoidEnemyFollow : FavorPlayerFollow;		// slightly favor following enemy players
				Point bldg_pos = entity->GetHexPosition();
				ForEachHexDirection( dir )
				{
					Point new_pos = Hex::Add(bldg_pos, dir);
					if( Map.InBounds( new_pos ) )
					{
						BNode* node = bnb.Index(new_pos.X,new_pos.Y);
						node->MovementCost += delta_weight;
					}
				}
			}
		}
	}

    // Unsorted list of nodes to investigate.
	typedef std::list<BNode*> NodeList;
	NodeList search_queue;

	int dist = Hex::Distance(start, goal);
	BNode* first = bnb.Index( start.X, start.Y );
	ASSERT(first->Sailable && !first->Visited);
	first->EstimatedTotalCost = dist*DistanceWeight;
	first->CurrentCost = 0;
    search_queue.push_back( first );
	first->Visited = true;

    while (!search_queue.empty())
    {
		NodeList::iterator current_node = search_queue.begin();

        // Find node with the smallest weight
		for (NodeList::iterator n = current_node; n!=search_queue.end(); ++n)
		{
            if ((*n)->EstimatedTotalCost < (*current_node)->EstimatedTotalCost)
            {
                current_node = n;
            }
        }

		// local copy
		BNode* smallNode = *current_node;

        // Remove smallest weight node from search list
		search_queue.erase(current_node);

        // Look all adjacent hexes
		ForEachHexDirection( dir )
        {
			Point new_pos = Hex::Add(Point(smallNode->MapX,smallNode->MapY), dir);

            // See if hex is out of bounds
			if( !Map.InBounds(new_pos) )
				continue;

            // Hex hasn't been looked at yet...
            if (new_pos == goal)
            {
                // Found path to goal.  Fill out path and return.
				path.push_front(new_pos); // AddFirst()
				BNode* n = smallNode;
                while (n != NULL)
                {
					path.push_front( Point(n->MapX,n->MapY) ); // AddFirst()
                    n = n->Parent;
                }
                return;
            }
            else
            {
                // Haven't found our goal yet
				BNode* nextNode = bnb.Index(new_pos.X, new_pos.Y);

                // If new pos is sailable, add hex to search queue
				bool sailable = nextNode->Sailable;
                if (sailable)
                {
                    WeightType current_cost = smallNode->CurrentCost + nextNode->MovementCost;
					WeightType estimated_total_cost = current_cost + Hex::Distance(new_pos, goal)*DistanceWeight;

					// See if an old node should be updated with a smaller estimated total cost
					if (!nextNode->Visited || estimated_total_cost < nextNode->EstimatedTotalCost)
					{
						nextNode->CurrentCost = current_cost;
						nextNode->EstimatedTotalCost = estimated_total_cost;
						nextNode->Parent = smallNode;
						search_queue.push_back(nextNode);
						nextNode->Visited = true;
					}
                }
            }
        } // ForEachHexDirection
    }
    // No path found, returning an empty list
}

//-----------------------------------------------------------------------------

BuildingFacet* WorldClass::PickEmptyBase()
{
	int count = 0;
	BuildingFacet* choices[16];

	BuildingList& list = EntityManager.GetBuildings();
	for (unsigned i=0; i<list.size(); ++i)
	{
		BuildingFacet* bldg = list[i];
		if (bldg->GetShape() == BuildingFacet::ShapeEnum::PirateBase)
		{
			if (bldg->GetParent()->GetTeam() == TeamId::Neutral)
			{
				if (count < countof(choices))
				{
					choices[ count++ ] = bldg;
				}
			}
		}
	}

	if (count > 0)
	{
#if 0 // Todo: Random vs. Sequential?
		static int rnd = 0;
		int index = rnd++ % count;
#else
		int index = Global.Random.Next( count );
#endif
		return choices[ index ];
	}

	return NULL;
}

//-----------------------------------------------------------------------------

void WorldClass::RebuildPools()
{
	TickTimer ticks;
	ticks.Start();

	m_pools.clear();
	m_mainPool = InvalidPool;

	// list of all water tile locations
	PointMap wlist;

	for (int x=0; x<Map.GetWidth(); ++x)
	{
		for (int y=0; y<Map.GetHeight(); ++y)
		{
			Point spot(x,y);
			if (World.IsSailable(spot))
			{
				wlist[ PointKey(spot) ] = true;
			}
		}
	}

	// TODO: remove pools that have no towns or lairs?

	HexScanner scan;
	Pool tmp;

	// Todo: change this to a stack or queue?
	while (wlist.size() > 0)
	{
		Point origin = wlist.begin()->first.ToPoint();

		scan.FindEdges(origin);
		while (scan.NumEdges() > 0)
		{
			int edges = scan.NumEdges();
			int count = scan.m_visited.size();
			scan.FindNext();
		}

		tmp.Clear();
		tmp.SetIndex( m_pools.size() );

		for (unsigned i=0; i<scan.m_visited.size(); ++i)
		{
			PointKey key = scan.m_visited[i];
			PointMap::iterator old = wlist.find( key );
			if (old != wlist.end())
			{
				wlist.erase( old );
			}
			Point spot = key.ToPoint();
			tmp.Add( spot );
		}

		m_pools.push_back( tmp );
	}

	m_waterMap.clear();
	for (unsigned p=0; p<m_pools.size(); ++p)
	{
		Pool& pool = m_pools[p];
		int poolId = pool.GetIndex();
		for (unsigned w=0; w<pool.Size(); ++w)
		{
			Point spot = pool.Index(w);
			m_waterMap[ PointKey(spot) ] = poolId;
		}
	}

	// check for single common pool
	if (m_pools.size() == 1)
	{
		m_mainPool = m_pools[0].GetIndex();
	}
	else
	{
		SharpVector< int > basePools;
		BuildingList& list = EntityManager.GetBuildings();
		for (unsigned i=0; i<list.size(); ++i)
		{
			BuildingFacet* bldg = list[i];
			if (bldg->GetShape() == BuildingFacet::ShapeEnum::PirateBase)
			{
				int p = PickPool( bldg );
				if (!basePools.Contains( p ))
				{
					basePools.Add( p );
				}
			}
		}
		if (basePools.size() == 1)
		{
			m_mainPool = basePools[0];
		}
	}

	ticks.Stop("RebuildPools");
}

//-----------------------------------------------------------------------------

int WorldClass::GetPoolIndex ( const Point& pos )
{
	if (m_pools.empty())
	{
		RebuildPools();
	}
	WaterMap::iterator it = m_waterMap.find( PointKey(pos) );
	if (it != m_waterMap.end())
	{
		return it->second;
	}
	return InvalidPool; // invalid
}

//-----------------------------------------------------------------------------

int WorldClass::GetMainPool()
{
	if (m_pools.empty())
	{
		RebuildPools();
	}
	return m_mainPool;
}

bool WorldClass::IsAdjacentToPool( Point pos, int poolIndex)
{
	if (poolIndex != InvalidPool)
	{
		ForEachHexDirection( dir )
		{
			Point pt = Hex::Add(pos, dir);
			int pool = GetPoolIndex( pt );
			if (pool == poolIndex)
			{
				return true;
			}
		}
	}
	return false;
}

bool WorldClass::PickRandomWater(Point& result)
{
	if (m_pools.empty())
	{
		RebuildPools();
	}
	int total = 0;
	for (unsigned i=0; i<m_pools.size(); ++i)
	{
		total += m_pools[i].Size();
	}
	int index = Global.Random.Next( total );
	for (unsigned i=0; i<m_pools.size(); ++i)
	{
		int size = m_pools[i].Size();
		if (index < size)
		{
			result = m_pools[i].Index(index);
			return true;
		}
		index -= size;
	}
	return false;
}

bool WorldClass::PickFromPool(Point& result, int pool_id)
{
	if (m_pools.empty())
	{
		RebuildPools();
	}
	if (unsigned(pool_id) < m_pools.size())
	{
		Pool& pool = m_pools[pool_id];
		int wcount = pool.Size();
		if (wcount > 0)
		{
			int w = Global.Random.Next( wcount );
			result = pool.Index(w);
			return true;
		}
	}
	else
	{
		ERROR("invalid pool index");
	}
	return false;
}

//-----------------------------------------------------------------------------

int WorldClass::PickPool(BuildingFacet* building)
{
	Point hexPos = building->GetParent()->GetHexPosition();
	int pool = World.GetPoolIndex( hexPos );
	if (pool == InvalidPool)
	{
		int count = 0;
		int choices[6];
		ForEachHexDirection(dir)
		{
			Point spot = Hex::Add( hexPos, dir );
			if (World.IsSailable(spot))
			{
				int newPool = World.GetPoolIndex(spot);
				if (count < countof(choices))
				{
					choices[ count++ ] = newPool;
				}
				else // should never happen (there are only 6 adjacent hexes)
				{
					assert(false);
				}
			}
		}
		if (count > 0)
		{
			int index = Global.Random.Next( count );
			pool = choices[ index ];
		}
	}
	return pool;
}

//-----------------------------------------------------------------------------

int WorldClass::PickPool(TeamId team)
{
	int pool = InvalidPool;
	BuildingFacet* lair = EntityManager.FindBase( team );
	if (lair != NULL)
	{
		pool = PickPool( lair );
	}
	else
	{
		// ex. Merchants look for neutral towns
		BuildingList list = EntityManager.FindTeamBuildings( team );
		if (!list.empty())
		{
			for (unsigned i=0; i<list.size(); ++i)
			{
				BuildingFacet* bldg = list[i];
				int pi = PickPool(bldg);
				if (pi != InvalidPool)
				{
					if (pool == InvalidPool)
					{
						// Todo: use first pool and ignore possibility of multiple pools?
						pool = pi;
						break;
					}
				}
			}
		}
	}
	return pool;
}

//-----------------------------------------------------------------------------

#include "Landscape.h"

void WorldClass::Update()
{
	Map.Update();
	Landscape.Update( Map );
	EntityManager.UpdateEntities();
}

void WorldClass::Shutdown( void )
{
	Reset();
}
