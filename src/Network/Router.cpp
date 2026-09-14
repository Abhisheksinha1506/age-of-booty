#include "stdafx.h"
#include "Router.h"
#include "Packets.h"
#include "Facets\CombatFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\ResourceFacet.h"
#include "Facets\Signals.h"
#include "CurseCard.h"
#include "Player\PlayerManager.h"
#include "Modes\TitleMode.h"
#include "Modes\LobbyMode.h"
#include "Modes\PlayMode.h"
#include "Live\Voice.h"
#include "NetSession.h"
#include "NetConnection.h"

// Singleton
RouterClass Router;

#define SERVER_ONLY(name) if (!Network.IsServer()) { ERROR("Router: Client failed calling Server function: %s\n", name); return; }
#define CLIENT_ONLY(name) if (Network.IsServer()) { ERROR("Router: Server failed calling Client function: %s\n", name); return; }

//-----------------------------------------------------------------------------

bool RouterClass::IsValid(BaseEntity* entity)
{
    if (entity != NULL)
    {
        if (entity->GetId() != EntityId::Invalid)
        {
            return true;
        }
    }
    return false;
}

//-----------------------------------------------------------------------------

#include "UI\HudEvent.h"

// Should only be called by SendHudEvent()
void RouterClass::SendHudMessage (HudEvent& hev)
{
	SERVER_ONLY("SendHudMessage");
	HudMessagePacket packet( hev );
	Network.SendToAll( packet );
}

// Note: all HudEvents start here, some of them get forwarded to SendHudMessage()
void RouterClass::SendHudEvent (HudEvent& e)
{
	SERVER_ONLY("SendHudEvent");

	// Don't actually send packet anywhere, because serve handles stats.
	switch( e.Message )
	{
	case HudEvent::PlayerDefeated:
		{
			Player* player = ToPlayer( e.Defender );
			if (player != NULL)
			{
				player->IncrementStat( StatTypeEnum::TimesSunk );
			}
		}
		break;
	case HudEvent::FrigateDefeated:
		// Update player stats if player sunk the frigate
		{
			Player *player = ToPlayer( e.Attacker );
			if( player != NULL )
			{
				player->IncrementStat( StatType::FrigatesSunk );
			}
		}
		break;
	case HudEvent::TownDefeated:
		// Todo: stats?
		break;
	case HudEvent::TownCaptured:
		{
			Player* player = ToPlayer( e.Attacker );
			if( player != NULL )
			{
				player->IncrementStat( StatType::TownsCaptured );

				if( player->IsHuman() )
				{
					if( player->IsLocal() )
					{
						// Achievement: Capture a town.
						player->AwardAchievement( Achievement::Plunder );
					}
					else
					{
						Router.AwardAchievement( player, Achievement::Plunder );
					}
				}
			}
		}
		break;
	}

	if( Game.IsAdventure() )
	{
		Game.Send( e ); // special event handling for game hints
	}

// Second pass for events that translate into Hud messages

	switch( e.Message )
	{
	case HudEvent::PickupCurse:
	case HudEvent::TownCaptured:
	case HudEvent::TownUpgraded:
	case HudEvent::PlayerUpgraded: 
	case HudEvent::FirstBlood:
		Router.SendHudMessage( e ); // display Hud Message text
		break;
	}
}

//-----------------------------------------------------------------------------

void RouterClass::BroadcastUnresolvedAttack(UnresolvedAttack attack)
{
	SERVER_ONLY("BroadcastUnresolvedAttack");
    UnresolvedAttackPacket packet(attack);
	Network.SendToAll( packet );
}

