#pragma once
#include "IdManager.h"

class Player;
class BasePacket;
class RawPacket;
class NetSession;
class NetConnection;
class JoinRequestPacket;
class UpdateCombatFacetPacket;
class UpdateWorkersPacket;
class VDPPacket;
class GSVoicePacket;

#include <Gamespy/gp/gp.h>
#include <Gamespy/gt2/gt2.h>

#include <boost/lexical_cast.hpp>

// Singleton
extern class NetworkClass Network;

#include "Util\Events.h"

//-----------------------------------------------------------------------------

struct NatTypeEnum
{
	enum Enum
	{
		Invalid = -1,
		Open = XONLINE_NAT_OPEN,
		Moderate = XONLINE_NAT_MODERATE,
		Strict = XONLINE_NAT_STRICT,
	};
};
//typedef NatTypeEnum::Enum NatType;

//-----------------------------------------------------------------------------

// A simple Identifier to distinguish the machines in a multiplayer game
// and to identify which players are on the same box.
// Note: split-screen players can have unique PlayerId's but the same MachineId
struct MachineId : IdBase<MachineId>
{
	MachineId() : IdBase(InvalidValue) {}
	static MachineId FromInt(int id) { return MachineId(id); }

	static const int DefaultValue = 0;
	typedef IdCreator<MachineId,DefaultValue> DefaultId;
	static const DefaultId Default;

	static const int InvalidValue = 255;
	typedef IdCreator<MachineId,InvalidValue> InvalidId;
	static const InvalidId Invalid;

protected:
	friend DefaultId;
	friend InvalidId;
	MachineId(int id) : IdBase(id) {}
};

//-----------------------------------------------------------------------------

typedef std::vector<NetConnection*> ConnectionList;

class NetworkClass
{
private:

	// Todo: party vs. game session?
	NetSession* m_gameSession;
	NetSession* m_partySession;

public:

	MachineId Machine; // local MachineId assigned by server

public:

	NetworkClass();

	// incremental number to help detect out-of-order packets
	int NextSequence()
	{
		return m_sequence++;
	}

	// return Xbox network address of local machine
	// it's okay to send this value across the network
	const XNADDR& GetXna();

	NetSession* GetSession();
	NetSession* GetPartySession();
	void DestroySession();

	void Initialize();
	void Shutdown();
	void Update();
	void PostUpdate();

	bool IsServer();
	void DemoteGameSessionToParty();

	NatTypeEnum::Enum GetNatType();

	void ResetMachineId();
	MachineId AllocMachineId();
	void FreeMachineId(MachineId id);

	NetConnection* GetServer();
	const ConnectionList& GetConnections();

	NetConnection* FindConnection( const gsi_char * nick );
	NetConnection* FindConnection(PlayerId playerId);
	NetConnection* FindConnection(const XNADDR& xna);
	NetConnection* FindConnection(in_addr ina);
	NetConnection* NewConnection(SOCKET tcpSock, SOCKET vdpSock, const XNADDR& xna, const XNKID& kid);
	NetConnection* NewConnection( GT2Socket gsSock, GT2Connection gsConn, const gsi_char * nick );

	EventSource JoinFailedEvent;

	void SendToServer(const BasePacket& packet);
	void SendToServer(const RawPacket& data);
	void SendToOthers(const BasePacket& packet);
	void SendToOthers(const RawPacket& data);
	void SendToAll(const BasePacket& packet);
	void SendToAll(const RawPacket& data);
	void SendToPlayer(Player* player, const BasePacket& packet);
	void SendToPlayer(Player* player, const RawPacket & packet );
	void SendToClients(const RawPacket& packet, NetConnection* ignore=NULL);

	void FlushSendBuffers();

	// Returns how long to wait between sends in seconds. Affects packet
	// compaction. The longer we wait, the less bandwidth we use.
	float GetSendInterval();

	void VDPSendToServer(const VDPPacket& packet);
	void VDPSendToPlayer(Player* player, const VDPPacket& packet);

	void SendLobbyInfo(NetConnection& target);
	void SendWorldInfo(NetConnection& target);
	void SendWorldInfo(); // to all clients

	void HandleGSVoicePacket( const RawPacket & packet, NetConnection * source );
	void HandleVDPPacket(const VDPPacket& packet, NetConnection* source);
	void HandleAnyPacket(const RawPacket& data, NetConnection* source);
	void HandleClientPacket(const RawPacket& data, NetConnection* source);
	void HandleServerPacket(const RawPacket& data, NetConnection* source);
	void HandleLobbyPacket(const RawPacket& data, NetConnection* source);

	void HandleChatPacket( const RawPacket & data, NetConnection * source );

private:

