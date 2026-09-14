#include "stdafx.h"
#include "PlayMode.h"
#include "BaseEntity.h"
#include "Player\PlayerManager.h"
#include "Facets\CargoFacet.h"
#include "Facets\CombatFacet.h"
#include "Facets\PlayerFacet.h"
#include "Facets\FloatingFacet.h"
#include "Facets\FrigateFacet.h"
#include "Facets\PathFindFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\RenderableFacet.h"
#include "Facets\Signals.h"
#include "Render\Camera3d.h"
#include "Render\Water.h"
#include "World\TileSet.h"
#include "World\World.h"
#include "World\Landscape.h"
#include "Modes\TitleMode.h"
#include "Modes\LobbyMode.h"
#include "UI\HudEvent.h"
#include "UI\StringTable.h"
#include "ParticleSystem\ParticleManager.h"
#include "CurseCard.h"
//#include "Pirates.spa.h"
#include "Network\NetSession.h"
#include "Network\SignIn.h"
#include "Xui\XuiMiniStats.h"
#include "Xui\XuiTitleSafeArea.h"
#include "Live\Matchmaking.h"
#include "World\SpawnManager.h"
#include "Player\Adventure.h"
#include "Player\HiddenStats.h"
#include "Util\Functor.h"
#include "Util\DebugChannel.h"
#include "UI\ChatPanel.h"

// Minimum amount of time to show the "waiting for everyone to start the game"
#define MINIMUM_WAIT_TIME 5.5f
#define MAXIMUM_WAIT_TIME 15.0f

void DrawSky(Camera3d& camera);

void AwardGamerPics()
{
/*
	static XOVERLAPPED overlapped = {0};

	if (XHasOverlappedIoCompleted(&overlapped))
	{
		PlayerList players;
		PlayerManager.GetPlayers<MatchLocalHumanPlayers>( players );
		if( players.size() > 0 )
		{
			Player *player = players[0];
			// Awarding the gamer pic happens per box, so it only needs to be
			// done for one player, not all of them
			XUserAwardGamerPicture( player->GetControllerIndex(),
				GAMER_PICTURE_GAMERPIC_MAX,
				0,				// reserved; use zero
				&overlapped );	// xoverlapped object
		}
		else
		{
			ERROR( "Failed to award gamer pics.  Apparently there are no local human players." );
		}
	}
	else
	{
		ERROR( "Tried to award gamer pics before previous overlap completed" );
	}
*/
}

//-----------------------------------------------------------------------------

PlayMode::PlayMode() : m_XuiWaitingToStartGame( NULL )
{
	m_oneTeam = true;
	m_sentBegin = false;
}

PlayMode::~PlayMode()
{
}

//-----------------------------------------------------------------------------

void PlayMode::Begin()
{
	GameMode::Begin();
	m_XuiGameOver = NULL;

	// Check license status every time you start a new game
	LicenseManager.CheckLicenseStatus();

	// Todo: verify map is loaded?
	ASSERT( World.Map.GetWidth() > 0 );
	Game.ResetWinner();

	Water.Initialize();

	Game.SetStatus( GameClass::Playing );
	m_elapsedGameTime = 0.0f;

	AwardGamerPics();

	// While we're in play mode, use user defined title safe areas
	// this will be turned off when exiting play mode
	XuiTitleSafeArea::UseCustomTitleSafeArea( true );

	// Reset all player's stats before starting a new game
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	FOREACH( PlayerList, plist, it )
	{
		Player* player = *it;
		player->Stats.Reset();
	}

	// Delay sending hud event until after first update
	m_sentBegin = false;

	Network.GetSession()->RequestStartSession();

	// Write to HiddenStats about a new game starting
	HiddenStats.RecordGameStartingStats();

	GetSignInChangedEvent().Request( GetSignInChangedFunctor() );
	GetInputDevicesChangedEvent().Request( GetInputDevicesChangedFunctor() );

	Audio.Instance.PlayMusic( AudioCue::InGameMusic );

	m_oneTeam = Team::GetActiveTeams().size() == 1;

	if (Game.IsAdventure())
	{
		// Adventure mode has its own game start screen, so go straight into gameplay
		Router.BeginGameplay();		// sets m_state = PlayModeState::GameStarted
	}
	else
	{
		// Display the "waiting to start game" screen in all other game modes
		m_state = PlayModeState::EnteredPlayMode;
	}
}

//-----------------------------------------------------------------------------