void RouterClass::ApplyDamage(BaseEntity* attacker, BaseEntity* defender, int damage)
{
	SERVER_ONLY("ApplyDamage");
	ASSERT(defender != NULL);
	ASSERT(damage > 0);
    DamagePacket packet(attacker,defender,damage);
	Network.SendToAll( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::SoundCue(AudioCue::Id cue, TeamId team, Point position)
{
	SERVER_ONLY("SoundCue");
	bool bPlaySound = false;
	if( team != TeamId::Invalid )
	{
		PlayerList players;
		PlayerManager.GetPlayers<MatchHumanPlayers>(players);
		for( unsigned i=0; i<players.size(); ++i )
		{
			Player *player = players[i];
			if( player )
			{
				if( player->GetTeam() == team )
				{
					bPlaySound = true;
					break;
				}
			}
		}
	}

	if( (Team::IsActive(team) && bPlaySound) || (team == TeamId::Invalid) )
	{
		SoundCuePacket packet(cue, team, position);
		Network.SendToAll(packet);
	}
}

//-----------------------------------------------------------------------------

void RouterClass::PickupCargoFX(Player* player, ResourceType res, Point tilePos)
{
	SERVER_ONLY("PickupCargoFX");

    // Todo: do pickup fx show which player?
    // Todo: should pickup count affect the particle?

    PickupCargoPacket packet(player,tilePos,res);

	// Todo: handle all these cases?
	// CASE(1) you pick up crate -> sound
	// CASE(2) remote enemy picks up crate -> no sound
	// CASE(3) enemy on split-screen picks up -> sound
	// CASE(4) AI friendly to any local player -> sound?
	// CASE(5) team member picks up crate -> sound?

	if (player->IsAi())
	{
		return; // no sound for now...
	}

    // don't let opponents see player pickups
    if (player->IsLocal())
    {
        // Simulate locally
        player->HandlePacket(packet);
    }
    else
    {
        Network.SendToPlayer(player, packet);
    }
}

//-----------------------------------------------------------------------------

void RouterClass::CargoStolenFX(TeamId target, ResourceType res, int count)
{
	SERVER_ONLY("CargoStolenFX");

	// Don't send packet if no cargo is being stolen
	if(count > 0)
	{
		CargoStolenPacket packet(target, res, count);
		Network.SendToAll(packet);
	}
}

//-----------------------------------------------------------------------------

void RouterClass::TriggerVisualFX(BaseEntity* entity, FxType fxType)
{
	SERVER_ONLY("TriggerVisualFX");
	VisualFxPacket packet(entity, fxType);
	//entity->HandlePacket(packet); // Todo: use SendToAll and have serve handle packet!
	Network.SendToAll( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::SetBuildingUpgradeLevel(BuildingFacet* building, TownUpgrade::Enum level)
{
	SERVER_ONLY("SetBuildingUpgradeLevel");
	SetBuildingUpgradeLevelPacket packet(building, level);
	Network.SendToAll(packet);

	//Is this the right place to do this?
	if( level == TownUpgrade::Upgrade1 || level == TownUpgrade::Upgrade2 )
	{
		PlayerList players = PlayerManager.FindPlayers( building->GetTeamOwner() );
		FOREACH( PlayerList, players, iter )
		{
			(*iter)->IncrementStat( StatType::BuyTownUpgrades );
		}
	}
}

//-----------------------------------------------------------------------------

/// <summary>
/// spaw a crate with specific contents
/// </summary>
void RouterClass::SpawnCrate(Point pos, ResourceType res, int count)
{
	SERVER_ONLY("SpawnCrate");
    EntityId entityId = IdManager.AllocId();
    SpawnCratePacket packet(entityId, pos, res, count);
	Network.SendToAll( packet );
}

float Init(ResourceValues<int>& weights, const Tile* tile)
{
	weights.Clear(0);

	float cardChance = 0;

	if (tile != NULL)
	{
		weights.Set(ResourceType::Gold, tile->m_goldWeight);
		weights.Set(ResourceType::Wood, tile->m_woodWeight);
		weights.Set(ResourceType::Rum, tile->m_rumWeight);

		int total = tile->m_cardWeight + tile->m_goldWeight + tile->m_woodWeight + tile->m_rumWeight;
		if (total > 0)
		{
			cardChance = float(tile->m_cardWeight) / total;
		}
	}

	return cardChance;
}

ResourceType PickCrateResource()
{
	static float cardChance = 0;
	static ResourceValues<int> weights(0);

	static bool ready = false;
	if (!ready)
	{
		Tile* tile = Tileset.FindTile( Tile::CRATE );
		if (tile != NULL)
		{
			cardChance = Init(weights, tile);
			ready = true;
		}
	}

	ResourceType res = ResourceManager::RandomResource(cardChance, weights);
	return res;
}

void RouterClass::SpawnCrate(Point pos)
{
	ResourceType res = PickCrateResource();
    SpawnCrate(pos, res, 1);
}

void RouterClass::SpawnFrigate(Point pos)
{
	SERVER_ONLY("SpawnFrigate");
	EntityId entityId = IdManager.AllocId();
	SpawnEntityPacket packet(entityId, pos, SpawnEntityPacket::SpawnType::Frigate);
	Network.SendToAll( packet );
}

void RouterClass::SpawnVillage(Point pos)
{
	SERVER_ONLY("SpawnVillage");
	EntityId entityId = IdManager.AllocId();
	const Tile* village = Tileset.FindTile(Tile::VILLAGE);
	HexDirectionList workers = BuildingFacet::GenerateWorkers(pos, village);
	SpawnVillagePacket packet(entityId, pos, workers);
	Network.SendToAll(packet);
}

void RouterClass::SpawnWhirlpool(Point pos, PlayerId owner)
{
	SERVER_ONLY("SpawnWhirlpool");
	EntityId entityId = IdManager.AllocId();
	SpawnEntityPacket packet( entityId, pos, SpawnEntityPacket::SpawnType::Whirlpool, owner );
	Network.SendToAll( packet );
}

void RouterClass::SpawnBomb( Point pos, PlayerId owner)
{
	SERVER_ONLY("SpawnBomb");
	EntityId entityId = IdManager.AllocId();
	SpawnEntityPacket packet( entityId, pos, SpawnEntityPacket::SpawnType::Bomb, owner );
	Network.SendToAll( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::RemoveEntity(BaseEntity* entity)
{
	SERVER_ONLY("RemoveEntity");
	ASSERT(IsValid(entity));
    RemoveEntityPacket packet(entity);
    Network.SendToAll(packet);
}

//-----------------------------------------------------------------------------

void RouterClass::SinkShip(BaseEntity* ship, SinkType::Enum style)
{
	SERVER_ONLY("SinkShip");
	ASSERT(ship != NULL);
    UpdateEntityPacket packet(ship);
	ASSERT(style == SinkType::Normal || style == SinkType::Whirl);
    packet.m_sink = (byte)style;
    Network.SendToAll(packet);
}

void RouterClass::UnsinkShip(BaseEntity* ship)
{
	SERVER_ONLY("UnsinkShip");
	ASSERT(ship != NULL);
    UpdateEntityPacket packet(ship);
	packet.m_sink = (byte)SinkType::UnSink;
    Network.SendToAll(packet);
}

//-----------------------------------------------------------------------------

void RouterClass::UpdateWorkers(BuildingFacet* building, unsigned workers)
{
	SERVER_ONLY("UpdateWorkers");
	ASSERT(building != NULL);
	HexDirectionList dirList;
	dirList.FromBits( workers );
	UpdateWorkersPacket packet( building->GetParent()->GetHexPosition(), dirList );

	// If we're in the lobby, only update workers on the server
	// Client workers will be updated when the game starts
	if( Global.GetActiveMode()->GetClassId() == LobbyMode::StaticClassId() )
	{
		Network.SendToServer(packet);
	}
	else
	{
		Network.SendToAll(packet);
	}
}

//-----------------------------------------------------------------------------

void RouterClass::UpdateCapture(BuildingFacet* building)
{
	EntityId ent = building->GetParent()->GetId();
	float capture = building->GetCapturePercent();
	float speed = building->GetCaptureSpeed();
	int capturing_flags = building->GetCapturingPlayerFlags();
	UpdateCapturePacket packet(ent,capture,speed,building->GetTeamCaptor(),capturing_flags);
	Network.SendToAll(packet);
}

//-----------------------------------------------------------------------------

void RouterClass::RequestShopPurchase(Player* player, ShopFacet* shop, int index)
{
	RequestShopPurchasePacket packet(player->GetPlayerId(), shop, index);

	// Send shopping request to server
	Network.SendToServer( packet );
}

void RouterClass::ShoppingResponse(Player* player, bool buySuccessful, Good good)
{
	ASSERT_MESSAGE(Network.IsServer() == true, "Only server should be sending responses");

	ShoppingResponsePacket packet(player->GetPlayerId(), buySuccessful, good);

	// Send shopping response only to the player who tried to shop
	Network.SendToPlayer(player, packet);
}

//-----------------------------------------------------------------------------

void RouterClass::InitPlayer(Player* player)
{
	SERVER_ONLY("InitPlayer");
	ASSERT(player != NULL);
	InitPlayerPacket packet(player);
	Network.SendToClients( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::ReturnToLobby()
{
	SERVER_ONLY("ReturnToLobby");

	RawPacket msg;
	msg.WriteByte( NetMessage::ReturnToLobby );

	// Simulate Locally
	Global.ChangeGameMode( LobbyMode::StaticClassId() );

	// Tell clients to return to the lobby
	Network.SendToClients( msg );
}

//-----------------------------------------------------------------------------

void RouterClass::RequestLeaveGame( PlayerId playerId )
{
	Player* player = PlayerManager.FindPlayer(playerId);
	if ( player != NULL )
	{
		if (Network.IsServer() || Network.GetSession()->IsJoined())
		{
			RequestLeaveGamePacket packet( player );
			Network.SendToServer( packet );
		}
		else
		{
			// If we're trying to leave the game, but haven't fully connected
			// to a server, destroy the server connection and return to the
			// title screen
			NetConnection *server = Network.GetServer();
			if (server != NULL)
			{
				server->Destroy();
			}
			Global.ChangeGameMode( TitleMode::StaticClassId() );
		}
	}
	else
	{
		ERROR("Router: Player not found.\n");
	}
}

//-----------------------------------------------------------------------------

void RouterClass::JoinNewSession( const XSESSION_INFO &info )
{
	SERVER_ONLY("JoinNewSession");

	JoinNewSessionPacket packet(info);
	Network.SendToClients( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::LeaveGame(PlayerId playerId)
{
	SERVER_ONLY("LeaveGame");
	Player* player = PlayerManager.FindPlayer(playerId);
	if (player != NULL)
	{
		//The leave game packet is sent by the server
		//in response to a RequestLeaveGame packet if
		//the request was authorized.
		LeaveGamePacket packet(player);
		Network.SendToAll( packet );
	}
	else
	{
		ERROR("Router: player not found?\n");
	}
}

//-----------------------------------------------------------------------------

void RouterClass::UpdatePlayer(Player* player)
{
	SERVER_ONLY("UpdatePlayer");
	UpdatePlayerPacket packet(player);
	Network.SendToClients(packet);
}

//-----------------------------------------------------------------------------

void RouterClass::UpdateCargo(TeamId team, Cargo *cargo)
{
	SERVER_ONLY("UpdateCargo");

	UpdateCargoPacket packet(
        team,
		cargo->GetCount(ResourceType::Gold),
		cargo->GetCount(ResourceType::Wood),
		cargo->GetCount(ResourceType::Rum)
		);

    Network.SendToAll(packet);
}

//-----------------------------------------------------------------------------

/// <summary>
/// client and server can call this function
/// </summary>
void RouterClass::RequestUseCard(Player *player)
{
	ASSERT(player->GetCard().Type != CardType::None);
    RequestUseCardPacket packet( player );
    Network.SendToServer(packet);
}

// client sends response to everyone
void RouterClass::UseCard(Player* player, TeamId target, CurseCard::Result result)
{
	SERVER_ONLY("UseCard");
	// Allow card to be used on null target.
	UseCardPacket packet( player, target, ToByte(result) );

	if( result == CurseCard::CardUsed )
	{
		player->IncrementStat( StatTypeEnum::CursesUsed );
	}

	if (result == CurseCard::CardCancel)
	{
		Network.SendToPlayer( player, packet );
	}
	else
	{
		Network.SendToAll( packet );
	}
}

void RouterClass::GiveCard(Player *player, const CurseCard &card)
{
	SERVER_ONLY("GiveCard");

    UpdatePlayerPacket packet( player );
	packet.m_card = (unsigned char)card.Type;

	Network.SendToAll(packet);
}

//-----------------------------------------------------------------------------

void RouterClass::UpdateCombatFacet(CombatFacet* combat)
{
	SERVER_ONLY("UpdateCombatFacet");
	UpdateCombatFacetPacket packet( combat->GetParent() );
    Network.SendToOthers(packet);
    // No need to simulate locally since server values are already set
}

//-----------------------------------------------------------------------------

void RouterClass::SetHealth(CombatFacet* combat)
{
	SERVER_ONLY("SetHealth");
	// players use AllPlayerPacket to update health
	if (combat->GetParent()->GetTile()->GetType() != Tile::PLAYER)
	{
		SetHealthPacket packet(combat);
		Network.SendToOthers( packet );
	}
}

//-----------------------------------------------------------------------------

void RouterClass::RequestTeamChange(PlayerId playerId, TeamId teamId)
{
	ASSERT( PlayerManager.FindPlayer(playerId) != NULL );

	if (Network.IsServer() || Network.GetSession()->IsJoined())
	{
		TeamChangePacket packet(playerId,teamId);
		Network.SendToServer(packet);
	}
	else
	{
		WARNING( "Tried to change teams when we're not in a good state to do so" );
	}
}

void RouterClass::RequestTeamChange(PlayerId playerId, bool forward)
{
	ASSERT(playerId != PlayerId::Invalid);

	if (Network.IsServer() || Network.GetSession()->IsJoined())
	{
		TeamChangePacket packet(playerId, forward);
		Network.SendToServer(packet);
	}
	else
	{
		WARNING( "Tried to change teams when we're not in a good state to do so" );
	}
}

void RouterClass::SetFullLobbyMember(PlayerId playerId, bool fullMember)
{
	ASSERT_MESSAGE( Network.IsServer(), "Clients shouldn't be calling SetFullLobbyMember" );
	ASSERT(playerId != PlayerId::Invalid);
	Player* player = PlayerManager.FindPlayer(playerId);
	if (player != NULL)
	{
		SetFullLobbyMemberPacket packet(playerId, fullMember);
		Network.SendToAll(packet);
	}
}

void RouterClass::NotifyVoiceDeviceChange(
	PlayerId playerId,
	bool hasVoiceDevice)
{
	ASSERT(playerId!=PlayerId::Invalid);
	Player *player= PlayerManager.FindPlayer(playerId);
	
	if (player!=NULL && player->IsHuman())
	{
		VoiceDeviceChangePacket packet(playerId, hasVoiceDevice);
		
		if (!Network.IsServer())
		{
			Network.SendToServer(packet);
		}
		else
		{
			// handler propagates information to clients
			player->HandlePacket(packet);
		}
	}
	
	return;
}

void RouterClass::NotifyPlayerBooted( PlayerId playerId, PlayerBootReason reason )
{
	ASSERT(playerId!=PlayerId::Invalid);
	Player *player= PlayerManager.FindPlayer(playerId);
	
	if (Network.IsServer() && player!=NULL && player->IsHuman())
	{
		PlayerBootedPacket packet(playerId, reason);
		
		Network.SendToClients(packet);
	}
	
	return;
}

//-----------------------------------------------------------------------------

void RouterClass::TakeControl(BuildingFacet* lair, TeamId teamId)
{
	SERVER_ONLY("TakeControl")
	ASSERT(lair != NULL);
	EntityId entityId = lair->GetParent()->GetId();
	SetTeamPacket packet(entityId, teamId);
	Network.SendToAll( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::GameStart()
{
	SERVER_ONLY("GameStart")

	RawPacket msg;
	msg.WriteByte( NetMessage::EnterPlayMode );
	Network.SendToAll( msg );
}

//-----------------------------------------------------------------------------

void RouterClass::SignalPlayModeEntered()
{
	CLIENT_ONLY("PlayModeEntered")

	RawPacket msg;
	msg.WriteByte( NetMessage::PlayModeEntered );
	Network.SendToServer( msg );
}

//-----------------------------------------------------------------------------

void RouterClass::BeginGameplay()
{
	SERVER_ONLY("BeginGameplay")

	RawPacket msg;
	msg.WriteByte( NetMessage::BeginGameplay );
	Network.SendToAll( msg );
}

//-----------------------------------------------------------------------------

void RouterClass::RelocatePlayer(Player* player, Point pos)
{
	SERVER_ONLY("RelocatePlayer")
	RelocatePlayerPacket packet(player, pos);
	Network.SendToAll( packet );
}

void RouterClass::Teleport(BaseEntity* entity, Point pos)
{
	SERVER_ONLY("Teleport")
	TeleportPacket packet(entity, pos);
	Network.SendToAll( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::SetWaypoint(BaseEntity* ship, Point pos)
{
	ASSERT(ship != NULL);
    SetWaypointPacket packet(ship, pos);
    Network.SendToServer(packet);
}

//-----------------------------------------------------------------------------

void RouterClass::SetMovement(BaseEntity* ship, Point pos, Hex::Direction dir1, Hex::Direction dir2)
{
	SERVER_ONLY("SetMovement")
	SetMovementPacket packet( ship, pos, dir1, dir2 );
	if (ship->GetTile()->GetType() == Tile::PLAYER)
	{
		Network.SendToServer( packet ); // player movement is now sent by AllPlayerPacket
	}
	else
	{
		Network.SendToAll( packet );
	}
}

//-----------------------------------------------------------------------------

void RouterClass::SetStatistic(PlayerId playerId, StatType stat, int value)
{
	SERVER_ONLY("SetStatistic")
	UpdateStatsPacket packet(playerId, stat, value);
	Network.SendToAll( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::SetWinner(TeamId winner)
{
	SERVER_ONLY("SetWinner")
	GameOverPacket packet(winner);
	Network.SendToAll( packet );
}

#ifndef RETAIL_BUILD

#include "Util\DebugChannel.h"

VOID RCmdWin( int argc, char* argv[] )
{
	if (!Game.IsOver())
	{
		Router.SetWinner( TeamId::FromInt(0) );
		DebugChannel.Printf("Winner!\n");
	}
	else
	{
		DebugChannel.Printf("Failed.\n");
	}
}

CONSOLE("Win", RCmdWin, "declare TeamId(0) the winner!");

#endif

//-----------------------------------------------------------------------------

void RouterClass::UpdateSettings()
{
	SERVER_ONLY("UpdateSettings")
	Player* host = PlayerManager.FindPlayer( Game.GetLobbyOwner() );
	if (host != NULL)
	{
		TitleProfileSettings* title = host->GetProfileSettings();
		ASSERT(title != NULL);
		const ProfileSettings& profile = title->GetProfileSettings();

		UpdateSettings( Game.Settings );
	}
	
	//If there is no host and this is getting called, it's probably the map editor.
}

void RouterClass::UpdateSettings( const GameSettings &settings )
{
	SERVER_ONLY("UpdateSettings");

	GameSettingsPacket packet( MapManager.CurrentMap(), settings );
	Network.SendToClients( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::ChangeMap(const MapId& mapId)
{
	SERVER_ONLY("ChangeMap")

	if (Game.GetStatus() == GameClass::Playing)
	{
		ERROR("No changing map in play mode.\n");
		return;
	}

	if (MapManager.Verify(mapId) == false)
	{
		ERROR("invalid map name\n");
		return;
	}
	if (MapManager.IsLoaded(mapId))
	{
		WARNING("map already loaded\n");
		return;
	}

	// Note: clients have to change the map before server loads and starts
	// setting up workers etc. which send packets refering to unknown entities

	SetMapPacket packet( mapId );
	Network.SendToAll( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::RequestMap(const MapId& mapId)
{
	CLIENT_ONLY("RequestMap");
	RequestMapPacket packet( mapId );
	Network.SendToServer( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::SendHeartbeat( short heartbeatId )
{
	CLIENT_ONLY( "SendHeartbeat" );

	HeartbeatPacket packet( heartbeatId );
	Network.SendToServer( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::SetInvisible(Player* player, byte state)
{
	SERVER_ONLY("SetInvisible")
	ASSERT(state >= 0 && state <= 2);
	SetInvisiblePacket packet(player, state);
	Network.SendToAll( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::SendLocalMuteList( const MuteGrid &localMuteGrid )
{
	MuteListPacket packet(localMuteGrid);
	if( Network.IsServer() )
	{
		Network.HandleServerPacket( packet, NULL );
	}
	else if ( Network.GetSession()->IsJoined() ) // ignore edge case transitioning from Joined to Searching where no server is available
	{
		Network.SendToServer( packet );
	}
}

//-----------------------------------------------------------------------------

void RouterClass::SendVoiceData( const BYTE *data, DWORD size, GVSource source )
{
	// TODO: p2p VDP messaging?
//	VDPPacket packet( NULL, 0, data, (unsigned short)size );

	RawPacket packet;
	packet.WriteByte( NetMessage::GSVoice );
	int packetSize = 1 + sizeof(source) + sizeof(size) + size;
	packet.WriteBlock( &packetSize, sizeof( packetSize ) );
	packet.WriteBlock( &source, sizeof( source ) );
	packet.WriteBlock( data, size );

	if( Network.IsServer() )
	{
		const ConnectionList &connections = Network.GetConnections();

		// Check if we should only send voice to teammates
		if( Voice.IsChatRestrictedToTeammates() )
		{
			// Find out which players have voice data in this packet
			PlayerList talkers = Voice.GetTalkerPlayerList( packet );

			// Make a list of teams who will want to hear this voice data
			std::map<TeamId,TeamId> talker_teams;
			FOREACH( PlayerList, talkers, talker_it )
			{
				Player *p = *talker_it;
				TeamId talker_team = p->GetTeam();
				talker_teams[talker_team] = talker_team;
			}

			// Look at each connection to see if they need this voice data
			FOREACH_const(ConnectionList, connections, con_it)
			{
				NetConnection *connection = *con_it;
				bool send_voice = false;

				// Iterate each player on this connection to see if they care about the voice
				PlayerList players = connection->GetPlayers();
				FOREACH(PlayerList, players, p_it)
				{
					// See if player is on the right team
					Player *player = *p_it;
					TeamId player_team = player->GetTeam();
					if( talker_teams.find(player_team) != talker_teams.end() )
					{
						// Check if this player is one of the talkers
						bool player_talking = false;
						for (unsigned i = 0; i < talkers.size(); i++)
						{
							player_talking |= (player == talkers[i]);
						}

						// If player is not talking but is teammate of talker, send voice
						send_voice = (player_talking == false);

						// If we already know we want to send voice to this connection, stop looking
						if (send_voice)
						{
							break;
						}
					}
				}

				// If all our tests on this connection succeeded, send the voice data
				if (send_voice)
				{
					//connection->VDPSendPacket( packet );
					//Network.SendToServer( packet );
					connection->SendRawPacket( packet );
				}
			}
		}
		else // we should send voice to everyone
		{
			// This happens in the lobby and in games with one human per team
			FOREACH_const (ConnectionList, connections, con_it)
			{
				NetConnection *connection = *con_it;
				PlayerList players = connection->GetPlayers();
				FOREACH(PlayerList, players, it)
				{
					Player *player = *it;
					// Only send voice to full lobby members
					if (Game.CanSeePlayerDetails(player->GetPlayerId()))
					{
						//connection->VDPSendPacket( packet );
						Network.SendToPlayer( player, packet );
						break;
					}
				}
			}
		}
	}
	else
	{
		// Only send voice to server if we're a full lobby member
		Player *player = PlayerManager.FindPlayer(Game.GetLobbyOwner());
		if (player->IsFullLobbyMember())
		{
			//Network.VDPSendToServer( packet );
			Network.SendToServer( packet );
		}
	}
}

//-----------------------------------------------------------------------------

void RouterClass::RequestSessionModify( XNKID sessionId )
{
	CLIENT_ONLY("RequestSessionStats");

	RequestSessionModifyPacket packet( sessionId );
	Network.SendToServer( packet );
}

//-----------------------------------------------------------------------------

#include "Facets\RepairYardFacet.h"

void RouterClass::StartRepair(RepairYardFacet* yard, EntityId entityId)
{
	SERVER_ONLY("StartRepair");
	RepairFxPacket packet(yard->GetParent(),entityId,true);
	Network.SendToAll(packet);
}

void RouterClass::StopRepair(RepairYardFacet* yard, EntityId entityId)
{
	SERVER_ONLY("StopRepair");
	RepairFxPacket packet(yard->GetParent(),entityId,false);
	Network.SendToAll(packet);
}

//-----------------------------------------------------------------------------

void RouterClass::SignalStartArbitration( ULONGLONG arbitrationNonce )
{
	SERVER_ONLY("SignalStartArbitration");

	StartArbitrationPacket packet( arbitrationNonce );
	Network.SendToClients( packet );
}

//-----------------------------------------------------------------------------

void RouterClass::ArbitrationRegisterResult( bool success )
{
	CLIENT_ONLY("ArbitrationRegisterResult");

	ArbitrationRegisterResultPacket packet( success );

	Network.SendToServer( packet );
}

//-----------------------------------------------------------------------------
// Tells all clients to leave whatever session they're currently a member of
// and try to join this new one.  Before this function is called, the server
// should be relatively sure all clients will be able to connect to the new
// session.  In the case of migrating from a private match to player match,
// this can be assumed since the clients will be reconnecting to the same host
// which they can obviously talk to.  If we ever tell clients to migrate to
// a different host, this step should only happen after QoS pings succeeded.
void RouterClass::MigrateSession( const PXSESSION_INFO info )
{
	SERVER_ONLY("MigrateSession");
	MigrateSessionPacket packet( info );
	Network.SendToClients( packet );
}

//-----------------------------------------------------------------------------
// Tells all clients which box will try to take over server responsibilities
// if they lose connection with the current host
void RouterClass::DesignateSuccessor( const PXSESSION_INFO info )
{
	SERVER_ONLY("DesignateSuccessor");
	DesignateSuccessorPacket packet( info );
	Network.SendToClients( packet );
}

//-----------------------------------------------------------------------------
// Tells a client that they have been awarded an achievment
void RouterClass::AwardAchievement( Player * player, Achievement achievment )
{
	SERVER_ONLY("AwardAchievement");
	AwardAchievementPacket packet( player->GetPlayerId() , achievment );
	Network.SendToPlayer( player, packet );
}


//-----------------------------------------------------------------------------

void RouterClass::UpdateAllPlayers()
{
	SERVER_ONLY("UpdateAllPlayers");
	AllPlayerPacket packet;
	packet.Initialize();
	// server already has the latest data
	Network.SendToClients( packet );
}
