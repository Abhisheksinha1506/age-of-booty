#pragma once
#include "BasePacket.h"
#include "World\Hex.h"
#include "Player\Player.h"
#include "Facets\PlayerFacet.h"
#include "Facets\BuildingFacet.h"

extern void InitPackets();
extern int GetPacketSize (NetMessage::Id msg);
extern const char* GetPacketName (NetMessage::Id msg);

//-----------------------------------------------------------------------------

extern bool IsPlayer(BaseEntity* entity);

inline short ToShort (int num)
{
	ASSERT(num >= -32767 && num <= +32767);
    return (short)num;
}

//-----------------------------------------------------------------------------

#define PACKET_FUNCS( ClassName, msg_name ) \
	ClassName(const RawPacket& packet) \
	{ \
		Read( packet ); \
	} \
	\
	virtual NetMessage::Id GetId() const \
    { \
		return NetMessage::##msg_name; \
    } \
	\
	static NetMessage::Id GetStaticId() \
    { \
		return NetMessage::##msg_name; \
    }

//-----------------------------------------------------------------------------

class AllPlayerPacket : public BasePacket
{
public:

	static const int MaxPlayers = 8;  // same as PlayerManagerClass.MaxPlayers

	NetShort m_sequence; // value to help deal with out-of-order packets

    NetShipData m_player[MaxPlayers];

	NET_BEGIN(AllPlayerPacket)
		NET_REFLECT( m_sequence )
		NET_REFLECT( m_player[0] )
		NET_REFLECT( m_player[1] )
		NET_REFLECT( m_player[2] )
		NET_REFLECT( m_player[3] )
		NET_REFLECT( m_player[4] )
		NET_REFLECT( m_player[5] )
		NET_REFLECT( m_player[6] )
		NET_REFLECT( m_player[7] )
	NET_END(AllPlayerPacket)

	PACKET_FUNCS(AllPlayerPacket, AllPlayer);


	AllPlayerPacket()
	{
		m_sequence = 0;
	}

	void Initialize();
};

//-----------------------------------------------------------------------------

class RemoveEntityPacket : public BasePacket
{
public:

    NetEntityId m_entityId;

	NET_BEGIN(RemoveEntityPacket)
		NET_REFLECT( m_entityId )
	NET_END(RemoveEntityPacket)

	PACKET_FUNCS(RemoveEntityPacket, RemoveEntity);

    RemoveEntityPacket(BaseEntity* entity)
    {
		ASSERT_MESSAGE(IsPlayer(entity) == false, "cannot remove players this way");
		m_entityId = entity->GetId();
    }
};

//-----------------------------------------------------------------------------

// sent from Server to clients for vibration etc.
// used by Bomb explosions and abnormal combat damage
class DamagePacket : public BasePacket
{
public:

    NetEntityId m_attacker;
    NetEntityId m_defender;
	NetByte m_damage;

	NET_BEGIN(DamagePacket)
		NET_REFLECT(m_attacker)
		NET_REFLECT(m_defender)
		NET_REFLECT(m_damage)
	NET_END(DamagePacket)

	PACKET_FUNCS(DamagePacket, Damage);

	DamagePacket(BaseEntity* attack, BaseEntity* defend, int damage)
	{
		m_attacker = attack->GetId();
		m_defender = defend->GetId();
		m_damage = ToByte( damage );
	}
};

//-----------------------------------------------------------------------------

class UnresolvedAttackPacket : public BasePacket
{
public:

    NetEntityId m_attacker;
    NetEntityId m_defender;
    NetFloat m_time;
    NetByte m_result;

	NET_BEGIN(UnresolvedAttackPacket)
		NET_REFLECT(m_attacker)
		NET_REFLECT(m_defender)
		NET_REFLECT(m_time)
		NET_REFLECT(m_result)
	NET_END(UnresolvedAttackPacket)

	PACKET_FUNCS(UnresolvedAttackPacket, UnresolvedAttack);

	UnresolvedAttackPacket(UnresolvedAttack& attack)
	{
		m_attacker = attack.Attacker.GetId();
		m_defender = attack.Defender.GetId();
		m_time = attack.Time;
		ASSERT(attack.Result == CombatResult::Miss || attack.Result == CombatResult::Hit);
		m_result = ToByte( attack.Result );
	}
};

//-----------------------------------------------------------------------------

// sent from Client<>Server in lobby
class TeamChangePacket : public BasePacket
{
public:
    NetPlayer m_playerId;
    NetTeam m_teamId;		// Specific team id to change to
	NetBool m_searchForward;	// If team id is Invalid, this is used to decide if we search forward or backwards for the next available team

	NET_BEGIN(TeamChangePacket)
		NET_REFLECT( m_playerId )
		NET_REFLECT( m_teamId )
		NET_REFLECT( m_searchForward )
	NET_END(TeamChangePacket)

    // Todo: do we need to specify who hears what sounds?

	PACKET_FUNCS( TeamChangePacket, TeamChange )

	TeamChangePacket(PlayerId pid, TeamId team)
    {
        m_playerId = pid;
		m_teamId = team;
		m_searchForward = true;
    }

	TeamChangePacket(PlayerId pid, bool searchForward)
	{
		m_playerId = pid;
		m_teamId = TeamId::Invalid;
		m_searchForward = searchForward;
	}
};

//-----------------------------------------------------------------------------
// sent from Server -> Client in lobby
class SetFullLobbyMemberPacket : public BasePacket
{
public:
	NetPlayer m_playerId;
	NetBool m_fullLobbyMember;

	NET_BEGIN(SetFullLobbyMemberPacket)
		NET_REFLECT( m_playerId )
		NET_REFLECT( m_fullLobbyMember )
	NET_END(SetFullLobbyMemberPacket)

	PACKET_FUNCS( SetFullLobbyMemberPacket, SetFullLobbyMember )

	SetFullLobbyMemberPacket(PlayerId pid, bool fullLobbyMember)
	{
		m_playerId = pid;
		m_fullLobbyMember = fullLobbyMember;
	}
};

// Client sends server its local mute list
// Server sends clients the combined mute list
class MuteListPacket : public BasePacket
{
public:
	NetInt64 m_flags;
	
	NET_BEGIN(MuteListPacket)
		NET_REFLECT(m_flags)
	NET_END(MuteListPacket)
	
	PACKET_FUNCS(MuteListPacket, MuteListChange)
	
	MuteListPacket(const class MuteGrid &muteGrid);
	class MuteGrid GetMuteGrid() const;
};

// sent from Client<>Server in lobby or in game
class VoiceDeviceChangePacket : public BasePacket
{
	public:
		NetPlayer m_playerId;
		NetBool m_hasVoiceDevice;
		
		NET_BEGIN(VoiceDeviceChangePacket)
			NET_REFLECT(m_playerId)
			NET_REFLECT(m_hasVoiceDevice)
		NET_END(VoiceDeviceChangePacket)
		