void PlayMode::End()
{
	if( m_XuiGameOver != NULL )
	{
		XuiDestroyObject( m_XuiGameOver );
		m_XuiGameOver = NULL;
	}
	if( m_XuiWaitingToStartGame != NULL )
	{
		XuiDestroyObject( m_XuiWaitingToStartGame );
		m_XuiWaitingToStartGame = NULL;
	}

	// Turn off custom title safe areas since we're returning to the title menu or lobby
	XuiTitleSafeArea::UseCustomTitleSafeArea( false );

	HudEvent cmd( HudEvent::GameEnd );
	Game.Send( cmd );

	PlayerManager.Cleanup();

	// Wait until after players have been cleaned up to end the session
	// because cleanup will remove players from the session which needs
	// to happen before ending
	Network.GetSession()->EndSession();

	// Players persist when going back to lobby
	World.Map.Destroy();
	EntityManager.DeleteNonPlayer();

	// You must call this before clearing the ParticleManager
	// unless you first destroy all the entities (which may have effect pointers)
	// In this case the player entities are not destroyed.
	EntityManager.ClearEffects();

	// Players need to be deactivated before entering the lobby
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	FOREACH( PlayerList, plist, it )
	{
		Player *player = *it;

		// Reset player's camera to the full screen to avoid splitscreen issues
		Camera3d *camera = player->GetCamera();
		if (camera != NULL)
		{
			camera->SetViewport( Global.GetMainViewport() );
		}

		player->DeActivate();
	}

	// after deactivate to allow player->Reset() to clear movement particles?
	ProjectileManager.Clear();
	ParticleManager.DestroyAll();

	Audio.Instance.Reset();
	if ( Audio.Instance.AllowEnable )
	{
		Audio.Instance.Enable = true;
	}

	//make sure that no adventure stays running
	Adventure.CleanUp( );

	Xui.ResetCanvas();

	GetSignInChangedEvent().Cancel( GetSignInChangedFunctor() );
	GetInputDevicesChangedEvent().Cancel( GetInputDevicesChangedFunctor() );
}

//-----------------------------------------------------------------------------

void PlayMode::Update()
{
	Chat.Update();

	// Update player cameras while waiting for game to start
	// so split screen will look correct in the background
	UpdatePlayerCameras();

	switch (m_state)
	{
		case PlayModeState::EnteredPlayMode:
		{
			if( !Network.IsServer())
			{
				Router.SignalPlayModeEntered();
			}
			m_state = PlayModeState::WaitingForGameStart;
			break;
		}

		case PlayModeState::WaitingForGameStart:
		{
			ASSERT_MESSAGE( !Game.IsAdventure(), "Code should never get here when playing adventures" );

			if (Network.IsServer())
			{
				// Try to spawn villages and frigates while we're waiting for the game
				SpawnManager.Update();

				float elapsed = Global.GetTime() - m_preInitTime;

				// Skip wait time if there are no remote players
				if (elapsed > MINIMUM_WAIT_TIME)
				{
					// If we've waited the minimum amount of time, see if all our clients are ready too
					PlayerList players;
					PlayerManager.GetPlayers<MatchRemotePlayers>( players );

					unsigned all_remote_players = 0;
					FOREACH( PlayerList, players, it )
					{
						Player *player = *it;
						ASSERT_MESSAGE( (unsigned)player->GetPlayerId().Id <= 31, "Player flags won't work if id's are bigger then 31" );
						all_remote_players = all_remote_players | (1 << player->GetPlayerId().Id);
					}

					if ((elapsed > MAXIMUM_WAIT_TIME) || ((all_remote_players & m_playerReadyFlags) == all_remote_players))
					{
						// Took out error message about waiting too long for players.
						// The original cause of this error was horrible network
						// backup, which it thought to be fixed.
						#if 0
						//#ifndef RETAIL_BUILD
						{
							if (elapsed > MAXIMUM_WAIT_TIME)
							{
								unsigned not_ready_players = (all_remote_players & ~m_playerReadyFlags);
								for (int i = 0; i < 31; i++)
								{
									if ((not_ready_players & (1 << i)) != 0)
									{
										PlayerId id = PlayerId::FromInt(i);
										Player *player = PlayerManager.FindPlayer( id );
										const wchar_t *name = (player != NULL) ? player->GetGamerTag() : L"client";
										char c_str[32];
										wcstombs(c_str, name, countof(c_str));
										ERROR( "Bug 481 - Please enter more info on this bug. Gave up after waiting %0.1f seconds for %s", elapsed, c_str );
									}
								}
							}
						}
						#endif

						// This will change state to Game Started
						Router.BeginGameplay();
					}
				}
			}
			break;
		}

		case PlayModeState::GameStarted:
		{
			// This waits for the second update before destroying the waiting screen
			if ((m_XuiWaitingToStartGame != NULL) && (m_elapsedGameTime > 0.0f))
			{
				XuiDestroyObject( m_XuiWaitingToStartGame );
				m_XuiWaitingToStartGame = NULL;
			}

			if (!Game.IsPaused())
			{
				// Safety make sure lists are not destroy during update.
				PlayerManager.Lock();
				EntityManager.Lock();

				m_elapsedGameTime += Global.GetDT();
				SpawnManager.Update();
				World.Update(); // updates map and entities
				UpdatePlayers();
				Team::Update();
				Game.CheckScore();

				EntityManager.Unlock();
				PlayerManager.Unlock();
			}
			else // update Hud only so gauges are accurate for GameHint panels
			{
				UpdatePlayerHuds();
			}

			UpdateWinner();

			if (true)
			{
				PlayerList plist;
				PlayerManager.GetPlayerList( plist );
				FOREACH( PlayerList, plist, it )
				{
					Player* player = *it;
					if (player->GetQuit())
					{
						Router.RequestLeaveGame( player->GetPlayerId() );
					}
				}
			}

			// Remove players that quit
			PlayerManager.Cleanup();

			if( PlayerManager.NumLocalHumanPlayers() == 0 )
			{
				// kill remaining AI or Remote players
				PlayerList plist;
				PlayerManager.GetPlayerList( plist );
				FOREACH( PlayerList, plist, it )
				{
					Player* player = *it;
					player->SetQuit();
				}
			}

			if (PlayerManager.NumNonQuitLocalPlayers() == 0)
			{
				if( Matchmaking.IsStarted() )
				{
					// Destroy connections so we don't send any more messages to old clients
					Network.DestroySession();

					// If we're in matchmaking, go back to the lobby...
					Global.ChangeGameMode( LobbyMode::StaticClassId() );
				}
				else
				{
					// ...otherwise return to the main menu
					Global.ChangeGameMode( TitleMode::StaticClassId() );
				}
			}

			// This event needs to be sent after 1st update so that the world behind the tip
			// renders correctly... buildings need to be updated to setup their render parts.
			if (!m_sentBegin)
			{
				HudEvent cmd( HudEvent::GameBegin );
				Game.Send( cmd );
				m_sentBegin = true;
			}

			break;
		}
	}
}

