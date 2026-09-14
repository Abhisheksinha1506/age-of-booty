#pragma once

//#include "Pirates.spa.h"
#include "NetSocket.h"
#include "NetGameList.h"
#include <Gamespy/peer/peer.h>
#include <Gamespy/natneg/natneg.h>

#define HEARTBEAT_INTERVAL 2.5f

struct SessionAccessEnum
{
	enum Enum
	{
		OPEN,
		FRIENDS_ONLY,
		INVITE_ONLY,
		CLOSED,
	};
};
typedef SessionAccessEnum::Enum SessionAccess;

//-----------------------------------------------------------------------------

namespace MSMSG
{
	enum ID
	{
		ID_Invalid,
		ID_BASE = 0xB0, // less popular number to distinguish our game packets
		ID_Search,
		ID_SearchReply,
	};
};

//-----------------------------------------------------------------------------

typedef std::map<DWORD,DWORD> ContextIdValueMap;
typedef std::map<DWORD,DWORD> PropertyIdValueMap;

struct JoinLeaveStruct
{
	JoinLeaveStruct();
	JoinLeaveStruct(const JoinLeaveStruct &other);
	JoinLeaveStruct( class Player *player );
	bool operator < (const JoinLeaveStruct &other) const
	{
		if( remote_xuid == other.remote_xuid )
		{
			if( local_controller == other.local_controller )
			{
				if( is_local == other.is_local )
				{
					return false;
				}
				else
				{
					return is_local < other.is_local;
				}
			}
			else
			{
				return local_controller < other.local_controller;
			}
		}
		else
		{
			return remote_xuid < other.remote_xuid;
		}
	}

	XUID remote_xuid;
	DWORD local_controller;
	bool is_local;
};
typedef std::map<JoinLeaveStruct,JoinLeaveStruct> JoinLeaveMap;

//-----------------------------------------------------------------------------

class OverlappedIoItem : public XOVERLAPPED
{
public:
	OverlappedIoItem()
	{
		m_hEvent = NULL;
	}
	~OverlappedIoItem()
	{
		if (m_hEvent != NULL)
		{
			CloseHandle(m_hEvent);
			m_hEvent = NULL;
		}
	}
	void InitEvent()
	{
		// XOVERLAPPED requires hEvent to call XGetOverlappedResult with bWait == TRUE
		if (m_hEvent == NULL)
		{
			m_hEvent = CreateEvent(NULL,FALSE,FALSE,NULL);
			ASSERT( m_hEvent != NULL);
		}
	}
	void Reset()
	{
		ZeroMemory( this, sizeof(XOVERLAPPED) );
		if (m_hEvent == NULL)
		{
			m_hEvent = CreateEvent(NULL,FALSE,FALSE,NULL);
			ASSERT( m_hEvent != NULL);
		}
		// hEvent is required to call XGetOverlappedResult with bWait == TRUE
		this->hEvent = m_hEvent;
	}
private:
	HANDLE m_hEvent; // used with overlap structure
};

//-----------------------------------------------------------------------------

class NetSession
{
private:

	struct ModeEnum
	{
		enum Enum
		{
			NONE,
			LOCAL,			// Split-screen
			LAN,			// LAN party
			INTERNET,		// Internet
		};
	};
	typedef ModeEnum::Enum Mode;

	struct RoleEnum
	{
		enum Enum
		{
			NONE,
			CLIENT,
			SERVER,		// aka Host
		};
	};
	typedef RoleEnum::Enum Role;

	struct StateEnum
	{
		enum Enum
		{
			NONE,
			CONNECTING,		// Client called connect, waiting for socket to be writable
			CREATING_SESSION,	// XSessionCreate has been called, waiting for overlap to complete
			FAILED,		// session creation failed, don't try again (happens with non-xbox live accounts)
			SEARCH,		// client task in game list
			LISTEN,		// server task in lobby
			JOINING,		// TryJoin() is in progress (client)
			JOINED,
			STARTED,
			ENDING,
			UNSUPPORTED,	// for debugging
		};
	};
	typedef StateEnum::Enum State;

