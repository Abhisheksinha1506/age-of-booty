#include "stdafx.h"
#include "RichPresence.h"
//#include "Pirates.spa.h"
#include "Player\PlayerManager.h"
#include "Player\Adventure.h"
#include "Util\Timing.h"
#include "Network\SignIn.h"
#include "Modes\SplashScreenMode.h"
#include "Modes\TitleMode.h"
#include "Modes\LobbyMode.h"
#include "Modes\PlayMode.h"
#include "Modes\ViewMode.h"
#include "Modes\MapEditorMode.h"
#include "Modes\AdventureMode.h"

#include "Matchmaking.h"
#include "Network\NetSession.h"
#include "UI\Tutorial.h"

#include "Xui\XuiChooseAdventure.h"


//=============================================================================
// STATIC functions
//=============================================================================

//These fill out standard contexts that we use in a number of different presence strings

const DWORD CONTEXT_PRESENCE_NUM_OPENINGS					= 0;
const DWORD CONTEXT_PRESENCE_NUM_OPENINGS_CLOSED			= 1;
const DWORD CONTEXT_PRESENCE_NUM_OPENINGS_FULL				= 2;
const DWORD CONTEXT_PRESENCE_NUM_OPENINGS_1					= 3;
const DWORD CONTEXT_PRESENCE_NUM_OPENINGS_2					= 4;
const DWORD CONTEXT_PRESENCE_NUM_OPENINGS_3					= 5;
const DWORD CONTEXT_PRESENCE_NUM_OPENINGS_4					= 6;
const DWORD CONTEXT_PRESENCE_NUM_OPENINGS_5					= 7;
const DWORD CONTEXT_PRESENCE_NUM_OPENINGS_6					= 8;
const DWORD CONTEXT_PRESENCE_NUM_OPENINGS_7					= 9;
const DWORD CONTEXT_PRESENCE_GAME_STATE						= 10;
const DWORD CONTEXT_PRESENCE_GAME_STATE_LOBBY				= 11;
const DWORD CONTEXT_PRESENCE_GAME_STATE_IN_GAME				= 12;
const DWORD CONTEXT_PRESENCE_NAVIGATING_UI					= 13;
const DWORD CONTEXT_PRESENCE_UI_LOCATION					= 14;
const DWORD CONTEXT_PRESENCE_UI_LOCATION_CHOOSING_CAREER	= 15;
const DWORD CONTEXT_PRESENCE_UI_LOCATION_LEADERBOARDS		= 16;
const DWORD CONTEXT_PRESENCE_UI_LOCATION_SETTING_OPTIONS	= 17;
const DWORD CONTEXT_PRESENCE_UI_LOCATION_MAIN_MENU			= 18;
const DWORD CONTEXT_PRESENCE_EDITING_MAP					= 19;
const DWORD CONTEXT_PRESENCE_PLAYING_CAREER					= 20;
const DWORD CONTEXT_PRESENCE_CAREER_LEVEL					= 21;
const DWORD CONTEXT_PRESENCE_CAREER_LEVEL_1					= 22;
const DWORD CONTEXT_PRESENCE_CAREER_LEVEL_2					= 23;
const DWORD CONTEXT_PRESENCE_CAREER_LEVEL_3					= 24;
const DWORD CONTEXT_PRESENCE_CAREER_LEVEL_4					= 25;
const DWORD CONTEXT_PRESENCE_CAREER_LEVEL_5					= 26;
const DWORD CONTEXT_PRESENCE_CAREER_LEVEL_6					= 27;
const DWORD CONTEXT_PRESENCE_CAREER_LEVEL_7					= 28;
const DWORD CONTEXT_PRESENCE_INACTIVE						= 29;
const DWORD CONTEXT_PRESENCE_NUM_PLAYERS					= 30;
const DWORD CONTEXT_PRESENCE_NUM_PLAYERS_1					= 31;
const DWORD CONTEXT_PRESENCE_NUM_PLAYERS_2					= 32;
const DWORD CONTEXT_PRESENCE_NUM_PLAYERS_3					= 33;
const DWORD CONTEXT_PRESENCE_NUM_PLAYERS_4					= 34;
const DWORD CONTEXT_PRESENCE_NUM_PLAYERS_5					= 35;
const DWORD CONTEXT_PRESENCE_NUM_PLAYERS_6					= 36;
const DWORD CONTEXT_PRESENCE_NUM_PLAYERS_7					= 37;
const DWORD CONTEXT_PRESENCE_NUM_PLAYERS_8					= 38;
const DWORD CONTEXT_PRESENCE_PLAYING_LOCAL					= 39;
const DWORD CONTEXT_PRESENCE_PLAYING_SYSTEM_LINK			= 40;
const DWORD CONTEXT_PRESENCE_PLAYING_PRIVATE				= 41;
const DWORD CONTEXT_PRESENCE_PLAYING_MATCHMADE_GAME			= 42;
const DWORD CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE			= 43;
const DWORD CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_2X2		= 44;
const DWORD CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_2X2X2X2	= 45;
const DWORD CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_3X3		= 46;
const DWORD CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_4X4		= 47;
const DWORD CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_QUICKMATCH	= 48;

