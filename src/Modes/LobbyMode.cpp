#include "stdafx.h"
#include "LobbyMode.h"
#include "Xui\XuiLobbyScreen.h"
//#include "ATG\AtgInput.h"
#include "Modes\PlayMode.h"
#include "Modes\TitleMode.h"
//#include "Modes\ViewMode.h"
//#include "Player\Team.h"
#include "Player\PlayerManager.h"
//#include "Facets\BuildingFacet.h"
#include "Network\SignIn.h"
#include "Network\Network.h"
#include "Network\NetSession.h"
#include "World\World.h"
#include "World\FileManager.h"
#include "Live\Matchmaking.h"
#include "UI\ChatPanel.h"

//-----------------------------------------------------------------------------

LobbyMode::LobbyMode()
{
	m_lobbyMenu = NULL;
	m_exit = false;
	m_userIndex = -1; // Invalid
}

LobbyMode::~LobbyMode()
{
}

//-----------------------------------------------------------------------------
// Static members
//-----------------------------------------------------------------------------

int LobbyMode::m_userIndex = -1; // Todo? XUSER_INDEX_NONE

void LobbyMode::SetUserIndex(int controller)
{
	ASSERT_MESSAGE( !UserManager.GetUser(controller)->IsGuest(), "Guest accounts shouldn't be allowed to be lobby owners" );

	// Make sure new lobby owner isn't ghosted
	UserManager.GetUser(controller)->SetHidden( false );

	m_userIndex = controller;
}

int LobbyMode::GetUserIndex()
{
	return m_userIndex;
}

//-----------------------------------------------------------------------------

bool TryEnter( int user )
{
	if (SignIn.IsSignedIn(user))
	{
		ATG::GAMEPAD* pad = ATG::Input::GetPad( user );
		Player* player = PlayerManager.FindPlayer(pad);
		if (player != NULL) // already exists?
		{
			// player already exists when coming back from gameplay
		}
		else
		{
			PlayerController* controller = PlayerManager.GetController( user );
			if ( controller != NULL )
			{
				player = PlayerManager.NewPlayer(controller, TeamId::FromInt(0));
			}
		}
		if (player != NULL)
		{
			Game.SetLobbyOwner( player->GetPlayerId() );
			return true;
		}
	}
	return false;
}

