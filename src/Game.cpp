#include "stdafx.h"
#include "Game.h"
#include "Player\PlayerManager.h"
#include "Player\Adventure.h"
#include "Modes\PlayMode.h"
#include "Modes\LobbyMode.h"
#include "Network\NetSession.h"
#include "Network\NetConnection.h"
#include "Network\Packets.h"
#include "Network\SignIn.h"
#include "UI\Tutorial.h" // IScript
#include "UI\StringTable.h"
#include "Modes\TitleMode.h"
#include "Live\Matchmaking.h"
#include "Xui\CustomXuiDialog.h"
#include "Xui\XuiNotSignedIn.h"
#include "Xui\XuiLobbyList.h"
#include "World\World.h"
#include "Xui\XuiGameOver.h"
#include "Modes\MapEditorMode.h"
#include "Live\Invite.h"

// Todo: Maximum number of a single resource that a team can hold?
const int MAX_RESOURCE = 99;


// Singleton
GameClass Game;

static GameLobby gGameLobby;

//-----------------------------------------------------------------------------
// GameClass
//-----------------------------------------------------------------------------

GameClass::GameClass()
{
	ASSERT(this == &Game); // Enforce single instance!

	EditorMode = false;
	m_bIsAdventure = false;
	m_status = None;
	ResetWinner();
	Settings.SetDefaults(); // intentionally not included in Reset()
	Tutorial = NULL;
	m_location = MainMenu;
	m_locationUser = XUSER_INDEX_ANY;
	m_pausedUser= false;
	m_pausedXboxGuide= false;
}

GameClass::~GameClass()
{
}

//-----------------------------------------------------------------------------

void GameClass::ResetWinner()
{
	WinningTeam = TeamId::Invalid;
}

//-----------------------------------------------------------------------------

void GameClass::UpdateProfile()
{
	Player* player = PlayerManager.FindPlayer( m_lobbyOwner );
	if (player != NULL)
	{
		TitleProfileSettings* title = player->GetProfileSettings();
		if (title)
		{
			// make sure the changes are saved
			title->ChangeSettings( Settings );
		}
	}
}

#include "World\MapManager.h"

void GameClass::UseProfileSettings( BYTE userIndex )
{
	UserData *user = UserManager.GetUser( userIndex );
	if (user != NULL)
	{
		TitleProfileSettings *title_settings = user->GetProfileSettings();
		if (title_settings != NULL)
		{
			UseProfileSettings( title_settings->GetProfileSettings() );
		}
	}
}

void GameClass::UseProfileSettings( const ProfileSettings &settings )
{
	Config.TitleSafeWidthPercent = settings.TitleSafeWidth;
	Config.TitleSafeHeightPercent = settings.TitleSafeHeight;
	Audio.Instance.SetProfileVolume( settings.m_volume );

	// only the server profile matters in a network game
	// and only in non-matchmaking games
	// and only if we're not in the map editor
	if (Network.IsServer() &&
		(Matchmaking.IsStarted() == false) &&
		(Global.GetActiveMode()->GetClassId() != MapEditorMode::StaticClassId()) )
	{
		MapId mapId = settings.LastMap;
		const MapInfo* info = MapManager.Find( mapId );
		if (info != NULL)
		{
			Settings.ChangeMap( mapId );
		}
	}
}

//-----------------------------------------------------------------------------

bool GameClass::CanSeePlayerDetails( PlayerId playerId )
{
	bool player_details_visible = true;

	Player *player = PlayerManager.FindPlayer(playerId);
	if (player == NULL)
	{
		ERROR( "Couldn't find player" );
		player_details_visible = false;
	}
	else if (!player->IsLocal())
	{
		// Remote player's details are visible if our lobby owner and the
		// remote player are both full lobby members
		Player *lobby_owner = PlayerManager.FindPlayer(Game.GetLobbyOwner());
		player_details_visible = (lobby_owner != NULL) && lobby_owner->IsFullLobbyMember() && player->IsFullLobbyMember();
	}

	return player_details_visible;
}

//-----------------------------------------------------------------------------

void GameClass::SetLobbyOwner(PlayerId playerId)
{
	if (playerId != m_lobbyOwner)
	{
		m_lobbyOwner = playerId;
//		ProfileChanged();
	}
}

//-----------------------------------------------------------------------------

void GameClass::CheckScore()
{
	// only server determines end of game
	if (Network.IsServer())
	{
		if( IsOver() )
		{
			return;
		}

		if( Game.IsAdventure() && Adventure.UseAltRules())
		{
			if( Adventure.UpdateRules() )
			{
				return; //if it returned true then we are not supposed to process the standard victory conditions.
			}
		}

		// If play mode started with multiple teams, set the winner if there's
		// only one team remaining
		GameMode *mode = Global.GetActiveMode();
		if ((mode != NULL) && (mode->GetClassId() == PlayMode::StaticClassId()))
		{
			PlayMode *play_mode = (PlayMode*)mode;
			if (play_mode->StartedWithMultipleTeams())
			{
				TeamList teams = Team::GetActiveTeams();
				if (teams.size() == 1)
				{
					// If there's only one team remaining, consider it a stalemate
					// if they don't have any towns, otherwise grant the win
					TeamId winning_team = (Team::GetScore(teams[0]) == 0) ? TeamId::Invalid : teams[0];
					Router.SetWinner( winning_team );
					return;
				}
			}
		}

		TeamRankList winning_teams;
		GetWinningTeams( winning_teams );
		if( winning_teams.empty() )
		{
			ASSERT_MESSAGE( PlayerManager.NumPlayers() == 0, "This should only happen if there aren't any players left in the game" );
			return;
		}

		int winning_score = winning_teams[0].m_score;
		
		float elapsed_time = Global.GetElapsedGameTime();

		if( ((Game.Settings.TownPoints > 0) && (winning_score >= Game.Settings.TownPoints)) ||
			((Game.Settings.TimeLimit > 0) && (elapsed_time >= Game.Settings.TimeLimit * 60)) )
		{
			int numTeams = winning_teams.size();
			if( numTeams == 1 )
			{
				Router.SetWinner( winning_teams[0].m_teamId );
			}
			else if( numTeams > 1 )
			{
				// Tie game no specific winner.
				Router.SetWinner( TeamId::Invalid );
			}
		}
	}
}

//-----------------------------------------------------------------------------

void GameClass::GetTeamRanks( TeamRankList &teamRanks )
{
	TeamList teams = Team::GetActiveTeams();
	for( unsigned i = 0; i < teams.size(); i++ )
	{
		TeamId id = teams[i];
		if( id.IsValid() ) //is this redundant? can get active teams return an invalid id?
		{
			TeamRank teamRank;
			teamRank.m_teamId = id;
			teamRank.m_score = Team::GetScore(id);
			teamRank.m_rank = 0;
			TeamRankList::iterator it = teamRanks.begin();
			for( ; it != teamRanks.end(); it++ )
			{
				if( teamRank.m_score > it->m_score )
				{
					break;
				}
			}
			teamRanks.insert( it, teamRank );
		}
	}

	int rankNum = 0;
	int lastScore = -1;
	for( unsigned i=0; i<teamRanks.size(); ++i )
	{
		TeamRank & teamRank = teamRanks[i];
		if( lastScore != teamRank.m_score )
		{
			lastScore = teamRank.m_score;
			++rankNum;
		}

		teamRank.m_rank = rankNum;
	}
}