//

static PresenceContext GetNumOpenings(bool bLobby, NetSession *session )
{
	PresenceContext numOpenings(CONTEXT_PRESENCE_NUM_OPENINGS);
	if( !bLobby )
	{
		numOpenings.dwContextValue = CONTEXT_PRESENCE_NUM_OPENINGS_CLOSED;
	}
	else
	{
		ASSERT(session != NULL);
		XSESSION_LOCAL_DETAILS *details = session->GetDetails();		
		ASSERT(details != NULL);
		int numPublicSlots = details->dwAvailablePublicSlots;
		switch( numPublicSlots )
		{
		case 0:
			numOpenings.dwContextValue = CONTEXT_PRESENCE_NUM_OPENINGS_FULL;
			break;
		case 1:
			numOpenings.dwContextValue = CONTEXT_PRESENCE_NUM_OPENINGS_1;
			break;
		case 2:
			numOpenings.dwContextValue = CONTEXT_PRESENCE_NUM_OPENINGS_2;
			break;
		case 3:
			numOpenings.dwContextValue = CONTEXT_PRESENCE_NUM_OPENINGS_3;
			break;
		case 4:
			numOpenings.dwContextValue = CONTEXT_PRESENCE_NUM_OPENINGS_4;
			break;
		case 5:
			numOpenings.dwContextValue = CONTEXT_PRESENCE_NUM_OPENINGS_5;
			break;
		case 6:
			numOpenings.dwContextValue = CONTEXT_PRESENCE_NUM_OPENINGS_6;
			break;
		case 8:
			WARNING("8 slots open? Assume session just started and player hasn't entered yet.\n");
			//intentionally falling through to case 7
		case 7:
			numOpenings.dwContextValue = CONTEXT_PRESENCE_NUM_OPENINGS_7;
			break;
		default:
			ERROR("Invalid number of public slots\n");
			break;
		}
	}
	return numOpenings;
}

static PresenceContext GetGameState(bool bLobby)
{
	PresenceContext gameState(CONTEXT_PRESENCE_GAME_STATE);
	if( bLobby )
		gameState.dwContextValue = CONTEXT_PRESENCE_GAME_STATE_LOBBY;
	else
		gameState.dwContextValue = CONTEXT_PRESENCE_GAME_STATE_IN_GAME;
	return gameState;
}

//-----------------------------------------------------------------------------
// WriteContextTask
//-----------------------------------------------------------------------------

WriteContextTask::WriteContextTask( DWORD user, const PresenceContext& context )
{
	m_userIndex = user;
	m_context = context;

	DWORD result = XUserSetContextEx( m_userIndex, m_context.dwContextId, m_context.dwContextValue, &m_overlapped );

	if( Global.ShowPort7Calls )
	{
//		DebugChannel.Printf( "(port 7) - %0.2f - XUserSetContext()", Global.GetTime() );
	}

	if (result != ERROR_SUCCESS)
	{
		if (result != ERROR_IO_PENDING)
		{
			ASSERT(false);
			SetFailed();
		}
	}
}

//-----------------------------------------------------------------------------
// RichPresence members
//-----------------------------------------------------------------------------

RichPresence::RichPresence()
{
}

void RichPresence::Clear()
{
	// Note: m_userIndex is never cleared.
	if (!m_contexts.empty())
	{
		m_contexts.clear();
	}
#ifdef RICH_PROPERTIES
	m_properties.clear();
#endif
}

//-----------------------------------------------------------------------------

void RichPresence::SetMainContext( DWORD contextType )
{
	PresenceContext main( X_CONTEXT_PRESENCE, contextType );
	SetContext( main );
}

//-----------------------------------------------------------------------------

