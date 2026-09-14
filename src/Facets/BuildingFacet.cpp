#include "stdafx.h"
#include "BuildingFacet.h"
#include "BaseEntity.h"
#include "World\TileSet.h"
#include "World\World.h"
#include "Util\Convert.h"
#include "Facets\CombatFacet.h"
#include "Facets\RenderableFacet.h"
#include "Facets\ResourceFacet.h"
#include "Facets\ShopFacet.h"
#include "EntityManager.h"
#include "UI\StringTable.h"
#include "Player\PlayerManager.h"
#include "ParticleSystem\ParticleManager.h"

//=============================================================================

#define DEFAULT_BUILDING_NAME	StringTable::Lookup(IDS_UNKNOWN)

GameEffect BuildingFacet::s_emmisiveEffect;

//=============================================================================
// Public member functions
//=============================================================================
BuildingFacet::BuildingFacet()
	:BaseFacet()
{
	m_shape = ShapeEnum::None;
	m_upgradeLevel = TownUpgrade::Plundered;
	SetNameId( -1 );
	m_timeWithoutFighting = 0.0f;
	m_teamCaptor = TeamId::Invalid;
	m_capturePercent = 1.0f;
	m_captureSpeed = 0.0f;
	m_capturedTimeStamp = 0.0f;
	m_teamToFirstPlunderTown = TeamId::Neutral;
	m_mapTileDistancesBuilt = false;
	m_SmokeTeam = TeamId::Neutral;
}


BuildingFacet::~BuildingFacet()
{
	// Clear any resource hexes owned by this building
	ReleaseResources();

	m_effectList.DestroyAll();
}

//-----------------------------------------------------------------------------

// Todo?
extern const wchar_t* GetTownName( unsigned index );

const wchar_t* BuildingFacet::GetName()
{
	return m_name;
}
void BuildingFacet::SetNameId( int nameIndex )
{
	m_nameId = nameIndex;
	const WCHAR* text = GetTownName(nameIndex);
	m_name.Set( text );
}

//-----------------------------------------------------------------------------

void BuildingFacet::InitShape()
{
	Shape shape = ShapeEnum::None;

	const Tile* tile = GetParent()->GetTile();
	assert(tile);

	// Todo: m_shape is redundant with TileType?
	switch (tile->GetType())
	{
		case Tile::VILLAGE:
			{
				shape = ShapeEnum::Village;

				// Add camp fire smoke
				EFFECT_ARCHETYPE(arch,"VillageEffect");
				ParticleEffect* fx = ParticleManager.CreateEffect(arch);
				Matrix xform;
				GetParent()->GetTransform(xform);
				fx->SetTransform( xform );
				// this smoke effect is owned by the ParticleManager
				// but keep a pointer so we can remove it when object goes away?
				m_effectList.Add( fx );
			}
			break;
		case Tile::TOWN:
			shape = ShapeEnum::Town;
			break;
		case Tile::BASE:
			{
				shape = ShapeEnum::PirateBase;

				// Add volcano smoke effects
				EFFECT_ARCHETYPE(arch,"VolcanoEffect");
				ParticleEffect* fx = ParticleManager.CreateEffect(arch);
				Matrix xform;
				GetParent()->GetTransform(xform);
				fx->SetTransform( xform );
				// this smoke effect is owned by the ParticleManager
				// but keep a pointer so we can remove it when object goes away?
				m_effectList.Add( fx );

				//we the model texture and effect properly
				RenderableFacet * rend = GetParent()->GetFacet<RenderableFacet>();
				if( rend )
				{
					rend->SetModelOverrideTexture( 0, 1, Global.GetResources().GetTexture( "pirates_lair_emisive" ), 1 );
					rend->SetModelOverrideTexture( 0, 1, Global.GetResources().GetTexture( "pirates_lair_noise" ), 2 );
					if ( s_emmisiveEffect.IsValid() == false )
					{
						if (!s_emmisiveEffect.Load("Shaders\\basicEmmisive.bin"))
						{
							FATAL("missing basicEmmisive effect file!");
						}
					}
					rend->SetModelOverrideEffect( 0, 1, &s_emmisiveEffect );
				}
			}
			break;
		default:
			ERROR("Invalid building type!");
			break;
	}

	if( shape != m_shape )
	{
		m_shape = shape;

		if (m_shape == ShapeEnum::Village)
		{
			m_name.Set( StringTable::Lookup( IDS_VILLAGE ) );
		}

		CombatFacet *fighter = GetParent()->GetFacet<CombatFacet>();
		ASSERT_MESSAGE( (fighter != NULL), "Buildings should always always have a CombatFacet" );
		if( fighter != NULL )
		{
			fighter->SetTeam( TeamId::Neutral );
		}

		// Remove and optionally replace the building's Shopping Facet
		RebuildShoppingFacet();

		// Resources & Workers can't be created yet, because map is still loading.

	}
}

