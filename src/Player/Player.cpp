#include "stdafx.h"
#include "Player.h"
#include "EntityManager.h"
#include "World\TileSet.h"
#include "World\World.h"
#include "Network\Packets.h"
#include "Facets\PlayerFacet.h"
#include "Facets\RenderableFacet.h"
#include "Facets\PathFindFacet.h"
#include "Facets\CombatFacet.h"
#include "Facets\MovementFacet.h"
#include "Facets\FloatingFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\ShopFacet.h"
#include "Facets\ShopGood.h"
#include "Facets\ResourceFacet.h"
#include "Player\AICharacter.h"
#include "Facets\AIFacet.h"
#include "Facets\WhirlpoolFacet.h"
#include "Util\Curve.h"
#include "PlayerManager.h"
#include "Respawn.h"
#include "Network\NetConnection.h"
#include "Network\NetSession.h"
#include "Live\Voice.h"
#include "Network\SignIn.h"
#include "Xui\XuiHud.h"
#include "UI\HudEvent.h"
#include "Live\Matchmaking.h"
#include "Modes\TitleMode.h"

// Static effect for player cursor
GameEffect Player::s_cursorEffect;

//-----------------------------------------------------------------------------

static const char* s_FullSizedHud = "Hud.xur";
static const char* s_QuarterHud = "HudQuarter.xur";

static const char* s_xuiHudFiles[SplitScreenType::NUM_SCREEN_TYPES] = {
	s_FullSizedHud,		// Full_16x9,
	s_QuarterHud,		// Half_16x9,
	s_QuarterHud,		// Quarter_16x9,
	s_FullSizedHud,		// Full_4x3,
	s_QuarterHud,		// Half_4x3,
	s_QuarterHud 		// Quarter_4x3,
};

//-----------------------------------------------------------------------------

static const char* s_FullSizedMiniStats = "MiniStats.xur";
static const char* s_QuarterMiniStats = "MiniStatsQuarter.xur";

static const char* s_xuiMiniStatsFiles[SplitScreenType::NUM_SCREEN_TYPES] = {
	s_FullSizedMiniStats,	// Full_16x9,
	s_FullSizedMiniStats,	// Half_16x9,
	s_QuarterMiniStats,		// Quarter_16x9,
	s_FullSizedMiniStats,	// Full_4x3,
	s_FullSizedMiniStats,	// Half_4x3,
	s_QuarterMiniStats 		// Quarter_4x3,
};

//-----------------------------------------------------------------------------

static bool ShowPlayerCursor = true;

bool IsPlayer(BaseEntity* entity);
Player* ToPlayer(BaseEntity* entity);
bool IsBuilding(BaseEntity* entity);

//-----------------------------------------------------------------------------

void Player_SignalHandler (SignalHandler* self, BaseSignal& sig)
{
	BaseEntity* entity = static_cast<BaseEntity*>(self);
	ClassId msg = sig.GetClassId();
	Player* player = ToPlayer(entity);
	ASSERT(player != NULL);
	if (msg == WonCombatSignal::StaticClassId())
	{
        WonCombatSignal& won = (WonCombatSignal&)sig;
		BaseEntity* opp = (won.Opponent != NULL) ? won.Opponent->GetParent() : NULL;
		if (opp != NULL)
        {
			// TODO: Keep track of stats for winning combat?
        }
	}
	else if (msg == LostCombatSignal::StaticClassId())
	{
		Router.SinkShip( entity, SinkType::Normal );
		ASSERT(Network.IsServer());
	}
	else if (msg == Signal::BeginSink::StaticClassId())
	{
		// Clear any waypoints
		PathFindFacet *path = entity->GetFacet<PathFindFacet>();
		if( path != NULL )
		{
			path->ClearDestination();
		}
		// Cause the ship to sink under water
		FloatingFacet *facet = entity->GetFacet<FloatingFacet>();
		if( facet != NULL )
		{
			Signal::BeginSink& sink = (Signal::BeginSink&)sig;
			facet->Sink( sink.Style );
		}
		Audio.Instance.PlayCue3d(AudioCue::PlayerSinking, entity->GetWorldPosition(), TeamId::Invalid );
	}
	else if (msg == Signal::DropLoot::StaticClassId())
	{
		if (Network.IsServer())
		{
			// when you die you lose some cargo
			player->DropLoot();
		}
	}
	else if (msg == Signal::EndSink::StaticClassId())
	{
        if (Network.IsServer())
        {
			Signal::EndSink& sink = (Signal::EndSink&)sig;
			if (sink.Style == SinkType::Whirl)
			{
				Point pos = WhirlpoolFacet::GetTeleportDestination( entity );
				player->Respawn( pos );
			}
			else
			{
				player->TryRespawn();
			}
        }
	}
}

//-----------------------------------------------------------------------------

#define HEX_WIDTH 100.0f
#define HEX_HEIGHT 92.0f

Player::Player()
{
#ifdef _DEBUG
	DebugType = Invalid;
#endif
	m_quit = false;
	m_local = true;
	m_hasVoice= false;
	m_shoppingDisabledWaitingForServerResponse = false;
	m_ship = NULL;
	m_state = InActive;
	m_controller = NULL;
	m_controllerIndex = XUSER_INDEX_NONE;
	m_playerId = PlayerId::Invalid;
	memset(m_upgrades, 0, sizeof(m_upgrades));	// Zero out upgrades
	m_hud = NULL;
	m_currentHudFile = NULL;
	m_spawnDelay = 0;
	m_ghostTime = 0;
	m_upgradeDelay = 0;

	m_fullLobbyMember = false;

	//create the water cursor
	mbDrawWaterCursor = false;

	if ( s_cursorEffect.IsValid() == false )
	{
		if (!s_cursorEffect.Load("Shaders\\cursor.bin"))
		{
			FATAL("missing cursor effect file!");
		}
	}

	mXCursor = new CustomPrimitive(&s_cursorEffect,D3DPT_TRIANGLELIST,6);
	mXCursor->SetTexture("XCursor","xTexture");
	mXCursor->SetTexture("WaterBump","xWaterBumpMap");

	mXCursor->BeginBuild();

	mXCursor->AddPoint(Vector3(-HEX_WIDTH,1.0f,-HEX_HEIGHT));
	mXCursor->AddUV(Vector2(0.0f,1.0f));

	mXCursor->AddPoint(Vector3(HEX_WIDTH,1.0f,-HEX_HEIGHT));
	mXCursor->AddUV(Vector2(1.0f,1.0f));

	mXCursor->AddPoint(Vector3(-HEX_WIDTH,1.0f,HEX_HEIGHT));
	mXCursor->AddUV(Vector2(0.0f,0.0f));

	mXCursor->AddPoint(Vector3(HEX_WIDTH,1.0f,-HEX_HEIGHT));
	mXCursor->AddUV(Vector2(1.0f,1.0f));

	mXCursor->AddPoint(Vector3(HEX_WIDTH,1.0f,HEX_HEIGHT));
	mXCursor->AddUV(Vector2(1.0f,0.0f));

	mXCursor->AddPoint(Vector3(-HEX_WIDTH,1.0f,HEX_HEIGHT));
	mXCursor->AddUV(Vector2(0.0f,0.0f));

	mXCursor->EndBuild();
}

//-----------------------------------------------------------------------------

Player::~Player()
{
	if (m_ship != NULL)
	{
		EntityManager.Delete( m_ship );
		m_ship = NULL;
	}

	if (m_hud != NULL)
	{
		Xui.Cleanup(this);
		XuiDestroyObject(m_hud);
        m_hud = NULL;
		m_currentHudFile = NULL;
	}

	m_panelList.DestroyAll();

	delete mXCursor;
	mXCursor = NULL;

	if (m_controller != NULL)
	{
		m_controller->StopVibration();
	}
}

//-----------------------------------------------------------------------------

void Player::Reset()
{
    m_quit = false;
	m_spawnDelay = 0;
	m_shoppingDisabledWaitingForServerResponse = false;

	m_canAfford.clear();

	m_card.Clear();

	// Zero out upgrades
	memset(m_upgrades, 0, sizeof(m_upgrades));
	ResetUpgrades();

	m_upgradeDelay = 0;

	if (m_ghostTime > 0)
	{
		// Todo: properly disable invisibility and flashing?
		m_ghostTime = 0.01f;
	}

	if (m_ship != NULL)
	{
		// fix player returns from lobby
		// waypoints, injured, sinking, with upgrades etc.
		m_ship->ResetFacets();
		ASSERT( m_ship != NULL );
		m_ship->SetHexPosition(Point(0,0));
	}

	if (m_controller != NULL)
	{
		m_controller->StopVibration();
	}

	m_clickTime = 0;

	m_townCapturing.Clear();
}

