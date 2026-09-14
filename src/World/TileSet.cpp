#include "stdafx.h"
#include "Tileset.h"
#include "Map.h"
#include <string>
#include "Util\Parse.h"
#include "Util\FilePreloader.h"
#include "UI\StringTable.h"

#include "Facets\CargoFacet.h"
#include "Facets\FrigateFacet.h"
#include "Facets\FloatingFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\MovementFacet.h"
#include "Facets\PathFindFacet.h"
#include "Facets\ResourceFacet.h"
#include "Facets\ShopGood.h"
#include "Player\AICharacter.h"
#include "Facets\AIFacet.h"
#include "Player\AITactics.h"
#include "Facets\BombFacet.h"
#include "Facets\RenderableFacet.h"
#include "Facets\RepairYardFacet.h"
#include "Facets\WanderFacet.h"
#include "Facets\WhirlpoolFacet.h"

#include "Building.h" // Frigate_SignalHandler

inline byte ToByte (int num)
{
	ASSERT(num >= 0 && num <= 255);
	return (byte)num;
}

//-----------------------------------------------------------------------------
// Globals
//-----------------------------------------------------------------------------

TilesetClass Tileset;

typedef std::map<byte,Tile*> TileList;
TileList Tiles;

//-----------------------------------------------------------------------------
// Generic Entity (ie. crate)
//-----------------------------------------------------------------------------

void Entity_SignalHandler( class SignalHandler* self, BaseSignal& sig )
{
	BaseEntity* entity = static_cast<BaseEntity*>(self);
	ClassId msg = sig.GetClassId();
	if (msg == Signal::BeginSink::StaticClassId())
	{
		FloatingFacet *facet = entity->GetFacet<FloatingFacet>();
		if( facet != NULL )
		{
			Signal::BeginSink& sink = (Signal::BeginSink&)sig;
			facet->Sink( sink.Style );
			//Audio.Instance.PlayCue3d(AudioCue::CrateSinking, entity->GetWorldPosition());
		}
	}
	else if (msg == Signal::EndSink::StaticClassId())
	{
        if (Network.IsServer())
        {
			Signal::EndSink& sink = (Signal::EndSink&)sig;
			if (sink.Style == SinkType::Whirl)
			{
				Point dest = WhirlpoolFacet::GetTeleportDestination( entity );
				Router.Teleport( entity, dest );
				Router.UnsinkShip( entity );
			}
			else
			{
				entity->SetDead();
			}
        }
	}
}

//-----------------------------------------------------------------------------

Tile::~Tile(void)
{
	ModelXList::iterator it = m_models.begin();
	for ( ; it != m_models.end(); ++it )
	{
		delete *it;
	}
	m_models.clear();
}

//-----------------------------------------------------------------------------


TilesetClass::~TilesetClass(void)
{
	if ( !Tiles.empty() )
	{
		FOREACH(TileList, Tiles, it)
		{
			Tile * desc = it->second;
			delete desc;
		}
		Tiles.clear();
	}
}

void TilesetClass::GetTiles(std::vector<Tile*>& result)
{
	result.clear();
	FOREACH(TileList, Tiles, it)
	{
		Tile* desc = it->second;
		result.push_back( desc );
	}
}

Tile* TilesetClass::FindTile(const char* id)
{
	FOREACH(TileList, Tiles, it)
	{
		Tile* tile = it->second;
		if (stricmp(tile->m_id.c_str(),id) == 0)
		{
			return tile;
		}
	}
	return NULL;
}

