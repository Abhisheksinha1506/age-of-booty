#include "stdafx.h"
#include "Map.h"
#include "Hex.h"
#include "Player\Player.h"
#include "Player\PlayerManager.h"
#include "Building.h"
#include "TileSet.h"
#include "BaseEntity.h"
#include "EntityManager.h"
#include "UI\GameHud.h"
#include "UI\StringTable.h"
#include "Util\Parse.h"
#include "Util\Convert.h"
#include "Util\PointEvaluator.h"
#include "Network\Packets.h"
#include "Render\Camera3d.h"
#include "Facets\BombFacet.h"
#include "Facets\CargoFacet.h"
#include "Facets\CombatFacet.h"
#include "Facets\PlayerFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\ResourceFacet.h"
#include "Facets\RenderableFacet.h"
#include "Facets\WhirlpoolFacet.h"
#include "World.h" // PointKey
#include "MapFile.h"

#define DefaultMapWidth 20
#define DefaultMapHeight 30

// TODO: Is there a better place to put this constant?  Should it be constant?
const float Map::TileRadius = 100.0f;

//-----------------------------------------------------------------------------

Tile::TileType GetTileType(BaseEntity* entity)
{
	if (entity != NULL)
	{
		const Tile* tile = entity->GetTile();
		if (tile != NULL)
		{
			return tile->GetType();
		}
	}
	return Tile::NONE;
}

//-----------------------------------------------------------------------------

Map::Map()
{
	m_landDirty = false;
	SetSize(DefaultMapWidth, DefaultMapHeight);
}

Map::~Map()
{
	Destroy();
/*
	if ( pVertexDecl )
	{
		pVertexDecl->Release();
		pVertexDecl = NULL;
	}
	if ( pVertexShader )
	{
		pVertexShader->Release();
		pVertexShader = NULL;
	}
	if ( pPixelShader )
	{
		pPixelShader->Release();
		pPixelShader = NULL;
	}
	if ( g_pVB )
	{
		g_pVB->Release();
		g_pVB = NULL;
	}
	if ( g_pTexture )
	{
		g_pTexture = NULL;
	}
*/

}

//-----------------------------------------------------------------------------

MapId Map::GetMapId()
{
	return m_mapId;
}

//-----------------------------------------------------------------------------

void Map::SetSize( int width, int height )
{
	// Todo: any effort to maintain tiles after resizing should be external?
	m_mapTiles.Alloc( width, height );
}

//-----------------------------------------------------------------------------

bool Map::LoadFromDisk( const MapId& mapId )
{
	TickTimer ticks;
	ticks.Start();

		Destroy(); // clear map tiles and buildings

		const MapInfo* info = MapManager.Find(mapId);
		if (info == NULL || !info->IsValid())
		{
			return false;
		}

		const MapFile& file = info->GetMapFile();
		bool success = CreateFromMemory( file );

	ticks.Stop( info->GetFilename() );

	if (success)
	{
		SetMapId(mapId);

		ticks.Start();

			LinkResources();
			BuildLandTiles();
			BuildMapTileDistances();

		ticks.Stop("Finish map load");
	}

	World.SetDirty();
	World.ResetPools();

	return success;
}

//-----------------------------------------------------------------------------

void Map::Destroy()
{
	// Mark the map as unloaded
	m_mapId = MapId::Invalid;

	m_landTiles.clear();

	for( int x = 0; x < GetWidth(); x++ )
	{
		for( int y = 0; y < GetHeight(); y++ )
		{
			MapTile* mapTile = m_mapTiles.Get(x,y);
			mapTile->Destroy();
		}
	}

	EntityManager.DeleteNonPlayer(); // clear buildings etc.
}

//-----------------------------------------------------------------------------