	void Handle(const class HeartbeatPacket& packet, NetConnection* source );
	void Handle(const class JoinRequestPacket& packet, NetConnection* source);
	void Handle(const class RequestSessionModifyPacket& packet, NetConnection* source);
	void Handle(const class JoinNewSessionPacket& packet, NetConnection* source);
	void Handle(const class MuteListPacket& packet, NetConnection *source );
	void Handle(const class UpdateCombatFacetPacket& packet, NetConnection* source);
	void Handle(const class UpdateWorkersPacket& packet, NetConnection* source);
	void Handle(const class SetTeamPacket& packet, NetConnection* source);
	void Handle(const class SetWaypointPacket& packet, NetConnection* source);
	void Handle(const class SetMovementPacket& packet, NetConnection* source);
	void Handle(const class UnresolvedAttackPacket& packet, NetConnection* source);
	void Handle(const class DamagePacket& packet, NetConnection* source);
	void Handle(const class UpdateCargoPacket& packet, NetConnection* source);
	void Handle(const class RemoveEntityPacket& packet, NetConnection* source);
	void Handle(const class InitPlayerPacket& packet, NetConnection* source);
	void Handle(const class UpdateEntityPacket& packet, NetConnection* source);
	void Handle(const class RelocatePlayerPacket& packet, NetConnection* source);
	void Handle(const class TeleportPacket& packet, NetConnection* source);
	void Handle(const class UpdatePlayerPacket& packet, NetConnection* source);
	void Handle(const class ShoppingResponsePacket& packet, NetConnection* source);
	void Handle(const class SetBuildingUpgradeLevelPacket& packet, NetConnection* source);
	void Handle(const class UseCardPacket& packet, NetConnection* source);
	void Handle(const class UpdateStatsPacket& packet, NetConnection* source);
	void Handle(const class GameOverPacket& packet, NetConnection* source);
	void Handle(const class LeaveGamePacket& packet, NetConnection* source);
	void Handle(const class RequestLeaveGamePacket& packet, NetConnection *source);
	void Handle(const class SetInvisiblePacket& packet, NetConnection* source);
	void Handle(const class SessionModifyPacket& packet, NetConnection* source);
	void Handle(const class ArbitrationRegisterResultPacket &raw, NetConnection* source);
	void Handle(const class CargoStolenPacket& packet, NetConnection* source);
	void Handle(const class VisualFxPacket& packet, NetConnection* source);
	void Handle(const class RepairFxPacket& packet, NetConnection* source);
	void Handle(const class UpdateCapturePacket &packet);
	void Handle(const class ResourceProductionPacket& packet, NetConnection *source );
	void Handle(const class AwardAchievementPacket& packet);
	void Handle(const class HudMessagePacket& packet);
	void Handle(const class AllPlayerPacket& packet);
	void HandleEnterPlayModeMessage();
	void HandleBeginGameplayMessage();
	void Handle(const class SetFullLobbyMemberPacket& packet, NetConnection *source);
	void Handle( const class CDKeyChallengePacket & packet, NetConnection * source );
	void Handle( const class CDKeyResponsePacket & packet, NetConnection * source );
	void Handle( const class CDKeyReauthChallengePacket & packet, NetConnection * source );
	void Handle( const class CDKeyReauthResponsePacket & packet, NetConnection * source );
	
	// release all connections
	void DisconnectAll();

	enum Status
	{
		Offline,
		Joining,
		Joined,
		Hosting,
	};

	Status GetStatus();

public:
	void GamespySignIn( const gsi_char * nick, const gsi_char * email, const gsi_char * password );
	void GamespySignOut( void );

	bool GamespySignInComplete( void ) const;
	bool GamespyIsSignedIn( void ) const;
	GPErrorCode GamespyGetError( void ) const { return mGPError; }

	bool GamespyAddBuddy( const gsi_char * nickname );
	bool GamespySendBuddyMessage( const std::wstring & buddyNickname, const std::wstring & messageText );

	bool GamespyInvitePlayer( GPProfile profile, const gsi_char* locationString );

	struct GamespyBuddyInfo
	{
		GPProfile		mProfile;
		std::wstring	mNickname;
		std::wstring	mName;
		std::wstring	mStatus;
		std::wstring	mLocation;
		bool			mInvited;

		GamespyBuddyInfo()
		{
			mProfile = 0;
			mInvited = false;
		}

	// can search by nickname or profile
		bool operator == ( const GamespyBuddyInfo & other ) const
		{
			bool result = false;

			if ( mProfile == other.mProfile )
			{
				result = true;
			}
			else if ( !mNickname.empty() )
			{
				result = mNickname.compare( other.mNickname ) == 0;
			}

			return result;
		}
	};

	typedef std::vector<GamespyBuddyInfo>	GamespyBuddyList;
	GamespyBuddyList mGamespyBuddies;

	int GetGamespyProfile( void ) const
	{
		return mGPProfile;
	}

	bool GamespyProfileIsBuddy( int profile ) const;
	void GamespyResetInvites( void );

protected:

	GPConnection	mGPConnection;
	GPProfile		mGPProfile;
	bool			mGPSignInComplete;
	GPErrorCode		mGPError;

// save sign-in info
	std::wstring	mGPNickname;
	std::wstring	mGPEmail;
	std::wstring	mGPPassword;

//
	std::wstring	mGPSearchNickname;

	static void GPConnectCallback( GPConnection * connection, void * arg, void * param );

	static void GPErrorCallback( GPConnection * connection, void * arg, void * param );
	static void GPGetInfoCallback( GPConnection * connection, void * arg, void * param );
	static void GPBuddyRequestCallback( GPConnection * connection, void * arg, void * param );
	static void GPBuddyStatusCallback( GPConnection * connection, void * arg, void * param );
	static void GPBuddyMessageCallback( GPConnection * connection, void * arg, void * param );
	static void GPBuddyUTMCallback( GPConnection * connection, void * arg, void * param );
	static void GPGameInviteCallback( GPConnection * connection, void * arg, void * param );
	static void GPTransferCallback( GPConnection * connection, void * arg, void * param );
	static void GPBuddyAuthCallback( GPConnection * connection, void * arg, void * param );
	static void GPBuddyRevokeCallback( GPConnection * connection, void * arg, void * param );
	static void GPProfileSearchCallback( GPConnection * connection, void * arg, void * param );

	void __fastcall InviteDialogCallback( struct XuiDialogReturnStruct & r );
	void __fastcall InviteConfirmDialogCallback( XuiDialogReturnStruct & r );

private:

	int m_sequence; // index to detect out-of-order packets

	bool m_enableHosting;

	// Xbox address of local machine
	XNADDR m_xna;
};