//-----------------------------------------------------------------------------

void GameClass::GetWinningTeams( TeamRankList &teamRanks )
{
	GetTeamRanks( teamRanks );

	// Clip off all teams that aren't ranked #1
	for (unsigned i = 0; i < teamRanks.size(); i++)
	{
		if (teamRanks[i].m_rank != 1)
		{
			teamRanks.resize( i );
			break;
		}
	}
}

//-----------------------------------------------------------------------------

void GameClass::HandlePacket(const GameOverPacket& packet)
{
	if (m_status == Playing)
	{
		ASSERT( !IsOver() );
		ASSERT( WinningTeam == TeamId::Invalid );
		WinningTeam = packet.m_teamId;
		SetStatus( PostGame );
	}
	else
	{
		ERROR("GameOver received in wrong game state?\n");
	}
}

//-----------------------------------------------------------------------------

void GameClass::HandlePacket(const SetMapPacket& packet)
{
	MapId mapId = packet.m_mapId;

	if (Game.GetStatus() != GameClass::Lobby &&
		Game.GetStatus() != GameClass::None)	// okay to receive packet before we enter lobby if we're searching
	{
		ERROR("SetMap received outside lobby?\n");
		return;
	}

	if (!MapManager.IsLoaded(mapId))
	{
		// Tell game lobby to set the map we were just told about
		if (!Network.IsServer())
		{
			GameLobby::Get().SetMapToSet(mapId);
		}
		else
		{
			Settings.ChangeMap( mapId );
		}
		// Make sure original maps are loaded immediately for challenges. 
		GameLobby::Get().UpdateMapLoading();
	}
}


void GameClass::InitializeTeamCargo(
	void)
{
	long gold= Game.Settings.Gold;
	long rum= Game.Settings.Rum;
	long wood= Game.Settings.Wood;
	TeamList teamList= Team::GetActiveTeams();
	
	FOREACH(TeamList, teamList, iterator)
	{
		TeamId team = *iterator;
		TeamCargo* teamCargo = Team::GetTeamCargo( team );
		if (teamCargo != NULL)
		{
			teamCargo->Reset();

			Cargo *inventory = teamCargo->GetCargo();
			if (inventory != NULL)
			{
				inventory->Clear();
				inventory->Set(ResourceType::Gold, gold);
				inventory->Set(ResourceType::Wood, wood);
				inventory->Set(ResourceType::Rum, rum);
			}
		}
	}
	
	return;
}

bool GameClass::BootPlayerFromGame(
	PlayerId pid)
{
	bool success= false;
	
	if (pid!=PlayerId::Invalid &&
		Network.IsServer())
	{
		Player *player= PlayerManager.FindPlayer(pid);
		
		if (player!=NULL && !player->IsLocal())
		{
			NetConnection *connection= Network.FindConnection(pid);
			
			if (connection!=NULL)
			{
				Router.NotifyPlayerBooted(pid, PlayerBootReason::PBR_HOST_CHOICE);
				// buh-bye
				connection->Destroy();
				success= true;
			}
		}
	}
	
	return success;
}

//-----------------------------------------------------------------------------
// GameSettings
//-----------------------------------------------------------------------------

void GameSettings::HandlePacket(const GameSettingsPacket& packet)
{
	Map = packet.m_mapFile; // the map has to be loaded externally
	TownPoints = packet.m_townPoints;
	TimeLimit = packet.m_timeLimit;
	Gold = packet.m_gold;
	Rum = packet.m_rum;
	Wood = packet.m_wood;
	Curses = packet.m_curses;
	SpawnVillages = packet.m_spawnVillages;
	SpawnFrigates = packet.m_spawnFrigates;
	SpawnCrates = packet.m_spawnCrates;
}

//-----------------------------------------------------------------------------

void GameSettings::SetDefaults()
{
	Map = MapId::Invalid;	// use default

	TownPoints		= 6;
	TimeLimit		= 15;	// Default time limit of 15 minutes
	AllowTies		= false;

	InitialSpeed	= 0;
	InitialArmor	= 0;
	InitialCannons	= 0;

	Gold			= 0;
	Rum				= 0;
	Wood			= 0;

	SpawnCrates		= 2;	// Todo: Config.SpawnCrates;
	SpawnVillages	= 4;	// Todo: Config.SpawnVillages;
	SpawnFrigates	= 2;	// Todo: Config.SpawnFrigates;
	Curses			= 25;	// percentage

	MaxShipUpgrades = 9;
	MaxTownUpgrades = 2;

	GhostShip = true;
	PowderKeg = true;
	Whirlpool = true;
	Pilfery = true;

	SkyIndex = 0;
}

//-----------------------------------------------------------------------------

void GameSettings::ChangeMap( MapId newMap )
{
	if (newMap != Map)
	{
		SetDefaults();
		Map = newMap;
		const MapInfo* info = MapManager.Find( newMap );
		if (info != NULL)
		{
			Initialize( newMap, info->GetMapFile() );
		}
		else
		{
			WARNING( "Map not found? %s", newMap.ToString() );
		}
	}
}

//-----------------------------------------------------------------------------

#include "World\MapManager.h"