//-----------------------------------------------------------------------------

int BuildingFacet::GetNumWorkers()
{
    int result = 0;
    std::vector<ResourceFacet*> resources;
    GetResources( resources );
    for( unsigned i = 0; i < resources.size(); ++i )
    {
        ResourceFacet *resource = resources[i];
        result += resource->GetNumWorkers();
    }
    return result;
}

//-----------------------------------------------------------------------------

int BuildingFacet::GetNumWorkers( ResourceType res )
{
	int num_workers = 0;

	std::vector<ResourceFacet*> resources;
	GetResources( resources );
	for( unsigned i = 0; i < resources.size(); ++i )
	{
		ResourceFacet *resource = resources[i];
		if (resource->GetResourceType() == res)
		{
			num_workers += resource->GetNumWorkers();
		}
	}
	return num_workers;
}


//-----------------------------------------------------------------------------

void BuildingFacet::SetPlundered()
{
	SetUpgradeLevel( TownUpgrade::Plundered );
}

//-----------------------------------------------------------------------------

void BuildingFacet::SetFirstTeamToPlunder( TeamId team )
{
	// m_teamToFirstPlunderTown gets initialized to Neutral and assigned to a
	// real team the first time it's plundered.  After subsequent plunderings
	// it gets set to Invalid
	if( (m_teamToFirstPlunderTown == TeamId::Neutral) || (team == TeamId::Invalid) )
	{
		m_teamToFirstPlunderTown = team;
	}
	else
	{
		ERROR( "First team to plunder should only be set to something valid once." );
		m_teamToFirstPlunderTown = TeamId::Invalid;
	}
}

TeamId BuildingFacet::GetFirstTeamToPlunder()
{
	return m_teamToFirstPlunderTown;
}

//-----------------------------------------------------------------------------

DWORD BuildingFacet::GetCapturingPlayerFlags()
{
	if( (GetShape() != Shape::Town) || !IsPlundered() )
	{
		m_playerCapturingFlags = 0;
	}
	return m_playerCapturingFlags;
}

//-----------------------------------------------------------------------------

bool BuildingFacet::IsCaptureContested()
{
	// We assume building capture is contested if players are trying to capture
	// it, but the capture speed is zero
	DWORD flags = GetCapturingPlayerFlags();
	return (flags != 0) && (m_captureSpeed == 0.0f);
}

//-----------------------------------------------------------------------------

bool BuildingFacet::CanUpgrade()
{
	if (GetShape() == BuildingFacet::ShapeEnum::Town)
	{
		int upgrades = TownUpgrade::NumUpgrades(m_upgradeLevel);
		return (upgrades < Game.Settings.MaxTownUpgrades);
	}
	return false;
}

//-----------------------------------------------------------------------------

