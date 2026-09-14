#pragma once

//#include "Pirates.spa.h"
#include "NetSession.h"
#include "NetSocket.h"
#include "NetGameList.h"
#include "Live\Matchmaking.h"

//-----------------------------------------------------------------------------

struct SessionTypeEnum
{
	enum Enum
	{
		SinglePlayer,
		SystemLinkHost,
		SystemLinkClient,
		LiveRankedMatchHost,
		LiveRankedMatchClient,
		LivePlayerMatchHost,
		LivePlayerMatchClient,
		LivePrivateHost,
		LivePrivateClient
	};
};
typedef SessionTypeEnum::Enum SessionType;

//-----------------------------------------------------------------------------

class Session
{
public:
	// Creates a new session of the given type
	Session( DWORD owner, SessionType type );
	// When creating matchmaking sessions, we need to know the match type (2v2, 3v3, 4v4, etc...)
	Session( DWORD owner, SessionType type, MatchType hostedPlayerMatchType );
	~Session();

	bool IsSessionReady();
	const PXSESSION_INFO GetSessionInfo();
	ULONGLONG GetSessionNonce();
	HANDLE GetSessionHandle();
	XUID GetSessionCreator();

	void QosListen();

private:
	void Init_SetContexts( SessionType type, MatchType hostedMatchType );
	void Init_CreateSession( SessionType type, MatchType hostedMatchType );

private:
	DWORD m_owner;
	XUID m_sessionCreator;

	// 8-byte random number. XBOX approved method for uniquely identifying
	// network clients.  Collisions are statistically impossible.
	ULONGLONG m_nonce;
	HANDLE m_sessionHandle;
	XSESSION_INFO m_info;
	XOVERLAPPED m_sessionCreateOverlap;
};