void GameSettings::Validate()
{
	if (!Map.IsValid())
	{
		if (MapManager.NumMaps() == 0)
		{
			MapManager.Search(); // load official maps
		}
		if (MapManager.NumMaps() > 0)
		{
			MapId mapId = MapManager.GetDefaultMap();
			ChangeMap( mapId );
		}
	}

	const int MAX_SPAWNS = 20;

	const int MAX_TOWN_UPGRADES = 2;

	const int MAX_TIME_LIMIT = 60; // minutes

	// Number of slots for an upgrade type.
	const int NUM_UPGRADES = 3;

	// Total upgrades for armor,speed,cannon.
	const int TOTAL_UPGRADES = 3*NUM_UPGRADES;

	TownPoints = Math::Clamp<int>( TownPoints, 0, NUM_TOWN_LIMIT ); // Todo: how many towns on map?
	TimeLimit = Math::Clamp<int>( TimeLimit, 0, MAX_TIME_LIMIT );
	AllowTies = (bool)AllowTies;

	InitialSpeed = Math::Clamp<int>( InitialSpeed, 0, NUM_UPGRADES );
	InitialArmor = Math::Clamp<int>( InitialArmor, 0, NUM_UPGRADES );
	InitialCannons = Math::Clamp<int>( InitialCannons, 0, NUM_UPGRADES );

	Gold = Math::Clamp<int>( Gold, 0, MAX_RESOURCE );
	Rum = Math::Clamp<int>( Rum, 0, MAX_RESOURCE );
	Wood = Math::Clamp<int>( Wood, 0, MAX_RESOURCE );

	SpawnCrates = Math::Clamp<int>( SpawnCrates, 0, MAX_SPAWNS );
	SpawnVillages = Math::Clamp<int>( SpawnVillages, 0, MAX_SPAWNS );
	SpawnFrigates = Math::Clamp<int>( SpawnFrigates, 0, MAX_SPAWNS );
	Curses = Math::Clamp<int>( Curses, 0, 100 );

	MaxShipUpgrades = Math::Clamp<int>( MaxShipUpgrades, 0, TOTAL_UPGRADES );
	MaxTownUpgrades = Math::Clamp<int>( MaxTownUpgrades, 0, MAX_TOWN_UPGRADES );

	GhostShip = (bool)GhostShip;
	PowderKeg = (bool)PowderKeg;
	Whirlpool = (bool)Whirlpool;
	Pilfery = (bool)Pilfery;

	// TODO: Clamp sky index to a known good value.
	SkyIndex = SkyIndex;
}

//-----------------------------------------------------------------------------

void GameSettings::Initialize(MapId mapId, const MapFile& mapFile)
{
	Map = mapId;
	for (unsigned i=0; i<mapFile.m_settings.m_list.size(); ++i)
	{
		const MapSetting& set = mapFile.m_settings.m_list[i];
		switch (set.Id)
		{
		case MapSetting::ID_TOWN_POINTS:	TownPoints = set.Value; break;
		case MapSetting::ID_TIME_LIMIT:		TimeLimit = set.Value; break;
		case MapSetting::ID_ALLOW_TIES:		AllowTies = (set.Value != 0); break;
		case MapSetting::ID_SPEED:			InitialSpeed = set.Value; break;
		case MapSetting::ID_ARMOR:			InitialArmor = set.Value; break;
		case MapSetting::ID_CANNON:			InitialCannons = set.Value;	break;
		case MapSetting::ID_GOLD:			Gold = set.Value; break;
		case MapSetting::ID_RUM:			Rum = set.Value; break;
		case MapSetting::ID_WOOD:			Wood = set.Value; break;
		case MapSetting::ID_CURSES:			Curses = set.Value; break;
		case MapSetting::ID_SPAWN_CRATES:	SpawnCrates = set.Value; break;
		case MapSetting::ID_SPAWN_VILLAGES:	SpawnVillages = set.Value; break;
		case MapSetting::ID_SPAWN_FRIGATES: SpawnFrigates = set.Value; break;
		case MapSetting::ID_SHIP_UPGRADES:	MaxShipUpgrades = set.Value; break;
		case MapSetting::ID_TOWN_UPGRADES:	MaxTownUpgrades = set.Value; break;
		case MapSetting::ID_ALLOW_GHOSTSHIP: GhostShip = (set.Value != 0); break;
		case MapSetting::ID_ALLOW_POWDERKEG: PowderKeg = (set.Value != 0); break;
		case MapSetting::ID_ALLOW_WHIRLPOOL: Whirlpool = (set.Value != 0); break;
		case MapSetting::ID_ALLOW_PILFERY: Pilfery = (set.Value != 0); break;
		case MapSetting::ID_SKY_INDEX:		SkyIndex = set.Value; break;


		default:
			// Ex. ignore maps with old Iron settings
			WARNING("MapSetting (0x%X) is not supported?\n", set.Id);
			break;
		}
	}
	Validate();
}

//-----------------------------------------------------------------------------

void GameSettings::Write(MapFile& mapFile)
{
	mapFile.m_settings.m_list.clear();
	mapFile.m_settings.Set( MapSetting::ID_TOWN_POINTS, TownPoints);
	mapFile.m_settings.Set( MapSetting::ID_TIME_LIMIT, TimeLimit);
	mapFile.m_settings.Set( MapSetting::ID_ALLOW_TIES, AllowTies ? 1:0);
	mapFile.m_settings.Set( MapSetting::ID_SPEED, InitialSpeed );
	mapFile.m_settings.Set( MapSetting::ID_ARMOR, InitialArmor );
	mapFile.m_settings.Set( MapSetting::ID_CANNON, InitialCannons );
	mapFile.m_settings.Set( MapSetting::ID_GOLD, Gold);
	mapFile.m_settings.Set( MapSetting::ID_RUM, Rum);
	mapFile.m_settings.Set( MapSetting::ID_WOOD, Wood);
	mapFile.m_settings.Set( MapSetting::ID_CURSES, Curses);
	mapFile.m_settings.Set( MapSetting::ID_SPAWN_CRATES, SpawnCrates);
	mapFile.m_settings.Set( MapSetting::ID_SPAWN_VILLAGES, SpawnVillages);
	mapFile.m_settings.Set( MapSetting::ID_SPAWN_FRIGATES, SpawnFrigates);
	mapFile.m_settings.Set( MapSetting::ID_SHIP_UPGRADES, MaxShipUpgrades);
	mapFile.m_settings.Set( MapSetting::ID_TOWN_UPGRADES, MaxTownUpgrades);
	mapFile.m_settings.Set( MapSetting::ID_ALLOW_GHOSTSHIP, GhostShip ? 1:0);
	mapFile.m_settings.Set( MapSetting::ID_ALLOW_POWDERKEG, PowderKeg ? 1:0);
	mapFile.m_settings.Set( MapSetting::ID_ALLOW_WHIRLPOOL, Whirlpool ? 1:0);
	mapFile.m_settings.Set( MapSetting::ID_ALLOW_PILFERY, Pilfery ? 1:0);
	mapFile.m_settings.Set( MapSetting::ID_SKY_INDEX, SkyIndex );
}

/* ---------- LobbySlot */

LobbySlot::LobbySlot() :
	mIndex(-1),
	mState(Closed),
	mPlayerId(PlayerId::Invalid),
	mText(NULL)
{
	return;
}

void LobbySlot::Initialize(
	long index)
{
	mIndex= index;
	mText= NULL;
	mPlayerId= PlayerId::Invalid;
	// keep state from previous session?
	
	return;
}

void LobbySlot::SetPlayer(
	PlayerId pid)
{
	if (pid!=mPlayerId)
	{
		if (mState!=Closed)
		{
			mPlayerId= pid;
		}
		else
		{
			if (pid == PlayerId::Invalid)
			{
				mPlayerId= pid;
			}
			else
			{
				ERROR("cannot set player for closed slot");
			}
		}
	}
	
	return;
}

void LobbySlot::SetState(
	SlotState state)
{
	if (state != mState)
	{
		mState= state;
	}
	
	return;
}