void RichPresence::Update()
{
	if (!SignIn.IsSignedInToLive(m_userIndex))
	{
		Clear();
		return;
	}

	ClassId mode_id = Global.GetActiveMode()->GetClassId();
	if( mode_id == TitleMode::StaticClassId() || mode_id == AdventureMode::StaticClassId() )
	{
		DWORD menu_user = Game.GetMenuLocationUser();
		if( (menu_user != XUSER_INDEX_ANY) && (menu_user != (DWORD)m_userIndex) )
		{
			// There is a specific menu user and we're not it so set us to idle
			SetInactiveContext();
		}
		else
		{
			SetMainContext( CONTEXT_PRESENCE_NAVIGATING_UI );
			
			PresenceContext activeMenu( CONTEXT_PRESENCE_UI_LOCATION );

			switch( Game.GetMenuLocation() )
			{
			case GameClass::ChooseAdventure:
				{
					activeMenu.dwContextValue = CONTEXT_PRESENCE_UI_LOCATION_CHOOSING_CAREER;
					break;
				}
			case GameClass::ViewingLeaderboard:
				{
					activeMenu.dwContextValue = CONTEXT_PRESENCE_UI_LOCATION_LEADERBOARDS;
					break;
				}
			case GameClass::SettingOptions:
				{
					activeMenu.dwContextValue = CONTEXT_PRESENCE_UI_LOCATION_SETTING_OPTIONS;
					break;
				}
			default:
				WARNING("Invalid Menu location? Defaulting to in Main Menu.\n");
			case GameClass::MainMenu:
				{
					activeMenu.dwContextValue = CONTEXT_PRESENCE_UI_LOCATION_MAIN_MENU;
					break;
				}
			}

			AddSubContext(activeMenu);
		}
	}
	else if( mode_id == LobbyMode::StaticClassId() || mode_id == PlayMode::StaticClassId() )
	{
		if( PlayerManager.FindPlayerByControllerIndex( m_userIndex ) == NULL )
		{
			SetInactiveContext();
		}
		else
		{
			bool bLobby = (mode_id == LobbyMode::StaticClassId() );
			NetSession *session = Network.GetSession();
			if( session->IsLocal() )
			{
				if( Game.IsAdventure() )
				{
					SetAdventureContext();
				}
				else
				{
					SetLocalContext(bLobby);			
				}
			}
			else if( session->IsLive() )
			{
				XSESSION_LOCAL_DETAILS *details = session->GetDetails();
				if( details )
				{
					if( Matchmaking.IsStarted() )
					{
						SetMatchMadeContext(bLobby, session );
					}
					else
					{
						SetPrivateContext(bLobby, session);
					}
				}
			}
			else if( session->IsSysLink() )
			{
				SetSysLinkContext(bLobby);
			}
		}
	}
	else if( mode_id == MapEditorMode::StaticClassId() )
	{
		SetMainContext(CONTEXT_PRESENCE_EDITING_MAP);
	}
	else if( mode_id == SplashScreenMode::StaticClassId() )
	{
		// If we're looking at the splash screens, set presence to say that
		// we're in the main menu since we'll be there soon and it's not worth
		// setting up presence strings for the intro movies
		SetMainContext( CONTEXT_PRESENCE_NAVIGATING_UI );
	}
	else
	{

		ERROR( "Unknown rich presence context!" );
	}
}

///////////////////////////////////////////////////////////////////////////////

//Todo: Single Player challenges?
void RichPresence::SetAdventureContext()
{
	SetMainContext( CONTEXT_PRESENCE_PLAYING_CAREER );

	PresenceContext careerLevel( CONTEXT_PRESENCE_CAREER_LEVEL );
	
	int curAdventure = Adventure.GetCurrentAdventure();
	switch( curAdventure )
	{
	case 0: 
		careerLevel.dwContextValue = CONTEXT_PRESENCE_CAREER_LEVEL_1;
		break;
	case 1: 
		careerLevel.dwContextValue = CONTEXT_PRESENCE_CAREER_LEVEL_2;
		break;
	case 2: 
		careerLevel.dwContextValue = CONTEXT_PRESENCE_CAREER_LEVEL_3;
		break;
	case 3: 
		careerLevel.dwContextValue = CONTEXT_PRESENCE_CAREER_LEVEL_4;
		break;
	case 4: 
		careerLevel.dwContextValue = CONTEXT_PRESENCE_CAREER_LEVEL_5;
		break;
	case 5: 
		careerLevel.dwContextValue = CONTEXT_PRESENCE_CAREER_LEVEL_6;
		break;
	case 6: 
		careerLevel.dwContextValue = CONTEXT_PRESENCE_CAREER_LEVEL_7;
		break;
	default:
		careerLevel.dwContextValue = CONTEXT_PRESENCE_CAREER_LEVEL_1;
		ERROR("Invalid career level.\n");
		break;
	}

	AddSubContext( careerLevel );
}

void RichPresence::SetInactiveContext()
{
	SetMainContext( CONTEXT_PRESENCE_INACTIVE );
}

//-----------------------------------------------------------------------------

