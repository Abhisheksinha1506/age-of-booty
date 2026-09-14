//-----------------------------------------------------------------------------
// Implements game lobby's MiniMapImage
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiMiniMapImage.h"
#include "Xui.h"
#include "Facets\BuildingFacet.h"
#include "Facets\ResourceFacet.h"
#include "World\World.h"
#include "XuiMapList.h"
#include "Modes\GameMode.h"
#include "Modes\PlayMode.h"
#include "Modes\MapEditorMode.h"
#include "Player\Team.h"

static GameEffect MiniMapEffect;

const int NUM_DIVISIONS = 8;
const int MAX_SUB_IMAGE = (NUM_DIVISIONS * NUM_DIVISIONS) - 1;
static float tile_scaleX = 1.42f;
static float tile_scaleY = 1.3f;

static float TownTileScale = 2.0f;
static float LairTileScale = 3.0f;

#define TO_MAP_INDEX(xx,yy) (xx + (yy)*mapWidth)

#define TOWN_WOOD_MAPINDEX 9
#define TOWN_RUM_MAPINDEX 10
#define TOWN_GOLD_MAPINDEX 11
#define CURSOR_MAPINDEX 6

extern bool IsPlayer(BaseEntity* entity);

//-----------------------------------------------------------------------------

struct MINI_MAP_VERTEX
{
	Vector2 position;
	Vector2 texCoord;
	Vector4 color;

	static D3DVERTEXELEMENT9* Elements()
	{
		static D3DVERTEXELEMENT9 decl[] = 
		{
			{ 0,  0, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0,  8, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
			{ 0, 16, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR,    0 },
			D3DDECL_END()
		};
		return decl;
	}

	static D3DVertexDeclaration* GetVertexDecl(D3DDevice* device)
	{
		static D3DVertexDeclaration* decl = NULL;
		if (decl == NULL)
		{
			D3DVERTEXELEMENT9* elems = Elements();
			if( FAILED( device->CreateVertexDeclaration( elems, &decl ) ) )
			{
				ASSERT(0);
			}
		}
		return decl;
	}
};

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiMiniMapImage::XuiMiniMapImage()
{
	m_mapId = MapId::Invalid;
	m_texture = NULL;
	m_vertexBuffer = NULL;
	m_indexBuffer = NULL;
	m_numQuads = 0;
	m_inGameMaxVerts = 0;
	m_inGameVertexBuffer = NULL;
	m_inGameIndexBuffer = NULL;
	m_inGameNumQuads = 0;
	m_oldWidth = 0.0f;
	m_oldHeight = 0.0f;
	m_cachedTownResourcesInvalid = true;
	m_dirty = false;
	m_specificMap = false;
}

XuiMiniMapImage::~XuiMiniMapImage()
{
	ReleaseBuffer();
}

//-----------------------------------------------------------------------------

HRESULT XuiMiniMapImage::OnInit(XUIMessageInit* pInitData, BOOL& bHandled)
{
	m_creatorId = Xui.GetCreator();

	SetInstance();

	if( m_texture == NULL )
	{
		m_texture = Global.GetResources().GetTexture( "MiniMapSprites" );
	}

	D3DDevice* device = Global.GetDevice();
	if(MINI_MAP_VERTEX::GetVertexDecl(device) == NULL)
	{
		ERROR( "Couldn't create Vertex Declaration" );
		return S_FALSE;
	}

	if ( MiniMapEffect.IsValid() == false )
	{
		if (!MiniMapEffect.Load("Shaders\\Sprites.bin"))
		{
			ERROR("MiniMap missing effect file!");
			return S_FALSE;
		}
	}

	return S_OK;
}

//-----------------------------------------------------------------------------

void XuiMiniMapImage::SetMapId(MapId mapId)
{
	m_specificMap = true;

	if (mapId != m_mapId)
	{
		m_mapId = mapId;
		ReleaseBuffer(); // force rebuild
	}

	m_cachedTownResources.clear();
	m_cachedTownResourcesInvalid = true;
}

//-----------------------------------------------------------------------------

void XuiMiniMapImage::ReleaseBuffer()
{
	if( m_vertexBuffer != NULL )
	{
		m_vertexBuffer->Release();
		m_vertexBuffer = NULL;
		m_numQuads = 0;
	}
	if ( m_indexBuffer != NULL )
	{
		m_indexBuffer->Release();
		m_indexBuffer = NULL;
	}

	ReleaseInGameBuffer();
}

//-----------------------------------------------------------------------------
void XuiMiniMapImage::ReleaseInGameBuffer()
{
	if( m_inGameVertexBuffer != NULL )
	{
		m_inGameVertexBuffer->Release();
		m_inGameVertexBuffer = NULL;
		m_inGameNumQuads = 0;
		m_inGameMaxVerts = 0;
	}

	if ( m_inGameIndexBuffer != NULL )
	{
		m_inGameIndexBuffer->Release();
		m_inGameIndexBuffer = NULL;
	}
}

//-----------------------------------------------------------------------------

struct SpaceInfo
{
	float Spacing;
	float StartX;
	float StartY;

