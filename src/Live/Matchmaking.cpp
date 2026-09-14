#include "stdafx.h"
#include "Matchmaking.h"
#include "MatchmakingConfig.h"
#include "MatchmakingSearch.h"
#include "Util\Timing.h"
#include "Network\Session.h"
#include "Network\NetSession.h"
#include "Network\NetConnection.h"
#include "Network\Packets.h"
#include "Modes\LobbyMode.h"
#include "Modes\PlayMode.h"
#include "Modes\TitleMode.h"
#include "Util\DebugChannel.h"
#include "Network\SignIn.h"

// Matchmaking singleton
MatchmakingClass Matchmaking;

//-----------------------------------------------------------------------------

static int GetNumNonHiddenLiveUsers()
{
	int num_players = 0;
	for (int i = 0; i < XUSER_MAX_COUNT; i++)
	{
		UserData* user = UserManager.GetUser(i);
		if (user->IsSignedInToLive() && !user->IsHidden())
		{
			num_players++;
		}
	}
	return num_players;
}

//-----------------------------------------------------------------------------

MatchmakingClass::MatchmakingClass()
{
	m_search = NULL;
	m_registrationResults = NULL;
	m_newSession = NULL;
	m_lastMapSelected = MapId::Invalid;
	m_playerJoined = false;

	Reset();
}


MatchmakingClass::~MatchmakingClass()
{
}

//-----------------------------------------------------------------------------

DWORD MatchmakingClass::GetNatContext()
{
	return 0;
/*
	NatType type = Network.GetNatType();
	switch( type )
	{
		case NatType::Open:
			return CONTEXT_NAT_TYPE_OPEN;
		case NatType::Moderate:
			return CONTEXT_NAT_TYPE_MODERATE;
		case NatType::Strict:
			return CONTEXT_NAT_TYPE_STRICT;
		default:
			ERROR( "Invalid NAT type" );
			return CONTEXT_NAT_TYPE_OPEN;
	}
*/
}

DWORD MatchmakingClass::GetMatchTypeContext( MatchType matchType ) const
{
	switch( matchType )
	{
	case MatchType::None:
		return INVALID_CONTEXT;
	case MatchType::Any:
		return CONTEXT_MATCH_TYPE_QUICKMATCH;
	case MatchType::_2v2:
		return CONTEXT_MATCH_TYPE_2V2;
	case MatchType::_3v3:
		return CONTEXT_MATCH_TYPE_3V3;
	case MatchType::_4v4:
		return CONTEXT_MATCH_TYPE_4V4;
	case MatchType::_2v2v2v2:
		return CONTEXT_MATCH_TYPE_2V2V2V2;
	default:
		ERROR( "Unknown MatchType" );
		return INVALID_CONTEXT;
	}
}

//-----------------------------------------------------------------------------

DWORD MatchmakingClass::GetCurrentMatchTypeContext() const
{
	return GetMatchTypeContext( GetRequestedMatchType() );
}

//-----------------------------------------------------------------------------

bool MatchmakingClass::IsGameFull() const
{
	bool game_is_full = false;

	if( (m_status == MatchmakingStatus::JoinSucceeded) ||
		(m_status == MatchmakingStatus::HostFull) )
	{
		XSESSION_LOCAL_DETAILS *details = Network.GetSession()->GetDetails();
		if( details != NULL )
		{
			game_is_full = (details->dwAvailablePublicSlots == 0);
		}
	}

	return game_is_full;
}

//-----------------------------------------------------------------------------

PlaylistEntry MatchmakingClass::GetNextPlaylistEntry( MapId mapToIgnore )
{
	// Choose a random playlist entry based on the map type we're hosting
	return MatchmakingConfig.GetNextPlaylistEntry( GetHostedMatchType(), mapToIgnore );
}

//-----------------------------------------------------------------------------

void MatchmakingClass::Start( BYTE userIndex, MatchType matchType, bool rankedMatch )
{
	ASSERT_MESSAGE( IsStarted() == false, "Matchmaking trying to restart before it was stopped" );
	Reset();

	DebugChannel.Printf( "Starting matchmaking" );
	NatTypeEnum::Enum type = Network.GetNatType();
	switch( type )
	{
		case NatTypeEnum::Enum::Open: DebugChannel.Printf( "Open NAT" ); break;
		case NatTypeEnum::Enum::Moderate: DebugChannel.Printf( "Moderate NAT" ); break;
		case NatTypeEnum::Enum::Strict: DebugChannel.Printf( "Strict NAT" ); break;
	}

	m_status = MatchmakingStatus::Started;

	m_requestedMatchType = matchType;
	m_matchTypeHosted = MatchType::None;
	m_searchOwnerIndex = userIndex;
	m_searchResetRequested = true;
	m_isRanked = rankedMatch;

	m_options = MatchmakingConfig.GetOptions();

	// Request per frame update callback
	Functor<MatchmakingClass> time_func(this, &MatchmakingClass::OnTimerCallback);
	Timing.PerFrame.Request( time_func );

	// Request events when players join or quit
	FunctorSignal<MatchmakingClass> player_func(this, &MatchmakingClass::OnPlayerEvent);
	PlayerEvents.Request( player_func );
}

void MatchmakingClass::Stop()
{
	if (IsStarted())
	{
		Reset();

		// Cancel callbacks
		Functor<MatchmakingClass> time_func(this, &MatchmakingClass::OnTimerCallback);
		Timing.PerFrame.Cancel( time_func );

		FunctorSignal<MatchmakingClass> player_func(this, &MatchmakingClass::OnPlayerEvent);
		PlayerEvents.Cancel( player_func );
	}
}

//-----------------------------------------------------------------------------

void MatchmakingClass::Restart()
{
	// When restarting matchmaking, make sure we're in the lobby
	Global.ChangeGameMode( LobbyMode::StaticClassId() );

	// Destroy our old session
	Network.GetSession()->RequestDestroySession();

	m_status = MatchmakingStatus::Restarting;
}

//-----------------------------------------------------------------------------

bool MatchmakingClass::IsAllowedToHidePlayers()
{
	switch( m_status )
	{
		// server states where ghosting is discouraged
		case MatchmakingStatus::HostWaitForArbitrationResponse:
		case MatchmakingStatus::HostWaitForArbitration:
		case MatchmakingStatus::HostCountdown:
		// client states where ghosting is discouraged
		case MatchmakingStatus::StartArbitration:
		case MatchmakingStatus::WaitForArbitration:
		case MatchmakingStatus::WaitForGameStart:
			return false;

		default:
			return true;
	}
}

bool MatchmakingClass::IsAllowedToChangeTeams()
{
	// Client doesn't know when lobby is full. (STATUS = JoinSucceeded)
	int maxPlayers = 0;
	DWORD context = GetCurrentMatchTypeContext();
	switch (context)
	{
	case CONTEXT_MATCH_TYPE_2V2:		maxPlayers = 4; break;
	case CONTEXT_MATCH_TYPE_3V3:		maxPlayers = 6; break;
	case CONTEXT_MATCH_TYPE_4V4:		maxPlayers = 8; break;
	case CONTEXT_MATCH_TYPE_2V2V2V2:	maxPlayers = 8; break;
	}
	int numPlayers = PlayerManager.NumPlayers();
	if (numPlayers == maxPlayers)
	{
		return false; // all teams are full, no changing.
	}

	switch( m_status )
	{
		// server states where ghosting is discouraged
		case MatchmakingStatus::HostWaitForArbitrationResponse:
		case MatchmakingStatus::HostWaitForArbitration:
		case MatchmakingStatus::HostCountdown:
		// client states where ghosting is discouraged
		case MatchmakingStatus::StartArbitration:
		case MatchmakingStatus::WaitForArbitration:
		case MatchmakingStatus::WaitForGameStart:
		// PISAAC additions for team changing
		case MatchmakingStatus::HostingGame:
		case MatchmakingStatus::HostFull:
			return false;

		default:
			return true;
	}
}

