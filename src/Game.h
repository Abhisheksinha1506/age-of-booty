#pragma once
#include "World\MapManager.h" // MapId
#include "GameSettings.h"
#include "Player\UserManager.h"
#include "Util\Timing.h"

class Player;
class HudEvent;

// Singleton
extern class GameClass Game;

//-----------------------------------------------------------------------------

class PlayerController;

//-----------------------------------------------------------------------------

struct GameNetwork
{
	enum Enum
	{
		Local,			// SplitScreen
		SystemLink,
		Network,		// aka XboxLive
	};
};

struct PlayerClassification
{
	enum Enum
	{
		Local,				// Friend, SplitScreen
		SystemLink,			// Friend, SystemLink
		NetworkFriend,		// Friend, XboxLive
		NetworkStranger,	//         XboxLive
	};

	static bool IsFriend( Enum player )
	{
		return (player != NetworkStranger);
	}
};

struct TeamRank
{
	TeamId m_teamId;
	unsigned m_rank; //1 - first place, 2 - second place, etc
	int m_score; 

	TeamRank()
	{
		m_teamId = TeamId::Invalid;
		m_rank = 0;
		m_score = 0;
	}

	bool operator==(const TeamRank &rank )
	{
		return ( m_teamId == rank.m_teamId ) &&
				( m_rank == rank.m_rank ) &&
				( m_score == rank.m_score );
	}
	bool operator !=(const TeamRank &rank )
	{
		return !((*this) == rank);
	}
};

typedef std::vector<TeamRank> TeamRankList;

//-----------------------------------------------------------------------------

// Class to encapsulate data associated with a game to be or being played
class GameClass : public EventSourceType<HudEvent&>
{
public: // Public member variables --------------------------------------------

	enum Status
	{
		None,
		Lobby,
		Starting,	// transitioning from Lobby to Playing
		Playing,
		PostGame,
	};

	enum MenuLocation //if in the Main Menu, which scene are you viewing?
	{
		MainMenu,
		ChooseAdventure,
		ViewingLeaderboard,
		SettingOptions,
	};
	
	enum PauseReason
	{
		User,
		XboxGuide,
		WindowMinimize
	};

	GameSettings Settings;

	// Todo: any other settings?
	// float DeathPenalty = (0..1) health after sinking = time delay?

	class IScript* Tutorial;

	// return (true) if a tutorial mission is active
	bool IsTutorial() const
	{
		return (Tutorial != NULL);
	}

	bool IsAdventure() const
	{
		return m_bIsAdventure;
	}

	void SetIsAdventure( bool bSetting)
	{
		m_bIsAdventure = bSetting;
	}

public: // Public member functions --------------------------------------------

	GameClass();
	~GameClass();

	bool IsPaused()
	{
		return (m_pausedUser>0) || m_pausedXboxGuide || m_pausedWindowMinimized;
	}

	bool IsOver()
	{
		return m_status == PostGame;
	}

	void ResetWinner();
	void CheckScore();

	void UpdateProfile();
	void UseProfileSettings( BYTE userIndex );
	void UseProfileSettings( const ProfileSettings &settings );

#if 0
	void Send(class HudEvent& hev)
	{
		EventSourceType<HudEvent>::Send( &hev );
	}
#endif

	// Returns true if this xbox should view the passed in player as a full
	// fledged member of the lobby.  Returns false if this player should be
	// represented by a placeholder (ie. 'player found')
	bool CanSeePlayerDetails( PlayerId playerId );

	Status GetStatus()
	{
		return m_status;
	}
	void SetStatus(Status s) // Todo: who can call this?
	{
		m_status = s;
	}

	void SetLobbyOwner(PlayerId player);

	PlayerId GetLobbyOwner()
	{
		return m_lobbyOwner;
	}

	TeamId GetWinner()
	{
		// Todo: it's possible for the game to be over, with multiple winners? (tie-game)
		return WinningTeam;
	}

	//This is used to rank all the teams ie. first place, second place, third place.
	void GetTeamRanks( TeamRankList &teamRanks );
	// Fills out a list of only the winning teams (can be empty)
	void GetWinningTeams( TeamRankList &teamRanks );

	//sets where you are in the Title Mode
	void SetMenuLocation( MenuLocation newLocation, DWORD userIndex )
	{
		ASSERT( (newLocation == MainMenu) && (userIndex == XUSER_INDEX_ANY) ||
			    (newLocation != MainMenu) && (userIndex < XUSER_MAX_COUNT) );
		m_location = newLocation;
		m_locationUser = userIndex;
	}