	void Compute (HXUIOBJ hObj, int mapWidth, int mapHeight)
	{
		float rectWidth = 1;
		float rectHeight = 1;
        HRESULT hr = XuiElementGetBounds(hObj, &rectWidth, &rectHeight);
		ASSERT(hr == S_OK);

		static int padX = 8;
		static int padY = 8;

		float w = rectWidth - 2*padX;
		float h = rectHeight - 2*padY;

		float ax = (mapWidth+1) / w;
		float ay = (mapHeight+1.5f) / h;

		if (ax >= ay)
		{
			Spacing = 1/ax;
		}
		else
		{
			Spacing = 1/ay;
		}

		StartX = 0 + tile_scaleX * (padX + (Spacing * 0.5f));
		StartY = 0 + tile_scaleY * (padY + (Spacing * 0.5f));
		float EndX = StartX + Spacing * mapWidth;
		float EndY = StartY + Spacing * (0.5f + mapHeight);
		float x_empty_space = w-(EndX - StartX);
		float y_empty_space = h-(EndY - StartY);
		if (x_empty_space > y_empty_space)
		{
			StartX += ((x_empty_space - y_empty_space) * 0.5f);
		}
		else
		{
			StartY += ((y_empty_space - x_empty_space) * 0.5f);
		}
	}
};

//-----------------------------------------------------------------------------

void XuiMiniMapImage::RebuildMiniMap( const MapFile *input )
{
	if( m_mapId == MapId::Invalid && input == NULL )
	{
		return;
	}

	const MapFile *mapFile = NULL;
	if( input == NULL )
	{
		const MapInfo *mapInfo = MapManager.Find( m_mapId );
		if (mapInfo == NULL)
		{
			if( Game.EditorMode )
			{
				ERROR("Unable to locate MapInfo, did you delete this file?\n");
				return;
			}

			//if you are in the lobby try loading the global map
			mapInfo = MapManager.Find( World.Map.GetMapId() );
			if( mapInfo == NULL )
			{
				ERROR("Unable to locate MapInfo, did you delete this file?\n");
				return;
			}
		}
		mapFile = &mapInfo->GetMapFile();
	}
	else
	{
		mapFile = input;
	}

	bool inGame = false;
	GameMode* currentMode = Global.GetActiveMode();
	if( currentMode != NULL && currentMode->GetClassId() == PlayMode::StaticClassId() || Game.EditorMode )
	{
		inGame = true;
	}	

	int mapWidth = mapFile->m_header.Width();
	int mapHeight = mapFile->m_header.Height();

	ReleaseBuffer();

	D3DDevice *device = Global.GetDevice();
	int num_verts = mapWidth * mapHeight * 4;	// one quad (4 verts) per hex
    if( FAILED( device->CreateVertexBuffer( num_verts * sizeof(MINI_MAP_VERTEX),
											D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
											&m_vertexBuffer, NULL ) ) )
    {
		ERROR( "Failed to create Vertex Buffer" );
        return;
    }

	MINI_MAP_VERTEX *pVertices;
	if( FAILED(m_vertexBuffer->Lock( 0, num_verts * sizeof(MINI_MAP_VERTEX), (void**)&pVertices, 0 )) )
	{
		ERROR( "Failed to lock vertex buffer" );
		return;
	}

	m_numQuads = num_verts / 4;

	SpaceInfo space;
	space.Compute( m_hObj, mapWidth, mapHeight);

	float x_start = space.StartX;
	float y_start = space.StartY;
	float SPACING = space.Spacing;
	
	Vector2 pos_offset[] = { Vector2( 0 - SPACING * 0.5f * tile_scaleX, 0 - SPACING * 0.5f * tile_scaleY),
							 Vector2( 0 - SPACING * 0.5f * tile_scaleX, 0.5f * SPACING * tile_scaleY),
							 Vector2( 0.5f * SPACING * tile_scaleX, 0.5f * SPACING * tile_scaleY),
							 Vector2( 0.5f * SPACING * tile_scaleX, 0 - SPACING * 0.5f * tile_scaleY) };
	Vector2 uv_offset[] = { Vector2(0, 0),
							Vector2(0, 1.0f/NUM_DIVISIONS),
							Vector2(1.0f/NUM_DIVISIONS, 1.0f/NUM_DIVISIONS),
							Vector2(1.0f/NUM_DIVISIONS, 0) };

	Vector2 imageUV[ MAX_SUB_IMAGE ];
	for (int i=0; i<MAX_SUB_IMAGE; ++i)
	{
		float u = (i % NUM_DIVISIONS) / (float)NUM_DIVISIONS;
		float v = (i / NUM_DIVISIONS) / (float)NUM_DIVISIONS;
		imageUV[ i ] = Vector2(u,v);
	}

	byte tile2Image[ MAX_TILES ];
	byte tileScaleSetting[ Map::MAX_COORDINATE * Map::MAX_COORDINATE ];
	byte tileLayerSetting[ Map::MAX_COORDINATE * Map::MAX_COORDINATE ];
	byte waterMarkers[ Map::MAX_COORDINATE * Map::MAX_COORDINATE ];
	ZeroMemory(tile2Image, sizeof(tile2Image));
	ZeroMemory(tileScaleSetting, sizeof(tileScaleSetting));
	ZeroMemory(tileLayerSetting, sizeof(tileLayerSetting));
	ZeroMemory(waterMarkers, sizeof(waterMarkers));
	std::vector<Tile*> tileList;
	Tileset.GetTiles(tileList);
	for (unsigned i=0; i<tileList.size(); ++i)
	{
		int image = tileList[i]->m_miniMapIndex;
		if( image > MAX_SUB_IMAGE )
		{
			ERROR( "Image index out of range!" );
			image = MAX_SUB_IMAGE;
		}
		tile2Image[i] = image;
	}

	int lairImage = Tileset.FindTile(Tile::BASE)->m_miniMapIndex;
	int townImage = Tileset.FindTile(Tile::TOWN)->m_miniMapIndex;

	byte townMap[ Map::MAX_COORDINATE * Map::MAX_COORDINATE ];
	ASSERT( mapWidth <= Map::MAX_COORDINATE );
	ASSERT( mapHeight <= Map::MAX_COORDINATE );
	ZeroMemory(townMap, mapWidth*mapHeight);

	for (unsigned i=0; i<mapFile->m_townList.size(); ++i)
	{
		const MapTown& town = mapFile->m_townList[i];

		Point townPt( town.m_posX, town.m_posY );
		int mapIndex = TO_MAP_INDEX(town.m_posX,town.m_posY);
		townMap[ mapIndex ] = townImage;

		tileScaleSetting[ mapIndex ] = 1;
		tileLayerSetting[ mapIndex ] = 1;
		//mark the water arround us as unusable as water...
		waterMarkers[ mapIndex ] = 2;

		//now we need to find any adjacent resources and higlight them
		
		if( !inGame )
		{
			ForEachHexDirection(dir)
			{
				Point pt = Hex::Add(townPt, dir);
				if(pt.X >= 0 && pt.X < mapWidth && pt.Y >= 0 && pt.Y < mapHeight )
				{
					int resIndex = TO_MAP_INDEX(pt.X,pt.Y);
					const MapToken& spot = mapFile->m_tileList[ resIndex ];
					switch( tileList[spot.m_tile]->m_resourceType )
					{
					case ResourceType::Gold:
						{
							tileLayerSetting[ resIndex ] = 2;
							townMap[ resIndex ] = TOWN_GOLD_MAPINDEX;
						}
						break;
					case ResourceType::Rum:
						{
							tileLayerSetting[ resIndex ] = 2;
							townMap[ resIndex ] = TOWN_RUM_MAPINDEX;
						}
						break;
					case ResourceType::Wood:
						{
							tileLayerSetting[ resIndex ] = 2;
							townMap[ resIndex ] = TOWN_WOOD_MAPINDEX;
						}
						break;
					}
				}
			}
		}
	}
	for (unsigned i=0; i<mapFile->m_lairList.size(); ++i)
	{
		const MapLair& bldg = mapFile->m_lairList[i];

		Point centerPt( bldg.m_posX, bldg.m_posY );
		int mapIndex = TO_MAP_INDEX(bldg.m_posX,bldg.m_posY);
		townMap[ mapIndex ] = lairImage;
		
		tileScaleSetting[ mapIndex ] = 2;
		tileLayerSetting[ mapIndex ] = 1;

		//mark the water arround us as unusable as water...
		waterMarkers[ mapIndex ] = 2;
		
		ForEachHexDirection( dir )
		{
			Point pt = Hex::Add( centerPt, dir);
			if(pt.X >= 0 && pt.X < mapWidth && pt.Y >= 0 && pt.Y < mapHeight )
			{
				int testIndex = TO_MAP_INDEX(pt.X,pt.Y);
				waterMarkers[ testIndex ] = 2;
			}
		}
	}

	//we need to erase resources that are more than 2 grid squares away from water.
	// first mark the water adjacent tiles
	for( int x = 0; x < mapWidth; x++ )
	{
		for( int y = 0; y < mapHeight; y++ )
		{
			unsigned mapIndex = TO_MAP_INDEX(x,y);
			if( waterMarkers[ mapIndex ] != 2 )
			{
				const MapToken& spot = mapFile->m_tileList[ mapIndex ];
				if( tileList[spot.m_tile]->IsWater() )
				{
					waterMarkers[mapIndex] = 1;
				}
				else
				{
					Point centerPt( x, y );
					ForEachHexDirection(dir)
					{
						Point pt = Hex::Add(centerPt, dir);
						if(pt.X >= 0 && pt.X < mapWidth && pt.Y >= 0 && pt.Y < mapHeight )
						{
							int testIndex = TO_MAP_INDEX(pt.X,pt.Y);
							const MapToken& spot = mapFile->m_tileList[ testIndex ];
							if( tileList[spot.m_tile]->IsWater() && waterMarkers[ testIndex ] != 2)
							{
								waterMarkers[mapIndex] = 1;
								break; //ForEachHexDirection
							}
						}
					}
				}
			}
		}
	}
	//we now have a map marked with where the water and water adjacent tiles are
	for( int x = 0; x < mapWidth; x++ )
	{
		for( int y = 0; y < mapHeight; y++ )
		{
			unsigned mapIndex = TO_MAP_INDEX(x,y);
			unsigned sub_image = townMap[ mapIndex ];
			if (sub_image == 0) // no building? or marked resource
			{
				const MapToken& spot = mapFile->m_tileList[ mapIndex ];
				if( tileList[spot.m_tile]->m_resourceType != ResourceType::None )
				{
					//ok we have found a wild resource. Is it in range of a town.
					Point centerPt( x, y );
					bool bWaterFound = false;
					ForEachHexDirection(dir)
					{
						Point pt = Hex::Add(centerPt, dir);
						if(pt.X >= 0 && pt.X < mapWidth && pt.Y >= 0 && pt.Y < mapHeight )
						{
							int testIndex = TO_MAP_INDEX(pt.X,pt.Y);
							if( waterMarkers[ testIndex ] == 1 )
							{
								bWaterFound = true;
								break;//ForEachHexDirection
							}
						}
					}
					if( !bWaterFound )
					{
						townMap[mapIndex] = 255;//force to normal land
					}
				}
			}
		}
	}

	const Vector4 white(1,1,1,1);

	int vindex = 0;
	for( byte layerIndex = 0; layerIndex < 3; ++layerIndex )
	{
		for( int x = 0; x < mapWidth; x++ )
		{
			for( int y = 0; y < mapHeight; y++ )
			{
				unsigned mapIndex = TO_MAP_INDEX(x,y);
				if( tileLayerSetting[ mapIndex ] == layerIndex )
				{
					unsigned sub_image = townMap[ mapIndex ];
					if (sub_image == 0) // no building?
					{
						const MapToken& spot = mapFile->m_tileList[ mapIndex ];
						sub_image = tile2Image[ spot.m_tile ];
					}
					else if ( sub_image == 255 )
					{
						//force it to land
						sub_image = 0;
					}
					Vector2 base_pos = Vector2( x_start + x * SPACING, y_start + y * SPACING );
					base_pos.y += (x & 1) ? (SPACING * 0.5f) : 0.0f;

					const Vector2& base_uv = imageUV[ sub_image ];

					float scale = 1.0f;
					if( tileScaleSetting[ mapIndex ] == 1 )
					{
						scale = TownTileScale;
					}
					else if( tileScaleSetting[ mapIndex ] == 2 )
					{
						scale = LairTileScale;
					}

					// build Quad vertices
					for( int i = 0; i < 4; i++ )
					{
						MINI_MAP_VERTEX* vert = &pVertices[ vindex ];
						vert->position = base_pos + ( pos_offset[i] * scale );
						vert->texCoord = base_uv + uv_offset[i];
						vert->color = white;
						vindex++;
					}
				}
			}
		}
	}
	ASSERT( vindex == num_verts );

	m_vertexBuffer->Unlock();

	device->CreateIndexBuffer( m_numQuads * 6 * sizeof(short), D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_MANAGED, &m_indexBuffer, NULL );
	if ( m_indexBuffer )
	{
		unsigned short * indexData = NULL;

		m_indexBuffer->Lock( 0, 0, (void **) &indexData, 0 );

		unsigned short index = 0;

		unsigned short * idxPtr = indexData;
		for ( int i = 0; i < m_numQuads; i++ )
		{
			idxPtr[0] = index+0;
			idxPtr[1] = index+1;
			idxPtr[2] = index+2;
			idxPtr[3] = index+0;
			idxPtr[4] = index+2;
			idxPtr[5] = index+3;

			idxPtr += 6;
			index += 4;
		}

		m_indexBuffer->Unlock();
	}
	m_dirty = false;
}

void XuiMiniMapImage::RebuildInGameOverlay( const MapFile *mapFile )
{
	if( m_mapId == MapId::Invalid && !Game.EditorMode )
	{
		return;
	}

	const MapInfo* mapInfo = MapManager.Find( m_mapId );
	if ( mapInfo == NULL && mapFile == NULL )
	{
		return;
	}

	if( mapFile == NULL )
	{
		mapFile = &(mapInfo->GetMapFile());
	}
	
	int mapWidth = mapFile->m_header.Width();
	int mapHeight = mapFile->m_header.Height();

	SpaceInfo space;
	space.Compute( m_hObj, mapWidth, mapHeight);

	float x_start = space.StartX;
	float y_start = space.StartY;
	float SPACING = space.Spacing;

	//Special case: in map editor mode only the playerCursorHex gets drawn
	//all other information is left to none.
	Team::TeamInfo* playerTeam = NULL;
	Point playerHex = Point::Invalid;
	Point playerCursorHex = Point::Invalid;
	bool playerUnderAttack = false;
	if( m_creatorId != PlayerId::Invalid )
	{
		Player* foundPlayer = PlayerManager.FindPlayer( m_creatorId );
		if( foundPlayer != NULL )
		{
			playerHex = foundPlayer->GetHexPosition();
			playerTeam = Team::GetTeamInfo( foundPlayer->GetTeam() );
			playerUnderAttack = foundPlayer->GetCombatFacet()->IsFighting();
			playerCursorHex = foundPlayer->GetCursorHexPosition();
		}
	}
	else if( Game.EditorMode )
	{
		playerCursorHex = MapEditorMode::Instance->GetCursorHexPos();
	}

	std::vector<OverlayTile> tilesToDraw;

	// Don't draw team icons in map editor
	if (!Game.EditorMode)
	{
		BuildingList& buildingList = EntityManager.GetBuildings();
		FOREACH(BuildingList, buildingList, itF)
		{
			BuildingFacet* pBuilding = *itF;
			CombatFacet* pBuildingCombat = pBuilding->GetParent()->GetFacet<CombatFacet>();

			TeamId teamId = pBuildingCombat->GetTeam();
			Team::TeamInfo* teamInfo = Team::GetTeamInfo(teamId);

			Point buildingPoint = pBuilding->GetParent()->GetHexPosition();

			OverlayTile tile;

			bool validTile = true;
			switch(pBuilding->GetShape())
			{
			case BuildingFacet::ShapeEnum::Town:
				{
					EntityVector enemies;
					EntityManager.FindEnemiesInRange(enemies, buildingPoint, 1, teamId);
					bool buildingUnderAttack = false;
					FOREACH( EntityVector, enemies, it )
					{
						BaseEntity* ent = *it;
						if( IsPlayer( ent ) )
						{
							buildingUnderAttack = true;
							break;
						}
					}

					if( teamInfo != NULL )
					{
						if( pBuildingCombat != NULL && buildingUnderAttack )
						{
							tile.imageIndex = teamInfo->m_townUnderAttackMiniMapIndex;
						}
						else
						{
							tile.imageIndex = teamInfo->m_townMiniMapIndex;
						}				
					}
					else
					{
						if( pBuildingCombat != NULL && buildingUnderAttack )
						{
							tile.imageIndex = 4;
						}
						else
						{
							tile.imageIndex = 3;
						}
					}

					tile.scale = TownTileScale;

					break;
				}
			case BuildingFacet::ShapeEnum::PirateBase:
				if( teamInfo != NULL )
				{
					tile.imageIndex = teamInfo->m_lairMiniMapIndex;			
				}
				else
				{
					tile.imageIndex = 5;
				}

				tile.scale = LairTileScale;

				break;

			default:
				validTile = false;
				break;
			}

			tile.position = Vector2( x_start + buildingPoint.X * SPACING, y_start + buildingPoint.Y * SPACING );
			tile.position.y += (buildingPoint.X & 1) ? (SPACING * 0.5f) : 0.0f;

			if( validTile )
			{
				tilesToDraw.push_back(tile);
			}
		}
	}

	if( m_cachedTownResourcesInvalid )
	{
		RebuildCachedTownResources();
	}

	unsigned num_verts = tilesToDraw.size() * 4;
	num_verts += ( m_cachedTownResources.size() * 4 );

	// tile for the current player and the current players cursor are done separately
	// because in Map Editor mode, we want to draw the cursor but not the player.
	if(	playerTeam != NULL && playerHex != Point::Invalid )
	{
		num_verts += 4;
	}
	if( playerCursorHex != Point::Invalid )
	{
		num_verts += 4;
	}

	if (num_verts > 0)
	{
		D3DDevice *device = Global.GetDevice();

		if (m_inGameVertexBuffer == NULL || num_verts > m_inGameMaxVerts)
		{
			ReleaseInGameBuffer();

			if( FAILED( device->CreateVertexBuffer( num_verts * sizeof(MINI_MAP_VERTEX),
												D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
												&m_inGameVertexBuffer, NULL ) ) )
			{
				ERROR( "Failed to create Vertex Buffer" );
				return;
			}

			m_inGameMaxVerts = num_verts;
		}

		MINI_MAP_VERTEX *pVertices;
		if( FAILED(m_inGameVertexBuffer->Lock( 0, num_verts * sizeof(MINI_MAP_VERTEX), (void**)&pVertices, 0 )) )
		{
			ERROR( "Failed to lock vertex buffer" );
			return;
		}

		const int MAX_SUB_IMAGE = (NUM_DIVISIONS * NUM_DIVISIONS) - 1;

		Vector2 pos_offset[] = { Vector2( 0 - SPACING * 0.5f * tile_scaleX, 0 - SPACING * 0.5f * tile_scaleY),
								Vector2( 0 - SPACING * 0.5f * tile_scaleX, 0.5f * SPACING * tile_scaleY),
								Vector2( 0.5f * SPACING * tile_scaleX, 0.5f * SPACING * tile_scaleY),
								Vector2( 0.5f * SPACING * tile_scaleX, 0 - SPACING * 0.5f * tile_scaleY) };

		Vector2 uv_offset[] = { Vector2(0, 0),
								Vector2(0, 1.0f/NUM_DIVISIONS),
								Vector2(1.0f/NUM_DIVISIONS, 1.0f/NUM_DIVISIONS),
								Vector2(1.0f/NUM_DIVISIONS, 0) };

		Vector2 imageUV[ MAX_SUB_IMAGE ];
		for (int i=0; i<MAX_SUB_IMAGE; ++i)
		{
			float u = (i % NUM_DIVISIONS) / (float)NUM_DIVISIONS;
			float v = (i / NUM_DIVISIONS) / (float)NUM_DIVISIONS;
			imageUV[ i ] = Vector2(u,v);
		}

		const Vector4 white(1,1,1,1);

		int vindex = 0;
		unsigned int i = 0;
		///*
		for( i = 0; i < tilesToDraw.size(); ++i )
		{
			const Vector2& base_uv = imageUV[ tilesToDraw[i].imageIndex ];

			for( int j = 0; j < 4; j++ )
			{
				MINI_MAP_VERTEX* vert = &pVertices[ vindex ];
				vert->position = tilesToDraw[i].position + ( pos_offset[j] * tilesToDraw[i].scale );
				vert->texCoord = base_uv + uv_offset[j];
				vert->color = white;
				++vindex;
			}
		}
		//*/
		///*
		for( i = 0; i < m_cachedTownResources.size(); ++i )
		{
			const Vector2& base_uv = imageUV[ m_cachedTownResources[i].imageIndex ];

			for( int j = 0; j < 4; j++ )
			{
				MINI_MAP_VERTEX* vert = &pVertices[ vindex ];
				vert->position = m_cachedTownResources[i].position + ( pos_offset[j] * m_cachedTownResources[i].scale );
				vert->texCoord = base_uv + uv_offset[j];
				vert->color = white;
				++vindex;
			}
		}
		//*/
		//if we are in MapEditorMode we only want to draw the player cursor, not the
		//player position (since there is none).  
		if(	playerTeam != NULL && playerHex != Point::Invalid )
		{
			// add the players ship to the render list
			OverlayTile playerTile;
			if( playerUnderAttack )
			{
				playerTile.imageIndex = playerTeam->m_shipUnderAttackMiniMapIndex;
			}
			else
			{
				playerTile.imageIndex = playerTeam->m_shipMiniMapIndex;
			}
			playerTile.scale = 1.0;
			playerTile.position = Vector2( x_start + playerHex.X * SPACING, y_start + playerHex.Y * SPACING );
			playerTile.position.y += (playerHex.X & 1) ? (SPACING * 0.5f) : 0.0f;

			const Vector2& base_uv_player = imageUV[ playerTile.imageIndex ];

			for( int j = 0; j < 4; j++ )
			{
				MINI_MAP_VERTEX* vert = &pVertices[ vindex ];
				vert->position = playerTile.position + ( pos_offset[j] * playerTile.scale );
				vert->texCoord = base_uv_player + uv_offset[j];
				vert->color = white;
				++vindex;
			}
		}
		if( playerCursorHex != Point::Invalid )
		{
			// add the players cursor to the render list
			OverlayTile playerCursorTile;
			playerCursorTile.imageIndex = CURSOR_MAPINDEX;
			playerCursorTile.scale = 1.0;
			playerCursorTile.position = Vector2( x_start + playerCursorHex.X * SPACING, y_start + playerCursorHex.Y * SPACING );
			playerCursorTile.position.y += (playerCursorHex.X & 1) ? (SPACING * 0.5f) : 0.0f;

			const Vector2& base_uv_cursor = imageUV[ playerCursorTile.imageIndex ];

			for( int j = 0; j < 4; j++ )
			{
				MINI_MAP_VERTEX* vert = &pVertices[ vindex ];
				vert->position = playerCursorTile.position + ( pos_offset[j] * playerCursorTile.scale );
				vert->texCoord = base_uv_cursor + uv_offset[j];
				vert->color = white;
				++vindex;
			}
		}

		m_inGameNumQuads = num_verts / 4;
		m_inGameVertexBuffer->Unlock();


		if ( m_inGameIndexBuffer == NULL )
		{
			device->CreateIndexBuffer( m_inGameNumQuads * 6 * sizeof(short), D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_MANAGED, &m_inGameIndexBuffer, NULL );
			
			if ( m_inGameIndexBuffer )
			{
				unsigned short * indexData = NULL;

				m_inGameIndexBuffer->Lock( 0, 0, (void **) &indexData, 0 );

				unsigned short index = 0;

				unsigned short * idxPtr = indexData;
				for ( int i = 0; i < m_inGameNumQuads; i++ )
				{
					idxPtr[0] = index+0;
					idxPtr[1] = index+1;
					idxPtr[2] = index+2;
					idxPtr[3] = index+0;
					idxPtr[4] = index+2;
					idxPtr[5] = index+3;

					idxPtr += 6;
					index += 4;
				}

				m_inGameIndexBuffer->Unlock();
			}
		}
	}
}

void XuiMiniMapImage::RebuildCachedTownResources()
{
	if( m_mapId == MapId::Invalid )
	{
		return;
	}

	const MapInfo* mapInfo = MapManager.Find( m_mapId );
	if ( mapInfo == NULL )
	{
		return;
	}

	const MapFile &mapFile = mapInfo->GetMapFile();
	
	int mapWidth = mapFile.m_header.Width();
	int mapHeight = mapFile.m_header.Height();

	SpaceInfo space;
	space.Compute( m_hObj, mapWidth, mapHeight);

	float x_start = space.StartX;
	float y_start = space.StartY;
	float SPACING = space.Spacing;

	BuildingList& buildingList = EntityManager.GetBuildings();
	FOREACH(BuildingList, buildingList, itF)
	{
		BuildingFacet* pBuilding = *itF;

		switch(pBuilding->GetShape())
		{
		case BuildingFacet::ShapeEnum::Town:
			{
				std::vector<ResourceFacet*> townResources;
				pBuilding->GetResources(townResources);
				for(unsigned int i = 0; i < townResources.size(); ++i)
				{
					if( 0 < townResources[i]->GetNumWorkers() )
					{
						Point resourcePoint = townResources[i]->GetParent()->GetHexPosition();

						OverlayTile tile;
						
						switch(townResources[i]->GetResourceType())
						{
						case ResourceTypeEnum::Gold:
							tile.imageIndex = TOWN_GOLD_MAPINDEX;	
							break;

						case ResourceTypeEnum::Rum:
							tile.imageIndex = TOWN_RUM_MAPINDEX;	
							break;

						case ResourceTypeEnum::Wood:
							tile.imageIndex = TOWN_WOOD_MAPINDEX;	
							break;
						}		
						
						tile.scale = 1.0;

						tile.position = Vector2( x_start + resourcePoint.X * SPACING, y_start + resourcePoint.Y * SPACING );
						tile.position.y += (resourcePoint.X & 1) ? (SPACING * 0.5f) : 0.0f;

						m_cachedTownResources.push_back(tile);
					}
				}
			}
			break;
		}
	}

	m_cachedTownResourcesInvalid = false;
}

//-----------------------------------------------------------------------------

struct RenderMiniMap : public IRenderable
{
	void Render()
	{
		D3DDevice *device = Global.GetDevice();

	//XXX TODO: gotta correct for VP in shader...
//		device->SetRenderState( D3DRS_VIEWPORTENABLE, false);

	// correct for VP in shader
		D3DVIEWPORT9 vp;
		device->GetViewport( &vp );

		FLOAT vpDim[4] = { vp.Width, vp.Height, 0.0f, 0.0f };
		//device->SetVertexShaderConstantF( 3, vpDim, 1 );
		MiniMapEffect.SetVectorByName( "xViewportDim", vpDim );

		device->SetTexture( 0, m_xmmi->m_texture );

		D3DVertexDeclaration* vertexDecl = MINI_MAP_VERTEX::GetVertexDecl( device );
		device->SetVertexDeclaration( vertexDecl );
		device->SetStreamSource( 0, m_xmmi->m_vertexBuffer, 0, sizeof(MINI_MAP_VERTEX) );
		device->SetIndices( m_xmmi->m_indexBuffer );

//		device->DrawPrimitive( D3DPT_QUADLIST, 0, m_xmmi->m_numQuads );
		device->DrawIndexedPrimitive( D3DPT_TRIANGLELIST, 0, 0, m_xmmi->m_numQuads*4, 0, m_xmmi->m_numQuads*2 );

		if( ( m_xmmi->m_inGameVertexBuffer != NULL ) && ( 0 < m_xmmi->m_inGameNumQuads ) )
		{
			device->SetStreamSource( 0, m_xmmi->m_inGameVertexBuffer, 0, sizeof(MINI_MAP_VERTEX) );
			device->DrawIndexedPrimitive( D3DPT_TRIANGLELIST, 0, 0, m_xmmi->m_inGameNumQuads*4, 0, m_xmmi->m_inGameNumQuads*2 );
//			device->DrawPrimitive( D3DPT_QUADLIST, 0, m_xmmi->m_inGameNumQuads );
		}

		device->SetTexture( 0, NULL );
		device->SetStreamSource( 0, NULL, 0, 0 );
		device->SetIndices( NULL );
	}

