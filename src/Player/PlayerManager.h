#pragma once
#include "Facets\PlayerFacet.h"
#include "PlayerController.h"
#include "IdManager.h"
#include "Player.h"

// Singleton
extern class PlayerManagerClass PlayerManager;

extern EventSourceSignal PlayerEvents;

#define MAX_PLAYERS 8	// Plunder supports up to 8 players.

//-----------------------------------------------------------------------------
// Optimized list for maximum number of players.
//-----------------------------------------------------------------------------

struct PlayerList
{
private:
	unsigned m_count;
	Player* m_array[ MAX_PLAYERS ];
public:
	PlayerList()
	{
		m_count = 0;
#ifdef _DEBUG
		memset(m_array, 0xFF, sizeof(m_array));
#endif
	}
	bool empty() const
	{
		return (m_count == 0);
	}
	unsigned size() const
	{
		return m_count;
	}
	void clear()
	{
		m_count = 0;
	}
	Player* operator[] (unsigned index) const
	{
		if (index < m_count)
		{
			return m_array[ index ];
		}
		ASSERT(false);
		return NULL;
	}
	void push_back(Player* player)
	{
		if (player != NULL && m_count < countof(m_array))
		{
			m_array[ m_count++ ] = player;
		}
		else
		{
			ERROR("PlayerArray: Add failed.");
		}
	}

	// Warning: does not support secure STL defines!
	struct iterator
	{
	private:
		Player** m_pointer;
	public:
		iterator(Player** ptr=NULL)
		{
			m_pointer = ptr;
		}
		Player* operator* ()
		{
			return *m_pointer;
		}
		Player*& operator++ () // pre-increment
		{
			++m_pointer;
			return (*m_pointer);
		}
		Player* operator++ (int) // post-increment
		{
			Player* tmp = *m_pointer;
			++m_pointer;
			return (tmp);
		}
		bool operator== (const iterator& it) const
		{
			return m_pointer == it.m_pointer;
		}
		bool operator!= (const iterator& it) const
		{
			return m_pointer != it.m_pointer;
		}
	};

	iterator begin()
	{
		return iterator( m_array );
	}
	iterator end() // Todo: is it standard for this value to change?
	{
		return iterator( m_array+m_count );
	}
};

// Fully dynamic player list
typedef std::vector<Player*> PlayerVector;

//-----------------------------------------------------------------------------
// Predicate structures for qualifying player searches
//-----------------------------------------------------------------------------

	struct MatchAllPlayers
	{
		bool Compare(Player* player)
		{
			return (player != NULL);
		}
	};


	struct MatchLocalPlayers
	{
		bool Compare(Player* player)
		{
			return (player != NULL) && player->IsLocal();
		}
	};

	struct MatchLocalHumanPlayers
	{
		bool Compare(Player* player)
		{
			return (player != NULL) && player->IsLocal() && player->IsHuman();
		}
	};

	struct MatchHumanPlayers
	{
		bool Compare(Player* player)
		{
			return (player != NULL) && player->IsHuman();
		}
	};

	struct MatchRemotePlayers
	{
		bool Compare(Player* player)
		{
			return (player != NULL) && (player->IsLocal() == false);
		}
	};

	struct MatchRemoteHumanPlayers
	{
		bool Compare(Player* player)
		{
			return (player != NULL) && !player->IsLocal() && player->IsHuman();
		}
	};

	struct MatchNonQuitLocalHumanPlayers
	{
		bool Compare(Player* player)
		{
			return (player != NULL) && !player->GetQuit() && player->IsActive() && player->IsLocal() && player->IsHuman();
		}
	};

//-----------------------------------------------------------------------------

class PlayerManagerClass : public Lockable
{
protected:

	PlayerVector m_playerList;

    // only used for local players
    PlayerController m_controllers[4];

public:

	static const int MaxPlayers = 8; // limit number of players in game

	PlayerManagerClass()
	{
		assert(this == &PlayerManager); // Enforce single instance!
	}

    PlayerController* GetController(int index)
    {
		if (index >= 0 && index < 4)
		{
			return &m_controllers[index];
		}
		return NULL;
    }

    void InitPlayers()
    {
        for (int i = 0; i < countof(m_controllers); i++)
        {
            //PlayerIndex which = GetPlayerIndex(i);
            m_controllers[i].Initialize(i);
        }
    }

	// Note there are never NULL pointers in the returned list
	void GetPlayerVector(PlayerVector& result)
    {
		result.clear();
		result.reserve( m_playerList.size() );
		result.insert( result.begin(), m_playerList.begin(), m_playerList.end());
    }

	// Note there are never NULL pointers in the returned list
	void GetPlayerList(PlayerList& result)
    {
		result.clear();
		FOREACH(PlayerVector, m_playerList, it)
		{
			result.push_back( *it );
		}
    }