	MenuLocation GetMenuLocation()
	{
		return m_location;
	}

	DWORD GetMenuLocationUser()
	{
		return m_locationUser;
	}

	void HandlePacket(const class SetMapPacket& packet);
	void HandlePacket(const class GameOverPacket& packet);

	struct ProfileSettings* GetActiveSettings();
	
	void InitializeTeamCargo(void);
	
	bool BootPlayerFromGame(PlayerId pid);

	bool EditorMode; // Todo: protect with Set/Get functions?

	bool Pause(PauseReason reason)
	{
		if (IsAdventure())
		{
			switch (reason)
			{
				case PauseReason::User: m_pausedUser += 1; break;
				case PauseReason::XboxGuide: m_pausedXboxGuide= true; break;
				case PauseReason::WindowMinimize: m_pausedWindowMinimized = true; break;
				default: ASSERT(!"unknown pause game reason");
			}
		}
		
		return false;
	}
	void Resume(PauseReason reason)
	{
		switch (reason)
		{
			case PauseReason::User:
				if (m_pausedUser > 0)
				{
					m_pausedUser -= 1;
				}
				else
				{
					ERROR("mismatched pause/resume calls");
				}
				break;
			case PauseReason::XboxGuide: m_pausedXboxGuide= false; break;
			case PauseReason::WindowMinimize: m_pausedWindowMinimized = false; break;
			default: ASSERT(!"unknown pause game reason");
		}
	}

private:

	// true if game is paused (only works in Adventure mode)
	int m_pausedUser; // keep track of how many pause/resume calls (pseudo stack)
	bool m_pausedXboxGuide; 
	bool m_pausedWindowMinimized;

	Status m_status;

	PlayerId m_lobbyOwner;

	// Results set when game ends
	TeamId WinningTeam; // Todo: possibly a list of winning teams?

	MenuLocation m_location;
	DWORD m_locationUser;

	bool m_bIsAdventure;

};

//-----------------------------------------------------------------------------

// Information for one player slot in the game.
class LobbySlot
{
	// constants
	public:
		enum SlotState
		{
			Open,
			//Friends,
			//AI,
			Closed,
			MaxState,
		};
	
	// data
	protected:
		long mIndex; // zero based index
		SlotState mState;
		PlayerId mPlayerId;	// this can be an AI player
		LPCWSTR mText;
		//LPCWSTR pwszImage;
		//BOOL fChecked;
		//BOOL fEnabled;
		WCHAR mFormatText[64]; // Todo?
	
	// methods
	public:
		LobbySlot();
		
		void Initialize(long index);
		void SetPlayer(PlayerId pid);
		void SetState(SlotState state);
		const WCHAR *GetText(void);
		void Toggle(void);
		const WCHAR *FormatText(void);
		Player *NewPlayer(PlayerController *controller);
		Player *NewPlayerAI(int profileId);
		void RemovePlayer(void);
		
		inline int GetIndex(void ) const { return mIndex; }
		inline PlayerId GetPlayer(void) const { return mPlayerId; }
		inline SlotState GetState(void) const { return mState; }
		inline bool IsEmpty(void) const { return (mPlayerId == PlayerId::Invalid); }
		inline bool IsCompatible(PlayerClassification::Enum playerType) { return (mState == Open); }
};

/* ---------- GameLobby */