const WCHAR *LobbySlot::GetText(
	void)
{
	const WCHAR *text= mText;
	Player *player= PlayerManager.FindPlayer(mPlayerId);
	
	if (player != NULL)
	{
		if (Game.CanSeePlayerDetails(mPlayerId))
		{
			text= player->GetGamerTag();
		}
		else
		{
			text= StringTable::Lookup(IDS_MATCHMAKING_PLAYER_FOUND);
		}
	}
	else // Empty slot
	{
		DWORD stringId = IDS_UNKNOWN;
		switch (mState)
		{
			case Open:
				if (Matchmaking.IsStarted())
				{
					// Empty slots in matchmaking always show "Looking for player"
					stringId = IDS_MATCHMAKING_LOOKING_FOR_PLAYER;
				}
				else
				{
					// Server has option to add computer players, clients show "empty"
					stringId = Network.IsServer() ? IDS_SELECT_COMPUTER_PLAYER : IDS_PLAYER_NAME_NONE;
				}
				break;

			case Closed:
				stringId = IDS_GAME_CLOSED;
				break;
		}
		text = StringTable::Lookup(stringId);
	}
	
	return text;
}

void LobbySlot::Toggle(
	void)
{
	if (IsEmpty()) // you cannot change an occupied slot
	{
		long next= mState + 1;
		
		if (next == MaxState)
		{
			next= SlotState(0);
		}
		mState= SlotState(next);
#if 0
		if (mState == AI)
		{
			// Todo: side panel interface for AI selection?
			static long rnd= 0;
			long count= AICharacterManager::GetCharacterCount();
			long profileId = (rnd++ % count);
			NewPlayerAI(profileId);
		}
#endif
	}
	
	return;
}

const WCHAR *LobbySlot::FormatText(
	void)
{
	// old
	//wsprintfW(mFormatText, L"%d. %s", mIndex+1, GetText());
	// new
	wcsncpy_s(mFormatText, countof(mFormatText), GetText(), _TRUNCATE);
	
	return mFormatText;
}

Player *LobbySlot::NewPlayer(
	PlayerController *controller)
{
	Player *player= NULL;
	
	if (IsEmpty())
	{
		player= PlayerManager.NewPlayer(controller, TeamId::FromInt(0));
		
		if (player != NULL)
		{
			// Todo: Welcome Message!
			Network.GetSession()->PlayerJoin( player );
		}
	}
	
	return player;
}

Player *LobbySlot::NewPlayerAI(
	int profileId)
{
	Player *player= NULL;
	
	if (IsEmpty())
	{
		// Assign computer players to first team, let host assign them.
		TeamId team= TeamId::FromInt(0);
		player= PlayerManager.NewPlayerAI(profileId, team);
		
		if (player != NULL)
		{
			mPlayerId= player->GetPlayerId();
			// tell clients about new player
			Router.InitPlayer(player);
		}
	}
	
	return player;
}

void LobbySlot::RemovePlayer(
	void)
{
	Player *player= PlayerManager.FindPlayer(mPlayerId);
	
	if (player != NULL)
	{
		mPlayerId= PlayerId::Invalid;
		PlayerManager.RemovePlayer(player);
	}
	/*###stefan $REVIEW this is old behavior
	if (mState == AI)
	{
		long next= m_state+1;
		assert(next == Closed); // Todo: valid range?
		SetState(SlotState(next));
	}*/
	
	return;
}

/* ---------- GameLobby */
	
GameLobby::GameLobby(
	void) :
	mPlayers(),
	mCurrentPlayerCount(0),
	mCurrentSlotIndex(0),
	mDirtyList(false),
	mInitialized(false)
{
	// only one instance
	ASSERT(this==&gGameLobby);
	
	return;
}

GameLobby::~GameLobby(
	void)
{
	return;
}

void GameLobby::Initialize(
	void)
{
	PlayerList playerList;
	PlayerManager.GetPlayerList( playerList );
	
	mCurrentPlayerCount= countof(mPlayers);
    
	// Initialize player list
	for (unsigned playerIndex= 0; playerIndex<countof(mPlayers); playerIndex++)
	{
		mPlayers[playerIndex].Initialize(playerIndex);
		
		if (playerIndex < playerList.size())
		{
			PlayerId pid= playerList[playerIndex]->GetPlayerId();
			
			mPlayers[playerIndex].SetState(LobbySlot::Open);
			mPlayers[playerIndex].SetPlayer(pid);
		}
		else if (playerIndex < kMaximumGamePlayerCount) // Todo: default number of slots?
		{
			mPlayers[playerIndex].SetState(LobbySlot::Open);
		}
	}
	
	m_mapToSet = MapId::Invalid;

	if (!mInitialized)
	{
		// register player event callback handler
		FunctorSignal<GameLobby> func(this, &GameLobby::OnPlayerEvent);
		PlayerEvents.Request(func);

		// register update function
		Functor<GameLobby> updateFunctor(this, &GameLobby::OnUpdate);
		Timing.PerFrame.Request(updateFunctor);
	}
	
	// force a resort of the roster at least once
	MakeDirty();
	
	mInitialized= true;

	return;
}

void GameLobby::Dispose(
	void)
{
	if (mInitialized)
	{
		// unregister player event callback handler
		FunctorSignal<GameLobby> func(this, &GameLobby::OnPlayerEvent);
		PlayerEvents.Cancel(func);
		
		// unregister update function
		Functor<GameLobby> updateFunctor(this, &GameLobby::OnUpdate);
		Timing.PerFrame.Cancel(updateFunctor);
	}
	
	mInitialized= false;
	
	return;
}

PlayerId GameLobby::GetSelectedPlayer(
	void)
{
	LobbySlot *slot= FindSlot(GetSelectedIndex());
	PlayerId player= (slot!=NULL) ? slot->GetPlayer() : PlayerId::Invalid;
	
	return player;
}

void GameLobby::SetSelectedIndex(
	long selectedIndex)
{
	if (selectedIndex!=GetSelectedIndex() &&
		0<=selectedIndex && selectedIndex<countof(mPlayers))
	{
		long previousPlayerIndex= GetSelectedIndex();
		
		mCurrentSlotIndex= selectedIndex;
		LobbyList::UpdatePlayerListCursor(previousPlayerIndex, selectedIndex);
	}
	
	return;
}

void GameLobby::SetMapToSet(MapId mapId)
{
	m_mapToSet = mapId;
}

