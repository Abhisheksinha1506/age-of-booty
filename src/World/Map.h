#pragma once

#include "IdManager.h"
#include "MapTile.h"
#include "ResourceType.h"
#include "MapManager.h"

class Player;
class Camera3d;
class BaseEntity;
class ResourceFacet;
class BuildingFacet;

// Todo: buildings need to have consistent network id's?
const int BLDG_BASE = 0xF000; // must be larger than all other dynamic id's

//-----------------------------------------------------------------------------

class Map
{

public: // Public member functions ============================================

	Map();
	~Map();

	typedef std::list<Point> Path;

	// delete the map tiles and entities
	// does not affect dynamic entities in EntityManager
	void Destroy();

	// change map dimensions
	void SetSize( int width, int height );

	int GetWidth();
	int GetHeight();

	//get the dimetions of the map in world space
	float GetWorldWidth();
	float GetWorldHeight();

	// Returns true if load was successful, false otherwise
	bool LoadFromDisk( const class MapId& mapId );

	// Returns the Id of the currently loaded map (or Invalid)
	MapId GetMapId();

	// initialize the owners of all resources
	// and create deafult workers
	void LinkResources();

	int GetNumTeamsSupported();
	VECTOR WorldPosFromTile( Point tilePos );
	Point TilePosFromWorld( VECTOR_PARM worldPos );

	void Draw( const Camera3d &camera );

	static float GetDX();
	static float GetDY();

    Point Limit(const Point& pos)
    {
		int x = Math::Clamp<int>(pos.X, 0, GetWidth() - 1);
		int y = Math::Clamp<int>(pos.Y, 0, GetHeight() - 1);
        return Point(x,y);
    }

    bool InBounds(const Point& raw)
    {
		return m_mapTiles.InBounds(raw);
    }

    ResourceType GetResource(Point pos)
    {
		MapTile* tile = m_mapTiles.Get(pos);
        if (tile != NULL)
        {
			return tile->GetResource();
        }
		return ResourceType::None;
    }

    BaseEntity* GetEntity(Point pos)
    {
		MapTile* tile = m_mapTiles.Get(pos);
        if (tile != NULL)
        {
			return tile->GetEntity();
		}
		return NULL;
	}

	const Tile* GetTile(const Point& pos)
	{
		MapTile* tile = m_mapTiles.Get(pos);
        if (tile != NULL)
        {
			return tile->GetTile();
		}
		return NULL;
	}

    /// <summary>
    /// return a random hex location on the map
    /// </summary>
    Point RandomSpot();

	// OBSOLETE: use World.IsVacant()
    bool IsVacant(Point pos); 

	// return (true) if tile is adjacent to water
	bool IsCoast(Point pos);

	bool IsLand(Point pos)
	{
		MapTile* here = m_mapTiles.Get(pos);
		if (here != NULL)
		{
			return here->IsLand();
		}
		return false;
	}

    /// <summary>
    /// Return (true) if location is valid and contains water
    /// </summary>
    bool IsWater(Point pos)
    {
		MapTile* tile = m_mapTiles.Get(pos);
		if (tile != NULL)
		{
			return tile->IsWater();
		}
        return false; 
    }

	void Update();

	// used by MapEditor
	void SetMapId( MapId mapId )
	{
		m_mapId = mapId;
	}

	// rebuild the list of land tiles
	void SetDirty() { m_landDirty = true; }

	MapTileGrid *GetMapTileGrid( ) { return &m_mapTiles; }
	bool CreateFromMemory( const class MapFile& input );

	bool WriteBinary(const WCHAR* displayName, class BinaryWriter& output);
	bool WriteMapFile(const WCHAR* displayName, class MapFile& output );

public: // Public constants ===================================================

	static const int MAX_COORDINATE = MapTileGrid::MaxCoordinate;
	static const float TileRadius;

private: // Private member functions ==========================================

	void BuildLandTiles();

	void BuildMapTileDistances();

	BaseEntity* NewInstance(Tile* tile, int x, int y, int hexAngle, int nameIndex=-1);

	// TODO: Take out temp model stuff
	void SetupTileset();

private: // Private member variables ==========================================

	MapId m_mapId;

	// Contains width/height and list of tiles
	MapTileGrid m_mapTiles;

	// List of potentially visible land tiles
	// used to quickly skip water tiles during rendering
	// Note: the entity pointers are owned by the MapTileGrid
	std::vector< class RenderableFacet* > m_landTiles;

	// flag is needed to hide/unhide resource tiles under villages
	// set (true) after changes to rebuild the m_landTiles list
	bool m_landDirty;
};


//=============================================================================
// Inline implementation
//=============================================================================

inline int Map::GetWidth()
{
	return m_mapTiles.Width();
}

inline int Map::GetHeight()
{
	return m_mapTiles.Height();
}

inline float Map::GetWorldWidth()
{
	return ( GetWidth() - 1 ) * GetDX() + TileRadius;
}

inline float Map::GetWorldHeight()
{
	return GetHeight() * GetDY();
}

inline float Map::GetDX()
{
	return 1.5f * TileRadius;
}

inline float Map::GetDY()
{
	return Sqrt3 * TileRadius;
}
