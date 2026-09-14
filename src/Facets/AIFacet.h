#pragma once
#include "Player\AICharacter.h"

class AIFacet;  //below

enum TACTIC
{
    AI_NONE,
    AI_REPAIR,
    AI_DEFEND_TOWN,
    AI_UPGRADE_SHIP,
    AI_HIRE_WORKER,
    AI_UPGRADE_TOWN,
    AI_FETCH_CRATE,
    AI_CAPTURE_TOWN,
    AI_PLUNDER_VILLAGE,
	AI_PLUNDER_FRIGATE,
	AI_ASSIST,
    AI_STEAL_INVENTORY,
	AI_USE_GHOST_SHIP,
	AI_USE_POWDER_KEG,
	AI_USE_WHIRLPOOL,
    AI_VISIT,
    MAX
};


class TacticalInfo
{
public:
    TACTIC GetTactic();
	EntityHandle GetTargetHandle();
    Point  GetTargetPosition();
    Point  GetStrategicPosition();
    bool IsSuspended();
    virtual bool IsValid() = 0;
    virtual bool TryComplete() = 0;

    bool operator== (const TacticalInfo& right) const;

protected:
    TACTIC			m_eTactic;
	EntityHandle	m_hTarget;
    Point			m_ptTargetHex;
    Point			m_ptStrategicHex;
    AIFacet*		m_pAI;
    bool			m_fSuspended;

    TacticalInfo::TacticalInfo (AIFacet* pAI, TACTIC t, Point pt);
    void SignalSuspend(bool fSuspend, bool fComplete);

	int GetRotationalDistanceToPoint(Hex::Direction currentDirection, Hex::Direction targetDirection, bool ccw = false);
	int GetTownPortCount(const Point& town, bool includeOccupied);
	Weight GetHexThreatWeight(const Point& hex);
	Point FindSafestPortCloseToEnemy(const Point& town, const Point& current, const Point& enemy, int maxTravelDistance = 3);
	bool FindSafestPort(const Point& town, const Point& current, Point& result);
	bool TacticalInfo::FindWeakestPort(const Point& town, Point& result);
	Point FindSafestHexToAttackEnemy(const Point& enemy, const Point& current);
	Weight TacticalInfo::ThreatWeight( const EntityVector& entityList );
    bool Patrol();

};

//-----------------------------------------------------------------------------

class TacticsStack
{
#if 0 // nothing but the top item ever gets used?
public:
    int GetCount() const;
    bool PushTactic(TacticalInfo* pTactic);
    TacticalInfo* PopTactic();
    TacticalInfo* Front() const;
    void Clear();

	bool Empty() const
	{
		return m_tactics.empty();
	}

private:
    typedef std::list<TacticalInfo*> TacticsList;
    TacticsList m_tactics;
#else
public:
	TacticsStack()
	{
		m_pointer = NULL;
	}
    int GetCount() const
	{
		return (m_pointer != NULL) ? 1 : 0;
	}
    bool PushTactic(TacticalInfo* pTactic)
	{
		bool fResult = false;
		if (pTactic)
		{
			TacticalInfo* pOldHead = Front();
			if (pOldHead && (*pOldHead == *pTactic))
			{
				// kill duplicate tactic
				delete pTactic;
				fResult = false;
			}
			else
			{
				Clear();
				m_pointer = pTactic;
				fResult = true;
			}
		}
		return fResult;
	}
    TacticalInfo* PopTactic()
	{
		TacticalInfo* result = m_pointer;
		m_pointer = NULL;
		return result;
	}
    TacticalInfo* Front() const
	{
		return m_pointer;
	}
    void Clear()
	{
		if (m_pointer != NULL)
		{
			delete m_pointer;
			m_pointer = NULL;
		}
	}
	bool Empty() const
	{
		return (m_pointer == NULL);
	}
private:
    TacticalInfo* m_pointer;
#endif
};

//-----------------------------------------------------------------------------

//In this multimap, the first "column" represents the count of a particular resource
//   while the second "column" identifies the resource.
//   A multimap is used because we can not guarantee the "keys" will be unique.
typedef std::multimap<int, ResourceType> ResourceRanking;