static PresenceContext GetNumPlayers()
{
	int numPlayers = PlayerManager.NumLocalPlayers();
	PresenceContext result(CONTEXT_PRESENCE_NUM_PLAYERS);
	switch( numPlayers )
	{
	case 0:
		//There are cases where this can happen ie. in lobby mode after the player is destroyed
		//waiting to transition to title mode.
		WARNING("0 Local players? Attempting to update rich presence while exiting lobby? Falling through to 1 player...\n");
		//intentionally falling through
	case 1:
		result.dwContextValue = CONTEXT_PRESENCE_NUM_PLAYERS_1;
		break;
	case 2:
		result.dwContextValue = CONTEXT_PRESENCE_NUM_PLAYERS_2;
		break;
	case 3:
		result.dwContextValue = CONTEXT_PRESENCE_NUM_PLAYERS_3;
		break;
	case 4:
		result.dwContextValue = CONTEXT_PRESENCE_NUM_PLAYERS_4;
		break;
	case 5:
		result.dwContextValue = CONTEXT_PRESENCE_NUM_PLAYERS_5;
		break;
	case 6:
		result.dwContextValue = CONTEXT_PRESENCE_NUM_PLAYERS_6;
		break;
	case 7:
		result.dwContextValue = CONTEXT_PRESENCE_NUM_PLAYERS_7;
		break;
	case 8:
		result.dwContextValue = CONTEXT_PRESENCE_NUM_PLAYERS_8;
		break;
	default:
		ERROR("Invalid number of players: (%d)\n", numPlayers);
		result.dwContextValue = CONTEXT_PRESENCE_NUM_PLAYERS_1; //ToDo: what to do here?
		break;
	}
	return result;
}

//-----------------------------------------------------------------------------

void RichPresence::SetLocalContext( bool bLobby )
{
	SetMainContext( CONTEXT_PRESENCE_PLAYING_LOCAL );

	PresenceContext gameState = GetGameState( bLobby );
	AddSubContext( gameState );

	PresenceContext playerCount  = GetNumPlayers();
	AddSubContext( playerCount );
}

void RichPresence::SetSysLinkContext( bool bLobby )
{
	SetMainContext( CONTEXT_PRESENCE_PLAYING_SYSTEM_LINK );
	PresenceContext gameState = GetGameState( bLobby );
	PresenceContext numPlayers = GetNumPlayers();
	AddSubContext( gameState );
	AddSubContext( numPlayers );	
}

void RichPresence::SetPrivateContext( bool bLobby, NetSession *session )
{
	SetMainContext( CONTEXT_PRESENCE_PLAYING_PRIVATE );
	PresenceContext gameState = GetGameState( bLobby );
	PresenceContext numOpenings = GetNumOpenings( bLobby, session );
	AddSubContext( gameState );
	AddSubContext( numOpenings );	
}

void RichPresence::SetMatchMadeContext( bool bLobby, NetSession *session )
{
	SetMainContext( CONTEXT_PRESENCE_PLAYING_MATCHMADE_GAME );
	PresenceContext gameState = GetGameState( bLobby );
	PresenceContext numOpenings = GetNumOpenings( bLobby, session );

	PresenceContext matchTypeContext(CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE);

	DWORD matchType = Matchmaking.GetCurrentMatchTypeContext();
	switch( matchType )
	{
	case CONTEXT_MATCH_TYPE_2V2:
		matchTypeContext.dwContextValue = CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_2X2;
		break;
	case CONTEXT_MATCH_TYPE_2V2V2V2:
		matchTypeContext.dwContextValue = CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_2X2X2X2;
		break;
	case CONTEXT_MATCH_TYPE_3V3:
		matchTypeContext.dwContextValue = CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_3X3;
		break;
	case CONTEXT_MATCH_TYPE_4V4:
		matchTypeContext.dwContextValue = CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_4X4;
		break;
	case CONTEXT_MATCH_TYPE_QUICKMATCH:
		matchTypeContext.dwContextValue = CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_QUICKMATCH;
		break;
	default:
		//ToDo: an unknown match type?
		ERROR("Invalid match type (%d) defaulting to (%d)\n", matchType, matchTypeContext.dwContextValue );
		//Falling through to INVALID_CONTEXT
	case INVALID_CONTEXT:
		//Todo: make a special case presence string for searching for any?	
		matchTypeContext.dwContextValue = CONTEXT_PRESENCE_MATCHMADE_GAME_TYPE_2X2;
		WARNING("Invalid Context, unknown match type - searching for Any?\n");
		break;
	}

	AddSubContext( matchTypeContext );
	AddSubContext( gameState );
	AddSubContext( numOpenings );
}