//-----------------------------------------------------------------------------

EventSourceSignal& PlayMode::GetSignInChangedEvent()
{
	return UserManager.UserChanged;
}

FunctorSignal<PlayMode> PlayMode::GetSignInChangedFunctor()
{
	return FunctorSignal<PlayMode>(this, &PlayMode::OnSignInChanged );
}

void PlayMode::OnSignInChanged( BaseSignal *data )
{
	ASSERT( data->GetClassId() == SignInEventSignal::StaticClassId() );
	SignInEventSignal* signal = static_cast<SignInEventSignal*>(data);

#if 1
	// If anyone signs out while we're in the lobby, return to title menu
	bool return_to_title_menu = signal->IsSignOut();
	// also return to title menu if we're in a LIVE game and disconnected
	return_to_title_menu |= (signal->IsDisconnectFromLive() && Network.GetSession()->IsLive());
	if (return_to_title_menu)
	{
		DisplayAlertDialog(
			XUSER_INDEX_ANY,
			NULL,
			AlertDialogStyle::OK,
			IDS_SIGNED_OUT_WHILE_PLAYING );
		Global.ChangeGameMode( TitleMode::StaticClassId() );
	}
#else
	PlayerList players;
	PlayerManager.GetPlayers<MatchLocalHumanPlayers>( players );
	for( unsigned i=0; i<players.size(); i++ )
	{
		Player *player = players[i];
		if(!SignIn.IsSignedIn( player->GetControllerIndex() ) )
		{
			player->SetQuit();
		}
	}
#endif
}

//-----------------------------------------------------------------------------

static Player* PlayerControllerDisconnected()
{
/*
	PlayerList players;
	PlayerManager.GetPlayers<MatchLocalHumanPlayers>(players);
	for( unsigned i=0; i<players.size(); i++ )
	{
		Player* player = players[i];
		XINPUT_STATE state;
		DWORD res = XInputGetState(player->GetControllerIndex(), &state);
		if( res == ERROR_DEVICE_NOT_CONNECTED )
		{
			return player;
		}
	}
*/
	return NULL;
}