void Map::LinkResources()
{
	// first clear all the resources
	for( int x = 0; x < GetWidth(); x++ )
	{
		for( int y = 0; y < GetHeight(); y++ )
		{
			BaseEntity* entity = m_mapTiles.Get(x,y)->GetEntity();
			if (entity != NULL)
			{
				ResourceFacet* res = entity->GetFacet<ResourceFacet>();
				if (res != NULL)
				{
					res->InitializeWorkers(); // zero
					res->SetBuilding( NULL );
				}
			}
		}
	}

	BuildingList& buildingList = EntityManager.GetBuildings();
	FOREACH(BuildingList, buildingList, it)
	{
		BuildingFacet* building = *it;
		if (building != NULL)
		{
			building->ClaimResources();

			if (Network.IsServer())
			{
				building->CreateDefaultWorkers();
			}

			// Experimenting with not buying workers.  Resources no longer have shop facets
#if 0
			std::vector<ResourceFacet*> resList;
			building->GetResources( resList );
			for (unsigned r=0; r<resList.size(); ++r)
			{
				ResourceFacet* res = resList[r];
				BaseEntity* ent = res->GetParent();
				if (ent->GetFacet<ShopFacet>() == NULL)
				{
					ShopFacet* shop = new ShopFacet();
					// Add ShopEntity to resource so players can buy workers
					shop->SetGood( 0, Good::TownWorker );
					shop->SetXuiSceneName( NULL ); // ResourcePanel handles Xui interface
					ent->AddFacet( shop );
				}
			}
#endif
		}
	}
}

//-----------------------------------------------------------------------------

int Map::GetNumTeamsSupported()
{
	int num_teams = 0;
	BuildingList &blist = EntityManager.GetBuildings();
	FOREACH( BuildingList, blist, b )
	{
		BuildingFacet *bldg = *b;
		if( bldg->GetShape() == BuildingFacet::ShapeEnum::PirateBase )
		{
			num_teams++;
		}
	}
	return num_teams;
}

//-----------------------------------------------------------------------------

VECTOR Map::WorldPosFromTile( Point tilePos )
{
	int tx = Math::Clamp<int>(tilePos.X, 0, GetWidth());
	int ty = Math::Clamp<int>(tilePos.Y, 0, GetHeight());
	float x = tx * GetDX();
	float DY = GetDY();
	float z = ty * DY + (tx & 1) * (0.5f * DY);
	return VECTOR(x, 0, z);
}


Point Map::TilePosFromWorld( VECTOR_PARM worldPos )
{
	float tw = TileRadius;
	float cw = TileRadius * 0.5f;
	float h =  TileRadius * Sqrt3;

	float mx = worldPos.x + tw;
	float my = worldPos.z + 0.5f * h;
	int tx = (int)(mx / (cw + tw));
	float rx = (float)((int)mx % (int)(cw + tw));
	int bit = tx & 1;
	my -= (bit) * h * 0.5f;
	int ty = (int)(my / h);
	float ry = fmod(my, h) - h * 0.5f;
	float cmp = 2 * cw * ry;
	if (rx * h < -cmp) { tx--; ty -= (bit ^ 1); }
	if (rx * h < +cmp) { tx--; ty += (bit); }

	return Point(tx, ty);
}

//-----------------------------------------------------------------------------