Tile* TilesetClass::FindTile(Tile::TileType type)
{
	// Todo: there can be multiple choices due to downloadable content
	// so pick a random one... or there may be a map Theme to guide selection?
	FOREACH(TileList, Tiles, it)
	{
		Tile* tile = it->second;
		if (tile->GetType() == type)
		{
			return tile;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

std::vector<std::wstring> m_townNames;	// TODO: Localization?

void BuildTownNames()
{
	const int MaxTowns = 64; // Todo?
	char temp[128];
	for (int i=1; i<MaxTowns; i++)
	{
		sprintf(temp, "Town%02d", i);
		const WCHAR* str = StringTable::LookupId(temp,true); // ignores warning
		if (str == NULL)
		{
			break;
		}
		m_townNames.push_back( str );
	}
}

unsigned GetNumTownNames()
{
	if( m_townNames.size() == 0 )
	{
		BuildTownNames();
	}
	return m_townNames.size();
}

const wchar_t* GetTownName( unsigned index )
{
	if( m_townNames.size() == 0 )
	{
		BuildTownNames();	
	}
	// TODO: allow user-defined names to be store in Map via editor?
	if (index < m_townNames.size())
	{
		return m_townNames[index].c_str();
	}
	return StringTable::Lookup(IDS_UNKNOWN);
}

const wchar_t* GetTownName( EntityId id )
{
	unsigned index = (unsigned)(id.Id - BLDG_BASE) % 20;
	return GetTownName( index );
}

//-----------------------------------------------------------------------------

unsigned GetFacetBit(const char* arg)
{
    if (stricmp(arg,"BuildingFacet")==0)
    {
        return Tile::FB_BUILDING;
    }
    else if (stricmp(arg,"CombatFacet")==0)
    {
        return Tile::FB_COMBAT;
    }
    else if (stricmp(arg,"FrigateFacet")==0)
    {
        return Tile::FB_FRIGATE;
    }
    else if (stricmp(arg,"BombFacet")==0)
    {
        return Tile::FB_BOMB;
    }
    else if (stricmp(arg,"WhirlpoolFacet")==0)
    {
        return Tile::FB_WHIRLPOOL;
    }
    else if (stricmp(arg,"WanderFacet")==0)
    {
        return Tile::FB_WANDER;
    }
    else if (stricmp(arg,"FloatingFacet")==0)
    {
        return Tile::FB_FLOATING;
    }
    else if (stricmp(arg,"MovementFacet")==0)
    {
        return Tile::FB_MOVEMENT;
    }
    else if (stricmp(arg,"PathFindFacet")==0)
    {
        return Tile::FB_PATHFIND;
    }
    else if (stricmp(arg,"ResourceFacet")==0)
    {
        return Tile::FB_RESOURCE;
    }
    else if (stricmp(arg,"CargoFacet")==0)
    {
        return Tile::FB_CARGO;
    }
    else if (stricmp(arg,"RepairYardFacet")==0)
    {
        return Tile::FB_REPAIR;
    }
    else if (stricmp(arg,"AIFacet")==0)
    {
        return Tile::FB_AI;
    }
	else
	{
		ERROR("Invalid facet type = %s", arg);
	}
	return 0;
}

//-----------------------------------------------------------------------------

unsigned ToHexBit(const char* arg)
{
	// Note: compatible with Hex::DirectionEnum (except Center bit)
	const char* keys[] = { "N", "NW", "SW", "S", "SE", "NE", "", "Center" };
	unsigned bit = 1;
	for (int i=0; i<countof(keys); ++i)
	{
		if (stricmp(arg,keys[i])==0)
		{
			return bit;
		}
		bit <<= 1;
	}
	if (strcmp(arg,"0") != 0)
	{
		ERROR("Invalid HexBit name = %s\n", arg);
	}
	return 0;
}

//-----------------------------------------------------------------------------

Tile::TileType ToTileType(const char* arg)
{
	Tile::TileType type = Tile::NONE;

	if (stricmp(arg,"Water")==0)
	{
		type = Tile::WATER;
	}
	else if (stricmp(arg,"Village")==0)
	{
		type = Tile::VILLAGE;
	}
	else if (stricmp(arg,"Town")==0)
	{
		type = Tile::TOWN;
	}
	else if (stricmp(arg,"Base")==0)
	{
		type = Tile::BASE;
	}
	else if (stricmp(arg,"Frigate")==0)
	{
		type = Tile::FRIGATE;
	}
	else if (stricmp(arg,"Whirlpool")==0)
	{
		type = Tile::WHIRLPOOL;
	}
	else if (stricmp(arg,"Bomb")==0)
	{
		type = Tile::BOMB;
	}
	else if (stricmp(arg,"Crate")==0)
	{
		type = Tile::CRATE;
	}
	else if (stricmp(arg,"Worker")==0)
	{
		type = Tile::WORKER;
	}
	else if (stricmp(arg,"Player")==0)
	{
		type = Tile::PLAYER;
	}
	else
	{
		ERROR("Invalid Tile type = %s\n",arg);
	}
	return type;
}

//-----------------------------------------------------------------------------

void TilesetClass::Load()
{
	TickTimer ticker;
	ticker.Start();

	Arrow.Load( "Arrow_Dagger" );
	Hammer.Load( "Arrow_Hammer" );

	PreloadedFile file( TILESET_TXT_FILE );
	if( file.IsLoaded() )
	{
		//Todo: auto-count?
		//byte tileIndex = 0;

		int numTiles = 0;
		Tile* desc = NULL;

		char buffer[256];
		while( file.fgets(buffer,sizeof(buffer)) )
		{
			char line[256];
			StripWhitespace(line,sizeof(line),buffer);

			if (line[0])
			{
				if (line[0] == '/' && line[1] == '/')
				{
					continue; // ignore comment lines
				}

				Parse::StrList words = Parse::Split(line, 256, " \t,");

				Parse::StrList::iterator it = words.begin();
				if (it != words.end())
				{
					const char* cmd = *it;
					++it;

					const char* arg = (it != words.end()) ? *it++ : "";

					// skip equal symbols
					if (arg[0] == '=')
					{
						arg = *it++;
					}

					if (stricmp(cmd,"Tile")==0)
					{
						if (desc != NULL)
						{
							// start of new tile marks end of previous definition
							Tiles[ desc->m_tileIndex ] = desc;
						}

						desc = new Tile();
						++numTiles;
					}
					else if (stricmp(cmd,"Index")==0)
					{
						int num = atoi(arg);
						byte index = ToByte(num);
						if (Tiles.find(index) != Tiles.end())
						{
							ERROR("Tileset contains duplicate tile index %d", index);
						}
						desc->m_tileIndex = index;
					}
					else if (stricmp(cmd,"Id")==0)
					{
						desc->m_id = arg;
					}
					else if (stricmp(cmd,"Models")==0)
					{
						while (arg != NULL)
						{
							ModelX *new_model = new ModelX();
							// Todo: CRC vs. string name?
							if (!new_model->Load( arg ))
							{
								delete new_model;
								ERROR("Tile (%s) unable to load model. (%s)", desc->m_id.c_str(), arg);
							}
							else
							{
								desc->m_models.push_back( new_model );
							}
							arg = (it != words.end()) ? *it++ : NULL;
						}
					}
					else if (stricmp(cmd,"ResourceType")==0)
					{
						desc->m_resourceType = ResourceManager::FromText( arg );
						if (desc->m_resourceType == ResourceType::None)
						{
							ERROR("ResourceType is invalid = %s",arg);
						}
					}
					else if (stricmp(cmd,"Facets")==0)
					{
						while (arg != NULL)
						{
							unsigned bit = GetFacetBit(arg);
							desc->m_facetBits |= bit;
							arg = (it != words.end()) ? *it++ : NULL;
						}
					}
					else if (stricmp(cmd,"NameId")==0)
					{
						desc->m_nameId = CRC::Register( arg );
					}
					else if (stricmp(cmd,"Type")==0)
					{
						desc->m_tileType = ToTileType(arg);
					}
					else if (stricmp(cmd,"BlockerBits")==0)
					{
						unsigned bits = 0;
						while (arg != NULL)
						{
							unsigned b = ToHexBit(arg);
							bits |= b;
							arg = (it != words.end()) ? *it++ : NULL;
						}
						desc->m_blockerBits = bits;
					}
					else if (stricmp(cmd,"Health")==0)
					{
						int health = atoi( arg );
						desc->m_combat.SetHealth(health);
					}
					else if (stricmp(cmd,"MaxHealth")==0)
					{
						int health = atoi( arg );
						desc->m_combat.SetMaxHealth(health);
					}
					else if (stricmp(cmd,"Invulnerable")==0)
					{
						if (arg[0] != 0)
						{
							WARNING("value not supported");
						}
						desc->m_combat.SetInvulnerable(true);
					}
					else if (stricmp(cmd,"Cannons")==0)
					{
						int guns = atoi( arg );
						desc->m_combat.SetNumCannons(guns);
					}
					else if (stricmp(cmd,"RepairTime")==0)
					{
						float time = Convert::ToFloat( arg );
						desc->SetRepairTime(time);
					}
					else if (stricmp(cmd,"MoveRate")==0)
					{
						float speed = Convert::ToFloat( arg );
						desc->m_combat.SetMoveRate(speed);
					}
					else if (stricmp(cmd,"AttackRange")==0)
					{
						float range = Convert::ToFloat( arg );
						desc->m_combat.SetAttachRange(range);
					}
					else if (stricmp(cmd,"HitChance")==0)
					{
						float hit = Convert::ToFloat( arg );
						desc->m_combat.SetHitChance(hit);
					}
					else if (stricmp(cmd,"FiringAngle")==0)
					{
						float degrees = Convert::ToFloat( arg );
						float radians = degrees * PI/180; // convert degrees to radians
						desc->m_combat.SetFiringAngle(radians);
					}
					else if (stricmp(cmd,"NumWorkers")==0)
					{
						int workers = atoi( arg );
						ASSERT(workers >= 0 && workers < 6);
						desc->m_numWorkers = workers;
					}
					else if (stricmp(cmd,"LootCount")==0)
					{
						int loot = atoi( arg );
						ASSERT(loot > 0 && loot < 10);
						desc->m_lootCount = loot;
					}
					else if (stricmp(cmd,"GoldWeight")==0)
					{
						int weight = atoi( arg );
						ASSERT(weight >= 0 && weight <= 100);
						desc->m_goldWeight = weight;
					}
					else if (stricmp(cmd,"RumWeight")==0)
					{
						int weight = atoi( arg );
						ASSERT(weight >= 0 && weight <= 100);
						desc->m_rumWeight = weight;
					}
					else if (stricmp(cmd,"WoodWeight")==0)
					{
						int weight = atoi( arg );
						ASSERT(weight >= 0 && weight <= 100);
						desc->m_woodWeight = weight;
					}
					else if (stricmp(cmd,"CardWeight")==0)
					{
						int weight = atoi( arg );
						ASSERT(weight >= 0 && weight <= 100);
						desc->m_cardWeight = weight;
					}
					else if (stricmp(cmd,"Editable")==0)
					{
						desc->m_editable = true;
					}
					else if (stricmp(cmd,"EditorDesc")==0)
					{
						desc->m_editorDesc = CRC::Register( arg );
					}
					else if (stricmp(cmd,"MiniMapIndex")==0)
					{
						desc->m_miniMapIndex = atoi( arg );
					}
					else if (stricmp(cmd, "MinimumSeparation")==0)
					{
						desc->m_minSeparation = atoi( arg );
					}
					else if (stricmp(cmd, "time1")==0)
					{
						desc->m_time1 = (float)atof( arg );
					}
					else if (stricmp(cmd, "time2")==0)
					{
						desc->m_time2 = (float)atof( arg );
					}
					else if (stricmp(cmd, "time3")==0)
					{
						desc->m_time3 = (float)atof( arg );
					}
					else if (stricmp(cmd, "time4")==0)
					{
						desc->m_time4 = (float)atof( arg );
					}
					else if (stricmp(cmd, "time5")==0)
					{
						desc->m_time5 = (float)atof( arg );
					}
					else if( stricmp(cmd, "tileSelectorImage")==0 )
					{
						desc->m_tileSelectorTexture.Set(arg);
					}
					else
					{
						WARNING("Unknown Tileset property ignored: %s\n", cmd);
					}
				}
			}
		} // while

		if (desc != NULL)
		{
			// end-of-file marks end of previous definition
			Tiles[ desc->m_tileIndex ] = desc;
		}
	}
	else
	{
		WARNING( "Tileset.txt files missing.");
		Global.DirtyDiscError();
	}

	ticker.Stop("Load Tileset");
}

//-----------------------------------------------------------------------------

Tile* TilesetClass::GetTile(int tileIndex)
{
	byte id = ToByte(tileIndex);
	TileList::iterator it = Tiles.find( id );
	if (it != Tiles.end())
	{
		return it->second;
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// Tile functions
//-----------------------------------------------------------------------------

BaseEntity* Tile::CreateEntity(EntityId entityId, Point hexPos)
{
	BaseEntity* entity = new BaseEntity(this);

	entity->SetId( entityId );
	entity->SetHexPosition( hexPos );

    if (m_facetBits & FB_COMBAT)
    {
        CombatFacet* combat = new CombatFacet();
        combat->Initialize( m_combat );
        entity->AddFacet( combat );
    }
	BuildingFacet* building = NULL;
    if (m_facetBits & FB_BUILDING)
    {
        building = new BuildingFacet();
        entity->AddFacet( building );
    }
	if (!m_models.empty())
    {
        entity->AddFacet( new RenderableFacet( &m_models ) );
    }
    if (m_facetBits & FB_FRIGATE)
    {
        entity->AddFacet( new FrigateFacet() );
        entity->SetSignalHandler( Frigate_SignalHandler );
    }
    if (m_facetBits & FB_WHIRLPOOL)
    {
        entity->AddFacet( new WhirlpoolFacet() );
    }
    if (m_facetBits & FB_BOMB)
    {
        entity->AddFacet( new BombFacet() );
    }
    if (m_facetBits & FB_WANDER)
    {
		entity->AddFacet( new WanderFacet() );
    }
    if (m_facetBits & FB_CARGO)
    {
        entity->AddFacet( new CargoFacet() );
    }
    if (m_facetBits & FB_REPAIR)
    {
        entity->AddFacet( new RepairYardFacet() );
    }
    if (m_facetBits & FB_FLOATING)
    {
        FloatingFacet* floating = new FloatingFacet();
        entity->AddFacet( floating );

		if (m_tileType == Tile::CRATE)
        {
            floating->Submerge();
        }
    }
    if (m_facetBits & FB_MOVEMENT)
    {
        entity->AddFacet( new MovementFacet() );
    }
    if (m_facetBits & FB_PATHFIND)
    {
        entity->AddFacet( new PathFindFacet() );
    }
    if (m_facetBits & FB_RESOURCE)
    {
        // Note: adjacent building may not be created yet
		// See: Map::LinkResources() for owner connection
        BuildingFacet* owner = NULL;
        entity->AddFacet( new ResourceFacet(owner,m_resourceType) );
    }
    if (m_facetBits & FB_AI)
    {
        entity->AddFacet( new AIFacet(0) );
    }
	if (building != NULL)
	{
		building->InitShape();
	}
	switch (m_tileType)
	{
		case Tile::BASE:
			// nothing...
			break;
		case Tile::CRATE:
			entity->SetSignalHandler( Entity_SignalHandler );
			break;
		case Tile::VILLAGE:
			entity->SetSignalHandler( Town_SignalHandler );
			break;
		case Tile::TOWN:
			entity->SetSignalHandler( Town_SignalHandler );
			break;
		case Tile::PLAYER:
			entity->SetSignalHandler( Player_SignalHandler );
			break;
	}
	return entity;
}

//-----------------------------------------------------------------------------

ATG::Sphere CombineSpheres( ATG::Sphere s1, ATG::Sphere s2 )
{
	// If either radius is zero, return the other sphere
	if (s1.Radius <= 0.0f)
	{
		return s2;
	}
	if (s2.Radius <= 0.0f)
	{
		return s1;
	}

	Vector4 c1(s1.Center.x, s1.Center.y, s1.Center.z);
	Vector4 c2(s2.Center.x, s2.Center.y, s2.Center.z);

	Vector4 d = c2 - c1;
	float len = d.Length();

	// If spheres are coincident, return the one with a larger radius
	if (len < 0.01f)
	{
		return (s1.Radius > s2.Radius) ? s1 : s2;
	}

	// If one sphere contains the other, return the larger one
	if (s1.Radius > len + s2.Radius)
	{
		return s1;
	}
	if (s2.Radius > len + s1.Radius)
	{
		return s2;
	}

	Vector4 n = d / len;

	Vector4 p1 = c1 - (n * s1.Radius);
	Vector4 p2 = c2 + (n * s2.Radius);
	Vector4 center = (p1 + p2) * 0.5f;
	Vector4 full_delta = p2 - p1;

	ATG::Sphere combined;
	combined.Center.x = center.x;
	combined.Center.y = center.y;
	combined.Center.z = center.z;
	combined.Radius = full_delta.Length() * 0.5f;

	return combined;
}

void Tile::CalculateBoundingSphere()
{
	ZeroMemory( &m_boundingSphere, sizeof(m_boundingSphere) );

	FOREACH( ModelXList, m_models, it )
	{
		ModelX *model = *it;
		if (!model->IsLoaded())
		{
			ERROR( "Trying to calculate bounding sphere before models are loaded" );
			ZeroMemory( &m_boundingSphere, sizeof(m_boundingSphere) );
			return;
		}
		m_boundingSphere = CombineSpheres( m_boundingSphere, model->GetBoundingSphere() );
	}
}

//-----------------------------------------------------------------------------

bool Tile::IsBlocked (Hex::Direction dir, int hexAngle) const
{
	unsigned bit = 0;

	int dir_num = (((int)dir + 6 - hexAngle - 1) % 6) + 1;
	dir = (Hex::Direction)dir_num;
	switch (dir)
	{
	case Hex::DirectionEnum::North:			bit = 1; break;
	case Hex::DirectionEnum::NorthWest:		bit = 2; break;
	case Hex::DirectionEnum::SouthWest:		bit = 4; break;
	case Hex::DirectionEnum::South:			bit = 8; break;
	case Hex::DirectionEnum::SouthEast:		bit = 16; break;
	case Hex::DirectionEnum::NorthEast:		bit = 32; break;
	}

	return (m_blockerBits & bit) != 0;
}