//-----------------------------------------------------------------------------

int MatchmakingClass::GetNumPlayersForMatchType( MatchType matchType )
{
	// Using static ints here so they can be easily changed in the debugger for testing
	static int num_players_in_2v2 = 4;
	static int num_players_in_3v3 = 6;
	static int num_players_in_4v4 = 8;
	static int num_players_in_2v2v2v2 = 8;
	switch( matchType )
	{
		case MatchType::None: return 0;;
		case MatchType::Any: ERROR( "Unsupported value for this function" ); return 0;
		case MatchType::_2v2: return num_players_in_2v2;
		case MatchType::_3v3: return num_players_in_3v3;
		case MatchType::_4v4: return num_players_in_4v4;
		case MatchType::_2v2v2v2: return num_players_in_2v2v2v2;
	}
	ERROR( "Unknown match type" );
	return 0;
}

static int hostHack = 0;
int MatchmakingClass::GetNumPlayersToHost()
{
//#ifdef _DEBUG
	if ( hostHack )
	{
		return hostHack;
	}
//#endif
	ASSERT( (m_matchTypeHosted != MatchType::None) && (m_matchTypeHosted != MatchType::Any) );
	return GetNumPlayersForMatchType( m_matchTypeHosted );
}

int MatchmakingClass::GetNumTeamsToHost()
{
	switch( m_matchTypeHosted )
	{
		case MatchType::None: ERROR( "Should this be called it's not hosting" ); return 0;
		case MatchType::Any: ERROR( "m_matchTypeHosted should never be ::Any" ); return 0;
		case MatchType::_2v2: return 2;
		case MatchType::_3v3: return 2;
		case MatchType::_4v4: return 2;
		case MatchType::_2v2v2v2: return 4;
	}
	ERROR( "Unknown match type" );
	return 0;
}

//-----------------------------------------------------------------------------

// Returns true if no more players can join this team (used to test if team switching is valid)
bool MatchmakingClass::IsTeamFull( TeamId teamId )
{
	bool team_full = true;
	if (Network.IsServer())
	{
		if (teamId == TeamId::Neutral)
		{
			// New players are assigned to the neutral team which never fills.
			team_full = false;
		}
		else if( GetHostedMatchType() != MatchType::None && GetHostedMatchType() != MatchType::Any )
		{
			int num_teams = GetNumTeamsToHost();
			// Check if this team id is used by this matchmaking type
			// If not we'll return that the team is full
			if (teamId.Id < num_teams)
			{
				ASSERT( (GetNumPlayersToHost() % num_teams) == 0 );
				int players_per_team = GetNumPlayersToHost() / num_teams;

				team_full = PlayerManager.NumPlayersOnTeam( teamId ) >= players_per_team;
			}
		}
	}
	else
	{
		ERROR( "IsTeamFull should only be called on the server" );
	}
	return team_full;
}

//-----------------------------------------------------------------------------

bool MatchmakingClass::IsMapSelected()
{
	return (m_status == MatchmakingStatus::HostCountdown) ||
		(m_status == MatchmakingStatus::WaitForGameStart);
}

//-----------------------------------------------------------------------------

long MatchmakingClass::GetCountdownTimerSeconds(
	void) const
{
	long seconds= 0;
	
	if (m_status==MatchmakingStatus::HostCountdown)
	{
		float elapsed_time= Global.GetTime()-m_timeCountdownStarted;
		
		if (elapsed_time<m_options.GameCountdownTimer)
		{
			seconds= (long)(m_options.GameCountdownTimer-elapsed_time);
		}
		else
		{
			seconds= (long)m_options.GameCountdownTimer;
		}
	}
	
	return seconds;
}

MatchType MatchmakingClass::GetRequestedMatchType() const
{
	return m_requestedMatchType;
}

MatchType MatchmakingClass::GetHostedMatchType() const
{
	return m_matchTypeHosted;
}

//-----------------------------------------------------------------------------

void MatchmakingClass::PlayerArbitrationResult( Player *player, bool success )
{
	if( Matchmaking.GetStatus() == MatchmakingStatus::HostWaitForArbitrationResponse )
	{
		std::map<PlayerId,bool>::iterator it = m_playerArbitrationReady.find( player->GetPlayerId() );
		if( it != m_playerArbitrationReady.end() )
		{
			ASSERT_MESSAGE( it->second == false, "Did we receive two arbitration results for the same player" );
			it->second = true;
		}
		else
		{
			ERROR( "Arbitration result received for a player we don't know about." );
		}
	}
	else
	{
		ERROR( "PlayerArbitrationResult should only be called while in state HostWaitForArbitrationResponse" );
	}
}

// This function is called when the server receives a RequestSessionModifyPacket
void MatchmakingClass::RemotePlayerReady( Player *player )
{
	m_readyRemotePlayers[ player ] = true;
}

//-----------------------------------------------------------------------------