void Map::BuildLandTiles()
{
	m_landTiles.clear();

	// Todo: should hiding land tiles be handled by Map editor?

	std::map<PointKey,bool> hidden; // encoded map positions (XY)

	// Hide map files under buildings
	BuildingList& buildingList = EntityManager.GetBuildings();
	FOREACH(BuildingList, buildingList, it)
	{
		BuildingFacet* facet = *it;
		if (facet != NULL)
		{
			BaseEntity* entity = facet->GetParent();

			Point pos = entity->GetHexPosition();
			PointKey xy = PointKey(pos);
			hidden[xy] = true;

			const Tile* tile = entity->GetTile();
			if (tile->IsMultihex())
			{
				ForEachHexDirection(dir)
				{
					if (tile->IsBlocked(dir, entity->GetHexAngle()))
					{
						Point ring = Hex::Add(pos,dir);
						xy = PointKey(ring);
						hidden[xy] = true;
					}
				}
			}
		}
	}

	// build list of potentially visible terrain entities
	for( int x = 0; x < GetWidth(); x++ )
	{
		for( int y = 0; y < GetHeight(); y++ )
		{
			MapTile* map_tile = m_mapTiles.Get(x,y);
			Tile* tile = map_tile->GetTile();
			if (tile)
			{
				// skip water tiles
				if(tile->IsWater())
				{
					continue;
				}

				BaseEntity* entity = map_tile->GetEntity();
				if ( entity != NULL )
				{
					RenderableFacet* rend = entity->GetFacet<RenderableFacet>();
					if (rend != NULL)
					{
						PointKey id( Point(x,y) );
						bool hide = (hidden.find(id) != hidden.end());
						if (!hide)
						{
							m_landTiles.push_back( rend );
						}
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
void Map::BuildMapTileDistances()
{
	BuildingList& buildingList = EntityManager.GetBuildings();
	FOREACH(BuildingList, buildingList, it)
	{
		BuildingFacet* bldg = *it;
		Tile::TileType type = bldg->GetParent()->GetTile()->GetType();
		if((type == Tile::TOWN)
		|| (type == Tile::BASE))
		{
			bldg->BuildMapTileDistances();
		}
	}
}

//-----------------------------------------------------------------------------

void Map::Draw( const Camera3d &camera )
{
	unsigned rgb = 0xFF000000;
    // Create a PIX event that labels and encapsulates our draw calls.
    PIXBeginNamedEvent( rgb, "DrawMap");

	if (m_landDirty)
	{
		BuildLandTiles();
		m_landDirty = false;
	}

	Frustum3d frustum;
	camera.GetFrustum(frustum);

	if( Global.RenderFlags.ShowLandTiles )
	{
		for (unsigned i=0; i<m_landTiles.size(); ++i)
		{
			RenderableFacet* renderable = m_landTiles[i];
			BaseEntity* entity = renderable->GetParent();
			Vector4 center = entity->GetWorldPosition();
			ATG::Sphere sphere = entity->GetTile()->GetBoundingSphere();
			center += Vector4( sphere.Center.x, sphere.Center.y, sphere.Center.z );
			bool visible = frustum.IsVisible(center,sphere.Radius);
			if (visible)
			{
				Matrix mat;
				entity->GetTransform(mat);
				renderable->Draw( camera, &mat );
			}
		}
	}

    PIXEndNamedEvent();
}

//=============================================================================
// Private member functions
//=============================================================================

// Todo: is this the best way to create unique (network-wide) id's for map entities?
EntityId MakeEntityId( Point pos )
{
	const int Max = 128;
	ASSERT( Max >= MapTileGrid::MaxWidth );
	ASSERT(pos.X >= 0 && pos.X < Max);
	ASSERT(pos.Y >= 0 && pos.Y < Max);
	int mapIndex = (pos.X*Max + pos.Y);
	EntityId entityId = EntityId::FromInt( BLDG_BASE + mapIndex );
	return entityId;
}

BaseEntity* Map::NewInstance(Tile* tile, int x, int y, int hexAngle, int nameIndex)
{
	Point hexPos( x,y );
	ASSERT( InBounds( hexPos ) );
	EntityId entityId = MakeEntityId( hexPos );
	BaseEntity* entity = tile->CreateEntity( entityId, hexPos );
	entity->SetHexAngle( hexAngle );

	// Buildings are managed by the EntityManager
	BuildingFacet* building = entity->GetFacet<BuildingFacet>();
	if (building != NULL)
	{
		building->SetNameId( nameIndex );
	}

	return entity;
}

//-----------------------------------------------------------------------------

bool Map::CreateFromMemory( const MapFile& file )
{
	int width = file.m_header.Width();
	int height = file.m_header.Height();

	if (width <= 0 || height <= 0)
	{
		return false;
	}

	SetSize( width, height );

	for( int x = 0; x < width; x++ )
	{
		for( int y = 0; y < height; y++ )
		{
			int gridIndex = x + y*width;
			const MapToken* rawTile = &file.m_tileList[ gridIndex ];
			Tile* tile = Tileset.GetTile( rawTile->m_tile );
			if (tile != NULL)
			{
				if (tile->IsWater())
				{
					MapTile* spot = m_mapTiles.Get(x,y);
					spot->Set( tile, NULL );
					continue; // no entities for water
				}

				BaseEntity* entity = NewInstance( tile, x,y, rawTile->m_angle );

				// Buildings are managed by the EntityManager
				BuildingFacet* building = entity->GetFacet<BuildingFacet>();
				if (building != NULL)
				{
					ERROR("Invalid use of building tile!\n");
				}
				else // land tiles are owned by map grid
				{
					MapTile* spot = m_mapTiles.Get(x,y);
					spot->Set( tile, entity );

					if (tile->IsMultihex())
					{
						ERROR("Land tiles cannot block multiple hexes!\n");
					}
				}
			}
			else
			{
				ERROR("Tile not found?\n");
			}
		}
	}

	Tile* townTile = Tileset.FindTile( Tile::TOWN );
	if (townTile != NULL)
	{
		for (unsigned i=0; i<file.m_header.NumTowns(); ++i)
		{
			const MapTown& town = file.m_townList[i];
			BaseEntity* entity = NewInstance( townTile, town.m_posX, town.m_posY, town.m_angle, town.m_name );
			EntityManager.Add( entity );
			if (Network.IsServer())
			{
				// must add to entity manager before setting
				BuildingFacet* bldg = entity->GetFacet<BuildingFacet>();
				TownUpgrade::Enum level = TownUpgrade::FromByte(town.m_upgrade);
				bldg->SetUpgradeLevel( level );
				CombatFacet *combat = entity->GetFacet<CombatFacet>();
				combat->RestoreHealth();
			}
		}
	}
	else
	{
		ERROR("Tile not found?\n");
	}

	Tile* lairTile = Tileset.FindTile( Tile::BASE );
	if (lairTile != NULL)
	{
		for (unsigned i=0; i<file.m_header.NumLairs(); ++i)
		{
			const MapLair& lair = file.m_lairList[i];
			BaseEntity* entity = NewInstance( lairTile, lair.m_posX, lair.m_posY, lair.m_angle );
			EntityManager.Add( entity );
		}
	}
	else
	{
		ERROR("Tile not found?\n");
	}

	return true;
}

//-----------------------------------------------------------------------------

bool Map::WriteMapFile(const WCHAR* mapName, class MapFile &output )
{
	int width = GetWidth();
	int height = GetHeight();

	if (width > 0 && height > 0)
	{
		if (mapName == NULL || mapName[0] == 0)
		{
			ERROR("Invalid map name.\n");
			return false;
		}

		// display name for map
		output.m_header.SetName( mapName );

		output.m_header.SetSize(width,height);

		// Store settings in map file
		Game.Settings.Write( output );

		output.m_tileList.resize( width*height );

		// Todo: change NULL tile pointers to water tile pointers?
		// the initial tile grid starts off with null tile pointers
		const Tile* waterTile = Tileset.FindTile( Tile::WATER );

		for (int x=0; x<width; ++x)
		{
			for (int y=0; y<height; ++y)
			{
				MapToken token;
				MapTile* tile = m_mapTiles.Get(Point(x,y)); 
				if (tile->IsWater())
				{
					const Tile* t = tile->GetTile();
					if (t == NULL) // un-initialized tile is considered water?
					{
						t = waterTile;
					}
					token.m_tile = t->m_tileIndex;
					token.m_angle = 0;
				}
				else
				{
					token.m_tile = tile->GetTile()->m_tileIndex;
					token.m_angle = tile->GetEntity()->GetHexAngle();
				}
				int index = x + y*width;
				output.m_tileList[ index ] = token;
			}
		}

		MapTown town;
		memset(&town, 0, sizeof(town));
		MapLair lair;
		memset(&lair, 0, sizeof(lair));

		// Setup towns and lairs
		BuildingList& buildingList = EntityManager.GetBuildings();
		FOREACH(BuildingList, buildingList, it)
		{
			BuildingFacet* bldg = *it;
			switch (bldg->GetShape())
			{
			case BuildingFacet::ShapeEnum::Town:
				{
					BaseEntity* entity = bldg->GetParent();
					Point pos = entity->GetHexPosition();
					town.m_posX = ToByte(pos.X);
					town.m_posY = ToByte(pos.Y);
					town.m_angle = entity->GetHexAngle();
					int index = bldg->GetNameId();
					town.m_name = (index >= 0 && index < 128) ? byte(index) : 255;
					TownUpgrade::Enum level = bldg->GetUpgradeLevel();
					town.m_upgrade = TownUpgrade::ToByte( level );
					output.m_townList.push_back( town );
				}
				break;
			case BuildingFacet::ShapeEnum::PirateBase:
				{
					BaseEntity* entity = bldg->GetParent();
					Point pos = entity->GetHexPosition();
					lair.m_posX = ToByte(pos.X);
					lair.m_posY = ToByte(pos.Y);
					lair.m_angle = entity->GetHexAngle();
					output.m_lairList.push_back( lair );
				}
				break;
			}
		}

		output.m_header.SetNumTowns( output.m_townList.size() );
		output.m_header.SetNumLairs( output.m_lairList.size() );
		return true;
	}

	return false;
}

bool Map::WriteBinary(const WCHAR* displayName, class BinaryWriter& output)
{
	MapFile mapFile;
	
	if( WriteMapFile( displayName, mapFile ) )
	{
		mapFile.Write( output );
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------

Point Map::RandomSpot()
{
	int x = Global.Random.Next( GetWidth() );
    int y = Global.Random.Next( GetHeight() );
    return Point(x, y);
}

//-----------------------------------------------------------------------------

bool Map::IsVacant(Point pos)
{
	return World.IsVacant(pos);
}

//-----------------------------------------------------------------------------

bool Map::IsCoast(Point pos)
{
	MapTile* here = m_mapTiles.Get(pos);
	if (here != NULL && here->IsLand())
	{
		ForEachHexDirection( dir )
		{
			Point p = Hex::Add(pos, dir);
			MapTile* tile = m_mapTiles.Get(p);
			if (tile != NULL)
			{
				if (tile->IsWater())
				{
					return true;
				}
			}
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

void Map::Update()
{
    if (Network.IsServer())
    {

#if 0 // ResourceFacet no longer needs update call?
		for( int x = 0; x < GetWidth(); x++ )
		{
			for( int y = 0; y < GetHeight(); y++ )
			{
				BaseEntity* entity = m_mapTiles.Get(x,y)->GetEntity();
				if (entity != NULL)
				{
					// Resource, ShopFacet, etc.
					// Todo: what entities require update?
					ResourceFacet* res = entity->GetFacet<ResourceFacet>();
					if (res != NULL)
					{
						res->Update();
					}
				}
			}
		}
#endif

		// clone list to allow modification of original
		EntityVector copyList;
		EntityManager.GetEntityList( copyList );
		FOREACH(EntityVector, copyList, it)
		{
			BaseEntity* entity = *it;
            if (entity->IsDead())
            {
				// before entity deleted
				FinishDeathSignal sig;
				entity->Signal( sig );

				// plundered village?
				BuildingFacet* villa = entity->GetFacet<BuildingFacet>();
				if (villa != NULL)
				{
					m_landDirty = true; // update hidden map tiles
				}

                Router.RemoveEntity(entity);
				//entity is already deleted
            }
        }
    }
}

//-----------------------------------------------------------------------------
// Private Functions
//-----------------------------------------------------------------------------

