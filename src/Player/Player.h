#pragma once
#include "Team.h"
#include "PlayerController.h"
#include "Facets\CombatFacet.h"
#include "Facets\ShopFacet.h"
#include "Cargo.h"
#include "CurseCard.h"
#include "PlayerStats.h"
#include "ProfileSettings.h"
#include "Xui\XuiShop.h"
#include "UI\Panels.h"
#include "Render\CustomPrimitive.h"
#include "Achievements.h"

class BaseEntity;
class PlayerFacet;
class PlayerController;
class XuiHud;

extern Player* ToPlayer(BaseEntity* entity); // helper function

//-----------------------------------------------------------------------------

class MuteGrid
{
public:
	MuteGrid()
	{
		m_muteFlags = 0;
	}

	bool operator == (const MuteGrid& that) const { return m_muteFlags == that.m_muteFlags; }
	bool operator != (const MuteGrid& that) const { return m_muteFlags != that.m_muteFlags; }
	void SetMuted(PlayerId playerA, PlayerId playerB, bool muted);
	bool IsMuted(PlayerId playerA, PlayerId playerB) const;
	void SetMuteFlags(unsigned __int64 flags);
	unsigned __int64 GetMuteFlags() const;

private:
	unsigned __int64 m_muteFlags;
};

//-----------------------------------------------------------------------------

struct VibrationEventEnum
{
	enum Enum
	{
		ShipAttack,
		ShipHit,
		ShipSunk,
		ShipWhirl,	// whirlpool forming but not yet sucking
	};
};
typedef VibrationEventEnum::Enum VibrationEvent;

//-----------------------------------------------------------------------------

class Player
{
public:

	Player();
	~Player();

	void CreateEntity(EntityId entityId);
	void CreateAI(int nCharacterId);
	
	void SetAICharacter(int nCharacterId, bool updateGamerTag);

	TitleProfileSettings* GetProfileSettings();

	// currently used to display resource panels
	PanelList m_panelList;

	TeamId GetTeam();
	D3DCOLOR GetTeamColor();
	void HackTeam();

	enum PlayerState
	{
		InActive,	// object newly created or in Lobby
		Active,		// in play mode (HUD interface active?)
	};

	bool IsActive();
	bool IsLocal() { return m_local; }
	bool IsRemote() { return !m_local; }
	bool IsAi();
	bool IsHuman();
	bool IsLeader();
	bool IsGuest();
	bool HasVoiceDevice();
	void SetHasVoiceDevice(bool hasVoice);
	void SetMuteGrid(const MuteGrid& grid);
	MuteGrid GetMuteGrid() const;

	CurseCard GetCard();
	CardType GetCardType() const
	{
		return m_card.Type;
	}

	void ClearCargo();
	void GiveCargo(const Cargo& cargo);
	void RemoveCargo(const Cargo& cargo);
	bool CanAfford(const Cargo& cargo);
	bool CanAfford(Good good);

	bool CanAfford(Good::Type type)
	{
		return CanAfford( Good(type) );
	}

	// return (true) if the player is not maxed out
	bool CanUpgrade();
	bool CanUpgrade(Good::Type which);

	void CaptureTown(BuildingFacet* city);

	void AdjustStat( StatType stat, int add );

	void IncrementStat( StatType stat )
	{
		AdjustStat(stat,+1);
	}

	void AwardAchievement( Achievement achievement );
	// Passed in value determines which leaderboard to write to.  Current valid
	// values are STATS_VIEW_PLAYER_MATCH and STATS_VIEW_RANKED_MATCH
	void WriteToMatchmakingLeaderboard( DWORD titleDefinedLeaderboard );
	void WriteToStatsLeaderboard();

	// Ship positions
	Vector4 GetWorldPosition();
	Point GetHexPosition();

	Vector4 GetCursorWorldPosition();
	Point GetCursorHexPosition();

    void Activate();
    void DeActivate();
	void JoinMap();

	// TODO: Combine SetGamerTag and SetXuid into one function?
	const wchar_t* GetGamerTag();
	void SetGamerTag(const wchar_t* name);

	XUID GetXuid();
	void SetXuid(XUID xuid);

	PlayerId GetPlayerId();

	ATG::GAMEPAD* GetGamePad();
	void SetController(PlayerController* pad);
	void SetControllerIndex(BYTE user);

	int GetControllerIndex()
	{
		int index = -1; // Invalid
		if (m_controller != NULL)
		{
			index = m_controller->GetIndex(); // 0,1,2,3
		}
		else
		{
			index = (m_controllerIndex < XUSER_MAX_COUNT) ? m_controllerIndex : -1;
		}
		return index;
	}