	// returns a safe copy of the player list
	// Note there are never NULL pointers in the returned list
	PlayerList GetPlayerList()
    {
		PlayerList result;
		GetPlayerList(result);
		// NOTE: The compiler passes in a pointer to the external list that will receive the result, but still performs a copy?
        return result;
    }

	// return a safe copy of the list
	// Note there are never NULL pointers in the returned list
	PlayerVector GetPlayerVector()
    {
		PlayerVector clone;
		clone.reserve( m_playerList.size() );
		clone.insert( clone.begin(), m_playerList.begin(), m_playerList.end());
        return clone;
    }

	void MakeName( int user_index, WCHAR name[256] )
	{
		XUserGetName( user_index, name, 256 );
		if (name[0] == 0)
		{
			wcscpy(name, StringTable::Lookup(IDS_PLAYER_NAME_NOT_SIGNED_IN));
		}
	}
	void MakeName( PlayerController* pad, WCHAR name[256] )
	{
		if (pad != NULL)
		{
			MakeName( pad->GetIndex(), name );
		}
		else
		{
			wcscpy( name, StringTable::Lookup(IDS_PLAYER_NAME_AI_CHARACTER));
		}
	}

#define FOREACH_PLAYER(iter) FOREACH(PlayerVector, m_playerList, iter)

    void AddPlayer(Player* player);
    void RemovePlayer(Player* player);

	// destroy all players
	// normally called when exiting the LobbyMenu
	// (Also resets PlayerId manager.)
    void DeleteAll();

    Player* NewPlayer(PlayerController* pad, TeamId teamId);
    Player* NewPlayerAI(int profileId, TeamId teamId);

	// UserIndex = local controller index
    Player* NewPlayer(BYTE userIndex, PlayerId playerId, EntityId entityId, TeamId teamId)
	{
		PlayerController* pad = GetController(userIndex);
		return NewPlayer(pad, playerId, entityId, teamId);
	}

    Player* NewPlayer(PlayerController* pad, PlayerId playerId, EntityId entityId, TeamId teamId);

	PlayerList NewPlayers(const class JoinRequestPacket& packet);

    Player* NewRemotePlayer(const class InitPlayerPacket& packet);

	// count the number of players that match the predicate comparison
    template <typename Predicate> int NumPlayers()
    {
		Predicate check;
		int count = 0;
        FOREACH(PlayerVector, m_playerList, it)
        {
			count += check.Compare( *it ) ? 1 : 0;
		}
		return count;
	}
	
	long GetNumberOfActiveTeams(void);

	// search for players that match the predicate comparison
	// return (true) if the return list contains any players
    template <typename Predicate> bool GetPlayers(PlayerList& result)
    {
		Predicate check;
        result.clear();
        FOREACH(PlayerVector, m_playerList, it)
        {
			Player* player = *it;
			if (check.Compare(player))
            {
                result.push_back(player);
            }
        }
		return !result.empty();
	}

    int NumPlayers()
	{
		return m_playerList.size();
	}

	int NumPlayersOnTeam( TeamId id );

    int NumLocalPlayers()
	{
		return NumPlayers<MatchLocalPlayers>();
	}
	int NumLocalHumanPlayers()
	{
		return NumPlayers<MatchLocalHumanPlayers>();
	}
	int NumRemotePlayers()
	{
		return NumPlayers<MatchRemotePlayers>();
	}
	int NumRemoteHumanPlayers()
	{
		return NumPlayers<MatchRemoteHumanPlayers>();
	}
	int NumHumanPlayers()
	{
		return NumPlayers<MatchHumanPlayers>();
	}
	int NumNonQuitLocalPlayers() // used to determine if game is over
	{
		return NumPlayers<MatchNonQuitLocalHumanPlayers>();
	}

    PlayerList GetLocalPlayers()
    {
        PlayerList result;
		GetPlayers<MatchLocalPlayers>(result);
		return result;
    }

	Player* FindPlayer( XUID xuid );
    PlayerList FindPlayers(TeamId teamId);
	Player* FindPlayer( PlayerId playerId );
	PlayerList FindPlayers(MachineId machineId);
    Player* FindPlayer(EntityId entityId);
	Player* FindPlayer( ATG::GAMEPAD *pad );
	Player* FindPlayerByControllerIndex( BYTE controller_index );

	// search for players <= hex-distance from position
	// return (true) if result list is not empty
	bool FindPlayersInRange(Point pos, int hexRange, PlayerList& result);

	std::vector<BaseEntity*> FindShipsInRange(const Vector4& world_pos, float radius);

	/// <summary>
	/// flush in-active players from list
	/// </summary>
	void Cleanup();

    void FlushRemotePlayers();
};

//-----------------------------------------------------------------------------


