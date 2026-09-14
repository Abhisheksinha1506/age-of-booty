#pragma once
#include "ResourceType.h"
#include "World\Tileset.h"

class Tile;

//-----------------------------------------------------------------------------

class MapTile
{
public: // Public member functions ============================================

	MapTile();
	~MapTile();

	// deletes entity and clears tile pointer
	void Destroy();

	void Set( Tile* tile, BaseEntity* entity )
	{
		m_tile = tile;
		m_entity = entity;
	}

	void Copy( const MapTile& src )
	{
		Set( src.GetTile(), src.GetEntity() );
	}

	bool IsWater();
	bool IsLand();

	ResourceType GetResource();

	Tile* GetTile() const
	{
		return m_tile;
	}
	BaseEntity* GetEntity() const
	{
		return m_entity;
	}

private: // Private members ===================================================

	Tile* m_tile;

	// MapTiles for land hexes use entities
	// these pointers are owned by the tile (not by EntityManager)
	BaseEntity*	m_entity;
};


//=============================================================================
// Inline implementation
//=============================================================================

inline bool MapTile::IsWater()
{
	if (m_tile != NULL)
	{
		return m_tile->IsWater();
	}
	return true;
}


inline bool MapTile::IsLand()
{
	if (m_tile != NULL)
	{
		return m_tile->IsBlocker();
	}
	return false;
}

//-----------------------------------------------------------------------------
// MapTileGrid
//-----------------------------------------------------------------------------

class MapTileGrid
{
public:

	// Todo: what are the largest dimensions we support?
	// this has performance consequences for rendering and transmitting
	static const int MaxCoordinate = 48;
	static const int MaxWidth = MaxCoordinate;
	static const int MaxHeight = MaxCoordinate;
	static const int MinWidth = 9;
	static const int MinHeight = 9;

	MapTileGrid()
	{
		// Allocate maximum size and never re-allocate
		m_grid = new MapTile[ MaxWidth*MaxHeight ];
	}
	~MapTileGrid()
	{
		delete [] m_grid;
		m_grid = NULL;
	}

	void Alloc (unsigned w, unsigned h)
	{
		int sz = w*h;
		if (sz > MaxWidth*MaxHeight)
		{
			ERROR("Map too big!\n");
			w = MaxWidth;
			h = MaxHeight;
		}
		if (w > MaxWidth)
		{
			WARNING("Map too wide!\n");
		}
		if (h > MaxHeight)
		{
			WARNING("Map too tall!\n");
		}
		m_width = w;
		m_height = h;
	}

	bool InBounds(const Point& pos) const
	{
		return ( unsigned(pos.X) < m_width && unsigned(pos.Y) < m_height );
	}

	int Index(const Point& pos) const
	{
		if( unsigned(pos.X) < m_width && unsigned(pos.Y) < m_height )
		{
			return m_height * pos.X + pos.Y;
		}
		return -1;
	}

	MapTile& GetRef(const Point &pos)
	{
		int index = Index(pos);
		if (index != -1)
		{
			return m_grid[index];
		}
		ERROR("blah");
		static MapTile invalid;
		return invalid;
	}

	MapTile* Get(const Point& pos)
	{
		int index = Index(pos);
		if (index != -1)
		{
			return &m_grid[ index ];
		}
		return NULL;
	}

	MapTile* Get(int x, int y)
	{
		return Get( Point(x,y) );
	}

	// X,Y is guaranteed to be in bounds
	MapTile* GetSafe(int safeX, int safeY)
	{
		return &m_grid[ m_height * safeX + safeY ];
	}

	unsigned Width()
	{
		return m_width;
	}
	unsigned Height()
	{
		return m_height;
	}

private:

	unsigned m_width;
	unsigned m_height;

	MapTile* m_grid;
};

class MapTileUtility
{
public:
	void CalculateMapTileDistances(const Point& pos, std::vector< short >& outMapTileDistances);
};