	Mode	m_mode;
	Role	m_role;
	State	m_state;
	SessionAccess m_access;
	SessionAccess m_pendingAccess; // new access requested

	struct QosActiveQuery
	{
		QosActiveQuery( BYTE index, XNADDR from, XNADDR to )
		{
			m_index = index;
			m_startTime = Global.GetTime();
			m_fromAddr = from;
			m_toAddr = to;
			m_results = NULL;
		}
		~QosActiveQuery()
		{
			if( m_results != NULL )
			{
				//XNetQosRelease( m_results );
			}
		}
		BYTE m_index;
		float m_startTime;
		XNADDR m_fromAddr;
		XNADDR m_toAddr;
		XNQOS *m_results;
	};
	QosActiveQuery *m_qosActiveQuery;
	XSESSION_INFO *m_successor;

	bool m_initialized;

	NetSocket m_hostSocket;			// non-blocking TCP socket for login
	NetSocket m_broadcastSocket;	// UDP socket for broadcasting
	NetSocket m_voiceSocket;		// VDP socket for p2p voice

	NetSocket m_connectingSocket;	// temp socket used when connecting to a server

	// Todo: only usable for SystemLink?
	bool m_sessionReady; // is the id/key valid and registered?
	XNKID m_sessionKid;
	XNKEY m_sessionKey;

	// Xbox Live session
	class SessionWrapper *m_session;
	XSESSION_INFO m_tryJoinSessionInfo;
	bool m_startSessionRequested;
	bool m_destroySessionRequested;

	SessionModifyPacket *m_pendingSessionModify;

	// Results from Search for games
	NetGameList m_gameList;

	// True if AI characters have been added or removed and the session
	// needs to be updated with the correct number of slots available
	bool m_updateAvailableSlots;

	ContextIdValueMap m_contexts;
	bool m_contextsDirty;
	PropertyIdValueMap m_properties;
	bool m_propertiesDirty;

	// List of players who have been added to the session
	JoinLeaveMap m_joinedPlayers;
	JoinLeaveMap m_pendingJoinSession;
	JoinLeaveMap m_pendingLeaveSession;

	int m_numWriteStats;	// keep track if stats are written during session
	float m_lastWriteStats; // app time in seconds when stats were written

	int m_bufferSize;
	char m_buffer[4096];

// GAMESPY STUFF
	PEER					mPeer;
	GT2Socket				mHostSocket;

	bool					mNegotiating;
	float					mGSNNAckTimer;

	float					mNNThinkTimer;
	GT2Socket				mNNSocket;				// socket used during negotiation
	std::list<GT2Socket>	mNNConnectionSockets;	// sockets that have connected post-NN

	std::list<int>			mNNPendingCookies;

	int						mGSPlayersJoined;
	bool					mGSNickError;
	bool					mGSPeerConnected;
	int						mGSNNCookie;
	bool					mGSNNCompleted;
	SOCKET					mGSNNGameSocket;
	sockaddr_in				mGSNNRemoteAddr;
	std::wstring			mGSGameName;
	float					mGSConnectionWaitTime;
	float					mGSWaitTimeout;
	GT2Socket				mGSConnectAttemptSocket;

	bool					m_gcdReady;


public:

	NetSession();
	~NetSession();

	void SocketClosed( GT2Socket socket );

	bool IsServer() const
	{
		return (m_role == Role::SERVER) || (m_role == Role::NONE && m_state == State::NONE && m_mode == Mode::NONE);
	}

	// True if we're a server in a state that other players can join
	bool IsListening() const
	{
		return (m_role == Role::SERVER) && (m_state == State::LISTEN);
	}

	bool IsNegotiating( void ) const
	{
		return mNegotiating;
	}

	// return (true) if it's okay to write leaderboard stats
	// note: the XDK limits ending sessions and writing stats too frequently
	bool CanWriteStats();

	XUID GetSessionCreator();

// Inspect game search list

	unsigned NumGames()
	{
		return m_gameList.Size();
	}
	const NetGameList::Item* GetGame(unsigned index)
	{
		return m_gameList.Get(index);
	}

// SYSTEM LINK FUNCTIONS

public:

	const XNKID& GetSessionId()
	{
		ASSERT(IsLive() || m_sessionReady);
		return m_sessionKid;
	}
	const XNKEY& GetSessionKey()
	{
		ASSERT(IsLive() || m_sessionReady);
		return m_sessionKey;
	}

	XSESSION_LOCAL_DETAILS* GetDetails();
	class SessionSearcher* GetSessionSearcher();

	void Update();

	// Special version designed to advanceJoining to Joined
	// does not update connections and receive new packets
	void UpdateMode();

	bool CanTryJoin();	// returns true if session is in a state conducive to making a join attempt
	void TryJoin( const NetGameList::Item* game );
	void TryJoin( PXSESSION_INFO sessionInfo );

	void StartServerNN( int cookie );
	void StartClientNN( SBServer server );
	GT2Connection GSConnect( GT2Socket socket, const char * addr, int port, const gsi_char * msg );

	void GSListenOnHostSocket( void );

	void TryGSJoin( SBServer server );

	NetConnection* GetServer()
	{
		return Network.GetServer();
	}

	bool IsValid();
	bool IsWaitingOnOverlap();
	bool IsJoined();
	bool IsJoining();
	bool IsConnecting();
	bool IsCreatingSession();

	bool HostLocalGame();

	bool HostLiveGame();
	bool FindLiveGame();
	bool FindLiveGame(bool matchmaking, bool ranked);

	bool HostSystemLink();
	bool FindSystemLink();

	void PlayerJoin( Player *player );
	void PlayerLeave( Player *player );
	void PlayerJoin( JoinLeaveStruct joinStruct );
	void PlayerLeave( JoinLeaveStruct leaveStruct );

	bool IsLocal() { return m_mode == Mode::LOCAL; }
	bool IsSysLink() { return m_mode == Mode::LAN; }
	bool IsLive() { return m_mode == Mode::INTERNET; }

	void HandlePacket( const class HeartbeatAckPacket &packet, NetConnection* source );
	void HandlePacket( const class SessionModifyPacket &packet );
	void HandlePacket( const class MigrateSessionPacket &packet );
	void HandlePacket( const class DesignateSuccessorPacket &packet );
	void HandlePacket( const class QosRequestPacket &packet );
	void HandlePacket( const class QosResultsPacket &packet );

	void ReceiveVDP();

	void CreateHostFromSession( class Session *newSession );
// XBOX LIVE FUNCTIONS

public:
	
	// session accessibility
	bool SetAccess(SessionAccess sessionAccess);
	SessionAccess GetAccess(void);
	
	// Should be called when the game is ready to start.  The actual start of
	// the session may happen a bit later because of overlapped calls.
	void RequestStartSession();
	void RequestDestroySession();

	DWORD WriteStats( const XUID &xuid, DWORD numViews, const XSESSION_VIEW_PROPERTIES *pViews, XOVERLAPPED *pXOverlapped );

	// Ends a session, but does not delete it.  Call NetSession::Destroy to do that.
	// After a session is ended, but before it's destroyed, stats can be uploaded
	// to arbitration.
	HRESULT EndSession();

	void ArbitrationRegister( ULONGLONG arbitrationNonce, PXSESSION_REGISTRATION_RESULTS *results, PXOVERLAPPED overlap );
	// Returns the nonce that should be registered by host and all clients with
	// the arbitration server.  If we're not in a ranked game, this returns 0
	ULONGLONG GetArbitrationNonce();

	void StopListen()
	{
		if (m_state == State::LISTEN)
		{
			m_state = State::NONE;
		}
	}
	void StopSearch()
	{
		if (m_state == State::SEARCH)
		{
			m_state = State::NONE;
		}
	}

	PEER GetGSPeerByUser( BYTE user_index );

	const ConnectionList& GetConnections()
	{
		return m_connectList;
	}

private:
	ConnectionList m_connectList;

