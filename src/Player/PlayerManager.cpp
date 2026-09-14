#include "stdafx.h"
#include "PlayerManager.h"
#include "Network\SignIn.h"
#include "Facets\ShopGood.h"
#include "Player\AICharacter.h"

// Singleton
PlayerManagerClass PlayerManager;

EventSourceSignal PlayerEvents;

//-----------------------------------------------------------------------------
// Custom Id manager that recycles values
//-----------------------------------------------------------------------------

static int NextPlayerId = 0;

PlayerId AllocPlayerId()
{
	// note: AI and human players can enter/exit the lobby
	// requires recycling to stay in range (0..255) for packet values
	for (int i=0; i<PlayerManagerClass::MaxPlayers; ++i)
	{
		int id = (NextPlayerId + i) % PlayerManagerClass::MaxPlayers;
		PlayerId pid = PlayerId::FromInt( id );
		Player* play = PlayerManager.FindPlayer(pid);
		if (play == NULL) // make sure Id is not already used
		{
			NextPlayerId = id+1;
			return pid;
		}
	}
	ERROR("AllocPlayerId failed to recycle?");
	return PlayerId::Invalid;
}

//-----------------------------------------------------------------------------

void PlayerManagerClass::AddPlayer(Player* player)
{
	ASSERT(player != NULL);
	if (player != NULL)
	{
		Player *existing_player = FindPlayer(player->GetPlayerId());
		ASSERT( existing_player == NULL );

		ASSERT(player->GetPlayerId() != PlayerId::Invalid);
		ASSERT(player->GetTeam() != TeamId::Invalid);
//Todo	ASSERT(player->MachineId != MachineManager.Invalid);
		m_playerList.push_back(player);
		ASSERT(m_playerList.size() <= MaxPlayers);
		PlayerEventSignal sig( PlayerEventSignal::Add, player->GetPlayerId() );
		PlayerEvents.Send( &sig );
	}
	
	// notify the world about everyone's voice status
	if (Network.IsServer())
	{
		FOREACH_PLAYER( iterator )
		{
			Player* player = *iterator;
			Router.NotifyVoiceDeviceChange(player->GetPlayerId(), player->HasVoiceDevice());
		}
	}
	
	return;
}

void PlayerManagerClass::RemovePlayer(Player* player)
{
	ASSERT( !IsLocked() );
	ASSERT(player != NULL);
	FOREACH_PLAYER( it )
	{
		if (*it == player)
		{
			PlayerEventSignal sig( PlayerEventSignal::Remove, player->GetPlayerId() );
			PlayerEvents.Send( &sig ); // sent before player is deleted
			m_playerList.erase( it );
			delete player;
			break;
		}
	}
}

void PlayerManagerClass::DeleteAll()
{
	ASSERT( !IsLocked() );
	if (!m_playerList.empty())
	{
		FOREACH_PLAYER( it )
		{
			Player* player = *it;
			void* data = (void*)player->GetPlayerId().Id;
			PlayerEventSignal sig( PlayerEventSignal::Remove, player->GetPlayerId() );
			PlayerEvents.Send( &sig ); // sent before player is deleted
			delete player;
			*it = NULL; // safety check
		}
		m_playerList.clear();
	}

	// it is now safe to recylce all PlayerId values.
	NextPlayerId = 0;
}

//-----------------------------------------------------------------------------

void PlayerManagerClass::FlushRemotePlayers()
{
    FOREACH_PLAYER( it )
    {
		Player* player = *it;
		if (!player->IsLocal())
        {
			player->SetQuit();
		}
	}
    Cleanup();
}

//-----------------------------------------------------------------------------

Player* PlayerManagerClass::NewPlayer(PlayerController* pad, TeamId teamId)
{
	EntityId entityId = IdManager.AllocId();
	TeamId team = Team::AllocJoin(teamId);
	PlayerId player_id = AllocPlayerId();
	return NewPlayer(pad, player_id, entityId, team);
}

//-----------------------------------------------------------------------------