struct GameStartStatusEnum
{
	enum Enum
	{
		StartStatusOK, // the game can start
		// these map directly to matchmaking status codes
		StartStatusMatchmakingNotStarted,		// No matchmaking is currently in progress
		StartStatusMatchmakingStarted,		// Start() has been called, but nothing else has happened
		StartStatusMatchmakingSearch,			// Next action we want to perform is a search query
		StartStatusMatchmakingSearching,		// A search query was initiated and we're waiting for results
		StartStatusMatchmakingJoin,			// We've been told to join the best game we've found
		StartStatusMatchmakingJoining,		// Search results have been returned and we're trying to connect to servers
		StartStatusMatchmakingCreatingClientSession,	// Waiting for client session to be created
		StartStatusMatchmakingJoinSucceeded,	// Join attempt succeeded and we're now a client to another player's game
		StartStatusMatchmakingStartArbitration,	// The host we joined has signaled us to connect with the arbitration server
		StartStatusMatchmakingWaitForArbitration,	// Waiting for arbitration overlap to complete (or time out)
		StartStatusMatchmakingWaitForGameStart,	// Client has reported its register arbitration result.
		StartStatusMatchmakingClientInGame,	// Game has started and we're currently playing the game
		StartStatusMatchmakingJoinFailed,		// Join attempt failed.  Figure out what to do next
		StartStatusMatchmakingHost,			// We've been told to host a match
		StartStatusMatchmakingHostGathering,	// We are hosting a session, waiting for people to join
		StartStatusMatchmakingHostFull,		// We have enough players, but don't want to start arbitration yet for UI reasons
		StartStatusMatchmakingHostWaitForArbitrationResponse,	// We told clients to start arbitration.  Wait for their responses.
		StartStatusMatchmakingHostWaitForArbitration,	// Server has tried to connect to the arbitration server, waiting for completion
		StartStatusMatchmakingHostCountdown,	// Session is full and we're counting down for game to start
		StartStatusMatchmakingHostingGame,	// A game is being played

		StartStatusMatchmakingFromPrivate,	// We were told to start matchmaking but already had a private match
		StartStatusMatchmakingMigrateParty,	// Tell clients about new matchmaking session they should join
		StartStatusMatchmakingSwitchSession,	// Tell the old session to close
		StartStatusMatchmakingSwitchSessionPart2,	// Wait for old session to close and start the new one
		StartStatusMatchmakingWaitForParty,	// We've started hosting a match made game, but not advertising and waiting for friends

		StartStatusMatchmakingFailed,			// Something failed.
		//
		StartStatusErrorUnkown, // generic error starting the game
		StartStatusErrorInvalidMap, // bad map
		StartStatusErrorInvalidTeams, // bad team configuration
		StartStatusWaitingForLeader, // the local box is not the session leader, you're waiting on him
		StartStatusErrorNoPlayers, // shown briefly when player enters lobby
	};
};
typedef GameStartStatusEnum::Enum GameStartStatus;

// the global list of players in the game sorted for display in the lobby
// this list gets built from the PlayerManager's player list
class GameLobby
{
	// constants
	public:
		enum
		{
			kMaximumGamePlayerCount= 8,
		};
		
	// data
	private:
		LobbySlot mPlayers[kMaximumGamePlayerCount];
		long mCurrentPlayerCount;
		long mCurrentSlotIndex;
		bool mDirtyList;
		bool mInitialized;
		MapId m_mapToSet;
	
	// methods
	public:
		GameLobby(void);
		~GameLobby(void);
		
		void Initialize(void);
		void Dispose(void);
		
		inline bool Initialized(void) { return mInitialized; }
		
		// UI hooks
		inline long GetCurrentPlayerCount(void) { return mCurrentPlayerCount; }
		inline void MakeDirty(void) { mDirtyList= true; }
		
		int GetNumEmptySlots(PlayerClassification::Enum playerType);
		LobbySlot *FindSlot(PlayerClassification::Enum playerType);
		LobbySlot *FindSlot(PlayerId pid);
		LobbySlot *FindSlot(long index);
		
		BYTE GetLobbyOwnerIndex(void);
		bool LocalPlayerIsHost(BYTE controllerIndex);
		bool PlayerIsHost(PlayerId pid);
		
		bool GameCanStart(GameStartStatus &status);
		bool StartGame(GameStartStatus &status);
		
		static GameLobby &Get(void);
		
		long GetNextLobbySlotIndex(long slotIndex, bool wrap);
		long GetPreviousLobbySlotIndex(long slotIndex, bool wrap);
		inline long GetSelectedIndex(void) { return mCurrentSlotIndex; }
		PlayerId GetSelectedPlayer(void);
		void SetSelectedIndex(long selectedIndex);

		void SetMapToSet(MapId mapId);
		
		bool AddLocalPlayer(HXUIOBJ hUIObject, BYTE controllerIndex);
		void RemoveLocalPlayer(BYTE controllerIndex);

		// allow anyone to call this to finish loading
		void UpdateMapLoading(void);

	protected:
	
		friend class GameClass;

		int Sort(Player *play1, Player *play2);
		void __fastcall OnPlayerEvent(BaseSignal *eventData);
		void __fastcall OnUpdate(void);
		void UpdatePlayerSignIn(void);
		void UpdatePlayerJoining(void);
		void UpdatePlayerList(void);
		void UpdatePlayerPermissionChecks(void);
};