		PACKET_FUNCS(VoiceDeviceChangePacket, VoiceDeviceChange)
		
		VoiceDeviceChangePacket(PlayerId pid, bool hasVoiceDevice)
		{
			m_playerId= pid;
			m_hasVoiceDevice= hasVoiceDevice;
		}
};

// sent from Server->Clients in lobby or in game
class PlayerBootedPacket : public BasePacket
{
	public:
		NetPlayer	m_playerId;
		NetInteger	m_bootReason;

		
		NET_BEGIN(PlayerBootedPacket)
			NET_REFLECT(m_playerId)
			NET_REFLECT(m_bootReason)
		NET_END(PlayerBootedPacket)
		
		PACKET_FUNCS(PlayerBootedPacket, PlayerBooted)
		
		PlayerBootedPacket(PlayerId pid, PlayerBootReason reason )
		{
			m_playerId= pid;
			m_bootReason = reason;
		}
};

//-----------------------------------------------------------------------------

// sent from Server to Client to control PirateBase at startup
class SetTeamPacket : public BasePacket
{
public:

    NetEntityId m_entityId;
    NetTeam m_teamId;

	NET_BEGIN(SetTeamPacket)
		NET_REFLECT(	m_entityId)
		NET_REFLECT(	m_teamId)
	NET_END(SetTeamPacket)

    // Todo: do we need to specify who hears what sounds?

	PACKET_FUNCS( SetTeamPacket, SetTeam )

	SetTeamPacket(EntityId id, TeamId team)
    {
        m_entityId = id;
		m_teamId = team;
    }
};

//-----------------------------------------------------------------------------

// sent from Client<>Server when player clicks a waypoint
class SetWaypointPacket : public BasePacket
{
public:

    NetEntityId m_entityId; // players or frigates
    NetPoint	m_waypoint;

	NET_BEGIN(SetWaypointPacket)
		NET_REFLECT(	m_entityId)
		NET_REFLECT(	m_waypoint)
	NET_END(SetWaypointPacket)

	PACKET_FUNCS( SetWaypointPacket, SetWaypoint )

	SetWaypointPacket(BaseEntity* ship, Point point)
    {
		ASSERT(ship != NULL);
        m_entityId = ship->GetId();
		m_waypoint = point;
    }
};

//-----------------------------------------------------------------------------

// sent from the server to tell clients about entity movement
class SetMovementPacket : public BasePacket
{
public:
	NetEntityId m_entityId; // players or frigates
	NetPoint	m_position; // ship's current position
	NetDirection m_move1; // Direction ship should move from current position
	NetDirection m_move2; // Server prediction of where ship will move after current move

	NET_BEGIN(SetMovementPacket)
		NET_REFLECT( m_entityId )
		NET_REFLECT( m_position )
		NET_REFLECT( m_move1 )
		NET_REFLECT( m_move2 )
	NET_END(SetMovementPacket)

	PACKET_FUNCS( SetMovementPacket, SetMovement )

	SetMovementPacket(BaseEntity* ship, Point currentPosition, Hex::Direction move1, Hex::Direction move2)
    {
		m_entityId = ship->GetId();
		m_position = currentPosition;
		m_move1 = move1;
		m_move2 = move2;
    }
};

//-----------------------------------------------------------------------------

/// <summary>
/// plays a sound effect on remote machines
/// </summary>
class SoundCuePacket : public BasePacket
{
public:

    NetByte m_cueId;
    NetPoint m_point;
	NetTeam m_team;

	NET_BEGIN(SoundCuePacket)
		NET_REFLECT(	m_cueId)
		NET_REFLECT(	m_point)
		NET_REFLECT(	m_team)
	NET_END(SoundCuePacket)

    // Todo: do we need to specify who hears what sounds?

	PACKET_FUNCS( SoundCuePacket, SoundCue )

    SoundCuePacket()
    {
		m_cueId = 0;
		m_point = Point(255,255);
    }
	SoundCuePacket(AudioCue::Id cue, TeamId team, Point position)
    {
        m_cueId = ToByte((int)cue);
		m_team = team;
		m_point = position;
    }
};

//-----------------------------------------------------------------------------

class UpdateEntityPacket : public BasePacket
{
public:

    NetEntityId m_entityId; // players or frigates
    NetByte m_sink; // optional SinkType signal

	NET_BEGIN(UpdateEntityPacket)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_sink)
	NET_END(UpdateEntityPacket)

	PACKET_FUNCS( UpdateEntityPacket, UpdateEntity )

    UpdateEntityPacket(BaseEntity* entity)
    {
        m_entityId = entity->GetId();
		m_sink = 0; // SinkType::None
    }
};

//-----------------------------------------------------------------------------

class RequestShopPurchasePacket : public BasePacket
{
public:
	
	NetPlayer m_shopperId;
    NetPoint m_shopXY;
    NetByte m_itemIndex;

	NET_BEGIN(RequestShopPurchasePacket)
		NET_REFLECT(m_shopperId)
		NET_REFLECT(m_shopXY)
		NET_REFLECT(m_itemIndex)
	NET_END(RequestShopPurchasePacket)

	PACKET_FUNCS( RequestShopPurchasePacket, RequestShopPurchase )

    RequestShopPurchasePacket(PlayerId shopperId, ShopFacet* shop, int itemIndex)
    {
		ASSERT(shopperId != PlayerId::Invalid);
		ASSERT(shop != NULL);
        m_shopperId = shopperId;
        m_shopXY = shop->GetParent()->GetHexPosition();
        m_itemIndex = ToByte(itemIndex);
    }
};

//-----------------------------------------------------------------------------

class ShoppingResponsePacket : public BasePacket
{
public:

	NetPlayer m_shopperId;
    NetBool m_buySuccessful;
    NetByte m_goodId;

	NET_BEGIN(ShoppingResponsePacket)
		NET_REFLECT(m_shopperId)
		NET_REFLECT(m_buySuccessful)
		NET_REFLECT(m_goodId)
	NET_END(ShoppingResponsePacket)

	PACKET_FUNCS( ShoppingResponsePacket, ShoppingResponse )

	ShoppingResponsePacket(PlayerId shopperId, bool buySuccessful, Good good)
    {
		ASSERT(shopperId != PlayerId::Invalid);
        m_shopperId = shopperId;
        m_buySuccessful = buySuccessful;
        m_goodId = good.ToByte();
    }
};

//-----------------------------------------------------------------------------

/// <summary>
/// Note: this only displays FX it does not affect player cargo
/// </summary>
class PickupCargoPacket : public BasePacket
{
public:

    NetPlayer	m_playerId; // which player
    NetPoint	m_point;
    NetResource	m_resourceType;