	BaseEntity* GetShip();
	CombatFacet* GetCombatFacet();
	PlayerFacet* GetPlayerFacet();

	int GetHealth();
    int GetMaxHealth();

	ShopObjects& GetShopObjects() { return m_shopObjects; }
	const char* GetMiniStatsXuiFile();

	bool IsVibrating( VibrationEvent vibe );
	void ControllerVibration( VibrationEvent vibe );
	void StopVibration();

	// the server allocates remote players
	void AllocRemote(TeamId teamId);
	// the server allocates local players for split-screen
	void AllocLocal();
	// clients initialize remote players
	void InitRemote(TeamId team);
	// clients initialize local players
	void InitLocal(TeamId team);

	Camera3d* GetCamera();

	// drawLocals if player owns the view (ie. split-screen)
	void Draw( Camera3d& camera, bool drawLocals );
	void DrawLate( Camera3d& camera, bool drawLocals );//used to render effects that need to draw later

	void Update();
	void UpdateHud();
	void NetworkUpdate();
	int GetNumUpgrades();
    int GetNumUpgrades( Good::Type upgradeType );
	int GetNumWorkers();
	int GetNumWorkers( ResourceType res );

	BaseEntity *GetTownCapturing();
	void SetTownCapturing(BaseEntity *townCapturing);

	bool GetQuit();
	void SetQuit();

    void JumpTo(Point hex_pos); // Immediately move ship, cursor and camera to a new location
    void ResetView(Point pos); // Move only cursor and camera view to location, leave ship

	bool BuyLoot( ShopFacet *shop, Good loot, bool trueToBuyFalseToText );
	void BuyEffects( Good item, Vector4 position );

	void DropLoot();
	bool TryRespawn();
	void Respawn(Point spawnPos);

	void SetInitialUpgrades();
	// TODO: This function should only be called in single player games to set up the different challenges
	void SetInitialUpgrades(int speed, int cannon, int armor);

	void HandlePacket(const class RelocatePlayerPacket& packet);
	void HandlePacket(const class PickupCargoPacket& packet);
	void HandlePacket(const class RequestUseCardPacket& packet);
	void HandlePacket(const class UseCardPacket& packet);
	void HandlePacket(const class UpdatePlayerPacket& packet);
	void HandlePacket(const class TeamChangePacket& packet);
	void HandlePacket(const class VoiceDeviceChangePacket &packet);
	void HandlePacket(const class PlayerBootedPacket &packet);
	void HandlePacket(const class RequestShopPurchasePacket& packet);
	void HandlePacket(const class ShoppingResponsePacket& packet);
	void HandlePacket(const class SetInvisiblePacket& packet);
	void HandlePacket(const class SetFullLobbyMemberPacket& packet);



	// Fixup AI (non-standard) gamertags
	void Handle(const struct NetByte& netCharacterId);

	bool IsFullLobbyMember();

	XuiHud* GetHudInstance();

	void SetGhostShip();
	void __fastcall OnDamage();

    Point GetDestination();

	bool IsWaitingForShoppingResponse()
	{
		return m_shoppingDisabledWaitingForServerResponse;
	}

	void WaitForShoppingResponse()
	{
		m_shoppingDisabledWaitingForServerResponse = true;
	}

	bool IsGhost()
	{
		return 0.0f < m_ghostTime;
	}

	void ResetClick();

protected:

	void Reset();

private:

	friend class PlayerManagerClass;
	void SetPlayerId(PlayerId playerId);

	void InitFullMember(bool flag)
	{
		m_fullLobbyMember = flag;
	}

	/// <summary>
	/// Plays a sound if the player can afford to buy something new
	/// </summary>
	void NotificationUpdate(void);

protected:

	friend class XuiLobbyMenu;
	void SetTeam(TeamId id);

	void UpdateShipModels();
	bool BuyUpgrade( Good::Type upgrade );
	void ResetUpgrades();
	
	void UpdateCursorFlash();

	inline void SetOnServer(bool onServer) { m_leader= onServer; }

public: // Public member variables --------------------------------------------

	PlayerStats Stats;

#ifdef _DEBUG

	enum DebugId
	{
		Invalid,
		LocalPlayer,
		RemotePlayer,
		ComputerPlayer,
	};

	// An easy way to tell what kind of player this in for debugging.
	DebugId DebugType;

#endif

private: // Private member variables ------------------------------------------
	static GameEffect s_cursorEffect;

private:
	bool m_quit;		// true = player (confirmed) request to quit the game