bool GameLobby::AddLocalPlayer(
	HXUIOBJ hUIObject,
	BYTE controllerIndex)
{
	bool success= false;
	LobbySlot *slot= FindSlot(PlayerClassification::Local);
	PlayerController *controller= PlayerManager.GetController(controllerIndex);
	
	if (slot!=NULL && controller!=NULL)
	{
		// Make sure that if we're in a LIVE game we don't
		// try to add users who are aren't on LIVE
		NetSession *session = Network.GetSession();
		bool okay_to_add = session->IsLocal() || session->IsSysLink();
		if (session->IsLive())
		{
			okay_to_add = SignIn.IsSignedInToLive(controllerIndex);
		}

		if (okay_to_add)
		{
			if (Network.IsServer())
			{
				// If we're the server, go ahead and add the player
				Audio.Instance.PlayCue(AudioCue::PlayerLogin);
				slot->NewPlayer(controller);
				success= true;
			}
			else
			{
				if (SignIn.IsSignedIn(controllerIndex))
				{
					// If we're not the server, send a JoinRequestPacket
					XNKID session_id= Network.GetSession()->GetSessionId();
					XNADDR xna= Network.GetXna();
					UserList user_list;
					user_list.push_back(controllerIndex);
					JoinRequestPacket packet(user_list, session_id, xna, JoinRequestType::StayConnectedIfFail);
					XUID xuid;
					XUserGetXUID(controllerIndex, &xuid);
					wchar_t wname[256];
					XUserGetName(controllerIndex, wname, countof(wname));
					//JoinRequestPacket packet(controllerIndex, session_id, xna, xuid, w_name);
					Network.SendToServer(packet);
					success= true;
				}
				else
				{
					DisplayAlertDialog(controllerIndex, hUIObject, AlertDialogStyle::OK, IDS_ERROR_UNABLE_TO_JOIN_GAME_NOT_SIGNED_IN);
				}
			}
		}
	}
	else
	{
		// It should be okay for this case to happen
		DisplayAlertDialog(controllerIndex, hUIObject, AlertDialogStyle::OK, IDS_ERROR_UNABLE_TO_JOIN_GAME_NOT_SIGNED_IN);
	}
	
	return success;
}

void GameLobby::RemoveLocalPlayer(
	BYTE controllerIndex)
{
	Player *player= PlayerManager.FindPlayerByControllerIndex(controllerIndex);
	
	if (player!=NULL)
	{
		player->SetQuit();
	}
	
	return;
}

int GameLobby::GetNumEmptySlots(PlayerClassification::Enum playerType)
{
	int slot_count = 0;
	
	for (long playerIndex= 0; playerIndex<mCurrentPlayerCount; playerIndex++)
	{
		if (mPlayers[playerIndex].IsEmpty() &&
			mPlayers[playerIndex].IsCompatible(playerType))
		{
			slot_count++;
		}
	}
	
	return slot_count;
}

LobbySlot *GameLobby::FindSlot(
	PlayerClassification::Enum playerType)
{
	LobbySlot *slot= NULL;
	
	for (long playerIndex= 0; playerIndex<mCurrentPlayerCount; playerIndex++)
	{
		if (mPlayers[playerIndex].IsEmpty() &&
			mPlayers[playerIndex].IsCompatible(playerType))
		{
			slot= (mPlayers+playerIndex);
			break;
		}
	}
	
	return slot;
}

LobbySlot *GameLobby::FindSlot(
	PlayerId pid)
{
	LobbySlot *slot= NULL;
	
	for (long playerIndex= 0; playerIndex<mCurrentPlayerCount; playerIndex++)
	{
		if (mPlayers[playerIndex].GetPlayer()==pid)
		{
			slot= (mPlayers+playerIndex);
			break;
		}
	}
	
	return slot;
}

LobbySlot *GameLobby::FindSlot(
	long index)
{
	return (0<=index && index<mCurrentPlayerCount) ? (mPlayers+index) : NULL;
}

// returns XUI UserIndex (controller = 0,1,2,3)
// Todo: distinguish Lobby and Menu owner? (for remote players)
BYTE GameLobby::GetLobbyOwnerIndex(
	void) 
{
	Player *player= PlayerManager.FindPlayer(Game.GetLobbyOwner());
	BYTE index= (BYTE)LobbyMode::GetUserIndex();
	
	if (player!=NULL)
	{
		int userIndex= player->GetControllerIndex();
		
		if (0<=userIndex && userIndex<XSIGNIN_MAX_COUNT)
		{
			index= (BYTE)userIndex;
		}
	}
	
	return index;
}

bool GameLobby::LocalPlayerIsHost(
	BYTE controllerIndex)
{
	bool host= false;
	
	if (Network.IsServer())
	{
		Player *player= PlayerManager.FindPlayerByControllerIndex(controllerIndex);
		
		if (player!=NULL && player->GetPlayerId()==Game.GetLobbyOwner())
		{
			host= true;
		}
	}
	
	return host;
}

bool GameLobby::PlayerIsHost(
	PlayerId pid)
{
	Player *player= PlayerManager.FindPlayer(pid);
	const bool host= player!=NULL && player->IsLeader();
	
	return host;
}

