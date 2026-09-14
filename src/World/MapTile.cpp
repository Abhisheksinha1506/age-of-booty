#include "stdafx.h"
#include "MapTile.h"
#include "World\World.h"
#include "Util\TickTimer.h"

#include <queue>

// TODO: put depth in the model?
static const float WaterY = -0.1f;	// +0.1f for above water?

//-----------------------------------------------------------------------------

MapTile::MapTile()
{
	m_tile = NULL;
	m_entity = NULL;
}

MapTile::~MapTile()
{
	Destroy();
}

//-----------------------------------------------------------------------------

void MapTile::Destroy()
{
	if (m_entity != NULL)
	{
#ifdef _DEBUG // should never be owned by EntityManager!
		BaseEntity* test = EntityManager.FindEntity( m_entity->GetId() );
		assert(test == NULL);
#endif
		m_entity->SetDead();
		delete m_entity;	// Todo: should these be owned by EntityManager?
		m_entity = NULL;
	}
	m_tile = NULL;
}

//-----------------------------------------------------------------------------

ResourceType MapTile::GetResource()
{
	if (m_tile != NULL)
	{
		return m_tile->m_resourceType;
	}
	return ResourceType::None;
}

//-----------------------------------------------------------------------------

void MapTileUtility::CalculateMapTileDistances(const Point& pos, std::vector< short >& outMapTileDistances)
{
	TickTimer performanceTimer;
	performanceTimer.Start();

	MapTileGrid* grid = World.Map.GetMapTileGrid();
	unsigned int tileCount = World.Map.GetHeight() * World.Map.GetWidth();

	// set all of the initial distances to -1 which means it can not be pathed to
	outMapTileDistances.clear();
	outMapTileDistances.resize( tileCount, -1 );

	// sailable and not visited
	bool sailable[ Map::MAX_COORDINATE*Map::MAX_COORDINATE ];
	ZeroMemory(sailable, sizeof(sailable)); // set all spots to false
	for (int xx=0; xx<World.Map.GetWidth(); ++xx)
	{
		for (int yy=0; yy<World.Map.GetHeight(); ++yy)
		{
			//if (World.IsSailable( pos ))
			MapTile* tile = grid->GetSafe(xx, yy);
			if (tile->IsWater())
			{
				Point pos( xx,yy );
				if (!World.IsBlocked(pos))
				{
					int index = grid->Index(pos);
					sailable[index] = true;
				}
			}
		}
	}

	// ASSUME: MapTileGrid index calculation is continuous (x+y*Width) (y+x*Height)
	int startIndex = grid->Index(pos);
	sailable[ startIndex ] = false;
	outMapTileDistances[ startIndex ] = 0;

	// put the starting point in the queue to have data to start from
	// then manually set its distance and visited flag
	std::vector<Point> pointsToProcess;
	pointsToProcess.reserve( tileCount );
	pointsToProcess.push_back(pos);

	// process points in order added to get proper distances (growth ring)
	unsigned procIndex = 0;

	while( procIndex < pointsToProcess.size() )
	{
		Point current = pointsToProcess[ procIndex++ ];

		int currentDistance = outMapTileDistances[grid->Index(current)] + 1;

		ForEachHexDirection(dir)
		{
			Point pt = Hex::Add(current, dir);
			int index = grid->Index(pt);
			if (index >= 0 && sailable[index])
			{
				pointsToProcess.push_back(pt);
				outMapTileDistances[index] = currentDistance;
				// set visited = true
				sailable[index] = false; // visited = no longer sailable
			}
		}
	}

	performanceTimer.Stop("MapTileUtility::CalculateMapTileDistances");
}