Player* PlayerManagerClass::NewPlayer(PlayerController* pad, PlayerId playerId, EntityId entityId, TeamId teamId)
{
    Player* player = new Player();
#ifdef _DEBUG
	player->DebugType = Player::LocalPlayer;
#endif
    player->SetPlayerId(playerId);
    player->SetController(pad);
    player->CreateEntity(entityId);
    player->InitLocal(teamId);

    // Get player's display name from their gamertag
    WCHAR tag[256] = {0};
	MakeName(pad, tag);
    player->SetGamerTag( tag );

	// Get player's XUID from controller
	XUID xuid = INVALID_XUID;
	if( pad != NULL )
	{
		XUserGetXUID( pad->GetIndex(), &xuid );
	}
	player->SetXuid( xuid );

    AddPlayer(player);
    player->SetOnServer(player->IsLocal() ? Network.IsServer() : false);

    // Note: the map does not have to be loaded at this point
    // and the player does not yet have a position or a pirate base

    return player;
}

//-----------------------------------------------------------------------------


Player* PlayerManagerClass::NewPlayerAI(int profileId, TeamId teamId)
{
	EntityId entityId = IdManager.AllocId();
	TeamId team = Team::AllocJoin(teamId);
	PlayerId player_id = AllocPlayerId();

    Player* player = new Player();
#ifdef _DEBUG
	player->DebugType = Player::ComputerPlayer;
#endif
    player->SetPlayerId(player_id);
    player->CreateEntity(entityId);
	player->CreateAI( profileId );
    player->InitLocal(teamId);

	const AICharacter* ai = AICharacterManager::GetCharacter( profileId );
	if (ai != NULL)
	{
		const WCHAR* tag = ai->GetDisplayName();
	    player->SetGamerTag( tag );
	}
	else
	{
		ERROR("AICharcater %d not found?\n", profileId);
		player->SetGamerTag(StringTable::Lookup(IDS_PLAYER_NAME_AI_CHARACTER));
	}

	// AI players have null xuids
	player->SetXuid( INVALID_XUID );
    AddPlayer(player);
    player->SetOnServer(player->IsLocal() ? Network.IsServer() : false);

	return player;
}

//-----------------------------------------------------------------------------

#include "Network\Packets.h"

PlayerList PlayerManagerClass::NewPlayers(const JoinRequestPacket& packet)
{
	PlayerList new_players;
	for( int i = 0; i < XUSER_MAX_COUNT; i++ )
	{
		// Don't try to add entries that are blank (invalid xuids)
		// or duplicates (players that already exist)
		if( (packet.m_xuid[i] != INVALID_XUID) && (FindPlayer(packet.m_xuid[i]) == NULL) )
		{
			ASSERT( Network.IsServer() );
			Player* player = new Player();
#ifdef _DEBUG
			player->DebugType = Player::RemotePlayer;
#endif
			PlayerId player_id = AllocPlayerId();
			if( player_id == PlayerId::Invalid )
			{
				delete player;
			}
			else
			{
				player->SetPlayerId(player_id);
				EntityId shipId = IdManager.AllocId();
				player->CreateEntity(shipId);
				player->AllocRemote( TeamId::FromInt(0) ); // default team
				player->SetGamerTag(packet.m_gamerTag[i]);
				player->SetXuid(packet.m_xuid[i]);
				player->SetControllerIndex(packet.m_controller[i]);
				AddPlayer(player);
				player->SetOnServer(player->IsLocal() ? Network.IsServer() : false);

				new_players.push_back( player );
			}
		}
	}
    return new_players;
}

//-----------------------------------------------------------------------------

// Todo: called by InitPlayerPacket?
Player* PlayerManagerClass::NewRemotePlayer(const InitPlayerPacket& packet)
{
	ASSERT( false == Network.IsServer() );
    Player* player = new Player();
	player->SetPlayerId( packet.m_playerId );
#ifdef _DEBUG
	player->DebugType = Player::RemotePlayer;
#endif
	// Note: ship has to exist before team can be set
	player->CreateEntity( packet.m_entityId );
    player->InitRemote(packet.m_teamId);
	player->SetGamerTag(packet.m_gamerTag);
	player->SetXuid(packet.m_xuid);
	player->SetOnServer(packet.m_onServer);
	player->SetHasVoiceDevice( packet.m_hasVoiceDevice );
	player->InitFullMember( packet.m_fullMember );

    AddPlayer(player);
    return player;
}