	NET_BEGIN(PickupCargoPacket)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_point)
		NET_REFLECT(m_resourceType)
	NET_END(PickupCargoPacket)

	PACKET_FUNCS( PickupCargoPacket, PickupCargo )

    PickupCargoPacket(Player* player, Point pos, ResourceType res)
    {
        m_playerId = player->GetPlayerId();
        m_point = pos;
		ASSERT(res != ResourceType::None);
		m_resourceType = res;
    }
};

//-----------------------------------------------------------------------------

/// <summary>
/// Note: this only displays hud FX it does not affect player cargo
/// </summary>
class CargoStolenPacket : public BasePacket
{
public:
	NetTeam m_team;		// which team is being stolen from
	NetResource m_resourceType;	// which resource is being stolen
	NetByte m_count;	// how many are being stolen

	NET_BEGIN(CargoStolenPacket)
		NET_REFLECT(m_team)
		NET_REFLECT(m_resourceType)
		NET_REFLECT(m_count)
	NET_END(CargoStolenPacket)

	PACKET_FUNCS( CargoStolenPacket, CargoStolen )

    CargoStolenPacket(TeamId team, ResourceType res, int count)
    {
		ASSERT_MESSAGE( count > 0, "Shouldn't be sending cargo stolen packets with non-positive count" );
		m_team = team;
		m_resourceType = res;
		m_count = ToByte(count);
    }
};

//-----------------------------------------------------------------------------

class VisualFxPacket : public BasePacket
{
public:

	NetPoint m_point;	// position of entity
	NetByte m_fxType;

	NET_BEGIN(VisualFxPacket)
		NET_REFLECT(m_point)
		NET_REFLECT(m_fxType)
	NET_END(VisualFxPacket)

	PACKET_FUNCS( VisualFxPacket, VisualFx )

    VisualFxPacket(BaseEntity* entity, FxType fxType)
    {
		m_point = entity->GetHexPosition();
		m_fxType = fxType;
    }
};

//-----------------------------------------------------------------------------

class RepairFxPacket : public BasePacket
{
public:

	NetBool m_state;	// on/off
    NetEntityId m_repairId;
    NetEntityId m_entityId;

	NET_BEGIN(RepairFxPacket)
		NET_REFLECT(m_state)
		NET_REFLECT(m_repairId)
		NET_REFLECT(m_entityId)
	NET_END(RepairFxPacket)

	PACKET_FUNCS( RepairFxPacket, RepairFx )

    RepairFxPacket(BaseEntity* repairYard, EntityId entityId, bool state)
    {
		m_state = state;
		m_repairId = repairYard->GetId();
		m_entityId = entityId;
    }
};

//-----------------------------------------------------------------------------

class SpawnCratePacket : public BasePacket
{
public:

    NetEntityId m_entityId;
    NetPoint m_point;
    NetResource m_resourceType;
    NetByte m_resourceCount;

	NET_BEGIN(SpawnCratePacket)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_point)
		NET_REFLECT(m_resourceType)
		NET_REFLECT(m_resourceCount)
	NET_END(SpawnCratePacket)

	PACKET_FUNCS( SpawnCratePacket, SpawnCrate )

    SpawnCratePacket(EntityId entityId, Point pos, ResourceType res, int count)
    {
		ASSERT(entityId != EntityId::Invalid);
		ASSERT(res != ResourceType::None);
        m_entityId = entityId;
        m_point = pos;
		m_resourceType = res;
        m_resourceCount = ToByte(count);
    }
};

//-----------------------------------------------------------------------------

class SpawnEntityPacket : public BasePacket
{
public:

    NetEntityId m_entityId;
    NetPoint m_point;
    NetByte m_spawnType;
	NetPlayer m_owner; // optional (ex. bomb owner)

	NET_BEGIN(SpawnEntityPacket)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_point)
		NET_REFLECT(m_spawnType)
		NET_REFLECT(m_owner)
	NET_END(SpawnEntityPacket)

	PACKET_FUNCS( SpawnEntityPacket, SpawnEntity )

    enum SpawnType
    {
        None,
		Bomb,			// Magic Card (PowderKeg)
        Frigate,
        Whirlpool,		// Magic Card (Whirlpool)
    };

    SpawnType DecodeSpawnType()
    {
        return SpawnType(m_spawnType.m_value);
    }

	SpawnEntityPacket(EntityId entityId, Point pos, SpawnType type, PlayerId owner = PlayerId::Invalid )
    {
		ASSERT(entityId != EntityId::Invalid);
        m_entityId = entityId;
        m_point = pos;
		ASSERT(type != SpawnType::None);
        m_spawnType = (byte)type;
		m_owner = owner;
    }
};

//-----------------------------------------------------------------------------

class SpawnVillagePacket : public BasePacket
{
public:

    NetEntityId m_entityId;
    NetPoint m_point;
    NetByte m_workers; // direction bits 

	NET_BEGIN(SpawnVillagePacket)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_point)
		NET_REFLECT(m_workers)
	NET_END(SpawnVillagePacket)

	PACKET_FUNCS( SpawnVillagePacket, SpawnVillage )

	SpawnVillagePacket(EntityId entityId, Point pos, HexDirectionList& workers)
    {
		ASSERT(entityId != EntityId::Invalid);
        m_entityId = entityId;
        m_point = pos;
		m_workers = workers.ToBits();
    }
};

//-----------------------------------------------------------------------------

class UpdateCargoPacket : public BasePacket
{
public:

	NetTeam		m_teamId;
    NetByte		Gold;
    NetByte		Rum;
    NetByte		Wood;

	NET_BEGIN(UpdateCargoPacket)
		NET_REFLECT(m_teamId)
		NET_REFLECT(Gold)
		NET_REFLECT(Rum)
		NET_REFLECT(Wood)
	NET_END(UpdateCargoPacket)

	PACKET_FUNCS( UpdateCargoPacket, UpdateCargo )

	UpdateCargoPacket(TeamId teamId, int gold, int wood, int rum)
    {
		ASSERT(teamId != TeamId::Invalid);
        m_teamId = teamId;
        Gold = ToByte(gold);
        Rum  = ToByte(rum);
        Wood = ToByte(wood);
    }
};

//-----------------------------------------------------------------------------

class ResourceProductionPacket : public BasePacket
{
public:
	NetTeam m_teamId;
	NetResource m_resourceType; //ResourceType

	NET_BEGIN(ResourceProductionPacket)
		NET_REFLECT(m_teamId)
		NET_REFLECT(m_resourceType)
	NET_END(ResourceProductionPacket)

	PACKET_FUNCS( ResourceProductionPacket, ResourceProduction )

	ResourceProductionPacket( TeamId teamId, ResourceType res )
	{
		ASSERT(res != ResourceType::None && teamId != TeamId::Invalid );
		m_teamId = teamId;
		m_resourceType = res;
	}
};

//-----------------------------------------------------------------------------

class UpdateWorkersPacket : public BasePacket
{
public:

    NetPoint m_entityXY;	// building location
    NetByte m_workers;		// direction bits 

	NET_BEGIN(UpdateWorkersPacket)
		NET_REFLECT(m_entityXY)
		NET_REFLECT(m_workers)
	NET_END(UpdateWorkersPacket)

	PACKET_FUNCS(UpdateWorkersPacket, UpdateWorkers)

    UpdateWorkersPacket()
    {
		m_entityXY = Point(255,255);
		m_workers = 0;
    }
    UpdateWorkersPacket(Point pos, HexDirectionList& workers)
    {
        m_entityXY = pos;
		m_workers = workers.ToBits();
    }
};

//-----------------------------------------------------------------------------

class UpdateCapturePacket : public BasePacket
{
public:

    NetEntityId m_entityId;
    NetByte m_percentage; // 0..100
	NetFloat m_speed;
	NetTeam m_teamCaptor;
	NetByte m_playerCapturingFlags;

	NET_BEGIN(UpdateCapturePacket)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_percentage)
		NET_REFLECT(m_speed)
		NET_REFLECT(m_teamCaptor)
		NET_REFLECT(m_playerCapturingFlags)
	NET_END(UpdateCapturePacket)

	PACKET_FUNCS(UpdateCapturePacket, UpdateCapture)

    UpdateCapturePacket(EntityId building, float pct, float speed, TeamId captor, int capturingFlags)
    {
        m_entityId = building;
		int val = int(100*pct);
		m_percentage = Math::Clamp<int>(val,0,100);
		m_speed = speed;
		m_teamCaptor = captor;
		m_playerCapturingFlags = capturingFlags;
    }

	float GetPercentage() const
	{
		return (BYTE)m_percentage / 100.0f;
	}

	float GetSpeed() const
	{
		return m_speed;
	}
};

//-----------------------------------------------------------------------------

#include "Facets\AIFacet.h"

class UpdatePlayerPacket : public BasePacket
{
public:

	NetPlayer m_playerId;
	NetByte m_card;
	NetByte m_armor;
	NetByte m_cannon;
	NetByte m_speed;
	NetByte m_characterId; // selecting AI characters needs to send this

	NET_BEGIN(UpdatePlayerPacket)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_card)
		NET_REFLECT(m_armor)
		NET_REFLECT(m_cannon)
		NET_REFLECT(m_speed)
		NET_REFLECT(m_characterId)
	NET_END(UpdatePlayerPacket)

	PACKET_FUNCS(UpdatePlayerPacket, UpdatePlayer);

	static const int InvalidAI = 255;

	UpdatePlayerPacket( Player *player )
	{
		m_playerId = player->GetPlayerId();
		m_card = (byte)player->GetCard().Type;
		m_armor = player->GetNumUpgrades( Good::ShipArmor );
		m_cannon = player->GetNumUpgrades( Good::ShipCannon );
		m_speed = player->GetNumUpgrades( Good::ShipSpeed );
		AIFacet* ai = player->GetShip()->GetFacet<AIFacet>();
		int id = (ai != NULL) ? ai->GetCharacter()->GetId() : InvalidAI;
		m_characterId = id;
	}
};

//-----------------------------------------------------------------------------

class RequestUseCardPacket : public BasePacket
{
public:

	NetPlayer m_playerId;
	NetPoint m_cursorXY; // optional for some curses

	NET_BEGIN(RequestUseCardPacket)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_cursorXY)
	NET_END(RequestUseCardPacket)

	PACKET_FUNCS(RequestUseCardPacket, RequestUseCard);

	RequestUseCardPacket( Player *player )
	{
		m_playerId = player->GetPlayerId();
		m_cursorXY = player->GetCursorHexPosition();
	}
};

//-----------------------------------------------------------------------------

// response to RequestUseCardPacket
class UseCardPacket : public BasePacket
{
public:

	NetPlayer m_playerId;
	NetTeam   m_targetId;
	NetByte   m_result; // CurseCard::Result -> 0=failed, 1=used, 2=cancel

	NET_BEGIN(UseCardPacket)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_targetId)
		NET_REFLECT(m_result)
	NET_END(UseCardPacket)

	PACKET_FUNCS(UseCardPacket, UseCard);

	UseCardPacket( Player *player, TeamId target, byte result )
	{
		m_playerId = (player != NULL) ? player->GetPlayerId() : PlayerId::Invalid;
		m_targetId = target;
		m_result = result;
	}
};

//-----------------------------------------------------------------------------

// aka. GhostShip card
class SetInvisiblePacket : public BasePacket
{
public:

	NetPlayer m_playerId;
	NetByte   m_state;     // 0=off, 1=on, 2=flicker?

	NET_BEGIN(SetInvisiblePacket)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_state)
	NET_END(SetInvisiblePacket)

	PACKET_FUNCS(SetInvisiblePacket, SetInvisible);

	SetInvisiblePacket( Player *player, byte state )
	{
		m_playerId = (player != NULL) ? player->GetPlayerId() : PlayerId::Invalid;
		m_state = state;
	}
};

//-----------------------------------------------------------------------------

class RequestSessionModifyPacket : public BasePacket
{
public:

	NET_BEGIN(RequestSessionModifyPacket)
	NET_END(RequestSessionModifyPacket)

	PACKET_FUNCS(RequestSessionModifyPacket, RequestSessionModify);

	RequestSessionModifyPacket( XNKID sessionId )
	{
		// session Id not used, but it could be
	}
};

class SessionModifyPacket : public BasePacket
{
public:
	NetInteger m_flags;
	NetByte m_publicSlots;
	NetByte m_privateSlots;

	NET_BEGIN(SessionModifyPacket)
		NET_REFLECT(m_flags)
		NET_REFLECT(m_publicSlots)
		NET_REFLECT(m_privateSlots)
	NET_END(SessionModifyPacket)

	PACKET_FUNCS(SessionModifyPacket, SessionModify);

	SessionModifyPacket( XNKID sessionId, DWORD dwFlags, DWORD dwMaxPublicSlots, DWORD dwMaxPrivateSlots )
	{
		m_flags = dwFlags;
		m_publicSlots = ToByte( dwMaxPublicSlots );
		m_privateSlots = ToByte( dwMaxPrivateSlots );
	}
};

//-----------------------------------------------------------------------------

class SetBuildingUpgradeLevelPacket : public BasePacket
{
public:
	NetEntityId m_entityId;
	NetByte m_upgradeLevel;

	NET_BEGIN(SetBuildingUpgradeLevelPacket)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_upgradeLevel)
	NET_END(SetBuildingUpgradeLevelPacket)

	PACKET_FUNCS(SetBuildingUpgradeLevelPacket, SetBuildingUpgradeLevel);

	SetBuildingUpgradeLevelPacket(BuildingFacet *building, TownUpgrade::Enum upgradeLevel)
    {
        m_entityId = building->GetParent()->GetId();
		m_upgradeLevel = TownUpgrade::ToByte(upgradeLevel);
    }

	TownUpgrade::Enum GetUpgradeLevel() const
	{
		return TownUpgrade::FromByte(m_upgradeLevel);
	}
};

