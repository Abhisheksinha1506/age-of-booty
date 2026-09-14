#include "stdafx.h"
#include "NetSession.h"
#include "NetConnection.h"
#include "Packets.h"
#include "Modes\LobbyMode.h"
#include "Modes\TitleMode.h"
#include "Modes\AdventureMode.h"
#include "Modes\MapEditorMode.h"
#include "Network\SignIn.h"
#include "Live\Voice.h"
#include "Live\Matchmaking.h"
#include "Live\MatchmakingSearch.h"
#include "Network\Session.h"
#include "Network\MigrateClient.h"
#include "Util\LicenseManager.h"
#include "Util\DebugChannel.h"
#include "Network\SessionWrapper.h"
#include "World\World.h"
#include <Gamespy/gcdkey/gcdkeys.h>


#ifndef RETAIL_BUILD
	extern void DebugNetworkPing( float ping );
	extern void DebugNetworkDataReceivedVdp( int );
#else
	#define DebugNetworkPing(x)
	#define DebugNetworkDataReceivedVdp(x)
#endif
extern unsigned GetVersionId();	// defined in Pirates360.cpp

static const DWORD XSESSION_SINGLE_PLAYER_FLAGS = XSESSION_CREATE_SINGLEPLAYER_WITH_STATS;

static const DWORD XSESSION_SYSTEM_LINK_CLIENT_FLAGS = XSESSION_CREATE_SYSTEMLINK;
static const DWORD XSESSION_SYSTEM_LINK_HOST_FLAGS = XSESSION_CREATE_SYSTEMLINK | XSESSION_CREATE_HOST;

// Private Live matches don't use arbitration
static const DWORD XSESSION_LIVE_HOST_UNRANKED_FLAGS =	XSESSION_CREATE_HOST |
														XSESSION_CREATE_JOIN_IN_PROGRESS_DISABLED |
														XSESSION_CREATE_LIVE_MULTIPLAYER_STANDARD;

// Matchmade (official) games use arbitration
static const DWORD XSESSION_LIVE_HOST_RANKED_FLAGS =	XSESSION_LIVE_HOST_UNRANKED_FLAGS |
														XSESSION_CREATE_USES_ARBITRATION;

// Private Live matches don't use arbitration
static const DWORD XSESSION_LIVE_CLIENT_UNRANKED_FLAGS =	XSESSION_CREATE_LIVE_MULTIPLAYER_STANDARD |
															XSESSION_CREATE_JOIN_IN_PROGRESS_DISABLED;

// Matchmade (official) clients use arbitration
static const DWORD XSESSION_LIVE_CLIENT_RANKED_FLAGS =	XSESSION_LIVE_CLIENT_UNRANKED_FLAGS |
														XSESSION_CREATE_USES_ARBITRATION;


// TODO: Move this constant into MatchmakingConfig.txt
static const float QosInfoRetirementAge = 5.0f * 60.0f;		// Qos queries expire after 5 minutes
static const int NumQosProbes = 8;
static const int IdealUpBps = 200 * 1024;
static const int IdealDnBps = 200 * 1024;
static const int WorstPingMs = 500;
static const int QosOpenNatPoints = 50;
static const int QosModerateNatPoints = 20;
static const int QosStrictNatPoints = 0;

//-----------------------------------------------------------------------------
// simple UDP broadcast packets
//-----------------------------------------------------------------------------

namespace MSMSG
{
	// Todo: test multiple system-link games broadcasting on the same sub-net?

	struct Search // search for system-link games
	{
		ID			Id;
		unsigned	Version;	// unique Id to prevent version conflicts during development
		char		Game[4];	// Todo: is this sufficient to distinguish our game?
		ULONGLONG	Nonce;

		Search()
		{
			Id = ID_Search;
			Version = GetVersionId();
			memcpy(Game,"PIR8",4);
		}
		bool Validate()
		{
			if (Id == ID_Search)
			{
				// Compare version # that we received from remote source to our local version

#ifdef RETAIL_BUILD	// allow EXEs built on different machines to communicate...
				if (Version == GetVersionId())
#endif
				{
					return (memcmp(Game,"PIR8",4)==0);
				}
			}
			return false;
		}
	};

	struct SearchReply // game found
	{
		ID			Id;
		ULONGLONG	Nonce;		// from Client
		XNKID		SessionId;	// from XNetCreateKey()
		XNKEY		SessionKey;	// from XNetCreateKey()
		XNADDR		HostAddr;	// from XNetGetTitleXnAddr()
		WCHAR		Name[32];	// game description?

		void SetName(const WCHAR* string)
		{
			wcscpy_s<32>(Name,string);
		}

		SearchReply() { Id = ID_SearchReply; }

		bool Validate(ULONGLONG client)
		{
			if (Id == ID_SearchReply)
			{
				// If the server sends a reply with our Nonce value
				// it should be sufficient to validate the message.
				return Nonce == client;
			}
			return false;
		}
	};
};

//-----------------------------------------------------------------------------

static DWORD GetNominalSessionOwner()
{
	DWORD user = XUSER_INDEX_NONE;
	if( Global.GetActiveMode()->GetClassId() == AdventureMode::StaticClassId() )
	{
		user = AdventureMode::GetUserIndex();
	}
	else if( Game.EditorMode )
	{
		user = MapEditorMode::Instance->GetUserIndex();
	}
	else //Normal multiplayer
	{
		user = GameLobby::Get().GetLobbyOwnerIndex();
	}

	ASSERT( user <= XUSER_MAX_COUNT );
	return user;
}

//-----------------------------------------------------------------------------

JoinLeaveStruct::JoinLeaveStruct()
{
	is_local = false;
	remote_xuid = INVALID_XUID;
	local_controller = XUSER_INDEX_NONE;
}
JoinLeaveStruct::JoinLeaveStruct(const JoinLeaveStruct &other)
{
	is_local = other.is_local;
	remote_xuid = other.remote_xuid;
	local_controller = other.local_controller;
}
JoinLeaveStruct::JoinLeaveStruct( class Player *player )
{
	ASSERT_MESSAGE( !player->IsAi(), "Probably don't want to be calling this on AI players" );
	is_local = player->IsLocal();
	if( is_local )
	{
		remote_xuid = INVALID_XUID;
		local_controller = player->GetControllerIndex();
	}
	else
	{
		remote_xuid = player->GetXuid();
		local_controller = INVALID_XUID;
	}
}

//-----------------------------------------------------------------------------

NetSession::NetSession()
{
	Debug::Print( "MP creating new NetSession\n" );

	m_mode = Mode::NONE;
	m_role = Role::NONE;
	m_state = State::NONE;
	m_access = SessionAccess::OPEN;
	m_pendingAccess = SessionAccess::OPEN; // Invalid?

	m_qosActiveQuery = NULL;
	m_successor = NULL;

	m_initialized = false;
	m_sessionReady = false;
	m_contextsDirty = false;
	m_propertiesDirty = false;

	m_session = new SessionWrapper();
	ZeroMemory( &m_tryJoinSessionInfo, sizeof(m_tryJoinSessionInfo) );

	m_numWriteStats = 0;
	m_lastWriteStats = 0;

	m_startSessionRequested = false;
	m_destroySessionRequested = false;

	m_pendingSessionModify = NULL;

	m_bufferSize = sizeof(m_buffer);

	mPeer = NULL;
	mHostSocket = NULL;
	mGSNNCookie = 0;
	mNNSocket = NULL;
	m_updateAvailableSlots = false;

	// Request events when players join or quit
	FunctorSignal<NetSession> player_func(this, &NetSession::OnPlayerEvent);
	PlayerEvents.Request( player_func );

	mNNThinkTimer = 0.0f;
	mNegotiating = false;

	mGSConnectionWaitTime = -1.0f;
	mGSWaitTimeout = 10.0f;
	mGSConnectAttemptSocket = NULL;

	m_gcdReady = false;

	mGSNNAckTimer = -1.0f;
}

//-----------------------------------------------------------------------------

NetSession::~NetSession()
{
	// Cancel player events
	FunctorSignal<NetSession> player_func(this, &NetSession::OnPlayerEvent);
	PlayerEvents.Cancel( player_func );

	Destroy();

	delete m_session;
}

//-----------------------------------------------------------------------------

bool NetSession::CreateSinglePlayerSession()
{
	//Debug::Print("NetSession::CreateSinglePlayerSession\n");
	ASSERT( m_mode == Mode::LOCAL && m_role == Role::SERVER && m_state == State::NONE );

	DWORD user = GetNominalSessionOwner();
	HRESULT hr = ERROR_SUCCESS;

	// If player is not signed in to live don't try to make a session
	Functor1<NetSession,HRESULT> callback(this,&NetSession::CreateSinglePlayerSessionCallback);
	if( SignIn.IsSignedInToLive(user) )
	{
		int public_slots = 4;	// local session can support 4 players
		int private_slots = 0;

		hr = m_session->Create( XSESSION_SINGLE_PLAYER_FLAGS, user, public_slots, private_slots, callback );
		if( hr != ERROR_IO_PENDING )
		{
			// Creating the session shouldn't fail often, but it's okay
			// if it does when playing single player
			WARNING( "Failed to create single player session." );
		}

		LicenseManager.AcknowledgeMultiplayerSessionJoin();
	}
	else
	{
		callback.Call( ERROR_FUNCTION_FAILED );
	}

	return (hr == ERROR_SUCCESS) || (hr == ERROR_IO_PENDING);
}

bool NetSession::CreateSystemLinkHostSession()
{
	//Debug::Print("NetSession::CreateSystemLinkHostSession\n");
	ASSERT( m_mode == Mode::LAN && m_role == Role::SERVER && m_state == State::NONE );

	DWORD user = GetNominalSessionOwner();
	HRESULT hr = ERROR_SUCCESS;

	if( m_session->IsValid() )
	{
		// If there's an old session around, get rid of it
		DisplayAlertDialog(
			XUSER_INDEX_ANY,
			NULL,
			AlertDialogStyle::OK,
			IDS_ALERT_FAILED_TO_INITIATE_SYSTEM_LINK_SESSION_MESSAGE);

		Destroy();
	}

	// If player is not signed in to live, don't try to make a session
	Functor1<NetSession,HRESULT> callback(this,&NetSession::CreateSystemLinkHostSessionCallback);
	if( SignIn.IsSignedInToLive(user) )
	{
		int public_slots = PlayerManager.MaxPlayers;
		int private_slots = 0;

		hr = m_session->Create( XSESSION_SYSTEM_LINK_HOST_FLAGS, user, public_slots, private_slots, callback );
		ASSERT_MESSAGE( hr == ERROR_IO_PENDING, "Does this happen?" ); // pcarter - temp
		
		LicenseManager.AcknowledgeMultiplayerSessionJoin();
	}
	else
	{
		callback.Call( ERROR_FUNCTION_FAILED );
	}

	return (hr == ERROR_SUCCESS) || (hr == ERROR_IO_PENDING);
}

bool NetSession::CreateSystemLinkClientSession()
{
	return true;
}

bool NetSession::CreateGamespyHostSession( GSNetworkType networkType )
{
	//Debug::Print("NetSession::CreateGamespyHostSession\n");
	ASSERT( m_mode == Mode::INTERNET && m_role == Role::SERVER && m_state == State::NONE );

	DWORD user = GetNominalSessionOwner();
	HRESULT hr = ERROR_SUCCESS;

	if( m_session->IsValid() )
	{
		// If there's an old session around, get rid of it
		DisplayAlertDialog(
			XUSER_INDEX_ANY,
			NULL,
			AlertDialogStyle::OK,
			IDS_ALERT_FAILED_TO_INITIATE_XBOX_LIVE_SESSION_MESSAGE);
		Destroy();
	}

	// If player is not signed in to live, don't try to make a session
	if( SignIn.IsSignedInToLive(user) )
	{
		// Matchmaking limits number of players allowed based on game type.
		// Private matches can host MaxPlayers
		int public_slots = Matchmaking.IsStarted() ? Matchmaking.GetNumPlayersToHost() : PlayerManager.MaxPlayers;
		int private_slots = 0;

		// If we're in a ranked matchmaking session, use arbitration, otherwise don't
		DWORD create_flags = XSESSION_LIVE_HOST_UNRANKED_FLAGS;
		if( Matchmaking.IsStarted() && Matchmaking.IsRanked() )
		{
			create_flags = XSESSION_LIVE_HOST_RANKED_FLAGS;
		}

		Functor1<NetSession,HRESULT> callback(this,&NetSession::CreateGamespyHostSessionCallback);
		hr = m_session->Create( create_flags, user, public_slots, private_slots, callback );
		ASSERT_MESSAGE( hr == ERROR_IO_PENDING, "Does this happen?" ); // pcarter - temp

		LicenseManager.AcknowledgeMultiplayerSessionJoin();
	}
	else
	{
		// This should only happen if we lost connection to LIVE while we were
		// in lobby.  We shouldn't have to do anything special here to handle
		// it since the lobby is paying attention to sign-out events and will
		// return us to the title menu when it received that event.
		WARNING( "Tried to create a session, but the lobby owner is not signed in to live" );
		hr = ERROR_FUNCTION_FAILED;
	}

// TEMP HACK - game ID is 2064, using 0 for test
	int gcdResult = gcd_init( 2064 );
	if ( gcdResult == 0 )
	{
		m_gcdReady = true;
	}

	return (hr == ERROR_SUCCESS) || (hr == ERROR_IO_PENDING);
}

//

bool NetSession::CreateXboxLiveHostSession()
{
	//Debug::Print("NetSession::CreateXboxLiveHostSession\n");
	ASSERT( m_mode == Mode::INTERNET && m_role == Role::SERVER && m_state == State::NONE );

	DWORD user = GetNominalSessionOwner();
	HRESULT hr = ERROR_SUCCESS;

	if( m_session->IsValid() )
	{
		// If there's an old session around, get rid of it
		DisplayAlertDialog(
			XUSER_INDEX_ANY,
			NULL,
			AlertDialogStyle::OK,
			IDS_ALERT_FAILED_TO_INITIATE_XBOX_LIVE_SESSION_MESSAGE);
		Destroy();
	}

	// If player is not signed in to live, don't try to make a session
	if( SignIn.IsSignedInToLive(user) )
	{
		// Matchmaking limits number of players allowed based on game type.
		// Private matches can host MaxPlayers
		int public_slots = Matchmaking.IsStarted() ? Matchmaking.GetNumPlayersToHost() : PlayerManager.MaxPlayers;
		int private_slots = 0;

		// If we're in a ranked matchmaking session, use arbitration, otherwise don't
		DWORD create_flags = XSESSION_LIVE_HOST_UNRANKED_FLAGS;
		if( Matchmaking.IsStarted() && Matchmaking.IsRanked() )
		{
			create_flags = XSESSION_LIVE_HOST_RANKED_FLAGS;
		}

		Functor1<NetSession,HRESULT> callback(this,&NetSession::CreateXboxLiveHostSessionCallback);
		hr = m_session->Create( create_flags, user, public_slots, private_slots, callback );
		ASSERT_MESSAGE( hr == ERROR_IO_PENDING, "Does this happen?" ); // pcarter - temp

		LicenseManager.AcknowledgeMultiplayerSessionJoin();
	}
	else
	{
		// This should only happen if we lost connection to LIVE while we were
		// in lobby.  We shouldn't have to do anything special here to handle
		// it since the lobby is paying attention to sign-out events and will
		// return us to the title menu when it received that event.
		WARNING( "Tried to create a session, but the lobby owner is not signed in to live" );
		hr = ERROR_FUNCTION_FAILED;
	}

	return (hr == ERROR_SUCCESS) || (hr == ERROR_IO_PENDING);
}

//-----------------------------------------------------------------------------

void NetSession::CreateClientSessionCallback( HRESULT sessionCreateResult )
{
}

void NetSession::CreateSinglePlayerSessionCallback( HRESULT sessionCreateResult )
{
	//Debug::Print("CreateSinglePlayerSessionCallback completed.\n");
	if( sessionCreateResult == ERROR_SUCCESS )
	{
		ASSERT( m_state == State::CREATING_SESSION );
		ASSERT( m_session->IsValid() );
		BOOL privList[1] = { FALSE };
		DWORD owner = GetNominalSessionOwner();
		DWORD userList[1] = { owner };
		HRESULT hr = m_session->JoinLocal( 1, userList, privList );
		ASSERT_MESSAGE( hr == S_OK, "Unable to join local session!" );
		LicenseManager.AcknowledgeMultiplayerSessionJoin();
	}
	m_initialized = true;
	m_state = State::JOINED;
}

void NetSession::CreateSystemLinkHostSessionCallback( HRESULT sessionCreateResult )
{
	//Debug::Print("CreateSystemLinkHostSessionCallback completed.\n");
	if( sessionCreateResult == ERROR_SUCCESS )
	{
		ASSERT( m_state == State::CREATING_SESSION );
		ASSERT( m_session->IsValid() );

		BOOL privList[1] = { FALSE };
		DWORD owner = GetNominalSessionOwner();
		DWORD userList[1] = { owner };
		HRESULT hr = m_session->JoinLocal( 1, userList, privList );
		if( hr != S_OK )
		{	// Perhaps an old session was not properly disposed of?
			DisplayAlertDialog(
				XUSER_INDEX_ANY,
				NULL,
				AlertDialogStyle::OK,
				IDS_ALERT_FAILED_TO_INITIATE_SYSTEM_LINK_SESSION_MESSAGE);
		}
		LicenseManager.AcknowledgeMultiplayerSessionJoin();
	}
	else
	{
		// Failed to create a new session.  Could be a non-xbox live account
		// or unable to talk to the live servers.  That's okay for sys-link
		WARNING( "Failed to create LIVE session for SysLink host" );
	}

	// Whether we created a session or not, go into listen mode
	m_initialized = true;
	m_state = State::LISTEN;
}

