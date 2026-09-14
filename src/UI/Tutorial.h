#pragma once

class HudEvent;

//-----------------------------------------------------------------------------

class IScript
{
public:
	virtual bool IsOver() = 0;
	virtual void OnComplete() = 0;
	virtual int GetIndex() = 0;
	virtual void Signal( BaseSignal &sig ) = 0;
};

//-----------------------------------------------------------------------------

struct BaseScript : public IScript
{
	enum Command
	{
		Invalid,
		OnStartup,
		OnShutdown,
		OnPickup,
		OnPlayerSunk,
		OnSunkFrigate,
	};

	PlayerId m_playerId; // which player is this script for?

	BaseScript();
	virtual ~BaseScript();

	void __fastcall OnHudEvent(HudEvent& hev);

	virtual void Startup() {}
	virtual void Shutdown() {}
	virtual void CrateSpawned(BaseEntity *) {}
	virtual void PickupCrate() {}
	virtual void FrigateDestroyed() {}
	virtual void VillageSpawned(BaseEntity *) {}
	virtual void VillageDestroyed() {}
	virtual void TownAttacked() {}
	virtual void PlayerAttacked() {}
	virtual void TownCaptured() {}
	virtual void Signal(BaseSignal &sig) {}
	virtual int GetIndex() { return -1; }
};

//-----------------------------------------------------------------------------

extern void StartLesson( PlayerId playerId, int index );

//-----------------------------------------------------------------------------

enum TutorialBits
{
	Tutorials_Enabled = 0,
	Ship_Health_Below_Half = 1,
	First_Shot_Fired,
	Get_Pilfer_Curse,
	Get_Whirlpool_Curse,
	Get_Bomb_Curse,
	Get_Ghostship_Curse,
	Enough_Resources_For_Ship_Upgrade,
	Enough_Resources_For_Town_Upgrade,
	Cursor_On_Pirate_Layer,
	Town_Captured,
	Players_Town_Under_Attack,
	Plunder_Village,
	Plunder_Merchant
};

//-----------------------------------------------------------------------------

struct GameHints : public BaseScript
{
public:
	GameHints();
	~GameHints();

	bool IsOver() { return false; }
	void OnComplete() {}
	int GetIndex() { return 0; }

	void Startup();
	void Shutdown();
	void CrateSpawned( BaseEntity* );
	void PickupCrate();
	void FrigateDestroyed();
	void VillageSpawned( BaseEntity* );
	void VillageDestroyed();
	void TownAttacked();
	void PlayerAttacked();
	void TownCaptured();
	void Signal( BaseSignal &sig );

	void CheckForCurses();
	void CheckForUpgrades();

	void FireHint( unsigned int hintId, unsigned int titleId, unsigned int messageId, const WCHAR* image );

	TitleProfileSettings* GetProfile();
};

//-----------------------------------------------------------------------------

extern void SetTutorialEnabled( bool enabled, PlayerId playerId, bool saveToProfile = false );