bool GameLobby::GameCanStart(
	GameStartStatus &status)
{
	bool canStart= false;
	
	status= GameStartStatus::StartStatusErrorUnkown;
	
	if (PlayerManager.NumPlayers()>0)
	{
		MatchmakingStatus matchmakingStatus= Matchmaking.GetStatus();
		
		switch (matchmakingStatus)
		{
			case MatchmakingStatus::NotStarted:							status= GameStartStatus::StartStatusMatchmakingNotStarted						; break;
			case MatchmakingStatus::Restarting: // Fall through to Started case...
			case MatchmakingStatus::Started:							status= GameStartStatus::StartStatusMatchmakingStarted							; break;
			case MatchmakingStatus::Search:								status= GameStartStatus::StartStatusMatchmakingSearch							; break;
			case MatchmakingStatus::Searching:							status= GameStartStatus::StartStatusMatchmakingSearching						; break;
			case MatchmakingStatus::Join:								status= GameStartStatus::StartStatusMatchmakingJoin								; break;
			case MatchmakingStatus::Joining:							status= GameStartStatus::StartStatusMatchmakingJoining							; break;
			case MatchmakingStatus::CreatingClientSession:				status= GameStartStatus::StartStatusMatchmakingCreatingClientSession			; break;
			case MatchmakingStatus::JoinSucceeded:						status= GameStartStatus::StartStatusMatchmakingJoinSucceeded					; break;
			case MatchmakingStatus::StartArbitration:					status= GameStartStatus::StartStatusMatchmakingStartArbitration					; break;
			case MatchmakingStatus::WaitForArbitration:					status= GameStartStatus::StartStatusMatchmakingWaitForArbitration				; break;
			case MatchmakingStatus::WaitForGameStart:					status= GameStartStatus::StartStatusMatchmakingWaitForGameStart					; break;
			case MatchmakingStatus::ClientInGame:						status= GameStartStatus::StartStatusMatchmakingClientInGame						; break;
			case MatchmakingStatus::JoinFailed:							status= GameStartStatus::StartStatusMatchmakingJoinFailed						; break;
			case MatchmakingStatus::Host:								status= GameStartStatus::StartStatusMatchmakingHost								; break;
			case MatchmakingStatus::HostGathering:						status= GameStartStatus::StartStatusMatchmakingHostGathering					; break;
			case MatchmakingStatus::HostFull:							status= GameStartStatus::StartStatusMatchmakingHostFull							; break;
			case MatchmakingStatus::HostWaitForArbitrationResponse:		status= GameStartStatus::StartStatusMatchmakingHostWaitForArbitrationResponse	; break;
			case MatchmakingStatus::HostWaitForArbitration:				status= GameStartStatus::StartStatusMatchmakingHostWaitForArbitration			; break;
			case MatchmakingStatus::HostCountdown:						status= GameStartStatus::StartStatusMatchmakingHostCountdown					; break;
			case MatchmakingStatus::HostingGame:						status= GameStartStatus::StartStatusMatchmakingHostingGame						; break;

			case MatchmakingStatus::FromPrivate:						status= GameStartStatus::StartStatusMatchmakingFromPrivate						; break;
			case MatchmakingStatus::MigrateParty:						status= GameStartStatus::StartStatusMatchmakingMigrateParty						; break;
			case MatchmakingStatus::SwitchSession:						status= GameStartStatus::StartStatusMatchmakingSwitchSession					; break;
			case MatchmakingStatus::SwitchSessionPart2:					status= GameStartStatus::StartStatusMatchmakingSwitchSessionPart2				; break;
			case MatchmakingStatus::WaitForParty:						status= GameStartStatus::StartStatusMatchmakingWaitForParty						; break;

			case MatchmakingStatus::Failed:								status= GameStartStatus::StartStatusMatchmakingFailed							; break;
			default:
			{
				ERROR("unhandled matchmaking status code #%ld", matchmakingStatus);
				break;
			}
		}
		
		// if we are not in a matchmade game, determine our status
		if (status==GameStartStatus::StartStatusMatchmakingNotStarted)
		{
			const bool leader= LocalPlayerIsHost(GetLobbyOwnerIndex());
			
			// Can't start an invalid map, or if the map is not loaded
			if (Game.Settings.Map==MapId::Invalid ||
				!MapManager.IsLoaded(Game.Settings.Map))
			{
				status= GameStartStatus::StartStatusErrorInvalidMap;
			}
			else
			{
				// Verify proper team layout
				long maxTeams= World.Map.GetNumTeamsSupported();
				
				if (maxTeams==0)
				{
					// Free for all map allows random respawn.
					canStart= true;
				}
				else
				{
					long activeTeams= Team::GetNumActiveTeams();
					
					if (0<=activeTeams && activeTeams<=maxTeams)
					{
						canStart= true;
					}
					else
					{
						status= GameStartStatus::StartStatusErrorInvalidTeams;
					}
				}
			}
			
			if (canStart && !leader)
			{
				status= GameStartStatus::StartStatusWaitingForLeader;
				canStart= false;
			}
		}
	}
	else
	{
		status = GameStartStatus::StartStatusErrorNoPlayers;
	}
	
	if (canStart)
	{
		status= GameStartStatus::StartStatusOK;
	}
	
	return canStart;
}

bool GameLobby::StartGame(
	GameStartStatus &status)
{
	bool gameStarted= false;
	
	if (GameCanStart(status))
	{
		// set Game status to Starting
		Router.GameStart();

		// Todo: GameStart() already initiates PlayMode change?
		if (!Global.IsChangingModes())
		{
			Global.ChangeGameMode(PlayMode::StaticClassId());
		}
		
		// done
		gameStarted= true;
	}
	
	return gameStarted;
}

// return true if sorted
int GameLobby::Sort(
	Player *player1,
	Player *player2)
{
	// Do first pass comparison based on lobby membership and local test
	bool player1_full = player1->IsFullLobbyMember();
	bool player2_full = player2->IsFullLobbyMember();
	bool player1_local = player1->IsLocal();
	bool player2_local = player2->IsLocal();

	int p1_flags = (player1_full ? 2 : 0) | (player1_local ? 1 : 0);
	int p2_flags = (player2_full ? 2 : 0) | (player2_local ? 1 : 0);

	// Lookup array to decide which combinations should come before what
	// other combinations and which ones need further comparisons.
	// (-1) means player1 is less than player2
	// (0) means the player team ids and gamer tags need to be compared
	// (+1) means player1 is greater than player2
	static const int compare_array[4][4] =
	{{  0, +1, +1, +1},	// [0] = player1 is not full and remote
	 { -1,  0, -1, +1},	// [1] = player1 is not full and local
	 { -1, +1,  0,  0},	// [2] = player1 is full member and remote
	 { -1, -1,  0,  0}	// [3] = player1 is full member and local
	 };

	int result = compare_array[p1_flags][p2_flags];

	if ( result == 0 )
	{
		int t1= player1->GetTeam().Id;
		int t2= player2->GetTeam().Id;
		
		if (t1 == t2)
		{
			const WCHAR* tag1= player1->GetGamerTag();
			const WCHAR* tag2= player2->GetGamerTag();
			result= wcsicmp(tag1,tag2);
		}
		else
		{
			result= (t1 < t2) ? -1 : +1;
		}
	}
	return result;
}

void GameLobby::OnPlayerEvent(
	BaseSignal *eventData)
{
	if (eventData != NULL)
	{
		BaseSignal& sig = *(BaseSignal*)eventData;
		if (sig.GetClassId() == PlayerEventSignal::StaticClassId())
		{
			// Add or Remove
			PlayerEventSignal& pev = *(PlayerEventSignal*)eventData;

			// If we're the server and a new local client joined, tell everyone
			if( Network.IsServer() )
			{
				if( pev.IsAdd() )
				{
					Player *player = PlayerManager.FindPlayer( pev.m_playerId );
					if( player->IsLocal() )
					{
						Router.InitPlayer( player );
					}
				}
			}
			
			if (pev.IsAdd() || pev.IsRemove())
			{
				mDirtyList= true;
			}
			else
			{
				ERROR("unexpected player event?\n");
			}
		}
		else
		{
			ERROR("unexpected signal?\n");
		}
	}
	
	return;
}

void GameLobby::OnUpdate(
	void)
{
	UpdatePlayerSignIn();
	UpdateMapLoading();
	UpdatePlayerJoining();
	UpdatePlayerList();
	UpdatePlayerPermissionChecks();
	
	return;
}