//-----------------------------------------------------------------------------

void Player::Activate()
{
    Reset();

    m_state = PlayerState::Active;

	SetInitialUpgrades();
}

void Player::DeActivate()
{
	m_state = PlayerState::InActive;
    Reset();
    //m_camera = NULL;
	if (m_hud != NULL)
	{
		Xui.Cleanup(this);
		XuiDestroyObject(m_hud);
		m_hud = NULL;
		m_currentHudFile = NULL;
	}
	m_panelList.DestroyAll();
}

//-----------------------------------------------------------------------------

void Player::CreateEntity(EntityId entityId)
{
    ASSERT(m_ship == NULL);

    PlayerFacet* pf = new PlayerFacet();
    pf->SetPlayer(this);
    //NULL controller is OK for BOTS
    pf->SetController( m_controller );

    Tile* tile = Tileset.FindTile( Tile::PLAYER );
    m_ship = tile->CreateEntity(entityId, Point(0,0));
    m_ship->AddFacet( pf );
    EntityManager.Add( m_ship );

	UpdateShipModels();
}

//-----------------------------------------------------------------------------

void Player::CreateAI(int nCharacterId)
{
	ASSERT(m_ship != NULL);
	if (m_ship != NULL)
	{
        AIFacet* ai = new AIFacet(nCharacterId);
        m_ship->AddFacet(ai);
	}
}

void Player::SetAICharacter(int nCharacterId, bool updateGamerTag)
{
	ASSERT(IsAi());
	BaseEntity *ship= GetShip();
	ASSERT(ship!=NULL);
	AIFacet *ai= ship->GetFacet<AIFacet>();
	ASSERT(ai!=NULL);
	ai->SetCharacter(nCharacterId);
	if (updateGamerTag)
	{
		const AICharacter* ch = ai->GetCharacter();
		if (ch)
		{
			SetGamerTag( ch->GetDisplayName() );
		}
	}
}

//-----------------------------------------------------------------------------

bool Player::IsVibrating( VibrationEvent vibe )
{
	if (m_controller)
	{
		return m_controller->IsVibrating(vibe);
	}
	return false;
}

void Player::StopVibration()
{
	if( m_controller)
	{
		m_controller->StopVibration();
	}
}

void Player::ControllerVibration( VibrationEvent vibe )
{
    // Early out if this is not a local player
    if ((IsLocal() == false) || (m_controller == NULL))
        return;

	static std::map<VibrationEvent,VibrationArchetype> s_vibrationCurves;
	if( s_vibrationCurves.size() == 0 )
	{
		// TODO: Make curve definitions defined in a file
		VibrationArchetype &attack_curve = s_vibrationCurves[VibrationEvent::ShipAttack];
		attack_curve.HighFreqMotor.Keys.Add( CurveKey(0.0f, 1.0f) );
		attack_curve.HighFreqMotor.Keys.Add( CurveKey(0.1f, 1.0f) );

		VibrationArchetype &hit_curve = s_vibrationCurves[VibrationEvent::ShipHit];
		hit_curve.LowFreqMotor.Keys.Add( CurveKey(0.0f, 1.0f) );
		hit_curve.LowFreqMotor.Keys.Add( CurveKey(0.2f, 0.3f) );
		hit_curve.LowFreqMotor.Keys.Add( CurveKey(1.2f, 0.0f) );

		VibrationArchetype &sunk_curve = s_vibrationCurves[VibrationEvent::ShipSunk];
		sunk_curve.LowFreqMotor.Keys.Add( CurveKey(0.0f, 1.0f) );
		sunk_curve.LowFreqMotor.Keys.Add( CurveKey(0.2f, 0.5f) );
		sunk_curve.LowFreqMotor.Keys.Add( CurveKey(3.0f, 0.2f) );
		sunk_curve.LowFreqMotor.Keys.Add( CurveKey(5.0f, 0.1f) );

		VibrationArchetype &whirl_curve = s_vibrationCurves[VibrationEvent::ShipWhirl];
		whirl_curve.HighFreqMotor.Keys.Add( CurveKey(0.0f, 0.4f) );
		whirl_curve.HighFreqMotor.Keys.Add( CurveKey(0.3f, 0.3f) );
		whirl_curve.HighFreqMotor.Keys.Add( CurveKey(0.5f, 0.0f) );
	}

	ASSERT( s_vibrationCurves.find(vibe) != s_vibrationCurves.end() );
	if( s_vibrationCurves.find(vibe) != s_vibrationCurves.end() )
	{
		m_controller->AddVibration( vibe, s_vibrationCurves[vibe] );
	}
}

//-----------------------------------------------------------------------------

