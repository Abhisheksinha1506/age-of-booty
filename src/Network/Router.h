#pragma once
#include "Audio.h"
#include "Facets\CombatFacet.h"
#include "Player\PlayerStats.h"
#include "World\Hex.h"
#include "Facets\BuildingFacet.h" // TownUpgrade
#include "CurseCard.h"
#include "Player\PlayerManager.h"

#include <Gamespy/Voice2/gv.h>

class Player;
class HudEvent;
struct CurseCard;
class Good;
class ShopFacet;
class MapId;

// Singleton
extern class RouterClass Router;

//-----------------------------------------------------------------------------

typedef enum
{
	PBR_HOST_CHOICE,
	PBR_INVALID_CD_KEY
} PlayerBootReason;

//

class RouterClass
{
public:

	RouterClass()
	{
		ASSERT(this == &Router); // Enforce Single instance!
	}

public:

	// server sends to clients when player joins lobby
	void InitPlayer(Player* player);

	// Server only does this in response to a request leave game.
	void LeaveGame(PlayerId player);

	// Clients use this function to ask permission to disconnect from server.
	// Servers use this function to boot a player.
	void RequestLeaveGame( PlayerId player );

	// Server uses this to tell its clients a new session to join
	void JoinNewSession( const XSESSION_INFO &info );

	// Server does this once a game ends to get everyone back in the lobby together.
	void ReturnToLobby();

	// server sends (card) and (upgrades) to clients
	void UpdatePlayer(Player* player);

	// server sends current cargo to clients
	void UpdateCargo(TeamId team, Cargo *cargo);

	// return (true) if pointer and EntityId are valid
    static bool IsValid(BaseEntity* entity);

	static void GameStart();				// Server tells everyone to enter play mode
	static void SignalPlayModeEntered();	// Clients respond to server once they have entered play mode
	static void BeginGameplay();			// Server tells all clients that gameplay is starting

	// Local event handler to update stats.
	static void SendHudEvent(HudEvent& e);

	// Distribute text messages to all clients.
	static void SendHudMessage(HudEvent& e);

	static void BroadcastUnresolvedAttack(UnresolvedAttack attack);

	// only used for bombs and unusual damage events
	static void ApplyDamage(BaseEntity* attacker, BaseEntity* defender, int damage);

	//TeamId::Invalid to play for all teams.  Use Point(255,255) or defined type AUDIO_POSITION_NONE to play non positional.
	static void SoundCue(AudioCue::Id cue, TeamId team, Point hexPos);

	// call this after moving the player
	static void RelocatePlayer(Player* player, Point hexPos);

	static void Teleport(BaseEntity* entity, Point hexPos);

    static void SetWaypoint(BaseEntity* ship, Point hexPos);

	static void SetMovement(BaseEntity* ship, Point hexPos, Hex::Direction dir1, Hex::Direction dir2);

    /// <summary>
    /// player receives cargo from a specific location
    /// </summary>
	static void PickupCargoFX(Player* player, ResourceType res, Point tilePos);
	static void CargoStolenFX(TeamId target, ResourceType res, int count);

	static void TriggerVisualFX(BaseEntity* entity, FxType fxType);

	static void SetBuildingUpgradeLevel(BuildingFacet* building, TownUpgrade::Enum level);

	/// <summary>
	/// spaw a crate with specific contents
	/// </summary>
	static void SpawnCrate(Point pos, ResourceType res, int count);

	static void SpawnVillage(Point pos);
	static void SpawnCrate(Point pos);
	static void SpawnFrigate(Point pos);
	static void SpawnWhirlpool(Point pos, PlayerId owner);
	static void SpawnBomb( Point pos, PlayerId owner );

    static void RemoveEntity(BaseEntity* entity);

	static void SinkShip(BaseEntity* ship, SinkType::Enum style);
	static void UnsinkShip(BaseEntity* ship);

	//static void SetWorkers(ResourceFacet* resource, unsigned numWorkers);
	static void UpdateWorkers(BuildingFacet* building, unsigned workerBits);

	static void UpdateCapture(BuildingFacet* building);

	static void RequestShopPurchase(Player *player, ShopFacet *shop, int index);
	static void ShoppingResponse(Player *player, bool buySuccessful, Good good);

	static void UpdateCombatFacet(CombatFacet* combat);

	// sends the current health to others
	static void SetHealth(CombatFacet* combat);

	// only available in Lobby interface
	static void RequestTeamChange(PlayerId playerId, TeamId teamId);
	static void RequestTeamChange(PlayerId playerId, bool forward);
	static void SetFullLobbyMember(PlayerId playerId, bool fullMember = true);
	
	// available from Lobby or in-game
	static void NotifyVoiceDeviceChange(PlayerId playerId, bool hasVoiceDevice);
	static void NotifyPlayerBooted(PlayerId playerId, PlayerBootReason reason );

	// used to change PirateBase team at startup
	static void TakeControl(BuildingFacet* lair, TeamId teamId);

	/// <summary>
    /// client and server can call this function
    /// </summary>
    static void RequestUseCard(Player* player);
	static void UseCard(Player* player, TeamId target, CurseCard::Result result);
    static void GiveCard(Player* player, const CurseCard &card);

	static void SetStatistic(PlayerId playerId, StatType stat, int value);

	// server informs clients that the game is over
	static void SetWinner(TeamId winner);

	static void UpdateSettings();
	static void UpdateSettings( const GameSettings &settings );
	static void ChangeMap(const MapId& id);
	static void RequestMap(const MapId& id);

	static void SendHeartbeat( short heartbeatId );

	static void SetInvisible(Player* player, byte state); // 0=visible, 1=invisible, 2=flash

	static void SendLocalMuteList( const class MuteGrid &localMuteGrid );
	static void SendVoiceData( const BYTE *data, DWORD size, GVSource source );
	static void RequestSessionModify( XNKID sessionId );

	static void StartRepair( class RepairYardFacet* yard, EntityId entity );
	static void StopRepair( class RepairYardFacet* yard, EntityId entity );

	static void SignalStartArbitration( ULONGLONG arbitrationNonce );
	static void ArbitrationRegisterResult( bool success );

	static void MigrateSession( const PXSESSION_INFO );
	static void DesignateSuccessor( const PXSESSION_INFO );

	static void AwardAchievement( Player * player, Achievement achievment );

	static void UpdateAllPlayers();
};
