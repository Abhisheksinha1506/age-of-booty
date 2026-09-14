#include "stdafx.h"
#include "Network\Session.h"
#include "Live\Matchmaking.h"
#include "Util\LicenseManager.h"

//-----------------------------------------------------------------------------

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

//-----------------------------------------------------------------------------

Session::Session( DWORD owner, SessionType type, MatchType hostedMatchType )
{
	// Needs to be set before calling SetContexts
	m_owner = owner;
	m_nonce = 0;
	m_sessionHandle = INVALID_HANDLE_VALUE;
	ZeroMemory( &m_info, sizeof(m_info) );
	ZeroMemory( &m_sessionCreateOverlap, sizeof(m_sessionCreateOverlap) );

	Init_SetContexts( type, hostedMatchType );
	Init_CreateSession( type, hostedMatchType );
}

Session::Session( DWORD owner, SessionType type )
{
	// Needs to be set before calling SetContexts
	m_owner = owner;
	m_nonce = 0;
	m_sessionHandle = INVALID_HANDLE_VALUE;
	ZeroMemory( &m_info, sizeof(m_info) );
	ZeroMemory( &m_sessionCreateOverlap, sizeof(m_sessionCreateOverlap) );

	Init_SetContexts( type, MatchType::None );
	Init_CreateSession( type, MatchType::None );
}

//-----------------------------------------------------------------------------

Session::~Session()
{
}

//-----------------------------------------------------------------------------

bool Session::IsSessionReady()
{
	return true;//XHasOverlappedIoCompleted(&m_sessionCreateOverlap);
}

const PXSESSION_INFO Session::GetSessionInfo()
{
	return &m_info;
}

ULONGLONG Session::GetSessionNonce()
{
	return m_nonce;
}

HANDLE Session::GetSessionHandle()
{
	return m_sessionHandle;
}

XUID Session::GetSessionCreator()
{
	return m_sessionCreator;
}

void Session::QosListen()
{
	ASSERT_MESSAGE( IsSessionReady(), "Trying to set up QoS listener before session is ready" );
//	HRESULT hr = XNetQosListen( &m_info.sessionID, NULL, 0, 0, XNET_QOS_LISTEN_ENABLE );
//	ASSERT_MESSAGE( hr == S_OK, "Failed to set up Qos Listener" );
}

//-----------------------------------------------------------------------------
// private member functions
//-----------------------------------------------------------------------------

void Session::Init_SetContexts( SessionType type, MatchType hostedMatchType )
{
	extern unsigned GetVersionId();
	DWORD version = GetVersionId();
/*
	switch( type )
	{
	case SessionType::SinglePlayer:
		XUserSetContext( m_owner, X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
		XUserSetContext( m_owner, X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_SINGLE_PLAYER );
		break;

	case SessionType::SystemLinkHost:
	case SessionType::SystemLinkClient:
		XUserSetContext( m_owner, X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
		XUserSetContext( m_owner, X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_SYSTEM_LINK );
		break;

	case SessionType::LiveRankedMatchHost:
		ERROR( "Are we supporting ranked matchmaking?" );
		ASSERT_MESSAGE( (hostedMatchType != MatchType::None) && (hostedMatchType != MatchType::Any), "Match type needs to be set for this session" );
		XUserSetContext( m_owner, X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_RANKED );
		XUserSetContext( m_owner, X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_OFFICIAL_MATCH );
		XUserSetContext( m_owner, CONTEXT_MATCH_TYPE, Matchmaking.GetMatchTypeContext(hostedMatchType) );
		break;
	case SessionType::LivePlayerMatchHost:
		ASSERT_MESSAGE( (hostedMatchType != MatchType::None) && (hostedMatchType != MatchType::Any), "Match type needs to be set for this session" );
		XUserSetContext( m_owner, X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
		XUserSetContext( m_owner, X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_OFFICIAL_MATCH );
		XUserSetContext( m_owner, CONTEXT_MATCH_TYPE, Matchmaking.GetMatchTypeContext(hostedMatchType) );
		break;
	case SessionType::LivePrivateHost:
		XUserSetContext( m_owner, X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
		XUserSetContext( m_owner, X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_PRIVATE_MATCH );
		break;

	case SessionType::LiveRankedMatchClient:
		ERROR( "Are we supporting ranked matchmaking?" );
		XUserSetContext( m_owner, X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_RANKED );
		XUserSetContext( m_owner, X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_OFFICIAL_MATCH );
		break;
	case SessionType::LivePlayerMatchClient:
		XUserSetContext( m_owner, X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
		XUserSetContext( m_owner, X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_OFFICIAL_MATCH );
		break;
	case SessionType::LivePrivateClient:
		XUserSetContext( m_owner, X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD );
		XUserSetContext( m_owner, X_CONTEXT_GAME_MODE, CONTEXT_GAME_MODE_PRIVATE_MATCH );
		break;
	}
*/
}

//-----------------------------------------------------------------------------

void Session::Init_CreateSession( SessionType type, MatchType hostedMatchType )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	int public_slots = PlayerManager.MaxPlayers;
	int private_slots = 0;
	DWORD create_flags = 0;

	switch( type )
	{
	case SessionType::SinglePlayer:
		create_flags = XSESSION_SINGLE_PLAYER_FLAGS;
		public_slots = XUSER_MAX_COUNT;
		break;
	case SessionType::SystemLinkHost:
		create_flags = XSESSION_SYSTEM_LINK_HOST_FLAGS;
		break;
	case SessionType::LiveRankedMatchHost:
		ERROR( "Are we supporting ranked matchmaking?" );
		create_flags = XSESSION_LIVE_HOST_RANKED_FLAGS;
		public_slots = Matchmaking.GetNumPlayersForMatchType( hostedMatchType );
		break;
	case SessionType::LivePlayerMatchHost:
		create_flags = XSESSION_LIVE_HOST_UNRANKED_FLAGS;
		public_slots = Matchmaking.GetNumPlayersForMatchType( hostedMatchType );
		break;
	case SessionType::LivePrivateHost:
		create_flags = XSESSION_LIVE_HOST_UNRANKED_FLAGS;
		break;

	case SessionType::SystemLinkClient:
		create_flags = XSESSION_SYSTEM_LINK_CLIENT_FLAGS;
		break;
	case SessionType::LiveRankedMatchClient:
		ERROR( "Are we supporting ranked matchmaking?" );
		create_flags = XSESSION_LIVE_CLIENT_RANKED_FLAGS;
		break;
	case SessionType::LivePlayerMatchClient:
		create_flags = XSESSION_LIVE_CLIENT_UNRANKED_FLAGS;
		break;
	case SessionType::LivePrivateClient:
		create_flags = XSESSION_LIVE_CLIENT_UNRANKED_FLAGS;
		break;
	}
/*
	ASSERT( m_sessionHandle == INVALID_HANDLE_VALUE );

	HRESULT hr = XSessionCreate( create_flags, m_owner, public_slots, private_slots, &m_nonce, &m_info, &m_sessionCreateOverlap, &m_sessionHandle );
	ASSERT( hr == ERROR_IO_PENDING );
	hr = XUserGetXUID( m_owner, &m_sessionCreator );
	ASSERT( hr == S_OK );
*/
	LicenseManager.AcknowledgeMultiplayerSessionJoin();
}

//-----------------------------------------------------------------------------