Camera3d* Player::GetCamera()
{
	BaseEntity* entity = m_ship;
	if (entity != NULL)
	{
		// Todo - where does this come from?
		PlayerFacet *player_facet = entity->GetFacet<PlayerFacet>();
		if( player_facet != NULL )
		{
			return player_facet->GetCamera();
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

TeamId Player::GetTeam()
{
	if (m_ship != NULL)
	{
		return m_ship->GetTeam();
	}
	return TeamId::Invalid;
}

void Player::SetTeam(TeamId id)
{
	// Todo: it's not ideal to have the Team live in two places?
	// but requiring the player to have an active ship is questionable?
	if (m_ship != NULL)
	{
		CombatFacet* combat = m_ship->GetFacet<CombatFacet>();
		if (combat != NULL)
		{
			combat->SetTeam(id);
			
			GameLobby::Get().MakeDirty();
		}
	}
	else
	{
		ERROR("SetTeam() failed.\n");
	}
}

void Player::HackTeam()
{
	int max_teams = World.Map.GetNumTeamsSupported();
	int used_teams = Team::GetNumActiveTeams();
	if( used_teams < max_teams )
	{
		SetTeam( Team::AllocJoin(TeamId::Invalid) );
	}
	else
	{
		int id = GetTeam().Id;
		for( int i = 1; i <= TeamId::MaxNumTeams; i++ )
		{
			TeamId new_team = TeamId::FromInt( (id + i) % TeamId::MaxNumTeams );
			if( Team::IsActive(new_team) && new_team != TeamId::Neutral )
			{
				SetTeam( new_team );
				break;
			}
		}
	}
	JoinMap();
}

//-----------------------------------------------------------------------------

void Player::JumpTo(Point hex_pos)
{
	if (m_ship != NULL)
	{
		MovementFacet* mover = m_ship->GetFacet<MovementFacet>();
		ASSERT(mover != NULL);
		if (mover != NULL)
		{
			mover->JumpTo(hex_pos);
		}
		PlayerFacet* pf = m_ship->GetFacet<PlayerFacet>();
		ASSERT(pf != NULL);
		if (pf != NULL)
		{
			pf->JumpTo(hex_pos);
		}

		// have the camera follow the player
		if( IsLocal() )
		{
			ResetView(hex_pos);
			Camera3d *camera = GetCamera();
			if( camera != NULL )
			{
				camera->SnapToTarget( GetWorldPosition() );
			}
			//ViewChanged();
		}
	}
}

//-----------------------------------------------------------------------------

void Player::ResetView(Point pos)
{
	PlayerFacet* pf = m_ship->GetFacet<PlayerFacet>();
	ASSERT(pf != NULL);
	if (pf != NULL)
	{
		pf->ResetView(pos);
	}
}

//-----------------------------------------------------------------------------

void Player::SetGhostShip()
{
	ASSERT( Network.IsServer() );
	m_ghostTime = Config.GhostTime; // seconds
	m_ship->OnDamage = Functor<Player>(this,&Player::OnDamage);
	Router.SetInvisible(this,1);
}

void Player::OnDamage()
{
	if (Network.IsServer())
	{
		if (m_ghostTime > 3)
		{
			m_ghostTime = 3;
			Router.SetInvisible(this,2); // flash
		}
	}
}

void Player::HandlePacket(const SetInvisiblePacket& packet)
{
	if (m_ship != NULL)
	{
		CombatFacet *combat = m_ship->GetFacet<CombatFacet>();
		if (combat != NULL)
		{
			combat->SetVisible( packet.m_state != 1 );
		}

		RenderableFacet *rend = m_ship->GetFacet<RenderableFacet>();
		if (rend != NULL)
		{
			// Play ghost ship on or off particle effects
			EFFECT_ARCHETYPE(ghostShipOnFX,"GhostShipOn");
			EFFECT_ARCHETYPE(ghostShipOffFX,"GhostShipOff");
			EffectArchetype* arch = NULL;
			if( rend->IsInvisible() && (packet.m_state != 1) )
			{
				arch = ghostShipOffFX;
				Audio.Instance.PlayCue3d( AudioCue::GhostShipOff, GetWorldPosition(), GetTeam() );
			}
			else if( (rend->IsInvisible() == false) && (packet.m_state == 1) )
			{
				arch = ghostShipOnFX;
				Audio.Instance.PlayCue3d( AudioCue::GhostShipOn, GetWorldPosition(), GetTeam() );
			}
			if (arch != NULL)
			{
				ParticleEffect* fx = ParticleManager.CreateEffect(arch);
				if (fx != NULL)
				{
					Matrix mat = Matrix::Identity;
					mat.SetTranslation( GetWorldPosition() );
					fx->SetTransform(mat);
				}
			}

			rend->SetInvisible( packet.m_state );
		}
	}
}

//-----------------------------------------------------------------------------

void Player::UpdateShipModels()
{
	RenderableFacet *rend = m_ship->GetFacet<RenderableFacet>();
	ASSERT( rend != NULL );
	int num_models = rend->GetNumModels();
	int max_level = (Config.ShipMaxUpgradePerArea + 1);
	if( num_models == max_level * 3 )
	{
		rend->SetModelIndex( (max_level * 0) + GetNumUpgrades( Good::ShipSpeed ) );
		rend->AddModelIndex( (max_level * 1) + GetNumUpgrades( Good::ShipArmor ) );
		rend->AddModelIndex( (max_level * 2) + GetNumUpgrades( Good::ShipCannon ) );

		//mark the flags on the sails.
		rend->SetModelOverrideTexture( 0, 0, Team::GetSailTexture( GetTeam() ), 0 );
		rend->SetModelOverrideTexture( 1, 0, Team::GetSailTexture( GetTeam() ), 0 );
		rend->SetModelOverrideTexture( 2, 0, Team::GetSailTexture( GetTeam() ), 0 );
		rend->SetModelOverrideTexture( 3, 0, Team::GetSailTexture( GetTeam() ), 0 );
	}
	else if( num_models != 1 )
	{
		ERROR( "Wrong number of models listed for a ship" );
	}
}

//-----------------------------------------------------------------------------

void Player::ResetUpgrades()
{
	if (Network.IsServer())
	{
		CombatFacet* combat = GetCombatFacet();
		if (combat != NULL)
		{
			int armorIndex = Good::UpgradeToIndex( Good::ShipArmor );
			int cannonIndex = Good::UpgradeToIndex( Good::ShipCannon );
			int speedIndex = Good::UpgradeToIndex( Good::ShipSpeed );

			float scaler = m_upgrades[armorIndex] / (float)Config.ShipMaxUpgradePerArea;
			int max_health = (int)Math::Round(Config.ShipInitialHealth + scaler * (Config.ShipMaxHealth - Config.ShipInitialHealth));
			combat->SetMaxHealth( max_health );

			scaler = m_upgrades[cannonIndex] / (float)Config.ShipMaxUpgradePerArea;
			int num_cannons = (int)Math::Round(Config.ShipInitialCannons + scaler * (Config.ShipMaxCannons - Config.ShipInitialCannons));
			combat->SetCannons( num_cannons );

			scaler = m_upgrades[speedIndex] / (float)Config.ShipMaxUpgradePerArea;
			float speed = Config.ShipInitialMoveRate + scaler * (Config.ShipMaxMoveRate - Config.ShipInitialMoveRate);
			combat->SetSpeed( speed );
		}
		UpdateShipModels();
	}
}

//-----------------------------------------------------------------------------

void Player::SetInitialUpgrades()
{
	if (Network.IsServer())
	{
		int armorIndex = Good::UpgradeToIndex( Good::ShipArmor );
		int cannonIndex = Good::UpgradeToIndex( Good::ShipCannon );
		int speedIndex = Good::UpgradeToIndex( Good::ShipSpeed );

		m_upgrades[ armorIndex ] = Game.Settings.InitialArmor;
		m_upgrades[ cannonIndex ] = Game.Settings.InitialCannons;
		m_upgrades[ speedIndex ] = Game.Settings.InitialSpeed;

		ResetUpgrades();

		CombatFacet* combat = this->GetCombatFacet();
		if (combat != NULL)
		{
			combat->RestoreHealth();
		}

		if (Game.GetStatus() == Game.Starting)
		{
			Debug::Print("ok\n");
		}

		// Note: these will be transmitted through Network 
	}
}

void Player::SetInitialUpgrades(int speed, int cannon, int armor)
{
	// TODO: This function should only be called in single player
	//       games to set up the different challenges
	ASSERT( Network.IsServer() );
	if( Network.IsServer() )
	{
		int armorIndex = Good::UpgradeToIndex( Good::ShipArmor );
		int cannonIndex = Good::UpgradeToIndex( Good::ShipCannon );
		int speedIndex = Good::UpgradeToIndex( Good::ShipSpeed );

		m_upgrades[ armorIndex ] = armor;
		m_upgrades[ cannonIndex ] = cannon;
		m_upgrades[ speedIndex ] = speed;

		ResetUpgrades();

		CombatFacet* combat = this->GetCombatFacet();
		if (combat != NULL)
		{
			combat->RestoreHealth();
		}
	}
}

//-----------------------------------------------------------------------------

int Player::GetNumUpgrades()
{
    int result = 0;
	for (int i=0; i<Good::NUM_UPGRADES; ++i)
    {
		result += GetNumUpgrades( Good::UpgradeFromIndex(i) ); // Todo?  m_upgrades[i]
    }
    return result;
}

//-----------------------------------------------------------------------------

int Player::GetNumUpgrades( Good::Type upgradeType )
{
    int result = 0;
	int index = Good::UpgradeToIndex( upgradeType );
	if (index >= 0 && index < countof(m_upgrades))
	{
        result = m_upgrades[ index ];
    }
	else
	{
		ERROR("Invalid upgrade index?\n");
	}
    return result;
}

//-----------------------------------------------------------------------------

bool Player::CanUpgrade()
{
	// Is you total number of upgrades limited by game settings?
	int num = GetNumUpgrades();
	return (num < Game.Settings.MaxShipUpgrades);
}

bool Player::CanUpgrade(Good::Type which)
{
	if (which == Good::TownUpgrade)
	{
		// Do you own any non-upgraded towns?
		BuildingList buildings = EntityManager.FindTeamBuildings( GetTeam() );
		for( unsigned i=0; i<buildings.size(); ++i )
		{
			BuildingFacet *teamBuilding = buildings[i];
			if( teamBuilding->CanUpgrade() )
			{
				return true;
			}
		}
	}
	else // ship upgrades
	{
		if (CanUpgrade())
		{
			// You can only get 3 of any type of upgrade.
			int num = GetNumUpgrades(which);
			if (num < Config.ShipMaxUpgradePerArea)
			{
				return true;
			}
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

// Time delay to prevent players from stealing all the upgrades
#define UPGRADE_DELAY 2.0f // seconds

bool Player::BuyUpgrade(Good::Type upgrade)
{
	bool buy_successful = false;
	if (Network.IsServer())
	{
		if (CanUpgrade(upgrade))
		{
			if (m_upgradeDelay > 0)
			{
				return false; // not allowed to upgrade yet
			}

			int index = Good::UpgradeToIndex( upgrade );
			ASSERT(index >= 0 && index < countof(m_upgrades));
			m_upgrades[ index ] += 1;
			if (upgrade == Good::ShipArmor)
			{
				// Instantly give the additional health
				CombatFacet* combat = GetCombatFacet();
				int h0 = combat->GetMaxHealth();
				ResetUpgrades();
				int h1 = combat->GetMaxHealth();
				int delta = h1-h0;
				combat->AddHealth(delta);
			}
			else
			{
				ResetUpgrades();
			}
			Router.SendHudEvent( HudEvent( HudEvent::PlayerUpgraded, GetShip(), NULL, upgrade ) );
			Router.UpdatePlayer( this );
			buy_successful = true;

			// Allow single-player to use upgrades quickly, otherwise enforce delay.
			PlayerList players;
			PlayerManager.GetPlayers<MatchHumanPlayers>(players);
			int numHumans = 0;
			TeamId myTeam = this->GetTeam();
			for (unsigned i=0; i<players.size(); ++i)
			{
				if (players[i]->GetTeam() == myTeam)
				{
					numHumans += 1;
				}
			}
			if (numHumans > 1) // number of humans on this player's team
			{
				m_upgradeDelay = UPGRADE_DELAY;
			}
		}
	}
	return buy_successful;
}

//-----------------------------------------------------------------------------

/// <summary>
/// Returns true if the player's state is such that they can afford
/// and use the given type of loot.  Checks for cannon number caps,
/// building armor limits, etc...
/// </summary>
bool Player::BuyLoot( ShopFacet *shop, Good loot, bool trueToBuyFalseToTest )
{
	BaseEntity *shopEntity = shop->GetParent();

	// Early out if player can't afford loot
	Cargo cost = loot.GetCost();
	if (CanAfford(cost) == false)
	{
		// It's possible with multiplayer teams for a shopping request to fail
		// when team members are attempting to spend money at the same time.
		return false;
	}

	bool buy_successful = false;

	switch ( loot.GetType() )
	{
		case Good::ShipArmor:
		case Good::ShipCannon:
		case Good::ShipSpeed:
			if (trueToBuyFalseToTest)
				buy_successful = BuyUpgrade( loot.GetType() );
			else
				buy_successful = CanUpgrade( loot.GetType() );
			break;
		case Good::TownUpgrade:
		{
			BuildingFacet *bldg = shopEntity->GetFacet<BuildingFacet>();
			ASSERT(bldg != NULL);
			buy_successful = bldg->CanUpgrade();
			if (buy_successful && trueToBuyFalseToTest)
			{
				TownUpgrade::Enum nextLevel = TownUpgrade::Next( bldg->GetUpgradeLevel() );
				bldg->SetUpgradeLevel( nextLevel );
				// display hud message
				Router.SendHudEvent( HudEvent(HudEvent::TownUpgraded, GetShip(), shopEntity, 0) );
			}
			break;
		}
		default:
			ASSERT_MESSAGE(false, "Don't know how to give player the item bought");
			break;
	}

	// Only pay if buy was successful and flag to execute order is set
	if (buy_successful && trueToBuyFalseToTest)
	{
		// Todo: client and server should handle effects through same code path!
		// Ship upgrades appear on player ship
		Vector4 fxPos = GetWorldPosition();
		if (loot.GetType() != Good::TownUpgrade)
		{
			// Town upgrades appear on town model
			shopEntity->GetWorldPosition();
		}
		BuyEffects(loot, fxPos );
		RemoveCargo(cost);
		// Todo: PlayerStats?
		//Stats.Buy(loot);
	}

	return buy_successful;
}

void Player::BuyEffects( Good item, Vector4 position )
{
	if (!IsLocal() || IsAi())
	{
		return; // can't hear remote sounds
	}
	EFFECT_ARCHETYPE(fxShip,"ShipUpgrade");
	EFFECT_ARCHETYPE(fxTown,"TownUpgrade");
	AudioCue::Id playCue = AudioCue::Invalid;
	EffectArchetype* playFX = NULL;
	switch ( item.GetType() )
	{
		case Good::ShipArmor:
			playFX = fxShip;
			playCue = AudioCue::UpgradeShipArmor;
			break;
		case Good::ShipCannon:
			playFX = fxShip;
			playCue = AudioCue::UpgradeShipCannon;
			break;
		case Good::ShipSpeed:
			playFX = fxShip;
			playCue = AudioCue::UpgradeShipSpeed;
			break;
		case Good::TownUpgrade:
			playFX = fxTown;
			playCue = AudioCue::UpgradeTown;
			break;
	}
	if (playCue != AudioCue::Invalid)
	{
		Audio.Instance.PlayCue( playCue );
	}
	if (playFX != NULL)
	{
		ParticleEffect* fx = ParticleManager.CreateEffect( playFX );
		if (fx != NULL)
		{
			Matrix mat = Matrix::Identity;
			mat.SetTranslation( position );
			fx->SetTransform(mat);
		}
	}
}

//-----------------------------------------------------------------------------

void Player::DropLoot()
{
	ASSERT(Network.IsServer());
	if (Config.ShipCargoLoss > 0)
	{
		Cargo *cargo = Team::GetCargo( GetTeam() );
		ResourceType res = cargo->PickRandomItem();
		if (res != ResourceType::None)
		{
			int steal = Math::Min( Config.ShipCargoLoss, cargo->GetCount(res) );
			Cargo stolen;
			stolen.Add( res, steal );
			RemoveCargo( stolen );
			Router.SpawnCrate( GetHexPosition(), res, steal );
		}
	}
}

//-----------------------------------------------------------------------------

void Player::Respawn(Point spawnPos)
{
	Router.RelocatePlayer( this, spawnPos );

	Router.UnsinkShip( m_ship );

	// Move the camera to right above the newly respawned ship
	PlayerFacet *pf = GetPlayerFacet();
	if( pf != NULL )
	{
		// Move ship back to its respawn position
		pf->SetCursorPosition( spawnPos );
	}
}

bool Player::TryRespawn()
{
	TeamId team = GetTeam();

	Point respawn_pos;
	if (GetRespawnPosition( respawn_pos, team, m_ship ))
	{
		CombatFacet *combat = GetCombatFacet();
		ASSERT( combat != NULL );
		if( combat != NULL )
		{
			int max = combat->GetMaxHealth();
			int respawn_health = (int)Math::Round(max * Config.ShipRespawnHealthPercent);
			respawn_health = Math::Clamp(respawn_health, 1, max);	// clamp between 1 and MaxHealth
			combat->SetHealth(respawn_health);
		}

		Respawn(respawn_pos);

		return true;
	}
	else // Todo: does this case ever happen anymore?
	{
		//if spawn is blocked
		m_spawnDelay = 0.5f; // wait a bit and retry?

		//get the player and the pirate cove associated with him
		PlayerFacet *pf = GetPlayerFacet();
		BuildingFacet* lair = EntityManager.FindBase( team );
		if( (pf != NULL) && ( lair != NULL) )
		{
			//if we have both the player and the lair, see if they are in the same place.
			Point hideout = lair->GetParent()->GetHexPosition();
			if( pf->GetParent()->GetHexPosition() != hideout )
			{				
				//if we are attempting to rewspawn and the player is not already at the hideout
				//then we should move him there, and set the cursor to the spawn location.
				Router.RelocatePlayer(this, hideout);
				Point origin;
				if (GetSpawnOrigin(origin, team))
				{
					pf->SetCursorPosition( origin );
				}
			}
			else
			{
				//player is already repositioned.
			}
		}

		return false;
	}
}

//-----------------------------------------------------------------------------

const char* Player::GetMiniStatsXuiFile()
{
	Camera3d *camera = GetCamera();
	SplitScreenType type = (camera != NULL) ? camera->GetSplitScreenType() : SplitScreenType::Full_16x9;
	return s_xuiMiniStatsFiles[(int)type];
}

//-----------------------------------------------------------------------------

void Player::UpdateHud()
{
	// If we're playing split screen, there's the potential someone else went
	// away, freeing up screen space so we no longer need to use the tiny hud
	if (IsLocal() && IsHuman() && (m_controller != NULL))
	{
		SplitScreenType type = GetCamera()->GetSplitScreenType();
		const char* new_hud = s_xuiHudFiles[(int)type];
		if( new_hud != m_currentHudFile )
		{
			// If our hud changed, delete all xui objects associated with this player
			// This includes hud, ministats and minimap
			Xui.Cleanup(this);
			PlayerFacet *pf = GetPlayerFacet();
			if (pf != NULL)
			{
				pf->ResetMinimap();
			}
			m_currentHudFile = new_hud;
			XuiDestroyObject(m_hud);
			m_hud = Xui.SceneCreate( m_currentHudFile, GetPlayerId() );
			if( m_hud != NULL )
			{
				XuiSceneNavigateFirst( Xui.GetLayer(1), m_hud, XUSER_INDEX_NONE );
			}
			else
			{
				ERROR( "Couldn't create hud file %s", m_currentHudFile );
				m_currentHudFile = NULL;
			}
		}
		if( IsActive() )
		{
			XuiHud *hud = XuiHud::FromObject( m_hud );
			if( hud )
			{
				hud->Refresh( this );
			}
		}
	}
}

//-----------------------------------------------------------------------------

void Player::Update()
{
	NotificationUpdate();
	if (Network.IsServer())
	{
		NetworkUpdate();

		// count down timer for taking upgrades
		if (m_upgradeDelay > 0)
		{
			m_upgradeDelay -= Global.GetDT();
			if (m_upgradeDelay <= 0)
			{
				m_upgradeDelay = 0;
			}
		}

		// only on the server
		if (m_ghostTime > 0)
		{
			bool flashing = (m_ghostTime < 5);
			m_ghostTime -= Global.GetDT();
			if (m_ghostTime <= 0)
			{
				// cancel invisible effect
				m_ghostTime = 0;
				Router.SetInvisible(this,0);
			}
			else if (!flashing && (m_ghostTime < 5))
			{
				Router.SetInvisible(this,2);
			}
		}
	}

	//Update the cursor state
	PlayerFacet* pf = GetPlayerFacet();
	if (pf != NULL)
	{
		mbDrawWaterCursor = true;
		Point pos = pf->GetCursorHexPosition();
		//if we are on a building highlight it 
		EntityVector result;
		EntityManager.FindEntities(pos,result);
		EntityVector::iterator iter = result.begin();
		while(iter != result.end())
		{
			RenderableFacet * renderable = (*iter)->GetFacet<RenderableFacet>();
			if(renderable && ShowPlayerCursor)
			{
				renderable->SetHighlight(pf->GetPlayerId());
				BuildingFacet * building = (*iter)->GetFacet<BuildingFacet>();
				if(building)
					mbDrawWaterCursor = false;
			}
			++iter;
		}
		//hilight map tiles
		MapTileGrid * grid = World.Map.GetMapTileGrid();
		if(grid)
		{
			MapTile & tile = grid->GetRef(pos);
			if(tile.IsLand())
			{
				BaseEntity* ent = tile.GetEntity();
				if(ent)
				{
					RenderableFacet * render = ent->GetFacet<RenderableFacet>();
					if(render && ShowPlayerCursor)
					{
						render->SetHighlight(pf->GetPlayerId());
						mbDrawWaterCursor = false;
					}
				}
			}
		}
	}

	// Update display gauges
	UpdateHud();
}

//-----------------------------------------------------------------------------

TitleProfileSettings* Player::GetProfileSettings()
{
	TitleProfileSettings *settings = NULL;

	UserData *user = UserManager.GetUser(GetControllerIndex());
	if( user != NULL )
	{
		settings = user->GetProfileSettings();
	}

	return settings;
}

//-----------------------------------------------------------------------------

void Player::NetworkUpdate()
{
	ASSERT( Network.IsServer() );
	if (m_spawnDelay > 0)
	{
		m_spawnDelay -= Global.GetDT();
		if (m_spawnDelay < 0)
		{
			if (TryRespawn())
			{
				// Complete
				m_spawnDelay = 0;
			}
		}
	}
}

//-----------------------------------------------------------------------------

void Player::NotificationUpdate() //GameTime gameTime)
{
    // Only worry about notifications for local players
    if ( IsRemote() || IsAi())
        return;

    static Good::Type goodsToNotify[] =
    {
        Good::ShipArmor,
        //Good::ShipCannon, // all three ship upgrades are equal
        //Good::ShipSpeed,
        Good::TownUpgrade,
    };

    // don't play sound when player starts
    bool silent = m_canAfford.empty();

    bool play_can_afford_new_item = false;
    for (int i=0; i<countof(goodsToNotify); ++i)
    {
        Good::Type good = goodsToNotify[i];
        bool can_afford = CanAfford(good);

		bool canBuy = CanUpgrade( good );
		if (canBuy)
		{
			// If we couldn't afford this before, but we can now, play an audio cue
			play_can_afford_new_item |= (can_afford && !m_canAfford[good]);
		}

        m_canAfford[good] = can_afford;

    }

    if (play_can_afford_new_item && !silent)
    {
		// Todo: I think this gets played multiple times for multiple players on the same team in splitscreen?
        Audio.Instance.PlayCue(AudioCue::CanAffordNewItem);
    }
}

//-----------------------------------------------------------------------------

int Player::GetNumWorkers()
{
	int total_workers = 0;

    //PERF:  we could optimize this by enumerating our own building list here
    //       or modifying the other version to ascribe special meaning to ResourceType::None
    for(int i = 1; i < ResourceType::MAX; i++)
    {
        if (i != ResourceType::Card)
        {
            total_workers += GetNumWorkers((ResourceType)i);
        }
    }

	return total_workers;
}

//-----------------------------------------------------------------------------

int Player::GetNumWorkers( ResourceType res )
{
	int num_workers = 0;
	
	BuildingList blist = EntityManager.FindBuildings( this );
	FOREACH( BuildingList, blist, b )
	{
		BuildingFacet *building = (*b);
		num_workers += building->GetNumWorkers( res );
	}

	return num_workers;
}

//-----------------------------------------------------------------------------

BaseEntity* Player::GetTownCapturing()
{
	return m_townCapturing.GetEntity();
}

void Player::SetTownCapturing(BaseEntity *townCapturing)
{
	m_townCapturing = townCapturing;
}

//-----------------------------------------------------------------------------

void Player::Draw( Camera3d& camera, bool drawLocals )
{
#if 0 // EntityManager draw the ships
	if (m_ship != NULL)
	{
		m_ship->Draw(camera);
	}
#endif

	//hmmm we no longer draw here at all...
/*	PlayerFacet* pf = GetPlayerFacet();
	if (pf != NULL)
	{


	}*/
}
//-----------------------------------------------------------------------------

float CLICK_FLASH_TIME = 0.95f;

void Player::ResetClick()
{
	m_clickTime = CLICK_FLASH_TIME;
	PlayerFacet* pf = GetPlayerFacet();
	if (pf != NULL)
	{
		m_clickPoint = pf->GetCursorHexPosition();
	}
}

void Player::UpdateCursorFlash()
{
	if (mXCursor != NULL)
	{
		float dt = Global.GetDT();
		if (m_clickTime > dt)
		{
			m_clickTime -= dt;
		}
		else
		{
			m_clickTime = 0;
		}
		GameEffect* fx = mXCursor->GetEffect();
		if (fx != NULL)
		{
			FXLVECTOR vec;
			float tt = Math::Clamp<float>(m_clickTime/CLICK_FLASH_TIME, 0,1);
			float rgb = 2 - (1-tt)*(1-tt);
			vec.x = rgb;
			vec.y = rgb;
			vec.z = rgb;
			vec.w = 1;
			fx->SetVector("Colorize", vec);
		}
	}
}

//-----------------------------------------------------------------------------

void Player::DrawLate( Camera3d& camera, bool drawLocals )
{
	PlayerFacet* pf = GetPlayerFacet();
	if (pf != NULL)
	{
		float t = Global.GetElapsedGameTime();

		//draw x cursor 
		if (ShowPlayerCursor && drawLocals && mbDrawWaterCursor)
		{
			Matrix xform = Matrix::Identity;
			Point pos = pf->GetCursorHexPosition();
			Vector4 hex = World.Map.WorldPosFromTile(pos);
			xform.SetTranslation( hex );

			mXCursor->GetEffect()->SetFloatByName("xWaveAnim",fmod(t*0.1f,10.0f));

			// Flash the cursor after the player clicks a path
			if (m_clickPoint != pos)
			{
				m_clickTime = 0; // only highglight the hex the player clicked on
			}
			UpdateCursorFlash();

			mXCursor->Draw(camera, &xform);
		}

		// Draw arrow
		if (ShowPlayerCursor && drawLocals)
		{
			ModelX& model = Tileset.Arrow;

			float MinHeight = 20;
			float BobHeight = 60;
			float BobPeriod = 1.2f;
			float SpinPeriod = 0.6f;
			float TwoPi = 2*PI;
			float bob = MinHeight + BobHeight * (0.5f + 0.5f * (float)Math::Sin(BobPeriod * t * TwoPi));
			float spin = SpinPeriod * t * TwoPi;

			Vector4 cursorPosition = pf->GetCursorWorldPosition();

			Matrix matrix = Matrix::Identity;
			matrix.SetTranslation(cursorPosition + (Vector4::Up * bob));
			Matrix rotation = Matrix::CreateFromAxisAngle(Vector4::Up, spin);
			matrix = rotation * matrix;

			Global.GetDevice()->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
			Global.GetDevice()->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
			Global.GetDevice()->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
			model.Draw(camera, &matrix);
			Global.GetDevice()->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		}
	}
}
//-----------------------------------------------------------------------------

CurseCard Player::GetCard()
{
	return m_card;
}

//-----------------------------------------------------------------------------

bool Player::IsAi()
{
	// TODO: Can we always use the xuid test to test for AI players?
	if( IsLocal() )
	{
		// Local AI players will have a controller or an AI facet
		BaseEntity *ship = GetShip();
		if( ship == NULL )
		{
			return IsLocal() && (m_controller == NULL);
		}
		else
		{
			AIFacet *ai = ship->GetFacet<AIFacet>();
			return ai != NULL;
		}
	}
	else
	{
		// Remote AI players will not have a valid XUID
		return (m_xuid == INVALID_XUID);
	}
}

bool Player::IsHuman()
{
	return !this->IsAi();
}

bool Player::IsLeader()
{
	bool leader= false;
	
	if (m_leader && !IsAi())
	{
		// you are THE leader if you have the lowest Player index on your local box
		PlayerList players= PlayerManager.GetPlayerList();
		
		FOREACH(PlayerList, players, iterator)
		{
			Player *player= *iterator;
			
			if (player->m_leader && !player->IsAi())
			{
				leader= (player->GetPlayerId()==GetPlayerId());
				break;
			}
		}
	}
	
	return leader;
}

bool Player::IsGuest()
{
	if (IsHuman())
	{
		// Todo: any other way to find out if a XUID is a guest?
#ifdef _XBOX // gamertags on Xbox LIVE have a (#) suffix
		const WCHAR* tag = GetGamerTag();
		if (wcschr(tag, '(') != NULL)
		{
			return true;
		}
#endif
	}
	return false;
}

//-----------------------------------------------------------------------------

void Player::SetMuteGrid(const MuteGrid& grid)
{
	m_muteGrid = grid;
}

MuteGrid Player::GetMuteGrid() const
{
	return m_muteGrid;
}

//-----------------------------------------------------------------------------

void Player::ClearCargo()
{
	TeamId team = GetTeam();
	Cargo empty(0);
	Router.UpdateCargo(team, &empty );
}

//-----------------------------------------------------------------------------

void Player::GiveCargo(const Cargo& cargo)
{
    // Ignore if client tries to update Cargo
    if (Network.IsServer() == false)
        return;

#if 0 // PlayerStats?
	Stats.Gain(loot);
#endif

	TeamId team = GetTeam();
	Cargo *inventory = Team::GetCargo( team );
	if (inventory != NULL)
	{
		int waste = 0;
		Cargo newCargo;
		newCargo.Add(*inventory);
		bool changed = newCargo.AddClamped(cargo, Config.MaxCargo, &waste);
		if (changed)
		{
			Router.UpdateCargo( team, &newCargo );
		}
		if (Network.IsServer() && (waste > 0))
		{
#if 0 // PlayerStats?
			Stats.Waste += waste;
#endif
		}
	}
	else
	{
		WARNING("GiveCargo: failed!");
	}
}

//-----------------------------------------------------------------------------

void Player::RemoveCargo(const Cargo& cargo)
{
    // Ignore if client tries to update Cargo
    if (Network.IsServer() == false)
        return;

	TeamId team = GetTeam();
	Cargo* inventory = Team::GetCargo( team );
	if (inventory != NULL)
	{
		Cargo newCargo;
		newCargo.Add(*inventory);
        newCargo.Subtract(cargo);
        Router.UpdateCargo( team, &newCargo );
	}
	else
	{
		WARNING("RemoveCargo: failed!");
	}
}

//-----------------------------------------------------------------------------

bool Player::CanAfford(const Cargo& cargo)
{
	Cargo *team_cargo = Team::GetCargo( GetTeam() );
	return (team_cargo != NULL) ? team_cargo->CanAfford( cargo ) : false;
}

bool Player::CanAfford(Good good)
{
	Cargo cargo = good.GetCost();
	return CanAfford(cargo);
}

//-----------------------------------------------------------------------------

void Player::AdjustStat( StatType stat, int add )
{
	// Don't update stats if a winner has been declared
	if( Game.IsOver())
	{
		return;
	}

	int value = Stats.GetStat(stat);
	int newValue = value + add;
	Router.SetStatistic( m_playerId, stat, newValue );
}

//-----------------------------------------------------------------------------

void Player::AwardAchievement( Achievement achievement )
{
	if ( !IsLocal() || !IsHuman() )
	{
		ERROR( "Told to award achievement to a non-local/human player." );
		return;
	}

	unsigned userIndex = GetControllerIndex();

	if( userIndex == -1 )
	{
		ERROR( "Told to award achievement to a player without a controller!" );
		return;
	}

	UserIndex uid;
	uid.Set(userIndex);
	::AwardAchievement( uid, achievement);
}

//-----------------------------------------------------------------------------

void Player::WriteToMatchmakingLeaderboard( DWORD titleDefinedLeaderboard )
{
/* XXX
	// Don't allow writing to matchmaking leaderboards in trial
	if (LicenseManager.GameIsTrialVersion(NULL))
	{
		return;
	}

	ASSERT_MESSAGE( (titleDefinedLeaderboard == STATS_VIEW_PLAYER_MATCH) ||
					(titleDefinedLeaderboard == STATS_VIEW_RANKED_MATCH) ||
					(titleDefinedLeaderboard == STATS_VIEW_PLAYER_MATCH_MONTHLY),
					"Only these two specific leaderboards are supported by this function" );
	ASSERT( m_xuid != INVALID_XUID );

	bool tied_or_won_game = false;
	TeamId my_team = GetTeam();

	TeamRankList winnerList;
	Game.GetWinningTeams( winnerList );
	int numWinners = winnerList.size();
	FOREACH( TeamRankList, winnerList, it )
	{
		tied_or_won_game |= (my_team == it->m_teamId);
	}

	// Only write stats if there was a winner.  Games that are cancled early won't write.
	if (numWinners >= 1)
	{
		// we tie if share the #1 spot or if we're #1 but winner was set to invalid
		bool tied_game = tied_or_won_game &&
			((numWinners > 1) ||
			 ((numWinners == 1) && (Game.GetWinner() == TeamId::Invalid)));
		bool won_game = tied_or_won_game && !tied_game;		// we won if we're the only #1 spot
		bool lost_game = !tied_or_won_game;					// we lose if we weren't in the #1 spot
		ASSERT_MESSAGE( won_game ^ tied_game ^ lost_game, "Only one of these should be set" );

		XUSER_PROPERTY Skill[3];
		XSESSION_VIEW_PROPERTIES View;
		View.dwViewId        = titleDefinedLeaderboard;
		View.pProperties     = Skill;
		View.dwNumProperties = 0;

		// Always update GAMES_WON property
		Skill[ View.dwNumProperties ].dwPropertyId  = PROPERTY_GAMES_WON;
		Skill[ View.dwNumProperties ].value.i64Data = won_game ? 1 : 0;
		Skill[ View.dwNumProperties ].value.type    = XUSER_DATA_TYPE_INT64;
		View.dwNumProperties++;

		if (tied_game)
		{
			Skill[ View.dwNumProperties ].dwPropertyId  = PROPERTY_GAMES_TIED;
			Skill[ View.dwNumProperties ].value.i64Data = 1;
			Skill[ View.dwNumProperties ].value.type    = XUSER_DATA_TYPE_INT64;
			View.dwNumProperties++;
		}
		if (lost_game)
		{
			Skill[ View.dwNumProperties ].dwPropertyId  = PROPERTY_GAMES_LOST;
			Skill[ View.dwNumProperties ].value.i64Data = 1;
			Skill[ View.dwNumProperties ].value.type    = XUSER_DATA_TYPE_INT64;
			View.dwNumProperties++;
		}


		if( Network.GetSession()->IsValid() )
		{
			HRESULT hr = Network.GetSession()->WriteStats( m_xuid, 1, &View, NULL );
			ASSERT( hr == S_OK );
		}
	}
*/
}

void Player::WriteToStatsLeaderboard()
{
/*
	int controller = GetControllerIndex();
	if( controller == -1 )
	{
		ERROR( "Told to write leaderboard stats to a player without a controller!" );
		return;
	}
	ASSERT( m_xuid != INVALID_XUID );

	bool on_live = SignIn.IsSignedInToLive( GetControllerIndex() );

	// Only write to leaderboards if we'll be able to clear our profile settings at the same time
	TitleProfileSettings *title_settings = GetProfileSettings();
	if( on_live && Network.GetSession()->IsValid() && (title_settings != NULL) && title_settings->CanSaveSettings() )
	{
		// If we can save our profile settings and there's a valid session,
		// write to the leaderboard and reset our stats
		const ProfileSettings &settings = title_settings->GetProfileSettings();

		XUSER_PROPERTY Skill[HiddenStat::NUM_STATS];
		int count = 0;

		// Always increment the count of how many times we've written to this leaderboard
		Skill[count].dwPropertyId = PROPERTY_STATSWRITES;
		Skill[count].value.i64Data = 1;
		Skill[count].value.type   = XUSER_DATA_TYPE_INT64;
		count++;

		// Go through all our hidden stats and only update the ones that have changed
		for( int i = 0; i < HiddenStat::NUM_STATS; i++ )
		{
			HiddenStat stat = (HiddenStat)i;
			int delta = settings.m_hiddenStats.GetStat( stat );
			if( delta != 0 )
			{
				Skill[count].dwPropertyId = HiddenStats.GetLeaderboardPropertyFromStat( stat );
				Skill[count].value.nData = delta;
				Skill[count].value.type = XUSER_DATA_TYPE_INT32;
				count++;
			}
		}

		ASSERT( count <= countof(Skill) );

		XSESSION_VIEW_PROPERTIES View;
		View.dwViewId        = STATS_VIEW_STATS;
		View.pProperties     = Skill;
		View.dwNumProperties = count;		// number of properties to write

		HRESULT hr = Network.GetSession()->WriteStats( m_xuid, 1, &View, NULL );
		ASSERT( hr == S_OK );
		if( hr == S_OK )
		{
			// If we successfully wrote to the leaderboard, clear the hidden stats in our profile
			title_settings->ResetHiddenStats();
		}
	}
	
	if( title_settings != NULL )
	{
		// Always set profile settings to dirty becuase even if they weren't
		// just cleared, they were updated when the match started
		title_settings->SetDirty();
	}
*/
}

//-----------------------------------------------------------------------------

#include "UI\HudEvent.h"

void Player::CaptureTown(BuildingFacet* city)
{
	ASSERT(Network.IsServer());
	ASSERT(city->GetShape() == BuildingFacet::ShapeEnum::Town);
    CombatFacet* fighter = city->GetParent()->GetFacet<CombatFacet>();

	ASSERT(fighter != NULL);
    if (fighter == NULL)
        return;

	TeamId team = GetTeam();
	TeamId fighterTeam = fighter->GetTeam();

	ASSERT_MESSAGE( fighterTeam != team, "Should we be telling a player to capture a city they already own?" );
	if( fighterTeam == team )
		return;

	// Award achievement if we capture a town another team plundered
	TeamId first_team_to_plunder_city = city->GetFirstTeamToPlunder();
	if (first_team_to_plunder_city.IsValid() &&
		first_team_to_plunder_city != team &&
		first_team_to_plunder_city != TeamId::Neutral)
	{
		Router.AwardAchievement( this, Achievement::CherryPicker );
	}

	Router.SoundCue( AudioCue::TownCaptured, team, AUDIO_POSITION_NONE );

	HudEvent hev(HudEvent::TownCaptured,m_ship,city->GetParent());
	Router.SendHudEvent(hev);

    // player takes over town
	Router.TakeControl( city, team );
    // give minimal offense/defense capabilities
	city->SetUpgradeLevel( TownUpgrade::Zero ); // sets max health and num cannons
    fighter->SetHealth(Config.TownHealthAfterPlayerCapture);
    fighter->StopAddingHealthOverTime();
}

Vector4 Player::GetCursorWorldPosition()
{
	if (m_ship != NULL)
	{
		PlayerFacet* pf = m_ship->GetFacet<PlayerFacet>();
		if (pf != NULL)
		{
			return pf->GetCursorWorldPosition();
		}
	}
	return Vector4::Zero;
}

Point Player::GetCursorHexPosition()
{
	if (m_ship != NULL)
	{
		PlayerFacet* pf = m_ship->GetFacet<PlayerFacet>();
		if (pf != NULL)
		{
			return pf->GetCursorHexPosition();
		}
	}
	return Point(0,0);
}

//-----------------------------------------------------------------------------

void Player::JoinMap()
{
	Point start = GetShip()->GetHexPosition();

	if (Network.IsServer())
	{
		TeamId team = GetTeam();
		BuildingFacet* lair = EntityManager.FindBase( team );
		if (lair == NULL)
		{
			lair = World.PickEmptyBase();
			if (lair != NULL)
			{
				// change to player's team
				Router.TakeControl( lair, team );
			}
			else
			{
				WARNING("JoinMap: no bases, use random spawning.\n");
			}
		}
		start = GetSpawnPosition( team, m_ship );
	}

	Router.RelocatePlayer(this, start);
}

//-----------------------------------------------------------------------------

void Player::HandlePacket(const class RelocatePlayerPacket& packet)
{
	JumpTo(packet.m_shipPos);
	// Todo: use direction angle?
}

//-----------------------------------------------------------------------------

void Player::HandlePacket(const PickupCargoPacket& packet)
{
	ResourceType resource = packet.m_resourceType;
    Point pos = packet.m_point;
	if (pos != Point::Invalid)
	{
		Vector4 world_pos = World.Map.WorldPosFromTile(pos);
		Cargo::GiveCargoParticleEffect(resource, world_pos);
	}
	else // resource production only plays sound effect
	{
		// OPTIONAL: we could show a visual effect on every town you own that produces this resource
	}

    // custom ch-ching sound based on type of loot
	Audio.Instance.PlayCue(ResourceManager::GetSound(resource));
}

//-----------------------------------------------------------------------------

void Player::HandlePacket(const RequestShopPurchasePacket& packet)
{
	ASSERT(GetPlayerId() == packet.m_shopperId);
	ASSERT_MESSAGE(Network.IsServer(), "Only server should be handling Shop Purchase Requests");

	ShopFacet* shop = NULL;

	// check for Resource shop
	{
		BaseEntity* entity = World.Map.GetEntity( packet.m_shopXY );
		if (entity != NULL)
		{
			shop = entity->GetFacet<ShopFacet>();
		}
	}

	// check for Building shop
	if (shop == NULL)
	{
		EntityVector elist;
		EntityManager.FindEntities( packet.m_shopXY, elist );
		FOREACH(EntityVector, elist, it)
		{
			BaseEntity* entity = *it;
			shop = entity->GetFacet<ShopFacet>();
			if (shop != NULL)
			{
				break;
			}
		}
	}

	if (shop == NULL)
	{
		ERROR("RequestShopPurchase: unknown shop?\n");
		Router.ShoppingResponse(this, false, Good::None);
		return;
	}

	Good good = shop->GetGood( packet.m_itemIndex );
	
	// The server can go ahead and make the purchase
	bool purchased = BuyLoot(shop, good, true);

	// Propagate any changes that buying loot may have caused
	NetworkUpdate();

	// Specifically tell buyer whether or not the purchase request went through
	Router.ShoppingResponse(this, purchased, good);
}

//-----------------------------------------------------------------------------

void Player::HandlePacket(const ShoppingResponsePacket& packet)
{
	ASSERT(m_playerId == packet.m_shopperId);

	if (IsLocal() == false)
	{
		ERROR("Shopping responses should only be sent to the player who requested them\n");
		return;
	}

	ASSERT(m_shoppingDisabledWaitingForServerResponse);
	m_shoppingDisabledWaitingForServerResponse = false;

	if (bool(packet.m_buySuccessful))
	{
		Good good = Good::FromByte( packet.m_goodId );
		Vector4 cursor = GetCursorWorldPosition();
		BuyEffects(good, cursor);
		// Todo: Sounds for successful buys? Sound per type of thing purchased?
	}
	else
	{
		Audio.Instance.PlayCue(AudioCue::ShopPurchaseUnsuccessful);
	}
}

//-----------------------------------------------------------------------------

void Player::HandlePacket(const RequestUseCardPacket& packet)
{
	ASSERT(Network.IsServer());
	TeamId target = TeamId::Invalid;
	CurseCard::Result result = CurseCard::CardFailed;
	if (m_card.IsValid())
	{
		ResourceType res = m_card.GetResourceType();
		// handle case with more than 2 teams
		target = CurseCard::FindMost(res, this->GetTeam());
		result = m_card.Activate(this, target, packet.m_cursorXY);
		if (result != CurseCard::CardUsed)
		{
			// failed or cancelled -> no target
			target = TeamId::Invalid;
		}
	}
	Router.UseCard(this, target, result);
}

//-----------------------------------------------------------------------------

/// <summary>
/// only used for client effects
/// </summary>
void Player::HandlePacket(const UseCardPacket& packet)
{
	CurseCard::Result result = (CurseCard::Result)packet.m_result.ToByte();

	// Todo: implement rules for who hears what sounds?
	bool shouldPlay = IsLocal() && IsHuman();
    if (shouldPlay)
    {
		switch (result)
		{
		case CurseCard::CardFailed:
			Audio.Instance.PlayCue(AudioCue::CardFizzle);
			break;
		case CurseCard::CardUsed:
			// Todo: custom sound per card?
			Audio.Instance.PlayCue(AudioCue::CardActivate);
			break;
		case CurseCard::CardCancel:
			Audio.Instance.PlayCue(AudioCue::InvalidClick);
			break;
		}
    }

// We can't show this effect because it has +1 baked into the particles
// and we don't have a +2 version (or even know the right number to display)
#if 0
	if( Network.IsServer() && (result == CurseCard::CardUsed) )
	{
		ResourceType type = m_card.GetResourceType();
		if( (type == ResourceType::Gold) || (type == ResourceType::Rum) || (type == ResourceType::Wood) )
		{
			Router.PickupCargoFX( this, type, GetHexPosition() );
		}
	}
#endif

	if (result != CurseCard::CardCancel)
	{
		m_card.Clear();
	}

#if 0
	ResourceType res = m_card.GetResourceType();

    if (Network.IsServer())
    {
		// TODO: Hud messages?
        if (target != NULL) // Todo: card wasted message?
        {
			Game.Send( HudEvent(HudEvent.EventType.CurseSteal, this, target, res.ToString()) );
        }
        else
        {
			Game.Send( HudEvent(HudEvent.EventType.CardFailed, this, target, res.ToString()) );
        }
    }
#endif
}

//-----------------------------------------------------------------------------

void Player::Handle(const NetByte& netCharacterId)
{
	int characterId = netCharacterId.ToByte();
	if (characterId != InitPlayerPacket::InvalidAI)
	{
		// Clients only need to set the gamertag
		const AICharacter* ch = AICharacterManager::GetCharacter( characterId );
		if (ch != NULL)
		{
			SetGamerTag( ch->GetDisplayName() );
		}
	}
}

void Player::HandlePacket(const UpdatePlayerPacket& packet)
{
	ASSERT(GetPlayerId() == packet.m_playerId);

	m_card.Initialize( packet.m_card.ToByte() );

	int armorIndex = Good::UpgradeToIndex( Good::ShipArmor );
	int cannonIndex = Good::UpgradeToIndex( Good::ShipCannon );
	int speedIndex = Good::UpgradeToIndex( Good::ShipSpeed );

	// Todo: private SetNumUpgrades() function?
	m_upgrades[armorIndex] = packet.m_armor;
	m_upgrades[cannonIndex] = packet.m_cannon;
	m_upgrades[speedIndex] = packet.m_speed;

	Handle( packet.m_characterId );

	UpdateShipModels();
}

//-----------------------------------------------------------------------------

void Player::HandlePacket(const TeamChangePacket& packet)
{
	ASSERT( packet.m_teamId.m_value.IsValid() );
	TeamId team = packet.m_teamId;
	SetTeam( team );
}

void Player::HandlePacket(
	const class VoiceDeviceChangePacket &packet)
{
	// ignored for local players
	if (!IsLocal())
	{
		m_hasVoice= packet.m_hasVoiceDevice;
	}
	if (Network.IsServer())
	{
		// propagate to all clients
		Network.SendToOthers(packet);
	}
	
	return;
}

//

#include <direct.h>
#include <shlobj.h>
#include <io.h>

//

extern std::string g_CDKey;
extern bool g_ForceCDKeyEntry;

//

void Player::HandlePacket( const class PlayerBootedPacket &packet )
{
	Player *player= PlayerManager.FindPlayer(packet.m_playerId);
	
	if (player!=NULL)
	{
		if (player->IsLocal())
		{
			PlayerBootReason reason = (PlayerBootReason) int(packet.m_bootReason);
			switch ( reason )
			{
				case PlayerBootReason::PBR_HOST_CHOICE:
					Debug::Print( "MP client booted by host\n" );
					DisplayAlertDialog(player->GetControllerIndex(), NULL, AlertDialogStyle::OK, IDS_ALERT_BOOTED_FROM_THE_GAME);
					break;

				case PlayerBootReason::PBR_INVALID_CD_KEY:		
					Debug::Print( "MP client booted because of invalid CD key\n" );
					DisplayAlertDialog(player->GetControllerIndex(), NULL, AlertDialogStyle::OK, IDS_ALERT_BOOTED_CD_KEY);

				// TODO: delete cdkey.txt from user directory, or prompt to re-enter CD key
					g_CDKey.clear();
					g_ForceCDKeyEntry = true;
					Global.ChangeGameMode( TitleMode::StaticClassId() );
					break;
			}
		
			NetConnection * con = Network.GetServer();
			if ( con )
			{
				con->SetDead();
			}
		}
	}
	
	return;
}

//-----------------------------------------------------------------------------

void Player::HandlePacket(const class SetFullLobbyMemberPacket& packet)
{
	ASSERT( packet.m_playerId == GetPlayerId() );
	if (packet.m_playerId == GetPlayerId())
	{
		m_fullLobbyMember = packet.m_fullLobbyMember;
	}
}

//-----------------------------------------------------------------------------

Point Player::GetDestination()
{
	if (m_ship != NULL)
	{
		PathFindFacet *path = m_ship->GetFacet<PathFindFacet>();
		if( path != NULL )
		{
			return path->GetDestination();
		}
		return m_ship->GetHexPosition();
	}
	ERROR("Player does not have a Map position!\n");
	return Point(0,0); // Invalid
}

//-----------------------------------------------------------------------------

bool Player::IsFullLobbyMember()
{
#if 1
	// Everyone is always a full lobby member
	return true;
#else
	// If not in matchmaking, everyone is a full lobby member.
	// If in matchmaking, look at the player's flag
	return (!Matchmaking.IsStarted() || m_fullLobbyMember);
#endif
}

//-----------------------------------------------------------------------------

XuiHud* Player::GetHudInstance()
{
	if( m_hud )
	{
		return XuiHud::FromObject( m_hud );
	}

	return NULL;
}

//-----------------------------------------------------------------------------

void Player::AllocRemote(TeamId teamId)
{
	TeamId team = Team::AllocJoin(teamId);
	SetTeam( team );
	m_local = false;
	m_hasVoice= false;
}
void Player::AllocLocal()
{
	SetTeam( Team::AllocId() );
	m_local = true;
	m_hasVoice= false;
}
void Player::InitRemote(TeamId team)
{
	SetTeam( team );
	m_local = false;
	m_hasVoice= false;
}

//-----------------------------------------------------------------------------
// Helper function
//-----------------------------------------------------------------------------

Player* ToPlayer(BaseEntity* entity)
{
	if (IsPlayer(entity))
	{
		PlayerFacet* pf = entity->GetFacet<PlayerFacet>();
		if (pf != NULL)
		{
			return pf->GetPlayer();
		}
	}
	return NULL;
}
