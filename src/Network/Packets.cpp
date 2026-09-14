#include "stdafx.h"
#include "Packets.h"
#include "Live\Matchmaking.h"
#include "Live\Voice.h"

//-----------------------------------------------------------------------------
// GLOBALS
//-----------------------------------------------------------------------------

int PacketSize[ NetMessage::MAX ] = { 0 };
bool PacketIsTcp[ NetMessage::MAX ] = { true };
const char* PacketName[ NetMessage::MAX ] = { "" };

//-----------------------------------------------------------------------------

#define STORE_SIZE( is_tcp, ptype ) { int n=ptype::GetStaticId(); PacketIsTcp[n] = is_tcp; PacketSize[n] = ptype::ComputeRawSize(); PacketName[n] = #ptype; }
#define STORE_SIGNAL( is_tcp, msg ) { int n=NetMessage::msg; PacketIsTcp[n] = is_tcp; PacketSize[n] = 1; PacketName[n] = #msg; }

#define TCP true
#define VDP false

//-----------------------------------------------------------------------------

void InitPackets()
{
	STORE_SIZE( TCP, GameOverPacket )
	STORE_SIZE( TCP, JoinGamePacket )
	STORE_SIZE( TCP, JoinRequestPacket )
	STORE_SIZE( TCP, JoinDenyPacket )
	STORE_SIZE( TCP, LeaveGamePacket )
	STORE_SIZE( TCP, RequestLeaveGamePacket )
	STORE_SIZE( TCP, TeamChangePacket )
	STORE_SIZE( TCP, MuteListPacket )
	STORE_SIZE( TCP, VoiceDeviceChangePacket )
	STORE_SIZE( TCP, PlayerBootedPacket )
	STORE_SIZE( TCP, InitPlayerPacket )
	STORE_SIZE( TCP, UpdateCombatFacetPacket )
	STORE_SIZE( TCP, GameSettingsPacket )
	STORE_SIZE( TCP, UpdateWorkersPacket )
	STORE_SIZE( TCP, SpawnCratePacket )
	STORE_SIZE( TCP, SpawnVillagePacket )
	STORE_SIZE( TCP, SpawnEntityPacket )
	STORE_SIZE( TCP, UpdateCargoPacket )
	STORE_SIZE( TCP, RelocatePlayerPacket )
	STORE_SIZE( TCP, TeleportPacket )
	STORE_SIZE( TCP, DamagePacket )
	STORE_SIZE( TCP, SetMapPacket )
	STORE_SIZE( TCP, JoinNewSessionPacket )
	STORE_SIZE( TCP, SetTeamPacket )
	STORE_SIZE( TCP, SetWaypointPacket )
	STORE_SIZE( TCP, SetMovementPacket )
	STORE_SIZE( TCP, SoundCuePacket )
	STORE_SIZE( TCP, RemoveEntityPacket )
	STORE_SIZE( TCP, UpdateEntityPacket )
	STORE_SIZE( TCP, UpdatePlayerPacket )
	STORE_SIZE( TCP, SetHealthPacket )
	STORE_SIZE( TCP, SetBuildingUpgradeLevelPacket )
	STORE_SIZE( TCP, RequestShopPurchasePacket )
	STORE_SIZE( TCP, ShoppingResponsePacket )
	STORE_SIZE( TCP, PickupCargoPacket )
	STORE_SIZE( TCP, CargoStolenPacket )
	STORE_SIZE( TCP, VisualFxPacket )
	STORE_SIZE( TCP, RepairFxPacket )
	STORE_SIZE( TCP, RequestUseCardPacket )
	STORE_SIZE( TCP, UseCardPacket )
	STORE_SIZE( TCP, UpdateStatsPacket )
	STORE_SIZE( TCP, SetInvisiblePacket )
	STORE_SIZE( TCP, RequestSessionModifyPacket )
	STORE_SIZE( TCP, SessionModifyPacket )
	STORE_SIZE( TCP, RequestMapPacket )
	STORE_SIZE( TCP, SendMapPacket )
	STORE_SIZE( TCP, ArbitrationRegisterResultPacket )
	STORE_SIZE( TCP, StartArbitrationPacket )
	STORE_SIZE( TCP, MigrateSessionPacket )
	STORE_SIZE( TCP, DesignateSuccessorPacket )
	STORE_SIZE( TCP, QosRequestPacket )
	STORE_SIZE( TCP, QosResultsPacket )
	STORE_SIZE( TCP, ResourceProductionPacket )
	STORE_SIZE( TCP, AwardAchievementPacket )
	STORE_SIZE( TCP, HudMessagePacket )
	STORE_SIZE( TCP, SetFullLobbyMemberPacket )
	STORE_SIZE( TCP, HeartbeatPacket )		// Send heartbeats over tcp so we will quickly find out if connection is dead
	STORE_SIZE( TCP, HeartbeatAckPacket )

	// Unreliable packets that get sent over vdp
	STORE_SIZE( VDP, UpdateCapturePacket )
	STORE_SIZE( VDP, UnresolvedAttackPacket )
	STORE_SIZE( VDP, AllPlayerPacket )

	STORE_SIZE( VDP, GSVoicePacket )	// send voice packets unreliable
	STORE_SIZE( TCP, ChatPacket )

	STORE_SIZE( TCP, CDKeyChallengePacket )
	STORE_SIZE( TCP, CDKeyResponsePacket )
	STORE_SIZE( TCP, CDKeyReauthChallengePacket )
	STORE_SIZE( TCP, CDKeyReauthResponsePacket )

	// signals have no packet structures (just 1 byte)
	STORE_SIGNAL( TCP, EnterPlayMode )
	STORE_SIGNAL( TCP, PlayModeEntered )
	STORE_SIGNAL( TCP, BeginGameplay )
	STORE_SIGNAL( TCP, Disconnect )
	STORE_SIGNAL( TCP, ReturnToLobby )
	STORE_SIGNAL( TCP, NoOp )

	for (int i=NetMessage::Invalid+1; i<NetMessage::MAX; ++i)
	{
		int size = PacketSize[i];
		if (size == 0)
		{
			ERROR("PacketSize[ %d ] is missing!\n", i);
		}
		ASSERT_MESSAGE( size <= MAX_PACKET_SIZE, "Packet is too big to send!" );
	}
}