void BuildingFacet::SetUpgradeLevel(TownUpgrade::Enum upgradeLevel)
{
    // Ignore if client tries to set Upgrade Level
    if (Network.IsServer() == false)
	{
		ERROR("Client is trying to change Server values?\n");
        return;
	}

    if (upgradeLevel != m_upgradeLevel)
    {
		Router.SetBuildingUpgradeLevel(this, upgradeLevel);
		// Set building's max health based on its upgrade level
		CombatFacet *combat = GetParent()->GetFacet<CombatFacet>();
		int maxHealth = TownUpgrade::GetHealth( m_upgradeLevel );
		combat->SetMaxHealth( maxHealth );
		int numCannons = TownUpgrade::GetCannons( m_upgradeLevel );
		combat->SetCannons( numCannons );

		if (upgradeLevel == TownUpgrade::Plundered)
		{
			m_teamCaptor = TeamId::Invalid;
			m_capturePercent = 0.0f;
			m_captureSpeed = 0.0f;
			combat->SetHealth( 0 );
			combat->SetCannons( 0 );
			combat->SetTeam( TeamId::Neutral );
			combat->StopAddingHealthOverTime();
		}

		UpdateModel();
    }
}

//-----------------------------------------------------------------------------

#if 0
void BuildingFacet::SetWorkerBits(byte hexBits)
{
	HexDirectionList workers;
	workers.FromBits(hexBits);
	Point home = GetParent()->GetHexPosition();
    // Assume SetShape has already built local resource entities
    FOREACH(HexDirectionList, workers, it)
    {
		Hex::DirectionEnum::Enum dir = *it;
		Point pos = Hex::Add(home, dir);
		BaseEntity* entity = World.Map.GetEntity(pos);
		if (entity != NULL)
		{
			ResourceFacet* resource = entity->GetFacet<ResourceFacet>();
			if ((resource != NULL) && (resource->GetBuilding() == this))
			{
				resource->AddWorker();
			}
		}
    }
}
#endif

//-----------------------------------------------------------------------------

byte BuildingFacet::GetWorkerBits()
{
	byte bits = 0;
	Point homePos = GetParent()->GetHexPosition();
	ForEachHexDirection(dir)
	{
		Point pos = Hex::Add( homePos, dir);
		BaseEntity* entity = World.Map.GetEntity( pos );
		if (entity != NULL)
		{
			ResourceFacet* res = entity->GetFacet<ResourceFacet>();
			if (res != NULL)
			{
				if (res->GetBuilding() == this) // owned by us?
				{
					if (res->GetNumWorkers() > 0)
					{
						bits |= Hex::ToBit( dir );
					}
				}
			}
		}
	}
	return bits;
}

//=============================================================================
// removes any existing workers and generates the appropriate number for the
// building
void BuildingFacet::CreateDefaultWorkers()
{
	if (Network.IsServer())
	{
		RemoveWorkers();
	
		const Tile* tile = GetParent()->GetTile();
		Point hexPos = GetParent()->GetHexPosition();
		HexDirectionList workers = this->GenerateWorkers( hexPos, tile);
		Router.UpdateWorkers( this, workers.ToBits() );
	}
}

//-----------------------------------------------------------------------------

void BuildingFacet::RemoveWorkers()
{
	Router.UpdateWorkers( this, 0 );
}

//-----------------------------------------------------------------------------

void BuildingFacet::RebuildShoppingFacet()
{
	BaseEntity *parent = GetParent();
	ShopFacet *shop = parent->GetFacet<ShopFacet>();

	if( shop == NULL )
	{
		// Add ShopFacet if necessary
		shop = new ShopFacet();
		parent->AddFacet( shop );
	}
	else
	{
		// Otherwise, clear out the existing one
		shop->Reset();
	}

	if( (m_shape == ShapeEnum::PirateBase) && (Config.UseGenericShipUpgrades == false) )
	{
		// Todo: Should shops be defined in data?  It's okay if they're
		//       not since our shopping options are pretty limited.
		shop->SetGood( 0, Good::ShipSpeed );
		shop->SetGood( 1, Good::ShipArmor );
		shop->SetGood( 2, Good::ShipCannon );
		shop->SetAdjacencyRequired( true );
		shop->SetXuiSceneName( "ShipUpgrade.xur" );
	}
	else if( (m_shape == ShapeEnum::PirateBase) && (Config.UseGenericShipUpgrades == true) )
	{
		ERROR( "Generic Ship Upgrades not implemented!  Consider removing this feature altogether" );
	}
	else if( m_shape == ShapeEnum::Town )
	{
		shop->SetGood( 0, Good::TownUpgrade );
		shop->SetAdjacencyRequired( false );
		shop->SetXuiSceneName( "TownUpgrade.xur" );
	}
}