extern EventSource InputDevicesChangedEvents;

EventSource& PlayMode::GetInputDevicesChangedEvent()
{
	return InputDevicesChangedEvents;
}

BaseFunctor0 PlayMode::GetInputDevicesChangedFunctor()
{
	return Functor<PlayMode>(this, &PlayMode::OnInputDevicesChanged );
}

void PlayMode::OnInputDevicesChanged()
{
	if( Game.IsAdventure() && !Game.IsPaused() && !Game.IsOver() )
	{
		Player *player = PlayerControllerDisconnected();
		if( player )
		{
			Xui.Signal( Signal::SetMenu( player, "InGameMenu.xur" ) );
		}
	}
}

//-----------------------------------------------------------------------------

void InitializeWaitingToStartGame( HXUIOBJ waitingToStartGame )
{
	XuiStateObject win_condition_text = NULL;
	XuiStateObject one_player_on_box = NULL;
	XuiStateObject multiple_players_on_box = NULL;
	XuiStateObject single_player_team_text = NULL;
	XuiStateObject single_player_team_image = NULL;
	XuiStateObject player_team_text[ XUSER_MAX_COUNT ] = {NULL};
	XuiStateObject player_team_image[ XUSER_MAX_COUNT ] = {NULL};
	XuiClass::ItemRef items[] =
	{
		{ &win_condition_text, "WinConditionText" },
		{ &one_player_on_box, "OnePlayerOnBox" },
		{ &multiple_players_on_box, "MultiplePlayersOnBox" },
		{ &single_player_team_text, "SinglePlayerTeamText" },
		{ &single_player_team_image, "SinglePlayerTeamImage" },
		{ &player_team_text[0], "Player1TeamText" },
		{ &player_team_text[1], "Player2TeamText" },
		{ &player_team_text[2], "Player3TeamText" },
		{ &player_team_text[3], "Player4TeamText" },
		{ &player_team_image[0], "Player1TeamImage" },
		{ &player_team_image[1], "Player2TeamImage" },
		{ &player_team_image[2], "Player3TeamImage" },
		{ &player_team_image[3], "Player4TeamImage" },
	};
	Xui.FindChildren( waitingToStartGame, items, countof(items) );

	{	// Show win condition
		DWORD win_condition_string = IDS_WAITING_TO_START_GAME_NO_WIN_CONDITION;
		if (Game.Settings.TownPoints == 1)
		{
			win_condition_string = IDS_WAITING_TO_START_GAME_ONE_TOWN_TO_WIN;
		}
		else if (Game.Settings.TownPoints > 1)
		{
			win_condition_string = IDS_WAITING_TO_START_GAME_TOWNS_TO_WIN;
		}
		else if (Game.Settings.TimeLimit > 0)
		{
			win_condition_string = IDS_WAITING_TO_START_GAME_TIME_TO_WIN;
		}

		WCHAR buffer[256];
		InterfaceStringBuildFromId(buffer, countof(buffer), win_condition_string);
		win_condition_text.SetText(buffer);
	}

	{	// Show local box team membership
		PlayerList players;
		PlayerManager.GetPlayers<MatchLocalHumanPlayers>( players );
		if (players.size() == 1)
		{
			one_player_on_box.SetVisible( true );
			multiple_players_on_box.SetVisible( false );
			const WCHAR *team_text = L"";
			const WCHAR *team_flag = L"";
			Player *player = players[0];
			Team::TeamInfo *info = Team::GetTeamInfo(player->GetTeam());
			if (info != NULL)
			{
				team_text = info->m_youreOnTeamString.c_str();
				team_flag = info->m_xuiFlagName.c_str();
			}
			single_player_team_text.SetText( team_text );
			XuiImageElementSetImagePath( single_player_team_image, team_flag );
		}
		else if (players.size() > 1)
		{
			one_player_on_box.SetVisible( false );
			multiple_players_on_box.SetVisible( true );

			for (unsigned i = 0; i < XUSER_MAX_COUNT; i++)
			{
				if (i < players.size())
				{
					player_team_text[i].SetVisible(true);
					player_team_image[i].SetVisible(true);
					const WCHAR *team_text = L"";
					const WCHAR *team_flag = L"";
					Player *player = players[i];
					Team::TeamInfo *info = Team::GetTeamInfo(player->GetTeam());
					if (info != NULL)
					{
						team_text = info->m_gamertagIsOnTeamString.c_str();
						team_flag = info->m_xuiFlagName.c_str();
					}
					WCHAR string[256];
					swprintf_s( string, team_text, player->GetGamerTag() );
					player_team_text[i].SetText( string );
					XuiImageElementSetImagePath( player_team_image[i], team_flag );
				}
				else
				{
					player_team_text[i].SetVisible(false);
					player_team_image[i].SetVisible(false);
				}
			}
		}
	}
}