// Static instance to make sure InitPacketSizes is called before any packets are used
struct DummyPacketSizeInitializer
{
	DummyPacketSizeInitializer()
	{
		InitPackets();
	}
};
static DummyPacketSizeInitializer __dummy_instance__;


//-----------------------------------------------------------------------------

int GetPacketSize (NetMessage::Id msg)
{
	if (msg > NetMessage::Invalid && msg < NetMessage::MAX)
	{
		int size = PacketSize[ msg ];
		ASSERT(size > 0);
		return size;
	}
	ERROR("NetMessage %s(#%d) has no PacketSize listing.", GetPacketName(msg), (int)msg);
	return 0;
}

bool IsPacketTcp( NetMessage::Id msg )
{
	if (msg > NetMessage::Invalid && msg < NetMessage::MAX)
	{
		return PacketIsTcp[ msg ];
	}

	ERROR("NetMessage %s(#%d) has no listing in PacketIsTcp", GetPacketName(msg), (int)msg);
	// default to sending unknown packets via tcp
	return true;
}

//-----------------------------------------------------------------------------

const char* GetPacketName (NetMessage::Id msg)
{
	if (msg > NetMessage::Invalid && msg < NetMessage::MAX)
	{
		return PacketName[ msg ];
	}
	ERROR("NetMessage %d has no PacketName listing.", (int)msg);
	return "<UNKNOWN>";
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

#include "Util\Compressor.h"

#define MAX_COMPRESSED_FILE 8192  // Todo?

SendMapPacket::SendMapPacket(const MapId& map, const MapFile& mapFile)
{
	m_mapId = map;

	BinaryWriter writer;
	mapFile.Write( writer );

	ASSERT( writer.Size() <= MAX_COMPRESSED_FILE );

	// Use compression routines to reduce packet size.
	Compressor< NetRawData::MaxSize > zip;
	DWORD t0 = GetTickCount();
	bool ok = zip.Pack( writer.Buffer(), writer.Size() );
	DWORD t1 = GetTickCount();
#if 0 // VERIFY
	Compressor<MAX_COMPRESSED_FILE> recv;
	recv.Unpack( zip.Buffer(), zip.Size() );
	DWORD t2 = GetTickCount();
	if (recv.Size() != writer.Size() || memcmp( writer.Buffer(), recv.Buffer(), recv.Size() ) != 0)
	{
		ERROR("!");
	}
#endif
	if (ok)
	{
		m_file.Copy( zip.Buffer(), zip.Size() );
	}
	else
	{
		ERROR("SendMap failed to compress?");
	}
}

void SendMapPacket::GetData(BinaryReader& reader) const
{
	Compressor<MAX_COMPRESSED_FILE> zip;
	bool ok = zip.Unpack( m_file.Buffer(), m_file.Size() );
	if (ok)
	{
		reader.Add( zip.Buffer(), zip.Size() );
	}
	else
	{
		ERROR("Map decompression failed?");
	}
}

//-----------------------------------------------------------------------------

JoinRequestPacket::JoinRequestPacket(UserList &users, const XNKID& sessionId, const XNADDR& xna, JoinRequestType joinType)
{
	extern unsigned GetVersionId();	// defined in Pirates360.cpp
	m_versionId = GetVersionId();

	// Note: operator= accepts/sets two values
	m_address = xna;
	m_address = sessionId;

	ASSERT_MESSAGE( users.size() <= XUSER_MAX_COUNT, "User list should never have more than four entries" );
	for( unsigned i = 0; i < XUSER_MAX_COUNT; i++ )
	{
		if( i < users.size() )
		{
			BYTE user = users[i];

			m_controller[i] = user;

			WCHAR name[256];
			XUserGetName( DWORD(user), name, sizeof(name) );
			m_gamerTag[i] = name;

			XUID xuid;
			XUserGetXUID( user, &xuid );
			m_xuid[i] = xuid;
		}
		else
		{
			m_controller[i] = XUSER_INDEX_NONE;
			m_gamerTag[i] = L"";
			m_xuid[i] = INVALID_XUID;
		}
	}
}

//-----------------------------------------------------------------------------

MuteListPacket::MuteListPacket(const MuteGrid &muteGrid)
{
	m_flags = muteGrid.GetMuteFlags();
}

MuteGrid MuteListPacket::GetMuteGrid() const
{
	MuteGrid mute_grid;
	mute_grid.SetMuteFlags( m_flags );
	return mute_grid;
}

//-----------------------------------------------------------------------------

JoinGamePacket::JoinGamePacket(Player* player)
{
	m_teamId = player->GetTeam();
	m_playerId = player->GetPlayerId();
	m_userIndex = player->GetControllerIndex();
	m_entityId = player->GetShip()->GetId();
	m_shipPos = player->GetShip()->GetHexPosition();
	m_gamerTag = player->GetGamerTag();
	m_matchmakingMatchType = (byte)Matchmaking.GetRequestedMatchType();
}

//-----------------------------------------------------------------------------

#include "Player\PlayerManager.h"
#include "Facets\MovementFacet.h"
#include "Facets\PathFindFacet.h"

void AllPlayerPacket::Initialize()
{
	// Incremental number to detect out-of-order packets.
	m_sequence = Network.NextSequence() & 0x7FFF; // unsigned

	PlayerList list;
	PlayerManager.GetPlayers<MatchAllPlayers>( list );
	for (unsigned i=0; i<list.size(); ++i)
	{
		Player* player = list[i];
		BaseEntity* entity = player->GetShip();
		if (entity != NULL)
		{
			int pindex = player->GetPlayerId().Id;  // Id(0..7) -> Index
			if (pindex >= 0 && pindex <= MaxPlayers)
			{
				ShipData data;
				CombatFacet* combat = entity->GetFacet<CombatFacet>();
				data.m_health = combat->GetHealth();
				ASSERT(data.m_health >= 0 && data.m_health <= 31); // 5-bits
				MovementFacet* mover = entity->GetFacet<MovementFacet>();
				if (mover->IsMoving())
				{
					data.m_position = mover->GetStart();
					data.m_movement = mover->GetProgress();
					PathFindFacet* path = entity->GetFacet<PathFindFacet>();
					path->GetMoveDirections( data.m_direction1, data.m_direction2 );
				}
				else
				{
					data.m_position = entity->GetHexPosition();
					data.m_movement = 1.0f; // none
					data.m_direction1 = Hex::DirectionEnum::Invalid;
					data.m_direction2 = Hex::DirectionEnum::Invalid;
				}
				m_player[ pindex ] = data;
			}
			else
			{
				ERROR("Unexpected player index.");
			}
		}
	}
}

//-----------------------------------------------------------------------------

#include "UI\HudEvent.h"

extern Player* ToPlayer(BaseEntity* entity);

HudMessagePacket::HudMessagePacket( const HudEvent& hev )
{
	m_icon = HudMessage::None;
	m_teamId = TeamId::Invalid;
	m_idsYou = -1;
	m_idsPlayer = -1;

	if (hev.Attacker != NULL)
	{
		m_entity1 = hev.Attacker->GetId();
	}

	if (hev.Defender != NULL)
	{
		m_entity2 = hev.Defender->GetId();
	}

	// Set filter for Team messages
	switch (hev.Message)
	{
		case HudEvent::TownUpgraded:
		case HudEvent::PickupCurse:
		case HudEvent::PlayerUpgraded:
			if (hev.Attacker != NULL)
			{
				m_teamId = hev.Attacker->GetTeam();
			}
			else
			{
				WARNING("HudMessage no attacker?");
			}
			break;
		case HudEvent::FirstBlood:
			m_teamId = hev.Defender->GetTeam();
			break;
	}

	struct MsgEntry
	{
		HudEvent::EventType		m_eventType;
		unsigned				m_value;
		HudMessage::IconEnum	m_icon;
		unsigned				m_idsYou;
		unsigned				m_idsPlayer;
	};

	static MsgEntry list[] = 
	{
		{ HudEvent::TownCaptured, 0, HudMessage::CaptureTown, IDS_MSG_YOU_CAPTURED, IDS_MSG_PLAYER_CAPTURED },
		{ HudEvent::TownUpgraded, 0, HudMessage::UpgradeTown, IDS_MSG_YOU_UPGRADED_TOWN, IDS_MSG_PLAYER_UPGRADED_TOWN },

		{ HudEvent::PlayerUpgraded, Good::ShipArmor,  HudMessage::UpgradeShip, IDS_MSG_YOU_UPGRADED_ARMOR, IDS_MSG_PLAYER_UPGRADED_ARMOR },
		{ HudEvent::PlayerUpgraded, Good::ShipCannon, HudMessage::UpgradeShip, IDS_MSG_YOU_UPGRADED_CANNON, IDS_MSG_PLAYER_UPGRADED_CANNON },
		{ HudEvent::PlayerUpgraded, Good::ShipSpeed,  HudMessage::UpgradeShip, IDS_MSG_YOU_UPGRADED_SPEED, IDS_MSG_PLAYER_UPGRADED_SPEED },

		{ HudEvent::PickupCurse, CardType::PowderKeg, HudMessage::CurseBomb, IDS_MSG_YOU_PICKUP_BOMB, IDS_MSG_PLAYER_PICKUP_BOMB },
		{ HudEvent::PickupCurse, CardType::GhostShip, HudMessage::CurseGhost, IDS_MSG_YOU_PICKUP_GHOST, IDS_MSG_PLAYER_PICKUP_GHOST },
		{ HudEvent::PickupCurse, CardType::Whirlpool, HudMessage::CurseWhirlpool, IDS_MSG_YOU_PICKUP_WHIRLPOOL, IDS_MSG_PLAYER_PICKUP_WHIRLPOOL },
		{ HudEvent::PickupCurse, CardType::StealGold, HudMessage::CurseGold, IDS_MSG_YOU_PICKUP_THEFT, IDS_MSG_PLAYER_PICKUP_THEFT },
		{ HudEvent::PickupCurse, CardType::StealRum,  HudMessage::CurseRum, IDS_MSG_YOU_PICKUP_THEFT, IDS_MSG_PLAYER_PICKUP_THEFT },
		{ HudEvent::PickupCurse, CardType::StealWood, HudMessage::CurseWood, IDS_MSG_YOU_PICKUP_THEFT, IDS_MSG_PLAYER_PICKUP_THEFT },

		{ HudEvent::FirstBlood, 0, HudMessage::FirstBlood, -1, IDS_MSG_TOWN_UNDER_ATTACK },
	};

	for (unsigned i=0; i<countof(list); ++i)
	{
		MsgEntry& entry = list[i];
		if (entry.m_eventType == hev.Message)
		{
			if (entry.m_value == hev.Value)
			{
				m_icon = entry.m_icon;
				m_idsYou = (short)entry.m_idsYou;
				m_idsPlayer = (short)entry.m_idsPlayer;
				return;
			}
		}
	}

	ERROR("Unsupported Hud Message string?");
}