//-----------------------------------------------------------------------------

long PlayerManagerClass::GetNumberOfActiveTeams(
	void)
{
	long teamCount= 0, activeTeamBitVector= 0;
	
	FOREACH_PLAYER(iterator)
	{
		Player *player= *iterator;
		TeamId teamId= player->GetTeam();
		
		ASSERT(0<=teamId.Id && teamId.Id<TeamId::MaxNumTeams);
		if ((activeTeamBitVector&(1<<teamId.Id))==0)
		{
			activeTeamBitVector|= (1<<teamId.Id);
			teamCount++;
		}
	}
	
	return teamCount;
}

//-----------------------------------------------------------------------------

int PlayerManagerClass::NumPlayersOnTeam( TeamId id )
{
	int count = 0;
	FOREACH_PLAYER(it)
	{
		Player *player = *it;
		if( player->GetTeam() == id )
		{
			count++;
		}
	}
	return count;
}

//-----------------------------------------------------------------------------

Player* PlayerManagerClass::FindPlayer(XUID xuid)
{
	FOREACH_PLAYER(it)
	{
		Player* player = *it;
		if( (player != NULL) && (player->GetXuid() == xuid) )
		{
			return player;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

PlayerList PlayerManagerClass::FindPlayers(TeamId teamId)
{
    PlayerList result;
	FOREACH_PLAYER(it)
    {
		Player* player = *it;
		if( (player != NULL) && (player->GetTeam() == teamId) )
		{
			result.push_back(player);
		}
    }
    return result;
}

Player* PlayerManagerClass::FindPlayer( PlayerId playerId )
{
	FOREACH_PLAYER(it)
	{
		Player *player = *it;
		if( (player != NULL) && (player->GetPlayerId() == playerId) )
		{
			return player;
		}
	}
	return NULL;
}

Player* PlayerManagerClass::FindPlayer(EntityId entityId)
{
	FOREACH_PLAYER(it)
    {
		Player* player = *it;
        if (player->GetShip()->GetId() == entityId)
        {
            return player;
        }
    }
    return NULL;
}

Player* PlayerManagerClass::FindPlayer( ATG::GAMEPAD *pad )
{
	FOREACH_PLAYER(it)
	{
		Player *player = *it;
		if( player->IsLocal() && pad == player->GetGamePad() )
		{
			return player;
		}
	}
	return NULL;
}

Player* PlayerManagerClass::FindPlayerByControllerIndex( BYTE controller_index )
{
	FOREACH_PLAYER(it)
	{
		Player *player = *it;
		if( player->IsLocal() && controller_index == player->GetControllerIndex() )
		{
			return player;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

bool PlayerManagerClass::FindPlayersInRange(Point pos, int hexRange, PlayerList& result)
{
	result.clear();
    FOREACH_PLAYER(it)
    {
		Player* player = *it;
		BaseEntity* ship = player->GetShip();
		if (ship != NULL)
		{
			int dist = Hex::Distance(pos, ship->GetHexPosition());
			if (dist <= hexRange)
			{
				result.push_back( player );
			}
		}
	}
	return !result.empty();
}

//-----------------------------------------------------------------------------

std::vector<BaseEntity*> PlayerManagerClass::FindShipsInRange(const Vector4& world_pos, float radius)
{
    std::vector<BaseEntity*> entities;
    float radius_squared = radius * radius;

    // Add player ships
    FOREACH_PLAYER(it)
    {
		Player* player = *it;
		BaseEntity* ship = player->GetShip();
		if (ship != NULL)
		{
			Vector4 diff = world_pos - ship->GetWorldPosition();
			if (diff.LengthSquared() <= radius_squared)
			{
				entities.push_back( ship );
			}
		}
    }
    return entities;
}

//-----------------------------------------------------------------------------

void PlayerManagerClass::Cleanup()
{
    PlayerList deadList;
    FOREACH_PLAYER(it)
    {
		Player* player = *it;
		if (player->GetQuit())
        {
            deadList.push_back( player );
        }
    }
    FOREACH(PlayerList, deadList, dp)
    {
		Player* dead = *dp;
        RemovePlayer(dead);
    }
}

//-----------------------------------------------------------------------------
