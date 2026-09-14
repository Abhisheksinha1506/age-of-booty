#pragma once
#include "Map.h"
#include "World\MapMarker.h"

// Singleton
extern class WorldClass World;

//-----------------------------------------------------------------------------

struct PointKey
{
	unsigned m_value;

	static const int Mask = 0xFF;
	static const int Shift = 8;

	PointKey()
	{
	}
	explicit PointKey(Point pos)
	{
		Set(pos);
	}
	operator unsigned() const
	{
		return m_value;
	}
	bool operator <(const PointKey& other) const
	{
		return m_value < other.m_value;
	}
	Point ToPoint() const
	{
		int x = m_value & Mask;
		int y = (m_value >> Shift) & Mask;
		return Point(x,y);
	}
	void Set( Point pos )
	{
		assert(pos.X <= Mask);
		assert(pos.Y <= Mask);
		m_value = (pos.X & Mask) | (pos.Y & Mask)<<Shift;
	}
};

//-----------------------------------------------------------------------------

class WorldClass
{
public:

	static const int InvalidPool = -1;

	WorldClass()
	{
		assert(this == &World); // Enforce single instance!
		m_dirty = false;
		m_mainPool = InvalidPool;
	}

	void Shutdown( void );

	void SetDirty()
	{
		m_dirty = true;
	}

	// call this to force pool list to rebuild
	void ResetPools()
	{
		m_pools.clear();
	}

	// return pool index of all bases
	// returns (InvalidPool) if crazy custom map with no bases or multiple pools
	int GetMainPool();

	// return (true) if position is adjacent to pool (aka coast)
	bool IsAdjacentToPool( Point pos, int poolIndex );

	// delete all players and entities
	// reset all Id managers
	void Reset();

	// rebuild the blocked list if marked dirty
	void Build();

	// return (true) if entity is a floating crate
	bool IsCrate(BaseEntity* entity);

	// Returns (true) if a building is blocking this location
	bool IsBlocked(const Point& pos);

	// Returns (true) if water hex and no buildings
	// note: ships do not make a tile appear un-sailable
	bool IsSailable( const Point& hexPos );

	// Returns (true) if hex is occupied by building or ship
	// ignores ships that are mostly sunk
	// ignores ships that are mostly moved out
	bool IsOccupied( const Point& hexPos, BaseEntity *ignore = NULL );

    /// <summary>
    /// returns (true) if hex contains no dynamic objects?
    /// </summary>
    bool IsVacant(const Point& pos);

	// returns (true) even if the hex is occupied by a crate
	bool IsVacantIgnoreCrates(const Point& pos);

	//typedef std::list<Point> Path;
	void GetPath(Point start, Point goal, const struct TeamId &team, Map::Path& path);

	// picks a random Lair from the list of un-owned pirate bases
    BuildingFacet* PickEmptyBase();

	// return (true) and set result to a random water location
	bool PickRandomWater(Point& result);

	// picks a random spot from a specific pool of water
	bool PickFromPool(Point& result, int poolIndex);

	// return the pool index containing the mouth of the base
	// alternately pick a pool adjacent to a controlled town
	// otherwise return (InvalidPool) if no pool is found
	int PickPool(TeamId team);

	// returns the pool of water adjacent to the building
	// or returns a random choice if there are multiple pools
	int PickPool(BuildingFacet* bldg);

	// return the index of the water pool
	// all adjacent water tiles are in the same pool
	// return (-1) for positions that are not in a pool
	int GetPoolIndex ( const Point& pos );

	// Todo: more information about contiguous bodies of water?

	// update Map and Entities
	void Update();

public:

	Map Map;

protected:

	void RebuildPools();

private:

	// set (true) when building layout has changed
	// and m_blocked list needs to be rebuilt
	bool m_dirty; 

	// list of locations that are blocked by buildings (with optional skirts)
	MapMarker m_blocked;

	struct Pool
	{
	private:

		int m_index; // unique id/index for this pool

		std::vector< Point > m_waterList;

	public:

		int GetIndex() const
		{
			return m_index;
		}
		void SetIndex( int id )
		{
			m_index = id;
		}

		void Clear()
		{
			m_waterList.clear();
		}

		unsigned Size() const
		{
			return m_waterList.size();
		}

		void Add(const Point& pos)
		{
			// Todo: already contains?
			m_waterList.push_back( pos );
		}
		bool Contains(const Point& pos)
		{
			//PointMap::iterator it = m_waterList.find( PointKey(pos) );
			//return (it != m_waterList.end());
			return false;
		}
		Point Index(unsigned index)
		{
			if (index < m_waterList.size())
			{
				return m_waterList[ index ];
			}
			return Point::Zero;
		}
	};

	typedef std::vector< Pool > PoolVector;
	typedef std::map< PointKey, int > WaterMap;

	int m_mainPool; // default pool index for spawning
	PoolVector m_pools;

	// map position -> pool index
	WaterMap m_waterMap;
};
