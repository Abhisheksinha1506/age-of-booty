#pragma once

#define INVALID_CONTEXT (DWORD(-1))

const DWORD CONTEXT_MATCH_TYPE_2V2			= 0x01;
const DWORD CONTEXT_MATCH_TYPE_3V3			= 0x02;
const DWORD	CONTEXT_MATCH_TYPE_4V4			= 0x04;
const DWORD CONTEXT_MATCH_TYPE_2V2V2V2		= 0x08;
const DWORD CONTEXT_MATCH_TYPE_QUICKMATCH	= 0x10;

//-----------------------------------------------------------------------------

struct MatchTypeEnum
{
	enum Enum
	{
		None,
		Any,
		_2v2,
		_3v3,
		_4v4,
		_2v2v2v2,
	};
};
typedef MatchTypeEnum::Enum MatchType;

//-----------------------------------------------------------------------------

struct MatchmakingStatusEnum
{
	enum Enum
	{
		NotStarted,		// No matchmaking is currently in progress
		Started,		// Start() has been called, but nothing else has happened
		Search,			// Next action we want to perform is a search query
		Searching,		// A search query was initiated and we're waiting for results
		Join,			// We've been told to join the best game we've found
		Joining,		// Search results have been returned and we're trying to connect to servers
		CreatingClientSession,	// Waiting for client session to be created
		JoinSucceeded,	// Join attempt succeeded and we're now a client to another player's game
		StartArbitration,	// The host we joined has signaled us to connect with the arbitration server
		WaitForArbitration,	// Waiting for arbitration overlap to complete (or time out)
		WaitForGameStart,	// Client has reported its register arbitration result.
		ClientInGame,	// Game has started and we're currently playing the game
		JoinFailed,		// Join attempt failed.  Figure out what to do next
		Host,			// We've been told to host a match
		HostGathering,	// We are hosting a session, waiting for people to join
		HostFull,		// We have enough players, but don't want to start arbitration yet for UI reasons
		HostWaitForArbitrationResponse,	// We told clients to start arbitration.  Wait for their responses.
		HostWaitForArbitration,	// Server has tried to connect to the arbitration server, waiting for completion
		HostCountdown,	// Session is full and we're counting down for game to start
		HostingGame,	// A game is being played

		FromPrivate,	// We were told to start matchmaking but already had a private match
		MigrateParty,	// Tell clients about new matchmaking session they should join
		SwitchSession,	// Tell the old session to close
		SwitchSessionPart2,	// Wait for old session to close and start the new one
		WaitForParty,	// We've started hosting a match made game, but not advertising and waiting for friends

		Restarting,		// Restart was called but we need to wait for old session to be destroyed

		Failed,			// Something failed.
	};
};
typedef MatchmakingStatusEnum::Enum MatchmakingStatus;

//-----------------------------------------------------------------------------

struct QuickmatchOptions
{
	// c'tor sets default quickmatch options
	QuickmatchOptions();

	float GameCountdownTimer;

	// How long to go without joining a game before offering to expand search
	float DesperationTimer;

	// How long to wait for a join request after creating a connection
	float TryJoinTimeout;

	// Min/max amount of time to spend as host before searching again
	// actual time spent will be a random value between these
	float MinHostingTime;
	float MaxHostingTime;

	// How long a host should sit around waiting for his buddies
	// after switching from Private match to Official match
	float PartyWaitTime;

	// How many join failures to tolerate before trying to host
	int JoinFailuresBeforeHosting;
	int JoinTimeoutsBeforeHosting;
	int JoinRejectionsBeforeHosting;

	// How long to wait for clients to respond to the server's signal to start arbitration
	float ArbitrationConfirmationTimeout;

	// How long to stay at the "Selecting Map" screen before progressing
	float SelectingMapDelayWithNewPlayers;
	float SelectingMapDelayForEstablishedGroup;

	float MinTimeToDissolveRandomHost;
	float MaxTimeToDissolveRandomHost;
};

//-----------------------------------------------------------------------------

struct PlaylistEntry
{
	PlaylistEntry();

	MapId m_mapId;
	float m_weight;
};

typedef std::vector<PlaylistEntry> PlaylistEntryList;
typedef std::map<int,float> GroupHostWeight;

struct Playlist
{
	PlaylistEntryList m_entries;
	GroupHostWeight m_groupHostWeight;
};

//-----------------------------------------------------------------------------

class MatchmakingSearch;
struct QuickmatchOptions;

class MatchmakingClass
{
public:
	MatchmakingClass();
	~MatchmakingClass();

	// returns CONTEXT_NAT_TYPE_OPEN, _MODERATE or _STRICT
	DWORD GetNatContext();
	// returns CONTEXT_MATCH_TYPE_2V2, _3V3, _4V4 or _2V2V2V2
	DWORD GetMatchTypeContext( MatchType matchType ) const;