class AIFacet : public BaseFacet
{
	DEFINE_CLASS_ID( AIFacet );

public:
	AIFacet(int nCharacterId);
	~AIFacet();
	
	void SetCharacter(int nCharacterId);

	int GetCharacterId() const
	{
		return m_pAICharacter->GetId();
	}
	const AICharacter* GetCharacter()
	{
		return m_pAICharacter;
	}

	static void ToggleAIDebugSpew();

	void Update();

	const TacticsStack& GetTacticsStack() const;

    int GetHealth();
    int GetMaxHealth();
    int GetCannons();
	bool ShouldRepair();
    Point GetCurrentLocation() const;
    Point GetBaseLocation();
    Player* GetPlayer();
	TeamId GetTeam();
    bool IsAlliedBuilding(BuildingFacet* pBuilding);
    bool IsVillage(BuildingFacet* pBuilding);
    bool IsBase(BuildingFacet* pBuilding);
    bool IsConquerableTown(BuildingFacet* pBuilding);
    bool IsVulnerableTown(BuildingFacet* pBuilding);
    bool IsVulnerable(BaseEntity* pEntity);
    int GetBuildingHealth(BuildingFacet* pBuilding);
    bool IsEnemyNear(BuildingFacet* pBuilding);
    bool IsEnemyNear(Point pt);
    bool IsImminentThreat(Point ptFoe);
    bool IsImminentThreat(Point ptFriend, Point ptFoe);
    bool IsWithinRange(Point pt, int nRange);
    bool IsOutsideTacticalRange(Point pt);
    bool IsDocked(BaseEntity* building);
    bool InSafeHarbor();
    bool IsOutmatched(EntityVector* additionalEntities = NULL);
    Point GetNearestEnemyLocation(Point pt);
	Point GetNearestFrigateLocation();

	void Reset();

private:
	bool UseWeightedTactic();
    bool Repair();
    bool FetchCrate(BaseEntity* crate, int maxDistance = 0);
    bool StealInventory();
	bool UseGhostShip();
	bool UseWhirlpool();
	bool UsePowderKeg();
    bool UpgradeShip();
    bool UpgradeTown();
    bool HireWorker();
    bool HireWorker(ResourceType specific_resource);
    bool EnsureWorker(ResourceType specific_resource);
    bool PlunderVillage(BaseEntity* pTarget);
    bool PlunderFrigate(BaseEntity* pTarget);
	bool Assist();
    bool CherryPickTown();
    bool CaptureTown(BaseEntity* pTarget);
	bool DefendTown();

	Point FindTargetToAvoidCurses(std::vector<EntityId>& curseEntities, Point target);
	Weight GetPointThreatForCurses(std::vector<EntityId>& curseEntities, Point target);

	BaseEntity* FindNearestCrate();
	BaseEntity* FindNearestFrigate();
	BaseEntity* FindNearestVillage();
	BaseEntity* FindNearestPrioritizedTown();

    BaseEntity* FindNearest(const EntityVector& entities, bool fIncludeCurrentLocation) const;
    BaseEntity* FindNearest(const BuildingList& buildings, bool fIncludeCurrentLocation) const;
    BaseEntity* FindNearestEnemy(Point pt);
	BaseEntity* FindWeakest(const TargetList targets) const;
	BaseEntity* FindWeakest(const EntityVector& targets) const;
    BaseEntity* FindRandom(const EntityVector& entities) const;
    BaseEntity* FindResource(const BuildingList& buildings, ResourceType resource) const;
    BaseEntity* PrioritizeTownsForCapture(const EntityVector& entities);
    BaseEntity* PrioritizeTownsForUpgrade(const EntityVector& entities);
    bool NavigateTo(Point pt);
    bool HasHumanTeammates();
    ResourceRanking RankInventory(int& nTotalResourceCount);
    //ResourceRanking RankProduction(int& cTotalWorkerCount);
    Good::Type ChooseShipUpgrade();

private:

	const AICharacter* m_pAICharacter;
    TacticsStack m_pendingTactics;

	// How long in seconds has an upgrade been waiting and unused.
	float m_timeUpgradeWaiting;

	static bool m_DisplayAIDebugSpew;
};