// Sets up some things related to Play Mode before the mode is actually entered
// The two main things are bringing up the interstitial screen before the lobby
// goes away (to avoid flicker) and initializing the player ready flags so we
// can keep track of which client machines have entered play mode.
void PlayMode::PreInitialize()
{
	// If there are remote players, display an intermediate screen while we
	// wait for everyone else to exit the lobby and enter play mode
	if (!Game.IsAdventure())
	{
		// TODO: Do we want to show this interstitial screen in single box play or in challenges?
		m_XuiWaitingToStartGame = Xui.SceneCreate( "WaitingToStartGame.xur", PlayerId::Invalid );
		if( m_XuiWaitingToStartGame != NULL )
		{
			XuiSceneNavigateFirst( Xui.GetLayer(3), m_XuiWaitingToStartGame, XUSER_INDEX_NONE );
			InitializeWaitingToStartGame( m_XuiWaitingToStartGame );
		}
	}

	m_preInitTime = Global.GetTime();

	// Only the server cares about these flags, but it doesn't hurt to set it on the clients
	m_playerReadyFlags = 0;

	Debug::Print( "Getting ready to enter play mode - %0.4f\n", Global.GetTime() );
}

//-----------------------------------------------------------------------------

void PlayMode::SetPlayerReady( Player *player )
{
	unsigned flag = (1 << player->GetPlayerId().Id);
	ASSERT_MESSAGE( (flag & m_playerReadyFlags) == 0, "The player passed in to this function should not be in our ready list" );
	m_playerReadyFlags = m_playerReadyFlags | flag;	// set the bit that corresponds to the player id

	// Timer gets reset whenever a player responds so that each client will see
	// the intermediate screen for at least the minimum amount of time
	m_preInitTime = Global.GetTime();

#ifndef RETAIL_BUILD
	char name[32];
	wcstombs(name, player->GetGamerTag(), countof(name));
	Debug::Print( "Player %s ready - %0.4f\n", name, Global.GetTime() );
#endif
}

void PlayMode::HandleGameStartMessage()
{
	ASSERT_MESSAGE( Network.IsServer() || (m_state == PlayModeState::WaitingForGameStart), "BeginGameplay message received while not in WaitingForGameStart state" );
	m_state = PlayModeState::GameStarted;
	Audio.Instance.PlayInteractiveCue( AudioCue::Plunder );
	Debug::Print( "Game started - %0.4f\n", Global.GetTime() );
}

//-----------------------------------------------------------------------------