//-----------------------------------------------------------------------------

// Todo: this Init happens in lobby when most of this data is unused?
class InitPlayerPacket : public BasePacket
{
public:

	NetPlayer m_playerId;
    NetEntityId m_entityId;
    NetTeam m_teamId;
    NetBool m_onServer;		// player is on the host machine
	NetBool m_hasVoiceDevice;
	NetXuid m_xuid;
    NetGamerTag m_gamerTag;
	NetByte m_characterId;
	NetBool m_fullMember;
	// These values were used by the Join-In-Progress feature (cut)
    //NetPoint m_shipPos;
    //NetByte m_direction;
    //NetByte m_card;
    //NetPoint m_waypoint;

	NET_BEGIN(InitPlayerPacket)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_teamId)
		NET_REFLECT(m_onServer)
		NET_REFLECT(m_hasVoiceDevice)
		NET_REFLECT(m_xuid)
		NET_REFLECT(m_gamerTag)
		NET_REFLECT(m_characterId)
		NET_REFLECT(m_fullMember)
		//NET_REFLECT(m_shipPos)
		//NET_REFLECT(m_direction)
		//NET_REFLECT(m_card)
		//NET_REFLECT(m_waypoint)
	NET_END(InitPlayerPacket)

	PACKET_FUNCS( InitPlayerPacket, InitPlayer )

	static const int InvalidAI = 255;

    InitPlayerPacket(Player* player)
    {
		m_playerId = player->GetPlayerId();
		BaseEntity *ship = player->GetShip();
		ASSERT_MESSAGE( ship != NULL, "Bug 440\n Player should always have a ship.  Repro steps for this are not known.  Please add details to this bug!" );
		m_entityId = ship->GetId();
        m_teamId = player->GetTeam();
        m_onServer= player->IsLocal() ? Network.IsServer() : false;
		m_hasVoiceDevice = player->HasVoiceDevice();
		m_xuid = player->GetXuid();
        m_gamerTag = player->GetGamerTag();
		m_fullMember = player->IsFullLobbyMember();

		AIFacet* ai = player->GetShip()->GetFacet<AIFacet>();
		int id = (ai != NULL) ? ai->GetCharacter()->GetId() : InvalidAI;
		m_characterId = id;

        //m_shipPos = player->GetHexPosition();
        //m_direction = 0; //Todo: player.TargetAngle;
        //m_card = (byte)player->GetCardType();
        //m_waypoint = player->GetDestination();
    }
};

//-----------------------------------------------------------------------------

// sent from Server to Clients when game starts
class RelocatePlayerPacket : public BasePacket
{
public:

	NetPlayer m_playerId;
    NetPoint m_shipPos;
    NetByte m_direction; // Todo: any reason for a floating-point angle?

	NET_BEGIN(RelocatePlayerPacket)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_shipPos)
		NET_REFLECT(m_direction)
	NET_END(RelocatePlayerPacket)

	PACKET_FUNCS(RelocatePlayerPacket, RelocatePlayer);

    RelocatePlayerPacket(Player* player, Point hexPos)
    {
		m_playerId = player->GetPlayerId();
        m_shipPos = hexPos;
        m_direction = 0; //Todo: player.TargetAngle;
    }
};

//-----------------------------------------------------------------------------

// sent from Server to Clients when object enters whirlpool
class TeleportPacket : public BasePacket
{
public:

	NetEntityId m_entityId;
    NetPoint m_position;

	NET_BEGIN(TeleportPacket)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_position)
	NET_END(TeleportPacket)

	PACKET_FUNCS(TeleportPacket, Teleport);

    TeleportPacket(BaseEntity* entity, const Point& hexPos)
    {
		m_entityId = entity->GetId();
        m_position = hexPos;
    }
};

//-----------------------------------------------------------------------------

class UpdateCombatFacetPacket : public BasePacket
{
public:

    NetEntityId m_entityId;
    NetTeam m_teamId;
    NetByte m_cannons;
    NetByte m_health;
    NetByte m_maxHealth;
    NetFloat m_speed;		// Todo: could reduce format with 8.8 format?

	NET_BEGIN(UpdateCombatFacetPacket)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_teamId)
		NET_REFLECT(m_cannons)
		NET_REFLECT(m_health)
		NET_REFLECT(m_maxHealth)
		NET_REFLECT(m_speed)
	NET_END(UpdateCombatFacetPacket)

	PACKET_FUNCS( UpdateCombatFacetPacket, UpdateCombatFacet )

    UpdateCombatFacetPacket(BaseEntity* entity)
    {
        CombatFacet* combat = entity->GetFacet<CombatFacet>();
		ASSERT(combat != NULL);
		ASSERT(entity->GetId() != EntityId::Invalid);
        m_entityId = entity->GetId();
        m_teamId = combat->GetTeam();
        m_cannons = combat->GetCannons();
        m_health = combat->GetHealth();
        m_maxHealth = combat->GetMaxHealth();
        m_speed = combat->GetSpeed();
    }
};

//-----------------------------------------------------------------------------

class SetHealthPacket : public BasePacket
{
public:

    NetEntityId m_entityId;
    NetByte m_health;

	NET_BEGIN(SetHealthPacket)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_health)
	NET_END(SetHealthPacket)

	PACKET_FUNCS( SetHealthPacket, SetHealth )

    SetHealthPacket(BaseEntity* entity)
    {
		ASSERT(entity != NULL);
        CombatFacet* combat = entity->GetFacet<CombatFacet>();
		ASSERT(combat != NULL);
		ASSERT(entity->GetId() != EntityId::Invalid);
        m_entityId = entity->GetId();
        m_health = combat->GetHealth();
    }

    SetHealthPacket(EntityId entityId, int health)
    {
		ASSERT(entityId != EntityId::Invalid);
        m_entityId = entityId;
		ASSERT(health >= 0 && health <= 255);
        m_health = health;
    }

    SetHealthPacket(CombatFacet* combat)
    {
		ASSERT(combat != NULL);
		BaseEntity* entity = combat->GetParent();
		ASSERT(entity->GetId() != EntityId::Invalid);
        m_entityId = entity->GetId();
        m_health = combat->GetHealth();
	}
};

//-----------------------------------------------------------------------------

struct JoinRequestTypeEnum
{
	enum Enum
	{
		DisconnectIfFail,
		StayConnectedIfFail
	};
};
typedef JoinRequestTypeEnum::Enum JoinRequestType;

typedef std::vector<BYTE> UserList;

class JoinRequestPacket : public BasePacket
{
public:

	NetInteger m_versionId;
	NetAddress m_address;
	NetByte m_joinRequestType;
	NetByte m_controller[4];	// UserIndex or Controller = 0..3
	NetXuid m_xuid[4];
    NetGamerTag m_gamerTag[4];

	NET_BEGIN(JoinRequestPacket)
		NET_REFLECT(m_versionId)
		NET_REFLECT(m_address)
		NET_REFLECT(m_joinRequestType)
		NET_REFLECT(m_controller[0])
		NET_REFLECT(m_controller[1])
		NET_REFLECT(m_controller[2])
		NET_REFLECT(m_controller[3])
		NET_REFLECT(m_xuid[0])
		NET_REFLECT(m_xuid[1])
		NET_REFLECT(m_xuid[2])
		NET_REFLECT(m_xuid[3])
		NET_REFLECT(m_gamerTag[0])
		NET_REFLECT(m_gamerTag[1])
		NET_REFLECT(m_gamerTag[2])
		NET_REFLECT(m_gamerTag[3])
	NET_END(JoinRequestPacket)

	PACKET_FUNCS( JoinRequestPacket, JoinRequest )

	JoinRequestPacket(UserList &users, const XNKID& sessionId, const XNADDR& xna, JoinRequestType joinType);

	JoinRequestType GetJoinRequestType() const
	{
		return (JoinRequestType)m_joinRequestType.ToByte();
	}

	unsigned GetVersion() const
	{
		return (unsigned)m_versionId.ToInt();
	}
};

//-----------------------------------------------------------------------------

struct JoinDenyReasonEnum
{
	enum Enum
	{
		None,			// No reason (unset)
		Unknown,		// Denied for an unknown reason
		AlreadyJoined,	// Player is already in the game
		GameStarted,	// Server isn't in the lobby anymore
		LobbyFull,		// Lobby is already full
		NoConnection,	// Server doesn't have a connection to client
		WrongVersion,	// Clients and server are incompatible versions

		MultiplayerBlocked,	// A local profile has multiplayer disabled
		UserContentBlocked,	// A local profile has user created content disabled
	};
};
typedef JoinDenyReasonEnum::Enum JoinDenyReason;

class JoinDenyPacket : public BasePacket
{
public:
	NetByte m_joinDenyReason;
	NetByte m_joinRequestType;

	NET_BEGIN(JoinDenyPacket)
		NET_REFLECT(m_joinDenyReason)
		NET_REFLECT(m_joinRequestType)
	NET_END(JoinDenyPacket)

	PACKET_FUNCS(JoinDenyPacket, JoinDeny);

	JoinDenyPacket( JoinRequestType requestType, JoinDenyReason denyReason )
	{
		m_joinDenyReason = (BYTE)denyReason;
		m_joinRequestType = (BYTE)requestType;
	}

	JoinDenyReason GetJoinDenyReason() const
	{
		return (JoinDenyReason)m_joinDenyReason.ToByte();
	}

	JoinRequestType GetJoinRequestType() const
	{
		return (JoinRequestType)m_joinRequestType.ToByte();
	}
};

//-----------------------------------------------------------------------------

// Todo: JoinAckPacket?
class JoinGamePacket : public BasePacket
{
public:

	NetTeam m_teamId;			// TeamId = 0..16
	NetPlayer m_playerId;		// PlayerId = 0..16
	NetByte m_userIndex;		// controller = 0..3 --> Todo: merge with PlayerId!
	NetEntityId m_entityId;		// EntityId of player's ship
	NetPoint m_shipPos;			// Hex coordinates
	NetGamerTag m_gamerTag;		// note: the Server may rename you to resolve collisions?
	NetByte m_matchmakingMatchType;	// Matchmaking game type of the server you're joining (used when joining matchmaking via presence)

	NET_BEGIN(JoinGamePacket)
		NET_REFLECT(m_teamId)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_userIndex)
		NET_REFLECT(m_entityId)
		NET_REFLECT(m_shipPos)
		NET_REFLECT(m_gamerTag)
		NET_REFLECT(m_matchmakingMatchType)
	NET_END(JoinGamePacket)

	PACKET_FUNCS(JoinGamePacket, JoinGame);

	JoinGamePacket(Player* player);
};

//-----------------------------------------------------------------------------

class LeaveGamePacket : public BasePacket
{
public:

    NetPlayer m_playerId;
    // Todo: reason... quit, crash, timeout, etc?

	NET_BEGIN(LeaveGamePacket)
		NET_REFLECT(m_playerId)
	NET_END(LeaveGamePacket)

	PACKET_FUNCS(LeaveGamePacket, LeaveGame);

    LeaveGamePacket(Player* player)
    {
        m_playerId = player->GetPlayerId();
    }
};

//-----------------------------------------------------------------------------

class RequestLeaveGamePacket : public BasePacket
{
public:
	NetPlayer m_playerId;

	NET_BEGIN(RequestLeaveGamePacket)
		NET_REFLECT(m_playerId)
	NET_END(RequestLeaveGamePacket)

	PACKET_FUNCS(RequestLeaveGamePacket, RequestLeaveGame);

	RequestLeaveGamePacket( Player *player )
	{
		m_playerId = player->GetPlayerId();
	}
};


//-----------------------------------------------------------------------------

class GameOverPacket : public BasePacket
{
public:

    NetTeam m_teamId;	// winning team

	NET_BEGIN(GameOverPacket)
		NET_REFLECT(m_teamId)
	NET_END(GameOverPacket)

	PACKET_FUNCS(GameOverPacket, GameOver);

    GameOverPacket(TeamId winner)
    {
        m_teamId = winner;
    }
};

//-----------------------------------------------------------------------------

class UpdateStatsPacket : public BasePacket
{
public:

	NetPlayer m_playerId;
	NetByte m_stat;
	NetInteger m_value;

	NET_BEGIN(UpdateStatsPacket)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_stat)			// Todo: if num values is small send the whole array?
		NET_REFLECT(m_value)
	NET_END(UpdateStatsPacket)

	PACKET_FUNCS(UpdateStatsPacket, UpdateStats);

	UpdateStatsPacket(PlayerId player, int stat, int value)
	{
		m_playerId = player;
		m_stat = stat;
		m_value = value;
	}
};

//-----------------------------------------------------------------------------

class SetMapPacket : public BasePacket
{
public:

	NetMap m_mapId;

	NET_BEGIN(SetMapPacket)
		NET_REFLECT(m_mapId)
	NET_END(SetMapPacket)

	PACKET_FUNCS(SetMapPacket, SetMap);

	SetMapPacket(const MapId& map)
	{
		m_mapId = map;
	}
};

//-----------------------------------------------------------------------------

// sent from Client to Server to request User maps
class RequestMapPacket : public BasePacket
{
public:

	NetMap m_mapId;

	NET_BEGIN(RequestMapPacket)
		NET_REFLECT(m_mapId)
	NET_END(RequestMapPacket)

	PACKET_FUNCS(RequestMapPacket, RequestMap);