	NetConnection* AddConnection(SOCKET tcpSock, SOCKET vdpSock, const XNADDR& xna);
	NetConnection* AddConnection( GT2Socket gsSock, GT2Connection gsConn, const gsi_char * nick );
	void RemoveConnection(SOCKET sock);
	void RemoveConnection( const gsi_char * nick );

	NetConnection * FindConnectionByNickname( const gsi_char * nick );
	// cancel all modes and shutdown sockets
	void Destroy();
	void Heartbeat();

	void UpdateContextsAndProperties();
	void UpdateSessionModify();
	void UpdatePendingJoinLeave();
	void ClearContextsAndProperties();
	void SetContext( DWORD dwContextId, DWORD dwContextValue );
	// NOTE: this set property function only supports 32-bit properties
	void SetProperty( DWORD dwPropertyId, DWORD dwPropertyValue );

	void UpdateConnecting();
	void UpdateJoined();

	void UpdateLocal();
	void UpdateSystemLink();
	void UpdateSystemLinkServer();
	void UpdateSystemLinkClient();
	void UpdateXboxLiveServer();
	void UpdateXboxLiveClient();

	void ClientJoining();

	bool CreateSinglePlayerSession();	// Try to create a single player session
	bool CreateSystemLinkHostSession();
	bool CreateSystemLinkClientSession();
	bool CreateXboxLiveHostSession();	// Try to create an xbox live game

	void __fastcall CreateClientSessionCallback( HRESULT hr );
	void __fastcall CreateSinglePlayerSessionCallback( HRESULT hr );
	void __fastcall CreateSystemLinkHostSessionCallback( HRESULT hr);
	void __fastcall CreateXboxLiveHostSessionCallback( HRESULT hr );
	void __fastcall CreateGamespyHostSessionCallback( HRESULT hr );
	void __fastcall ModifySessionCallback( HRESULT hr );

	typedef enum
	{
		GS_LAN,
		GS_INTERNET,
		GS_NUM_TYPES
	} GSNetworkType;

	bool CreateGamespyHostSession( GSNetworkType networkType );

	bool StartSession();
	bool JoinFailed();

	void SendSearchMsg();

	void NewVoiceSocket();
	void NewBroadcastSocket();
	void NewHostSocket();

	// Called whenever players join or leave.  Used to update session info
	// when AI players join or leave the game
	void __fastcall OnPlayerEvent( BaseSignal *data );

	// return (true) if time since last (true) is greater than delay
	bool TimePassed(DWORD milliseconds);

	// Session created by an outside source... just need to register it.
	bool UseSession(const XNKID& kid, const XNKEY& key);

	void CreateSessionKey();
	void DestroySessionKey();

	// Wrapper for XSessionDelete that cleans up additional values
	void SessionDelete();

	MSMSG::ID ReceiveUdp();

	void CancelMode();