void PlayMode::UpdateWinner()
{
	// If a team has won the game, show an appropriate message
	if( (m_XuiGameOver == NULL) && Game.IsOver() )
	{
		m_XuiGameOver = Xui.SceneCreate( "GameOver.xur", PlayerId::Invalid );
		if( m_XuiGameOver != NULL )
		{
			XuiSceneNavigateFirst( Xui.GetLayer(3), m_XuiGameOver, XUSER_INDEX_NONE );
		}

		PlayerList players;

		if (Game.IsAdventure())
		{
			// Mark adventure completed if appropriate
			Player* humanWinner = NULL;
			players = PlayerManager.FindPlayers( Game.GetWinner() );
			FOREACH( PlayerList, players, it )
			{
				Player *player = *it;
				if( player->IsHuman() && player->IsLocal() )
				{
					humanWinner = player;
					break;
				}
			}
			//end the adventure (if they are on one)
			if( humanWinner != NULL )
			{
				Adventure.EndAdventure( humanWinner, true );
			}
			else
			{
				Adventure.EndAdventure( NULL, false );
			}
		}

		// Write to PlayerMatch or RankedMatch leaderboards if needed
		if( Matchmaking.IsStarted() )
		{
			bool is_ranked = Matchmaking.IsRanked();
			PlayerManager.GetPlayers<MatchHumanPlayers>(players);
			FOREACH( PlayerList, players, it )
			{
				Player *player = *it;
				// Write stats for all human players in ranked games, but only local players in unranked
				if( is_ranked || player->IsLocal() )
				{
				/* XXX
					if( is_ranked )
					{	// Ranked matches only write to the ranked leaderboard
						player->WriteToMatchmakingLeaderboard( STATS_VIEW_RANKED_MATCH );
					}
					else
					{	// Player matches write to the all-time and the monthly player match leaderboards
						player->WriteToMatchmakingLeaderboard( STATS_VIEW_PLAYER_MATCH );
						player->WriteToMatchmakingLeaderboard( STATS_VIEW_PLAYER_MATCH_MONTHLY );
					}
				*/
				}

				//write to player stats and do achievements
				if( player->IsLocal() && player->GetTeam() == Game.GetWinner() )
				{
					TitleProfileSettings* prof = player->GetProfileSettings();
					if (prof != NULL)
					{
						int numVic = prof->GetNumOfficalVictories();
						++numVic;
						if( numVic > prof->GetNumOfficalVictories() ) //check for int wrap, I think it would take a while....
						{
							prof->SetNumOfficalVictories( numVic );
						}
						else
						{
							numVic = prof->GetNumOfficalVictories();
						}
						if( numVic >= 10 )
						{
							player->AwardAchievement( Achievement::OldSalt );
						}
						player->AwardAchievement( Achievement::SaltyDawg );
					}
				}
			}
		}

		// Write leaderboard stats for all local human players
		PlayerManager.GetPlayers<MatchLocalHumanPlayers>( players );
		FOREACH( PlayerList, players, it )
		{
			Player *player = *it;
			if( SignIn.IsSignedIn( player->GetControllerIndex() ) )
			{
				player->WriteToStatsLeaderboard();
			}
		}

		// Flag all user's profile settings as able to be saved.
		for( int i = 0; i < XUSER_MAX_COUNT; i++ )
		{
			UserData *user = UserManager.GetUser(i);
			if( user != NULL )
			{
				TitleProfileSettings *title = user->GetProfileSettings();
				if( title != NULL )
				{
					title->SetTryToSave();
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void PlayMode::UpdatePlayerCameras()
{
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	int camera_index = 0;
	int total_cameras = 0;
	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		if( !player->GetQuit() && player->GetCamera() != NULL )
		{
			total_cameras++;
		}
	}

	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		if (player->GetQuit())
		{
			// no update
		}
		else
		{
			// Set viewport before player calls Hud update
			Camera3d* camera = player->GetCamera();
			if( camera != NULL )
			{
				camera->SetViewport( Camera3d::MakeViewport( camera_index, total_cameras ) );
				camera_index++;
			}
		}
	}
}

void PlayMode::UpdatePlayers()
{
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );

	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		if (player->GetQuit())
		{
			// no update
		}
		else
		{
			player->Update();

			HandlePickup(player);
		}
	}
}

//-----------------------------------------------------------------------------

// Update Hud without changing world state
void PlayMode::UpdatePlayerHuds()
{
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	int camera_index = 0;
	int total_cameras = 0;
	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		if( !player->GetQuit() && player->GetCamera() != NULL )
		{
			total_cameras++;
		}
	}

	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;

		// Set viewport before player calls Hud update
		Camera3d* camera = player->GetCamera();
		if( camera != NULL )
		{
			camera->SetViewport( Camera3d::MakeViewport( camera_index, total_cameras ) );
			camera_index++;
		}

		player->UpdateHud();
	}
}

//-----------------------------------------------------------------------------

void PlayMode::HandlePickup(Player* player)
{
    if (Network.IsServer())
    {
		Map& map = World.Map;
		Point hexPos = player->GetShip()->GetHexPosition();
		EntityVector elist;
		BaseEntity* entity = EntityManager.FindEntityType( hexPos, Tile::CRATE );
		if (entity != NULL)
		{
			CargoFacet* crate = entity->GetFacet<CargoFacet>();
			FloatingFacet *floating = player->GetShip()->GetFacet<FloatingFacet>();

			// Can only pick up crates if we're not sinking
			if( (crate != NULL) && ((floating == NULL) || (floating->IsSinking() == false)) )
			{
				ResourceType res = crate->GetCargo().GetResourceType();
				if (res == ResourceType::Card)
				{
					//get a random card
					CurseCard card = CurseCard::GetRandomCard( player ); // customize for player

					// you can't get a new card until use the one you're holding onto
					// and there needs to be cards available
					if( (player->GetCardType() == CardType::None) &&
						(card.Type != CardType::None) )
					{
						// give card to player
						Router.GiveCard(player, card);
						Router.SendHudEvent( HudEvent(HudEvent::PickupCurse, player->GetShip(), NULL, card.Type) );
					}
					else // pick a natural resource
					{
						ResourceValues<int> weights(0);
						weights.Set(ResourceType::Gold,1);
						weights.Set(ResourceType::Wood,1);
						weights.Set(ResourceType::Rum,1);
						res = ResourceManager::RandomResource(0,weights);
						Cargo cargo;
						cargo.Add(res,1);
						player->GiveCargo(cargo);
					}
				}
				else // loot crate
				{
					player->GiveCargo( crate->GetCargo() );
				}
				Router.PickupCargoFX(player, res, entity->GetHexPosition());
				Game.Send( HudEvent(HudEvent::CrateFound, player->GetShip(), NULL) );
				SpawnManager.DelaySpawn();
				Router.RemoveEntity( entity );
			}
		}
	}
}