	RequestMapPacket(const MapId& map)
	{
		m_mapId = map;
	}
};

// sent from Server back to Client
class SendMapPacket : public BasePacket
{
public:

	NetMap m_mapId;
	NetRawData m_file; // compressed map file
	
	NET_BEGIN(SendMapPacket)
		NET_REFLECT(m_mapId)
		NET_REFLECT(m_file)
	NET_END(SendMapPacket)

	PACKET_FUNCS(SendMapPacket, SendMap);

	bool IsValid()
	{
		return (m_file.GetSize() > 0);
	}

	SendMapPacket(const MapId& map, const MapFile& mapFile);

	// unpack the file and store in reader buffer
	void GetData(BinaryReader& reader) const;
};

//-----------------------------------------------------------------------------

class HeartbeatPacket : public BasePacket
{
public:

	NetShort m_heartbeatId;

	NET_BEGIN(HeartbeatPacket)
		NET_REFLECT(m_heartbeatId)
	NET_END(HeartbeatPacket)

	PACKET_FUNCS(HeartbeatPacket, Heartbeat);

	HeartbeatPacket(short heartbeatId)
	{
		m_heartbeatId = heartbeatId;
	}
};

class HeartbeatAckPacket : public BasePacket
{
public:

	NetShort m_heartbeatId;

	NET_BEGIN(HeartbeatAckPacket)
		NET_REFLECT(m_heartbeatId)
	NET_END(HeartbeatAckPacket)

	PACKET_FUNCS(HeartbeatAckPacket, HeartbeatAck);

	HeartbeatAckPacket(short heartbeatId)
	{
		m_heartbeatId = heartbeatId;
	}
};

//-----------------------------------------------------------------------------

class JoinNewSessionPacket : public BasePacket
{
public:

	NetAddress m_address;

	NET_BEGIN(JoinNewSessionPacket)
		NET_REFLECT(m_address)
	NET_END(JoinNewSessionPacket)

	PACKET_FUNCS(JoinNewSessionPacket, JoinNewSession);

	JoinNewSessionPacket(const XSESSION_INFO &info)
	{
#ifdef _DEBUG
		__asm int 3;
#endif
		// Note: operator= accepts/sets two values
		m_address = info.hostAddress;
		m_address = info.sessionID;
	}
};

//-----------------------------------------------------------------------------

class StartArbitrationPacket : public BasePacket
{
public:
	NetInt64 m_arbitrationNonce;

	NET_BEGIN(StartArbitrationPacket)
		NET_REFLECT(m_arbitrationNonce)
	NET_END(StartArbitrationPacket)

	PACKET_FUNCS(StartArbitrationPacket, StartArbitration);

	StartArbitrationPacket(ULONGLONG arbitrationNonce)
	{
		m_arbitrationNonce = arbitrationNonce;
	}
};

//-----------------------------------------------------------------------------

class ArbitrationRegisterResultPacket : public BasePacket
{
public:
	NetBool m_success;

	NET_BEGIN(ArbitrationRegisterResultPacket)
		NET_REFLECT(m_success)
	NET_END(ArbitrationRegisterResultPacket)

	PACKET_FUNCS(ArbitrationRegisterResultPacket, ArbitrationRegisterResult);

	ArbitrationRegisterResultPacket(bool success)
	{
		m_success = success;
	}
};

//-----------------------------------------------------------------------------

class MigrateSessionPacket : public BasePacket
{
public:
	NetAddress m_address;
	NetXNKEY m_keyExchangeKey;

	NET_BEGIN(MigrateSessionPacket)
		NET_REFLECT(m_address)
		NET_REFLECT(m_keyExchangeKey)
	NET_END(MigrateSessionPacket)

	PACKET_FUNCS(MigrateSessionPacket, MigrateSession);

	MigrateSessionPacket(const PXSESSION_INFO info)
	{
		// Note: operator= accepts/sets two values
		m_address = info->sessionID;
		m_address = info->hostAddress;

		m_keyExchangeKey = info->keyExchangeKey;
	}
};

//-----------------------------------------------------------------------------

class DesignateSuccessorPacket : public BasePacket
{
public:
	NetAddress m_address;
	NetXNKEY m_keyExchangeKey;

	NET_BEGIN(DesignateSuccessorPacket)
		NET_REFLECT(m_address)
		NET_REFLECT(m_keyExchangeKey)
	NET_END(DesignateSuccessorPacket)

	PACKET_FUNCS(DesignateSuccessorPacket, DesignateSuccessor);

	DesignateSuccessorPacket(const PXSESSION_INFO info)
	{
		// Note: operator= accepts/sets two values
		m_address = info->sessionID;
		m_address = info->hostAddress;

		m_keyExchangeKey = info->keyExchangeKey;
	}
};

//-----------------------------------------------------------------------------

class QosRequestPacket : public BasePacket
{
public:
	// id server uses to pair up QosRequest with Results
	NetByte m_pingId;
	// Address of box client should perform Qos ping on
	NetAddress m_address;
	NetXNKEY m_keyExchangeKey;

	NET_BEGIN(QosRequestPacket)
		NET_REFLECT(m_pingId)
		NET_REFLECT(m_address)
		NET_REFLECT(m_keyExchangeKey)
	NET_END(QosRequestPacket)

	PACKET_FUNCS(QosRequestPacket, QosRequest);

	QosRequestPacket(BYTE pingId, const PXSESSION_INFO info)
	{
		m_pingId = pingId;

		// Note: operator= accepts/sets two values
		m_address = info->sessionID;
		m_address = info->hostAddress;

		m_keyExchangeKey = info->keyExchangeKey;
	}
};

class QosResultsPacket : public BasePacket
{
public:
	NetByte m_pingId;
	NetByte m_qosScore;

	NET_BEGIN(QosResultsPacket)
		NET_REFLECT(m_pingId)
		NET_REFLECT(m_qosScore)
	NET_END(QosResultsPacket)

	PACKET_FUNCS(QosResultsPacket, QosResults);

	QosResultsPacket(BYTE pingId, BYTE qosScore)
	{
		m_pingId = pingId;
		m_qosScore = qosScore;
	}
};

//-----------------------------------------------------------------------------

class GameSettingsPacket : public BasePacket
{
public:

	NetMap m_mapFile;
	NetByte m_townPoints;
	NetByte m_timeLimit; // minutes
	NetBool m_allowTies;
	NetByte m_initSpeed;
	NetByte m_initArmor;
	NetByte m_initCannons;
	NetByte m_gold;
	NetByte m_rum;
	NetByte m_wood;
	NetByte m_spawnCrates;
	NetByte m_spawnVillages;
	NetByte m_spawnFrigates;
	NetByte m_curses;
	NetByte m_maxShipUpgrades;
	NetByte m_maxTownUpgrades;
	NetByte m_skyIndex;