	void SetMode(Mode newMode, Role newRole);

// Gamespy callbacks

// Peer callbacks
	static void GSDisconnectedCallback(	PEER peer, const gsi_char * reason, void * param );
	static void GSRoomMessageCallback( PEER peer, RoomType roomType, const gsi_char * nick, const gsi_char * message, MessageType messageType, void * param );
	static void GSRoomUTMCallback( PEER peer,	RoomType roomType, const gsi_char * nick, const gsi_char * command,	const gsi_char * parameters, PEERBool authenticated, void * param );
	static void GSRoomNameChangedCallback( PEER peer,	RoomType roomType, void * param );
	static void GSRoomModeChangedCallback( PEER peer,	RoomType roomType, CHATChannelMode * mode, void * param );
	static void GSPlayerMessageCallback( PEER peer, const gsi_char * nick, const gsi_char * message, MessageType messageType,	void * param );
	static void GSPlayerUTMCallback( PEER peer, const gsi_char * nick, const gsi_char * command, const gsi_char * parameters, PEERBool authenticated,	void * param );
	static void GSReadyChangedCallback( PEER peer, const gsi_char * nick, PEERBool ready,	void * param );
	static void GSGameStartedCallback( PEER peer,	SBServer server, const gsi_char * message, void * param );
	static void GSPlayerJoinedCallback( PEER peer, RoomType roomType, const gsi_char * nick, void * param );
	static void GSPlayerLeftCallback( PEER peer, RoomType roomType, const gsi_char * nick, const gsi_char * reason, void * param );
	static void GSKickedCallback( PEER peer, RoomType roomType, const gsi_char * nick, const gsi_char * reason, void * param );
	static void GSNewPlayerListCallback( PEER peer, RoomType roomType, void * param );
	static void GSPlayerChangedNickCallback( PEER peer, RoomType roomType, const gsi_char * oldNick, const gsi_char * newNick, void * param );
	static void GSPlayerInfoCallback( PEER peer, RoomType roomType, const gsi_char * nick, unsigned int IP, int profileID, void * param );
	static void GSPlayerFlagsChangedCallback( PEER peer, RoomType roomType, const gsi_char * nick, int oldFlags, int newFlags, void * param );
	static void GSPingCallback( PEER peer, const gsi_char * nick, int ping, void * param );
	static void GSCrossPingCallback( PEER peer, const gsi_char * nick1, const gsi_char * nick2, int crossPing, void * param );
	static void GSGlobalKeyChangedCallback( PEER peer, const gsi_char * nick,	const gsi_char * key, const gsi_char * value, void * param );
	static void GSRoomKeyChangedCallback( PEER peer, RoomType roomType, const gsi_char * nick, const gsi_char * key, const gsi_char * value, void * param );
	static void GSQRServerKeyCallback( PEER peer, int key, qr2_buffer_t buffer, void * param );
	static void GSQRPlayerKeyCallback( PEER peer, int key, int index, qr2_buffer_t buffer, void * param );
	static void GSQRTeamKeyCallback( PEER peer, int key, int index, qr2_buffer_t buffer, void * param );
	static void GSQRKeyListCallback( PEER peer, qr2_key_type type, qr2_keybuffer_t keyBuffer, void * param );
	static int GSQRCountCallback(	PEER peer, qr2_key_type type, void * param );
	static void GSQRAddErrorCallback(	PEER peer, qr2_error_t error, gsi_char * errorString, void * param );
	static void GSQRNatNegotiateCallback(	PEER peer, int cookie, void * param );
	static void GSQRPublicAddressCallback( PEER peer, unsigned int ip, unsigned short port, void * param );
	static void GSNickErrorCallback(  PEER peer, int type, const gsi_char * nick,	int numSuggestedNicks, const gsi_char ** suggestedNicks, void * param );
	static void GSConnectCallback( 	PEER peer, PEERBool success, int failureReason, void * param );
	static void GSJoinRoomCallback( PEER peer, PEERBool success, PEERJoinResult result, RoomType roomType, void * param );

//  Transport (GT2) callbacks
	static void GSConnectAttemptCallback( GT2Socket socket, GT2Connection connection, unsigned int ip, unsigned short port, int latency,	GT2Byte * message, int len );
	static void GSSocketErrorCallback( GT2Socket socket );
	static void GSConnectedCallback( GT2Connection connection, GT2Result result, GT2Byte * message,	int len );
	static void GSReceivedCallback(	GT2Connection connection, GT2Byte * message, int len, GT2Bool reliable );
	static void GSClosedCallback( GT2Connection connection, GT2CloseReason reason );
	static void GSPingCallback( GT2Connection connection, int latency );

// NAT negotiation callbacks
	static void GSNatNegotiateProgressCallback( NegotiateState state, void * userdata );
	static void GSNatNegotiateCompletedCallback( NegotiateResult result, SOCKET gameSocket, struct sockaddr_in * remoteAddr, void * userdata );
	static GT2Bool GSUnrecognizedMessageCallback( GT2Socket socket, unsigned int ip, unsigned short port, GT2Byte * message, int len );

public:
// CD key callbacks
	static void ClientAuthorizeCallback( int gameid, int localid, int authenticated, char * errmsg, void * instance );
	static void ClientRefreshAuthorizeCallback( int gameid, int localid, int hint, char * challenge, void * instance ); 
};