void MatchmakingClass::Handle( const class StartArbitrationPacket &packet )
{
	if( (GetStatus() == MatchmakingStatus::Joining) || (GetStatus() == MatchmakingStatus::JoinSucceeded) )
	{
		m_arbitrationNonce = packet.m_arbitrationNonce;
		m_readyToStartArbitration = true;
	}
	else
	{
		ERROR( "Bug 175: Received a StartArbitration message while Matchmaking wasn't in the right state" );
	}
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void MatchmakingClass::Reset()
{
	m_status = MatchmakingStatus::NotStarted;
	m_requestedMatchType = MatchType::None;
	m_matchTypeHosted = MatchType::None;
	m_searchOwnerIndex = -1;

	// We can't delete m_search here because it may still have an overlap in progress
	m_searchResetRequested = true;

	m_options = QuickmatchOptions();	// reset options to default

	m_timeTryJoinStarted = 0.0f;
	m_timeStartedHosting = 0.0f;
	m_timeLastPlayerJoined = 0.0f;
	m_timeCountdownStarted = 0.0f;
	m_timeSearchStarted = 0.0f;
	m_joinTimeouts = 0;
	m_joinRejections = 0;
	
	ZeroMemory( &m_lastSessionJoined, sizeof(m_lastSessionJoined) );
	m_isRanked = false;
	m_timeToSpendAsHost = 0.0f;
	m_canBreakGroupApart = true;
}

void MatchmakingClass::OnPlayerEvent( BaseSignal *data )
{
	if ( (data != NULL) &&
		(m_status == MatchmakingStatus::HostingGame ||
		 m_status == MatchmakingStatus::HostGathering ||
		 m_status == MatchmakingStatus::MigrateParty ||
		 m_status == MatchmakingStatus::WaitForParty) )
	{
		BaseSignal& sig = *(BaseSignal*)data;
		if (sig.GetClassId() == PlayerEventSignal::StaticClassId())
		{
			PlayerEventSignal& pev = *(PlayerEventSignal*)data;
			PlayerId pid = pev.m_playerId;
			if( pev.IsAdd() )
			{
				m_playerJoined = true;

				Player *player = PlayerManager.FindPlayer( pid );
				if( player != NULL && player->IsRemote() )
				{
					m_readyRemotePlayers[player] = false;
				}
			}
			else if( pev.IsRemove() )
			{
				Player *player = PlayerManager.FindPlayer( pev.m_playerId );
				if( m_readyRemotePlayers.find( player ) != m_readyRemotePlayers.end() )
				{
					m_readyRemotePlayers.erase( player );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void MatchmakingClass::PromotePlayerListToFullLobbyMembership(PlayerList &playerList)
{
	// Check how many teams and how many players per team we have.
	// These are used further down when auto-assigning teams.
	int num_teams = GetNumTeamsToHost();
	ASSERT( (GetNumPlayersToHost() % num_teams) == 0 );
	int players_per_team = GetNumPlayersToHost() / num_teams;

	int team_openings[TeamId::MaxNumTeams] = {0};
	for( int i = 0; i < num_teams; i++ )
	{
		team_openings[i] = players_per_team;
	}

	// remove openings for fully assigned players
	// NOTE: PlayerManager.NumPlayersOnTeam() is not accurate for this purpose
	PlayerList all_players;
	PlayerManager.GetPlayerList( all_players );
	for (unsigned i=0; i<all_players.size(); ++i)
	{
		Player* player = all_players[i];
		TeamId teamId = player->GetTeam();
		if (player->IsFullLobbyMember() && teamId != TeamId::Neutral)
		{
			unsigned index = teamId.Id; // Todo: assumption that TeamId is (0..N) index?
			if (index < TeamId::MaxNumTeams)
			{
				if( team_openings[index] == 0 )
				{
					// If not enough slots on this team, assign player to neutral
					Router.RequestTeamChange( player->GetPlayerId(), TeamId::Neutral );
				}
				else
				{
					team_openings[ index ] -= 1;
				}
			}
		}
	}

	std::map<NetConnection*,int> connection_to_num_players;

	FOREACH( PlayerList, playerList, it )
	{
		Player *player = *it;
		TeamId teamId = player->GetTeam();
		if (player->IsFullLobbyMember() == false || teamId == TeamId::Neutral)
		{
			NetConnection *con = Network.FindConnection( player->GetPlayerId() );
			ASSERT_MESSAGE( (con != NULL) || player->IsLocal(), "All Players should either be local or have an associated NetConnection" );
			connection_to_num_players[con]++;
		}
	}

	while(connection_to_num_players.empty() == false)
	{
		// find the connection with the most members needing to be promoted
		NetConnection *con = NULL;
		int connection_players = 0;
		std::map<NetConnection*,int>::iterator it = connection_to_num_players.begin();
		for(; it != connection_to_num_players.end(); it++)
		{
			if (it->second > connection_players)
			{
				connection_players = it->second;
				con = it->first;
			}
		}

		while( connection_players > 0 )
		{
			// find the best team to stick these players in
			TeamId best_team = TeamId::Invalid;
			int extra_spots = PlayerManager.MaxPlayers;
			for( int i = 0; i < num_teams; i++ )
			{
				int spots = team_openings[i] - connection_players;
				if( (spots >= 0) && ( (spots < extra_spots) || ( (spots == extra_spots) && (Global.Random.Next(2) == 0) ) ) )
				{
					best_team = TeamId::FromInt(i);
					extra_spots = spots;
				}
			}

			if( best_team == TeamId::Invalid )
			{
				for( int i = 0; i < num_teams; i++ )
				{
					if( team_openings[i] > 0 )
					{
						best_team = TeamId::FromInt(i);
					}
				}
			}

			ASSERT_MESSAGE( best_team != TeamId::Invalid, "We should always be able to find a team for people to join" );

			FOREACH( PlayerList, playerList, it )
			{
				Player *player = *it;
				// Somehow we're getting neutral players that are full-lobby-members?
				if (player->IsFullLobbyMember() == false || player->GetTeam() == TeamId::Neutral)
				{
					if (team_openings[best_team.Id] > 0)
					{
						// connection for local players will be null
						NetConnection *player_connection = Network.FindConnection( player->GetPlayerId() );
						if( player_connection == con )
						{
							connection_players--;
							team_openings[best_team.Id]--;
							Debug::Print( "SetFullMember %S\n", player->GetGamerTag() );
							Router.SetFullLobbyMember( player->GetPlayerId() );
							Router.RequestTeamChange( player->GetPlayerId(), best_team );
						}
					}
				}
			}
		}

#ifndef RETAIL_BUILD
		FOREACH( PlayerList, playerList, it )
		{
			Player *player = *it;
			NetConnection *player_connection = Network.FindConnection( player->GetPlayerId() );
			if( player_connection == con )
			{
				ASSERT_MESSAGE( player->IsFullLobbyMember(), "All players on this connection should be full lobby members now" );
			}
		}
#endif

		connection_to_num_players.erase( con );
	}
}

void MatchmakingClass::PromoteAllPlayersToFullLobbyMembers()
{
	PlayerList players = PlayerManager.GetPlayerList();
	PromotePlayerListToFullLobbyMembership( players );
}

static char* MMStatusName[] =
{
	"NotStarted",		// No matchmaking is currently in progress
	"Started",			// Start() has been called, but nothing else has happened
	"Search",			// Next action we want to perform is a search query
	"Searching",			// A search query was initiated and we're waiting for results
	"Join",				// We've been told to join the best game we've found
	"Joining",				// Search results have been returned and we're trying to connect to servers
	"CreatingClientSession",	// Waiting for client session to be created
	"JoinSucceeded",			// Join attempt succeeded and we're now a client to another player's game
	"StartArbitration",		// The host we joined has signaled us to connect with the arbitration server
	"WaitForArbitration",	// Waiting for arbitration overlap to complete (or time out)
	"WaitForGameStart",		// Client has reported its register arbitration result.
	"ClientInGame",			// Game has started and we're currently playing the game
	"JoinFailed",			// Join attempt failed.  Figure out what to do next
	"Host",					// We've been told to host a match
	"HostGathering",			// We are hosting a session, waiting for people to join
	"HostFull",				// We have enough players, but don't want to start arbitration yet for UI reasons
	"HostWaitForArbitrationResponse",	// We told clients to start arbitration.  Wait for their responses.
	"HostWaitForArbitration",	// Server has tried to connect to the arbitration server, waiting for completion
	"HostCountdown",			// Session is full and we're counting down for game to start
	"HostingGame",			// A game is being played
	"FromPrivate",			// We were told to start matchmaking but already had a private match
	"MigrateParty",			// Tell clients about new matchmaking session they should join
	"SwitchSession",			// Tell the old session to close
	"SwitchSessionPart2",	// Wait for old session to close and start the new one
	"WaitForParty",			// We've started hosting a match made game, but not advertising and waiting for friends
	"Restarting",			// Restart was called but we need to wait for old session to be destroyed
	"Failed",				// Something failed.
};

//-----------------------------------------------------------------------------

void MatchmakingClass::OnTimerCallback()
{
	// Have any players joined recently?
	if (m_playerJoined)
	{
		m_playerJoined = false; // reset flag

		m_timeLastPlayerJoined = Global.GetTime();

		PlayerList playerList;
		PlayerManager.GetPlayerList( playerList );
		for (unsigned i=0; i<playerList.size(); ++i)
		{
			Player* player = playerList[i];
			if (!player->IsFullLobbyMember())
			{
				PlayerList players_to_promote;

				if (player->IsLocal())
				{
					// Inherit full membership for players on server
					for (unsigned j=0; j<playerList.size(); ++j)
					{
						Player* other = playerList[ j ];
						if (other->IsLocal() && other->IsFullLobbyMember())
						{
							players_to_promote.push_back( player );
							break;
						}
					}
				}
				else // remote players have connections
				{
					// Check all the connections to see if this player is on
					// the same box as another player with full membership
					NetConnection*connection = Network.FindConnection( player->GetPlayerId() );
					if (connection != NULL)
					{
						PlayerList connection_players = connection->GetPlayers();
						FOREACH (PlayerList, connection_players, con_player_it)
						{
							Player *connection_player = *con_player_it;
							// New player gets full membership if they're on the same
							// box as another player that already has full membership
							if (connection_player->IsFullLobbyMember())
							{
								players_to_promote.push_back( player );
								break;
							}
						}
					}
				}

				// Only try to promote players if there are ones to promote
				if( players_to_promote.empty() == false )
				{
					PromotePlayerListToFullLobbyMembership(players_to_promote);
				}

				// Assign new players to neutral team.  They'll be given
				// a real team once the game fills up all the way.
				if (!player->IsFullLobbyMember())
				{
					Router.RequestTeamChange( player->GetPlayerId(), TeamId::Neutral );
				}
			}
		}

		// This was added when masking in the lobby was removed.
		// It's needed so teams remain balanced when new players join.
		PromoteAllPlayersToFullLobbyMembers();
	}


	if( m_searchResetRequested )
	{
		// We can't destroy the searching object until it's out of the searching state
		if( (m_search != NULL) && (m_search->GetStatus() != SearchStatus::Searching) )
		{
			delete m_search;
			m_search = NULL;
		}

		// If m_search isn't null by here, we still need to reset
		m_searchResetRequested = (m_search != NULL);
	}


	static MatchmakingStatus lastMMStatus = MatchmakingStatus::Failed;
	static bool showStatus = true;
	if ( showStatus && ( m_status != lastMMStatus ) )
	{
		Debug::Print("MP matchmaking status %s\n", MMStatusName[m_status] );
		lastMMStatus = m_status;
	}
	switch( m_status )
	{
		//---------------------------------------------------------------------
		// We've been told to start matchmaking, but nothing else has happened.
		case MatchmakingStatus::Started:
		{
			// Don't start matchmaking until we're in the lobby
			if( Global.GetActiveMode()->GetClassId() == LobbyMode::StaticClassId() )
			{
				// Do some basic initialization
				m_matchTypeHosted = MatchType::None;
				m_joinTimeouts = 0;
				m_joinRejections = 0;

				bool set_all_players_neutral = true;

				// Get rid of any AI players that might exist.  This can happen
				// if we're moving from Private match to Official match
				PlayerList players = PlayerManager.GetPlayerList();
				FOREACH( PlayerList, players, it )
				{
					Player *player = *it;
					if( player->IsAi() )
					{
						player->SetQuit();
					}
					else
					{
						// The only reason we wouldn't be the server here is when
						// we're a client going from private to player match
						if( Network.IsServer() )
						{
							Router.SetFullLobbyMember(player->GetPlayerId(), false);
						}
					}
				}
				PlayerManager.Cleanup();	// Finish clean up of removed players

				if( PlayerManager.NumRemotePlayers() == 0 )
				{
					// ... then start searching for a game
					DebugChannel.Printf( "Trying to search for games" );
					m_status = MatchmakingStatus::Search;
				}
				else
				{
					if( Network.IsServer() )
					{
						// If there is still more than one player we have to do a
						// more complicated transition to Official match
						DebugChannel.Printf( "Trying to transition from private match to matchmaking" );
						m_status = MatchmakingStatus::FromPrivate;
					}
					else
					{
						// If we're already a client in a game, then we don't need to search
						DebugChannel.Printf( "Trying to rejoin host" );
						set_all_players_neutral = false;	// don't try to override what the host is doing
						m_status = MatchmakingStatus::Joining;
					}
				}

				if( set_all_players_neutral )
				{
					// Set all players to neutral
					players = PlayerManager.GetPlayerList();
					FOREACH( PlayerList, players, it )
					{
						Player *player = *it;
						ASSERT( player->IsHuman() );
						Router.RequestTeamChange(player->GetPlayerId(), TeamId::Neutral);
					}
				}
			}
			else
			{
				// Todo: This shouldn't happen, but it appears okay if it does
				WARNING( "Told to start matchmaking, but not in the lobby yet" );
			}
			break;
		}

		//---------------------------------------------------------------------
		// We want to start matchmaking, but we were already hosting a game
		// with other players
		case MatchmakingStatus::FromPrivate:
		{
			int party_size = PlayerManager.NumPlayers();

			if( m_requestedMatchType == MatchType::Any )
			{
				m_matchTypeHosted = MatchmakingConfig.GetMatchTypeToHostForGroup( party_size );
			}
			else
			{
				int requested_size = Matchmaking.GetNumPlayersForMatchType( m_requestedMatchType );
				if( requested_size < party_size )
				{
					ERROR( "There are too many players for the selected match type.  This should have been guarded against." );
					// TODO: Don't let host switch to Player Match if they have too many
					//       players for the specific match type
					DisplayAlertDialog(
						XUSER_INDEX_ANY,
						NULL,
						AlertDialogStyle::OK,
						IDS_ALERT_TOO_MANY_PLAYERS_FOR_MATCHMAKING_MESSAGE);
					m_matchTypeHosted = MatchmakingConfig.GetMatchTypeToHostForGroup( party_size );
				}
				else
				{
					m_matchTypeHosted = m_requestedMatchType;
				}
			}

			switch( m_matchTypeHosted )
			{
				case MatchType::_2v2: DebugChannel.Printf( "Hosting 2v2 game" ); break;
				case MatchType::_3v3: DebugChannel.Printf( "Hosting 3v3 game" ); break;
				case MatchType::_4v4: DebugChannel.Printf( "Hosting 4v4 game" ); break;
				case MatchType::_2v2v2v2: DebugChannel.Printf( "Hosting 2v2v2v2 game" ); break;
				default: DebugChannel.Printf( "Hosting unknown game" );break;
			}

			m_readyRemotePlayers.clear();

			// Keeps the old session around, but give us the ability to create a new one
			Player *lobby_owner = PlayerManager.FindPlayer( Game.GetLobbyOwner() );
			if( (lobby_owner != NULL) && (lobby_owner->IsLocal()) )
			{
				DWORD owner = lobby_owner->GetControllerIndex();
				// TODO: Don't advertize this to matchmaking until all clients rejoin or we time out
				m_newSession = new Session( owner, SessionType::LivePlayerMatchHost, m_matchTypeHosted );
			}
			else
			{
				ERROR( "There's either no lobby owner or lobby owner isn't a local player" );
			}

			m_timeStartedHosting = Global.GetTime();
			m_timeLastPlayerJoined = Global.GetTime();
			m_timeToSpendAsHost = m_options.PartyWaitTime;
			m_status = MatchmakingStatus::MigrateParty;
			break;
		}

		//---------------------------------------------------------------------
		// A new matchmaking session has been created.  Tell our clients to
		// abandon the old session and join the new one.
		case MatchmakingStatus::MigrateParty:
		{
			// If the new session hasn't been created yet, early out
			if( !m_newSession->IsSessionReady() )
			{
				break;
			}
			m_newSession->QosListen();

			// Tell all clients to join the new session
			Router.MigrateSession( m_newSession->GetSessionInfo() );

			// Remember how many players were in the game before migrating
			m_numberOfPlayersToWaitFor = PlayerManager.NumPlayers();
			m_timeStartedWaiting = Global.GetTime();

			m_status = MatchmakingStatus::SwitchSession;
			break;
		}

		case MatchmakingStatus::SwitchSession:
		{
			// Give clients a chance to quit out of the game after they've
			// received the migration signal
			float elapsed = Global.GetTime() - m_timeStartedWaiting;
			if ((PlayerManager.NumRemotePlayers() != 0) && (elapsed < 3.0f))
			{
				// Early out if not all players have left
				break;
			}

			m_timeStartedWaiting = Global.GetTime();

			// Make all local players leave the old session and join the new one.
			PlayerList players = PlayerManager.GetPlayerList();
			PlayerList local_players;
			FOREACH( PlayerList, players, it )
			{
				Player *player = *it;
				if( player->IsLocal() )
				{
					JoinLeaveStruct leave_struct(player);
					Network.GetSession()->PlayerLeave( leave_struct );
					local_players.push_back( player );
				}
			}
			
			// Make sure migrate session message gets sent before destroying our session
			Network.FlushSendBuffers();

			// Completely shut down old session (deletes all remote players)
			Network.GetSession()->RequestDestroySession();

			m_status = MatchmakingStatus::SwitchSessionPart2;
			break;
		}

		case MatchmakingStatus::SwitchSessionPart2:
		{
			NetSession *session = Network.GetSession();
			// Wait for old session to get deleted
			if( !session->IsValid() && !session->IsWaitingOnOverlap() )
			{
				// When entering matchmaking, make sure a reasonable default
				// map is set.  If a user map is set, there could be problems
				// with players that aren't allowed to view user content
				Game.Settings.Map = MapManager.GetDefaultMap();

				// Setup the new session from the one we told all our clients about
				Network.GetSession()->CreateHostFromSession( m_newSession );

				// Add all our local players to the new session
				PlayerList local_players = PlayerManager.GetLocalPlayers();
				FOREACH( PlayerList, local_players, it )
				{
					Player *player = *it;
					JoinLeaveStruct join_struct(player);
					Network.GetSession()->PlayerJoin( join_struct );
				}

				m_status = MatchmakingStatus::WaitForParty;
			}
			break;
		}

		//---------------------------------------------------------------------
		// We've created a new matchmaking session that isn't advertised.
		// Wait around until we time out or all our buddies join up.
		case MatchmakingStatus::WaitForParty:
		{
			float elapsed = Global.GetTime() - m_timeStartedWaiting;
			bool start_gathering = false;
			if( PlayerManager.NumPlayers() == m_numberOfPlayersToWaitFor )
			{
				DebugChannel.Printf( "All clients rejoined" );
				start_gathering = true;
			}
			else if( elapsed > m_options.PartyWaitTime )
			{
				DebugChannel.Printf( "Gave up waiting for clients to rejoin" );
				start_gathering = true;
			}

			if (start_gathering)
			{
				// Make everyone we brought over from private match full lobby members
				PromoteAllPlayersToFullLobbyMembers();

				// Don't automatically break apart groups that come in together
				m_canBreakGroupApart = false;

				m_status = MatchmakingStatus::HostGathering;
			}
			break;
		}

		//---------------------------------------------------------------------
		// We want to search, but nothing has been set up yet.
		case MatchmakingStatus::Search:
		{
			DebugChannel.Printf( "Searching for games" );

			if( m_search != NULL )
			{
				// request that the old search results get deleted
				m_searchResetRequested = true;
			}
			else
			{
				// Count how many non-ghosted players want to join matchmaking
				int num_players = GetNumNonHiddenLiveUsers();

				//WARNING( "Starting matchmaking search for %d players", num_players);
				Debug::Print( "MP searching for games...\n" );
				m_search = new MatchmakingSearch( m_searchOwnerIndex, m_requestedMatchType, num_players );
				m_timeSearchStarted = Global.GetTime();

				// clear arbitration nonce whenever we start a new search
				m_arbitrationNonce = 0;

				m_status = MatchmakingStatus::Searching;
			}

			break;
		}

		//---------------------------------------------------------------------
		// A Search has been initiated and we're waiting for results from Live
		case MatchmakingStatus::Searching:
		{
			ASSERT( m_search != NULL );
			SearchStatus search_status = m_search->GetStatus();
			if( search_status == SearchStatus::Finished )
			{
				float elapsed_search_time = Global.GetTime() - m_timeSearchStarted;
				DebugChannel.Printf( "Search completed in %0.2f seconds", elapsed_search_time );

				if( m_search->GetNumResults() > 0 )
				{
					Debug::Print( "MP matchmaking %d games found.\n", m_search->GetNumResults() );
					// If the search succeeded, try to join a game
					DebugChannel.Printf( "%d games found", m_search->GetNumResults() );

					Network.GetSession()->FindLiveGame();
					m_timeTryJoinStarted = Global.GetTime();
					m_status = MatchmakingStatus::Join;
				}
				else
				{
					// No games found.  Start hosting.
					Debug::Print( "MP no games found, hosting.\n" );
					DebugChannel.Printf( "No games found" );
					m_status = MatchmakingStatus::Host;
				}
			}
			else if( search_status == SearchStatus::Error )
			{
				// Matchmaking search failed, count this as a failed join attempt
				m_joinRejections++;
				DebugChannel.Printf( "Error while searching for games" );
				m_status = MatchmakingStatus::JoinFailed;
			}
			break;
		}

		//---------------------------------------------------------------------
		// Live returned results, try to join the best game on the list
		case MatchmakingStatus::Join:
		{
			float elapsed_time = Global.GetTime() - m_timeTryJoinStarted;
			if( elapsed_time > m_options.TryJoinTimeout )
			{
			// don't let join attempt expire if NAT negotiation is occurring. It will time out eventually.
				if ( !Network.GetSession()->IsNegotiating() )
				{
					// join attempt failed because session was never ready
					m_joinRejections++;
					DebugChannel.Printf( "Failed to join game" );
					m_status = MatchmakingStatus::JoinFailed;
				}
			}
			else if( Network.GetSession()->CanTryJoin() )
			{
				// Try to join a different session then the last one we tried
				ASSERT_MESSAGE( m_search->GetNumResults() >= 1, "We shouldn't get here unless there's at least one search result" );

				DWORD slots_needed = GetNumNonHiddenLiveUsers();

		/*
				// Look through our results for a server with enough open
				// public slots to fit all the users signed in to this box
				PXSESSION_SEARCHRESULT result = NULL;
				int num_results = m_search->GetNumResults();
				for (int i = 0; i < num_results; i++)
				{
					PXSESSION_SEARCHRESULT r = m_search->GetSearchResult(i);
					if (r->dwOpenPublicSlots >= slots_needed)
					{
						if( memcmp(&r->info.sessionID, &m_lastSessionJoined, sizeof(XNKID)) == 0 )
						{
							// Found the game we just left, ignore it and keep looking
							DebugChannel.Printf( "Duplicate game found, ignoring..." );
						}
						else
						{
							// Found a new game, try to join it
							result = r;
							break;
						}
					}
				}
		*/

				if ( m_search->GetNumResults() > 0 )
				{
				// TODO: 

					// Remember which session we tried to join
					//m_lastSessionJoined = result->info.sessionID;

					Network.GetSession()->FindLiveGame();

					std::vector<SBServer> friendServers;
					std::vector<SBServer> openServers;

					int nResults = m_search->GetNumResults();
					for ( int sr = 0; sr < nResults; sr++ )
					{
						SBServer server = m_search->GetGSSearchResult( sr );
						SessionAccess serverAccess = (SessionAccess) SBServerGetIntValue( server, (const gsi_char*) L"lobbyprivacy", 0 );
						if ( serverAccess == SessionAccess::FRIENDS_ONLY )
						{
							int hostProfile = SBServerGetIntValue( server, (const gsi_char*) L"hostprofile", 0 );
							if ( Network.GamespyProfileIsBuddy( hostProfile ) )
							{
								friendServers.push_back( server );
							}
						}
						else if ( serverAccess == SessionAccess::OPEN )
						{
							openServers.push_back( server );
						}
					}
					SBServer serverToJoin = NULL;
				// IF THERE are friends-only games that we have access to, choose one of them first
					if ( friendServers.size() )
					{
						int nGames = friendServers.size();
						int gameToJoin = Global.Random.Pick( 0, nGames-1 );

						serverToJoin = friendServers[gameToJoin];
					}
					if ( !serverToJoin && openServers.size() )
					{
						int nGames = openServers.size();
						int gameToJoin = Global.Random.Pick( 0, nGames-1 );

						serverToJoin = openServers[gameToJoin];
					}

					if ( serverToJoin )
					{
						Network.GetSession()->TryGSJoin( serverToJoin );
						// reset the try join timer to give us a better chance of connecting
						m_timeTryJoinStarted = Global.GetTime();

						m_status = MatchmakingStatus::CreatingClientSession;
					}
					else
					{
						m_status = MatchmakingStatus::Host;
					}
				}
				else
				{
					// No new games were found.  Start hosting.
					DebugChannel.Printf( "No new games found" );
					m_status = MatchmakingStatus::Host;
				}
			}
			break;
		}

		//---------------------------------------------------------------------
		// TryJoin was called and we're waiting for it to connect to the server
		// and create a live session
		case MatchmakingStatus::CreatingClientSession:
		{
			NetSession *session = Network.GetSession();

			if( !(session->IsConnecting() || session->IsCreatingSession()) )
			{
				m_readyToStartArbitration = false;
				m_status = MatchmakingStatus::Joining;
			}
			break;
		}

		//---------------------------------------------------------------------
		// Client session created. Wait for join attempt to succeed or time out
		case MatchmakingStatus::Joining:
		{
			NetSession *session = Network.GetSession();

			if( session->IsJoining() )
			{
				float elapsed_time = Global.GetTime() - m_timeTryJoinStarted;
				if( elapsed_time > m_options.TryJoinTimeout )
				{
					m_joinTimeouts++;
					DebugChannel.Printf( "Join timed out after %0.2f seconds", elapsed_time );

					m_status = MatchmakingStatus::JoinFailed;
				}
			}
			else if( session->IsJoined() )
			{
				float elapsed_time = Global.GetTime() - m_timeTryJoinStarted;
				DebugChannel.Printf( "Joined game in %0.2f seconds", elapsed_time );

				// TODO: Move this somewhere so it won't need to be done in two places
				Router.RequestSessionModify( session->GetSessionId() );

				m_status = MatchmakingStatus::JoinSucceeded;
			}
			else
			{
				m_joinRejections++;
				DebugChannel.Printf( "Failed to join game" );
				m_status = MatchmakingStatus::JoinFailed;
			}
			break;
		}

		//---------------------------------------------------------------------
		// Join succeeded and we are now a client in another player's game
		case MatchmakingStatus::JoinSucceeded:
		{
		// short-circuit arbitration
			m_status = MatchmakingStatus::WaitForGameStart;
		/*
			if( m_readyToStartArbitration )
			{
				// Wait in this state until something external happens.
				// External event will be either the player on this box quitting
				// out of matchmaking or it will be our host telling us to go into
				// the StartArbitration state.
				XSESSION_LOCAL_DETAILS *details = Network.GetSession()->GetDetails();
				if (details != NULL)
				{
					int target_players = details->dwMaxPublicSlots;
					int num_players = PlayerManager.NumPlayers();
					if( num_players == target_players )
					{
						for( int i = 0; i < (int)details->dwReturnedMemberCount; i++ )
						{
							XUID xuid = details->pSessionMembers[i].xuidOnline;
							Player *player = PlayerManager.FindPlayer( xuid );
							DebugChannel.Printf( "%s 0x%016I64x", player ? (player->IsLocal() ? "Local":"Remote" ):"No player", xuid );
						}
						DebugChannel.Printf( "Register Arbitration (%d) players", num_players );
					}

					m_status = MatchmakingStatus::StartArbitration;
				}
			}
		*/
			break;
		}

		//---------------------------------------------------------------------
		// Our host is ready to start the match.  All clients need to register
		// with the arbitration server and respond.
		case MatchmakingStatus::StartArbitration:
		{
			DebugChannel.Printf( "Registering with Arbitration Server" );

			// We're starting arbitration, so clear our arbitration flag
			m_readyToStartArbitration = false;

			if( m_registrationResults != NULL )
			{
				delete m_registrationResults;
				m_registrationResults = NULL;
			}

			ZeroMemory( &m_arbitrationOverlap, sizeof(m_arbitrationOverlap) );

			if( IsRanked() )
			{
				ASSERT_MESSAGE( m_arbitrationNonce != 0, "By now, we should have received the nonce to use for communicating with the arbitration server from our host" );
				Network.GetSession()->ArbitrationRegister( m_arbitrationNonce, &m_registrationResults, &m_arbitrationOverlap );
			}
			else
			{
				ASSERT_MESSAGE( m_arbitrationNonce == 0, "Sainity check.  Arbitration nonce should be zero in unranked matches" );
			}
			m_status = MatchmakingStatus::WaitForArbitration;
			break;
		}

		//---------------------------------------------------------------------
		// We called XSessionArbitrationRegister and are waiting for the result
		case MatchmakingStatus::WaitForArbitration:
		{
			// TODO: Handle case where overlap takes to long?
			if( 1 ) //XHasOverlappedIoCompleted( &m_arbitrationOverlap ) )
			{
				// Use the same mechanism whether we're in a ranked game or not
				// to let server know we're ready.  If ranked, we acutally make
				// sure we were successful, if unranked just return true.
				bool success = true;
				if( IsRanked() )
				{
					DWORD result = ERROR_SUCCESS;
					HRESULT hr = ERROR_SUCCESS;//XGetOverlappedResult( &m_arbitrationOverlap, &result, false );
					success = (hr == ERROR_SUCCESS) && (result == ERROR_SUCCESS);
				}
				Router.ArbitrationRegisterResult( success );

				DebugChannel.Printf( "Registration %s", success ? "succeeded" : "failed");

				m_status = MatchmakingStatus::WaitForGameStart;
			}
			break;
		}

		//---------------------------------------------------------------------
		// We've registered with arbitration server, now we're just waiting
		// for the game to start.
		case MatchmakingStatus::WaitForGameStart:
		{
			// Nothing to do but wait for the server to start the game
			if( Global.GetActiveMode()->GetClassId() == PlayMode::StaticClassId() )
			{
				m_status = MatchmakingStatus::ClientInGame;
			}
			break;
		}

		//---------------------------------------------------------------------
		// The game has started and we're waiting for it to end.
		case MatchmakingStatus::ClientInGame:
		{
			// Wait until we're back in the lobby and start over again
			if( Global.GetActiveMode()->GetClassId() == LobbyMode::StaticClassId() )
			{
				if( m_isRanked )
				{
					// If we're playing a ranked match, restart matchmaking
					Restart();
				}
				else
				{
					// In player matches, go back to the lobby and wait for the
					// server to start a new game again.
					Router.RequestSessionModify( Network.GetSession()->GetSessionId() );
					m_status = MatchmakingStatus::JoinSucceeded;
				}
			}
			break;
		}

		//---------------------------------------------------------------------
		// Joining failed, decide if we should search again or start hosting
		case MatchmakingStatus::JoinFailed:
		{
			DebugChannel.Printf( "Join attempt failed" );

			// Matchmaking decided to time out the join request.  Let the session know.
			Network.GetSession()->RequestDestroySession();

			// Quick check to make sure we're still signed in to LIVE
			if (!SignIn.IsSignedInToLive(m_searchOwnerIndex))
			{
				// If we're no longer on live, quit out to the title menu
				// and show a dialog telling people what happened
				Global.ChangeGameMode( TitleMode::StaticClassId() );
				DisplayAlertDialog(
					XUSER_INDEX_ANY,
					NULL,
					AlertDialogStyle::OK,
					IDS_ALERT_MATCHMAKING_LOST_CONNECTION_TO_LIVE);
			}

			bool switch_to_host = false;
			switch_to_host |= (m_options.JoinFailuresBeforeHosting > 0) && ((m_joinTimeouts + m_joinRejections) >= m_options.JoinFailuresBeforeHosting);
			switch_to_host |= (m_options.JoinTimeoutsBeforeHosting > 0) && (m_joinTimeouts >= m_options.JoinTimeoutsBeforeHosting);
			switch_to_host |= (m_options.JoinRejectionsBeforeHosting  > 0) && (m_joinRejections >= m_options.JoinRejectionsBeforeHosting );

			m_status = switch_to_host ? MatchmakingStatus::Host : MatchmakingStatus::Search;
			break;
		}

		//---------------------------------------------------------------------
		// Start trying to host games
		case MatchmakingStatus::Host:
		{
			// Once we start hosting, forget the last session we joined
			ZeroMemory( &m_lastSessionJoined, sizeof(m_lastSessionJoined) );

			if( m_requestedMatchType == MatchType::Any )
			{
				int party_size = PlayerManager.NumLocalHumanPlayers();
				m_matchTypeHosted = MatchmakingConfig.GetMatchTypeToHostForGroup( party_size );
			}
			else
			{
				m_matchTypeHosted = m_requestedMatchType;
			}

			switch( m_matchTypeHosted )
			{
				case MatchType::_2v2: DebugChannel.Printf( "Hosting 2v2 game" ); break;
				case MatchType::_3v3: DebugChannel.Printf( "Hosting 3v3 game" ); break;
				case MatchType::_4v4: DebugChannel.Printf( "Hosting 4v4 game" ); break;
				case MatchType::_2v2v2v2: DebugChannel.Printf( "Hosting 2v2v2v2 game" ); break;
				default: DebugChannel.Printf( "Hosting unknown game" );break;
			}

			m_readyRemotePlayers.clear();
			// When starting a new hosting session from scratch,
			// flag it as able to break apart
			m_canBreakGroupApart = true;

			if( Network.GetSession()->IsValid() )
			{
				// Kill our old session if one exists
				Network.GetSession()->RequestDestroySession();
			}
			else if( !Network.GetSession()->IsWaitingOnOverlap() )
			{
				// No session exists and all session overlaps are complete

				// When creating a new host, make sure a reasonable default
				// map is set.  If a user map is set, there could be problems
				// with players that aren't allowed to view user content
				Game.Settings.Map = MapManager.GetDefaultMap();

				Network.GetSession()->HostLiveGame();
				m_timeStartedHosting = Global.GetTime();
				m_timeLastPlayerJoined = Global.GetTime();
				m_timeToSpendAsHost = Global.Random.NextFloat( m_options.MinHostingTime, m_options.MaxHostingTime );
				m_status = MatchmakingStatus::HostGathering;
			}
			break;
		}

		//---------------------------------------------------------------------
		// We've created a host and are waiting for people to join
		case MatchmakingStatus::HostGathering:
		{
			float elapsed_time_as_host = Global.GetTime() - m_timeStartedHosting;
			bool abort_hosting = false;
			int num_players = PlayerManager.NumPlayers();

			// If all the players are local, there is no risk of breaking apart groups.
			// Don't spend a long time hosting and waiting for more players.
			// Otherwise split-screen groups take too long to find eachother.
			bool brief_hosting = false;
			if (num_players > 1)
			{
				if (PlayerManager.NumRemotePlayers() == 0)
				{
					brief_hosting = true;
				}
			}

			Player *creator = PlayerManager.FindPlayer( Network.GetSession()->GetSessionCreator() );
			if (creator == NULL)
			{
				// If the session creator is no longer around, start searching over again.
				abort_hosting = true;
			}
			else if (num_players == GetNumPlayersToHost())
			{
				// We've found enough people to start a game.
				m_timeHostFilledUp = Global.GetTime();
				m_timeToSpendInFilledState = m_options.SelectingMapDelayWithNewPlayers;
				m_status = MatchmakingStatus::HostFull;

				qr2_send_statechanged( NULL );
			}
			else if( num_players <= 1 || brief_hosting )
			{
				abort_hosting = (elapsed_time_as_host > m_timeToSpendAsHost);
			}
			else
			{
				// We've found some people, but not enough to start a game.
				// Check if we should break this group apart and try again
				if( m_canBreakGroupApart )
				{
					float time_since_last_join = Global.GetTime() - m_timeLastPlayerJoined;

					float percent_full = (float)PlayerManager.NumPlayers() / (float)GetNumPlayersToHost();
					float break_time = MatchmakingConfig.GetBreakApartTimeForPercentFull(percent_full);
					abort_hosting = (time_since_last_join > break_time);
				}
			}

		// don't allow host to abort if in the middle of NAT negotiation
			if (abort_hosting && !Network.GetSession()->IsNegotiating() )
			{
				Debug::Print( "MP host time expired.\n" );

				// Stop hosting and switch back to searching
				DebugChannel.Printf( "Gave up hosting after %d seconds", (int)elapsed_time_as_host );

				Network.GetSession()->RequestDestroySession();
				m_status = MatchmakingStatus::Started;
			}
			break;
		}

		//---------------------------------------------------------------------
		// We have enough players, but wait to start arbitration for UI reasons
		case MatchmakingStatus::HostFull:
		{
			if (PlayerManager.NumPlayers() != GetNumPlayersToHost())
			{
				// Return to gathering if we lose players
				m_status = MatchmakingStatus::HostGathering;
			}
			else if ((Global.GetTime() - m_timeHostFilledUp) > m_timeToSpendInFilledState)
			{
				// We have the right number of players to start and we've been
				// waiting in this state for enough time.  Now, check to see if
				// all the players are ready so we can start arbitration
				bool all_players_ready = true;
				PlayerList players = PlayerManager.GetPlayerList();
				FOREACH( PlayerList, players, it )
				{
					Player *player = *it;
					if( player->IsLocal() == false )
					{
						bool player_ready = m_readyRemotePlayers[ player ];

						// If one player on a connection is ready, all of them are
						if( player_ready )
						{
							// Find the connection with this player on it
							NetConnection *con = Network.FindConnection( player->GetPlayerId() );
							if( con != NULL )
							{
								// Set all players on this connection to ready
								// TODO: Maybe ready should be per connection instead of per player
								PlayerList con_players = con->GetPlayers();
								FOREACH( PlayerList, con_players, con_it )
								{
									Player *con_player = *con_it;
									
									std::map<Player*,bool>::iterator map_it;
									map_it = m_readyRemotePlayers.find( con_player );
									if( map_it != m_readyRemotePlayers.end() )
									{
										map_it->second = true;
									}
								}
							}
						}

						all_players_ready &= m_readyRemotePlayers[ player ];
					}
				}
				
				XSESSION_LOCAL_DETAILS *details = Network.GetSession()->GetDetails();
				if( all_players_ready && (details != NULL) && (details->dwActualMemberCount == GetNumPlayersToHost()))
				{
				/*
					int num_players = details->dwActualMemberCount;

					for( int i = 0; i < (int)details->dwReturnedMemberCount; i++ )
					{
						XUID xuid = details->pSessionMembers[i].xuidOnline;
						Player *player = PlayerManager.FindPlayer( xuid );
						DebugChannel.Printf( "%s 0x%016I64x", player ? (player->IsLocal() ? "Local":"Remote" ):"No player", xuid );
					}
					DebugChannel.Printf( "%d players joined", num_players );
					DebugChannel.Printf( "Starting Arbitration" );

					// Tell all the clients to register themselves with the arbitration server
					// This messaging is still used in unranked games, but the nonce returned here will be zero
				*/
				/* BYPASS ALL THIS ARBITRATION STUFF FOR PC

					ULONGLONG arbitration_nonce = Network.GetSession()->GetArbitrationNonce();
					Router.SignalStartArbitration( arbitration_nonce );

					// Set up list of players that we're waiting on to register with arbitration
					m_playerArbitrationReady.clear();
					PlayerList players = PlayerManager.GetPlayerList();
					FOREACH( PlayerList, players, it )
					{
						Player *player = *it;
						bool is_ready = player->IsLocal();
						m_playerArbitrationReady[ player->GetPlayerId() ] = is_ready;
					}
				*/
					m_timeCountdownStarted = Global.GetTime();
					m_status = MatchmakingStatus::HostWaitForArbitration;
				}
			}
			break;
		}

		//---------------------------------------------------------------------
		// We have a full game and we've told clients to register themselves
		// with arbitration.  Waiting for their response.
		case MatchmakingStatus::HostWaitForArbitrationResponse:
		{
			m_status = MatchmakingStatus::HostWaitForArbitration;
		/*
			float elapsed = Global.GetTime() - m_timeHostFilled;

			// Check to see if we've received arbitration responses from all players
			bool all_clients_registered = true;
			std::map<PlayerId,bool>::iterator it = m_playerArbitrationReady.begin();
			for( ; it != m_playerArbitrationReady.end(); it++ )
			{
				all_clients_registered &= it->second;
			}

			if( all_clients_registered || (elapsed >= m_options.ArbitrationConfirmationTimeout) )
			{
				s_statusText.push_back( all_clients_registered ? L"All clients registered with Arbitration" : L"Timed out waiting for clients to register" );

				ZeroMemory( &m_arbitrationOverlap, sizeof(m_arbitrationOverlap) );
				// Only need to register host with arbitration server if it's a ranked game
				if( IsRanked() )
				{
					ULONGLONG arbitration_nonce = Network.GetSession()->GetArbitrationNonce();
					Network.GetSession()->ArbitrationRegister( arbitration_nonce, &m_registrationResults, &m_arbitrationOverlap );
				}
				m_status = MatchmakingStatus::HostWaitForArbitration;
			}
		*/
			break;
		}

		//---------------------------------------------------------------------
		// Host has asked clients to register with the arbitration server and
		// has either received responses or timed out.  Final step is for host
		// to register with arbitration
		case MatchmakingStatus::HostWaitForArbitration:
		{
			// TODO: Handle case where overlap takes to long?
			if( 1 ) //XHasOverlappedIoCompleted( &m_arbitrationOverlap ) )
			{
				bool success = true;
				// arbitration overlap is only valid if we're in a ranked game
				if( IsRanked() )
				{
					DWORD result = ERROR_SUCCESS;
					HRESULT hr = ERROR_SUCCESS;//XGetOverlappedResult( &m_arbitrationOverlap, &result, false );
					success = (hr == ERROR_SUCCESS) && (result == ERROR_SUCCESS);
				}

				if( success )
				{
					if( IsRanked() )
					{
						// Make sure the list of people registered with arbitration
						// is consistant with what we think it should be.  If it isn't
						// we'll need to boot some players.
						std::map<PlayerId,bool> remove_player;
						PlayerList players = PlayerManager.GetPlayerList();
						FOREACH( PlayerList, players, it )
						{
							Player *player = *it;
							remove_player[ player->GetPlayerId() ] = true;
						}
					/*
						for( int i = 0; i < (int)m_registrationResults->wNumRegistrants; i++ )
						{
							XSESSION_REGISTRANT &reg = m_registrationResults->rgRegistrants[i];
							for( int j = 0; j < (int)reg.bNumUsers; j++ )
							{
								XUID xuid = reg.rgUsers[j];
								Player *player = PlayerManager.FindPlayer( xuid );
								remove_player[ player->GetPlayerId() ] = false;
							}
						}
					*/
						int num_players_to_drop = 0;
						std::map<PlayerId,bool>::iterator it = remove_player.begin();
						for( ; it != remove_player.end(); it++ )
						{
							PlayerId player_id = it->first;
							if( it->second == true )
							{
								Player *player = PlayerManager.FindPlayer( player_id );
								XUID xuid = player ? player->GetXuid() : 0x0;
								DebugChannel.Printf( "Remove - 0x%016I64x", xuid );
								num_players_to_drop++;
							}
						}
						// TODO: Handle case where players should be removed from session
						ASSERT_MESSAGE( num_players_to_drop == 0, "Need to handle case where players should be removed from session" );
					}

					DebugChannel.Printf( "Arbitration setup finalized" );
					DebugChannel.Printf( "Starting game in %0.2f...", m_options.GameCountdownTimer );
					m_timeCountdownStarted = Global.GetTime();
				}
				else
				{
					DebugChannel.Printf( "Failed to setup arbitration" );
					ERROR( "Failed to setup arbitration" );
				}

				// The final list of players has been decided.  Now choose what map to play on.
				MapId ignore_map = m_lastMapSelected;
				PlaylistEntry next_match = GetNextPlaylistEntry( ignore_map );
				MapId id = next_match.m_mapId;
				const MapInfo *info = MapManager.Find(id);
				if( info != NULL )
				{
					// Set map and game settings
					m_lastMapSelected = id;
					id = info->GetId();
					Router.ChangeMap( id );

					GameSettings& opts = Game.Settings;
					MapId save = opts.Map;
						opts.ChangeMap( save ); // reset
					Router.UpdateSettings( opts );

					// Promote all players in the lobby to full members...
					PromoteAllPlayersToFullLobbyMembers();

					// ...and go to game countdown
					m_status = MatchmakingStatus::HostCountdown;
					Router.SoundCue( AudioCue::GameStartCounter, TeamId::Invalid, AUDIO_POSITION_NONE );
				}
				else
				{
					// Couldn't find a map to play, wait around for DLC to download?
					ERROR("Map is not listed in manager?\n");
				}
			}
			break;
		}
		
		//---------------------------------------------------------------------
		// Session is full and we're counting down for game to start
		case MatchmakingStatus::HostCountdown:
		{
			float elapsed_time = Global.GetTime() - m_timeCountdownStarted;
			if( elapsed_time >= m_options.GameCountdownTimer )
			{
				// Get the game starting
				Router.GameStart();	// set Game status to Starting

				// Now that this group has started a game together,
				// don't automatically break them apart
				m_canBreakGroupApart = false;

				m_status = MatchmakingStatus::HostingGame;
			}

			break;
		}

		//---------------------------------------------------------------------
		// Game is being played
		case MatchmakingStatus::HostingGame:
		{
			// If we're back in the lobby, we should start gathering players again
			if( Global.GetActiveMode()->GetClassId() == LobbyMode::StaticClassId() )
			{
				if( IsRanked() )
				{
					// If we're playing a ranked match, restart matchmaking
					Restart();
				}
				else
				{
					// In player matches, return everyone to the same lobby.

				// XXX - Why do this? We want to keep everyone in the lobby. The SessionModifyRequest is coming in before this,
				// so we end up with everyone back in the lobby, but nobody ready...
					//m_readyRemotePlayers.clear();

				// start reporting the game again, in case people jump in & out
					//peerStartReporting( Network.GetSession()->GetGSPeerByUser( 0 ) );

					if (PlayerManager.NumPlayers() == GetNumPlayersToHost())
					{
						// If everyone has stayed together, stay at the "selecting map" screen a bit longer
						m_timeHostFilledUp = Global.GetTime();
						m_timeToSpendInFilledState = m_options.SelectingMapDelayForEstablishedGroup;
						m_status = MatchmakingStatus::HostFull;
					}
					else
					{
						m_status = MatchmakingStatus::HostGathering;
					}

					Network.GetSession()->GSListenOnHostSocket();
					qr2_send_statechanged( NULL );
				}
			}
			break;
		}

		//---------------------------------------------------------------------
		// Waiting for any preexisting session to be destroyed
		case MatchmakingStatus::Restarting:
		{
			// If our session isn't valid and we're not waiting on an overlap
			// then it's okay to continue
			if( Network.GetSession()->IsValid() == false )//&& Network.GetSession()->IsWaitingOnOverlap() )
			{
				// Remember matchmaking values since they get cleared by Stop()
				BYTE owner = m_searchOwnerIndex;
				MatchType match_type = m_requestedMatchType;
				bool ranked = m_isRanked;

				Matchmaking.Stop();
				Matchmaking.Start(owner, match_type, ranked);
				// start should have set our status to started
				ASSERT( m_status == MatchmakingStatus::Started );
			}
			break;
		}

		//---------------------------------------------------------------------
		// Show an error if we ever get into an unhandled matchmaking state
		default:
			ERROR( "Unhandled matchmaking state (%d).  Restarting matchmaking", m_status );
			Restart();
			break;
	}
}