//-----------------------------------------------------------------------------

void BuildingFacet::ClaimResources()
{
	Map& map = World.Map;
	BaseEntity* building = GetParent();
	Point homePos = building->GetHexPosition();

	if ((m_shape == ShapeEnum::Town) || (m_shape == ShapeEnum::Village))
    {
		ForEachHexDirection(dir)
		{
			int resource_count = -1;

			Point pos = Hex::Add( homePos, dir);
			BaseEntity* ent = map.GetEntity(pos);
			if (ent != NULL)
			{
				ResourceFacet* resource_facet = ent->GetFacet<ResourceFacet>();
				if (resource_facet != NULL)
				{
					if (resource_facet->GetBuilding() == NULL)
					{
						// Claim free resources
						resource_facet->SetBuilding( this );
					}
#if 0 // when could this happen?
					if (resource_facet->GetBuilding() == this)
					{
						resource_facet->ClearWorkers();
					}
#endif
					assert(resource_facet->GetNumWorkers() == 0);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void BuildingFacet::ReleaseResources()
{
	std::vector<ResourceFacet*> resources;
	GetResources( resources );
	for (unsigned i=0; i < resources.size(); ++i)
	{
		ResourceFacet* res = resources[i];
		res->SetBuilding( NULL );
		//Todo: res->ClearWorkers();
		ASSERT( res->GetNumWorkers() == 0 );
	}
}

//-----------------------------------------------------------------------------

void BuildingFacet::UpdateModel()
{
	if( GetShape() == ShapeEnum::Town )
	{
		RenderableFacet *renderable = GetParent()->GetFacet<RenderableFacet>();
		ASSERT( renderable != NULL );
		int num_models = renderable->GetNumModels();
		if( num_models > 1 )
		{
			// If buildings have more then one model, model[0] is ownership
			// flag, model[1] is plundered and and model[n] are the different
			// upgrade levels
			int level = GetUpgradeLevel();
			int index = Math::Min( level+1, num_models - 1 );		// don't index something out of range
			renderable->SetModelIndex( index );
			
			// Always draw the ownership flag
			renderable->AddModelIndex( 0 );

			//set the override texture for this team
			if( m_teamCaptor != TeamId::Invalid )
			{
				renderable->SetModelOverrideTexture( 0, 0, Team::GetFlagTexture( m_teamCaptor ), 0 );
			}
			else
			{
				renderable->SetModelOverrideTexture( 0, 0, NULL, 0 );
			}
		}

		if( num_models > 1 )
		{
			static const float kCaptureMinScale = 0.01f;
			static const float kCaptureMinHeight = -50.0f;
			float radians = GetParent()->GetHexAngleRadians();
			Vector4 worldPos = GetParent()->GetWorldPosition();
			Matrix rotation = Matrix::CreateRotationY(-radians);
			Matrix moveToCenter = Matrix::CreateTranslation(-worldPos.x, -worldPos.y , -worldPos.z);
			Matrix moveToPos = Matrix::CreateTranslation(worldPos.x, worldPos.y + (m_capturePercent * kCaptureMinHeight) - kCaptureMinHeight, worldPos.z);
			Matrix scale = Matrix::CreateScale( ( m_capturePercent * (1.0f - kCaptureMinScale) ) + kCaptureMinScale );

			Matrix transform = moveToCenter*scale*rotation*moveToPos;

			renderable->SetModelTransform( 1, transform );
		}
	}
	else if( GetShape() == ShapeEnum::PirateBase )
	{
		//set the colored smoke
		BaseEntity* building = GetParent();
		TeamId teamId = building->GetTeam();
		if( m_SmokeTeam !=  teamId )
		{
			m_SmokeTeam = teamId;
			m_effectList.DestroyAll();
			const char * smokeFX = "VolcanoEffect";
			if( teamId != TeamId::Invalid || teamId != TeamId::Neutral )
			{
				Team::TeamInfo *info = Team::GetTeamInfo( teamId );
				if( info )
				{
					smokeFX = info->m_baseEffect.c_str();
				}
			}

			EffectArchetype* var = NULL; 
			var = ParticleManager.FindEffectByName(smokeFX);
			if (var == NULL) 
			{
				WARNING("Unknown EffectArchetype = %s", smokeFX);
			}
			else
			{
				ParticleEffect* fx = ParticleManager.CreateEffect(var);
				Matrix xform;
				GetParent()->GetTransform(xform);
				fx->SetTransform( xform );
				// this smoke effect is owned by the ParticleManager
				// but keep a pointer so we can remove it when object goes away?
				m_effectList.Add( fx );
			}
		}
	}
}

//-----------------------------------------------------------------------------

void BuildingFacet::Update()
{
	PERF_TIMING("Building");

	UpdateModel();

	if (Network.IsServer())
	{
		// On the server, do a full update
		UpdateServer();
	}
	else
	{
		// On the client, update based on the speed the server told us
		m_capturePercent += (Global.GetDT() * m_captureSpeed);
		m_capturePercent = Math::Clamp( m_capturePercent, 0.0f, 1.0f );
	}

	// Make sure captured time stamp is up to date
	TeamId owner_team = GetTeamOwner();
	if (owner_team == TeamId::Invalid || owner_team == TeamId::Neutral)
	{
		m_capturedTimeStamp = 0.0f;
	}
	else if (m_capturedTimeStamp == 0.0f)
	{
		m_capturedTimeStamp = Global.GetElapsedGameTime();
	}
}

//-----------------------------------------------------------------------------
void BuildingFacet::BuildMapTileDistances()
{
	if(!m_mapTileDistancesBuilt)
	{
		Point self = GetParent()->GetHexPosition();
		
		MapTileUtility mapTileDistances;
		mapTileDistances.CalculateMapTileDistances( self, m_mapTileDistances );

		m_mapTileDistancesBuilt = true;
	}
}

//-----------------------------------------------------------------------------
bool BuildingFacet::HasMapTileDistances()
{
	return m_mapTileDistancesBuilt;
}

//-----------------------------------------------------------------------------
short BuildingFacet::GetMapTileDistance(const Point& pt)
{
	ASSERT(HasMapTileDistances());
	return m_mapTileDistances[World.Map.GetMapTileGrid()->Index(pt)];
}

//-----------------------------------------------------------------------------

void BuildingFacet::UpdateServer()
{
	assert( Network.IsServer() );

	// Update how long it's been since this building was in combat
	BaseEntity *building = GetParent();
	CombatFacet *fighter = building->GetFacet<CombatFacet>();

	m_timeWithoutFighting += Global.GetDT();
	if( fighter->IsFighting() )
	{
		m_timeWithoutFighting = 0.0f;
	}

	// If building has been plundered, see if anyone is taking it over
	if( IsPlundered() )
	{
		Player *captor = NULL;
		float capture_speed = 1.0f;

		bool contested = false;
		DWORD old_player_capturing_flags = m_playerCapturingFlags;
		m_playerCapturingFlags = 0;

		SharpVector<PlayerFacet*> in_range;
		EntityManager.FindAllFacetsInRange<PlayerFacet>(in_range, building->GetWorldPosition(), Global.DistanceBetweenHexes, building);
		for( int i = 0; i < (int)in_range.size(); i++ )
		{
			Player *player = in_range[i]->GetPlayer();
			// Only players that are still alive can capture a town
			if( player->GetHealth() > 0 )
			{
				int flag = (1 << player->GetPlayerId().Id);
				ASSERT_MESSAGE( (flag >= 1) && (flag <= 128), "Player Id has to be between 0 and 7" );
				m_playerCapturingFlags = (m_playerCapturingFlags | flag);

				if( captor == NULL )
				{
					captor = player;
				}
				else if( captor->GetTeam() == player->GetTeam() )
				{
					// Speed bonus for multiple players of same team in port
					capture_speed += Config.TownCaptureAdditionalPlayerBonus;
				}
				else	// captor->GetTeam() != player->GetTeam()
				{
					// Multiple teams contesting flag.  Flag stops moving.
					contested = true;
				}
			}
		}

		if (contested)
		{
			// If the town is contested, stop the flag from moving any more.
			capture_speed = 0.0f;
		}
		else if (Game.IsOver())
		{
			// If the game is over pause the capturing of flags.  The UI decides
			// whether or not a town is contested based on its capture speed.
			// To make it appear as though the flag has stopped moving, we floor
			// the current percent then set the capture speed to something very small.
			m_capturePercent = (Math::Floor(m_capturePercent * 100.0f) + 0.001f) / 100.0f;	// Add 0.001 to the percent so we don't run into floating point precision issues when we divide by 100
			capture_speed = 0.00001f;
		}

		// Check if a team has uncontested control of a town's ports
		float previous = m_capturePercent;
		if( capture_speed > 0.0f )
		{
			if( captor == NULL )
			{	// Town was abandoned, let flag fall but remember old owner
				if( Config.TownCaptureAbandonedFallTime == 0.0f )
				{
					m_capturePercent = 0.0f;
				}
				else
				{
					capture_speed /= -Config.TownCaptureAbandonedFallTime;
					m_capturePercent += (Global.GetDT() * capture_speed);
				}
			}
			else
			{
				if( (m_capturePercent == 0.0f) || (m_teamCaptor == captor->GetTeam()) )
				{ // Same team still has control of the town
					m_teamCaptor = captor->GetTeam();
					if( Config.TownCaptureTime == 0.0f )
					{
						m_capturePercent = 1.0f;
					}
					else
					{
						capture_speed /= Config.TownCaptureTime;
						m_capturePercent += (Global.GetDT() * capture_speed);
					}
				}
				else // New team has control of town
				{
					if( Config.TownCaptureRivalTeamFallTime == 0.0f )
					{
						m_capturePercent = 0.0f;
					}
					else
					{
						capture_speed /= -Config.TownCaptureRivalTeamFallTime;
						m_capturePercent += (Global.GetDT() * capture_speed);
					}
				}
			}
			m_capturePercent = Math::Clamp( m_capturePercent, 0.0f, 1.0f );
			if( m_capturePercent == 0.0f )
			{
				m_teamCaptor = TeamId::Invalid;
				capture_speed = 0.0f;
			}
			else if( m_capturePercent == 1.0f )
			{
				m_teamCaptor = captor->GetTeam();
				capture_speed = 0.0f;
				captor->CaptureTown( this );
			}
		}
		if( (m_captureSpeed != capture_speed) || (m_playerCapturingFlags != old_player_capturing_flags) )
		{
			m_captureSpeed = capture_speed;
			Router.UpdateCapture(this);
		}
	}
	else
	{
		// If building is owned by player, auto-heal
		if( building->GetTeam().IsPlayer() )
		{
			// only auto-heal if city has been out of combat long enough
			if( m_timeWithoutFighting > Config.TownTimeBeforeAutoHeal )
			{
				fighter->SetTargetHealth( fighter->GetMaxHealth() );
			}
			else
			{
				fighter->StopAddingHealthOverTime();
			}
		}
		if (GetShape() == ShapeEnum::Town)
		{
			int target_cannons = TownUpgrade::GetCannons( GetUpgradeLevel() );
			fighter->SetCannons( target_cannons );
		}
	}
}

//-----------------------------------------------------------------------------

HexDirectionList BuildingFacet::AdjacentResources(Point pos)
{
    HexDirectionList resources;
	Map& map = World.Map;
	ForEachHexDirection( dir )
	{
		Point p = Hex::Add(pos, dir);
        ResourceType resource = map.GetResource(p);
		if (resource != ResourceType::None)
        {
            resources.push_back( dir );
        }
    }
    return resources;
}

//-----------------------------------------------------------------------------

HexDirectionList BuildingFacet::GenerateWorkers(Point pos, const Tile* shape)
{
    HexDirectionList resources;
    unsigned num_workers_to_add = (shape != NULL) ? shape->m_numWorkers : 0;
    if (num_workers_to_add > 0)
    {
        resources = AdjacentResources(pos);
        while (resources.size() > num_workers_to_add)
        {
            int index = Global.Random.Next( resources.size() );
            // resources.RemoveAt(index);
			resources.erase( resources.begin() + index );
        }
    }
    return resources;
}

//-----------------------------------------------------------------------------

#include "Network\Packets.h"

void BuildingFacet::HandlePacket( const UpdateCapturePacket& packet )
{
	if (!Network.IsServer())
	{
		// All of this should already have been done on the server
		ASSERT( GetParent()->GetId() == packet.m_entityId );
		m_capturePercent = packet.GetPercentage();
		m_captureSpeed = packet.GetSpeed();
		m_teamCaptor = packet.m_teamCaptor;
		m_playerCapturingFlags = packet.m_playerCapturingFlags;
	}
	else
	{
		// Make sure server is in the state we think it should be
		ASSERT( GetParent()->GetId() == packet.m_entityId );
		ASSERT(Math::Abs(m_capturePercent - packet.GetPercentage()) < 1.5f);
		ASSERT(m_captureSpeed == packet.GetSpeed());
		ASSERT(m_teamCaptor == packet.m_teamCaptor);
		ASSERT(m_playerCapturingFlags == packet.m_playerCapturingFlags);
	}

	// Use the function accessor because it checks building shape and plunder state
	DWORD capturing_player_flags = GetCapturingPlayerFlags();
	PlayerList players;
	PlayerManager.GetPlayerList( players );
	FOREACH( PlayerList, players, it )
	{
		Player *player = *it;
		DWORD player_flag = (1 << player->GetPlayerId().Id);
		if ((player_flag & capturing_player_flags) != 0)
		{
			player->SetTownCapturing( GetParent() );
		}
		else
		{
			BaseEntity *old_town_capturing = player->GetTownCapturing();
			if (old_town_capturing == GetParent())
			{
				player->SetTownCapturing( NULL );
			}
		}
	}
}

void BuildingFacet::HandlePacket( const SpawnVillagePacket& packet )
{
	Point pos = GetParent()->GetHexPosition();
	HexDirectionList dirList;
	dirList.FromBits( packet.m_workers );
	UpdateWorkersPacket repacket(pos, dirList);
	HandlePacket( repacket );
}

void BuildingFacet::HandlePacket( const SetBuildingUpgradeLevelPacket& packet )
{
	ASSERT( GetParent()->GetId() == packet.m_entityId );
	m_upgradeLevel = packet.GetUpgradeLevel();
	UpdateModel();
	// Todo: the number of cannons will intially be wrong until the building update occurs?
}


void BuildingFacet::HandlePacket( const UpdateWorkersPacket& packet )
{
	BaseEntity* building = GetParent();
	HexDirectionList workers;
	workers.FromBits( packet.m_workers );

    // Assume SetShape has already built local resource entities
	ForEachHexDirection(dir)
	{
		Point pos = Hex::Add( building->GetHexPosition(), dir );
		BaseEntity* entity = World.Map.GetEntity( pos );
		if (entity != NULL)
		{
			ResourceFacet* resource = entity->GetFacet<ResourceFacet>();
			if ((resource != NULL) && (resource->GetBuilding() == this))
			{
				byte bit = Hex::ToBit(dir);
				bool worker = (packet.m_workers & bit) != 0;
				resource->HandlePacket(packet, worker);
			}
		}
	}
}

//-----------------------------------------------------------------------------

void BuildingFacet::GetResources( std::vector<ResourceFacet*>& resources )
{
	resources.clear();

	Point homePos = GetParent()->GetHexPosition();

	ForEachHexDirection(dir)
	{
		Point pos = Hex::Add( homePos, dir);
		BaseEntity* entity = World.Map.GetEntity( pos );
		if (entity != NULL)
		{
			ResourceFacet* res = entity->GetFacet<ResourceFacet>();
			if (res != NULL)
			{
				if (res->GetBuilding() == this)
				{
					resources.push_back( res );
				}
			}
		}
	}
}