//-----------------------------------------------------------------------------

// Todo: constant or per-map value?
Vector4 MapLight(0.6f, +0.7f, +0.40f,0);

//-----------------------------------------------------------------------------

void PlayMode::DrawWorld()
{
	PERF_TIMING( "DrawWorld" );

	GameEffect* fx = Global.GetBasicEffect();
	fx->SetVectorByName("LightDirection", MapLight);
	GameEffect* skin_fx = Global.GetSkinnedEffect();
	skin_fx->SetVectorByName("LightDirection", MapLight);

#if 0 // light debugging tool
	float step = 0.025f;
	ATG::GAMEPAD* pad = ATG::Input::GetPad(0);
	float dx = pad->sThumbRX / 32767.0f;
	dx = (fabs(dx) < 0.5f) ? 0 : Math::Sign(dx)*step;
	float dy = -pad->sThumbRY / 32767.0f;
	dy = (fabs(dy) < 0.5f) ? 0 : Math::Sign(dy)*step;
	float Lx = Math::Clamp<float>(MapLight.x+dx,-1,+1);
	float Lz = Math::Clamp<float>(MapLight.z+dy,-1,+1);
	float sz = Math::Min<float>(1,Lx*Lx+Lz*Lz);
	float Ly = sqrt(1 - sz);
	MapLight.x = Lx;
	MapLight.y = Ly;
	MapLight.z = Lz;
#endif

	// Render geometry here...
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	FOREACH (PlayerList, plist, it)
	{
		Player* player = *it;
		if (player)
		{
			Camera3d* camera = player->GetCamera();
			if (camera != NULL)
			{
				// Don't draw view if camera has not been initialized.
				if (camera->IsReady())
				{
					DrawCamera( *camera );
				}
				else
				{
					// Game tries to render under start panel before RelocatePlayer packet arrives
					Debug::Print("Camera is not ready.\n");
				}
			}
		}
	}
}

//=============================================================================
// Private member functions
//=============================================================================

void PlayMode::DrawCamera(Camera3d& camera)
{
	// Need to update matrices before rendering reflections
	camera.SetupView();

	Water.RenderTargets( camera, this );

	PIXBeginNamedEvent( 0xFF000000, "DrawWorld");

		camera.SetupView();
		static bool draw_world = true;
		if( draw_world )
		{
			DrawWorld(camera, camera);
		}
		//sky not visible from this view

		static bool draw_water = true;
		if( draw_water )
		{
			Water.Draw(camera);
		}

		DrawWorldLate(camera, camera);

	PIXEndNamedEvent();

    // Because particles don't write to the depth buffer, they have to
    // draw after water and therefore can't be included in DrawWorld
	if (Global.RenderFlags.ParticleEffects)
	{
		Camera3d* old = Global.SetActiveCamera( &camera );

		ParticleManager.Draw(); // draw particle effects

		Global.SetActiveCamera( old );
	}
}

//-----------------------------------------------------------------------------

void PlayMode::DrawWorld(Camera3d& camera, Camera3d& orig_camera)
{
	D3DDevice* device = Global.GetDevice();

	// make sure back-face culling is enabled
	device->SetRenderState(  D3DRS_CULLMODE, D3DCULL_CW );

	Camera3d* old_camera = Global.SetActiveCamera( &camera );

	// Cannot do this here or reflection matrices get messed up.
	//camera.SetupView();

	World.Map.Draw( camera );
	EntityManager.Draw( camera );

	// Draw player stuff (arrow and cursor) but not ships
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	for (PlayerList::iterator it=plist.begin(); it!=plist.end(); ++it)
	{
		Player* player = *it;
		bool local = (player->GetCamera() == &orig_camera);
		player->Draw( camera, local );
	}

	Global.SetActiveCamera( old_camera );
}

//-----------------------------------------------------------------------------