void NetSession::CreateGamespyHostSessionCallback( HRESULT sessionCreateResult )
{
// make sure GS peer is set up.
	GetGSPeerByUser( 0 );

	wchar_t name[256];
	XUserGetName( 0, name, 256 );

	mGSGameName = std::wstring( name );
	mGSGameName += L"'s Age of Booty Game";
//	peerCreateStagingRoom( mPeer, (const gsi_char*) roomName.c_str(), 4, (const gsi_char*) L"", GSJoinRoomCallback, this, PEERTrue );
	peerStartReporting( mPeer );

	m_state = State::CREATING_SESSION;

	ASSERT( m_state == State::CREATING_SESSION );

	//Debug::Print( "CreateGamespyHostSessionCallback completed.\n" );
	if( sessionCreateResult == ERROR_SUCCESS )
	{
		ASSERT( m_session->IsValid() );

		// Xbox live servers don't listen to broadcast packets
		m_broadcastSocket.Destroy();

		// pcarter - is it safe to call GetDetails here?  Will it always return?
		XSESSION_LOCAL_DETAILS* details = m_session->GetDetails();
		ASSERT( details != NULL );
		m_sessionKid = details->sessionInfo.sessionID;
		m_sessionKey = details->sessionInfo.keyExchangeKey;
		// Shouldn't need to do this for live games
		//CreateSessionKey();

		NewHostSocket();
		NewVoiceSocket();
//		m_hostSocket.Listen();
		m_initialized = true;

		gt2Listen( mHostSocket, GSConnectAttemptCallback );
		Debug::Print( "MP server listening\n" );

	/*
		HRESULT hr = XNetQosListen( &details->sessionInfo.sessionID, NULL, 0, 0, XNET_QOS_LISTEN_ENABLE );
		ASSERT( hr == S_OK );
	*/
		// Find all local users that should be added to the session
		// TODO: Should this work be done in other join local calls?
		BOOL privList[XUSER_MAX_COUNT];
		DWORD owner = GetNominalSessionOwner();
		DWORD userList[XUSER_MAX_COUNT] = { owner };
		int user_count = 0;
		for (int i = 0; i < XUSER_MAX_COUNT; i++)
		{
			UserData *user = UserManager.GetUser(i);
			if (user->IsSignedInToLive() && !user->IsHidden())
			{
				Player *player = PlayerManager.FindPlayerByControllerIndex(i);
				if (player != NULL)
				{
					privList[user_count] = FALSE;
					userList[user_count] = i;
					user_count++;
				}
			}
		}

		ASSERT_MESSAGE( user_count > 0, "There should always be at least one local user" );
		if (user_count == 0)
		{
			privList[0] = FALSE;
			userList[0] = owner;
			user_count = 1;
		}

		HRESULT hr = m_session->JoinLocal( user_count, userList, privList );
		if( hr == S_OK )
		{
			m_state = State::LISTEN;
		}
		else
		{
			// Perhaps an old session was not properly disposed of?
			DisplayAlertDialog(
				XUSER_INDEX_ANY,
				NULL,
				AlertDialogStyle::OK,
				IDS_ALERT_FAILED_TO_INITIATE_XBOX_LIVE_SESSION_MESSAGE);
			m_state = State::FAILED;
		}
		LicenseManager.AcknowledgeMultiplayerSessionJoin();
	}
}

//-----------------------------------------------------------------------------

void NetSession::ModifySessionCallback( HRESULT modifyResult )
{
	//Debug::Print( "ModifySessionCallback completed.\n" );
	if( modifyResult == ERROR_SUCCESS )
	{
		if ( m_session->IsValid() )
		{
			m_access = m_pendingAccess;
		}
	}
	m_pendingAccess = SessionAccess::OPEN; // Invalid?
}

void NetSession::CreateXboxLiveHostSessionCallback( HRESULT sessionCreateResult )
{
	ASSERT( m_state == State::CREATING_SESSION );

	//Debug::Print( "CreateXboxLiveHostSessionCallback completed.\n" );
	if( sessionCreateResult == ERROR_SUCCESS )
	{
		ASSERT( m_session->IsValid() );

		// Xbox live servers don't listen to broadcast packets
		m_broadcastSocket.Destroy();

		// pcarter - is it safe to call GetDetails here?  Will it always return?
		XSESSION_LOCAL_DETAILS* details = m_session->GetDetails();
		ASSERT( details != NULL );
		m_sessionKid = details->sessionInfo.sessionID;
		m_sessionKey = details->sessionInfo.keyExchangeKey;
		// Shouldn't need to do this for live games
		//CreateSessionKey();

		NewHostSocket();
		NewVoiceSocket();
		m_hostSocket.Listen();
		m_initialized = true;

	/*
		HRESULT hr = XNetQosListen( &details->sessionInfo.sessionID, NULL, 0, 0, XNET_QOS_LISTEN_ENABLE );
		ASSERT( hr == S_OK );
	*/
		// Find all local users that should be added to the session
		// TODO: Should this work be done in other join local calls?
		BOOL privList[XUSER_MAX_COUNT];
		DWORD owner = GetNominalSessionOwner();
		DWORD userList[XUSER_MAX_COUNT] = { owner };
		int user_count = 0;
		for (int i = 0; i < XUSER_MAX_COUNT; i++)
		{
			UserData *user = UserManager.GetUser(i);
			if (user->IsSignedInToLive() && !user->IsHidden())
			{
				Player *player = PlayerManager.FindPlayerByControllerIndex(i);
				if (player != NULL)
				{
					privList[user_count] = FALSE;
					userList[user_count] = i;
					user_count++;
				}
			}
		}

		ASSERT_MESSAGE( user_count > 0, "There should always be at least one local user" );
		if (user_count == 0)
		{
			privList[0] = FALSE;
			userList[0] = owner;
			user_count = 1;
		}

		HRESULT hr = m_session->JoinLocal( user_count, userList, privList );
		if( hr == S_OK )
		{
			m_state = State::LISTEN;
		}
		else
		{
			// Perhaps an old session was not properly disposed of?
			DisplayAlertDialog(
				XUSER_INDEX_ANY,
				NULL,
				AlertDialogStyle::OK,
				IDS_ALERT_FAILED_TO_INITIATE_XBOX_LIVE_SESSION_MESSAGE);
			m_state = State::FAILED;
		}
		LicenseManager.AcknowledgeMultiplayerSessionJoin();
	}
}

//-----------------------------------------------------------------------------

void NetSession::ClearContextsAndProperties()
{
	if( !m_contexts.empty() )
	{
		m_contexts.clear();
		m_contextsDirty = true;
	}
	if( !m_properties.empty() )
	{
		m_properties.clear();
		m_propertiesDirty = true;
	}
}

void NetSession::SetContext( DWORD dwContextId, DWORD dwContextValue )
{
	// Update context map if id isn't in there or if the value is new
	if( (m_contexts.find( dwContextId ) == m_contexts.end()) || (m_contexts[dwContextId] != dwContextValue) )
	{
		m_contexts[ dwContextId ] = dwContextValue;
		m_contextsDirty = true;
	}
}

void NetSession::SetProperty( DWORD dwPropertyId, DWORD dwPropertyValue )
{
	// Update property map if id isn't in there or if the value is new
	if( (m_properties.find( dwPropertyId ) == m_properties.end()) || (m_properties[dwPropertyId] != dwPropertyValue) )
	{
		m_properties[ dwPropertyId ] = dwPropertyValue;
		m_propertiesDirty = true;
	}
}

bool NetSession::SetAccess(
	SessionAccess sessionAccess)
{
	bool success= false;
	
	if (IsLive())
	{
		if (sessionAccess==m_access)
		{
			// no change
			success= true;
		}
		else
		{
			// Matchmaking limits number of players allowed based on game type.
			// Private matches can host MaxPlayers
			long public_slots= Matchmaking.IsStarted() ? Matchmaking.GetNumPlayersToHost() : PlayerManager.MaxPlayers;
			long private_slots= 0;
			DWORD flags= (Matchmaking.IsStarted() && Matchmaking.IsRanked()) ?
				XSESSION_LIVE_HOST_RANKED_FLAGS :
				XSESSION_LIVE_HOST_UNRANKED_FLAGS;
			DWORD result;
			
			switch (sessionAccess)
			{
				case SessionAccess::OPEN:
				{
					break;
				}
				case SessionAccess::FRIENDS_ONLY:
				{
					flags|= XSESSION_CREATE_JOIN_VIA_PRESENCE_FRIENDS_ONLY;
					break;
				}
				case SessionAccess::INVITE_ONLY:
				{
					flags|= XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED;
					break;
				}
				case SessionAccess::CLOSED:
				{
					flags|= XSESSION_CREATE_INVITES_DISABLED;
					flags|= XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED;
					break;
				}
			}
			
			Functor1<NetSession,HRESULT> callback(this,&NetSession::ModifySessionCallback);
			result = m_session->Modify( flags, public_slots, private_slots, callback );
			if (result==ERROR_SUCCESS)
			{
				m_access= sessionAccess;
				success= true;
			}
			else if (result == ERROR_IO_PENDING)
			{
				m_pendingAccess = sessionAccess;
				// Assume success for pending operations, but this can still fail? 
				success = true;
			}
			else
			{
				WARNING("failed to set session access to '#%ld' (result= 0x%08lX)", sessionAccess, result);
			}

			if ( IsServer() && m_mode == Mode::INTERNET )
			{
				qr2_send_statechanged( NULL );
			}
		}
	}
	
	return success;
}

SessionAccess NetSession::GetAccess(void)
{
	return m_access;
}

//-----------------------------------------------------------------------------

// the XDK delays writing to leaderboards
// XSessionEnd will block until stats can be written
#define WRITE_STATS_DELAY 20.0f // 20,000 ms

// If session is too short we skip writing stats
bool NetSession::CanWriteStats()
{
	if( (m_state == State::JOINED || m_state == State::LISTEN) &&
		(m_session->GetStatus() == SessionStatus::Started) )
	{
		float time = Global.GetTime();
		if (time > m_lastWriteStats+WRITE_STATS_DELAY)
		{
			return true;
		}
		WARNING("XDK does not allow us to WriteStats within 20 seconds of last session."); 
	}
	else
	{
		WARNING("Not in a valid session state to write stats.");
	}
	return false;
}

//-----------------------------------------------------------------------------

void NetSession::RequestStartSession()
{
	m_startSessionRequested = true;
}

void NetSession::RequestDestroySession()
{
	m_destroySessionRequested = true;

	// If somone requested a destroy, stop trying to start
	m_startSessionRequested = false;
}

//-----------------------------------------------------------------------------

DWORD NetSession::WriteStats( const XUID &xuid,
							  DWORD numViews,
							  const XSESSION_VIEW_PROPERTIES *pViews,
							  XOVERLAPPED *pXOverlapped )
{
	//Debug::Print("NetSession::WriteStats\n");
	if (m_state == State::JOINED || m_state == State::LISTEN)
	{
		if( m_session->GetStatus() == SessionStatus::Started )
		{
			m_numWriteStats += 1;
			m_session->WriteStats( xuid, numViews, pViews );
		}
		return S_OK;
	}
	ERROR("Trying to write stats with no session?");
	return S_FALSE;
}

//-----------------------------------------------------------------------------
// Ends a session, but does not delete it.  Call NetSession::Destroy to do that.
// After a session is ended, but before it's destroyed, stats can be uploaded
// to arbitration.
HRESULT NetSession::EndSession()
{
	//Debug::Print("NetSession::EndSession\n");
	return m_session->End();
}

std::vector< GT2Socket > gClosedSockets;

void SafeCloseSocket( GT2Socket * socket )
{
	if ( std::find( gClosedSockets.begin(), gClosedSockets.end(), *socket ) == gClosedSockets.end() )
	{
		gClosedSockets.push_back( *socket );
		gt2CloseSocket( *socket );

		*socket = NULL;
	}
}

void NetSession::Destroy()
{
	if (  m_gcdReady )
	{
		gcd_shutdown();
		m_gcdReady = false;
	}

	if ( mHostSocket )
	{
		SafeCloseSocket( &mHostSocket );
	}

	if ( mNNSocket )
	{
		SafeCloseSocket( &mNNSocket );
	}

	if ( mGSConnectAttemptSocket )
	{
		SafeCloseSocket( &mGSConnectAttemptSocket );
	}

	if ( mNegotiating )
	{
		NNCancel( mGSNNCookie );
		mGSNNCookie = 0;
		mNegotiating = false;
	}

// gotta make a copy, since closing the sockets modifies the original list
	std::list< GT2Socket > nnSockets( mNNConnectionSockets );
	std::list< GT2Socket >::iterator sockIt = nnSockets.begin();
	for ( ; sockIt != nnSockets.end(); ++sockIt )
	{
		GT2Socket socket( *sockIt );
		SafeCloseSocket( &socket );
	}
	mNNConnectionSockets.clear();

	gClosedSockets.clear();

	CancelMode();

	m_hostSocket.Destroy();
	m_broadcastSocket.Destroy();
	m_voiceSocket.Destroy();
	m_connectingSocket.Destroy();

	m_mode = Mode::NONE;
	m_role = Role::NONE;
	m_state = State::NONE;

	m_initialized = false;
	m_destroySessionRequested = false;

	if ( mPeer )
	{
		peerStopGame( mPeer );
		peerDisconnect( mPeer );
		peerShutdown( mPeer );
		mPeer = NULL;
	}

}

XUID NetSession::GetSessionCreator()
{
	return m_session->GetCreatorXuid();
}

//-----------------------------------------------------------------------------

void NetSession::ArbitrationRegister( ULONGLONG arbitrationNonce, PXSESSION_REGISTRATION_RESULTS *results, PXOVERLAPPED overlap )
{
#if 1
	ERROR( "The game doesn't support arbitration.  This function should never be called" );
#else
	// Size value passed in to XSessionArbitrationRegister needs to stay valid
	// after this function exits. Quickest and dirtiest way is to make it static.
	static DWORD cbResults = 0;

	// In this first call, explicitly pass in a null pointer and a buffer size 
	// of 0. This forces the function to set cbResults to the correct buffer 
	// size.
/*
	HRESULT hr = XSessionArbitrationRegister(
		m_handle,	// Session handle
		0,			// Reserved. Use zero (0).
		arbitrationNonce,	// On both the client and server, this should be the nonce created when the host called XSessionCreate
		&cbResults,	// DWORD to receive buffer size needed
		NULL,		// Search result of NULL just to get size
		NULL		// Don't need to use overlap for size query
		);
*/
	HRESULT hr;
	__asm int 3;
	(*results) = (PXSESSION_REGISTRATION_RESULTS)new BYTE[cbResults];
	ZeroMemory( (*results), cbResults );
/*
	hr = XSessionArbitrationRegister(
		m_handle,
		0,
		arbitrationNonce,
		&cbResults,
		*results,
		overlap
		);
	
*/
#endif
}

//-----------------------------------------------------------------------------

ULONGLONG NetSession::GetArbitrationNonce()
{
	ULONGLONG arbitration_nonce = 0;

	// arbitration nonce is only valid if we're hosting a ranked match
	if( IsServer() && Matchmaking.IsRanked() )
	{
		arbitration_nonce = m_session->GetNonce();
	}

	return arbitration_nonce;
}

//-----------------------------------------------------------------------------

extern int gBroadcastUDPPort;

//

void NetSession::NewBroadcastSocket()
{
	if (m_broadcastSocket.IsNull())
	{
		if (!m_broadcastSocket.CreateUDP())
		{
			ERROR( "Failed to create the Broadcast socket.\n" );
			return;
		}

		// Bind the socket to a port
		m_broadcastSocket.Bind( gBroadcastUDPPort, INADDR_ANY );

		m_broadcastSocket.SetNonBlocking(true);

		m_broadcastSocket.SetBroadcast(true);

		m_broadcastSocket.InitBroadcast( gBroadcastUDPPort );

		Debug::Print( "MP opened broadcast socket on port %d\n", gBroadcastUDPPort );
	}
}

void NetSession::NewVoiceSocket()
{
/*XXX
	if( m_voiceSocket.IsNull() )
	{
		if( !m_voiceSocket.CreateVDP() )
		{
			ERROR( "Failed to create the Voice (VDP) socket.\n" );
			return;
		}

		// Bind the socket to a port
		m_voiceSocket.Bind( PORT_VDP_VOICE, INADDR_ANY );
		m_voiceSocket.SetNonBlocking( true );
	}
*/
}

//-----------------------------------------------------------------------------

void NetSession::NewHostSocket()
{
	char localAddress[256];
	unsigned int localIP;

	if ( m_mode == Mode::LAN )
	{
	// no Gamespy Peer SDK use - get local IP some other way
		const XNADDR & xna = Network.GetXna();
		localIP = xna.ipAddress;
		in_addr addr;
		addr.s_addr = xna.ipAddress;
		char * address = inet_ntoa( addr );
		sprintf( localAddress, "%s:%d", address, gGameTCPPort );
	}
	else
	{
	// use Gamespy Peer SDk
		localIP = peerGetPrivateIP( mPeer );
		gt2AddressToString( localIP, gGameTCPPort, localAddress );
	}

	GT2Result r = gt2CreateSocket( &mHostSocket, localAddress, 0, 0, GSSocketErrorCallback );

	Debug::Print( "MP Host created socket %s\n", localAddress );
}