	NET_BEGIN(GameSettingsPacket)
		NET_REFLECT(m_mapFile)
		NET_REFLECT(m_townPoints)
		NET_REFLECT(m_timeLimit)
		NET_REFLECT(m_allowTies)
		NET_REFLECT(m_initSpeed)
		NET_REFLECT(m_initArmor)
		NET_REFLECT(m_initCannons)
		NET_REFLECT(m_gold)
		NET_REFLECT(m_rum)
		NET_REFLECT(m_wood)
		NET_REFLECT(m_spawnCrates)
		NET_REFLECT(m_spawnVillages)
		NET_REFLECT(m_spawnFrigates)
		NET_REFLECT(m_curses)
		NET_REFLECT(m_maxShipUpgrades)
		NET_REFLECT(m_maxTownUpgrades)
		NET_REFLECT(m_skyIndex)
	NET_END(GameSettingsPacket)

	PACKET_FUNCS(GameSettingsPacket, GameSettings);

	GameSettingsPacket(const MapId& mapId, const GameSettings& settings)
	{
		m_mapFile = mapId;
		m_townPoints = settings.TownPoints;
		m_timeLimit = settings.TimeLimit;
		m_allowTies = settings.AllowTies;
		m_initSpeed = settings.InitialSpeed;
		m_initArmor = settings.InitialArmor;
		m_initCannons = settings.InitialCannons;
		m_gold = settings.Gold;
		m_rum = settings.Rum;
		m_wood = settings.Wood;
		m_spawnCrates = settings.SpawnCrates;
		m_spawnVillages = settings.SpawnVillages;
		m_spawnFrigates = settings.SpawnFrigates;
		m_curses = settings.Curses;
		m_maxShipUpgrades = settings.MaxShipUpgrades;
		m_maxTownUpgrades = settings.MaxTownUpgrades;
		m_skyIndex = settings.SkyIndex;
	}
};

//-----------------------------------------------------------------------------

class AwardAchievementPacket : public BasePacket
{
public:
	NetPlayer	m_playerId;
	NetByte		m_Achievement;

	NET_BEGIN(AwardAchievementPacket)
		NET_REFLECT(m_playerId)
		NET_REFLECT(m_Achievement)
	NET_END(AwardAchievementPacket)

	PACKET_FUNCS(AwardAchievementPacket, AwardAchievement);

	AwardAchievementPacket( PlayerId pid, Achievement achievement )
	{
		m_playerId = pid;
		m_Achievement = achievement;
	}
};

	class HudMessage
	{
	public:

		enum IconEnum
		{
			None,
			CaptureTown,
			UpgradeTown,
			UpgradeShip,
			CurseBomb,
			CurseWhirlpool,
			CurseGhost,
			CurseGold,
			CurseRum,
			CurseWood,
			FirstBlood, // Town was at 100% health and just took damage
		};

		IconEnum m_icon;
		TeamId   m_teamId;
		unsigned m_idsYou;
		unsigned m_idsPlayer;
		EntityId m_entity1;
		EntityId m_entity2;
	};

class HudMessagePacket : public BasePacket
{
public:
	NetByte		m_icon;
	NetTeam		m_teamId; // which team can see message (Invalid = everyone)
	NetShort	m_idsYou;
	NetShort	m_idsPlayer;
	NetEntityId	m_entity1;
	NetEntityId	m_entity2;

	NET_BEGIN(HudMessagePacket)
		NET_REFLECT(m_icon)
		NET_REFLECT(m_teamId)
		NET_REFLECT(m_idsYou)
		NET_REFLECT(m_idsPlayer)
		NET_REFLECT(m_entity1)
		NET_REFLECT(m_entity2)
	NET_END(HudMessagePacket)

	PACKET_FUNCS(HudMessagePacket, HudMessage);

	HudMessagePacket( const class HudEvent& hev );
};


//-----------------------------------------------------------------------------

class GSVoicePacket : public BasePacket
{
public:

	NetXuid			m_source;
	ByteStream		m_data;

	NET_BEGIN(GSVoicePacket)
		NET_REFLECT(m_source)
	NET_END(GSVoicePacket)

	PACKET_FUNCS(GSVoicePacket, GSVoice);

	GSVoicePacket( CONST BYTE * data, DWORD size, GVSource source )
	{
		m_source = source;
		m_data.WriteBlock( data, size );
	}

	GVSource GetGVSource( void ) const
	{
		return (XUID) m_source;
	}

	const GVByte * GetVoiceData( void ) const
	{
		return m_data.GetData() + sizeof( GVFrameStamp );
	}

	int GetVoiceDataSize( void ) const
	{
		return m_data.GetSize() - sizeof( GVFrameStamp );
	}

	GVFrameStamp GetGVFrameStamp( void ) const
	{
		GVFrameStamp * frameStamp = (GVFrameStamp *) m_data.GetData();
		return *frameStamp;
	}
};

class ChatPacket : public BasePacket
{
public:
	NET_BEGIN( ChatPacket )
	NET_END( ChatPacket )

	PACKET_FUNCS(ChatPacket, Chat);

};

//

class CDKeyChallengePacket : public BasePacket
{
public:
	NetString m_string;

	NET_BEGIN(CDKeyChallengePacket)
		NET_REFLECT( m_string )
	NET_END(CDKeyChallengePacket)

	PACKET_FUNCS(CDKeyChallengePacket, CDKeyChallenge);

	CDKeyChallengePacket( const char* string ) 
	{
		m_string = string;
	}
};

class CDKeyResponsePacket : public BasePacket
{
public:
	NetString m_string;

	NET_BEGIN(CDKeyResponsePacket)
		NET_REFLECT( m_string )
	NET_END(CDKeyResponsePacket)

	PACKET_FUNCS(CDKeyResponsePacket, CDKeyResponse);

	CDKeyResponsePacket( const char * string )
	{
		m_string = string;
	}
};

class CDKeyReauthChallengePacket : public BasePacket
{
public:
	NetString m_string;

	NET_BEGIN(CDKeyReauthChallengePacket)
		NET_REFLECT( m_string )
	NET_END(CDKeyReauthChallengePacket)

	PACKET_FUNCS(CDKeyReauthChallengePacket, CDKeyReauthChallenge);

	CDKeyReauthChallengePacket( const char * string )
	{
		m_string = string;
	}
};

class CDKeyReauthResponsePacket : public BasePacket
{
public:
	NetString m_string;

	NET_BEGIN(CDKeyReauthResponsePacket)
		NET_REFLECT( m_string )
	NET_END(CDKeyReauthResponsePacket)

	PACKET_FUNCS(CDKeyReauthResponsePacket, CDKeyReauthResponse);

	CDKeyReauthResponsePacket( const char * string )
	{
		m_string = string;
	}
};

//-----------------------------------------------------------------------------

typedef void MISSING_SEMI_COLON; // trap for missing semi-colon errors.