bool TryEnterAll( int lobby_user )
{
	if (TryEnter( lobby_user ))
	{
		//if (Matchmaking.IsStarted())
		{
			for (unsigned user=0; user<XUSER_MAX_COUNT; user++)
			{
				UserData* data = UserManager.GetUser(user);
				if (data && data->IsSignedIn())
				{
					if (!data->IsHidden())
					{
						if (PlayerManager.FindPlayerByControllerIndex(user) == NULL)
						{
							PlayerController* controller = PlayerManager.GetController( user );
							if ( controller != NULL )
							{
								Player* player = PlayerManager.NewPlayer(controller, TeamId::FromInt(0));
								ASSERT( player );
							}
						}
					}
				}
			}
		}
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------

void LobbyMode::Begin()
{
#ifndef RETAIL_BUILD
	double start_time = Global.GetTimeDouble();
#endif
	GameMode::Begin();

	m_exit = false;

	// User must be initialized and valid to enter this mode
	if (Network.IsServer())
	{
		if (!TryEnterAll(m_userIndex))
		{
			m_exit = true;
			return;
		}
	}
	else // returning from PlayMode opposed to main menu
	{
		// Lobby owner may have left the game?
		Player* owner = PlayerManager.FindPlayer( Game.GetLobbyOwner() );
		if (owner == NULL)
		{
			m_userIndex = -1;

			PlayerList playerList;
			PlayerManager.GetPlayers<MatchLocalHumanPlayers>( playerList );
			for (unsigned i=0; i<playerList.size(); ++i)
			{
				Player* player = playerList[i];
				m_userIndex = player->GetControllerIndex();
				Game.SetLobbyOwner( player->GetPlayerId() );
				break;
			}

			if (m_userIndex == -1)
			{
				WARNING("Failed to find valid player?");
				m_exit = true;
				return;
			}
		}
	}
	
	// Set default game options for the user who entered the lobby
	Game.UseProfileSettings( (BYTE)GetUserIndex() );

	// Check if the lobby owner's default map is inappropriate
	if (Network.IsServer() && Network.GetSession()->IsLive())
	{
		const MapInfo* info = MapManager.Find( Game.Settings.Map );
		if ((info != NULL) && (info->GetSource() == MapSource::UserCreated || info->GetSource() == MapSource::Shared))
		{
			String<MAX_DISPLAYNAME_LENGTH> chk = info->GetName();
			bool censored = NameCensorCheck( chk, GetUserIndex() );
			if (censored)
			{
				// If the lobby owner's default map has an inappropriate
				// name, use the global default map
				Game.Settings.ChangeMap( MapManager.GetDefaultMap() );
			}
		}
	}

	{
		PlayerId pid = Game.GetLobbyOwner();
		
		if (pid == PlayerId::Invalid)
		{
			ERROR("Lobby has no owner.\n");
		}
		else
		{
			Player *player= PlayerManager.FindPlayer(pid);
			
			if (player != NULL)
			{
				// Force interface refresh
				TitleProfileSettings *prof_settings= player->GetProfileSettings();
				
				if (prof_settings != NULL)
				{
					// prof_settings could be NULL if entering the lobby when a player
					// already exists
					prof_settings->Update();
				}
			}
			else
			{
				ERROR("Lobby expects player to be created.\n");
			}

			// Always check to see if the trial map exists.
			// This should help catch bugs during development.
			MapId trial_map_id;
			const char* mapName = Config.TrialMap;
			const MapInfo* info = MapManager.FindByName( mapName ); // only finds official maps
			if (info != NULL)
			{
				trial_map_id = info->GetId();
			}
			ASSERT_MESSAGE( info != NULL, "Trial map listed Config.txt is invalid." );
			// If this is restricted trial, auto-load the one accepted map
			if ((info != NULL) && LicenseManager.IsInRestrictedTrial())
			{
				Game.Settings.ChangeMap( trial_map_id );
			}

			// the game is now in lobby-mode
			Game.SetStatus(GameClass::Lobby);
			
			// make sure the GameLobby is initialized
			GameLobby::Get().Initialize();
		}
	}
	
#if defined(USE_NEW_PREGAME_LOBBY_SCREEN)
	double s__1 = Global.GetTimeDouble();
	m_lobbyMenu= Xui.SceneCreate(kLobbyScreenResourceName, PlayerId::Invalid);
	double s__2 = Global.GetTimeDouble();
	//WARNING( "LobbyMode::Begin - SceneCreate - %0.4f", (float)(s__2 - s__1) );
#else //!USE_NEW_PREGAME_LOBBY_SCREEN
	m_lobbyMenu= Xui.SceneCreate("LobbyMenu.xur", PlayerId::Invalid);
#endif //USE_NEW_PREGAME_LOBBY_SCREEN
	
	if (m_lobbyMenu!=NULL)
	{
		//###stefan $NOTE everyone needs to be able to navigate on the lobby ui screen
		double s__1 = Global.GetTimeDouble();
		HRESULT hr= XuiSceneNavigateFirst(Xui.GetCanvas(), m_lobbyMenu, XUSER_INDEX_ANY/*m_userIndex*/);
		double s__2 = Global.GetTimeDouble();
		//WARNING( "LobbyMode::Begin - NavigateFirst - %0.4f", (float)(s__2 - s__1) );
		
		if (FAILED(hr))
		{
			ERROR("###error: failed to load lobby screen ui!");
		}
	}
	else
	{
		m_exit= true;
		
		return;
	}

	Audio.Instance.PlayMusic( AudioCue::LobbyMusic );

	FunctorSignal<LobbyMode> functor = FunctorSignal<LobbyMode>(this, &LobbyMode::OnSignInChanged );
	UserManager.UserChanged.Request( functor );

#ifndef RETAIL_BUILD
	double end_time = Global.GetTimeDouble();
	float elapsed = (float)(end_time - start_time);
	//WARNING( "LobbyMode::Begin took %0.2f ms", elapsed * 1000.0f );
#endif
}

//-----------------------------------------------------------------------------

void LobbyMode::End()
{
	GameMode::End();

	FunctorSignal<LobbyMode> functor = FunctorSignal<LobbyMode>(this, &LobbyMode::OnSignInChanged );
	UserManager.UserChanged.Cancel( functor );

	if( m_lobbyMenu != NULL )
	{
		TickTimer timer;
		timer.Start();
		XuiDestroyObject( m_lobbyMenu );
		m_lobbyMenu = NULL;
		timer.Stop("Destroy LobbyMenu");
	}

	// Flush players when returning to TitleMenu
	// Preserve list when transition to PlayMode
	if (Game.GetStatus() != GameClass::Starting)
	{
		Network.GetSession()->RequestDestroySession();
		Game.SetStatus( GameClass::None );
		Game.SetLobbyOwner( PlayerId::Invalid );
		World.Reset();
	}

#if 0
	// Todo: stop searching and stop advertising?
    Network.CancelMode();
#endif
}

//-----------------------------------------------------------------------------

void LobbyMode::DrawWorld()
{
}

//-----------------------------------------------------------------------------

void LobbyMode::Update()
{
	// TODO: make is so it's safe to call the Has() functions without checking trial flag?
	if (LicenseManager.GameIsTrialVersion(NULL) && LicenseManager.HasUnrestrictedTrialExpired())
	{
		// If the multiplayer trial expired, tell what happened and return
		// to the title menu
		if (Network.GetSession()->IsLive() || Network.GetSession()->IsSysLink())
		{
			LicenseManager.DisplayXboxLivePlayExpiredInTrialVersionUI(XUSER_INDEX_ANY);
			m_exit = true;
		}
	}

	UpdatePlayers();
	Chat.Update();

	if (m_exit)
	{
		Global.ChangeGameMode( TitleMode::StaticClassId() );

		// Hacky attempt to show a meaningful message at a very specific time.
		if( !Xui.IsAlertQueued() && Matchmaking.IsStarted() && (m_userIndex == -1) )
		{
			DisplayAlertDialog(
				XUSER_INDEX_ANY,
				NULL,
				AlertDialogStyle::OK,
				IDS_ALERT_LOST_CONNECTION_TO_SERVER);
			Matchmaking.Stop();
		}
	}
}

//-----------------------------------------------------------------------------

void LobbyMode::OnSignInChanged( BaseSignal *data )
{
	ASSERT( data->GetClassId() == SignInEventSignal::StaticClassId() );
	SignInEventSignal* signal = static_cast<SignInEventSignal*>(data);

	DWORD return_to_title_message = IDS_UNKNOWN;
	if( signal->IsSignOut() )
	{
		// If anyone signs out while we're in the lobby, return to title menu
		return_to_title_message = IDS_SIGNED_OUT_WHILE_PLAYING;
	}
	else if( signal->IsDisconnectFromLive() && Network.GetSession()->IsLive() )
	{
		// also return to title menu if we're in a LIVE game and disconnected
		return_to_title_message = IDS_SIGNED_OUT_WHILE_IN_LOBBY;
	}
	if( return_to_title_message != IDS_UNKNOWN )
	{
		DisplayAlertDialog(
			XUSER_INDEX_ANY,
			NULL,
			AlertDialogStyle::OK,
			return_to_title_message );
		Global.ChangeGameMode( TitleMode::StaticClassId() );
	}
}

//-----------------------------------------------------------------------------

void LobbyMode::UpdatePlayers()
{
	PlayerList locPlayers;
	PlayerManager.GetPlayers<MatchLocalHumanPlayers>( locPlayers );
	int numPlayers = 0;
	for( unsigned i=0; i<locPlayers.size(); ++i )
	{
		Player *player = locPlayers[i];
		if( player->GetQuit() )
		{
			PlayerQuit( player );
		}
		else
		{
			++numPlayers;
		}
	}

	PlayerManager.Cleanup();

	//if no local human players remain, leave the lobby
	if( numPlayers == 0 )
	{
		if (Network.IsServer())
		{
			if (!TryEnterAll(m_userIndex))
			{
				m_exit = true;
			}
		}
		else
		{
			// okay, we're searching for or trying to join a game...
		}
	}

	//if we've lost focus (sometimes by navigating back and forth)
	//re-set focus to the lobby for all players.
	if( XuiElementGetFocus() == NULL )
	{
		XuiElementSetFocus(m_lobbyMenu);
	}
}

void LobbyMode::PlayerQuit( Player *player )
{
	if( player )
	{
		PlayerId pid = player->GetPlayerId();
		//if the lobby owner is attempting to quit, find the next local player to take it's place
		if( Game.GetLobbyOwner() == pid )
		{
			PlayerList locPlayers;
			PlayerManager.GetPlayers<MatchLocalHumanPlayers>( locPlayers );
			for( unsigned i=0; i<locPlayers.size(); ++i )
			{
				Player *nextPlayer = locPlayers[i];
				if( nextPlayer != player && !nextPlayer->GetQuit() )
				{
					//set the new lobby owner
					Game.SetLobbyOwner( nextPlayer->GetPlayerId() );
					m_userIndex = nextPlayer->GetControllerIndex();
					break;
				}
			}
		}

		// SetQuit for the player
		Router.RequestLeaveGame( pid );
	}
}