//-----------------------------------------------------------------------------
// Called whenever players join or leave.  Used to update session info
// when AI players join or leave the game
void NetSession::OnPlayerEvent( BaseSignal *data )
{
	BaseSignal &sig = *(BaseSignal*)data;
	if( sig.GetClassId() == PlayerEventSignal::StaticClassId() )
	{
		PlayerEventSignal& pev = *(PlayerEventSignal*)data;
		Player *player = PlayerManager.FindPlayer(pev.m_playerId);

		if (player != NULL)
		{
			if (player->IsAi())
			{
				// If we're in matchmaking, assume the matchmaking class will
				// take care of AI players.  If we're not in matchmaking,
				// flag our session as needing to be updated.
				if (Matchmaking.IsStarted() == false)
				{
					m_updateAvailableSlots = true;
				}
			}
			else
			{
				// AI players aren't added to the session
				ASSERT( player->IsHuman() );
				JoinLeaveStruct join_leave_struct( player );
				switch (pev.m_id)
				{
					case PlayerEventSignal::Add:
						PlayerJoin( join_leave_struct );
						break;
					case PlayerEventSignal::Remove:
						PlayerLeave( join_leave_struct );
						break;
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void NetSession::CancelMode()
{
	switch (m_mode)
	{
		// TODO: Is there anything special either xbox live or sys-link games should do here?
	case Mode::LAN:
	case Mode::INTERNET:
		if (m_role == Role::SERVER)
		{
			// Todo: notify any remote clients that have joined?
			// Todo: broadcast a shutdown to be quickly removed from game lists?
		}
		m_broadcastSocket.Destroy(); // Todo: leave this open?
		m_gameList.Clear();
		if( !m_session->IsValid() )
		{
			// Manually destroy key only if we don't have a session.
			// If we do have a session, the key will be destroyed with the session
			DestroySessionKey();
		}
		PlayerManager.FlushRemotePlayers();
		break;
	}

	m_mode = Mode::NONE;
	m_role = Role::NONE;
	m_state = State::NONE;

	m_initialized = false;

	// Clean up all connections
	while(!m_connectList.empty())
	{
		NetConnection *con = m_connectList.back();
		con->Destroy();
		m_connectList.pop_back();
		delete con;
	}

	// We no longer have any connections, so there shouldn't be a successor either
	if( m_successor != NULL )
	{
		delete m_successor;
		m_successor = NULL;
	}

	// necessary to switch server to client
	m_hostSocket.Destroy();
	m_voiceSocket.Destroy();
	m_connectingSocket.Destroy();

	// Destroy the old session, if one exists
	SessionDelete();

	m_joinedPlayers.clear();
	World.Reset();
}

//-----------------------------------------------------------------------------

void NetSession::SetMode(Mode newMode, Role newRole)
{
	if (newMode != m_mode || newRole != m_role)
	{
		CancelMode();

		m_mode = newMode;
		m_role = newRole;
		m_state = State::NONE;

		m_initialized = false;
	}
}

//-----------------------------------------------------------------------------
// return (true) if time since last (true) is greater than delay
bool NetSession::TimePassed(DWORD milliseconds)
{
	// WARNING: this function uses a singleton for previous time!
	static DWORD _lastTime = 0;
	DWORD time = GetTickCount();
	DWORD delta = time - _lastTime;
	if (delta > milliseconds) // 1.5 seconds
	{
		_lastTime = time;
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Session created by an outside source... just need to register it.
bool NetSession::UseSession(const XNKID& kid, const XNKEY& key)
{
	if (!m_sessionReady)
	{
		HRESULT err = XNetRegisterKey(&kid, &key);
		ASSERT(err == 0);

		m_sessionKid = kid;
		m_sessionKey = key;

		m_sessionReady = true;

		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------

void NetSession::CreateSessionKey()
{
	// Manual management of session keys is only done in sys-link games
	if (IsSysLink() && !m_sessionReady)
	{
		// Todo: call XSessionCreate() with XSESSION_CREATE_SYSTEMLINK?
		HRESULT hr = XNetCreateKey(&m_sessionKid, &m_sessionKey);
		ASSERT(hr == 0);
		hr = XNetRegisterKey( &m_sessionKid, &m_sessionKey );
		ASSERT(hr == 0);
		m_sessionReady = true;
	}
}

//-----------------------------------------------------------------------------

void NetSession::DestroySessionKey()
{
	// Only manually unregister session key if we're not in a session,
	// otherwise it will get unregistered automatically when session is
	// destroyed
	if (m_sessionReady && !m_session->IsValid())
	{
		HRESULT hr = XNetUnregisterKey(&m_sessionKid);
		ASSERT(hr == 0);
		ZeroMemory(&m_sessionKid,sizeof(m_sessionKid));
		m_sessionReady = false;
	}
}

//-----------------------------------------------------------------------------
// Wrapper for XSessionDelete that cleans up additional values
void NetSession::SessionDelete()
{
	if( m_session->IsValid() )
	{
		HRESULT hr = m_session->Delete();
		ASSERT_MESSAGE( hr == ERROR_IO_PENDING, "Session Delete couldn't start" );
	}

	m_sessionReady = false;
	ZeroMemory(&m_sessionKid,sizeof(m_sessionKid));
	ZeroMemory(&m_sessionKey,sizeof(m_sessionKey));

	if (m_pendingSessionModify != NULL)
	{
		delete m_pendingSessionModify;
		m_pendingSessionModify = NULL;
	}
}

//-----------------------------------------------------------------------------

MSMSG::ID NetSession::ReceiveUdp()
{
	if( !m_broadcastSocket.IsValid() )
	{
		ERROR( "Tried to receive udp packets on an invalid Socket" );
		return MSMSG::ID::ID_Invalid;
	}

	// Todo: is it okay to assume packets are never merged?
	// Todo: what is a safe way to ignore broadcasts from foreign games?
	int res = m_broadcastSocket.Recv(m_buffer, m_bufferSize);
	if (res > 0) // number of bytes of data received
	{
		ASSERT(res >= sizeof(MSMSG::ID));
		MSMSG::ID id = *(MSMSG::ID*)m_buffer;
		// Verify packet size
		int size = -1;
		switch(id)
		{
		case MSMSG::ID_Search:
			size = sizeof(MSMSG::Search);
			break;
		case MSMSG::ID_SearchReply:
			size = sizeof(MSMSG::SearchReply);
			break;
		}
		if (res == size)
		{
			return id;
		}
		WARNING("Unknown broadcast message Id or size?\n");
	}
	else // error codes are negative
	{
		if (res == SOCKET_ERROR)
		{
			// expected result = no data yet
		}
		else if (res == 0) // unexpected close?
		{
			// socket closed gracefully
			ERROR("Todo: socket closed?\n");
			// Try to re-open?
			m_broadcastSocket.Destroy();
			NewBroadcastSocket();
		}
		else // unexpected error code
		{
			ERROR("Unknown error on UDP socket?\n");
		}
	}
	return MSMSG::ID_Invalid;
}

//-----------------------------------------------------------------------------

void NetSession::ReceiveVDP()
{
/*
	if( !m_voiceSocket.IsValid() )
	{
		return;
	}

	char buffer[4096];
	int bufferSize = sizeof(buffer);

	// keep calling receive until we've gotten all the vdp packets
	bool continue_receiving = true;
	float start_time = Global.GetTime();
	const float MAX_VDP_PROCESS_TIME = 0.005f; // don't spend more than 5ms processing packets
	while( continue_receiving )
	{
		continue_receiving = false;
		sockaddr_in sa;
		int fromlen = sizeof(sa);
		int res = m_voiceSocket.RecvFrom( buffer, bufferSize, (sockaddr*)&sa, &fromlen );

		extern void DebugNetworkDataReceivedVdp( int );
		DebugNetworkDataReceivedVdp( res );
		
		if( res > 0 ) // number of bytes of data received
		{
			NetConnection *con = Network.FindConnection( sa.sin_addr );
			if( con != NULL )
			{
				VDPPacket packet( (BYTE*)buffer, res );
				Network.HandleVDPPacket( packet, con );

				if( (Global.GetTime() - start_time) < MAX_VDP_PROCESS_TIME )
				{
					// don't spend too long processing packets
					continue_receiving = true;
				}
				else
				{
					WARNING( "Spend longer than %f ms processing vdp packets", MAX_VDP_PROCESS_TIME * 1000.0f );
				}
			}
		}
		else if( res == 0 ) // unexpected close?
		{
			// socket closed gracefully
			ERROR( "Todo: socket closed?\n" );
			// Try to reopen?
			m_voiceSocket.Destroy();
			NewVoiceSocket();
		}
	}
*/
}

//-----------------------------------------------------------------------------

void NetSession::CreateHostFromSession( Session *newSession )
{
	m_session->Create( newSession );

	// TODO: Unify this session creation path with the one in UpdateXboxLiveServer()

	// Xbox live servers don't listen to broadcast packets
	m_broadcastSocket.Destroy();

	// TODO: Is this necessary?  These values should only be used in sys-link.
	//UseSession( m_info.sessionID, m_info.keyExchangeKey );
	m_sessionKid = newSession->GetSessionInfo()->sessionID;
	m_sessionKey = newSession->GetSessionInfo()->keyExchangeKey;

	NewHostSocket();
	NewVoiceSocket();
	//m_hostSocket.Listen();
	m_initialized = true;

	m_mode = Mode::INTERNET;
	m_role = Role::SERVER;
	m_state = State::LISTEN;
}

//-----------------------------------------------------------------------------

void GetUserName(BYTE user, WCHAR* name, int nameSize)
{
	XUserGetName( DWORD(user), name, nameSize);
	ASSERT(nameSize > 0);
	if (name[0] == 0)
	{
		wcscpy(name, StringTable::Lookup(IDS_GUEST_USER_NAME));
	}
}

//-----------------------------------------------------------------------------

XSESSION_LOCAL_DETAILS* NetSession::GetDetails()
{
	return m_session->GetDetails();
}

SessionSearcher* NetSession::GetSessionSearcher()
{
	return m_session;
}

//

void ClearSocket( GT2Socket match, GT2Socket * socket )
{
	if ( match == *socket )
	{
		*socket = NULL;
	}
}

void NetSession::SocketClosed( GT2Socket socket )
{
	ClearSocket( socket, &mHostSocket );
	ClearSocket( socket, &mNNSocket );
	ClearSocket( socket, &mGSConnectAttemptSocket );
	mNNConnectionSockets.remove( socket );
}

//-----------------------------------------------------------------------------
extern "C" void SocketClosedCallback( GT2Socket socket );

// HACKED into gamespy - it always calls this function when closing a socket.
void SocketClosedCallback( GT2Socket socket )
{
	NetSession * ns = Network.GetSession();
	if ( ns )
	{
		ns->SocketClosed( socket );
	}
}

//

void NetSession::Update()
{
	if( m_destroySessionRequested )
	{
		if( m_session->IsWaitingOnOverlap() == false )
		{
			Destroy();
		}
	}

	if ( m_gcdReady )
	{
		gcd_think();
	}
	if ( mPeer )
	{
		peerThink( mPeer );
	}
	if ( mHostSocket )
	{
		gt2Think( mHostSocket );
	}
	if ( mNNSocket )
	{
		gt2Think( mNNSocket );
	}
	if ( mGSConnectAttemptSocket )
	{
		gt2Think( mGSConnectAttemptSocket );
	}

// gotta make a copy of the list - loop body can modify list.
	std::list< GT2Socket > nnSockets( mNNConnectionSockets );
	std::list< GT2Socket >::iterator sockIt = nnSockets.begin();
	for ( ; sockIt != nnSockets.end(); ++sockIt )
	{
		GT2Socket & socket = *sockIt;
		gt2Think( socket );
	}

// after negotiation is complete, let NN think timer countdown for 5 secs to catch
// any remaining NN packets
	if ( mNNThinkTimer != 0.0f )
	{
		NNThink();
		mNNThinkTimer -= Global.GetDT();
		if ( mNNThinkTimer < 0.0f )
		{
			mNNThinkTimer = 0.0;
		}
	}

	if ( mNegotiating )
	{
		if ( mGSNNAckTimer >= 0.0f )
		{
			mGSNNAckTimer += Global.GetDT();
			if ( mGSNNAckTimer > 10.0f )
			{
				mGSNNCompleted = true;
				mGSNNGameSocket = INVALID_SOCKET;

				mGSNNAckTimer = -1.0f;
			}
		}


		if ( mGSNNCompleted )
		{			
			mNegotiating = false;			
			NNFreeNegotiateList();

//
// If we have a valid mGSNNGameSocket here, can't we just use it????? Is it identical to mNNSocket?
//
			if ( mGSNNGameSocket == INVALID_SOCKET )
			{
				// NN failed
				m_state = State::NONE;
				//m_initialized = false;
			}
			else
			{
				{
				// TESTING:
					SOCKET nnsock = gt2GetSocketSOCKET( mNNSocket );
					if ( nnsock != mGSNNGameSocket )
					{
						int dummy = 1;
					}
					else
					{
						int dummy = 1;
					}
				}

			// we now have a valid socket with which to communicate. If we're the server, listen, otherwise, attempt connection.
				if ( Network.IsServer() )
				{
					Debug::Print( "MP server listening on negotiated socket.\n" );
					gt2Listen( mNNSocket, GSConnectAttemptCallback );

				// see if we have any pending negotiation requests
					if ( !mNNPendingCookies.empty() )
					{
						int cookie = mNNPendingCookies.front();
						mNNPendingCookies.pop_front();

						Debug::Print("MP server has queued NAT negotiation request - starting negotiation.\n" );

						StartServerNN( cookie );
					}
				}
				else 
				{
					int port = ntohs( mGSNNRemoteAddr.sin_port );
					char * addr = inet_ntoa( mGSNNRemoteAddr.sin_addr );

					char remoteAddress[32];
					sprintf( remoteAddress, "%s:%d", addr, port );

					Debug::Print( "MP client attempting to connect to negotiated server %s\n", remoteAddress );

					const gsi_char * nick = peerGetNick( mPeer );

					GT2Connection connection = GSConnect( mNNSocket, addr, port, nick );
				}
			}
		}

		mNNThinkTimer = 5.0f;	// reset timer while negotiating
	}
	else if ( mGSConnectionWaitTime >= 0.0f )
	{
		if ( mGSConnectAttemptSocket )
		{
			gt2Think( mGSConnectAttemptSocket );
		}

		mGSConnectionWaitTime += Global.GetDT();
		if ( mGSConnectionWaitTime > mGSWaitTimeout )
		{
			mGSConnectionWaitTime = -1.0f;
			mGSConnectAttemptSocket = NULL;
			JoinFailed();
		}
	}

	// Update connections and clean up any dead ones
	ConnectionList::iterator it;
	for( it = m_connectList.begin(); it != m_connectList.end(); )
	{
		NetConnection *con = *it;
		con->Update();

#define ENABLE_GAMESPY_CD_KEY
#ifdef ENABLE_GAMESPY_CD_KEY
	// look for non-authenticated users
		if ( Network.IsServer() && m_mode == Mode::INTERNET )
		{
		// if it's been 10 secs since we sent the challenge, and you still aren't authenticated, you're dead
			if ( !con->m_clientAuthenticated && ( con->m_timeSinceChallenged >= 0.0f ) )
			{
				con->m_timeSinceChallenged += Global.GetDT();
				if ( con->m_timeSinceChallenged > 10.0f )
				{
					Debug::Print( "MP server - client not authenticated after 10 seconds, booting\n" );
					PlayerList players = con->GetPlayers();
					if ( !players.empty() )
					{
						Router.NotifyPlayerBooted( players[0]->GetPlayerId(), PlayerBootReason::PBR_INVALID_CD_KEY );
					}
					con->SetDead();
				}
			}
		}
#endif

		if( con->IsDead() )
		{
#ifdef ENABLE_GAMESPY_CD_KEY
			if ( Network.IsServer() && m_mode == Mode::INTERNET )
			{
				if ( con->m_clientAuthenticated )
				{
					gcd_disconnect_user( 2064, con->m_clientIndex );
				}
			}
#endif

			// Before deleting the connection, see if this connection was our successor
			if( Network.IsServer() && (m_successor != NULL) )
			{
				if( memcmp( &con->GetAddress(), &m_successor->hostAddress, sizeof(XNADDR) ) == 0 )
				{
					delete m_successor;
					m_successor = NULL;
				}
			}

			it = m_connectList.erase( it );
			con->Destroy();
			delete con;
		}
		else
		{
			it++;
		}
	}

	if (m_updateAvailableSlots)
	{
		// If there is no session, we're trying to update the slots after it
		// has been destroyed.  If so, clear this flag and do nothing else
		if (IsValid() == false)
		{
			m_updateAvailableSlots = false;
		}
		else
		{
			// details will be NULL if there's a session overlap in progress
			XSESSION_LOCAL_DETAILS *details = GetDetails();
			if (details != NULL)
			{
				// Available public slots are only changed here because of AI
				// and it only matters in LIVE games.  Don't update local or
				// sys-link because session info doesn't matter and don't
				// update matchmade games because they should never have AI.
				ASSERT_MESSAGE( Matchmaking.IsStarted() == false, "This shouldn't happen in matchmaking" );
				if (IsLive() && (Matchmaking.IsStarted() == false))
				{
					int num_ai = 0;
					PlayerList players = PlayerManager.GetPlayerList();
					FOREACH( PlayerList, players, it )
					{
						Player *player = *it;
						num_ai += (player->IsAi() ? 1 : 0);
					}

					// Keep the same flags
					DWORD flags = GetDetails()->dwFlags;
					DWORD public_slots = PlayerManager.MaxPlayers - num_ai;
					DWORD private_slots = 0;

					if (public_slots != details->dwMaxPublicSlots)
					{
						m_session->Modify( flags, public_slots, private_slots );
						//HRESULT hr = XSessionModify( m_handle, flags, public_slots, private_slots, &m_sessionOverlap );
					/*
						mXSessionLocalDetails.dwFlags			= flags;
						mXSessionLocalDetails.dwMaxPublicSlots	= public_slots;
						mXSessionLocalDetails.dwMaxPrivateSlots = private_slots;
						//mXSessionLocalDetails.dwGameMode		= match_type;
					*/
					}
				}
				m_updateAvailableSlots = false;
			}
		}
	}

	UpdateContextsAndProperties();
	UpdateSessionModify();
	UpdatePendingJoinLeave();

	UpdateMode();

	Heartbeat();
}

//-----------------------------------------------------------------------------

void NetSession::UpdateMode()
{
	switch (m_mode)
	{
	case Mode::LOCAL:
		UpdateLocal();
		break;
	case Mode::LAN:
		switch( m_role )
		{
			case Role::CLIENT: UpdateSystemLinkClient(); break;
			case Role::SERVER: UpdateSystemLinkServer(); break;
			default: ERROR( "Bad Role" );
		}
		break;
	case Mode::INTERNET:
		switch( m_role )
		{
			case Role::CLIENT: UpdateXboxLiveClient(); break;
			case Role::SERVER: UpdateXboxLiveServer(); break;
			default: ERROR( "Bad Role" );
		}
		break;
	}
}

//-----------------------------------------------------------------------------
static std::map<short, float> s_heartbeats;
static short s_next_heartbeat = 0;
static float s_lastHeartbeat = 0.0f;

void NetSession::Heartbeat()
{
	if( m_role == Role::CLIENT && m_state == State::JOINED )
	{
		float now = Global.GetTime();
		if( now >= s_lastHeartbeat + HEARTBEAT_INTERVAL )
		{
			s_heartbeats[s_next_heartbeat] = now;
			Router.SendHeartbeat( s_next_heartbeat );
			s_lastHeartbeat = now;
			s_next_heartbeat++;
		}
	}
	else
	{
		s_next_heartbeat = 0;
	}
}

//-----------------------------------------------------------------------------

void NetSession::UpdateContextsAndProperties()
{
	if (m_contextsDirty || m_propertiesDirty)
	{
		DWORD user = GetNominalSessionOwner();
		if( user < XUSER_MAX_COUNT )
		{
			if (m_contextsDirty)
			{
				FOREACH( ContextIdValueMap, m_contexts, it )
				{
					DWORD context_id = it->first;
					DWORD context_value = it->second;
					// TODO: Is there any reason to use XUserSetContextEx so it can overlap?
					XUserSetContext( user, context_id, context_value );

					if( Global.ShowPort7Calls )
					{
						DebugChannel.Printf( "(port 7) - %0.2f - XUserSetContext()", Global.GetTime() );
					}
				}
				m_contextsDirty = false;
			}

			if (m_propertiesDirty)
			{
				FOREACH( ContextIdValueMap, m_properties, it )
				{
					DWORD property_id = it->first;
					DWORD property_value = it->second;
					// TODO: Is there any reason to use XUserSetContextEx so it can overlap?
//XXX					XUserSetProperty( user, property_id, sizeof(property_value), &property_value );

					if( Global.ShowPort7Calls )
					{
						DebugChannel.Printf( "(port 7) - %0.2f - XUserSetContext()", Global.GetTime() );
					}
				}
				m_propertiesDirty = false;
			}
		}
	}
}

//-----------------------------------------------------------------------------

void NetSession::HandlePacket( const HeartbeatAckPacket &packet, NetConnection* source )
{
	short id = packet.m_heartbeatId;
	std::map<short, float>::iterator it = s_heartbeats.find( id );
	if( it == s_heartbeats.end() )
	{
		ERROR( "Received a HeartbeatAck for a heartbeat we don't know about" );
	}
	else
	{
		float sent_time = it->second;
		float now = Global.GetTime();
		float ping = now - sent_time;
		s_heartbeats.erase( id );

		DebugNetworkPing( ping );
	}

	source->m_timeSinceHeartbeat = 0.0f;
}

//-----------------------------------------------------------------------------

void NetSession::HandlePacket( const SessionModifyPacket &packet )
{
	if (m_pendingSessionModify != NULL)
	{
		delete m_pendingSessionModify;
	}

	m_pendingSessionModify = new SessionModifyPacket(packet);
}

//-----------------------------------------------------------------------------

void NetSession::HandlePacket( const MigrateSessionPacket &packet )
{
	// Try to join the new session we were just told about
	XSESSION_INFO info;
	info.sessionID = packet.m_address.m_kid;
	info.hostAddress = packet.m_address.m_xna;
	info.keyExchangeKey = packet.m_keyExchangeKey;

	Migrate.Start( info );
}

void NetSession::HandlePacket( const DesignateSuccessorPacket &packet )
{
	ASSERT_MESSAGE( Network.IsServer() == false, "Server should not receive DesignateSuccessorPacket" );
	if( m_successor == NULL )
	{
		m_successor = new XSESSION_INFO();
	}

	m_successor->sessionID = packet.m_address.m_kid;
	m_successor->hostAddress = packet.m_address.m_xna;
	m_successor->keyExchangeKey = packet.m_keyExchangeKey;
}

//-----------------------------------------------------------------------------

void NetSession::HandlePacket( const class QosRequestPacket &packet )
{
	if( !IsServer() )
	{
		if( m_qosActiveQuery == NULL )
		{
			m_qosActiveQuery = new QosActiveQuery( packet.m_pingId, Network.GetXna(), packet.m_address.m_xna );

			UINT cxna = 1;
			const XNADDR *apxna[1] = { &packet.m_address.m_xna };
			const XNKID *apxnkid[1] = { &packet.m_address.m_kid };
			const XNKEY *apxnkey[1] = { &packet.m_keyExchangeKey.m_keyExchangeKey };
		/*
			HRESULT hr = XNetQosLookup( 1, apxna, apxnkid, apxnkey, 0, NULL, NULL, NumQosProbes, 0, 0, NULL, &m_qosActiveQuery->m_results );
			ASSERT( hr == S_OK );
		*/
		}
	}
	else
	{
		ERROR( "QosRequestPacket should not be sent to the server" );
	}
}

void NetSession::HandlePacket( const class QosResultsPacket &packet )
{
	if( IsServer() )
	{
		if( (m_qosActiveQuery != NULL) && (m_qosActiveQuery->m_index == packet.m_pingId) )
		{
			bool set = false;
			FOREACH(ConnectionList, m_connectList, it)
			{
				NetConnection* con = *it;
				XNADDR from_addr = con->GetAddress();
				if( memcmp(&from_addr, &m_qosActiveQuery->m_fromAddr, sizeof(XNADDR)) == 0 )
				{
					con->SetQosScore( m_qosActiveQuery->m_toAddr, packet.m_qosScore );
					set = true;
					break;
				}
			}

			if( set )
			{
				DebugChannel.Printf( "Qos result #%d = %d", (int)packet.m_pingId.ToByte(), (int)packet.m_qosScore );
			}
			else
			{
				DebugChannel.Printf( "Couldn't find connection from Qos result #%d!", (int)packet.m_pingId.ToByte() );
			}

			delete m_qosActiveQuery;
			m_qosActiveQuery = NULL;
		}
	}
	else
	{
		ERROR( "QosResultsPacket should not be sent to clients" );
	}
}

//-----------------------------------------------------------------------------

void NetSession::UpdateSessionModify()
{
	// Early out if there's no pending modify request
	if (m_pendingSessionModify == NULL)
	{
		return;
	}

	// Early out if we're still processing another session operation
	//if (XHasOverlappedIoCompleted(&m_sessionOverlap) == false)
	if( m_session->IsWaitingOnOverlap() )
	{
		return;
	}

	bool was_modified = false;

	// Don't try to modify session if one doesn't exist
	if( m_session->IsValid() )
	{
		// Ignore the server's flags and keep using ours (otherwise session tries to switch from client to host)
		XSESSION_LOCAL_DETAILS *details = GetDetails();
		if( details != NULL )
		{
			DWORD flags = details->dwFlags;
			DWORD public_slots = m_pendingSessionModify->m_publicSlots;
			DWORD private_slots = m_pendingSessionModify->m_privateSlots;

			// TODO: Do we ever need to update our flags from the server?
			HRESULT hr = m_session->Modify( flags, public_slots, private_slots );
			ASSERT( hr == ERROR_IO_PENDING );

			was_modified = true;
		}
	}

	if( was_modified )
	{
		// Clear pending session modify packet because it was either applied
		// or there is no session, which makes the modify irrelevant
		delete m_pendingSessionModify;
		m_pendingSessionModify = NULL;
	}
}

//-----------------------------------------------------------------------------

void NetSession::UpdatePendingJoinLeave()
{
	if (!m_pendingJoinSession.empty())
	{
		if (IsValid())
		{
			JoinLeaveStruct join_struct = m_pendingJoinSession.begin()->first;

			// If pid is not in the joined players list... try to join game
			if (m_joinedPlayers.find(join_struct) == m_joinedPlayers.end())
			{
				PlayerJoin( join_struct );
			}

			// If pid is in the joined players list... remove from pending list
			if (m_joinedPlayers.find(join_struct) != m_joinedPlayers.end())
			{
				m_pendingJoinSession.erase(join_struct);
			}
		}
		else
		{
			// If the session is no longer valid, clear the pending join list
			m_pendingJoinSession.clear();
		}
	}
	else if (!m_pendingLeaveSession.empty())
	{
		if (IsValid())
		{
			JoinLeaveStruct leave_struct = m_pendingLeaveSession.begin()->first;

			// If pid is in the joined players list... try to leave game
			if (m_joinedPlayers.find(leave_struct) != m_joinedPlayers.end())
			{
				PlayerLeave( leave_struct );
			}

			// If pid is not in the joined players list... remove from pending list
			if (m_joinedPlayers.find(leave_struct) == m_joinedPlayers.end())
			{
				m_pendingLeaveSession.erase(leave_struct);
			}
		}
		else
		{
			// If the session is no longer valid, clear the pending leave list
			m_pendingLeaveSession.clear();
		}
	}
}

//-----------------------------------------------------------------------------

void NetSession::UpdateLocal()
{
	switch( m_state )
	{
		case State::NONE:
		{
			if( m_initialized == false )
			{
				ASSERT( m_session->IsValid() == false );

				// TODO: Is there a better way to determine who the lobby owner is?
				//       Also, how should tutorial sessions be started?

				DWORD user = GetNominalSessionOwner();
				if( user < XUSER_MAX_COUNT )
				{
					bool okay = CreateSinglePlayerSession();
					if( okay && (m_session->GetStatus() == SessionStatus::Creating) )
					{
						m_state = State::CREATING_SESSION;
					}
				}
				else
				{
					ERROR( "Bad user index when trying to start a local game session" );
					m_state = State::JOINED;
				}
			}
			else
			{
				ERROR( "Why is m_initialized already set here?" );
			}
			break;
		}
		case State::CREATING_SESSION:
		{
			// nop...
			// Anything that's going to happen will happen in 
			// CreateSinglePlayerSessionCallback
			break;
		}
		
		case State::JOINED:
		{
			UpdateJoined();
			break;
		}
	}
}

//-----------------------------------------------------------------------------

void NetSession::SendSearchMsg()
{
	MSMSG::Search msg;
	msg.Nonce = m_session->GetNonce();
	int bytes = sizeof(msg);
	// Use persistent buffer for async
	memcpy_s(m_buffer, m_bufferSize, &msg, bytes);
	int res = m_broadcastSocket.Broadcast(m_buffer, bytes);
	if (res == SOCKET_ERROR)
	{
		HRESULT err = WSAGetLastError();
		Debug::Print("broadcast error = %d\n", err);
	}
	else
	{
		Debug::Print("MP broadcast LAN game search packet\n");
		ASSERT(bytes == res);
	}
}

//-----------------------------------------------------------------------------

void NetSession::RemoveConnection( const gsi_char * nick )
{
	FOREACH(ConnectionList, m_connectList, it)
	{
		NetConnection* con = *it;
		if ( con->mNickName.compare( (wchar_t*) nick ) == 0 )
		{
			m_connectList.erase( it );
			break;
		}
	}
}

//

NetConnection* NetSession::AddConnection( GT2Socket gsSock, GT2Connection gsConn, const gsi_char * nick )
{
	NetConnection * con = Network.NewConnection( gsSock, gsConn, nick );
	if ( con )
	{
		m_connectList.push_back( con );
	}

	return con;
}

//-----------------------------------------------------------------------------

NetConnection* NetSession::AddConnection(SOCKET tcpSock, SOCKET vdpSock, const XNADDR& xna)
{
	Debug::Print("AddConnection()\n");

	NetConnection* con = NULL;
	if (tcpSock != INVALID_SOCKET)
	{
		con = Network.FindConnection(xna);
		if (con == NULL)
		{
			con = new NetConnection(tcpSock, vdpSock, xna, m_sessionKid);
		}
		else
		{
			ERROR( "Trying to add connection that already exists?" );
			// PCI: short-circuit to prevent adding duplicate pointer to list!
			return con;
		}
	}

	if (con != NULL)
	{
		IN_ADDR inHost;
		HRESULT err = XNetXnAddrToInAddr(&xna, &m_sessionKid, &inHost);
		ASSERT(err == 0);

		sockaddr_in addr;
		ZeroMemory(&addr, sizeof(addr));
		addr.sin_family		= AF_INET;
		addr.sin_addr		= inHost;
		addr.sin_port		= htons(gGameTCPPort);
		con->BindTcp( addr );

		addr.sin_port = htons(PORT_VDP_VOICE);	// VDP uses the same address but a different port
		con->BindVdp( addr );

		m_connectList.push_back(con);
	}
	ASSERT(con != NULL);  // Todo: callers assume this returns a valid pointer?
	return con;
}

//-----------------------------------------------------------------------------

void NetSession::UpdateConnecting()
{
	ASSERT( m_state == State::CONNECTING );
//	ASSERT( m_connectingSocket.IsValid() );

	SocketState writable_state = ( mNegotiating ) ? SocketState::Pending : SocketState::Okay;//m_connectingSocket.GetWritableState();

	switch (writable_state)
	{
		case SocketState::Error:
		{
			Debug::Print("Connecting Failed\n");
			m_connectingSocket.Destroy();
			ZeroMemory( &m_tryJoinSessionInfo, sizeof(m_tryJoinSessionInfo) );
			m_state = State::SEARCH;
			break;
		}

		case SocketState::Pending:
			// TODO: time-out?
			//Debug::Print( "NetSession - Socket writable state pending\n" );
			break;

		case SocketState::Okay:
		{
			// Create vdp socket...
			NewVoiceSocket();

			//NetConnection* con = AddConnection(m_connectingSocket, m_voiceSocket, m_tryJoinSessionInfo.hostAddress);
			// Release ownership of socket now that NetConnection controls it
			//m_connectingSocket.ReleaseHandle();

			// Client's connection to Server
			//con->SetRole( NetConnection::Role::Server );
			// we must wait for socket to be writable
			//con->SetTask( NetConnection::Task::Connecting );
			// Note: connection's MachineId will be invalid until Joined

			m_state = State::CREATING_SESSION;

			// Create session for xbox live or system-link clients
			// TODO: put this in a better place
			if( SignIn.IsSignedInToLive( GetNominalSessionOwner() ) == false )
			{
				// Error if trying to join a Live game while not signed in to Live
				// (It's okay to join a sys-link game not attached to Live)
				if( m_mode == Mode::INTERNET )
				{
					ERROR( "User tried to join an xbox live game while not logged in to xbox live" );
				}
			}
			else if( m_role == Role::CLIENT && ((m_mode == Mode::INTERNET) || (m_mode == Mode::LAN)))
			{
				if( m_session->IsValid() )
				{
					ERROR( "Trying to join a new game but there's still an old session open" );
					m_session->Delete();
				}

				// Figure out if we should create a sys-link, live ranked or live unranked session
				DWORD create_flags = XSESSION_SYSTEM_LINK_CLIENT_FLAGS;
				if( m_mode == Mode::INTERNET )
				{
					if( Matchmaking.IsStarted() && Matchmaking.IsRanked() )
					{
						create_flags = XSESSION_LIVE_CLIENT_RANKED_FLAGS;
					}
					else
					{
						create_flags = XSESSION_LIVE_CLIENT_UNRANKED_FLAGS;
					}
				}

				ASSERT( m_session->IsWaitingOnOverlap() == false );

				DWORD owner = GetNominalSessionOwner();

				// Once we join, we'll ask the server for the real number of private and public slots
				DWORD num_public_slots = PlayerManager.MaxPlayers;
				DWORD num_private_slots = 0;

				Functor1<NetSession,HRESULT> callback(this,&NetSession::CreateClientSessionCallback);
				HRESULT hr = m_session->Create(
					create_flags,
					owner,
					num_public_slots,
					num_private_slots,
					m_tryJoinSessionInfo,
					callback);
				ASSERT( hr == ERROR_IO_PENDING );
				// TODO: Handle the case where create doesn't return io pending?
			/*XXX
				hr = XNetQosListen( &m_info.sessionID, NULL, 0, 0, XNET_QOS_LISTEN_ENABLE );
				ASSERT( hr == ERROR_SUCCESS );
			*/
				LicenseManager.AcknowledgeMultiplayerSessionJoin();
			}
			break;
		}
	}
}

//-----------------------------------------------------------------------------

void NetSession::UpdateJoined()
{
	ASSERT( m_state == State::JOINED || m_state == State::LISTEN );

	if( m_startSessionRequested )
	{
		if( !m_session->IsValid() ||
			m_session->GetStatus() == SessionStatus::Starting ||
			m_session->GetStatus() == SessionStatus::Started ||
			m_session->GetStatus() == SessionStatus::StartedAndBusy )
		{
			// If the session isn't valid or is already in one of the started
			// states, clear the start request flag
			m_startSessionRequested = false;
		}
		else
		{
			// Checking session for being in created state ensures we don't
			// try to start while in a mode we're not allowed to start from
			if( m_session->GetStatus() == SessionStatus::Created )
			{
				m_session->Start();
				m_startSessionRequested = false;
			}
			else
			{
				DebugChannel.Printf( "Session isn't in a good state for us to call start" );
			}
		}
	}
}

//-----------------------------------------------------------------------------

// Delay between broadcasts searching for games
DWORD ChirpTicks = 1500; // milliseconds = 1.5 seconds

void NetSession::UpdateSystemLinkServer()
{
	ASSERT( (m_mode == ModeEnum::LAN) && (m_role == RoleEnum::SERVER) );
	switch( m_state )
	{
		case State::NONE:
			if( m_initialized == false )
			{
				bool okay = CreateSystemLinkHostSession();
				if( okay && (m_session->GetStatus() == SessionStatus::Creating) )
				{
					m_state = State::CREATING_SESSION;
				}
			}
			else
			{
				// Session already created, go into listen mode
				m_state = State::LISTEN;
			}
			break;

		case State::CREATING_SESSION:
			// nop...
			// Everything that should happen here will happen in
			// CreateSystemLinkHostSessionCallback
			break;

		case State::LISTEN:
		{
		/*
			XNADDR xna;
			SOCKET tcpSocket = m_hostSocket.Accept(xna);
			if (tcpSocket != INVALID_SOCKET)
			{
				// If the session has started, don't allow new connections
				if (m_subState == State::STARTED)
				{
					closesocket(tcpSocket);
				}
				else
				{
				NetConnection* con = AddConnection( tcpSocket, m_voiceSocket, xna );
				// Server's connection to Client
				con->SetRole( NetConnection::Role::Client );
			}
			}
		*/
			SessionStatus status = m_session->GetStatus();
			if ( status == SessionStatus::Started || status == SessionStatus::StartedAndBusy )
			{
				if ( mHostSocket )
				{
				// NULL callback means stop listening
					gt2Listen( mHostSocket, NULL );
				}
				if ( mNNSocket )
				{
					gt2Listen( mNNSocket, NULL );
				}
			}

			MSMSG::ID msg = ReceiveUdp();
			// Respond to search requests if we don't have a session
			// or if our session is flagged as created
			//SessionStatus status = m_session->GetStatus();
			if( (status == SessionStatus::NotCreated) ||
				(status == SessionStatus::Created) ||
				(status == SessionStatus::CreatedAndBusy) )
			{
			if (msg == MSMSG::ID_Search)
			{
				Debug::Print("MP broadcast search message received!\n");
				MSMSG::Search* msg = (MSMSG::Search*)m_buffer;
				if (msg->Validate())
				{
					MSMSG::SearchReply reply;
					reply.Nonce = msg->Nonce;
					DWORD user = GetNominalSessionOwner();
					GetUserName((BYTE)user, reply.Name, countof(reply.Name));
					reply.SessionId = GetSessionId();
					reply.SessionKey = GetSessionKey();
					reply.HostAddr = Network.GetXna();
					int bytes = sizeof(reply);
					// Use persistent buffer for async
					memcpy_s(m_buffer, m_bufferSize, &reply, bytes);
					m_broadcastSocket.Broadcast(m_buffer,bytes);
					Debug::Print( "MP sent broadcast search reply\n" );
				}
				else
				{
					WARNING("Ignored invalid broadcast message.\n");
				}
			}
			else if (msg == MSMSG::ID_SearchReply)
			{
				// ignore reply from other servers (broadcast)
			}
			else if (msg != MSMSG::ID_Invalid) // Todo: empty vs. invalid?
			{
				// Ignore unknown messages
				Debug::Print("Unknown Server Msg = %d\n", msg);
			}

			}

			UpdateJoined();

			break;
		}
	}
}

//-----------------------------------------------------------------------------

void NetSession::ClientJoining()
{
	ASSERT( m_state == State::CREATING_SESSION && m_role == RoleEnum::CLIENT );

	// Wait for session to be created before moving on to joining state
	if( m_session->IsWaitingOnOverlap() == false )
	{
//		WARNING( "Session created, going to JOINING state now." );

		// Flush old world before joining a new game
		// Ex. accept an invite while playing a challenge
		World.Reset(); // delete all players and entities

		m_state = State::JOINING;
	}
	else
	{
		WARNING( "Waiting for session to be created." );
	}
}

//-----------------------------------------------------------------------------

void NetSession::UpdateSystemLinkClient()
{
	ASSERT( (m_mode == ModeEnum::LAN) && (m_role == RoleEnum::CLIENT) );
	switch( m_state )
	{
		case State::SEARCH:
		{
			if (TimePassed( ChirpTicks ))
			{
				SendSearchMsg();
			}

			MSMSG::ID msg = ReceiveUdp();
			if (msg == MSMSG::ID_SearchReply)
			{
				// message size already verified
				MSMSG::SearchReply* reply = (MSMSG::SearchReply*)m_buffer;
				if (reply->Validate(m_session->GetNonce())) // Is this a response to my search?
				{
					std::wstring wGameName( reply->Name );
					std::string gameName( wGameName.begin(), wGameName.end() );
					Debug::Print("MP received broadcast search reply - Game %s found.\n", gameName.c_str() );
					m_gameList.Add( reply->Name, reply->SessionId, reply->SessionKey, reply->HostAddr );
				}
			}
			else if (msg != MSMSG::ID_Invalid) // Todo: empty vs. invalid?
			{
				// Ignore unknown messages
				Debug::Print("Unknown Client Msg\n");
			}

			// Flush games that have not responded recently (gone away)
			m_gameList.Expire( 2*ChirpTicks );
			break;
		}

		case State::CONNECTING:
		{
			UpdateConnecting();
			break;
		}

		case State::CREATING_SESSION:
		{
			ClientJoining();
			break;
		}

		case State::JOINING:
		{
			NetConnection* con = GetServer();
			if (con != NULL)
			{
				switch (con->GetTask())
				{
				case NetConnection::Task::Connecting:
				case NetConnection::Task::Joining:
					// keep waiting
					break;
				case NetConnection::Task::Joined:
					m_state = State::JOINED;
					break;
				default:
					{
						// if JoinFailed doesn't return okay, we'll stay in this
						// state and try again next frame
						bool okay = JoinFailed();
						ASSERT_MESSAGE( okay || m_session->IsWaitingOnOverlap(), "The only reason JoinFailed should return false is if the session is waiting on an overlap" );
						break;
					}
				}
			}
			else
			{
			// THIS HAPPENS IN TIMER LOOP NOW
				// if JoinFailed doesn't return okay, we'll stay in this
				// state and try again next frame
				//bool okay = JoinFailed();
				//ASSERT_MESSAGE( okay || m_session->IsWaitingOnOverlap(), "The only reason JoinFailed should return false is if the session is waiting on an overlap" );
			}
			break;
		}

		case State::JOINED:
		{
			NetConnection* con = GetServer();
			if (con == NULL)
			{
				Debug::Print("Server abandoned sesion!\n");
				// Lost connection to the server...
				// Display a dialog telling the players what happened
				DisplayAlertDialog(
					XUSER_INDEX_ANY,
					NULL,
					AlertDialogStyle::OK,
					IDS_ALERT_LOST_CONNECTION_TO_SERVER);

				// Changing back to title mode will clean up session
				Global.ChangeGameMode( TitleMode::StaticClassId() );
				return;
			}

			UpdateJoined();
			break;
		}
	}
}

//-----------------------------------------------------------------------------

void NetSession::UpdateXboxLiveClient()
{
	switch( m_state )
	{
		case State::NONE:
			ASSERT( (m_session->IsValid() == false) && (m_initialized == false) );
			m_initialized = true;
			m_state = State::SEARCH;
			break;

		case State::SEARCH:
			break;

		case State::CONNECTING:
		{
			UpdateConnecting();
			break;
		}

		case State::CREATING_SESSION:
		{
			ClientJoining();
			break;
		}

		case State::JOINING:
		{
			NetConnection* con = GetServer();
			if (con != NULL)
			{
				switch (con->GetTask())
				{
				case NetConnection::Task::Connecting:
				case NetConnection::Task::Joining:
					// keep waiting
					break;
				case NetConnection::Task::Joined:
					m_state = State::JOINED;
					break;
				default:
					// if JoinFailed doesn't return okay, we'll stay in this
					// state and try again next frame
					bool okay = JoinFailed();
					ASSERT_MESSAGE( okay || m_session->IsWaitingOnOverlap(), "The only reason JoinFailed should return false is if the session is waiting on an overlap" );
					break;
				}
			}
			else
			{
				// if JoinFailed doesn't return okay, we'll stay in this
				// state and try again next frame
				//bool okay = JoinFailed();
				//ASSERT_MESSAGE( okay || m_session->IsWaitingOnOverlap(), "The only reason JoinFailed should return false is if the session is waiting on an overlap" );
			}
			break;
		}

		case State::JOINED:
			UpdateJoined();
			break;

		case State::FAILED:
			// Do nothing if we previously tried to create a session and failed
			break;
	}

	// Check status of any active Qos pings
	if( (m_qosActiveQuery != NULL) && (m_qosActiveQuery->m_results != NULL) )
	{
	/*
		XNQOS *results = m_qosActiveQuery->m_results;
		if( results->cxnqosPending == 0 )
		{
			int score = 0;
			if( results->cxnqos == 1 )
			{
				XNQOSINFO &info = results->axnqosinfo[0];
				if( (info.bFlags & XNET_XNQOSINFO_COMPLETE) == XNET_XNQOSINFO_COMPLETE )
				{
					if( (info.bFlags & XNET_XNQOSINFO_TARGET_CONTACTED) == XNET_XNQOSINFO_TARGET_CONTACTED )
					{
						int num_dropped = info.cProbesXmit - info.cProbesRecv;
						// 50 points for no dropped packets, -10 for each dropped. Min of 5 points just for connecting
						score = Math::Max( 50 - (num_dropped * 10), 5 );
						// 50 points for >= IdealUpBps.  Linear decrease down to 0 points for 0 bps
						score += Math::Min( (int)(50.0f * info.dwUpBitsPerSec / (float)IdealUpBps), 50 );
						// 50 points for >= IdealDnBps.  Linear decrease down to 0 points for 0 bps
						score += Math::Min( (int)(50.0f * info.dwDnBitsPerSec / (float)IdealDnBps), 50 );
						// 50 points for 0 ping.  Linear decrease down to 0 points for WorstPingMs
						score += Math::Max( (int)(50.0f * (WorstPingMs - info.wRttMedInMsecs) / (float)WorstPingMs), 0 );
						// 50 points for open nat, 20 points for moderate, none for closed
						switch( Network.GetNatType() )
						{
							case NatType::Open: score += QosOpenNatPoints; break;
							case NatType::Moderate: score += QosModerateNatPoints; break;
							case NatType::Strict: score += QosStrictNatPoints; break;
						}
						if( score > 250 )
						{
							ERROR( "Score should never be over 250" );
							score = 250;
						}
					}
				}
			}
			DebugChannel.Printf( "Qos result #%d = %d", m_qosActiveQuery->m_index, score );
			NetConnection *server = Network.GetServer();
			QosResultsPacket packet( m_qosActiveQuery->m_index, score );
			server->SendPacket( packet );

			delete m_qosActiveQuery;
			m_qosActiveQuery = NULL;
		}
	*/
	}
}

void NetSession::UpdateXboxLiveServer()
{
	switch( m_state )
	{
		case State::NONE:
			if( m_initialized == false )
			{
				// Create a new session if first time here
				bool okay = CreateGamespyHostSession( GS_INTERNET );
				if( okay )
				{
					ASSERT( m_session->GetStatus() == SessionStatus::Creating );
					m_state = State::CREATING_SESSION;
				}
				else
				{
					ERROR( "Failed to create a Live session" );
					m_state = State::FAILED;
				}
			}
			else
			{
				// Session has already been created, start listening
				m_state = State::LISTEN;
			}
			break;

		case State::CREATING_SESSION:
			// nop...
			// Anything that's going to happen will happen in 
			// CreateXboxLiveHostSessionCallback
			break;
/* XXX
					NewHostSocket();
					NewVoiceSocket();
					//XXX m_hostSocket.Listen();
					m_initialized = true;

					gt2Listen( mHostSocket, GSConnectAttemptCallback );
					Debug::Print( "GS server listening\n" );
*/
		case State::LISTEN:
			{
			/* connection happens in a gamespy callback

				XNADDR xna;
				SOCKET tcpSocket = m_hostSocket.Accept(xna);
				if (tcpSocket != INVALID_SOCKET)
				{
					// If the session has started, don't allow new connections
					SessionStatus status = m_session->GetStatus();
					if( (status == SessionStatus::Started) || (status == SessionStatus::StartedAndBusy) )
					{
						closesocket(tcpSocket);
					}
					else
					{
						NetConnection* con = AddConnection( tcpSocket, m_voiceSocket, xna );
						// Server's connection to Client
						con->SetRole( NetConnection::Role::Client );
					}
				}
			*/
				SessionStatus status = m_session->GetStatus();
				if ( status == SessionStatus::Started || status == SessionStatus::StartedAndBusy )
				{
					if ( mHostSocket )
					{
					// NULL callback means stop listening
						gt2Listen( mHostSocket, NULL );
					}
					if ( mNNSocket )
					{
						gt2Listen( mNNSocket, NULL );
					}
				}

				UpdateJoined();
			}
			break;
		case State::FAILED:
			// Do nothing if we previously tried to create a session and failed
			break;
	}

	// If there aren't any outstanding qos querries, check if any should be done
	if( m_qosActiveQuery == NULL )
	{
		static BYTE query_index = 0;

		// Check if there are any clients that should be doing Qos checks
		FOREACH( ConnectionList, m_connectList, it )
		{
			NetConnection *con_from = *it;
			XNADDR from_addr = con_from->GetAddress();
			XNADDR to_addr;
			ZeroMemory( &to_addr, sizeof(to_addr) );

			// Try to find a pair of clients that haven't done qos yet
			// Ignore qos from clients to server
			FOREACH( ConnectionList, m_connectList, it2 )
			{
				NetConnection *con_to = *it2;
				if( con_from != con_to )
				{
					to_addr = con_to->GetAddress();
					if( con_from->GetQosAge( to_addr ) > QosInfoRetirementAge )
					{
						m_qosActiveQuery = new QosActiveQuery( ++query_index, from_addr, to_addr );
						break;
					}
				}
			}

			// Check to see if we found a connection pair that hasn't been pinged yet
			if( m_qosActiveQuery != NULL )
			{
				con_from->SetQosScore( to_addr, 0 );	// Set Qos score to zero
				if( m_successor != NULL )
				{	// Reset who our successor is
					delete m_successor;
					m_successor = NULL;
				}

				XSESSION_INFO info;
				info.sessionID = m_session->GetInfo().sessionID;
				info.hostAddress = to_addr;
				info.keyExchangeKey = m_session->GetInfo().keyExchangeKey;
				QosRequestPacket packet( m_qosActiveQuery->m_index, &info );
				con_from->SendPacket( packet );
				break;
			}
		}

		// If we got all this way and didn't send out a new qos query, we
		// either have results from all of our clients or we don't have enough
		// clients to care about migration
		if( m_qosActiveQuery == NULL && (m_connectList.size() >= 2) && (m_successor == NULL) )
		{
			NetConnection *best = NULL;
			int best_score = 0;
			FOREACH( ConnectionList, m_connectList, it )
			{
				NetConnection *con = *it;
				int score = con->GetTotalQosScore();
				if( score > best_score )
				{
					best = con;
					best_score = score;
				}
			}
			m_successor = new XSESSION_INFO();
			m_successor->sessionID = m_session->GetInfo().sessionID;
			m_successor->hostAddress = best->GetAddress();
			m_successor->keyExchangeKey = m_session->GetInfo().keyExchangeKey;
			Router.DesignateSuccessor( m_successor );

			PlayerList players = best->GetPlayers();
			char name[64];
			wcstombs( name, players[0]->GetGamerTag(), sizeof(name) );
			DebugChannel.Printf( "Designating Successor (%s) with score (%d)", name, best_score );
		}
	}
	else
	{
		float elapsed = Global.GetTime() - m_qosActiveQuery->m_startTime;
		static const float QosTimeout = 15.0f;	// how long to wait for a response to a QosRequest
		if( elapsed > QosTimeout )
		{
			delete m_qosActiveQuery;
			m_qosActiveQuery = NULL;
		}
	}
}

//-----------------------------------------------------------------------------

char * NegotiateStateString[] = 
{
	"ns_initsent",
	"ns_initack",
	"ns_connectping",
	"ns_finished",
	"ns_canceled",
	"ns_reportsent",
	"ns_reportack"
};

void NetSession::GSListenOnHostSocket( void )
{
	if ( mHostSocket )
	{
		gt2Listen( mHostSocket, GSConnectAttemptCallback );
	}
}

//

void NetSession::GSNatNegotiateProgressCallback( NegotiateState state, void * userdata )
{
	Debug::Print( "MP nat negotation progress...%s\n", NegotiateStateString[state] );

	NetSession * ns = (NetSession*) userdata;

	switch ( state )
	{
	case ns_initack:
		ns->mGSNNAckTimer = 0.0f;		// start timeout counter
		break;
	case ns_connectping:
		ns->mGSNNAckTimer = -1.0f;		// we're making real progress, so stop timeout counter
		break;
	case ns_canceled:
		Debug::Print( "MP NN canceled\n" );
		ns->mGSNNGameSocket = NULL;
		ns->mGSNNCompleted = true;
		break;
	}
}

//

void NetSession::GSNatNegotiateCompletedCallback( NegotiateResult result, SOCKET gameSocket, struct sockaddr_in * remoteAddr, void * userdata )
{
	NetSession * ns = (NetSession *) userdata;

	switch ( result )
	{
	case nr_success:
		Debug::Print( "MP NAT negotiation successful.\n" );

		ns->mGSNNGameSocket = gameSocket;
		ns->mGSNNRemoteAddr = *remoteAddr;
		break;
	case nr_deadbeatpartner:
		Debug::Print( "MP NAT negotiation failed: deadbeat partner.\n" );
		ns->mGSNNGameSocket = INVALID_SOCKET;
		break;
	case nr_inittimeout:
		Debug::Print( "MP NAT negotiation failed: timeout.\n" );
		ns->mGSNNGameSocket = INVALID_SOCKET;
		break;
	case nr_unknownerror:
		Debug::Print( "MP NAT negotiation failed: unknown error.\n" );
		ns->mGSNNGameSocket = INVALID_SOCKET;
		break;
	}

	ns->mGSNNCompleted = true;
}

//

GT2Connection NetSession::GSConnect( GT2Socket socket, const char * remoteAddress, int port, const gsi_char * msg )
{
	GT2Connection result = NULL;

	GT2ConnectionCallbacks connectionCallbacks;
	memset( &connectionCallbacks, 0, sizeof( connectionCallbacks ) );
	connectionCallbacks.closed		= GSClosedCallback;
	connectionCallbacks.connected	= GSConnectedCallback;
	connectionCallbacks.ping		= GSPingCallback;
	connectionCallbacks.received	= GSReceivedCallback;

	char connectAddress[64];
	sprintf( connectAddress, "%s:%d", remoteAddress, port );

// no idea why, but sometime msg comes in as a NULL pointer...
	int msgLen = ( msg == NULL ) ? 0 : ( 2 * wcslen( (const wchar_t*) msg ) );

	gt2Connect( socket, &result, connectAddress, (const GT2Byte*) msg, msgLen, 0, &connectionCallbacks, GT2False );
	mGSConnectionWaitTime = 0.0f;
	mGSConnectAttemptSocket = socket;

	return result;
}

//

void NetSession::StartClientNN( SBServer server )
{
	unsigned int serverPublicAddr = SBServerGetPublicInetAddress( server );

	int serverQueryPort = SBServerGetPublicQueryPort( server );

	int cookie = Global.Random.Rand();
	peerSendNatNegotiateCookie( mPeer, serverPublicAddr, serverQueryPort, cookie );

	mGSNNCookie		= cookie;
	mGSNNGameSocket	= INVALID_SOCKET;
	mGSNNCompleted	= false;

	if ( 1 ) //mNNSocket == NULL )
	{
		gt2CreateSocket( &mNNSocket, NULL, 0, 0, GSSocketErrorCallback );
		gt2SetUnrecognizedMessageCallback( mNNSocket, GSUnrecognizedMessageCallback );
	}
	SOCKET sock = gt2GetSocketSOCKET( mNNSocket );
	NNBeginNegotiationWithSocket( sock, cookie, 1, GSNatNegotiateProgressCallback, GSNatNegotiateCompletedCallback, this );
	
	mNegotiating = true;
	mNNThinkTimer = 5.0f;
	mGSNNAckTimer = -1.0f;
}

//

void NetSession::StartServerNN( int cookie )
{
	mGSNNCookie		= cookie;
	mGSNNGameSocket = INVALID_SOCKET;
	mGSNNCompleted	= false;

	if ( 1 ) //mNNSocket == NULL )
	{
		gt2CreateSocket( &mNNSocket, NULL, 0, 0, GSSocketErrorCallback );
		gt2SetUnrecognizedMessageCallback( mNNSocket, GSUnrecognizedMessageCallback );
	}

	SOCKET sock = gt2GetSocketSOCKET( mNNSocket );
	NNBeginNegotiationWithSocket( sock, cookie, 0, GSNatNegotiateProgressCallback, GSNatNegotiateCompletedCallback, this );

	mNegotiating = true;

	mNNThinkTimer = 5.0f;
	mGSNNAckTimer = -1.0f;
}

//
// TODO: we need to continue to call NNThink() for 5 seconds after NAT negotiation completes.
//

GT2Bool NetSession::GSUnrecognizedMessageCallback( GT2Socket socket, unsigned int ip, unsigned short port, GT2Byte * message, int len )
{
	GT2Bool result = GT2False;

	if ( message && len >= NATNEG_MAGIC_LEN )
	{
		if ( memcmp( message, NNMagicData, NATNEG_MAGIC_LEN ) == 0 )
		{
			sockaddr_in addr;
			ZeroMemory(&addr, sizeof(addr));
			addr.sin_family			= AF_INET;
			addr.sin_addr.s_addr	= ip;
			addr.sin_port			= htons(port);

			NNProcessData( (char*) message, len, &addr );
			result = GT2True;
		}
	}

//

	return result;
}

//

void NetSession::TryGSJoin( SBServer server )
{
	bool hackForceNN = false;

	//peerJoinStagingRoom( mPeer, server, (const gsi_char*) L"", GSJoinRoomCallback, this, PEERFalse );
	m_state = State::JOINING;

// set up some thing for the connection

	const gsi_char * nick = peerGetNick( mPeer );

	int port = SBServerGetIntValue(server, (const gsi_char*) _T("hostport"), gGameTCPPort );

// create gamespy transport socket
	GT2Socket gsSocket;
	GT2Result r = gt2CreateSocket( &gsSocket, NULL, 0, 0, GSSocketErrorCallback );
	GT2Connection connection = NULL;

	Debug::Print( "MP client created socket.\n" );

// See if need to perform NAT negotiation:
	unsigned int serverPublicAddr = SBServerGetPublicInetAddress( server );
	unsigned int clientPublicAddr = peerGetPublicIP( mPeer );

	if ( !hackForceNN && SBServerHasPrivateAddress( server ) && ( serverPublicAddr == clientPublicAddr ) )
	{
	// we're behind the same NAT, use private address...
		Debug::Print( "MP client behind same firewall as server, attempting direct connection.\n" );

		char * addr = SBServerGetPrivateAddress( server );

		Debug::Print( "MP client attempting to connect to server %s:%d\n", addr, port );

		connection = GSConnect( gsSocket, addr, port, nick );

		Debug::Print( "    connection %X\n", connection );
	}
	else if ( !hackForceNN && !SBServerHasPrivateAddress( server ) && SBServerDirectConnect( server ) )
	{
		Debug::Print( "MP client - server has public address, attempting direct connection.\n" );

	// connect directly using server's public address
		char * addr = SBServerGetPublicAddress( server );

		Debug::Print( "MP client attempting to connect to server %s:%d\n", addr, port );

		connection = GSConnect( gsSocket, addr, port, nick );

		Debug::Print( "    connection %X\n", connection );
	}
	else
	{
		Debug::Print( "MP client - direct connection to server not possible, starting NAT negotiation.\n" );

		StartClientNN( server );

		m_state = State::CONNECTING;
	}
/*
	if ( connection )
	{
		Debug::Print( "MP client connection to server successful.\n" );

		NetConnection * con = AddConnection( gsSocket, connection, nick );
		con->SetRole( NetConnection::Role::Server );
		con->SetTask( NetConnection::Task::Connecting );

		gt2SetConnectionData( connection, con );

		//mXSessionLocalDetails.sessionInfo.hostAddress.ipAddress = SBServerGetPrivateInetAddress( server );
		//mXSessionLocalDetails.sessionInfo.hostAddress.port	= PORT_TCP_GAME;
		//mXSessionLocalDetails.sessionInfo.keyExchangeKey	= 0;
		//mXSessionLocalDetails.sessionInfo.sessionID			= 999;

		m_sessionReady = true;
	}
	else if ( !mNegotiating )
	{
		Debug::Print( "MP client connection failed.\n" );
	}
*/
}

bool NetSession::CanTryJoin()
{
	return !m_session->IsWaitingOnOverlap();
}

//-----------------------------------------------------------------------------

void NetSession::TryJoin( PXSESSION_INFO sessionInfo )
{
	ASSERT( sessionInfo != NULL );

	// Todo: verify item details match or is host enough?
	if( m_session->IsWaitingOnOverlap() )
	{
		ERROR( "Tried to join a multiplayer game before a previous overlapped call completed" );
		return;
	}

	// Ideally we would only manually register the session key in sys-link
	// games, but the order we do things when joining makes it where we need
	// to get the in_addr of the server before we create the session, and that
	// requires us to do this in Xbox LIVE games as well
	if (UseSession(sessionInfo->sessionID, sessionInfo->keyExchangeKey) == false)
	{
		// We can get here in sys-link games if the game we're trying to join
		// has already started.
		return;
	}

	//m_info = *sessionInfo;
	m_tryJoinSessionInfo = *sessionInfo;

	IN_ADDR inHost;
	HRESULT err = XNetXnAddrToInAddr(&m_tryJoinSessionInfo.hostAddress, &m_tryJoinSessionInfo.sessionID, &inHost);
	ASSERT(err == 0);

	sockaddr_in addr;
	ZeroMemory(&addr, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr = inHost;
	addr.sin_port = htons(gGameTCPPort);

	char * address = inet_ntoa( addr.sin_addr );
	char remoteAddress[32];
	sprintf( remoteAddress, "%s:%d", address, gGameTCPPort );


// create gamespy transport socket
	GT2Socket gsSocket;
	GT2Result r = gt2CreateSocket( &gsSocket, NULL, 0, 0, GSSocketErrorCallback );

	Debug::Print( "MP client created socket\n" );

	//TEMP HACK
	wchar_t nick[64];
	XUserGetName( 0, nick, 64 );

	Debug::Print( "MP client attempting connection to %s\n", address );
	GT2Connection connection = GSConnect( gsSocket, address, gGameTCPPort, (const gsi_char*) nick );

/*
	if ( connection )
	{
		Debug::Print( "MP client connection successful.\n" );

		NetConnection* con = AddConnection(gsSocket, connection, (const gsi_char*) nick);

		gt2SetConnectionData( connection, con );

		// Client's connection to Server
		con->SetRole( NetConnection::Role::Server );
		// we must wait for socket to be writable
		con->SetTask( NetConnection::Task::Connecting );

		m_state = State::CONNECTING;
	}
	else
	{
		Debug::Print( "MP client connection failed.\n" );
	}
*/
}

void NetSession::TryJoin( const NetGameList::Item* game )
{
	ASSERT(m_state == State::SEARCH);
	if (game != NULL)
	{
		NetGameList::Item* item = m_gameList.Find(game->m_hostAddr);
		if (item != NULL)
		{
			XSESSION_INFO session_info;
			session_info.sessionID = item->m_sessionId;
			session_info.hostAddress = item->m_hostAddr;
			session_info.keyExchangeKey = item->m_sessionKey;

			TryJoin( &session_info );
		}
	}
}


bool NetSession::JoinFailed()
{
	bool okay = false;

	mGSConnectAttemptSocket = NULL;

	if( m_session->IsWaitingOnOverlap() == false )
	{
		Debug::Print("JoinFailed\n");
		ASSERT(m_state == State::JOINING);
		// un-register session key
		DestroySessionKey();
		m_state = State::SEARCH;

		// The session has to be destroyed for SystemLink to successfully TryJoin() a second time
		// and it also works with Xbox Live matchmaking which calls Destroy() shortly after this.
		SessionDelete();

		Network.JoinFailedEvent.Send(); // Todo: reason? ( timed-out, game-full, etc. )
		okay = true;
	}
	else
	{
		WARNING( "Called JoinFailed while session is busy." );
	}

	return okay;
}

//-----------------------------------------------------------------------------

bool NetSession::IsValid()
{
	return m_session->IsValid();
}

bool NetSession::IsWaitingOnOverlap()
{
	return m_session->IsWaitingOnOverlap();
}

//-----------------------------------------------------------------------------

bool NetSession::IsJoined()
{
	// NetConnection is valid
	// We have sent JoinRequest
	// We received JoinGame response
	return m_state == State::JOINED;
	/*
	NetConnection* con = GetServer();
	if (con != NULL)
	{
		if (con->GetTask() == NetConnection::Task::Joined)
		{
			return true;
		}
	}
	return false;
	*/
}

bool NetSession::IsJoining()
{
	return m_state == State::JOINING;
/*
	NetConnection* con = GetServer();
	if (con != NULL)
	{
		if (con->GetTask() == NetConnection::Task::Joining)
		{
			return true;
		}
	}
	return false;
*/
}

bool NetSession::IsConnecting()
{
	return m_state == State::CONNECTING;
}

bool NetSession::IsCreatingSession()
{
	return m_state == State::CREATING_SESSION;
}

//-----------------------------------------------------------------------------

bool NetSession::HostLocalGame()
{
	SetMode(Mode::LOCAL, Role::SERVER);

	ClearContextsAndProperties();
	SetContext( X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
	SetContext( X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_SINGLE_PLAYER );
	return true;
}

bool NetSession::HostLiveGame()
{
	SetMode(Mode::INTERNET, Role::SERVER);

	if( Matchmaking.IsStarted() )
	{
		// Check if we're hosting a ranked or standard game
		DWORD game_type_context = Matchmaking.IsRanked() ? X_CONTEXT_GAME_TYPE_RANKED : X_CONTEXT_GAME_TYPE_STANDARD;

		ClearContextsAndProperties();
		SetContext( X_CONTEXT_GAME_TYPE, game_type_context );
		SetContext( X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_OFFICIAL_MATCH );
		SetContext( CONTEXT_NAT_TYPE, Matchmaking.GetNatContext() );

		// This property allows matchmaking to filter games based on game version
//XXX		SetProperty( PROPERTY_VERSION, GetVersionId() );

		DWORD match_type_context = Matchmaking.GetCurrentMatchTypeContext();
		if( match_type_context != INVALID_CONTEXT )
		{
			SetContext( CONTEXT_MATCH_TYPE, match_type_context );
		}
	}
	else
	{
		// We're not in matchmaking, so this must be a private match
		ClearContextsAndProperties();
		SetContext( X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
		SetContext( X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_PRIVATE_MATCH );
		SetContext( CONTEXT_NAT_TYPE, Matchmaking.GetNatContext() );
	}

	return true;
}

// You can pass parameters into this function for when we're going to join a
// Matchmaking session, but the matchmaking class hasn't been started yet.
// This is the case when migrating from a private match to a player match
bool NetSession::FindLiveGame( bool matchmaking, bool ranked )
{
	SetMode(Mode::INTERNET, Role::CLIENT);

	ClearContextsAndProperties();

	if( matchmaking )
	{
		// Check if we're looking for ranked or unranked matches
		DWORD game_type_context = ranked ? X_CONTEXT_GAME_TYPE_RANKED : X_CONTEXT_GAME_TYPE_STANDARD;
		SetContext( X_CONTEXT_GAME_TYPE, game_type_context );
		SetContext( X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_OFFICIAL_MATCH );
	}
	else
	{
		// We're not in matchmaking, so this must be a private match
		SetContext( X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
		SetContext( X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_PRIVATE_MATCH );
	}

	return true;
}

bool NetSession::FindLiveGame()
{
	bool matchmaking = Matchmaking.IsStarted();
	bool ranked = matchmaking && Matchmaking.IsRanked();
	return FindLiveGame(matchmaking, ranked);
}

bool NetSession::HostSystemLink()
{
/*
	DWORD stat = XNetGetEthernetLinkStatus();
	if ((stat & XNET_ETHERNET_LINK_ACTIVE) == 0)
	{
		// Todo: dialog to inform user that ethernet cable is un-plugged?
		return false;
	}
*/
	SetMode( Mode::LAN, Role::SERVER );
	// SetMode initializes m_state to State::NONE and m_initialized to false

	ClearContextsAndProperties();
	SetContext( X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
	SetContext( X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_SYSTEM_LINK );
	SetContext( CONTEXT_NAT_TYPE, Matchmaking.GetNatContext() );

	// Todo: create this socket during initialize and assume it is valid?
	NewBroadcastSocket();
	ASSERT( m_broadcastSocket.IsValid() );
	CreateSessionKey();
	NewHostSocket();
	NewVoiceSocket();
	//m_hostSocket.Listen();

	gt2Listen( mHostSocket, GSConnectAttemptCallback );
	Debug::Print( "MP server listening\n" );

	return true;
}

bool NetSession::FindSystemLink()
{
/*
	DWORD stat = XNetGetEthernetLinkStatus();
	if ((stat & XNET_ETHERNET_LINK_ACTIVE) == 0)
	{
		// Todo: dialog to inform user that ethernet cable is un-plugged?
		return false;
	}
*/
	SetMode( Mode::LAN, Role::CLIENT );
	m_state = State::SEARCH;

	ClearContextsAndProperties();
	SetContext( X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
	SetContext( X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_SYSTEM_LINK );

	// Todo: create this socket during initialize and assume it is valid?
	NewBroadcastSocket();
	ASSERT(m_broadcastSocket.IsValid());

	// Todo: should we pick a new nonce to ignore old responses? (unlikely and harmless)

	return true;
}

//-----------------------------------------------------------------------------

void NetSession::PlayerJoin( Player *player )
{
	ASSERT( player != NULL );
	if( (player == NULL) || player->IsAi() )
	{
		return;
	}

	JoinLeaveStruct join_struct( player );
	PlayerJoin( join_struct );
}

void NetSession::PlayerLeave( Player *player )
{
	ASSERT( player != NULL );
	if( (player == NULL) || player->IsAi() )
	{
		return;
	}

	JoinLeaveStruct leave_struct( player );
	PlayerLeave( leave_struct );
}

void NetSession::PlayerJoin( JoinLeaveStruct joinStruct )
{
	// Early out if we're in the middle of a session overlap operation
	// but remember that we need to add this player
	if( m_session->IsWaitingOnOverlap() )
	{
		m_pendingJoinSession[joinStruct] = joinStruct;
		return;
	}

	// Early out if the player has already been added
	if (m_joinedPlayers.find(joinStruct) != m_joinedPlayers.end())
	{
		//WARNING( "PlayerJoin called on an already joined player" );
		return;
	}

	HRESULT hr;

	// Add player to the session if one exists
	if( m_session->IsValid() == false )
	{
		DWORD owner = GetNominalSessionOwner();
		if( SignIn.IsSignedInToLive(owner) )
		{
			// This can happen if we log into live after a game has started
			//WARNING( "We're signed in to live, but there's not a valid session!" );
		}
	}
	else
	{
		if( joinStruct.is_local )
		{
			ASSERT( joinStruct.local_controller < XUSER_MAX_COUNT );
			DWORD userList[1] = { joinStruct.local_controller };
			if( SignIn.IsSignedInToLive(userList[0]) )
			{
				BOOL privList[1] = { FALSE };
				hr = m_session->JoinLocal( 1, userList, privList );
				if (hr!=S_OK)
				{
					//###stefan $REVIEW this can happen legitimately in some cases (ie, signed in player moved across controllers)
					// we used to ASSERT() here but we need to handle gracefully (game now recovers from this fine)
					WARNING("XSessionJoinLocal() failed with 0x%08lX", hr);
				}
				LicenseManager.AcknowledgeMultiplayerSessionJoin();
			}
			else
			{
				ASSERT_MESSAGE( IsLive() == false, "Failed to add a local player to an xbox live session" );
			}
		}
		else if( IsLive() )	// Only add remote Human players if it's a live game
		{
			XUID userList[1] = { joinStruct.remote_xuid };
			BOOL privList[1] = { FALSE };
			hr = m_session->JoinRemote( 1, userList, privList );
			if( hr != S_OK )
			{
#ifndef RETAIL_BUILD
				Player *player = PlayerManager.FindPlayer( joinStruct.remote_xuid );
				const WCHAR *w_name = player ? player->GetGamerTag() : L"<unknown>";
				char name[64];
				wcstombs( name, w_name, countof(name) );
				ERROR( "Bug: 884\nPlease enter specific repro steps in BugDB\nXSessionJoinRemote failed to add player %s", name );
#endif
			}
			LicenseManager.AcknowledgeMultiplayerSessionJoin();
		}
	}

	m_joinedPlayers[joinStruct] = joinStruct;

	if ( IsServer() && m_state != State::NONE && m_mode == Mode::INTERNET )
	{
		qr2_send_statechanged( NULL );
	}
}

void NetSession::PlayerLeave( JoinLeaveStruct leaveStruct )
{
	// Early out if we're in the middle of a session overlap operation
	// but remember that we need to remove this player
	if( m_session->IsWaitingOnOverlap() )
	{
		m_pendingLeaveSession[leaveStruct] = leaveStruct;
		return;
	}

	// Early out if the player has already been removed
	if (m_joinedPlayers.find(leaveStruct) == m_joinedPlayers.end())
	{
		return;
	}

	HRESULT hr;

	// Remove player from the session if one exists
	//if( m_handle == INVALID_HANDLE_VALUE )
	if( m_session->IsValid() == false )
	{
		DWORD owner = GetNominalSessionOwner();
		if( SignIn.IsSignedInToLive(owner) )
		{
			// This can happen if we log into live after a game has started
			//WARNING( "We're signed in to live, but there's not a valid session!" );
		}
	}
	else
	{
		if( leaveStruct.is_local )
		{
			DWORD userList[1] = { leaveStruct.local_controller };
			hr = m_session->LeaveLocal( 1, userList );
			if (hr!=ERROR_SUCCESS)
			{
				//WARNING("XSessionLeaveLocal() failed with hr= 0x%08lX (might have changed signed-in account?)", hr);
			}
		}
		else if( IsLive() )	// Remove remote Human players if it's a live game
		{
			XUID userList[1] = { leaveStruct.remote_xuid };
			hr = m_session->LeaveRemote( 1, userList );
			ASSERT( hr == S_OK );
		}
	}

	m_joinedPlayers.erase(leaveStruct);

	if ( IsServer() && m_state != State::NONE && m_mode == Mode::INTERNET )
	{
		qr2_send_statechanged( NULL );
	}
}
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
//
// GAMESPY CALLBACKS
//
//-----------------------------------------------------------------------------

void NetSession::GSDisconnectedCallback( PEER peer, const gsi_char * reason, void * param )
{
	NetSession * ns = (NetSession *) param;
	if ( ns )
	{
	}
}

void NetSession::GSRoomMessageCallback(	PEER peer, RoomType roomType, const gsi_char * nick, const gsi_char * message, MessageType messageType, void * param )
{
#if VERBOSE
	OutputDebugString(buffer);
	OutputDebugString("\n");
#endif

	//dlg->m_chatList.SetCurSel(index);
	//dlg->m_chatList.SetCurSel(-1);

	GSI_UNUSED(param);
	GSI_UNUSED(peer);
}


void NetSession::GSRoomUTMCallback( PEER peer, RoomType roomType, const gsi_char * nick, const gsi_char * command, const gsi_char * parameters, PEERBool authenticated, void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	_stprintf(buffer, _T(" UTM %s| %s | %s | %s | %s\n"),
		authenticated?"(authenticated) ":"",
		RoomToString(roomType),
		nick,
		command,
		parameters);
	OutputDebugString(buffer);
#endif
	
	GSI_UNUSED(param);
	GSI_UNUSED(authenticated);
	GSI_UNUSED(parameters);
	GSI_UNUSED(command);
	GSI_UNUSED(nick);
	GSI_UNUSED(roomType);
	GSI_UNUSED(peer);
}

void NetSession::GSRoomNameChangedCallback(	PEER peer, RoomType roomType, void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	_stprintf(buffer, _T(" NAME | %s | %s\n"),
		RoomToString(roomType),
		peerGetRoomName(peer, roomType));

	OutputDebugString(buffer);
#endif

	GSI_UNUSED(param);
	GSI_UNUSED(peer);
	GSI_UNUSED(roomType);
}


void NetSession::GSRoomModeChangedCallback( PEER peer, RoomType roomType, CHATChannelMode * mode, void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	_stprintf(buffer, _T(" MODE | %s | %s\n"),
		RoomToString(roomType),
		ModeToString(mode));

	OutputDebugString(buffer);
#endif

	GSI_UNUSED(param);
	GSI_UNUSED(mode);
	GSI_UNUSED(roomType);
	GSI_UNUSED(peer);
}

void NetSession::GSPlayerMessageCallback( PEER peer, const gsi_char * nick,	const gsi_char * message, MessageType messageType, void * param )
{
	gsi_char buffer[2048];

#if VERBOSE
	OutputDebugString(buffer);
	OutputDebugString("\n");
#endif

//	dlg->m_chatList.SetCurSel(index);
//	dlg->m_chatList.SetCurSel(-1);

	GSI_UNUSED(param);
	GSI_UNUSED(peer);
}

void NetSession::GSPlayerUTMCallback( PEER peer, const gsi_char * nick, const gsi_char * command, const gsi_char * parameters, PEERBool authenticated, void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	_stprintf(buffer, _T(" UTM %s| %s | %s | %s\n"),
		authenticated?"(authenticated) ":"",
		nick,
		command,
		parameters);
	OutputDebugString(buffer);
#endif

	GSI_UNUSED(param);
	GSI_UNUSED(authenticated);
	GSI_UNUSED(parameters);
	GSI_UNUSED(command);
	GSI_UNUSED(nick);
	GSI_UNUSED(peer);
}

void NetSession::GSReadyChangedCallback( PEER peer, const gsi_char * nick, PEERBool ready, void * param )
{

	GSI_UNUSED(param);
	GSI_UNUSED(peer);
}

void NetSession::GSGameStartedCallback(	PEER peer, SBServer server, const gsi_char * message, void * param )
{
/*
	gsi_char buffer[256];
	_stprintf(buffer, _T("The game is starting: %s:%d %s"),
		SBServerGetPublicAddress(server), SBServerGetIntValue(server, _T("hostport"), 0), message);
	OutputDebugString( buffer );
*/
	NetSession * ns = (NetSession *) param;

	GSI_UNUSED(param);
	GSI_UNUSED(peer);
}

void NetSession::GSPlayerJoinedCallback( PEER peer, RoomType roomType, const gsi_char * nick, void * param )
{
	//dlg->FillPlayerList(roomType);

	if ( roomType == StagingRoom )
	{
	// client creates socket connection when joining...
	/*
		NetSession * ns = (NetSession *) param;

		//NetConnection* con = ns->AddConnection( tcpSocket, m_voiceSocket, xna );
		NetConnection * con = ns->AddConnection( nick );
		// Server's connection to Client
		con->SetRole( NetConnection::Role::Client );
	*/
	}

	GSI_UNUSED(param);
	GSI_UNUSED(nick);
	GSI_UNUSED(peer);
}

//

NetConnection * NetSession::FindConnectionByNickname( const gsi_char * nick )
{
	NetConnection * result = NULL;

	ConnectionList::iterator it = m_connectList.begin();
	for ( ; it != m_connectList.end(); ++it )
	{
		NetConnection * con = *it;
		if ( con->GetNickName().compare( (const wchar_t*) nick ) == 0 )
		{
			result = con;
			break;
		}
	}

	return result;
}

//
void NetSession::GSPlayerLeftCallback( PEER peer, RoomType roomType, const gsi_char * nick, const gsi_char * reason, void * param )
{
// TODO: need to remove player, not just connection...
// SEE NetworkClass::Handle( LeaveGamePacket )

	NetSession * ns = (NetSession *) param;

	NetConnection * con = ns->FindConnectionByNickname( nick );
	if ( con )
	{
		PlayerList plist = con->GetPlayers();
		PlayerList::iterator it = plist.begin();
		for ( ; it != plist.end(); ++it )
		{
			Player * p = *it;
			con->RemovePlayer( p->GetPlayerId() );
		}

		con->SendMessage(NetMessage::Disconnect);
		//con->Destroy();
		con->SetDead();

		for ( it = plist.begin(); it != plist.end(); ++it )
		{
			Player * p = *it;
			PlayerManager.RemovePlayer( p );
		}

	}

	GSI_UNUSED(param);
	GSI_UNUSED(reason);
	GSI_UNUSED(nick);
	GSI_UNUSED(peer);
}

void NetSession::GSKickedCallback( PEER peer, RoomType roomType, const gsi_char * nick, const gsi_char * reason, void * param )
{
/*
	char buffer[1024];
	sprintf( buffer, _T("Kicked from %s by %s: \"%s\""), RoomToString(roomType), nick, reason);
	//dlg->MessageBox(str);
	OutputDebugString( buffer );
//	ClearPlayersList(m_players(roomType));
*/
	GSI_UNUSED(param);
	GSI_UNUSED(peer);
}

void NetSession::GSNewPlayerListCallback( PEER peer, RoomType roomType, void * param )
{
	//dlg->FillPlayerList(roomType);

	GSI_UNUSED(param);
	GSI_UNUSED(peer);
}

void NetSession::GSPlayerChangedNickCallback( PEER peer, RoomType roomType, const gsi_char * oldNick, const gsi_char * newNick,	void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	_stprintf(buffer, _T(" NICK | %s | %s\n"), oldNick, newNick);
	OutputDebugString(buffer);
#endif

	// Update the player list for this room.
	////////////////////////////////////////
//	dlg->FillPlayerList(roomType);

	GSI_UNUSED(param);
	GSI_UNUSED(newNick);
	GSI_UNUSED(oldNick);
	GSI_UNUSED(peer);
}

void NetSession::GSPlayerInfoCallback( PEER peer, RoomType roomType, const gsi_char * nick,	unsigned int IP, int profileID,	void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	IN_ADDR addr;
	addr.s_addr = IP;
	_stprintf(buffer, _T(" INFO | %s | %s | %s | %d\n"), RoomToString(roomType), nick?nick:"(END)", inet_ntoa(addr), profileID);
	OutputDebugString(buffer);
#endif

	GSI_UNUSED(param);
	GSI_UNUSED(profileID);
	GSI_UNUSED(IP);
	GSI_UNUSED(nick);
	GSI_UNUSED(roomType);
	GSI_UNUSED(peer);
}

static void FlagsToString
(
	int flags,
	std::string & str
)
{
	if(!flags)
	{
		str = "(none)";
		return;
	}

	str = "";

	if(flags & PEER_FLAG_STAGING)
		str += "staging+";
	if(flags & PEER_FLAG_READY)
		str += "ready+";
	if(flags & PEER_FLAG_PLAYING)
		str += "playing+";
	if(flags & PEER_FLAG_AWAY)
		str += "away+";
	if(flags & PEER_FLAG_HOST)
		str += "host+";
	if(flags & PEER_FLAG_OP)
		str += "op+";
	if(flags & PEER_FLAG_VOICE)
		str += "voice+";

	if(!str.empty())
		str.erase(str.length() - 1);
}

void NetSession::GSPlayerFlagsChangedCallback( 	PEER peer,	RoomType roomType, const gsi_char * nick, int oldFlags, int newFlags, void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	std::string strOldFlags;
	std::string strNewFlags;

	FlagsToString(oldFlags, strOldFlags);
	FlagsToString(newFlags, strNewFlags);

	_stprintf(buffer, _T(" FLAGS | %s | %s | %s=>%s\n"), RoomToString(roomType), nick, strOldFlags, strNewFlags);
	OutputDebugString(buffer);
#endif

	// If the host flag changed, refresh the room.
	//////////////////////////////////////////////
	if((oldFlags ^ newFlags) & PEER_FLAG_HOST)
	{
//		dlg->FillPlayerList(roomType);
	}

	GSI_UNUSED(param);
	GSI_UNUSED(nick);
	GSI_UNUSED(peer);
}

void NetSession::GSPingCallback( PEER peer, const gsi_char * nick, int ping, void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	_stprintf(buffer, _T(" PING | %s | %d\n"), nick, ping);
	OutputDebugString(buffer);
#endif

	GSI_UNUSED(param);
	GSI_UNUSED(ping);
	GSI_UNUSED(nick);
	GSI_UNUSED(peer);
}

void NetSession::GSCrossPingCallback( PEER peer, const gsi_char * nick1, const gsi_char * nick2, int crossPing,	void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	_stprintf(buffer, _T("XPING | %s<->%s | %d\n"), nick1, nick2, crossPing);
	OutputDebugString(buffer);
#endif

	GSI_UNUSED(param);
	GSI_UNUSED(crossPing);
	GSI_UNUSED(nick2);
	GSI_UNUSED(nick1);
	GSI_UNUSED(peer);
}

void NetSession::GSGlobalKeyChangedCallback( PEER peer,	const gsi_char * nick, const gsi_char * key, const gsi_char * value, void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	_stprintf(buffer, _T("KEY | %s | %s = %s\n"), nick, key, value);
	OutputDebugString(buffer);
#endif

	GSI_UNUSED(param);
	GSI_UNUSED(value);
	GSI_UNUSED(key);
	GSI_UNUSED(nick);
	GSI_UNUSED(peer);
}

void NetSession::GSRoomKeyChangedCallback( PEER peer, RoomType roomType, const gsi_char * nick, const gsi_char * key, const gsi_char * value, void * param )
{
#if VERBOSE
	gsi_char buffer[256];
	_stprintf(buffer, _T("KEY | %s | %s | %s = %s\n"), nick, RoomToString(roomType), key, value);
	OutputDebugString(buffer);
#endif

	GSI_UNUSED(param);
	GSI_UNUSED(value);
	GSI_UNUSED(key);
	GSI_UNUSED(nick);
	GSI_UNUSED(roomType);
	GSI_UNUSED(peer);
}

//#define GAMESPY_CLOSED_BETA
#if defined(GAMESPY_CLOSED_BETA)
unsigned int gGameVersion = 0x01111111;
#elif defined(GAMESPY_OPEN_BETA)
unsigned int gGameVersion = 0x02222222;
#else
unsigned int gGameVersion = 0x03333333;
#endif

void NetSession::GSQRServerKeyCallback( PEER peer, int key, qr2_buffer_t buffer, void * param )
{
#if VERBOSE
	gsi_char verbose[256];
	_stprintf(verbose, "QR_SERVER_KEY | %d\n", key);
	OutputDebugString(verbose);
#endif

	NetSession * ns = (NetSession*) param;
	if ( ns )
	{
		switch(key)
		{
		case GAMEVER_KEY:
			qr2_buffer_add_int( buffer, gGameVersion );
			break;
		case HOSTNAME_KEY:
			qr2_buffer_add(buffer, (const gsi_char*) ns->mGSGameName.c_str() );
			break;
		case NUMPLAYERS_KEY:
			if ( Matchmaking.IsStarted() )
			{
				qr2_buffer_add_int(buffer, Matchmaking.GetNumPlayersToHost() );
			}
			else
			{
			// don't know yet...
				qr2_buffer_add_int(buffer, -1 );
			}
			break;
		case MAXPLAYERS_KEY:
			qr2_buffer_add_int(buffer, 4);
			break;
		case GAMEMODE_KEY:
			if ( ( Matchmaking.GetStatus() != MatchmakingStatus::HostingGame ) && !Matchmaking.IsGameFull() )
			{
				qr2_buffer_add_int(buffer, 1);
			}
			else
			{
				qr2_buffer_add_int(buffer, 0);
			}
			break;
		case HOSTPORT_KEY:
			qr2_buffer_add_int(buffer, gGameTCPPort);
			break;
		case GAMETYPE_KEY:
			qr2_buffer_add_int(buffer, Matchmaking.GetHostedMatchType() );
			break;
		case LOBBY_PRIVACY_KEY:
			qr2_buffer_add_int( buffer, (int) ns->m_access );
			break;
		case HOST_PROFILE_KEY:
			qr2_buffer_add_int( buffer, (int) Network.GetGamespyProfile() );
			break;
		default:
			qr2_buffer_add(buffer, (const gsi_char*) _T(""));
			break;
		}
	}

	GSI_UNUSED(peer);
}

void NetSession::GSQRPlayerKeyCallback( PEER peer, int key, int index, qr2_buffer_t buffer, void * param )
{
#if VERBOSE
	gsi_char verbose[256];
	_stprintf(verbose, "QR_PLAYER_KEY | %d | %d\n", key, index);
	OutputDebugString(verbose);
#endif

	switch(key)
	{
	case PLAYER__KEY:
		qr2_buffer_add(buffer, (const gsi_char*) _T("Johnny McJohnson"));
		break;
	case PING__KEY:
		qr2_buffer_add_int(buffer, 17);
		break;
	default:
		qr2_buffer_add(buffer, (const gsi_char*) _T(""));
		break;
	}

	GSI_UNUSED(param);
	GSI_UNUSED(index);
	GSI_UNUSED(peer);
}

void NetSession::GSQRTeamKeyCallback( PEER peer, int key, int index, qr2_buffer_t buffer, void * param )
{
#if VERBOSE
	gsi_char verbose[256];
	_stprintf(verbose, "QR_TEAM_KEY | %d | %d\n", key, index);
	OutputDebugString(verbose);
#endif

	// we don't report teams, so this shouldn't get called
	qr2_buffer_add(buffer, (const gsi_char*) _T(""));

	GSI_UNUSED(param);
	GSI_UNUSED(key);
	GSI_UNUSED(index);
	GSI_UNUSED(peer);
}

void NetSession::GSQRKeyListCallback( PEER peer, qr2_key_type type,	qr2_keybuffer_t keyBuffer, void * param )
{
#if VERBOSE
	gsi_char verbose[256];
	_stprintf(verbose, "QR_KEY_LIST | %s\n", KeyTypeToString(type));
	OutputDebugString(verbose);
#endif

	// register the keys we use
	switch(type)
	{
	case key_server:
		if(!peerIsAutoMatching(peer))
		{
			qr2_keybuffer_add(keyBuffer, GAMEVER_KEY );			
			qr2_keybuffer_add(keyBuffer, HOSTNAME_KEY );
			qr2_keybuffer_add(keyBuffer, HOSTPORT_KEY );
			qr2_keybuffer_add(keyBuffer, MAPNAME_KEY );
			qr2_keybuffer_add(keyBuffer, GAMETYPE_KEY );
			qr2_keybuffer_add(keyBuffer, GAMEMODE_KEY );
			qr2_keybuffer_add(keyBuffer, NUMPLAYERS_KEY );
			qr2_keybuffer_add(keyBuffer, MAXPLAYERS_KEY );
			qr2_keybuffer_add(keyBuffer, HOST_PROFILE_KEY );
			qr2_keybuffer_add(keyBuffer, LOBBY_PRIVACY_KEY );
		}
		break;
	case key_player:
		// no custom player keys
		break;
	case key_team:
		// no custom team keys
		break;
	}

	GSI_UNUSED(param);
}

int NetSession::GSQRCountCallback( PEER peer, qr2_key_type type, void * param )
{
#if VERBOSE
	gsi_char verbose[256];
	_stprintf(verbose, "QR_COUNT | %s\n", KeyTypeToString(type));
	OutputDebugString(verbose);
#endif

	if(type == key_player)
		return 1;
	else if(type == key_team)
		return 0;

	return 0;

	GSI_UNUSED(param);
	GSI_UNUSED(peer);
}

void NetSession::GSQRAddErrorCallback( PEER peer, qr2_error_t error, gsi_char * errorString, void * param )
{
#if VERBOSE
	gsi_char verbose[256];
	_stprintf(verbose, "QR_ADD_ERROR | %s | %s\n", ErrorTypeToString(error), errorString);
	OutputDebugString(verbose);
#endif
/*
	CString str;
	str.Format(_T("Reporting error: %s (%s)"), ErrorTypeToString(error), errorString);
	dlg->MessageBox(str);
*/
	GSI_UNUSED(param);
	GSI_UNUSED(peer);
}

void NetSession::GSQRNatNegotiateCallback( PEER peer, int cookie, void * param )
{
#if VERBOSE
	gsi_char verbose[256];
	_stprintf(verbose, _T("QR_NAT_NEGOTIATE | 0x%08X\n"), cookie);
	OutputDebugString(verbose);
#endif

// make sure we're in a valid mode to start negotiating - LISTEN mode
	NetSession * ns = (NetSession *) param;
	if ( ns && ns->m_state == State::LISTEN )
	{
		if ( ns->mNegotiating )
		{
			Debug::Print( "MP server received NAT negotation request, queueing.\n" );

		// serialize NN requests
			ns->mNNPendingCookies.push_back( cookie );
		}
		else
		{
			Debug::Print( "MP server received NAT negotiation request, starting negotiation.\n" );
			ns->StartServerNN( cookie );
		}
	}

	GSI_UNUSED(param);
	GSI_UNUSED(peer);
}

void NetSession::GSQRPublicAddressCallback( PEER peer, unsigned int ip, unsigned short port, void * param )
{
#if VERBOSE
	gsi_char verbose[256];
	struct in_addr addr;
	addr.s_addr = ip;
	_stprintf(verbose, _T("QR_PUBLIC_ADDRESS | %s:%d\n"), inet_ntoa(addr), port);
	OutputDebugString(verbose);
#endif

	GSI_UNUSED(param);
	GSI_UNUSED(port);
	GSI_UNUSED(ip);
	GSI_UNUSED(peer);
}

//

void NetSession::GSNickErrorCallback( PEER peer, int type, const gsi_char * nick, int numSuggestedNicks, const gsi_char ** suggestedNicks, void * param )
{
	NetSession * ns = (NetSession *) param;
	if ( ns )
	{
		ns->mGSNickError = true;
	}
}

//

void NetSession::GSConnectCallback(	PEER peer, PEERBool success, int failureReason, void * param )
{
	NetSession * ns = (NetSession *) param;
	if ( ns )
	{
		if ( success )
		{
			ns->mGSPeerConnected = true;
		}
	}
}

//

void NetSession::GSJoinRoomCallback( PEER peer, PEERBool success, PEERJoinResult result, RoomType roomType, void * param )
{
	if ( success && ( roomType == StagingRoom ) )
	{
		NetSession * ns = (NetSession *) param;
		ns->m_state = State::JOINED;

	}
}

//

PEER NetSession::GetGSPeerByUser( BYTE user_index )
{
	if ( mPeer == NULL )
	{
	// TODO: obfuscate these
		const gsi_char * gameTitle = (const gsi_char*) L"plunderpc";
		const gsi_char * secretKey = (const gsi_char*) L"NmLqNN";

		GSIStartAvailableCheck( gameTitle );
		GSIACResult acResult;
		do
		{
			acResult = GSIAvailableCheckThink();
		
		} while ( acResult == GSIACWaiting );

		if ( acResult == GSIACUnavailable )
		{
		// TODO: inform player, go back to appropriate menu
		}
		else if ( acResult == GSIACTemporarilyUnavailable )
		{
		// TODO: inform player, go back to appropriate menu
		}
		else
		{
			PEERCallbacks callbacks;
			memset(&callbacks, 0, sizeof(PEERCallbacks));
			callbacks.disconnected				= GSDisconnectedCallback;
			callbacks.readyChanged				= GSReadyChangedCallback;
			callbacks.roomMessage				= GSRoomMessageCallback;
			callbacks.roomUTM					= GSRoomUTMCallback;
			callbacks.roomNameChanged			= GSRoomNameChangedCallback;
			callbacks.roomModeChanged			= GSRoomModeChangedCallback;
			callbacks.playerMessage				= GSPlayerMessageCallback;
			callbacks.playerUTM					= GSPlayerUTMCallback;
			callbacks.gameStarted				= GSGameStartedCallback;
			callbacks.playerJoined				= GSPlayerJoinedCallback;
			callbacks.playerLeft				= GSPlayerLeftCallback;
			callbacks.kicked					= GSKickedCallback;
			callbacks.newPlayerList				= GSNewPlayerListCallback;
			callbacks.playerChangedNick			= GSPlayerChangedNickCallback;
			callbacks.playerInfo				= GSPlayerInfoCallback;
			callbacks.playerFlagsChanged		= GSPlayerFlagsChangedCallback;
			callbacks.ping						= GSPingCallback;
			callbacks.crossPing					= GSCrossPingCallback;
			callbacks.globalKeyChanged			= GSGlobalKeyChangedCallback;
			callbacks.roomKeyChanged			= GSRoomKeyChangedCallback;
			callbacks.qrServerKey				= GSQRServerKeyCallback;
			callbacks.qrPlayerKey				= GSQRPlayerKeyCallback;
			callbacks.qrTeamKey					= GSQRTeamKeyCallback;
			callbacks.qrKeyList					= GSQRKeyListCallback;
			callbacks.qrCount					= GSQRCountCallback;
			callbacks.qrAddError				= GSQRAddErrorCallback;
			callbacks.qrNatNegotiateCallback	= GSQRNatNegotiateCallback;
			callbacks.qrPublicAddressCallback	= GSQRPublicAddressCallback;
			callbacks.param						= this;

		// gamespy Peer stuff

			qr2_register_key( LOBBY_PRIVACY_KEY,	(const gsi_char*) L"lobbyprivacy" );
			qr2_register_key( HOST_PROFILE_KEY,		(const gsi_char*) L"hostprofile" );

			mPeer = peerInitialize( &callbacks );

			//m_handle = mPeer;

			PEERBool pingRooms[NumRooms];
			PEERBool crossPingRooms[NumRooms];
			pingRooms[TitleRoom] = PEERTrue;
			pingRooms[GroupRoom] = PEERTrue;
			pingRooms[StagingRoom] = PEERTrue;
			crossPingRooms[TitleRoom] = PEERFalse;
			crossPingRooms[GroupRoom] = PEERFalse;
			crossPingRooms[StagingRoom] = PEERTrue;

			PEERBool natNegotiate = PEERTrue;

			peerSetTitle( mPeer, gameTitle, secretKey, gameTitle, secretKey, 0, 20, natNegotiate, pingRooms, crossPingRooms );

			wchar_t nick[256];
			memset( nick, 0, sizeof( nick ) );
			DWORD size = 256;
			//if ( GetComputerName( nick, &size ) )
			// should this user_index always be 0?
			if ( XUserGetName( user_index, nick, size ) == S_OK )
			{
			}
			else
			{
				swprintf( nick, L"player_%d\n", Global.Random.Next( 100 ) );
			}

			mGSNickError = false;
			mGSPeerConnected = false;
			peerConnect( mPeer, (const gsi_char*) nick, 0, GSNickErrorCallback, GSConnectCallback, this, PEERFalse );

			int timeout = 0;
			do
			{
				peerThink( mPeer );

				if ( mGSNickError )
				{
					wchar_t digit[2];
					digit[0] = '0' + Global.Random.Next( 0, 9 );
					digit[1] = 0;

					wcscat( nick, digit );

					mGSNickError = false;
					peerRetryWithNick( mPeer, (const gsi_char*) nick );
				}

				timeout++;		

			} while ( !mGSPeerConnected && ( timeout < 100000 ) );

			if ( mGSPeerConnected )
			{
				peerJoinTitleRoom( mPeer, NULL, GSJoinRoomCallback, this, PEERTrue );
			}
		}
	}

	return mPeer;
}

//

void NetSession::GSSocketErrorCallback( GT2Socket socket )
{
	Debug::Print( "MP socket error on socket %X\n", socket );
}

//

void NetSession::GSConnectedCallback( GT2Connection connection, GT2Result result, GT2Byte * message, int len )
{
	if ( result == GT2Success )
	{
		NetSession * ns = Network.GetSession();
		ns->mGSConnectionWaitTime = -1.0f;

		GT2Socket sock = gt2GetConnectionSocket( connection );

		gsi_char nick[256];
		memcpy( nick, message, len );
		nick[len>>1] = 0;

		//std::wstring wNick( (const wchar_t*) nick );
		//std::string sNick( wNick.begin(), wNick.end() );

		NetConnection * con = ns->AddConnection( sock, connection, nick );

		con->SetRole( NetConnection::Role::Server );
		con->SetTask( NetConnection::Task::Connecting );

		gt2SetConnectionData( connection, con );

		if ( sock == ns->mNNSocket )
		{
			ns->mNNSocket = NULL;
		}
		if ( sock == ns->mGSConnectAttemptSocket )
		{
			ns->mGSConnectAttemptSocket = NULL;
		}

		Debug::Print( "MP client connection successful.\n" );

		if ( ns->m_mode == Mode::LAN )
		{
			ns->m_state = State::CONNECTING;
		}
		else
		{
			World.Reset(); // delete all players and entities

			ns->m_state = State::JOINING;
		}
	}
	else
	{
		Network.GetSession()->JoinFailed();
		Debug::Print( "MP client connection failed.\n" );
	}
}

// Called when a message is received.
void NetSession::GSReceivedCallback
(
	GT2Connection connection,       // The connection the message was received on.
	GT2Byte * message,              // The message that was received.  Will be NULL if an empty message.
	int len,                        // The length of the message in bytes.  Will be 0 if an empty message.
	GT2Bool reliable                // True if this is was sent reliably.
)
{
	NetConnection * con = (NetConnection *) gt2GetConnectionData( connection );
	if ( con )
	{
		con->GSReceive( message, len, reliable );
	}
}

// Called when the connection is closed (remotely or locally).
// The connection can no longer be used after this callback returns.
void NetSession::GSClosedCallback
(
	GT2Connection connection,       // The connection that was closed.
	GT2CloseReason reason           // The reason the connection was closed.
)
{
	NetConnection * con = (NetConnection *) gt2GetConnectionData( connection );
	if ( con )
	{
		NetSession * ns = Network.GetSession();
		if ( ns )
		{
		// check that this is a valid connection before doing anything with it...
			ConnectionList::iterator it = ns->m_connectList.begin();
			for ( ; it != ns->m_connectList.end(); ++it )
			{	
				NetConnection * netCon = *it;
				if ( netCon == con )
				{
					con->GSConnectionClosed();
					break;
				}
			}

		// if this was a NAT-negotiated connection, gotta remove the socket from our list
			GT2Socket socket = gt2GetConnectionSocket(connection);

			if ( socket == ns->mGSConnectAttemptSocket )
			{
				ns->mGSConnectAttemptSocket = NULL;
			}

			ns->mNNConnectionSockets.remove( socket );
		}
	}
}

// When a reply is received for a ping that was sent, this callback is called.
// The latency reported here is the amount of time between when the ping
// was first sent with gt2Ping and when the pong was received.
void NetSession::GSPingCallback
(
	GT2Connection connection,        // the connection the ping was sent on
	int latency                      // the round-trip time for the ping, in milliseconds
)
{
	int dummy = 1;
}

// ever-incrementing...
int s_clientIndex = 0;

void NetSession::GSConnectAttemptCallback( GT2Socket socket, GT2Connection connection, unsigned int ip, unsigned short port, int latency, GT2Byte * message, int len )
{
	char address[32];
	gt2AddressToString( ip, port, address );

	gsi_char nick[256];
	memcpy( nick, message, len );
	nick[len>>1] = 0;

	std::wstring wNick( (const wchar_t*) nick );
	std::string sNick( wNick.begin(), wNick.end() );
	Debug::Print( "MP server connection attempted from %s @ %s\n", sNick.c_str(), address );

	if ( Network.GetSession() && Network.GetSession()->m_state == State::LISTEN )
	{
		GT2ConnectionCallbacks connectionCallbacks;
		memset( &connectionCallbacks, 0, sizeof( connectionCallbacks ) );
		connectionCallbacks.closed		= GSClosedCallback;
		connectionCallbacks.connected	= GSConnectedCallback;
		connectionCallbacks.ping		= GSPingCallback;
		connectionCallbacks.received	= GSReceivedCallback;

		if ( gt2Accept( connection, &connectionCallbacks ) )
		{
			//NetConnection* con = AddConnection( tcpSocket, m_voiceSocket, xna );
			NetConnection * con = Network.GetSession()->AddConnection( socket, connection, nick );

			// Server's connection to Client
			con->SetRole( NetConnection::Role::Client );
			con->SetTask( NetConnection::Task::Connecting );

			gt2SetConnectionData( connection, con );

			Debug::Print( "MP server accepted connection from %s @ %s\n", sNick.c_str(), address );

			NetSession * ns = Network.GetSession();

			if ( socket == ns->mNNSocket )
			{
			// stop listening on this socket
				gt2Listen( socket, NULL );

				ns->mNNConnectionSockets.push_back( socket );
				ns->mNNSocket = NULL;
			}

		// send the CD key challenge:
#ifdef ENABLE_GAMESPY_CD_KEY
			if ( ns->m_mode == Mode::INTERNET )
			{
				char s[11];
				int nchars = 10;
				s[nchars] = 0;
				while (nchars--)
				{
					s[nchars] = 'a' + (char)(rand() % 26);
				}

				Debug::Print( "MP server sending CD key challenge.\n" );
				CDKeyChallengePacket packet( s );
				con->SendPacket( packet );

				con->m_gcdChallenge = s;
				con->m_clientIndex = s_clientIndex++;
				con->m_timeSinceChallenged = 0.0f;
			}	
			else
			{
				con->m_clientIndex = s_clientIndex++;
				con->m_clientAuthenticated = true;
			}
#else
			con->m_clientIndex = s_clientIndex++;
			con->m_clientAuthenticated = true;
#endif
		}
		else
		{
			Debug::Print( "MP server gt2Accept() failed.\n" );
		}
	}
	else
	{
		Debug::Print( "MP server - not in LISTEN state.\n" );
	}
}

///

void NetSession::ClientAuthorizeCallback( int gameid, int localid, int authenticated, char * errmsg, void * instance )
{
	NetSession * ns = (NetSession*) instance;
	if ( ns )
	{
		ConnectionList::iterator it = ns->m_connectList.begin();
		for ( ; it != ns->m_connectList.end(); ++it )
		{	
			NetConnection * netCon = *it;
			if ( netCon->m_clientIndex == localid )
			{
				if ( authenticated )
				{
					Debug::Print( "MP CD key authorize successful\n" );
					netCon->m_clientAuthenticated = true;
				}
				else
				{
					Debug::Print( "MP CD key authorize unsuccessful, booting player\n" );

					PlayerList players = netCon->GetPlayers();
					if ( !players.empty() )
					{
						Router.NotifyPlayerBooted( players[0]->GetPlayerId(), PlayerBootReason::PBR_INVALID_CD_KEY );
					}

				// in this case, the client closes the connection, in order to make sure he gets the booted message first.
				// authentication timeout code above will boot client in 10 secs if he doesn't disconnect himself for some reason.

					//netCon->SetDead();
				}
				break;
			}
		}
	}
}

//

void NetSession::ClientRefreshAuthorizeCallback( int gameid, int localid, int hint, char * challenge, void * instance )
{
	char outbuf[512];

	// Some one else is trying to login using this key, so we're asking the client to re-validate
	// The hint is sent along as a pass through value.  The client will include it with the response.
	// It is passed as the first 8 characters along with the challenge to the client.
	sprintf(outbuf, "%08d%s", hint, challenge);

	NetSession* ns = (NetSession*) instance;
	if ( ns )
	{
		ConnectionList::iterator it = ns->m_connectList.begin();
		for ( ; it != ns->m_connectList.end(); ++it )
		{	
			NetConnection * con = *it;
			if ( con->m_clientIndex == localid )
			{
				Debug::Print( "MP sending CD key reauthorization challenge\n" );
				CDKeyReauthChallengePacket packet( outbuf );
				con->SendPacket( packet );
				break;
			}
		}		
	}
}

//