	// Todo: which machine in the network is controlling this object?
	bool m_local;		// true = local player vs. remote player
	bool m_leader;		// true == player is on the leader xbox
	
	bool m_hasVoice; // true if user has a voice device attached, false otherwise
	MuteGrid m_muteGrid;	// grid of which players are muted
	
	float m_spawnDelay; // time in seconds

	bool m_shoppingDisabledWaitingForServerResponse;

	// count-down timer (only valid on server)
	// (0) = inactive
	float m_ghostTime;	// GhostShip magic card = invisibility

	float m_upgradeDelay; // delay between to prevent players from stealing all the upgrades

	BaseEntity* m_ship;

	PlayerState m_state;

	XUID m_xuid;
	String<24> m_gamerTag;	// Allow custom strings a little bigger than 15 characters.

	PlayerId m_playerId;
	PlayerController* m_controller;
	// For remote players, still track which controller they're on.
	// This value is only used if m_controller is NULL
	BYTE m_controllerIndex;

	int m_upgrades[Good::NUM_UPGRADES];
	CurseCard m_card;

	HXUIOBJ m_hud;
	const char* m_currentHudFile;
	ShopObjects m_shopObjects;

	std::map<Good::Type,bool> m_canAfford;

	EntityHandle m_townCapturing;

	// If true, this player can be seen and can talk to other full lobby
	// members. This gets set during matchmaking when the host has gathered
	// all the players needed for the match.
	bool m_fullLobbyMember;

	CustomPrimitive * mXCursor;
	bool mbDrawWaterCursor;

	float m_clickTime; // count down time in seconds since player clicked path
	Point m_clickPoint;
};


//-----------------------------------------------------------------------------
// Inline implementation
//-----------------------------------------------------------------------------
inline D3DCOLOR Player::GetTeamColor()
{
	TeamId team = GetTeam();
	return Team::GetColor( team );
}

inline bool Player::IsActive()
{
	return (m_state == Active);
}

inline bool Player::HasVoiceDevice()
{
	return m_hasVoice;
}

inline void Player::SetHasVoiceDevice(
	bool hasVoice)
{
	m_hasVoice= hasVoice;
	
	return;
}

inline Vector4 Player::GetWorldPosition()
{
	if (m_ship != NULL)
	{
		return m_ship->GetWorldPosition();
	}
	return Vector4::Zero;
}

inline Point Player::GetHexPosition()
{
	if( m_ship != NULL )
	{
		return m_ship->GetHexPosition();
	}
	return Point::Zero;
}

inline const wchar_t* Player::GetGamerTag()
{
	return m_gamerTag.c_str();
}

inline void Player::SetGamerTag(const wchar_t* name)
{
	m_gamerTag = name;
}

inline XUID Player::GetXuid()
{
	return m_xuid;
}

inline void Player::SetXuid(XUID xuid)
{
	m_xuid = xuid;
}

inline ATG::GAMEPAD* Player::GetGamePad()
{
	if (m_controller != NULL)
	{
		return m_controller->GetGamePad();
	}
	return NULL;
}

inline void Player::SetPlayerId(PlayerId playerId)
{
	m_playerId = playerId;
}

inline PlayerId Player::GetPlayerId()
{
	return m_playerId;
}

inline void Player::SetController(PlayerController* pad)
{
	m_controller = pad;
}

inline void Player::SetControllerIndex(BYTE user)
{
	m_controllerIndex = user;
}

inline BaseEntity* Player::GetShip()
{
	return m_ship;
}

inline CombatFacet* Player::GetCombatFacet()
{
	if (m_ship != NULL)
	{
		return m_ship->GetFacet<CombatFacet>();
	}
	return NULL;
}

inline PlayerFacet* Player::GetPlayerFacet()
{
	if (m_ship != NULL)
	{
		return m_ship->GetFacet<PlayerFacet>();
	}
	return NULL;
}

inline int Player::GetHealth()
{
	CombatFacet* fighter = GetCombatFacet();
	if (fighter != NULL)
	{
		return fighter->GetHealth();
	}
	return 0;
}

inline int Player::GetMaxHealth()
{
	CombatFacet* fighter = GetCombatFacet();
	if (fighter != NULL)
	{
		return fighter->GetMaxHealth();
	}
	return 0;
}

inline void Player::InitLocal(TeamId team)
{
    SetTeam( team );
}

inline bool Player::GetQuit()
{
	return m_quit;
}

inline void Player::SetQuit()
{
	m_quit = true;
}