	PlaylistEntry GetNextPlaylistEntry( MapId mapToIgnore = MapId::Invalid );
	void Start( BYTE userIndex, MatchType matchType, bool rankedMatch );
	void Stop();
	void Restart();		// Restarts matchmaking with same parameters it was first started with
	void SetSessionToJoin( XNKID sessionId, XNADDR xna );

	MatchmakingStatus GetStatus();

	// Returns true if we're currently involved with matchmaking i.e. ( GetStatus() != NotStarted )
	bool IsStarted();
	// Returns true if this is a ranked match that needs to be arbitrated
	bool IsRanked();
	// Returns true if we're in a state that it's okay for players to join and quit as they like
	bool IsAllowedToHidePlayers();
	// Returns true if we're in a state that is okay to change teams
	bool IsAllowedToChangeTeams();
	// Returns how many players are needed for the requested match type
	int GetNumPlayersForMatchType( MatchType matchType );
	// Returns how many players to find before starting a game
	int GetNumPlayersToHost();
	// Returns how many teams to host is trying to fill
	int GetNumTeamsToHost();
	// Returns true if no more players can join this team (used to test if team switching is valid)
	bool IsTeamFull( TeamId teamId );
	// Returns true if lobby can show which map has been selected.  This
	// function is valid to call on both the client and server
	bool IsMapSelected();
	// returns # of seconds remaining for countdown timer time
	long GetCountdownTimerSeconds(void) const;
	// Returns the type of game requested which can be different from hosted match type
	MatchType GetRequestedMatchType() const;
	// Returns the type of game currently being hosted or MatchType::None
	MatchType GetHostedMatchType() const;
	// Returns context of the requested match type
	DWORD GetCurrentMatchTypeContext() const;

	// Returns true if we're in a game that has the maximum number of players
	bool IsGameFull() const;

	// Called on server after each client has tried to register with arbitration server
	void PlayerArbitrationResult( Player *player, bool success );
	// Signal to the host that a connected client is successfully communicating
	void RemotePlayerReady( Player *player );

	void Handle( const class StartArbitrationPacket &packet );

private:
	// Initialize all values.  Called in c'tor and Stop()
	void Reset();
	// When players get added, reassign their team
	void __fastcall OnPlayerEvent(BaseSignal* data);
	// Makes a player a fully lobby member and assigns them a team
	void PromotePlayerListToFullLobbyMembership(PlayerList &playerList);
	// Makes all players full lobby members
	void PromoteAllPlayersToFullLobbyMembers();
	// General update function
	void __fastcall OnTimerCallback();

private:
	MatchmakingStatus m_status;

	DWORD m_matchTypeContext; //passed to us by SessionModifyPacket if client, otherwise should be CONTEXT_INVALID
	MatchType m_requestedMatchType;
	MatchType m_matchTypeHosted;
	BYTE m_searchOwnerIndex;
	MatchmakingSearch* m_search;
	bool m_searchResetRequested;
	QuickmatchOptions m_options;

	float m_timeTryJoinStarted;
	float m_timeStartedHosting;
	float m_timeLastPlayerJoined;	// for host breakup timer
	float m_timeCountdownStarted;	// for countdown timer
	float m_timeSearchStarted;	// for stat tracking
	int m_joinTimeouts;	// number of join attempts that have timed out
	int m_joinRejections;	// number of join attempts that have been actively rejected

	MapId m_lastMapSelected;

	XNKID m_lastSessionJoined;	// remember the last session we tried to join so we don't try to join it again

	// Arbitration variables
	bool m_isRanked;
	PXSESSION_REGISTRATION_RESULTS m_registrationResults;
	XOVERLAPPED m_arbitrationOverlap;
	std::map<PlayerId,bool> m_playerArbitrationReady;
	bool m_readyToStartArbitration;		// Client variable to remember if server has told us to register with arbitration
	std::map<Player*,bool> m_readyRemotePlayers;
	ULONGLONG m_arbitrationNonce;

	// Migration variables
	class Session *m_newSession;
	int m_numberOfPlayersToWaitFor;
	float m_timeStartedWaiting;

	float m_timeToSpendAsHost;	// How long to host if no one joins
	float m_timeHostFilledUp;	// What time was it when the host filled up
	float m_timeToSpendInFilledState;	// How long to stay in Host Full state
	bool m_canBreakGroupApart;	// True if it's okay to break everyone apart

	bool m_playerJoined; // dirty flag
};

extern MatchmakingClass Matchmaking;


//-----------------------------------------------------------------------------
// Inline implementation
//-----------------------------------------------------------------------------

inline MatchmakingStatus MatchmakingClass::GetStatus()
{
	return m_status;
}

inline bool MatchmakingClass::IsStarted()
{
	return GetStatus() != MatchmakingStatus::NotStarted;
}

inline bool MatchmakingClass::IsRanked()
{
	return m_isRanked;
}

//-----------------------------------------------------------------------------