void PlayMode::DrawWorldLate(Camera3d& camera, Camera3d& orig_camera)
{
	D3DDevice* device = Global.GetDevice();

	// make sure back-face culling is enabled
	device->SetRenderState(  D3DRS_CULLMODE, D3DCULL_CW );

	Camera3d* old_camera = Global.SetActiveCamera( &camera );

	// Draw player stuff (arrow and cursor) but not ships
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		bool local = (player->GetCamera() == &orig_camera);
		player->DrawLate( camera, local );
	}

	Global.SetActiveCamera( old_camera );
}


//-----------------------------------------------------------------------------

void PlayMode::DrawReflectedWorld( Camera3d& camera, Camera3d& orig_camera )
{
	DrawWorld( camera, orig_camera );
	DrawSky( camera ); // only visible from this view
	DrawWorldLate( camera, orig_camera );
}

// we do not want to draw the land tiles under the water because they interfere with the terrain system.
void PlayMode::DrawRefractedWorld(Camera3d& camera, Camera3d& orig_camera)
{
	D3DDevice* device = Global.GetDevice();

	// make sure back-face culling is enabled
	device->SetRenderState(  D3DRS_CULLMODE, D3DCULL_CW );

	Camera3d* old_camera = Global.SetActiveCamera( &camera );

	Landscape.Draw( camera );
//	World.Map.Draw( camera );
	EntityManager.DrawNonBuildingEntitiesForRefraction( camera );
	//sky not visible from this view

	// Draw player stuff (arrow and cursor) but not ships
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		bool local = (player->GetCamera() == &orig_camera);
		player->Draw( camera, local );
	}

	Global.SetActiveCamera( old_camera );
}

//-----------------------------------------------------------------------------

const int NumSkyMaps = 2; // 1=Day, 2=Night

char SkyTexture[256]; // "sky1" or "sky2"

void DrawSky(Camera3d& camera)
{
	PIXBeginNamedEvent( 0xFF000000, "DrawSky");
	D3DDevice* device = Global.GetDevice();
	device->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );

	TexturePlane water;
	water.Position = Vector4(World.Map.GetWorldWidth() * 0.5f, 500, -World.Map.GetWorldHeight() * 0.5f);
	water.Width = 15000;	// 15000 is just large enough to cover a 48x48 map
	water.Height = 15000;
	water.UV = Vector2(3,3);

	static GameEffect SkyEffect;
	if (!SkyEffect.IsValid())
	{
		SkyEffect.Load("Shaders\\unlit.bin");
	}

	GameEffect* fx = &SkyEffect;
	XMMATRIX world = XMMatrixIdentity();
	XMMATRIX view = camera.ViewMatrix();
	XMMATRIX proj = camera.ProjectionMatrix();

	int skyIndex = Game.Settings.SkyIndex + 1; // internal index starts at 0, but file names start at 1
	skyIndex = Math::Clamp<int>(skyIndex, 1, NumSkyMaps); // Todo: some old maps have sunset?
	sprintf_s(SkyTexture, "sky%d", skyIndex);	
	D3DTexture* txm = Global.GetResources().GetTexture( SkyTexture );
	fx->SetTexture( txm, "xTexture");
	fx->SetupView(world,view,proj);
	fx->Render(&water);

	device->SetRenderState( D3DRS_CULLMODE, D3DCULL_CW );

	PIXEndNamedEvent();
}

//-----------------------------------------------------------------------------

#include "Util\DebugChannel.h"

#ifndef RETAIL_BUILD

VOID SkyCmd( int argc, char* argv[] )
{
	if (argc > 1)
	{
		unsigned int index = atoi(argv[1]) - 1;
	
		char texture_name[256];
		sprintf_s(texture_name, "sky%d", (index + 1));	// internal index starts at 0, but file names start at 1
		D3DTexture* txm = Global.GetResources().GetTexture( texture_name );
		if (txm != NULL)
		{
			Game.Settings.SkyIndex = index;
		}
		else
		{
			DebugChannel.Printf("ERROR: texture (%s) not found.", texture_name);
		}
	}
	else
	{
		DebugChannel.Printf("SkyTexture = %s", SkyTexture);
	}
}

CONSOLE("sky",SkyCmd,"<index> : Set sky texture");

#endif

//-----------------------------------------------------------------------------

void PlayMode::DrawUI()
{
	PERF_TIMING( "DrawUI" );
	Global.GetDevice()->SetViewport( &Global.GetMainViewport() );
	if (Global.RenderFlags.ShowWaterMaps)
	{
		Water.DrawDebug();
	}
	GameMode::DrawUI();
}