	RenderMiniMap( XuiMiniMapImage* xmm )
	{
		m_xmmi = xmm;
	}

	XuiMiniMapImage *m_xmmi;
};

//-----------------------------------------------------------------------------

HRESULT XuiMiniMapImage::OnRender(XUIMessageRender* data, BOOL& resultHandled)
{
	resultHandled = true; // Always handled

	MapFile mapFile;
	if( m_mapId == MapId::Invalid )
	{
		// specific flag is set by ChooseMap otherwise InGameMiniMap draws world
		if (m_specificMap)
		{
			return S_OK; // don't draw anything when no map selected in ChooseMap menu
		}

		// If map in editor is not saved there is no MapId or file available.
		if( Game.EditorMode)
		{
			const WCHAR* name = MapEditorMode::Instance->GetMapName();
			if( !World.Map.WriteMapFile(name,mapFile) )
			{
				return S_OK;
			}
		}
		else // try and draw current map
		{
			MapId map = World.Map.GetMapId();
			if( map == MapId::Invalid )
			{
				return S_OK; // draw nothing
			}
			SetMapId(map);
		}
	}

	// If size changed from last time we drew the minimap, invalidate cached work
	float new_width = 0.0f;
	float new_height = 0.0f;
	XuiElementGetBounds(m_hObj, &new_width, &new_height);
	if ((new_width != m_oldWidth) || (new_height != m_oldHeight))
	{
		m_oldWidth = new_width;
		m_oldHeight = new_height;
		m_dirty = true;
		m_cachedTownResources.clear();
		m_cachedTownResourcesInvalid = true;
	}

	MapFile *input = NULL;
	if( mapFile.m_header.Height() > 0 )
	{
		input = &mapFile;
	}
	if (m_vertexBuffer == NULL || m_dirty )
	{
		TickTimer timer;
		timer.Start();
		RebuildMiniMap( input );		// MiniMap is out of date...
		timer.Stop("RebuildMiniMap");
	}

	bool buildInGameOverlay = false;
	GameMode* currentMode = Global.GetActiveMode();
	if( currentMode != NULL && currentMode->GetClassId() == PlayMode::StaticClassId() )
	{
		buildInGameOverlay = true;
	}
	else if( Game.EditorMode )
	{
		bool isLocked = MapEditorMode::Instance->IsMenuActive();
		if( !isLocked )
		{
			buildInGameOverlay = true;		
		}
	}


	if( buildInGameOverlay )
	{
		RebuildInGameOverlay( input );
	}
	

	HXUIOBJ hObj = GetBase();

	if( m_numQuads != 0 )
	{
		D3DXMATRIX xui_xform;
		XuiElementGetFullXForm( hObj, &xui_xform );
		D3DXMATRIX scale;
		D3DXMatrixScaling( &scale, Xui.GetXuiToScreenScalerX(), Xui.GetXuiToScreenScalerY(), 1.0f );
		D3DXMATRIX xform;
		D3DXMatrixMultiply(&xform, &xui_xform, &scale);
		Matrix mat(xform);

		D3DDevice *device = Global.GetDevice();
		D3DVIEWPORT9 vp;
		device->GetViewport( &vp );

		// this block offsets the minimap image based on the resolution
		// 1280 and 720 are used because the XUI elements are built in this
		// virtual resolution
		// multiply by 0.5f to center the offset for resolutions other than 1280 x 720
		Vector4 trans = mat.GetTranslation();
		trans.x = xui_xform._41 + (( vp.Width - 1280.0f ) * 0.5f );
		trans.y = xui_xform._42 + (( vp.Height - 720.0f ) * 0.5f );
		mat.SetTranslation( trans );

		MiniMapEffect.SetMatrixByName("xWorld", &mat);

		RenderMiniMap job( this );
		MiniMapEffect.Render(&job, 0 /*XXX FXL_RESTORE_DEFAULT_STATE */);
	}

	HRESULT hr = XuiRenderRestoreState( Xui.GetContext() );
	assert(hr == 0);

	return S_OK; // we always handle rendering the minimap
}