void GameLobby::UpdatePlayerSignIn(
	void)
{
	// Only auto join / leave games if we're in a state that makes sense to do
	NetSession *session = Network.GetSession();
	if (session->IsJoined() || session->IsListening())
	{
		// Only try to automatically add players if there's
		// at least one other local human player in the game
		int local_human_players = PlayerManager.NumLocalHumanPlayers();
		if (!SignIn.IsShowingUI() && (local_human_players > 0))
		{
			for (BYTE controllerIndex= 0; controllerIndex<XUSER_MAX_COUNT; controllerIndex++)
			{
				Player *player= PlayerManager.FindPlayerByControllerIndex(controllerIndex);
				UserData *localUser= UserManager.GetUser(controllerIndex);
				const bool canAddPlayer= (Global.GetActiveMode()->GetClassId()==LobbyMode::StaticClassId());
				const bool signedIn= (localUser!=NULL) ? localUser->IsSignedIn() : false;
				const bool playerExists= (player!=NULL);
				
				if (signedIn && !playerExists && canAddPlayer)
				{
					// add this player to the game if possible
					LobbySlot *availableSlot= GameLobby::Get().FindSlot(PlayerClassification::Local);
					
					if (availableSlot!=NULL)
					{
						// don't add players that have asked to leave the lobby
						if (!localUser->IsHidden())
						{
							// only try and add every few seconds
							static float last_auto_add_time[4] = {0};
							float elapsed = Global.GetTime() - last_auto_add_time[controllerIndex];
							if (elapsed > 5.0f)
							{
								// there is; add them
								AddLocalPlayer(NULL, controllerIndex);
								last_auto_add_time[controllerIndex] = Global.GetTime();
							}
						}
					}
				}
				if (!signedIn && playerExists)
				{
					// remove this player from the game
					RemoveLocalPlayer(controllerIndex);
				}
			}
		}
	}
	
	return;
}

void GameLobby::UpdateMapLoading(void)
{
	// is the map valid?
	if (Game.GetStatus() == GameClass::Lobby)
	{
		// "m_mapToSet" will be valid if we're a client that received a
		// Set Map Packet for a map we don't have.  Here, we wait until
		// we've fully joined the session before requesting the unknown
		// map from the server.
		if (m_mapToSet.IsValid())
		{
			if (MapManager.Find( m_mapToSet ) == NULL)
			{
				if (Network.IsServer())
				{
					m_mapToSet = MapManager.GetDefaultMap();
					Game.Settings.ChangeMap( m_mapToSet );
				}
				else if (Network.GetSession()->IsJoined())
				{
					if( UserManager.UserCreatedContentAllowed() )
					{
						// Set current map
						Game.Settings.ChangeMap( m_mapToSet );

						// Add placeholder to map manager
						DWORD userIndex = LobbyMode::GetUserIndex();
						MapManager.RegisterSharedMap( userIndex, m_mapToSet );

						// Request map then wait in lobby until it's received
						Router.RequestMap( m_mapToSet );
					}
					else
					{
						// User created content is not allowed... quit the game
						// This error handling is very dirty and a near copy of
						// the code in UpdatePlayerPermissionChecks
						DisplayAlertDialog(
							XUSER_INDEX_ANY,
							NULL,
							AlertDialogStyle::OK,
							IDS_ALERT_UCC_BLOCKED_MESSAGE,
							IDS_ALERT_UCC_BLOCKED_TITLE);

						// reset map so we don't come through here again
						Game.Settings.Map= MapId::Invalid;

						if( Invite.IsStarted() )
						{
							Invite.SetJoinDenyReason( JoinDenyReason::UserContentBlocked );
						}

						NetConnection *connection= Network.GetSession()->GetServer();
						if (connection!=NULL)
						{
							connection->Destroy();
						}
						Global.ChangeGameMode(TitleMode::StaticClassId());
					}
				}
				else if ( Network.GetSession()->IsJoining() )
				{
					return; // wait until joined
				}
			}
			else
			{
				Game.Settings.ChangeMap( m_mapToSet );
			}

			m_mapToSet = MapId::Invalid;
			// that's all for now... load it when SendMap packet arrives.
		}

		if (Game.Settings.Map.IsValid())
		{
			// is the map loaded?
			bool mapLoaded = MapManager.IsLoaded( Game.Settings.Map );
			if (!mapLoaded)
			{
				const MapInfo* info = MapManager.Find( Game.Settings.Map );
				if (info != NULL)
				{
					if (info->IsBusy())
					{
						return; // keep waiting
					}
				}

				mapLoaded= World.Map.LoadFromDisk(Game.Settings.Map);
				
				if (!mapLoaded)
				{
					// Couldn't load map, which is okay since the map could have been deleted
					// Reset the map to be invalid
					World.Map.Destroy();
					Game.Settings.Map = MapId::Invalid;
				}
			}
			else // map was loaded, but has been deleted?
			{
				const MapInfo* info = MapManager.Find( Game.Settings.Map );
				if (info == NULL)
				{
					if( Network.IsServer() )
					{
						// If we're the server, the map was likely deleted
						Router.ChangeMap( MapManager.GetDefaultMap() );
					}
					else
					{
						// Clients should ask server for map again
						m_mapToSet = Game.Settings.Map;
					}
				}
			}
		}
		else
		{
			Game.Settings.ChangeMap( MapManager.GetDefaultMap() );
		}
	}
	
	return;
}

void GameLobby::UpdatePlayerJoining(
	void)
{
	/*
	if (Game.GetStatus() == GameClass::Lobby)
	{
		// See if any players left the game.
		{
			PlayerList plist = PlayerManager.GetPlayerList();
			for (unsigned i=0; i<plist.size(); ++i)
			{
				Player* player = plist[i];
				if (player->GetQuit())
				{
					Audio.Instance.PlayCue(AudioCue::PlayerLogout);
					//PlayerManager.RemovePlayer(player);
					Router.RequestLeaveGame( player->GetPlayerId() );
				}
			}
		}

		//###stefan $TODO this is unnecessarily extreme updating
		//MakeDirty();
	}
	*/
	
	return;
}

void GameLobby::UpdatePlayerList(
	void)
{
	// Make sure the player list is the right size
	if (Matchmaking.IsStarted() &&
		Matchmaking.GetHostedMatchType() != MatchType::None &&
		Matchmaking.GetHostedMatchType() != MatchType::Any)
	{
		int num_players = PlayerManager.GetPlayerList().size();
		ASSERT( num_players <= mCurrentPlayerCount );
		mCurrentPlayerCount = Matchmaking.GetNumPlayersToHost();
	}
	else
	{
		mCurrentPlayerCount = countof(mPlayers);
	}

	if (mDirtyList)
	{
		PlayerId selectedPlayerId= GetSelectedPlayer();
		//LobbySlot *selectedSlot= FindSlot(GetSelectedIndex());
		long occupiedSlotCount= 0;
		long closedSlotCount= 0;
		
		//ASSERT(selectedSlot!=NULL);
		//ASSERT(selectedPlayerId==selectedSlot->GetPlayer());
		
		for (long playerIndex= 0; playerIndex<mCurrentPlayerCount; playerIndex++)
		{
			if (!mPlayers[playerIndex].IsEmpty())
			{
				++occupiedSlotCount;
			}
			if (mPlayers[playerIndex].GetState() == mPlayers[playerIndex].Closed)
			{
				++closedSlotCount;
			}
		}
		
		// update sorting on the PlayerManager's player list
		{
			long playerCount= 0;
			Player* playerList[kMaximumGamePlayerCount];
			PlayerVector players;
			PlayerManager.GetPlayerVector( players );
			bool changed= (players.size()!=occupiedSlotCount); // has the player count changed?

			while (!players.empty())
			{
				PlayerVector::iterator best= players.end();
				
				for (PlayerVector::iterator iterator= players.begin(); iterator!=players.end(); ++iterator)
				{
					Player *player= *iterator;
					
					if (best == players.end() || (Sort(player, *best)<0))
					{
						best= iterator;
					}
				}
				if (best != players.end())
				{
					assert(playerCount < countof(playerList));
					playerList[playerCount++]= *best;
					players.erase(best);
				}
			}

			for (long playerIndex= 0; playerIndex<mCurrentPlayerCount; playerIndex++)
			{
				bool isOpen= (playerIndex < mCurrentPlayerCount-closedSlotCount);
				
				mPlayers[playerIndex].SetState(isOpen ? mPlayers[playerIndex].Open : mPlayers[playerIndex].Closed);
				
				if (playerIndex < playerCount)
				{
					Player *player= playerList[playerIndex];
					
					mPlayers[playerIndex].SetPlayer(player->GetPlayerId());
				}
				else
				{
					mPlayers[playerIndex].SetPlayer(PlayerId::Invalid);
				}
				
				mPlayers[playerIndex].FormatText();
			}
		}

		// Ensure that same player is selected
		if (selectedPlayerId!=PlayerId::Invalid)
		{
			LobbySlot *slot= FindSlot(selectedPlayerId);
			
			if (slot!=NULL)
			{
				LobbyList::UpdatePlayerListCursor(GetSelectedIndex(), slot->GetIndex());
			}
		}
		else // selectedPlayerId==PlayerId::Invalid
		{
			PlayerId newSelectedPlayerId= GetSelectedPlayer();
			
			if (newSelectedPlayerId!=PlayerId::Invalid)
			{
				// the previously selected player slot just got promoted to a real player
				// update cursor selection
				LobbySlot *slot= FindSlot(newSelectedPlayerId);
				ASSERT(slot!=NULL);
				long newSelectedIndex= slot->GetIndex();
				
				SetSelectedIndex(newSelectedIndex);
			}
		}
		
		mDirtyList= false;
	}
	
	return;
}

void GameLobby::UpdatePlayerPermissionChecks(
	void)
{
	bool leaveLobby= false;
	
	// if our box is not allowed UCC, we cannot enter a private game lobby
	if (!UserManager.UserCreatedContentAllowed())
	{
		const MapInfo *mapInfo= MapManager.Find(Game.Settings.Map);
		
		if (mapInfo!=NULL)
		{
			if (mapInfo->GetSource()==MapSource::UserCreated ||
				mapInfo->GetSource()==MapSource::Shared)
			{
				// inform user
				DisplayAlertDialog(
					XUSER_INDEX_ANY,
					NULL,
					AlertDialogStyle::OK,
					IDS_ALERT_UCC_BLOCKED_MESSAGE,
					IDS_ALERT_UCC_BLOCKED_TITLE);

				// reset map so we don't come through here again
				Game.Settings.Map= MapId::Invalid;
				// back to the lobby
				leaveLobby= true;

				if( Invite.IsStarted() )
				{
					Invite.SetJoinDenyReason( JoinDenyReason::UserContentBlocked );
				}
			}
		}
	}
	else if (LicenseManager.GameIsTrialVersion(NULL))
	{
		// Trial players are not allowed to play user-created maps
		const MapInfo *mapInfo= MapManager.Find(Game.Settings.Map);
		if (mapInfo!=NULL)
		{
			if (mapInfo->GetSource()==MapSource::UserCreated ||
				mapInfo->GetSource()==MapSource::Shared)
			{
				// inform user
				DisplayAlertDialog(
					XUSER_INDEX_ANY,
					NULL,
					AlertDialogStyle::OK,
					IDS_ALERT_UCC_BLOCKED_IN_TRIAL_MESSAGE,
					IDS_ALERT_FEATURE_BLOCKED_IN_TRIAL_VERSION_TITLE);
				// reset map so we don't come through here again
				Game.Settings.Map= MapId::Invalid;
				// back to the lobby
				leaveLobby= true;

				if( Invite.IsStarted() )
				{
					Invite.SetJoinDenyReason( JoinDenyReason::UserContentBlocked );
				}
			}
		}
	}
	else if (!UserManager.MultiplayerAllowed())
	{
		NetSession *session= Network.GetSession();
		
		if (session!=NULL && session->IsLive())
		{
			DisplayAlertDialog(
				XUSER_INDEX_ANY,
				NULL,
				AlertDialogStyle::OK,
				IDS_ALERT_MULTIPLAYER_OTHER_BLOCKED_MESSAGE,
				IDS_ALERT_MULTIPLAYER_BLOCKED_TITLE);
			leaveLobby= true;

			if( Invite.IsStarted() )
			{
				Invite.SetJoinDenyReason( JoinDenyReason::MultiplayerBlocked );
			}
		}
	}
	
	if (leaveLobby)
	{
		//###stefan $REVIEW this is very brute force & ugly; is there a nicer way?
		if (Network.IsServer())
		{
			for (BYTE userIndex= 0; userIndex<XUSER_MAX_COUNT; userIndex++)
			{
				Player *player= PlayerManager.FindPlayerByControllerIndex(userIndex);
				
				if (player!=NULL)
				{
					Router.RequestLeaveGame(player->GetPlayerId());
				}
			}

			// tell the game to enter title mode
			Global.ChangeGameMode(TitleMode::StaticClassId());
		}
		else // cut our connection to the server
		{
			NetConnection *connection= Network.GetSession()->GetServer();
			
			if (connection!=NULL)
			{
				// buh-bye
				connection->Destroy();
			}
		}
	}
	
	return;
}

//static
GameLobby &GameLobby::Get(
	void)
{
	return gGameLobby;
}

long GameLobby::GetNextLobbySlotIndex(
	long slotIndex,
	bool wrap)
{
	ASSERT(0<=slotIndex && slotIndex<kMaximumGamePlayerCount);
	
	if (slotIndex+1 < kMaximumGamePlayerCount)
	{
		slotIndex= slotIndex+1;
	}
	else if (wrap)
	{
		slotIndex= 0;
	}
	
	return slotIndex;
}

long GameLobby::GetPreviousLobbySlotIndex(
	long slotIndex,
	bool wrap)
{
	ASSERT(0<=slotIndex && slotIndex<kMaximumGamePlayerCount);
	
	if (slotIndex-1 >= 0)
	{
		slotIndex= slotIndex-1;
	}
	else if (wrap)
	{
		slotIndex= kMaximumGamePlayerCount-1;
	}
	
	return slotIndex;
}
